"""Compare cold direct Zig with CMake selection plus a generated one-command model rule."""
import argparse
from pathlib import Path
import os
import subprocess
import tempfile

from bench import EXPECTED, write
from check import check
from cold import comparison
from toolchain import HERE, NINJA, binary, configure, identity, timed, zig_binary


def model(directory, env, auto):
    ms = configure(directory, "auto" if auto else "zig", extra=["-DLAB_ZIG_MODEL_ONLY=ON"], env=env)
    elapsed = timed([str(NINJA), "model"], directory, env)
    info = identity(directory)
    if info["selection"] != ("pip-zig-fallback" if auto else "explicit-zig"):
        raise AssertionError(info)
    checksum = check(str(binary(directory)), distinguishing=True)
    if checksum != EXPECTED["model"]:
        raise AssertionError(checksum)
    return dict(selection=info["selection"], configure_ms=ms, build_ms=elapsed, total_ms=ms+elapsed)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rounds", type=int, default=4)
    parser.add_argument("--output", type=Path, default=HERE / "results")
    parser.add_argument("--auto", action="store_true", help="Use in an image with no system compiler")
    args = parser.parse_args()
    version = subprocess.check_output([str(zig_binary()), "version"], text=True).strip()
    root = Path(tempfile.mkdtemp(prefix="zig native "))
    rows = []
    for i in range(args.rounds):
        names = ["direct", "generated"] if i % 2 == 0 else ["generated", "direct"]
        row = dict(order=names, index=i)
        for name in names:
            work = root / (name + str(i))
            work.mkdir()
            with tempfile.TemporaryDirectory(prefix="separate caches ") as temp:
                env = dict(os.environ, ZIG_GLOBAL_CACHE_DIR=str(Path(temp) / "global"),
                           ZIG_LOCAL_CACHE_DIR=str(Path(temp) / "local"))
                if name == "direct":
                    result = comparison(work, "shared", env)
                else:
                    result = model(work / "build", env, args.auto)
            print(i, name, result, flush=True)
            row[name] = result
        rows.append(row)
        write(args.output / "quick.json", dict(zig=version, trials=rows))


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as error:
        # Report the CMake or driver diagnostic for a failed comparison.
        print(error.output.decode("utf-8", "replace")[-2600:])
        raise
