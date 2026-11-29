#!/usr/bin/env python3
"""Deterministic two-layer grid router for the through-hole board.

This is intentionally small and conservative: 0.25 mm grid, 0.2 mm
clearance, 0.5 mm power tracks, 0.25 mm signal tracks, and vias only when
a layer change is useful. GND is a copper zone and is not routed.
"""

from __future__ import annotations

from collections import deque
import heapq
import math
from pathlib import Path
import sys

import pcbnew

sys.path.insert(0, str(Path(__file__).resolve().parent))
import design

GRID_MM = 0.25
NX = int(design.BOARD_WIDTH_MM / GRID_MM) + 1
NY = int(design.BOARD_HEIGHT_MM / GRID_MM) + 1
LAYERS = (pcbnew.F_Cu, pcbnew.B_Cu)
NCELLS = NX * NY * 2

BOARD_POLYGON = [
    (0.0, 0.0),
    (design.BOARD_WIDTH_MM, 0.0),
    (design.BOARD_WIDTH_MM, design.BOARD_HEIGHT_MM),
    (0.0, design.BOARD_HEIGHT_MM),
    (0.0, 50.0),
    (5.0, 50.0),
    (5.0, 42.0),
    (0.0, 42.0),
]
EDGE_CLEARANCE = 0.5
PAD_HALO = 0.45
VIA_PAD = 0.5
VIA_COST = 1.5
SIGNAL_OCC = 0.6
POWER_OCC = 0.8
VIA_OCC = 0.8
KEEPOUT_X = 70.0
MOUNTING_HOLES = [(5.0, 5.0), (80.0, 5.0), (5.0, 75.0), (80.0, 75.0)]
MOUNTING_RADIUS = 3.2 / 2.0 + PAD_HALO


def logical_net(name):
    return name[1:] if name.startswith("/") else name


def ix_of(x):
    return int(round(x / GRID_MM))


def iy_of(y):
    return int(round(y / GRID_MM))


def cell_index(ix, iy, layer):
    return layer * NX * NY + iy * NX + ix


def index_xy(idx):
    layer = idx // (NX * NY)
    rem = idx % (NX * NY)
    return rem % NX, rem // NX, layer


def inside(polygon, x, y):
    inside_flag = False
    for i in range(len(polygon)):
        x1, y1 = polygon[i]
        x2, y2 = polygon[(i + 1) % len(polygon)]
        if (y1 > y) != (y2 > y):
            xinters = (y - y1) * (x2 - x1) / (y2 - y1) + x1
            if x < xinters:
                inside_flag = not inside_flag
    return inside_flag


def point_segment_distance(px, py, x1, y1, x2, y2):
    dx = x2 - x1
    dy = y2 - y1
    if dx == 0.0 and dy == 0.0:
        return math.hypot(px - x1, py - y1)
    t = ((px - x1) * dx + (py - y1) * dy) / (dx * dx + dy * dy)
    t = max(0.0, min(1.0, t))
    return math.hypot(px - (x1 + t * dx), py - (y1 + t * dy))


def build_base_blocked():
    blocked = bytearray(NCELLS)
    for iy in range(NY):
        y = iy * GRID_MM
        for ix in range(NX):
            x = ix * GRID_MM
            if x >= KEEPOUT_X:
                blocked[cell_index(ix, iy, 0)] = 1
                blocked[cell_index(ix, iy, 1)] = 1
                continue
            # The Pico footprint's own antenna keepout. It is rotated with
            # the socket to x=60.4..69.4, y=38.9..52.9.
            if 59.8 <= x <= 70.0 and 37.8 <= y <= 54.5:
                blocked[cell_index(ix, iy, 0)] = 1
                blocked[cell_index(ix, iy, 1)] = 1
                continue
            if not inside(BOARD_POLYGON, x, y):
                blocked[cell_index(ix, iy, 0)] = 1
                blocked[cell_index(ix, iy, 1)] = 1
                continue
            near_edge = False
            for i in range(len(BOARD_POLYGON)):
                x1, y1 = BOARD_POLYGON[i]
                x2, y2 = BOARD_POLYGON[(i + 1) % len(BOARD_POLYGON)]
                if point_segment_distance(x, y, x1, y1, x2, y2) < EDGE_CLEARANCE:
                    near_edge = True
                    break
            if near_edge:
                blocked[cell_index(ix, iy, 0)] = 1
                blocked[cell_index(ix, iy, 1)] = 1
                continue

    for hx, hy in MOUNTING_HOLES:
        x0 = int((hx - MOUNTING_RADIUS) / GRID_MM) - 1
        x1 = int((hx + MOUNTING_RADIUS) / GRID_MM) + 1
        y0 = int((hy - MOUNTING_RADIUS) / GRID_MM) - 1
        y1 = int((hy + MOUNTING_RADIUS) / GRID_MM) + 1
        for iy in range(max(0, y0), min(NY, y1 + 1)):
            for ix in range(max(0, x0), min(NX, x1 + 1)):
                if math.hypot(ix * GRID_MM - hx, iy * GRID_MM - hy) <= MOUNTING_RADIUS:
                    blocked[cell_index(ix, iy, 0)] = 1
                    blocked[cell_index(ix, iy, 1)] = 1
    return blocked


def build_via_blocked(pads, base):
    blocked = bytearray(base)
    for _, pad in pads:
        x0, x1, y0, y1 = pad_cells(pad, VIA_PAD)
        for iy in range(y0, y1 + 1):
            row = iy * NX
            for ix in range(x0, x1 + 1):
                blocked[row + ix] = 1
                blocked[NX * NY + row + ix] = 1
    return blocked


def pad_cells(pad, halo):
    box = pad.GetBoundingBox()
    x0 = pcbnew.ToMM(box.GetLeft()) - halo
    x1 = pcbnew.ToMM(box.GetRight()) + halo
    y0 = pcbnew.ToMM(box.GetTop()) - halo
    y1 = pcbnew.ToMM(box.GetBottom()) + halo
    return (
        max(0, int(math.floor(x0 / GRID_MM))),
        min(NX - 1, int(math.ceil(x1 / GRID_MM))),
        max(0, int(math.floor(y0 / GRID_MM))),
        min(NY - 1, int(math.ceil(y1 / GRID_MM))),
    )


def pad_center_cell(pad):
    x = pcbnew.ToMM(pad.GetPosition().x)
    y = pcbnew.ToMM(pad.GetPosition().y)
    return ix_of(x), iy_of(y)


def pad_layer_indexes(pad):
    layers = []
    if pad.IsOnLayer(pcbnew.F_Cu):
        layers.append(0)
    if pad.IsOnLayer(pcbnew.B_Cu):
        layers.append(1)
    return layers or [0, 1]


def nearest_free(candidates, blocked, occ, owner):
    best = None
    for ix, iy, layer in candidates:
        if ix < 0 or iy < 0 or ix >= NX or iy >= NY:
            continue
        idx = cell_index(ix, iy, layer)
        if blocked[idx] or (occ[idx] != 0 and occ[idx] != owner):
            continue
        best = (ix, iy, layer)
        break
    return best


def heuristic(ix, iy, goals):
    return min(abs(ix - gx) + abs(iy - gy) for gx, gy in goals) * GRID_MM


def find_path(start_cells, goal_cells, blocked, via_blocked, occ, owner):
    goals = {(gx, gy) for gx, gy, _ in goal_cells}
    goal_index = {cell_index(gx, gy, layer): (gx, gy)
                  for gx, gy, layer in goal_cells}
    start_cells = [s for s in start_cells
                   if not blocked[cell_index(s[0], s[1], s[2])] and
                   (occ[cell_index(s[0], s[1], s[2])] == 0 or
                    occ[cell_index(s[0], s[1], s[2])] == owner)]
    if not start_cells or not goals:
        return None

    dist = [float("inf")] * NCELLS
    prev = [-1] * NCELLS
    queue = []
    for start in start_cells:
        idx = cell_index(*start)
        dist[idx] = 0.0
        heapq.heappush(queue, (heuristic(start[0], start[1], goals), 0.0, idx))

    directions = [
        (1, 0, 1.0), (-1, 0, 1.0), (0, 1, 1.0), (0, -1, 1.0),
        (1, 1, 1.4142), (1, -1, 1.4142), (-1, 1, 1.4142), (-1, -1, 1.4142),
    ]

    while queue:
        _, cost, idx = heapq.heappop(queue)
        if cost != dist[idx]:
            continue
        if idx in goal_index:
            path = []
            while idx != -1:
                path.append(index_xy(idx))
                idx = prev[idx]
            path.reverse()
            return path

        ix, iy, layer = index_xy(idx)
        for dx, dy, step in directions:
            nx = ix + dx
            ny = iy + dy
            if nx < 0 or ny < 0 or nx >= NX or ny >= NY:
                continue
            nidx = cell_index(nx, ny, layer)
            if blocked[nidx] or (occ[nidx] != 0 and occ[nidx] != owner):
                continue
            if dx != 0 and dy != 0:
                if blocked[cell_index(ix + dx, iy, layer)] or \
                   blocked[cell_index(ix, iy + dy, layer)]:
                    continue
                if (occ[cell_index(ix + dx, iy, layer)] not in (0, owner)) or \
                   (occ[cell_index(ix, iy + dy, layer)] not in (0, owner)):
                    continue
            new_cost = cost + step * GRID_MM
            if new_cost + 1e-9 < dist[nidx]:
                dist[nidx] = new_cost
                prev[nidx] = idx
                heapq.heappush(
                    queue,
                    (new_cost + heuristic(nx, ny, goals), new_cost, nidx),
                )

        # A via is expensive and only on a free cell.
        other = 1 - layer
        nidx = cell_index(ix, iy, other)
        vidx = iy * NX + ix
        if not via_blocked[vidx] and not blocked[nidx] and \
                (occ[nidx] == 0 or occ[nidx] == owner):
            new_cost = cost + VIA_COST
            if new_cost + 1e-9 < dist[nidx]:
                dist[nidx] = new_cost
                prev[nidx] = idx
                heapq.heappush(
                    queue,
                    (new_cost + heuristic(ix, iy, goals), new_cost, nidx),
                )
    return None


def seg_cells(x1, y1, x2, y2, radius):
    x0 = int(math.floor((min(x1, x2) - radius) / GRID_MM)) - 1
    x3 = int(math.ceil((max(x1, x2) + radius) / GRID_MM)) + 1
    y0 = int(math.floor((min(y1, y2) - radius) / GRID_MM)) - 1
    y3 = int(math.ceil((max(y1, y2) + radius) / GRID_MM)) + 1
    for iy in range(max(0, y0), min(NY, y3 + 1)):
        for ix in range(max(0, x0), min(NX, x3 + 1)):
            if point_segment_distance(ix * GRID_MM, iy * GRID_MM,
                                      x1, y1, x2, y2) <= radius:
                yield ix, iy


class Router:
    def __init__(self, board):
        self.board = board
        self.base = build_base_blocked()
        self.occ = bytearray(NCELLS)
        self.via_blocked = None
        self.net_ids = {}
        self.net_pads = {}
        self.all_pads = []
        self.via_positions = set()
        for net in board.GetNetsByName().values():
            name = net.GetNetname()
            if not name:
                continue
            self.net_ids[name] = len(self.net_ids) + 1
        for footprint in board.GetFootprints():
            for pad in footprint.Pads():
                name = pad.GetNetname()
                self.all_pads.append((name, pad))
                if name:
                    self.net_pads.setdefault(name, []).append(pad)

    def build_via_grid(self):
        self.via_blocked = build_via_blocked(self.all_pads, self.base)

    def blocked_for(self, net_name, pad_halo=PAD_HALO):
        blocked = bytearray(self.base)
        owner = self.net_ids[net_name]
        for other, pad in self.all_pads:
            if other == net_name:
                continue
            x0, x1, y0, y1 = pad_cells(pad, pad_halo)
            for iy in range(y0, y1 + 1):
                row = iy * NX
                for ix in range(x0, x1 + 1):
                    blocked[row + ix] = 1
                    blocked[NX * NY + row + ix] = 1
        return blocked, owner

    def mark_segment(self, layer, x1, y1, x2, y2, radius, owner):
        base = layer * NX * NY
        for ix, iy in seg_cells(x1, y1, x2, y2, radius):
            idx = base + iy * NX + ix
            if self.occ[idx] == 0:
                self.occ[idx] = owner

    def add_track(self, layer, x1, y1, x2, y2, width, net):
        if abs(x1 - x2) < 1e-6 and abs(y1 - y2) < 1e-6:
            return
        track = pcbnew.PCB_TRACK(self.board)
        track.SetLayer(layer)
        track.SetStart(pcbnew.VECTOR2I_MM(x1, y1))
        track.SetEnd(pcbnew.VECTOR2I_MM(x2, y2))
        track.SetWidth(pcbnew.FromMM(width))
        track.SetNet(net)
        self.board.Add(track)

    def stitch_gnd(self):
        net = self.board.FindNet("/GND")
        if net is None:
            return 0
        owner = self.net_ids.get("/GND")
        # Layout-specific points that connect the F.Cu/B.Cu plane islands
        # left by the routed signal traces.
        candidates = [
            (8.0, 24.0),
            (42.5, 8.0),
            (20.0, 40.0),
            (10.0, 20.0),
            (35.0, 20.0),
            (32.0, 10.0),
            (31.0, 6.5),
            (45.0, 40.0),
            (45.0, 60.0),
            (19.0, 20.0),
        ]
        added = 0
        for x, y in candidates:
            target = None
            for radius in range(0, 10):
                for dx in range(-radius, radius + 1):
                    for dy in range(-radius, radius + 1):
                        ix = ix_of(x + dx * GRID_MM)
                        iy = iy_of(y + dy * GRID_MM)
                        idx = iy * NX + ix
                        if self.base[cell_index(ix, iy, 0)] or \
                                self.base[cell_index(ix, iy, 1)]:
                            continue
                        if self.via_blocked[idx]:
                            continue
                        if self.occ[idx] or self.occ[NX * NY + idx]:
                            continue
                        target = (ix, iy)
                        break
                    if target:
                        break
                if target:
                    break
            if target:
                self.add_via(target[0], target[1], net, owner)
                added += 1
        return added

    def add_via(self, ix, iy, net, owner):
        x = ix * GRID_MM
        y = iy * GRID_MM
        key = (ix, iy, net.GetNetname())
        if key in self.via_positions:
            return
        self.via_positions.add(key)
        via = pcbnew.PCB_VIA(self.board)
        via.SetPosition(pcbnew.VECTOR2I_MM(x, y))
        via.SetDrill(pcbnew.FromMM(0.3))
        via.SetWidth(pcbnew.FromMM(0.6))
        via.SetLayerPair(pcbnew.F_Cu, pcbnew.B_Cu)
        via.SetNet(net)
        self.board.Add(via)
        for px, py in seg_cells(x, y, x, y, VIA_OCC):
            idx = py * NX + px
            if self.occ[idx] == 0:
                self.occ[idx] = owner
            idx += NX * NY
            if self.occ[idx] == 0:
                self.occ[idx] = owner

    def route(self, net_name):
        pads = self.net_pads.get(net_name, [])
        if len(pads) < 2:
            return True
        net = self.board.FindNet(net_name)
        if net is None:
            print(f"missing net {net_name}")
            return False
        width = design.NET_WIDTH_MM.get(logical_net(net_name), design.DEFAULT_WIDTH_MM)
        radius = POWER_OCC if width >= 0.5 else SIGNAL_OCC
        # 0.3 mm keeps the fine-pitch SOT-23-6 ESD pads reachable from the
        # outside while the DRC still checks the final clearance.
        pad_halo = 0.3
        blocked, owner = self.blocked_for(net_name, pad_halo)

        remaining = list(pads)
        # Start at the Pico pin when the net has one. Ending on a passive leaf
        # avoids having to squeeze back out of a two-pad passive later.
        start_pad = next(
            (pad for pad in remaining
             if pad.GetParentFootprint().GetReference() == "J3"),
            remaining[0],
        )
        remaining.remove(start_pad)
        connected = [start_pad]
        ok = True
        while remaining:
            best = None
            best_dist = 1e9
            for pad in remaining:
                px = pcbnew.ToMM(pad.GetPosition().x)
                py = pcbnew.ToMM(pad.GetPosition().y)
                for source in connected:
                    sx = pcbnew.ToMM(source.GetPosition().x)
                    sy = pcbnew.ToMM(source.GetPosition().y)
                    dist = math.hypot(px - sx, py - sy)
                    if dist < best_dist:
                        best_dist = dist
                        best = (source, pad)
            source, target = best
            sx = pcbnew.ToMM(source.GetPosition().x)
            sy = pcbnew.ToMM(source.GetPosition().y)
            tx = pcbnew.ToMM(target.GetPosition().x)
            ty = pcbnew.ToMM(target.GetPosition().y)

            start_ix, start_iy = pad_center_cell(source)
            goal_ix, goal_iy = pad_center_cell(target)
            start_cells = [(start_ix, start_iy, layer)
                           for layer in pad_layer_indexes(source)]
            goal_cells = [(goal_ix, goal_iy, layer)
                          for layer in pad_layer_indexes(target)]
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    for layer in pad_layer_indexes(target):
                        goal_cells.append((goal_ix + dx, goal_iy + dy, layer))

            path = find_path(start_cells, goal_cells, blocked, self.via_blocked, self.occ, owner)
            if path is not None:
                path = simplify_path(path)
            if path is None:
                print(f"route failed: {net_name} {source.GetParentFootprint().GetReference()}"
                      f".{source.GetNumber()} -> "
                      f"{target.GetParentFootprint().GetReference()}.{target.GetNumber()}"
                      f" start=({sx:.2f},{sy:.2f}) goal=({tx:.2f},{ty:.2f})"
                      f" startblock=({blocked[cell_index(start_ix,start_iy,0)]},"
                      f"{blocked[cell_index(start_ix,start_iy,1)]})"
                      f" goalblock=({blocked[cell_index(goal_ix,goal_iy,0)]},"
                      f"{blocked[cell_index(goal_ix,goal_iy,1)]})"
                      f" occstart=({self.occ[cell_index(start_ix,start_iy,0)]},"
                      f"{self.occ[cell_index(start_ix,start_iy,1)]})"
                      f" occgoal=({self.occ[cell_index(goal_ix,goal_iy,0)]},"
                      f"{self.occ[cell_index(goal_ix,goal_iy,1)]})")
                ok = False
                remaining.remove(target)
                continue

            # Connect the pad centres to the grid path.
            first = path[0]
            last = path[-1]
            self.add_track(LAYERS[first[2]], sx, sy,
                           first[0] * GRID_MM, first[1] * GRID_MM, width, net)
            self.add_track(LAYERS[last[2]], last[0] * GRID_MM,
                           last[1] * GRID_MM, tx, ty, width, net)
            self.mark_segment(first[2], sx, sy,
                              first[0] * GRID_MM, first[1] * GRID_MM,
                              radius, owner)
            self.mark_segment(last[2], last[0] * GRID_MM,
                              last[1] * GRID_MM, tx, ty, radius, owner)

            for a, b in zip(path, path[1:]):
                if a == b:
                    continue
                if a[2] != b[2]:
                    self.add_via(a[0], a[1], net, owner)
                    continue
                x1, y1 = a[0] * GRID_MM, a[1] * GRID_MM
                x2, y2 = b[0] * GRID_MM, b[1] * GRID_MM
                self.add_track(LAYERS[a[2]], x1, y1, x2, y2, width, net)
                self.mark_segment(a[2], x1, y1, x2, y2, radius, owner)

            connected.append(target)
            remaining.remove(target)
        return ok


def simplify_path(path):
    if len(path) < 3:
        return path
    result = [path[0], path[1]]
    for point in path[2:]:
        a = result[-2]
        b = result[-1]
        if a[2] == b[2] == point[2]:
            dx1, dy1 = b[0] - a[0], b[1] - a[1]
            dx2, dy2 = point[0] - b[0], point[1] - b[1]
            if (dx1 * dy2 == dy1 * dx2) and (dx1 * dx2 >= 0) and (dy1 * dy2 >= 0):
                result[-1] = point
                continue
        result.append(point)
    return result


def main():
    root = Path(__file__).resolve().parent.parent
    path = root / "pico_btkm_selector.kicad_pcb"
    board = pcbnew.LoadBoard(str(path))

    for track in list(board.GetTracks()):
        board.Remove(track)

    router = Router(board)
    router.build_via_grid()

    # Power first with wide keepouts, then signals.
    power_nets = {"VBUS_5V", "VBUS_A", "VBUS_B", "+3V3"}
    priority = {
        "/USBA_DP", "/USBA_DM", "/USBB_DP", "/USBB_DM",
        "/USBA_DP_CONN", "/USBA_DM_CONN",
        "/USBB_DP_CONN", "/USBB_DM_CONN",
    }
    order = sorted((name for name in router.net_pads
                    if logical_net(name) != "GND"),
                   key=lambda name: (0 if logical_net(name) in power_nets else 1,
                                     0 if name in priority else 1,
                                     name))
    failures = 0
    for net_name in order:
        if not router.route(net_name):
            failures += 1

    stitched = router.stitch_gnd()
    filler = pcbnew.ZONE_FILLER(board)
    filler.Fill(board.Zones())
    pcbnew.SaveBoard(str(path), board)
    print(f"routed {len(order) - failures} nets, {failures} failures, "
          f"{stitched} GND stitching vias")
    return 0 if failures == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
