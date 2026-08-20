from parse_all_components import records

print("=== ALL PORTS & POWER OBJECTS IN SENSING AREA (X < 1500) ===")
for r in records:
    rtype = r.get("RECORD")
    if rtype in ["17", "18", "25"]:
        name = r.get("Text") or r.get("Name")
        x = float(r.get("Location.X", 0))
        y = float(r.get("Location.Y", 0))
        if x < 1500:
            print(f"Rec {r['_RECORD_INDEX']:>3} | Type {rtype:>2} | Name={name:<20} | at ({x}, {y}) | Style={r.get('Style')} | IOTYPE={r.get('IOTYPE')}")
