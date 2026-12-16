"""Verify custom compiler requests through the public lab factory on Linux.

Run after prepare_bridge.py.  The parent owns a temporary directory so even
the lab factory's loaded native libraries can be removed after the child exits.
"""

import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tempfile


def run(root):
    from compiled_simulation import CompiledSimulationFactory, controller_model
    from toolchain import CompilerSpec, HERE, zig_binary

    vendor = root / "开发工具 2026"
    folder = vendor / "bin"
    folder.mkdir(parents=True)
    gcc = folder / "gcc"
    clang = folder / "clang"
    gcc.symlink_to(shutil.which("gcc"))
    clang.symlink_to(shutil.which("clang"))
    original = zig_binary()
    moved = vendor / "Zig SDK" / "zig"
    moved.parent.mkdir()
    shutil.copy2(original, moved)
    shutil.copytree(original.parent / "lib", moved.parent / "lib")
    assert not os.path.samefile(original, moved)
    assert all(str(p) not in os.get_exec_path() for p in (folder, moved.parent))
    toolchain = vendor / "本地工具链 gcc.cmake"
    toolchain.write_text('set(CMAKE_C_COMPILER "' + gcc.as_posix() + '")\n', encoding="utf-8")
    marker = vendor / "launcher invoked"
    spec = CompilerSpec(
        toolchain_file=toolchain,
        launcher=(sys.executable, HERE / "forward.py", marker),
        compile_options=("-DFORWARD_MARKER=1",),
        link_options=("-Wl,--as-needed",),
    )
    model = controller_model()
    rows = []
    for name, request, expected in [
        ("gcc-absolute", gcc, gcc),
        ("clang-relative", os.path.relpath(clang), clang),
        ("toolchain-launcher", spec, gcc),
        ("zig-relocated", (moved, "cc"), moved),
    ]:
        factory = CompiledSimulationFactory(model, compiler=request).prepare()
        info = factory.build_info
        assert Path(info["compiler"]) == expected and info["selection"] == "explicit"
        if name == "toolchain-launcher":
            assert marker.is_file()
        if name == "zig-relocated":
            assert info["arg1"].strip() == "cc"
        session = factory.create(input_source={"fault": 0, "requested": 0})
        session.cycle()
        session.cycle(["Controller.Start"])
        step = session.bind_step("motor", event_choices=("Controller.Start", "Controller.Stop"))
        motor = step((0, 1, -1))
        assert motor == 1 and session.cycle_count == 3
        report = factory.run_cases(seed=905041, cases=64, length=128)
        assert report.digest == "8211238959441333656" and session.cycle_count == 3
        rows.append(dict(request=name, compiler=expected.relative_to(root).as_posix(),
                         family=info["id"], version=info["version"], arg=info["arg1"],
                         configure_ms=info["configure_ms"], build_ms=info["build_ms"],
                         motor=motor, checksum=report.digest))
    try:
        CompiledSimulationFactory(model, compiler=folder / "不存在的 gcc").prepare()
    except FileNotFoundError as error:
        # The explicit missing driver must stop preparation even when pip Zig is available.
        if "不存在的 gcc" not in str(error):
            raise
    else:
        raise AssertionError("A missing explicit compiler was silently accepted")
    return dict(system=platform.system(), arch=platform.machine(), python=platform.python_version(),
                zig_version=subprocess.check_output([str(moved), "version"], text=True).strip(),
                cases=rows, missing_driver="FileNotFoundError", launcher_checked=marker.is_file())


if __name__ == "__main__":
    if sys.platform != "linux" or not __debug__:
        raise SystemExit("Use Linux with Python assertions enabled")
    if len(sys.argv) == 1:
        with tempfile.TemporaryDirectory(prefix="现场 SDK ") as folder:
            env = dict(os.environ, TMPDIR=folder, FCSTM_LAB_SDK_ROOT=folder,
                       ZIG_GLOBAL_CACHE_DIR=folder + "/global-cache",
                       ZIG_LOCAL_CACHE_DIR=folder + "/local-cache")
            for var in ("CC", "CMAKE_TOOLCHAIN_FILE", "ZIG_LIB_DIR"):
                env.pop(var, None)
            subprocess.run([sys.executable, __file__, "--worker"], env=env, check=True, timeout=300)
    elif sys.argv[1:] == ["--worker"] and "FCSTM_LAB_SDK_ROOT" in os.environ:
        root = Path(os.environ["FCSTM_LAB_SDK_ROOT"])
        if root != Path(tempfile.gettempdir()) or not root.name.startswith("现场 SDK "):
            raise SystemExit("SDK worker requires a private directory from its parent")
        try:
            data = run(root)
        except subprocess.CalledProcessError as error:
            # Expose the failing CMake configure/build log captured by the lab runner.
            if error.output:
                sys.stderr.buffer.write(error.output)
            raise
        print(json.dumps(data, indent=2, ensure_ascii=False))
    else:
        raise SystemExit("Run python external_sdk.py without arguments")
