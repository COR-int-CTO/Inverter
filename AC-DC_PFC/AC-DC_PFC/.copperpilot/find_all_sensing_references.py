from parse_all_components import records

print("=== CHECKING ALL REFERENCES TO SENSING SIGNALS IN WHOLE SCHEMATIC ===")
for r in records:
    name = r.get("Text") or r.get("Name")
    if name and any(k in name for k in ["SENS", "ZVD", "OUT_P", "OUT_N", "PH_", "REF_", "BIAS"]):
        rtype = r.get("RECORD")
        x = float(r.get("Location.X", 0))
        y = float(r.get("Location.Y", 0))
        print(f"Rec {r['_RECORD_INDEX']:>5} | Type {rtype:>2} | Name='{name:<15}' at ({x}, {y})")
