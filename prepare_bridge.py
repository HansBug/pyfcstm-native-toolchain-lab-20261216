"""Build the reusable CPython driver in a separate environment. The direct module is a control."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from toolchain import build, configure, identity, binary


def prepare(target, compiler):
    target.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(prefix="build extensions ") as work:
        directory = Path(work) / "extensions"
        data = {"configure_ms": configure(directory, compiler, extra=[
            "-DBUILD_BINDINGS=ON", "-DPython3_EXECUTABLE:FILEPATH=" + Path(sys.executable).as_posix()])}
        data["compiler"] = identity(directory)
        data["build_ms"] = build(directory, "bindings")
        for name in ("driver", "direct"):
            path = binary(directory, name)
            shutil.copyfile(path, target / path.name)
            data[name] = path.name
        (target / "manifest.json").write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
        print(data)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--compiler", default="auto")
    args = parser.parse_args()
    try:
        prepare(args.directory, args.compiler)
    except subprocess.CalledProcessError as error:
        # A missing Python header or module link error needs the real build diagnostic.
        print(error.output.decode("utf-8", "replace")[-2300:])
        raise
