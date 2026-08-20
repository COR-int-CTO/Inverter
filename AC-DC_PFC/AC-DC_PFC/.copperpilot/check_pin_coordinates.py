from parse_all_components import records, components

c29 = [c for c in components.values() if c["lib_ref"] == "UCC21710QDWQ1"][0]
print("Comp 29 Location:", c29["location"])

print(f"Found {len(c29['pins'])} pins for Comp 29:")
for p in c29['pins']:
    print(f"  Pin {p['pin_num']:<3} {p['pin_name']:<10} Loc=({p['x']}, {p['y']})")

print("\nWires near Comp 29:")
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
        
        if any(5300 <= v[0] <= 5600 and 4800 <= v[1] <= 5200 for v in verts):
            print(f"  Wire: {verts}")

print("\nPower ports / Ports / NetLabels near Comp 29:")
for r in records:
    if r.get("RECORD") in ["17", "18", "25"]:
        px = float(r.get("Location.X", 0))
        py = float(r.get("Location.Y", 0))
        if 5300 <= px <= 5600 and 4800 <= py <= 5200:
            print(f"  Type {r.get('RECORD')}: Text={r.get('Text') or r.get('Name')} Loc=({px}, {py})")

