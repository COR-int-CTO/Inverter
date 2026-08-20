from parse_all_components import records, components

c1 = [c for c in components.values() if c["lib_ref"] == "UCC21710QDWQ1"][0]
print("Component:", c1["lib_ref"], c1["location"])

for p in c1["pins"]:
    px = p["x"]
    py = p["y"]
    print(f"Pin {p['pin_num']} ({p['pin_name']}): tip=({px}, {py})")

# Let's inspect all wires within dx=50, dy=50 of pin tips
print("\nNearby wires:")
for r in records:
    if r.get("RECORD") == "27":
        vert_count = int(r.get("LocationCount", 0))
        verts = []
        if vert_count > 0:
            for v in range(1, vert_count + 1):
                vx = float(r.get(f"X{v}", 0))
                vy = float(r.get(f"Y{v}", 0))
                verts.append((vx, vy))
        else:
            x1 = float(r.get("Location.X", 0))
            y1 = float(r.get("Location.Y", 0))
            x2 = float(r.get("Corner.X", x1))
            y2 = float(r.get("Corner.Y", y1))
            verts = [(x1, y1), (x2, y2)]
        
        for p in c1["pins"]:
            tx, ty = p["x"], p["y"]
            for vx, vy in verts:
                if abs(vx - tx) < 5 and abs(vy - ty) < 5:
                    print(f"MATCH: Pin {p['pin_num']} ({p['pin_name']}) at ({tx}, {ty}) matches wire vert ({vx}, {vy}) on wire {verts}")

