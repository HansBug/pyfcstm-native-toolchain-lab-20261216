"""Measure a new Zig cache, a warmed Zig cache, and an explicitly selected MSVC target."""
import os
from pathlib import Path
import platform
import sysconfig
import tempfile

from bench import write
from probe import attempt
from toolchain import HERE, zig_binary

root = Path(tempfile.mkdtemp(prefix="windows cold "))
cpu = {"win-amd64": "x86_64", "win-arm64": "aarch64"}[sysconfig.get_platform()]
msvc_target = cpu + "-windows-msvc"
cases = {}
for tag, compiler in [
        ("zig-gnu", "zig"),
        ("zig-msvc", (zig_binary(), "cc", "-target", msvc_target, "-O3", "-g0", "-ffp-contract=off")),
        ("llvm", "clang"),
]:
    for index in range(3):
        env = dict(os.environ, ZIG_GLOBAL_CACHE_DIR=str(root / ("global-" + tag)),
                   ZIG_LOCAL_CACHE_DIR=str(root / ("local-" + tag)))
        attempt(cases, tag + "-" + str(index), root, compiler, env=env)
        if "error" in cases[tag + "-" + str(index)]:
            break
    write(HERE / "results" / "startup.json", dict(machine=platform.machine(),
          abi=sysconfig.get_platform(), cases=cases))
if not cases["zig-gnu-0"].get("digest") or not cases["llvm-0"].get("digest"):
    raise SystemExit("The two required Windows compiler controls must run successfully")
