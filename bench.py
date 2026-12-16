"""Closed-loop Controller measurement. Only load the trusted binaries built by this experiment."""
import argparse
import ctypes as C
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import platform
import random
import shutil
import statistics
import subprocess
import sys
import tempfile
from time import perf_counter_ns

from check import Program, check
from toolchain import HERE, binary, build, configure, identity

EXPECTED = json.loads((HERE / "expected.json").read_text(encoding="utf-8"))
SEED = 0xDCF51
WIDTH = 4096
CHECK = 8192
MASK = WIDTH - 1


def signals(seed):
    table = []
    x = seed
    for _ in range(WIDTH):
        x ^= (x << 13) & 0xffffffff
        x ^= x >> 17
        x ^= (x << 5) & 0xffffffff
        table.append(((x >> 5) & 1, (x >> 17) & 1, (x >> 15) & 1 if (x & 15) == 0 else -1))
    return table


def extension(directory, name):
    spec = importlib.util.spec_from_file_location(name, str(binary(directory, name)))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def loop(step, table, count):
    value = total = 0
    begin = perf_counter_ns()
    for i in range(count):
        value = step(table[(i ^ value) & MASK])
        total += value
    return perf_counter_ns() - begin, total


def trace(step, table):
    values = bytearray()
    value = 0
    for i in range(CHECK):
        value = step(table[(i ^ value) & MASK])
        values.append(value)
    return hashlib.sha256(values).hexdigest()


def bound(module, library):
    library.program_info.restype = C.c_void_p
    address = library.program_info()
    program = Program.from_address(address)
    if program.columns != 3 or program.kinds != b"iii" or program.floating:
        raise ValueError("Wrong fixture ABI")
    state = C.create_string_buffer(program.size)
    if program.reset(state) != 1:
        raise RuntimeError("Controller reset failed")
    owner = (module, library, state)
    return module.bind(owner, address, C.addressof(state))


def measure_pure(path, count, period, seed):
    data = subprocess.check_output([str(path), str(count), str(period), str(seed)], timeout=120)
    return tuple(map(int, data.split()))


def measure_batch(library, count, period, seed):
    begin = perf_counter_ns()
    total = library.feedback(count, period, seed)
    return perf_counter_ns() - begin, total


def campaign_oracle(runtime_factory, event_paths):
    digest = 14695981039346656037
    for j in range(64):
        runtime = runtime_factory()
        x = ((SEED + 0x9e3779b9 * j) & 0xffffffff) | 1
        value = 0
        for _ in range(128):
            x ^= (x << 13) & 0xffffffff
            x ^= x >> 17
            x ^= (x << 5) & 0xffffffff
            fault = (x >> 5) & 1
            requested = ((x >> 17) & 1) ^ value
            event = (event_paths[(x >> 15) & 1],) if (x & 15) == 0 else None
            runtime.cycle(event, inputs={"fault": fault, "requested": requested})
            value = runtime.vars["motor"]
            digest = ((digest ^ value) * 1099511628211) & 0xffffffffffffffff
    return str(digest)


def reference(repeats):
    from pyfcstm.model import load_state_machine_from_text
    from pyfcstm.simulate import SimulationRuntime
    from pyfcstm.render.c_kernel import event_paths

    model = load_state_machine_from_text((HERE / "controller.fcstm").read_text(encoding="utf-8"))
    ids = event_paths(model)
    table = [((ids[e],) if e >= 0 else None, {"fault": f, "requested": r}) for f, r, e in signals(SEED)]

    def start():
        rt = SimulationRuntime(model, input_source={"fault": 0, "requested": 0}, history_size=0)
        rt.cycle()
        rt.cycle(["Controller.Start"])
        return rt

    runtime = start()

    def advance(row):
        events, inputs = row
        runtime.cycle(events, inputs=inputs)
        return runtime.vars["motor"]

    digest = trace(advance, table)
    samples = []
    for _ in range(repeats):
        runtime = start()
        total = value = 0
        begin = perf_counter_ns()
        for i in range(CHECK):
            events, inputs = table[(i ^ value) & MASK]
            runtime.cycle(events, inputs=inputs)
            value = runtime.vars["motor"]
            total += value
        samples.append((perf_counter_ns() - begin) / CHECK)
    return dict(trace=digest, ns=samples, steps=CHECK, total=total, random_digest=campaign_oracle(start, ids))


def paired_trials(directory, library, pairs, args):
    pure = binary(directory, "pure")
    library.random_cases.argtypes = [C.c_uint32, C.c_uint32, C.c_uint32]
    library.random_cases.restype = C.c_uint64
    expected_random = str(library.random_cases(SEED, 64, 128))
    if expected_random != EXPECTED["random_digest"]:
        raise AssertionError("Python and C disagree on the random campaign")
    orders = [("pure", "batch"), ("binding", "reusable"), ("pure_cases", "batch_cases")]
    rng = random.Random(136)
    records = []
    for index in range(args.repeats):
        seed = SEED + index
        table = signals(seed)
        rng.shuffle(orders)
        record = {"seed": seed, "order": [], "hashes": {}, "times": {}}
        for left, right in orders:
            names = [left, right, right, left]
            if index % 2:
                names = [right, left, left, right]
            record["order"].extend(names)
            for name in names:
                count = args.steps
                if name.endswith("_cases"):
                    count = args.cases * 128
                    if name == "pure_cases":
                        data = subprocess.check_output([str(pure), str(args.cases), "128", str(seed), "cases"],
                                                       timeout=120)
                        elapsed, total = map(int, data.split())
                    else:
                        begin = perf_counter_ns()
                        total = library.random_cases(seed, args.cases, 128)
                        elapsed = perf_counter_ns() - begin
                    key = "random"
                else:
                    key = "feedback"
                    if name == "pure":
                        elapsed, total = measure_pure(pure, count, 0, seed)
                    elif name == "batch":
                        elapsed, total = measure_batch(library, count, 0, seed)
                    else:
                        elapsed, total = loop(bound(*pairs[name]), table, count)
                if not total or str(total) != record["hashes"].setdefault(key, str(total)):
                    raise AssertionError((name, total, record["hashes"]))
                record["times"].setdefault(name, []).append(round(elapsed / count, 4))
        record.update({name: statistics.mean(times) for name, times in record["times"].items()})
        records.append(record)
    return records


def startup_costs(root, directory, driver, library):
    loads = []
    instances = []
    step = bound(driver, library)
    for i in range(9):
        path = root / ("isolated-copy-%d" % i + binary(directory).suffix)
        shutil.copyfile(binary(directory), path)
        begin = perf_counter_ns()
        dll = C.CDLL(str(path))
        step = bound(driver, dll)
        step((1, 1, -1))
        loads.append((perf_counter_ns() - begin) / 1e6)
        begin = perf_counter_ns()
        for _ in range(1024):
            step = bound(driver, library)
            step((1, 1, -1))
        instances.append((perf_counter_ns() - begin) / 1024)
    return dict(load_first_step_ms=loads, instance_first_step_ns=instances)


def compare(directory, bridge_dir, args):
    library = C.CDLL(str(binary(directory)))
    library.feedback.argtypes = [C.c_size_t, C.c_size_t, C.c_uint32]
    library.feedback.restype = C.c_uint64
    pure = binary(directory, "pure")
    driver = extension(bridge_dir, "driver")
    direct = extension(bridge_dir, "direct")
    static_lib = C.CDLL(str(binary(bridge_dir, "direct")))
    pairs = {"binding": (direct, static_lib), "reusable": (driver, library)}
    traces = {name: trace(bound(*pair), signals(SEED)) for name, pair in pairs.items()}
    if len(set(traces.values())) != 1:
        raise AssertionError(traces)
    expected = measure_pure(pure, CHECK, 0, SEED)[1]
    if measure_batch(library, CHECK, 0, SEED)[1] != expected:
        raise AssertionError("Batch mismatch")
    ref_path = args.output / "reference.json"
    if ref_path.is_file():
        ref = json.loads(ref_path.read_text(encoding="utf-8"))
        if ref["trace"] != traces["reusable"] or ref["total"] != expected:
            raise AssertionError("SimulationRuntime disagrees")
    if traces["reusable"] != EXPECTED["trace"] or expected != EXPECTED["total"]:
        raise AssertionError(("Pinned Python oracle disagrees", traces, expected))

    if args.paired:
        result = startup_costs(directory.parent, directory, driver, library)
        result.update(trace=traces["reusable"], steps=args.steps, cases=args.cases, length=128,
                      random_digest=EXPECTED["random_digest"],
                      trials=paired_trials(directory, library, pairs, args))
        return result
    records = []
    rng = random.Random(601)
    for index in range(args.repeats):
        seed = SEED + index
        table = signals(seed)
        names = ["pure", "batch", "binding", "reusable", "pure_reset", "batch_reset"]
        rng.shuffle(names)
        result = dict(seed=seed, order=names)
        totals = {}
        for name in names:
            period = 128 if name.endswith("_reset") else 0
            if name.startswith("pure"):
                elapsed, total = measure_pure(pure, args.steps, period, seed)
            elif name.startswith("batch"):
                elapsed, total = measure_batch(library, args.steps, period, seed)
            else:
                elapsed, total = loop(bound(*pairs[name]), table, args.steps)
            if total != totals.setdefault(str(period), total) or not 0 < total < args.steps:
                raise AssertionError((name, totals, total))
            result[name] = round(elapsed / args.steps, 4)
        result["totals"] = totals
        records.append(result)
    return dict(trace=traces["reusable"], steps=args.steps, trials=records)


def write(destination, data):
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("label")
    parser.add_argument("--compiler", default="auto")
    parser.add_argument("--reference", action="store_true")
    parser.add_argument("--output", type=Path, default=HERE / "results")
    parser.add_argument("--paired", action="store_true")
    parser.add_argument("--cases", type=int, default=16384)
    parser.add_argument("--steps", type=int, default=1048576)
    parser.add_argument("--repeats", type=int, default=7)
    parser.add_argument("--bridge-dir", type=Path, help="Directory with prebuilt lab extensions")
    parser.add_argument("--bridge", help="Use a different compiler to simulate a distributed binding")
    args = parser.parse_args()
    out = args.output / (args.label + ".json")
    result = dict(python=sys.version.split()[0], platform=platform.platform(), machine=platform.machine(),
                  runner=os.environ.get("ImageVersion"), label=args.label)
    if args.reference:
        result.update(reference(args.repeats))
        write(out, result)
        print("SimulationRuntime", round(statistics.median(result["ns"]), 1), "ns/step",
              result["trace"], result["total"])
        return
    # On Windows a loaded DLL cannot be overwritten or unlinked. Each runner is disposable.
    root = Path(tempfile.mkdtemp(prefix="fcstm "))
    directory = root / "native"
    result["configure_ms"] = configure(directory, args.compiler, extra=["-DBUILD_REFERENCE=ON"])
    result.update(identity(directory))
    result["build_ms"] = build(directory)
    digest = check(str(binary(directory)), distinguishing=True)
    if digest != EXPECTED["model"]:
        raise AssertionError("Wrong cold model")
    result["pure_ms"] = build(directory, "pure")
    write(out, result)
    bridge_dir = root / "extensions"
    if args.bridge_dir:
        bridge_dir.mkdir()
        manifest = json.loads((args.bridge_dir / "manifest.json").read_text(encoding="utf-8"))
        result["bridge_compiler"] = manifest["compiler"]
        result["prebuilt"] = True
        for name in ("driver", "direct"):
            path = (args.bridge_dir / manifest[name]).resolve(strict=True)
            (bridge_dir / (name + "-path.txt")).write_text(str(path), encoding="utf-8")
    else:
        result["bridge_configure_ms"] = configure(bridge_dir, args.bridge or args.compiler, extra=[
            "-DBUILD_BINDINGS=ON", "-DPython3_EXECUTABLE:FILEPATH=" + Path(sys.executable).as_posix()])
        result["bridge_compiler"] = identity(bridge_dir)
        result["bridge_build_ms"] = build(bridge_dir, "bindings")
    result.update(compare(directory, bridge_dir, args))
    write(out, result)
    medians = {k: round(statistics.median(row[k] for row in result["trials"]), 2)
               for k in (("pure", "batch", "binding", "reusable", "pure_cases", "batch_cases")
                         if args.paired else ("pure", "batch", "binding", "reusable", "pure_reset", "batch_reset"))}
    print(args.label, result["compiler"], result["selection"], medians, "ns/step", flush=True)


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as error:
        # Show the native build or reference process diagnostic for the failed run.
        print(error.output.decode("utf-8", "replace")[-3500:])
        raise
