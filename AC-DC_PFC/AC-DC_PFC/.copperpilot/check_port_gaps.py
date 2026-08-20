from parse_all_components import records

print("=== CHECKING NEARBY PORTS AND WIRES FOR OP-AMP RESISTORS ===")

for r in records:
    if r.get("RECORD") in ["18", "27"]:
        name = r.get("Text") or r.get("Name")
        x = float(r.get("Location.X", 0))
        y = float(r.get("Location.Y", 0))
        if 500 <= x <= 900 and 100 <= y <= 600:
            if r.get("RECORD") == "18":
                print(f"Port '{name}' at ({x}, {y})")

