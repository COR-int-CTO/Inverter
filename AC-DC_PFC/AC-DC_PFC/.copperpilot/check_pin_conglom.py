from parse_all_components import records

# Check all pins and their Conglomerate bits and find matching wire endpoints
pin_congloms = {}
for r in records:
    if r.get("RECORD") == "2":
        pc = int(r.get("PinConglomerate", 0))
        rot = pc & 0x03
        plen = float(r.get("PinLength", 20))
        pin_congloms[pc] = rot

print("PinConglomerate values and rot bits (pc & 3):", pin_congloms)
