#!/usr/bin/env python3
"""Check courtyard overlaps and board bounds without routing."""

from pathlib import Path
import sys

import pcbnew

sys.path.insert(0, str(Path(__file__).resolve().parent))
import design


def mm(value):
    return pcbnew.ToMM(value)


def bbox_mm(footprint):
    courtyard = footprint.GetCourtyard(pcbnew.F_CrtYd)
    if courtyard.OutlineCount() > 0:
        box = courtyard.BBox()
    else:
        box = footprint.GetBoundingBox(False, False)
    return (mm(box.GetLeft()), mm(box.GetTop()),
            mm(box.GetRight()), mm(box.GetBottom()))


def overlaps(a, b, clearance=0.0):
    ax0, ay0, ax1, ay1 = a
    bx0, by0, bx1, by1 = b
    return not (ax1 + clearance <= bx0 or bx1 + clearance <= ax0 or
                ay1 + clearance <= by0 or by1 + clearance <= ay0)


def main():
    root = Path(__file__).resolve().parent.parent
    board = pcbnew.LoadBoard(str(root / "pico_btkm_selector.kicad_pcb"))
    boxes = {}
    for footprint in board.GetFootprints():
        boxes[footprint.GetReference()] = bbox_mm(footprint)

    failures = 0
    refs = sorted(boxes)

    # The Molex 67643 opening is at local +Y. The footprint is rotated 180
    # degrees so the opening faces the top board edge, where the cables leave.
    for footprint in board.GetFootprints():
        if footprint.GetReference() not in {"J1", "J2"}:
            continue
        angle = footprint.GetOrientationDegrees() % 360.0
        if abs(angle - 180.0) > 0.01:
            print(f"USB_ORIENTATION {footprint.GetReference()}: "
                  f"expected 180 degrees, got {angle:.2f}")
            failures += 1
        # The F.Fab body front is local y=12.99. With 180 degree rotation
        # the front face is at position.y - 12.99. Keep it flush with y=0.
        front_y = pcbnew.ToMM(footprint.GetPosition().y) - 12.99
        if abs(front_y) > 0.05:
            print(f"USB_FLUSH {footprint.GetReference()}: "
                  f"front face at y={front_y:.2f}, expected 0.00")
            failures += 1

    for i, a in enumerate(refs):
        ax0, ay0, ax1, ay1 = boxes[a]
        # J1/J2 are right-angle USB-A connectors. Their plastic nose is
        # allowed to overhang the top edge by up to 1 mm.
        top_allowance = 1.0 if a in {"J1", "J2"} else 0.0
        if ax0 < 0.0 or ay0 < -top_allowance or ax1 > 100.0 or ay1 > 100.0:
            print(f"OUTSIDE {a}: {ax0:.2f} {ay0:.2f} {ax1:.2f} {ay1:.2f}")
            failures += 1
        for b in refs[i + 1:]:
            if overlaps(boxes[a], boxes[b]):
                print(f"OVERLAP {a} / {b}: "
                      f"{boxes[a][0]:.2f},{boxes[a][1]:.2f} "
                      f"{boxes[a][2]:.2f},{boxes[a][3]:.2f} vs "
                      f"{boxes[b][0]:.2f},{boxes[b][1]:.2f} "
                      f"{boxes[b][2]:.2f},{boxes[b][3]:.2f}")
                failures += 1

    print(f"{len(refs)} footprints, {failures} placement failures")
    return 0 if failures == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
