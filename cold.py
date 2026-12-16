"""Fair first-build controls. Each command family receives fresh global and local Zig caches."""
import argparse
import os
from pathlib import Path
import random
import subprocess
import sys
import tempfile

from bench import EXPECTED, SEED, measure_pure, write
from check import check
from toolchain import HERE, binary, build, configure, identity, timed, zig_binary


def comparison(work, mode, env):
    output = work / ("plain.exe" if os.name == "nt" else "plain")
    flags = ["-O3", "-g0", "-ffp-contract=off", "-fno-strict-aliasing", "-std=c99",
             "-fvisibility=hidden", "-DNDEBUG"]
    if sys.platform == "darwin":
        sdk = subprocess.check_output(["xcrun", "--sdk", "macosx", "--show-sdk-path"], text=True).strip()
        flags += ["-isysroot", sdk]
    if mode == "cmake":
        folder = work / "build"
        a = configure(folder, "zig", env=env)
        b = build(folder, env=env)
        if identity(folder)["selection"] != "explicit-zig":
            raise AssertionError("Control compiler changed")
        output = binary(folder)
    else:
        if mode == "shared":
            flags.append("-dynamiclib" if sys.platform == "darwin" else "-shared")
            if os.name != "nt":
                flags.append("-fPIC")
            output = work / ("same.dll" if os.name == "nt" else "same.dylib" if sys.platform == "darwin" else "same.so")
        else:
            flags.append("-DBENCH_PLAIN=1")
        cmd = [str(zig_binary()), "cc", *flags, str(HERE / "workload.c"), "-o", str(output)]
        if os.name != "nt":
            cmd.append("-lm")
        a = 0.0
        b = timed(cmd, work, env)
    if mode == "plain":
        if measure_pure(output, 8192, 0, SEED)[1] != EXPECTED["total"]:
            raise AssertionError("Pure C feedback sum changed")
    elif check(str(output), distinguishing=True) != EXPECTED["model"]:
        raise AssertionError("Wrong library")
    return dict(configure_ms=a, build_ms=b, total_ms=a + b)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rounds", type=int, default=3)
    parser.add_argument("--output", type=Path, default=HERE / "results")
    args = parser.parse_args()
    root = Path(tempfile.mkdtemp(prefix="cold compiler "))
    version = subprocess.check_output([str(zig_binary()), "version"], text=True).strip()
    rows = []
    names = ["cmake", "plain", "shared"]
    random.Random(502).shuffle(names)
    for index in range(args.rounds):
        names = names[1:] + names[:1]
        row = {"order": list(names), "index": index}
        for mode in names:
            folder = root / (mode + str(index))
            folder.mkdir()
            with tempfile.TemporaryDirectory(prefix="zig caches ") as name:
                env = dict(os.environ, ZIG_GLOBAL_CACHE_DIR=str(Path(name) / "global"),
                           ZIG_LOCAL_CACHE_DIR=str(Path(name) / "local"))
                row[mode] = comparison(folder, mode, env)
            print(index, mode, row[mode], flush=True)
        rows.append(row)
        write(args.output / "cold.json", dict(zig=version, trials=rows))


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as error:
        # A failed compiler or linker needs its actual diagnostic.
        print(error.output.decode("utf-8", "replace")[-3200:])
        raise
