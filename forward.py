"""Compiler launcher used only to prove that options and argv survive the trip."""
from pathlib import Path
import subprocess
import sys

if not any("FORWARD_MARKER=1" in arg for arg in sys.argv[2:]):
    raise SystemExit("Lost the compiler option")
Path(sys.argv[1]).touch()
raise SystemExit(subprocess.run(sys.argv[2:], shell=False, timeout=120).returncode)
