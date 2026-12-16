#!/bin/sh
set -eu
umask 077
export HOME=/tmp/home PIP_NO_INDEX=1 PIP_DISABLE_PIP_VERSION_CHECK=1 PYTHONNOUSERSITE=1 PYTHONDONTWRITEBYTECODE=1
export ZIG_GLOBAL_CACHE_DIR=/tmp/zig-global ZIG_LOCAL_CACHE_DIR=/tmp/zig-local
mkdir -p "$HOME"
cd /lab
python -m venv "/tmp/runtime lab"
py="/tmp/runtime lab/bin/python"
"$py" -m pip install --no-index --find-links /wheels -q pyfcstm==0.8.0 cmake==3.31.10 ninja==1.11.1.4
"$py" -m pip check
if [ "$1" = prepare ]; then
    "$py" prepare_bridge.py /out --only-driver
    exit 0
fi
"$py" check_package.py
"$py" -m pip install --no-index --find-links /wheels -q ziglang==0.15.2
"$py" -m pip check
"$py" -m pip freeze > /out/packages.txt
"$py" interface_check.py --bridge-dir /bridge --output /out
"$py" -c 'import json; report=json.load(open("/out/interface.json")); assert report["build"]["selection"]=="pip-zig-fallback"'
