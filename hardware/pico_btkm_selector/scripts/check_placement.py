#!/usr/bin/env python3
"""Check courtyard overlaps and board bounds without routing."""

from pathlib import Path
import sys

import pcbnew

sys.path.insert(0, str(Path(__file__).resolve().parent))
import design

POWER_NETS = {"/VBUS_5V", "/VBUS_A", "/VBUS_B", "/+3V3", "/GND"}
CONNECTOR_REFS = {"J1", "J2"}
KEEPOUT_X = 70.0
KEEPOUT_ALLOWED = {"J3", "H1", "H2", "H3", "H4"}
# These 100 nF caps sit under the Pico module. The 2x20 socket leaves about
# 8.5 mm under the Pico PCB, so the 2D courtyard check cannot judge them.
UNDER_PICO = {"C1", "C2", "C3", "C4", "C5"}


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
    board_path = (Path(sys.argv[1]) if len(sys.argv) > 1
                  else root / "pico_btkm_selector.kicad_pcb")
    board = pcbnew.LoadBoard(str(board_path))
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

    # The physical board must stay inside the 100 x 100 mm JLCPCB frame.
    edge_box = board.GetBoardEdgesBoundingBox()
    edge_w = pcbnew.ToMM(edge_box.GetWidth())
    edge_h = pcbnew.ToMM(edge_box.GetHeight())
    if not (design.BOARD_WIDTH_MM - 0.1 <= edge_w <= design.BOARD_WIDTH_MM + 0.2 and
            design.BOARD_HEIGHT_MM - 0.1 <= edge_h <= design.BOARD_HEIGHT_MM + 0.2):
        print(f"BOARD_SIZE {edge_w:.2f} x {edge_h:.2f}, "
              f"expected {design.BOARD_WIDTH_MM} x {design.BOARD_HEIGHT_MM}")
        failures += 1

    # Keep every component except the Pico socket and the corner holes out
    # of the right-side antenna keep-out.
    for ref, box in boxes.items():
        if ref in KEEPOUT_ALLOWED:
            continue
        if box[2] > KEEPOUT_X:
            print(f"ANTENNA_KEEPOUT {ref}: right edge {box[2]:.2f} > {KEEPOUT_X}")
            failures += 1

    # The fuses must stay in the back half, away from the front controls.
    for ref in ("F1", "F2"):
        if ref in boxes and boxes[ref][3] > 70.0:
            print(f"FUSE_POSITION {ref}: bottom {boxes[ref][3]:.2f} > 70.0")
            failures += 1

    # Power and ground traces need the 0.5 mm width from the design.
    for track in board.GetTracks():
        net_name = track.GetNetname()
        if net_name not in POWER_NETS or track.Type() == pcbnew.PCB_VIA_T:
            continue
        width = pcbnew.ToMM(track.GetWidth())
        if width < 0.5 - 1e-6:
            print(f"POWER_WIDTH {net_name}: {width:.2f} mm < 0.50 mm")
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
            if ((a == "J3" and b in UNDER_PICO) or
                    (b == "J3" and a in UNDER_PICO)):
                continue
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
