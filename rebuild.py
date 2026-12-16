"""Compare fresh configure, retained build, direct compiler and unmodified C template costs."""
import argparse
import json
import os
from pathlib import Path
import random
import shutil
import subprocess
import sys
import tempfile

from bench import EXPECTED, SEED, measure_pure, write
from check import check
from toolchain import HERE, binary, build, configure, identity, timed


def populate(folder, variant, first=False):
    if first:
        folder.mkdir(parents=True)
        shutil.copy2(HERE / "CMakeLists.txt", folder)
        shutil.copy2(HERE / "workload.c", folder)
        shutil.copytree(HERE / "host_probe", folder / "host_probe")
    for source, name in ((variant, "model"), ("plain" if variant == "model" else "plain_swapped", "plain")):
        target = folder / name
        target.mkdir(exist_ok=True)
        for path in (HERE / source).iterdir():
            if path.name in ("machine.c", "machine.h", "combined.c", "controller.c", "entry.c", "bridge.h"):
                shutil.copyfile(path, target / path.name)


def verify(artifact, variant, path):
    shutil.copyfile(artifact, path)
    actual = check(str(path), distinguishing=True)
    if actual != EXPECTED[variant]:
        raise AssertionError((variant, actual))
    return actual


def direct(source, result, info):
    # This is an independent driver invocation for measurement only.
    command = [info["compiler"]]
    if info["arg1"]:
        if info["arg1"].strip() != "cc":
            raise ValueError("Use the tested compilers for the direct control")
        command += ["cc"]
    if info["frontend"] == "MSVC":
        command += ["/nologo", "/LD", "/MD", "/DNDEBUG", "/O2", "/Ob2", "/std:c11", "/utf-8",
                    "/fp:precise", "workload.c", "/link", "/OUT:" + result.name]
    else:
        command += ["-std=c99", "-DNDEBUG", "-O3", "-g0", "-ffp-contract=off", "-fno-strict-aliasing",
                    "-fvisibility=hidden", "-dynamiclib" if sys.platform == "darwin" else "-shared"]
        if os.name != "nt":
            command.append("-fPIC")
        if info["id"] == "AppleClang":
            sdk = subprocess.check_output(["xcrun", "--sdk", "macosx", "--show-sdk-path"], text=True).strip()
            command.extend(["-isysroot", sdk])
        command += ["workload.c", "-o", result.name]
        if os.name != "nt":
            command.append("-lm")
    return timed(command, source)


def measure(label, spec, rounds):
    root = Path(tempfile.mkdtemp(prefix="rebuild "))
    source = root / "source"
    populate(source, "model", first=True)
    cached = root / "configured"
    setup = configure(cached, spec, source, extra=["-DBUILD_REFERENCE=ON"])
    info = identity(cached)
    init = build(cached)
    artifact = binary(cached)
    ext = artifact.suffix
    first = root / ("initial" + ext)
    verify(artifact, "model", first)
    build(cached, "pure")
    expected_plain = {"model": measure_pure(binary(cached, "pure"), 8192, 0, SEED)[1]}
    result = dict(label=label, setup_ms=setup, init_ms=init, trials=[], **info)
    control = root / "control"
    populate(control, "model", first=True)
    rng = random.Random(77)
    for i in range(rounds):
        variant = "swapped" if i % 2 == 0 else "model"
        populate(source, variant)
        populate(control, variant)
        jobs = ["retained", "pure", "fresh", "direct"]
        rng.shuffle(jobs)
        sample = dict(variant=variant, order=jobs)
        for job in jobs:
            if job == "pure":
                sample[job] = build(cached, "pure")
                total = measure_pure(binary(cached, "pure"), 8192, 0, SEED)[1]
                if total != expected_plain.setdefault(variant, total):
                    raise AssertionError((variant, total))
                if expected_plain.get("swapped") == expected_plain["model"]:
                    raise AssertionError("Native template control failed to change")
                sample["pure_total"] = total
                continue
            if job == "direct":
                path = control / ("baseline" + ext)
                sample[job] = direct(control, path, info)
            elif job == "fresh":
                folder = root / ("fresh" + str(i))
                sample["configure"] = configure(folder, spec, source)
                if identity(folder) != info:
                    raise AssertionError("Compiler changed")
                sample["fresh_build"] = build(folder)
                sample[job] = sample["configure"] + sample["fresh_build"]
                path = binary(folder)
            else:
                sample[job] = build(cached)
                path = artifact
            sample["digest"] = verify(path, variant, root / (job + str(i) + ext))
        print(i, variant, {j: round(sample[j]) for j in jobs}, flush=True)
        result["trials"].append(sample)
    if check(str(first), distinguishing=True) != EXPECTED["model"]:
        raise AssertionError("Previously loaded snapshot changed")
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("label")
    parser.add_argument("--compiler", default="auto")
    parser.add_argument("--rounds", type=int, default=5)
    parser.add_argument("--output", type=Path, default=HERE / "results")
    args = parser.parse_args()
    try:
        samples = measure(args.label, args.compiler, args.rounds)
    except subprocess.CalledProcessError as error:
        # Print the captured compile/link failure for the failed measurement.
        print(error.output.decode("utf-8", "replace")[-2200:])
        raise
    write(args.output / (args.label + ".json"), samples)
