"""Measure monotonic and thread CPU time for the same deliberately longer repetitions.

Run in a disposable benchmark copy, never against a source checkout. Keep the
ordinary release samples and this supplementary diagnostic profile separate.
"""
import sys
import csv
import statistics
from pathlib import Path

root = Path("benchmarks/simulation")
assert not Path(".git").exists() and not Path("pyfcstm").exists()
if "probe" in sys.argv:
    count, nticks = 1, 1 << 15
else:
    count, nticks = 9, 1 << 20

def patch(file, *edits):
    path = root / file
    source = path.read_text(encoding="utf-8")
    for pair in edits:
        old, new = pair[:2]
        assert source.count(old) == (pair[2] if len(pair) > 2 else 1), old
        source = source.replace(old, new)
    path.write_text(source, encoding="utf-8")

patch("replay.c.j2",
      ("static void *read_items", r"""static uint64_t cpu_ns(void)
{
#ifdef _WIN32
    FILETIME create, exit, kernel, user;
    ULARGE_INTEGER k, u;
    if (!GetThreadTimes(GetCurrentThread(), &create, &exit, &kernel, &user)) abort();
    k.LowPart = kernel.dwLowDateTime;
    k.HighPart = kernel.dwHighDateTime;
    u.LowPart = user.dwLowDateTime;
    u.HighPart = user.dwHighDateTime;
    return 100ull * (k.QuadPart + u.QuadPart);
#else
    struct timespec ts;
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts) != 0) abort();
    return (uint64_t)ts.tv_sec * 1000000000ULL + ts.tv_nsec;
#endif
}

static void *read_items"""),
      ("uint64_t elapsed;", "uint64_t elapsed, cpu;"),
      ("    elapsed = nanos();", "    cpu = cpu_ns();\n    elapsed = nanos();"),
      ("    fwrite(&elapsed", "    cpu = cpu_ns() - cpu;\n    fwrite(&cpu, sizeof(cpu), 1, stdout);\n    fwrite(&elapsed"))

clock = ("from time import perf_counter_ns","from time import perf_counter_ns, thread_time_ns")
patch("run.py", clock,
      ("    last = 0\n    start = perf_counter_ns()\n    for index in range(count):", "    last = 0\n    before = thread_time_ns()\n    start = perf_counter_ns()\n    for index in range(count):"),
      ("    return perf_counter_ns() - start, last\n\n\ndef ordinary", "    elapsed = perf_counter_ns() - start\n    drive.cpu = thread_time_ns() - before\n    return elapsed, last\n\n\ndef ordinary"),
      ("            values = {}", '            values = {}\n            cpu = {"A": [], "B": []}'),
      ("                values.setdefault", "                cpu[mark].append(drive.cpu)\n                values.setdefault"),
      ('                       reference_a=values', '''                       cpu_reference_a=cpu["A"][0], cpu_reference_b=cpu["A"][1],
                       cpu_candidate_a=cpu["B"][0], cpu_candidate_b=cpu["B"][1],
                       reference_a=values'''))
patch("run_batch.py", clock, ("result.stdout[8:]","result.stdout[16:]"),
      ('        return struct.unpack("@Q", result.stdout[:8])[0]', '        self.cpu, wall = struct.unpack("@QQ", result.stdout[:16])\n        return wall'),
      ('        executable_a = table.standalone(exe, repeat)','        executable_a = table.standalone(exe, repeat)\n        cpu = {"A": [], "B": []}\n        cpu_standalone_a = table.cpu'),
      *[(' '*n+'start = perf_counter_ns()\n'+' '*n+nextline,
         ' '*n+'before = thread_time_ns()\n'+' '*n+'start = perf_counter_ns()\n'+' '*n+nextline) for n,nextline in [(16,"for _ in range(repeat):"),(24,"result = runtime.run_many("),(20,"for _ in range(repeat):")]],
      *[('\n'+' '*n+'elapsed = perf_counter_ns() - start\n',
         '\n'+' '*n+'elapsed = perf_counter_ns() - start\n'+' '*n+'cpu[mark].append(thread_time_ns() - before)\n') for n in (16,24,20)],
      ('                   pack_ns=pack_ns, verify_ns=read_ns,', '''                   cpu_reference_a=cpu["A"][0], cpu_reference_b=cpu["A"][1],
                   cpu_candidate_a=cpu["B"][0], cpu_candidate_b=cpu["B"][1],
                   cpu_standalone_a=cpu_standalone_a, cpu_standalone_b=table.cpu,
                   pack_ns=pack_ns, verify_ns=read_ns,'''))
from benchmarks.simulation import suite, workloads, report
workloads.PROFILES['dual-clock'] = (1, count, nticks)
out = Path('dual').resolve()
suite.run('dual-clock', out, None)
rows=[]
for kind in ("feedback", "replay"):
    source, = out.glob(kind+'-*.csv')
    for row in report.read_csv(source):
        assert row["reference_digest"] == row["digest"]
        for label in ('reference', 'candidate') + (() if kind == 'feedback' else ('standalone',)):
            for side in ('a','b'):
                key = label+'_'+side
                wall, cpu = int(row[key]), int(row['cpu_'+key])
                rows.append(dict(model=row['model'], mode=row['kind'], workload=row['workload'],
                                 pair=row['pair'], role=label, side=side,wall=wall,cpu=cpu,wait=wall-cpu))
assert len(rows) == count * (5 * 4 + 25 * 6)
report.write_csv(out / "clocks.csv", iter(rows))
for label in ("candidate","reference","standalone"):
    fractions = [r["cpu"]/r["wall"] for r in rows if r["role"]==label]
    print("CPU fraction",label,len(fractions),min(fractions),statistics.median(fractions),max(fractions))
