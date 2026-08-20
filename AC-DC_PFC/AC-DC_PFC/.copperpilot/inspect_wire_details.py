from parse_all_components import records

print("=== CHECKING OUT_P and OUT_N CONNECTIONS AND WIRES ===")

ports = []
pins = []
wires = []

for r in records:
    rtype = r.get("RECORD")
    if rtype == "18":
        name = r.get("Name")
        x = float(r.get("Location.X", 0))
        y = float(r.get("Location.Y", 0))
        ports.append((name, x, y, r["_RECORD_INDEX"]))
    elif rtype == "2":
        name = r.get("Name")
        num = r.get("Designator")
        x = float(r.get("Location.X", 0))
        y = float(r.get("Location.Y", 0))
        pins.append((num, name, x, y, r.get("OwnerIndex")))
    elif rtype == "27":
        # Wire
        x1 = float(r.get("Location.X", 0))
        y1 = float(r.get("Location.Y", 0))
        # Segments
        # Let's inspect wire record format
        wires.append(r)

print(f"Total ports: {len(ports)}")
for p in ports:
    print(f"Port {p[0]} at ({p[1]}, {p[2]}) - rec {p[3]}")
