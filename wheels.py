"""Fetch only the pinned PyPI wheels matching a CPU/libc pair for offline Docker trials."""
import csv
import hashlib
from pathlib import Path
import platform
import sys
import urllib.request

target = "linux-%s-%s" % (sys.argv[1], {"aarch64": "arm64", "x86_64": "x86_64"}[platform.machine()])
root = Path(sys.argv[2])
root.mkdir(parents=True, exist_ok=True)
files = 0
with Path("tool-wheels.csv").open(encoding="utf-8") as source:
    for row in csv.DictReader(source):
        if row["platform"] != target:
            continue
        path = root / row["filename"]
        if not path.exists():
            with urllib.request.urlopen(row["url"], timeout=120) as response:
                data = response.read()
            if hashlib.sha256(data).hexdigest() != row["sha256"]:
                raise ValueError("Bad download hash")
            path.write_bytes(data)
        if hashlib.sha256(path.read_bytes()).hexdigest() != row["sha256"]:
            raise ValueError("Bad cached wheel hash")
        files += 1
        print(path.name, path.stat().st_size)
if files != 3:
    raise SystemExit("Missing tool wheels")
