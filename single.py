"""Compare two optional single-command targets in a CMake-owned build against the base target."""
import argparse
import ctypes as C
from pathlib import Path
import random
import shutil
import subprocess
import tempfile

from bench import write
from rebuild import direct, populate, verify
from toolchain import HERE, NINJA, binary, build, configure, identity, timed


def sample(label, spec, rounds):
    root = Path(tempfile.mkdtemp(prefix="paired compile "))
    source = root / "source"
    populate(source, "model", first=True)
    with (source / "CMakeLists.txt").open("a", encoding="utf-8") as f:
        f.write("\ninclude(single.cmake)\n")
    shutil.copyfile(HERE / "single.cmake", source / "single.cmake")
    folder = root / "cmake"
    configure(folder, spec, source)
    info = identity(folder)
    ext = binary(folder).suffix
    for target in ("model", "single", "generated"):
        build(folder, target)
        verify(binary(folder, target), "model", root / (target + ext))
    result = dict(label=label, trials=[], **info)
    rng = random.Random(53)
    for index in range(rounds):
        variant = "swapped" if index % 2 == 0 else "model"
        populate(source, variant)
        names = ["model", "single", "generated", "direct"]
        rng.shuffle(names)
        data = dict(index=index, variant=variant, order=names)
        markers = {}
        for order, name in enumerate(names):
            # Force one distinct linked result per invocation, even with a shared Zig object cache.
            marker = 1000 * (index + 1) + order
            original = (HERE / "workload.c").read_text(encoding="utf-8")
            suffix = "\nEXPORTED int sample_id(void) { return %d; }\n" % marker
            (source / "workload.c").write_text(original + suffix, encoding="utf-8")
            if name == "direct":
                artifact = source / ("baseline" + ext)
                data[name] = direct(source, artifact, info)
            else:
                if name == "generated":
                    data[name] = timed([str(NINJA), name], folder)
                else:
                    data[name] = build(folder, name)
                artifact = binary(folder, name)
            copy = root / (name + str(index) + ext)
            data["digest"] = verify(artifact, variant, copy)
            loaded = C.CDLL(str(copy))
            if loaded.sample_id() != marker:
                raise AssertionError("Unexpected cached object")
            markers[name] = marker
        data["markers"] = markers
        result["trials"].append(data)
        print(index, variant, {k: round(data[k]) for k in names}, flush=True)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("label")
    parser.add_argument("--compiler", default="auto")
    parser.add_argument("--rounds", type=int, default=7)
    parser.add_argument("--output", type=Path, default=HERE / "results")
    args = parser.parse_args()
    try:
        data = sample(args.label, args.compiler, args.rounds)
    except subprocess.CalledProcessError as error:
        # Print the build log if this compiler rejects the single-command control.
        print(error.output.decode("utf-8", "replace")[-2400:])
        raise
    write(args.output / (args.label + ".json"), data)
