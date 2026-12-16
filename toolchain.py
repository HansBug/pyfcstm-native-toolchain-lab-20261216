"""Compiler selection for the public experiment. All model builds go through CMake."""
from dataclasses import dataclass
import importlib.util
import os
from pathlib import Path
import shutil
import subprocess
import sys
import sysconfig
from time import perf_counter_ns

import cmake
import ninja

HERE = Path(__file__).resolve().parent
SUFFIX = ".exe" if os.name == "nt" else ""
CMAKE = Path(cmake.CMAKE_BIN_DIR) / ("cmake" + SUFFIX)
NINJA = Path(ninja.BIN_DIR) / ("ninja" + SUFFIX)


@dataclass(frozen=True)
class CompilerSpec:
    compiler: object = "auto"
    toolchain_file: object = None
    launcher: tuple = ()
    compile_options: tuple = ()
    link_options: tuple = ()


def zig_binary():
    package = importlib.util.find_spec("ziglang")
    if package is None or not package.origin:
        return None
    return Path(package.origin).resolve().with_name("zig" + SUFFIX)


def tokens(values):
    if isinstance(values, (str, bytes)):
        raise TypeError("Use a sequence of separate arguments.")
    items = [os.fspath(x) for x in values]
    if any(not x or ";" in x or "\0" in x or "\n" in x or "\r" in x for x in items):
        raise ValueError("Empty, list-delimiter or control character in CMake argument")
    return ";".join(items)


def executable(value):
    # Preserve the final symlink. Driver behaviour can depend on argv[0].
    if isinstance(value, os.PathLike) or os.path.dirname(value):
        path = Path(value).absolute()
    else:
        found = shutil.which(value)
        if not found:
            raise FileNotFoundError("Cannot find the requested compiler %r" % value)
        path = Path(found).absolute()
    if not path.is_file() or not os.access(str(path), os.X_OK):
        raise FileNotFoundError("Cannot execute the requested compiler %s" % path)
    return path.as_posix()


def arguments(spec):
    if not isinstance(spec, CompilerSpec):
        spec = CompilerSpec(spec)
    value = spec.compiler
    if spec.toolchain_file and value != "auto":
        raise ValueError("Choose one compiler or toolchain_file")
    result = ["-DFCSTM_PYTHON:FILEPATH=" + Path(sys.executable).as_posix()]
    arch = {"win-arm64": "ARM64", "win-amd64": "AMD64", "win32": "X86"}.get(sysconfig.get_platform())
    if arch:
        result.append("-DFCSTM_PY_ARCH=" + arch)
    if spec.toolchain_file:
        toolchain = Path(spec.toolchain_file).resolve(strict=True)
        result.append("-DCMAKE_TOOLCHAIN_FILE:FILEPATH=" + tokens([toolchain.as_posix()]))
    elif value in ("auto", "system", "zig"):
        result.append("-DFCSTM_MODE=" + value)
    else:
        command = list(value) if isinstance(value, (tuple, list)) else [value]
        if not command:
            raise ValueError("Compiler command is empty")
        command[0] = executable(command[0])
        if any(any(c.isspace() for c in os.fspath(arg)) for arg in command[1:]):
            raise ValueError("Put fixed driver arguments with spaces in a toolchain file or wrapper.")
        result.append("-DCMAKE_C_COMPILER:STRING=" + tokens(command))
        if os.name == "nt":
            # Look for companion executables beside a custom compiler without changing Python's PATH.
            result.append("-DCMAKE_PROGRAM_PATH:PATH=" + Path(command[0]).parent.as_posix())
    if spec.launcher:
        result.append("-DCMAKE_C_COMPILER_LAUNCHER:STRING=" + tokens(spec.launcher))
    if spec.compile_options:
        result.append("-DFCSTM_COMPILE_OPTIONS:STRING=" + tokens(spec.compile_options))
    if spec.link_options:
        result.append("-DFCSTM_LINK_OPTIONS:STRING=" + tokens(spec.link_options))
    zig = zig_binary()
    if zig:
        result.append("-DFCSTM_ZIG:FILEPATH=" + zig.as_posix())
    return result


def timed(cmd, directory, env=None):
    start = perf_counter_ns()
    proc = subprocess.run(cmd, cwd=str(directory), env=env, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, timeout=240, shell=False)
    elapsed = (perf_counter_ns() - start) / 1e6
    if proc.returncode:
        raise subprocess.CalledProcessError(proc.returncode, cmd, output=proc.stdout)
    return round(elapsed, 3)


def configure(directory, spec="auto", source=HERE, extra=(), env=None):
    args = arguments(spec)
    directory.mkdir(parents=True)
    cmd = [str(CMAKE), "-S", str(source), "-B", str(directory), "-G", "Ninja",
           "-DCMAKE_MAKE_PROGRAM:FILEPATH=" + NINJA.as_posix(),
           "-DCMAKE_BUILD_TYPE=Release", *args, *extra]
    return timed(cmd, directory, env)


def build(directory, target="model", env=None):
    return timed([str(CMAKE), "--build", str(directory), "--target", target,
                  "--parallel", "2", "--verbose"], directory, env)


def binary(directory, name="model"):
    return Path((directory / (name + "-path.txt")).read_text(encoding="utf-8").strip())


def identity(directory):
    fields = ("selection", "compiler", "arg1", "id", "version", "frontend", "os", "cpu", "pointer")
    values = (directory / "identity.txt").read_text(encoding="utf-8").splitlines()
    return dict(zip(fields, values))
