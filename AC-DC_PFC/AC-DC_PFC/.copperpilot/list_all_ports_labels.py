from parse_all_components import records

print("=== ALL PORTS, NET LABELS, POWER PORTS IN SCHEMATIC ===")
for r in records:
    rtype = r.get("RECORD")
    if rtype in ["17", "18", "25"]:
        name = r.get("Text") or r.get("Name")
        x = float(r.get("Location.X", 0))
        y = float(r.get("Location.Y", 0))
        print(f"Type {rtype:<3} Name='{name:<20}' at ({x}, {y})")

