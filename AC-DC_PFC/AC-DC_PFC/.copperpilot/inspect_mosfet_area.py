from altium_netlist_extractor import records

print("=== INSPECTING OBJECTS NEAR MOSFETS (X: 1600..3200, Y: 4200..5200) ===")

for r in records:
    rtype = r.get("RECORD")
    if rtype in ["18", "25", "17", "4"]:
        x = float(r.get("Location.X", 0))
        y = float(r.get("Location.Y", 0))
        if 1600 <= x <= 3300 and 4200 <= y <= 5200:
            print(f"Record {rtype}: Text/Name='{r.get('Text') or r.get('Name')}' at ({x}, {y})")

