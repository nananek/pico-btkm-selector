#!/usr/bin/env python3
"""Validate the JLCPCB fabrication archive contents."""

from pathlib import Path
import sys
import zipfile

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_ZIP = ROOT / "pico_btkm_selector-gerbers.zip"

REQUIRED = {
    "pico_btkm_selector-F_Cu.gtl",
    "pico_btkm_selector-B_Cu.gbl",
    "pico_btkm_selector-F_Silkscreen.gto",
    "pico_btkm_selector-B_Silkscreen.gbo",
    "pico_btkm_selector-F_Mask.gts",
    "pico_btkm_selector-B_Mask.gbs",
    "pico_btkm_selector-Edge_Cuts.gm1",
    "pico_btkm_selector-PTH.drl",
    "pico_btkm_selector-NPTH.drl",
}

FORBIDDEN_SUFFIXES = (".csv", ".pdf", ".png", ".jpg", ".jpeg", ".md", ".txt")


def main() -> int:
    path = Path(sys.argv[1]) if len(sys.argv) > 1 else DEFAULT_ZIP
    if not path.exists():
        print(f"missing fabrication archive: {path}")
        return 1

    with zipfile.ZipFile(path) as archive:
        names = {name for name in archive.namelist() if not name.endswith("/")}

    missing = sorted(REQUIRED - names)
    for name in missing:
        print(f"MISSING {name}")

    for name in sorted(names):
        lower = name.lower()
        if lower.endswith(FORBIDDEN_SUFFIXES) or "bom" in lower or "cpl" in lower:
            print(f"FORBIDDEN {name}")

    print(f"{len(names)} files in {path.name}")
    return 1 if missing or any(
        name.lower().endswith(FORBIDDEN_SUFFIXES) or "bom" in name.lower() or
        "cpl" in name.lower() for name in names
    ) else 0


if __name__ == "__main__":
    raise SystemExit(main())
