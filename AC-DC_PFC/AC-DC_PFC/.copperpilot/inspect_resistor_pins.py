from parse_all_components import records

print("=== CHECKING R89, R90, R102, R103, R115, R116 AND NEARBY WIRES/PORTS ===")

target_pins = []
for r in records:
    if r.get("RECORD") == "2":
        # Pin
        owner = int(r.get("OwnerIndex", -999))
        x = float(r.get("Location.X", 0))
        y = float(r.get("Location.Y", 0))
        num = r.get("Designator")
        name = r.get("Name")
        if 650 <= x <= 850 and (150 <= y <= 250 or 1050 <= y <= 1180 or 1980 <= y <= 2100):
            target_pins.append((r["_RECORD_INDEX"], owner, num, name, x, y))

for p in target_pins:
    print(f"Pin rec {p[0]}: Owner {p[1]} pin {p[2]} at ({p[4]}, {p[5]})")

# Also check wires with endpoints near these coordinates
print("\n=== WIRES IN THIS REGION ===")
for r in records:
    if r.get("RECORD") == "27":
        # Check coordinates in wire record
        pts = []
        for k in r:
            if k.startswith("Location."):
                pass
        # In Altium SchDoc, RECORD=27 wire has LocationCount and X1, Y1, X2, Y2 or similar
        # Let's print properties of record 27
        # Let's inspect
        pass
