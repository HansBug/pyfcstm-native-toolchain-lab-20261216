"""Recompute the tables in data/ from archived traces. Python standard library only."""
from collections import defaultdict
import csv
import hashlib
import json
from pathlib import Path
import statistics as stats

ROOT = Path(__file__).resolve().parent
DATA = ROOT / "data"
RAW = DATA / "raw"
EXPECTED = json.loads((ROOT / "expected.json").read_text(encoding="utf-8"))
LABELS = {
    "ubuntu-22.04": "Ubuntu 22.04 x64", "ubuntu-24.04": "Ubuntu 24.04 x64",
    "ubuntu-24.04-arm": "Ubuntu 24.04 ARM64", "macos-15": "macOS 15 ARM64",
    "macos-15-intel": "macOS 15 Intel", "macos-26": "macOS 26 ARM64",
    "windows-2022": "Windows 2022 x64", "windows-2025": "Windows 2025 x64",
    "windows-11-arm": "Windows 11 ARM64",
}


def read(path):
    return json.loads(path.read_text(encoding="utf-8"))


def csv_rows(path):
    with path.open(encoding="utf-8") as stream:
        return list(csv.DictReader(stream))


def export(name, records):
    if not records:
        return
    columns = list(dict.fromkeys(key for row in records for key in row))
    with (DATA / (name + ".csv")).open("w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=columns)
        writer.writeheader()
        for row in records:
            writer.writerow({k: round(v, 5) if isinstance(v, float) else v for k, v in row.items()})


def paired(rows, numerator, denominator, tag):
    ratios = [100 * row[numerator] / row[denominator] for row in rows]
    median = stats.median(ratios)
    total = 100 * sum(row[numerator] for row in rows) / sum(row[denominator] for row in rows)
    return {tag + "_median_pct": median, tag + "_total_pct": total,
            tag + "_min_pct": min(ratios), tag + "_max_pct": max(ratios)}


def metrics(trials):
    suffix = "cases" if "batch_cases" in trials[0] else "reset"
    measures = ["pure", "batch", "binding", "reusable", "pure_" + suffix, "batch_" + suffix]
    output = {key + "_ns": stats.median(t[key] for t in trials) for key in measures}
    output.update(paired(trials, "binding", "reusable", "step"))
    output.update(paired(trials, "pure", "batch", "feedback"))
    output.update(paired(trials, "pure_" + suffix, "batch_" + suffix, suffix))
    return output


def runtimes():
    all_data, pooled = [], []
    pool = defaultdict(list)
    seen = {}
    for group in ("hosts", "first", "repeat", "images", "apple", "windows", "newer", "remote"):
        files = list(sorted((RAW / group).glob("*/*.json")))
        if group == "remote":
            files = [RAW / "remote/sustained.json"]
        for path in files:
            d = read(path)
            if not isinstance(d, dict) or "trials" not in d:
                continue
            assert d["trace"] == EXPECTED["trace"]
            key = path.parent.name
            trials = d["trials"]
            run = d["label"]
            if key.startswith("bench-"):
                key = key[6:]
            if "random_digest" in d:
                assert d["random_digest"] == EXPECTED["random_digest"]
                for t in trials:
                    fingerprint = (t["seed"], d["steps"], d["cases"], d["length"])
                    assert t["hashes"] == seen.setdefault(fingerprint, t["hashes"])
                    assert all(len(pair) == 2 for pair in t["times"].values())
                    for name, samples in t["times"].items():
                        assert abs(t[name] - stats.mean(samples)) < 1e-5
            if group in ("hosts", "first") and run == "auto":
                assert d["selection"] == "system-auto"
                pool[key].append((trials, d))
            row = dict(group=group, system=key, request=run, python=d["python"], decision=d["selection"],
                       compiler=d["id"], version=d["version"], bridge=d["bridge_compiler"]["id"],
                       rounds=len(trials), steps=d["steps"], cases=d.get("cases", ""),
                       copies=2 if "random_digest" in d else 1,
                       setup_ms=d["configure_ms"] + d["build_ms"], **metrics(trials))
            if "load_first_step_ms" in d:
                row["load_ms"] = stats.median(d["load_first_step_ms"])
                row["instance_us"] = stats.median(d["instance_first_step_ns"]) / 1000
            reference = path.with_name("reference.json")
            if reference.exists():
                oracle = read(reference)
                assert oracle["trace"] == EXPECTED["trace"] and oracle["total"] == EXPECTED["total"]
                row["py_ns"] = stats.median(oracle["ns"])
                row["speedup"] = row["py_ns"] / row["reusable_ns"]
            row["source"] = path.relative_to(ROOT).as_posix()
            all_data.append(row)
    for name in LABELS:
        if name not in pool:
            continue
        entries = pool[name]
        batches = [t for trials, d in entries for t in trials]
        assert len(set((d["id"], d["steps"], d["cases"]) for t, d in entries)) == 1
        pooled.append(dict(system=name, compiler=entries[0][1]["id"], runs=len(entries),
                           rounds=len(batches), **metrics(batches)))
    export("runtime", all_data)
    export("defaults", pooled)


def builds():
    runs = []
    for group in ("build", "single"):
        for path in sorted((RAW / group).glob("*/*.json")):
            d = read(path)
            ts = d["trials"]
            assert all(t["digest"] == EXPECTED[t["variant"]] for t in ts)
            row = dict(group=group, system=path.parent.name[len(group) + 1:], request=d["label"],
                       compiler=d["id"], version=d["version"], rounds=len(ts))
            if group == "single":
                ids = [v for t in ts for v in t["markers"].values()]
                assert len(ids) == len(set(ids)) == 4 * len(ts)
                keys = ("direct", "model", "single", "generated")
            else:
                row["first_config_ms"] = d["setup_ms"]
                row["first_build_ms"] = d["init_ms"]
                row["first_total_ms"] = d["setup_ms"] + d["init_ms"]
                row.update(paired(ts, "retained", "pure", "over_pure"))
                keys = ("direct", "retained", "pure", "fresh", "configure", "fresh_build")
            for key in keys:
                row[key + "_ms"] = stats.median(t[key] for t in ts)
                if key not in ("direct", "configure", "fresh_build"):
                    row.update(paired(ts, key, "direct", key))
            row["source"] = path.relative_to(ROOT).as_posix()
            runs.append(row)
    export("build", runs)


def interface():
    records = []
    for group in ("api", "package", "remote"):
        files = sorted((RAW / group).glob("*/interface.json"))
        if group == "remote":
            files = [RAW / "remote/interface.json"]
        for path in files:
            d = read(path)
            assert d["parent_unchanged"] and d["continuity"]["cases"]["digest"] == EXPECTED["random_digest"]
            assert d["steps"] == d["ordinary"] + d["bound"] == 4096 and d["hot_starts"] == 256
            row = dict(group=group, system=path.parent.name, compiler=d["build"]["id"],
                       timing_steps=8192, consistency_steps=d["steps"], hot_starts=d["hot_starts"],
                       invalid_inputs=len(d["unsupported_or_invalid"]),
                       config_build_ms=d["build"]["configure_ms"] + d["build"]["build_ms"])
            for k, samples in d["times_ns"].items():
                row[k + "_ns"] = stats.median(samples)
            row["cycle_gain"] = row["cycle_python_ns"] / row["cycle_compiled_ns"]
            row["binding_gain"] = row["cycle_python_ns"] / row["bound_ns"]
            f = path.with_name("render.json")
            if f.exists():
                render = read(f)
                row["parse_ms"] = stats.median(t["parse_ms"] for t in render)
                row["render_ms"] = stats.median(t["render_ms"] for t in render)
            row["source"] = path.relative_to(ROOT).as_posix()
            records.append(row)
    export("interface", records)


def compilers():
    records = []
    for group in ("selection", "windows", "newer"):
        for path in sorted((RAW / group).glob("*/*.json")):
            data = read(path)
            if "cases" not in data or not isinstance(data["cases"], dict):
                continue
            for key, case in data["cases"].items():
                ok = case.get("digest") == EXPECTED["model"]
                if group == "selection" and not ok:
                    assert key == "gcc-path" and "windows-11-arm" in str(path)
                    assert "Target does not match" in case["detail"]
                records.append(dict(group=group, system=path.parent.name, mode=path.stem,
                                    request=key, passed=int(ok), id=case.get("id"), version=case.get("version"),
                                    decision=case.get("selection"), compiler=case.get("compiler"),
                                    argument=case.get("arg1"), configure_ms=case.get("configure_ms"),
                                    build_ms=case.get("build_ms"),
                                    source=path.relative_to(ROOT).as_posix()))
    export("selection", records)


def cold():
    rows = []
    for path in sorted((RAW / "cold").glob("*/cold.json")):
        d = read(path)
        trials = [{key: t[key]["total_ms"] for key in ("cmake", "plain", "shared")} for t in d["trials"]]
        assert len(trials) == 3
        assert all(len({t["order"][i] for t in d["trials"]}) == 3 for i in range(3))
        row = dict(system=path.parent.name[5:], zig=d["zig"], rounds=len(trials))
        for key in ("plain", "shared", "cmake"):
            row[key + "_ms"] = stats.median(t[key] for t in trials)
        row.update(paired(trials, "cmake", "plain", "over_plain"))
        row.update(paired(trials, "cmake", "shared", "over_shared"))
        row["source"] = path.relative_to(ROOT).as_posix()
        rows.append(row)
    export("cold", rows)


def quick():
    rows = []
    for path in sorted((RAW / "quick").glob("*/quick.json")) + [RAW / "remote/quick.json"]:
        if not path.is_file():
            continue
        d = read(path)
        t = d["trials"]
        assert len(t) == 4 and sum(r["order"][0] == "direct" for r in t) == 2
        pairs = [dict(direct=r["direct"]["total_ms"], cmake=r["generated"]["total_ms"]) for r in t]
        mode = t[0]["generated"]["selection"]
        assert all(r["generated"]["selection"] == mode for r in t)
        name = path.parent.name[6:] if path.parent.name.startswith("quick-") else "remote-slim"
        rows.append(dict(system=name, zig=d["zig"], selection=mode, rounds=len(t),
                         direct_ms=stats.median(r["direct"] for r in pairs),
                         cmake_ms=stats.median(r["cmake"] for r in pairs),
                         config_ms=stats.median(r["generated"]["configure_ms"] for r in t),
                         **paired(pairs,"cmake","direct","over_direct"),source=path.relative_to(ROOT).as_posix()))
    export("quick", rows)


def wheels():
    grouped = defaultdict(dict)
    for row in csv_rows(ROOT / "tool-wheels.csv"):
        grouped[row["platform"]][row["package"]] = row
    records = []
    for name, tools in grouped.items():
        row = dict(platform=name, version=tools["ziglang"]["version"])
        for kind, tool in tools.items():
            row[kind + "_MB"] = int(tool["download_bytes"]) / 1e6
        row["native_MB"] = row["cmake_MB"] + row["ninja_MB"]
        row["compiled_MB"] = row["native_MB"] + row["ziglang_MB"]
        row["extracted_MiB"] = sum(int(t["extracted_bytes"]) for t in tools.values()) / 2**20
        records.append(row)
    export("dependencies", records)


if __name__ == "__main__":
    for line in (DATA / "SHA256SUMS").read_text(encoding="utf-8").splitlines():
        digest, path = line.split("  ", 1)
        assert hashlib.sha256((DATA / path).read_bytes()).hexdigest() == digest, path
    for action in (runtimes, builds, interface, compilers, wheels, cold, quick):
        action()
    print("Verified artifacts and recomputed CSV tables")
