#!/usr/bin/env python3
"""Check component references and orientation marks on the silkscreen."""

from pathlib import Path
import sys

import pcbnew

sys.path.insert(0, str(Path(__file__).resolve().parent))
import design

ROOT = Path(__file__).resolve().parent.parent


def mm(value):
    return pcbnew.ToMM(value)


def box(item):
    b = item.GetBoundingBox()
    return (mm(b.GetLeft()), mm(b.GetTop()),
            mm(b.GetRight()), mm(b.GetBottom()))


def intersects(a, b):
    return not (a[2] <= b[0] or b[2] <= a[0] or
                a[3] <= b[1] or b[3] <= a[1])


def main():
    board_path = (Path(sys.argv[1]) if len(sys.argv) > 1
                  else ROOT / "pico_btkm_selector.kicad_pcb")
    board = pcbnew.LoadBoard(str(board_path))
    failures = 0

    pads = []
    for footprint in board.GetFootprints():
        for pad in footprint.Pads():
            pads.append((footprint.GetReference(), pad.GetNumber(), box(pad)))

    for footprint in board.GetFootprints():
        ref = str(footprint.GetReference())
        text = footprint.Reference()
        if not text.IsVisible():
            print(f"HIDDEN_REF {ref}")
            failures += 1
            continue
        if text.GetLayer() != pcbnew.F_SilkS:
            print(f"REF_LAYER {ref}: {board.GetLayerName(text.GetLayer())}")
            failures += 1
        ref_box = box(text)
        if (ref_box[0] < 0 or ref_box[1] < 0 or
                ref_box[2] > design.BOARD_WIDTH_MM or
                ref_box[3] > design.BOARD_HEIGHT_MM):
            print(f"REF_OUTSIDE {ref}: {ref_box}")
            failures += 1
        for pad_ref, pad_number, pad_box in pads:
            if intersects(ref_box, pad_box):
                print(f"REF_ON_PAD {ref} over {pad_ref}.{pad_number}")
                failures += 1

    labels = {}
    for drawing in board.GetDrawings():
        if isinstance(drawing, pcbnew.PCB_TEXT):
            value = str(drawing.GetText())
            labels[value] = labels.get(value, 0) + 1
    for label, minimum in (("K", 4), ("A", 4), ("1", 2), ("mUSB", 1)):
        if labels.get(label, 0) < minimum:
            print(f"MISSING_MARK {label}: {labels.get(label, 0)} < {minimum}")
            failures += 1

    for ref in ("F1", "F2"):
        footprint = board.FindFootprintByReference(ref)
        if footprint is None:
            print(f"MISSING_FUSE {ref}")
            failures += 1
            continue
        name = str(footprint.GetFPID().GetLibItemName())
        if "MF-R050" not in name:
            print(f"FUSE_FOOTPRINT {ref}: {name}")
            failures += 1
        ys = {pad.GetPosition().y for pad in footprint.Pads()}
        if len(ys) != 1:
            print(f"FUSE_INLINE {ref}: pads are not on one line")
            failures += 1

    print(f"{len(board.GetFootprints())} references, {failures} failures")
    return 0 if failures == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
