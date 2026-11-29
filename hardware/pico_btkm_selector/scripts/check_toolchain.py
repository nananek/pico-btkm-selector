#!/usr/bin/env python3
"""Check that the container image and Python dependency are pinned."""

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
failures = 0

script = (ROOT / "scripts" / "kicad.sh").read_text(encoding="utf-8")
if "@sha256:" not in script:
    print("UNPINNED kicad.sh default image is not a digest")
    failures += 1

for name in ("requirements.txt", "requirements-qr.txt"):
    requirements = (ROOT / name).read_text(encoding="utf-8")
    for line in requirements.splitlines():
        line = line.strip()
        if line and not line.startswith("#") and "==" not in line:
            print(f"UNPINNED {name}: {line}")
            failures += 1

print("toolchain pins ok" if failures == 0 else "toolchain pin failures")
raise SystemExit(0 if failures == 0 else 1)
