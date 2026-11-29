#!/usr/bin/env python3
"""Generate the placed, un-routed KiCad PCB from design.py.

Run inside the KiCad 9 container, because it imports pcbnew.
"""

from pathlib import Path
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
        (100.0, 0.0),
        (100.0, 100.0),
        (0.0, 100.0),
        (0.0, 54.0),
        (5.0, 54.0),
        (5.0, 46.0),
        (0.0, 46.0),
        (0.0, 0.0),
    ]
    for start, end in zip(path, path[1:]):
        add_edge(board, start[0], start[1], end[0], end[1])


def add_text(board, text, x, y, size=1.0, layer=pcbnew.F_SilkS):
    item = pcbnew.PCB_TEXT(board)
    item.SetText(text)
    item.SetPosition(point(x, y))
    item.SetLayer(layer)
    item.SetTextSize(pcbnew.VECTOR2I_MM(size, size))
    item.SetTextThickness(mm(0.15))
    board.Add(item)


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
        [(0.5, 0.5), (84.5, 0.5), (84.5, 99.5), (0.5, 99.5)],
        front_layer,
        net=nets["GND"],
        keepout=False,
    )
    add_zone(
        board,
        [(85.0, 0.0), (100.0, 0.0), (100.0, 100.0), (85.0, 100.0)],
        both_layers,
        keepout=True,
    )

    # Silkscreen labels requested by the design.
    add_text(board, "KEYBOARD", 25.0, 19.1)
    add_text(board, "MOUSE", 55.0, 19.1)
    add_text(board, "F1 0.5A", 24.0, 25.2)
    add_text(board, "F2 0.5A", 54.0, 25.2)
    add_text(board, "UART", 14.0, 20.4)
    add_text(board, "SEQ", 8.0, 28.0)
    add_text(board, "MULTI", 8.0, 29.5)
    add_text(board, "Pico WH", 58.0, 64.5)
    add_text(board, "PASS", 25.0, 90.7)
    add_text(board, "1", 37.0, 90.7)
    add_text(board, "2", 49.0, 90.7)
    add_text(board, "3", 61.0, 90.7)
    add_text(board, "4", 73.0, 90.7)
    for index, x in enumerate([37.0, 49.0, 61.0, 73.0], start=1):
        add_text(board, f"LED{index}", x, 70.3)
    add_text(board, "Pico BTKM Selector v1", 50.0, 98.0)
    add_text(board, "ANTENNA KEEP OUT", 92.5, 75.0, size=0.8)

    pcbnew.SaveBoard(str(output), board)
    print(f"wrote {output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
