#!/usr/bin/env python3
"""Build a 1:1 A4 print layout for checking footprints with real parts.

Run inside the KiCad 9 container. The temporary board is written under
the repository's .tmp directory; the Makefile then plots it to PDF.
"""

from pathlib import Path

import pcbnew

ROOT = Path(__file__).resolve().parent.parent
TMP = ROOT.parent.parent / ".tmp"
OUTPUT = TMP / "print-layout.kicad_pcb"

PAGE_W = 297.0
PAGE_H = 210.0
BOARD_W = 85.0
BOARD_H = 80.0


def mm(value):
    return pcbnew.FromMM(value)


def point(x, y):
    return pcbnew.VECTOR2I_MM(x, y)


def add_text(board, text, x, y, size, thickness=0.18,
             h_align=pcbnew.GR_TEXT_H_ALIGN_LEFT,
             v_align=pcbnew.GR_TEXT_V_ALIGN_CENTER):
    item = pcbnew.PCB_TEXT(board)
    item.SetText(text)
    item.SetPosition(point(x, y))
    item.SetLayer(pcbnew.Dwgs_User)
    item.SetTextSize(pcbnew.VECTOR2I_MM(size, size))
    item.SetTextThickness(mm(thickness))
    item.SetHorizJustify(h_align)
    item.SetVertJustify(v_align)
    board.Add(item)


def add_line(board, x0, y0, x1, y1, width=0.3):
    item = pcbnew.PCB_SHAPE(board)
    item.SetShape(pcbnew.SHAPE_T_SEGMENT)
    item.SetStart(point(x0, y0))
    item.SetEnd(point(x1, y1))
    item.SetLayer(pcbnew.Dwgs_User)
    item.SetWidth(mm(width))
    board.Add(item)


def add_rect(board, x0, y0, x1, y1, width=0.4):
    item = pcbnew.PCB_SHAPE(board)
    item.SetShape(pcbnew.SHAPE_T_RECT)
    item.SetStart(point(x0, y0))
    item.SetEnd(point(x1, y1))
    item.SetLayer(pcbnew.Dwgs_User)
    item.SetWidth(mm(width))
    board.Add(item)


def main():
    board = pcbnew.LoadBoard(str(ROOT / "pico_btkm_selector.kicad_pcb"))

    # Center the board on an A4 landscape page. KiCad plots board Y upward
    # as page Y, so the offset is applied to the board coordinates directly.
    board.Move(pcbnew.VECTOR2I_MM((PAGE_W - BOARD_W) / 2.0,
                                  (PAGE_H - BOARD_H) / 2.0))

    # Page frame.
    add_rect(board, 10.0, 10.0, PAGE_W - 10.0, PAGE_H - 10.0, width=0.5)

    add_text(board, "Pico BTKM Selector - 1:1 Footprint Check",
             16.0, 18.0, 5.0, thickness=0.3)
    add_text(board, "Print on A4 at 100% / actual size. Disable 'fit to page'.",
             16.0, 26.0, 2.8)
    add_text(board, "Check the 50 mm bar with a ruler before placing parts.",
             16.0, 32.0, 2.6)

    add_text(board, "Board outline: 85 x 80 mm", 148.5, 152.0, 3.0,
             h_align=pcbnew.GR_TEXT_H_ALIGN_CENTER)

    checklist = [
        "ORIENTATION",
        "J1/J2 USB-A: opening to top edge",
        "J3 Pico WH: pin 1 = lower left",
        "F1/F2: 5.1 mm inline, non-polar",
        "LED1-4: K = left (square pad)",
        "C9-C11: + = marked side",
        "C1-C5: under the Pico",
        "SW6: pin 1 = square pad",
        "ESD1/ESD2: SOT-23-6 handsolder, pin 1",
        "R/C/SW: non-polar",
        "SMD: ESD only",
    ]
    for index, line in enumerate(checklist):
        add_text(board, line, 200.0, 18.0 + index * 5.0, 2.8,
                 thickness=0.16)

    # Exact 50 mm scale bar.
    bar_y = 185.0
    add_line(board, 16.0, bar_y, 66.0, bar_y, width=0.5)
    for index in range(6):
        x = 16.0 + index * 10.0
        add_line(board, x, bar_y - 3.0, x, bar_y + 3.0, width=0.4)
        label = "0" if index == 0 else f"{index * 10}"
        add_text(board, label, x, bar_y - 6.0, 2.4,
                 h_align=pcbnew.GR_TEXT_H_ALIGN_CENTER)
    add_text(board, "50 mm", 41.0, bar_y + 7.0, 3.0,
             h_align=pcbnew.GR_TEXT_H_ALIGN_CENTER)

    add_text(board, "Ruled line: 50.0 mm. Board: 85.0 x 80.0 mm.",
             16.0, 198.0, 2.4)

    TMP.mkdir(parents=True, exist_ok=True)
    pcbnew.SaveBoard(str(OUTPUT), board)
    print(f"wrote {OUTPUT}")


if __name__ == "__main__":
    main()
