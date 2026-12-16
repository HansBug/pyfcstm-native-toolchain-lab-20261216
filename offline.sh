#!/bin/sh
set -eu
umask 077
export HOME=/tmp/home PIP_NO_INDEX=1 PIP_DISABLE_PIP_VERSION_CHECK=1 PYTHONNOUSERSITE=1 PYTHONDONTWRITEBYTECODE=1
export ZIG_GLOBAL_CACHE_DIR=/tmp/zig-global ZIG_LOCAL_CACHE_DIR=/tmp/zig-local
mkdir -p "$HOME"
cd /lab
python -m venv "/tmp/test tools"
py="/tmp/test tools/bin/python"
"$py" -m pip install --no-index --find-links /wheels -q -r requirements.txt
"$py" -m pip check
"$py" -c 'import sys,platform,shutil; print(sys.version, platform.machine(), shutil.which("cc"))'
if [ "$1" = prepare ]; then
    "$py" prepare_bridge.py /out
    exit 0
fi
if [ "$1" = pip-zig-fallback ]; then
    for cc in cc clang gcc zig; do if command -v "$cc"; then exit 1; fi; done
fi
if [ -e /bridge/manifest.json ]; then
    "$py" bench.py auto --output /out --steps 1048576 --repeats 7 --bridge-dir /bridge
else
    "$py" bench.py auto --output /out --steps 1048576 --repeats 7
fi
"$py" -c 'import json,sys; row=json.load(open("/out/auto.json")); assert row["selection"]==sys.argv[1], row' "$1"
