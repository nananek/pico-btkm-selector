#!/usr/bin/env python3
"""Generate the placed, un-routed KiCad PCB from design.py.

Run inside the KiCad 9 container, because it imports pcbnew.
"""

from pathlib import Path
import json
import sys

import pcbnew

sys.path.insert(0, str(Path(__file__).resolve().parent))
import design

FOOTPRINT_ROOT = Path("/usr/share/kicad/footprints")


def mm(value):
    return pcbnew.FromMM(value)


def point(x, y):
    return pcbnew.VECTOR2I_MM(x, y)


def load_footprint(fpid):
    library, name = fpid.split(":", 1)
    path = FOOTPRINT_ROOT / f"{library}.pretty"
    footprint = pcbnew.FootprintLoad(str(path), name)
    if footprint is None:
        raise RuntimeError(f"footprint not found: {fpid}")
    footprint.SetFPID(pcbnew.LIB_ID(library, name))
    return footprint


def add_edge(board, x1, y1, x2, y2):
    segment = pcbnew.PCB_SHAPE(board)
    segment.SetShape(pcbnew.SHAPE_T_SEGMENT)
    segment.SetStart(point(x1, y1))
    segment.SetEnd(point(x2, y2))
    segment.SetLayer(pcbnew.Edge_Cuts)
    segment.SetWidth(mm(0.1))
    board.Add(segment)


def add_outline(board):
    # 100 x 100 mm square with a cable relief notch on the left edge.
    path = [
        (0.0, 0.0),
        (design.BOARD_WIDTH_MM, 0.0),
        (design.BOARD_WIDTH_MM, design.BOARD_HEIGHT_MM),
        (0.0, design.BOARD_HEIGHT_MM),
        (0.0, 50.0),
        (5.0, 50.0),
        (5.0, 42.0),
        (0.0, 42.0),
        (0.0, 0.0),
    ]
    for start, end in zip(path, path[1:]):
        add_edge(board, start[0], start[1], end[0], end[1])


def add_text(board, text, x, y, size=1.0, layer=pcbnew.F_SilkS,
             rotation=0.0, mirrored=False):
    item = pcbnew.PCB_TEXT(board)
    item.SetText(text)
    item.SetPosition(point(x, y))
    item.SetLayer(layer)
    item.SetTextSize(pcbnew.VECTOR2I_MM(size, size))
    item.SetTextThickness(mm(0.15))
    item.SetTextAngleDegrees(rotation)
    item.SetMirrored(mirrored)
    board.Add(item)


def add_silk_rect(board, x0, y0, x1, y1, layer=pcbnew.B_SilkS):
    item = pcbnew.PCB_SHAPE(board)
    item.SetShape(pcbnew.SHAPE_T_RECT)
    item.SetStart(point(x0, y0))
    item.SetEnd(point(x1, y1))
    item.SetLayer(layer)
    item.SetWidth(0)
    item.SetFilled(True)
    board.Add(item)


def add_qr(board, root):
    data = json.loads((root / "qr_repo.json").read_text(encoding="utf-8"))
    rows = data["rows"]
    module = float(data["module_mm"])
    x0, y0 = data["origin_mm"]
    columns = len(rows[0])
    # The QR is on B.SilkS, so mirror it in board coordinates. The back view
    # then shows the normal matrix.
    for row_index, row in enumerate(rows):
        for column, value in enumerate(row):
            if value != "0":
                continue
            bx = x0 + (columns - 1 - column) * module
            by = y0 + row_index * module
            add_silk_rect(board, bx, by, bx + module, by + module)


def add_zone(board, points, layer_set, net=None, keepout=False):
    zone = pcbnew.ZONE(board)
    zone.SetLayerSet(layer_set)
    if net is not None:
        zone.SetNet(net)
    zone.SetIsRuleArea(keepout)
    if keepout:
        zone.SetDoNotAllowCopperPour(True)
        zone.SetDoNotAllowTracks(True)
        zone.SetDoNotAllowVias(True)
        zone.SetDoNotAllowPads(False)
        zone.SetRuleAreaPlacementEnabled(False)
    else:
        zone.SetLocalClearance(mm(design.CLEARANCE_MM))
        zone.SetMinThickness(mm(0.2))
        zone.SetPadConnection(pcbnew.ZONE_CONNECTION_FULL)
        zone.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)

    outline = zone.Outline()
    outline.NewOutline()
    for x, y in points:
        outline.Append(point(x, y))
    board.Add(zone)


def main():
    root = Path(__file__).resolve().parent.parent
    output = root / "pico_btkm_selector.kicad_pcb"

    board = pcbnew.NewBoard(str(output))
    board.SetCopperLayerCount(2)
    settings = board.GetDesignSettings()
    settings.SetBoardThickness(mm(design.BOARD_THICKNESS_MM))
    settings.m_MinClearance = mm(design.CLEARANCE_MM)
    settings.m_TrackMinWidth = mm(0.2)
    settings.m_ViasMinSize = mm(0.6)
    settings.m_ViasMinDrill = mm(0.3)
    settings.m_MinThroughDrill = mm(0.3)
    settings.m_CopperEdgeClearance = mm(0.3)
    settings.m_HoleClearance = mm(0.25)
    settings.m_HoleToHoleMin = mm(0.25)
    settings.m_SilkClearance = mm(0.0)

    add_outline(board)

    nets = {}
    for net_name in design.net_pads():
        pcb_name = "/" + net_name
        net = pcbnew.NETINFO_ITEM(board, pcb_name)
        board.Add(net)
        nets[net_name] = net

    for component in design.COMPONENTS:
        footprint = load_footprint(component["footprint"])
        footprint.SetReference(component["ref"])
        footprint.SetValue(component["value"])
        footprint.SetPosition(point(component["x"], component["y"]))
        footprint.SetOrientationDegrees(component["rot"])
        footprint.Value().SetVisible(False)
        footprint.Reference().SetVisible(False)
        board.Add(footprint)

        for pad in footprint.Pads():
            net_name = component["pins"].get(pad.GetNumber())
            if net_name is not None:
                pad.SetNet(nets[net_name])

    board.BuildListOfNets()

    # Ground plane on the bottom. The right 15 mm strip is a copper keepout
    # around the Pico antenna.
    both_layers = pcbnew.LSET()
    both_layers.AddLayer(pcbnew.F_Cu)
    both_layers.AddLayer(pcbnew.B_Cu)
    front_layer = pcbnew.LSET()
    front_layer.AddLayer(pcbnew.F_Cu)
    add_zone(
        board,
        [(0.5, 0.5),
         (design.BOARD_WIDTH_MM - 0.5, 0.5),
         (design.BOARD_WIDTH_MM - 0.5, design.BOARD_HEIGHT_MM - 0.5),
         (0.5, design.BOARD_HEIGHT_MM - 0.5)],
        front_layer,
        net=nets["GND"],
        keepout=False,
    )
    add_zone(
        board,
        [(70.0, 0.0), (design.BOARD_WIDTH_MM, 0.0),
         (design.BOARD_WIDTH_MM, design.BOARD_HEIGHT_MM),
         (70.0, design.BOARD_HEIGHT_MM)],
        both_layers,
        keepout=True,
    )

    # Silkscreen labels requested by the design.
    add_text(board, "KEYBOARD", 22.0, 17.2)
    add_text(board, "MOUSE", 52.0, 17.2)
    add_text(board, "F1 0.5A", 28.0, 20.5, size=0.9)
    add_text(board, "F2 0.5A", 59.0, 20.5, size=0.9)
    add_text(board, "UART", 11.0, 18.3, size=0.9)
    add_text(board, "SEQ", 2.5, 25.3, size=0.8)
    add_text(board, "MULTI", 2.5, 26.4, size=0.8)
    add_text(board, "USB HOST", 7.0, 46.0, size=0.9, rotation=90)

    # Compact passive legend on the free left side of the front.
    legend = [
        "J3 PICO WH",
        "R1-4 22R",
        "R5-8 15k",
        "R9-12 1k",
        "C1-8 100n",
        "C9,10 10u",
        "C11 100u",
        "F1,2 0.5A",
    ]
    for index, line in enumerate(legend):
        add_text(board, line, 7.0, 59.5 + index * 1.1, size=0.8)

    add_text(board, "USB", 22.0, 75.5, size=0.8)
    for index, x in enumerate([32.0, 42.0, 52.0, 62.0], start=1):
        add_text(board, f"BLE{index}", x, 75.5, size=0.8)
    for index, x in enumerate([32.0, 42.0, 52.0, 62.0], start=1):
        add_text(board, f"LED{index}", x, 66.8, size=0.8)
    add_text(board, "ANTENNA KEEP OUT", 77.0, 72.0, size=0.8)

    # Back side: repository QR and a compact assembly legend.
    add_qr(board, root)
    add_text(board, "github.com/nananek/pico-btkm-selector", 69.0, 15.5,
             size=0.8, layer=pcbnew.B_SilkS, mirrored=True)
    back_legend = [
        "J1,J2 USB-A",
        "J3 PICO WH",
        "J4 UART",
        "SW1 USB PASS",
        "SW2-5 BLE1-4",
        "LED1-4 STATUS",
        "R1-4 22R",
        "R5-8 15k",
        "R9-12 1k",
        "C1-8 100n",
        "C9,10 10u",
        "C11 100u",
        "F1,2 0.5A",
    ]
    for index, line in enumerate(back_legend):
        add_text(board, line, 9.0, 33.0 + index * 1.2, size=0.8,
                 layer=pcbnew.B_SilkS, mirrored=True)
    add_text(board, "Pico BTKM Selector v1", 42.0, 79.0, size=0.8,
             layer=pcbnew.B_SilkS, mirrored=True)

    pcbnew.SaveBoard(str(output), board)
    print(f"wrote {output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
