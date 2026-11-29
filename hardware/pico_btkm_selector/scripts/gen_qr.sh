#!/bin/sh
set -eu

HERE=$(cd "$(dirname "$0")/.." && pwd)
VENV=${KICAD_QR_VENV:-"$HERE/.venv-qr"}

if [ ! -x "$VENV/bin/python" ]; then
    python3 -m venv "$VENV"
    "$VENV/bin/pip" install -r "$HERE/requirements-qr.txt"
fi

"$VENV/bin/python" "$HERE/scripts/gen_qr.py"
