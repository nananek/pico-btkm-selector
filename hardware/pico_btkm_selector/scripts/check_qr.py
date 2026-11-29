#!/usr/bin/env python3
"""Check the committed QR matrix without external Python packages."""

from pathlib import Path
import json
import sys

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "scripts"))
import design

failures = 0


def fail(message):
    global failures
    print(message)
    failures += 1


path = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "qr_repo.json"
data = json.loads(path.read_text(encoding="utf-8"))
rows = data.get("rows", [])
if not rows or any(len(row) != len(rows) for row in rows):
    fail("QR matrix is not square")
else:
    quiet = 4
    if len(rows) <= quiet * 2:
        fail("QR matrix too small")
    else:
        for r in range(quiet):
            if set(rows[r]) != {"0"} or set(rows[-1 - r]) != {"0"}:
                fail(f"QR quiet zone row {r} is not clear")
        for row in rows:
            if set(row[:quiet]) != {"0"} or set(row[-quiet:]) != {"0"}:
                fail("QR quiet zone column is not clear")
                break

module = float(data.get("module_mm", 0))
if not 0.3 <= module <= 0.6:
    fail(f"QR module size {module} outside 0.3..0.6 mm")

x, y = data.get("origin_mm", [0, 0])
size = len(rows) * module if rows else 0
if x < 0 or y < 0 or x + size > design.BOARD_WIDTH_MM or y + size > design.BOARD_HEIGHT_MM:
    fail("QR is outside the board")
if data.get("url") != "https://github.com/nananek/pico-btkm-selector":
    fail("QR URL is not the repository URL")

print("qr ok" if failures == 0 else "qr failures")
raise SystemExit(0 if failures == 0 else 1)
