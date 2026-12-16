"""Verify the released pyfcstm template and a missing-toolchain error in a clean environment."""
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

from compiled_simulation import CompiledSimulationFactory, controller_model
from pyfcstm.template import extract_template
from render import render
from toolchain import HERE, zig_binary

if any(shutil.which(x) for x in ("clang", "cc", "gcc", "zig")) or zig_binary():
    raise AssertionError("Expected a clean end-user image")
with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    templates = root / "templates"
    template = Path(extract_template("c", str(templates)))
    if template != templates / "c":
        raise AssertionError(template)
    data = render(root, 4)
Path("/out/render.json").write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
factory = CompiledSimulationFactory(controller_model(), bridge_dir="/bridge")
try:
    factory.prepare()
except subprocess.CalledProcessError as error:
    # CMake must diagnose a missing C toolchain without a Python runtime fallback.
    if b"No usable compiler" not in error.output:
        raise
    print("The missing compiler was diagnosed before any simulation started")
else:
    raise AssertionError("The factory succeeded without a compiler")
