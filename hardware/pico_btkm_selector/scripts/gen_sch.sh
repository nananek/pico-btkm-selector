#!/bin/sh
set -eu

HERE=$(cd "$(dirname "$0")/.." && pwd)
VENV=${KICAD_SCH_VENV:-"$HERE/.venv"}
SYMBOLS=${KICAD_SYMBOL_DIR:-/usr/share/kicad/symbols}

if [ ! -x "$VENV/bin/python" ]; then
    python3 -m venv "$VENV"
    "$VENV/bin/pip" install -r "$HERE/requirements.txt"
fi

KICAD_SYMBOL_DIR="$SYMBOLS" "$VENV/bin/python" "$HERE/scripts/gen_sch.py"
