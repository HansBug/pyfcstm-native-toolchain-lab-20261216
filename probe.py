"""Check the compiler CMake actually used, the loaded ABI and feedback from both variants."""
import argparse
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tempfile

from check import check
from toolchain import HERE, CompilerSpec, arguments, binary, build, configure, identity, zig_binary

EXPECTED = json.loads((HERE / "expected.json").read_text(encoding="utf-8"))


def run_case(root, label, spec, env=None, expected=None, marker=None):
    directory = root / label
    config = configure(directory, spec, env=env)
    info = identity(directory)
    if (directory / "host-probe.log").exists():
        info["host_probe"] = (directory / "host-probe.log").read_text(encoding="utf-8").splitlines()
    elapsed = build(directory, env=env)
    digest = check(str(binary(directory)), distinguishing=True)
    if digest != EXPECTED["model"]:
        raise AssertionError((label, digest))
    if expected is not None and not os.path.samefile(info["compiler"], expected):
        raise AssertionError((label, info["compiler"], str(expected)))
    if marker is not None and not marker.is_file():
        raise AssertionError("Compiler launcher was bypassed")
    return dict(configure_ms=config, build_ms=elapsed, digest=digest, **info)


def attempt(results, label, root, spec, **kwargs):
    try:
        row = run_case(root, label, spec, **kwargs)
    except subprocess.CalledProcessError as error:
        # CMake or the native build tool rejected a compiler or its environment.
        message = error.output.decode("utf-8", "replace")[-2400:]
        print(label, "failed", message, flush=True)
        row = {"error": "command", "detail": message}
    except OSError as error:
        # Loading a DLL or running an unavailable executable can fail on a new runner.
        row = {"error": "os", "detail": str(error)}
    if "error" in row and (root / label / "identity.txt").exists():
        row.update(identity(root / label))
    results[label] = row
    print(label, row.get("selection", "failed"), row.get("compiler"), row.get("build_ms"), flush=True)


def reject_bad_requests(root):
    tests = [root / "missing compiler", "no_such_fcstm_compiler",
             CompilerSpec("zig", toolchain_file=HERE / "CMakeLists.txt"), ("gcc", "a;b"), ()]
    for bad in tests:
        try:
            arguments(bad)
        except (FileNotFoundError, ValueError):
            # The argument validator must reject absent tools and conflicting requests.
            continue
        raise AssertionError("Invalid request was accepted")
    try:
        configure(root / "badcc", env=dict(os.environ, CC="fcstm_unknown_driver"))
    except subprocess.CalledProcessError as error:
        # CMake must name the explicit broken CC and never try the pip fallback.
        if b"fcstm_unknown_driver" not in error.output or b"pip-zig-fallback" in error.output:
            raise
    else:
        raise AssertionError("Invalid CC silently fell back")
    return len(tests) + 1


def reject_model_error(root):
    src = root / "broken source"
    src.mkdir()
    shutil.copyfile(HERE / "CMakeLists.txt", src / "CMakeLists.txt")
    shutil.copytree(HERE / "host_probe", src / "host_probe")
    (src / "workload.c").write_text('#error "model_compile_error_marker"\n', encoding="utf-8")
    target = root / "invalid model"
    configure(target, "auto", source=src)
    before = identity(target)
    try:
        build(target)
    except subprocess.CalledProcessError as error:
        # A compiler error after selection must be reported under the same compiler.
        if b"model_compile_error_marker" not in error.output or identity(target) != before:
            raise
        return before["selection"]
    raise AssertionError("The build ignored the invalid model")


def probe(destination, label):
    root = Path(tempfile.mkdtemp(prefix="native tools "))
    rows = {}
    data = dict(python=sys.version.split()[0], platform=platform.platform(), machine=platform.machine(),
                runner=os.environ.get("ImageVersion"), label=label, cases=rows)
    destination.mkdir(exist_ok=True, parents=True)
    data["rejections"] = reject_bad_requests(root)
    attempt(rows, "auto", root, "auto")
    data["model_error_under"] = reject_model_error(root)
    attempt(rows, "system", root, "system")
    if zig_binary():
        attempt(rows, "pip-zig", root, "zig", expected=zig_binary())
        attempt(rows, "fixed-args", root, (zig_binary(), "cc"), expected=zig_binary())
    tools = ["cl", "clang", "gcc"] if os.name == "nt" else ["clang", "gcc"]
    if sys.platform == "darwin":
        gcc = sorted(path for prefix in (Path("/usr/local/bin"), Path("/opt/homebrew/bin"))
                     for path in prefix.glob("gcc-[0-9]*") if path.name[4:].isdigit())
        if gcc:
            real_gcc = max(gcc, key=lambda p: int(p.name.split("-")[-1]))
            attempt(rows, "homebrew", root, real_gcc, expected=real_gcc)
    for name in tools:
        driver = shutil.which(name)
        if not driver:
            continue
        driver = Path(driver).absolute()
        attempt(rows, name + "-path", root, driver, expected=driver)
        if os.name != "nt":
            custom = root / "external SDK" / driver.name
            custom.parent.mkdir(exist_ok=True)
            if sys.platform == "darwin":
                if name == "gcc":
                    continue  # macOS /usr/bin/gcc is also the Apple tool dispatcher.
                driver = Path(subprocess.check_output(["xcrun", "--find", name], text=True).strip())
            custom.symlink_to(driver)
            attempt(rows, name + "-external", root, custom, expected=custom)
            if rows[name + "-external"].get("compiler") and rows[name + "-external"]["compiler"] != custom.as_posix():
                raise AssertionError("CMake did not use the requested external path")
        elif name == "clang":
            # Keep clang's resource dir intact and remove its bin directory for this subprocess.
            without_llvm = os.pathsep.join(part for part in os.environ["PATH"].split(os.pathsep)
                                          if Path(part).absolute() != driver.parent)
            env = dict(os.environ, PATH=without_llvm)
            attempt(rows, "clang-external", root, driver, env=env, expected=driver)
    preferred = next((Path(rows[k]["compiler"]) for k in ("cl-path", "gcc-path", "clang-path", "system")
                      if rows.get(k, {}).get("digest")), None)
    if preferred:
        if sys.platform == "darwin":
            preferred = Path(subprocess.check_output(["xcrun", "--find", "clang"], text=True).strip())
        prefix = root / "SDK toolchain.cmake"
        prefix.write_text('set(CMAKE_C_COMPILER "' + preferred.as_posix() + '")\n', encoding="utf-8")
        attempt(rows, "toolchain", root, CompilerSpec(toolchain_file=prefix), expected=preferred)
        attempt(rows, "environment", root, "auto", env=dict(os.environ, CC='"' + preferred.as_posix() + '"'),
                expected=preferred)
        marker = root / "launcher invoked"
        spec = CompilerSpec(preferred, launcher=(Path(sys.executable).as_posix(),
                                                (HERE / "forward.py").as_posix(), marker.as_posix()),
                            compile_options=("-DFORWARD_MARKER=1",))
        attempt(rows, "launcher", root, spec, marker=marker, expected=preferred)
    if os.name == "nt" and label == "default":
        minimal = dict(os.environ, PATH=os.pathsep.join([os.environ["SystemRoot"],
                       os.path.join(os.environ["SystemRoot"], "System32")]))
        for var in ("CC", "CXX", "RC", "INCLUDE", "LIB", "LIBPATH", "CMAKE_TOOLCHAIN_FILE"):
            minimal.pop(var, None)
        attempt(rows, "minimal-path", root, "auto", env=minimal)
    report = destination / (label + ".json")
    report.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
    required = {"auto", "system", "toolchain", "environment", "launcher", "clang-external",
                "pip-zig", "fixed-args"}
    if label == "developer":
        required.add("cl-path")
    elif os.name == "nt":
        required.add("minimal-path")
        if rows.get("minimal-path", {}).get("selection") != "pip-zig-fallback":
            raise AssertionError("Expected automatic Zig on the restricted PATH")
    if sys.platform == "darwin" and "homebrew" in rows:
        required.add("homebrew")
    if sys.platform.startswith("linux"):
        required.add("gcc-external")
    failed = [key for key in sorted(required) if not rows.get(key, {}).get("digest")]
    if failed:
        raise SystemExit("Required compiler checks failed: " + ", ".join(failed))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("label")
    parser.add_argument("--output", type=Path, default=HERE / "results")
    args = parser.parse_args()
    probe(args.output, args.label)
