from parse_all_components import records, components
from collections import defaultdict

# Extract all wire segments
wires = []
all_wire_points = set()
for r in records:
    if r.get("RECORD") == "27":
        vert_count = int(r.get("LocationCount", 0))
        verts = []
        if vert_count > 0:
            for v in range(1, vert_count + 1):
                vx = round(float(r.get(f"X{v}", 0)), 2)
                vy = round(float(r.get(f"Y{v}", 0)), 2)
                verts.append((vx, vy))
        else:
            x1 = round(float(r.get("Location.X", 0)), 2)
            y1 = round(float(r.get("Location.Y", 0)), 2)
            x2 = round(float(r.get("Corner.X", x1)), 2)
            y2 = round(float(r.get("Corner.Y", y1)), 2)
            verts = [(x1, y1), (x2, y2)]
        wires.append(verts)
        for v in verts:
            all_wire_points.add(v)

wire_segments = []
for w in wires:
    for i in range(len(w) - 1):
        wire_segments.append((w[i], w[i+1]))

def point_on_segment(px, py, x1, y1, x2, y2, tol=1e-2):
    if min(x1, x2) - tol <= px <= max(x1, x2) + tol and min(y1, y2) - tol <= py <= max(y1, y2) + tol:
        cross = (y2 - y1) * (px - x1) - (x2 - x1) * (py - y1)
        if abs(cross) <= tol * max(1.0, abs(x2 - x1) + abs(y2 - y1)):
            return True
    return False

# Test pins
total_pins = 0
connected_pins = 0
for r in records:
    if r.get("RECORD") == "2":
        total_pins += 1
        px = round(float(r.get("Location.X", 0)), 2)
        py = round(float(r.get("Location.Y", 0)), 2)
        pc = int(r.get("PinConglomerate", 0))
        rot = pc & 0x03
        plen = float(r.get("PinLength", 20))
        if rot == 0: tx, ty = px + plen, py
        elif rot == 1: tx, ty = px, py + plen
        elif rot == 2: tx, ty = px - plen, py
        elif rot == 3: tx, ty = px, py - plen
        
        tx = round(tx, 2)
        ty = round(ty, 2)
        
        # Check if tx, ty touches any wire point or segment
        is_conn = False
        if (tx, ty) in all_wire_points:
            is_conn = True
        else:
            for p1, p2 in wire_segments:
                if point_on_segment(tx, ty, p1[0], p1[1], p2[0], p2[1]):
                    is_conn = True
                    break
        if is_conn:
            connected_pins += 1

print(f"Total Pins: {total_pins}, Connected to wires: {connected_pins} ({connected_pins/total_pins*100:.1f}%)")
