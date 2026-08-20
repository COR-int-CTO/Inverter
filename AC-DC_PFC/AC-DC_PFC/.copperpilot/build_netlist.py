import struct
import math
from collections import defaultdict
from altium_parser import parse_cfbf

streams = parse_cfbf("AC-DC_PFC.SchDoc")
file_header = streams['FileHeader']

def extract_records(data):
    records = []
    idx = 0
    while idx < len(data):
        if idx + 4 <= len(data):
            rec_len = struct.unpack_from("<I", data, idx)[0]
            if 0 < rec_len < 500000 and idx + 4 + rec_len <= len(data):
                chunk = data[idx+4 : idx+4+rec_len]
                if b"|RECORD=" in chunk or chunk.startswith(b"|"):
                    try:
                        text = chunk.decode("utf-8", errors="ignore")
                        records.append((idx, text))
                        idx += 4 + rec_len
                        continue
                    except:
                        pass
        pos = data.find(b"|RECORD=", idx)
        if pos == -1:
            break
        next_pos = data.find(b"\x00", pos)
        if next_pos != -1:
            chunk = data[pos:next_pos]
            text = chunk.decode("utf-8", errors="ignore")
            records.append((pos, text))
            idx = next_pos + 1
        else:
            chunk = data[pos:]
            text = chunk.decode("utf-8", errors="ignore")
            records.append((pos, text))
            break
    return records

raw_recs = extract_records(file_header)

records = []
for idx, r in enumerate(raw_recs):
    props = {}
    items = r[1].strip("|").rstrip("\x00").split("|")
    for item in items:
        if "=" in item:
            k, v = item.split("=", 1)
            props[k] = v
    props["_RECORD_INDEX"] = idx
    records.append(props)

print(f"Loaded {len(records)} records.")

# Parse components, designators, parameters, pins, power ports, net labels, wires
components = {} # comp_idx -> comp_info
pins = [] # list of pin dicts
power_ports = []
net_labels = []
ports = []
wires = []
junctions = []

for idx, r in enumerate(records):
    rtype = r.get("RECORD")
    if rtype == "1": # Component
        components[idx] = {
            "record_index": idx,
            "lib_ref": r.get("LibReference", ""),
            "description": r.get("ComponentDescription", ""),
            "source_lib": r.get("SourceLibraryName", ""),
            "designator": "",
            "comment": "",
            "footprint": "",
            "x": float(r.get("Location.X", 0)),
            "y": float(r.get("Location.Y", 0)),
            "pins": []
        }
    elif rtype == "34": # Designator
        owner = int(r.get("OwnerIndex", -1))
        text = r.get("Text", "")
        if owner in components:
            components[owner]["designator"] = text
    elif rtype == "41": # Parameter
        owner = int(r.get("OwnerIndex", -1))
        name = r.get("Name", "")
        text = r.get("Text", "")
        if owner in components:
            if name == "Comment":
                components[owner]["comment"] = text
            elif name == "Footprint":
                components[owner]["footprint"] = text
    elif rtype == "45": # Model (Footprint)
        owner = int(r.get("OwnerIndex", -1))
        model_name = r.get("ModelName", "")
        if owner in components and not components[owner]["footprint"]:
            components[owner]["footprint"] = model_name
    elif rtype == "2": # Pin
        owner = int(r.get("OwnerIndex", -1))
        pin_num = r.get("Designator", "")
        pin_name = r.get("Name", "")
        # Pin electrical tip calculation in Altium:
        # Location.X, Location.Y is the anchor or tip. PinConglomerate gives rotation/orientation.
        # PinConglomerate: bits 0-1 rotation (0: 0 deg (right), 1: 90 deg (up), 2: 180 deg (left), 3: 270 deg (down))
        # PinLength
        lx = float(r.get("Location.X", 0))
        ly = float(r.get("Location.Y", 0))
        # Note: in Altium, Location.X/Y of pin is already the electrical connection point!
        pin_info = {
            "owner": owner,
            "pin_num": pin_num,
            "pin_name": pin_name,
            "x": lx,
            "y": ly,
            "electrical": r.get("Electrical", ""),
            "unique_id": r.get("UniqueID", "")
        }
        pins.append(pin_info)
        if owner in components:
            components[owner]["pins"].append(pin_info)
    elif rtype == "17": # Power Port
        lx = float(r.get("Location.X", 0))
        ly = float(r.get("Location.Y", 0))
        text = r.get("Text", "")
        power_ports.append({"name": text, "x": lx, "y": ly, "style": r.get("Style", "")})
    elif rtype == "25": # Net Label
        lx = float(r.get("Location.X", 0))
        ly = float(r.get("Location.Y", 0))
        text = r.get("Text", "")
        net_labels.append({"name": text, "x": lx, "y": ly})
    elif rtype == "18": # Port
        lx = float(r.get("Location.X", 0))
        ly = float(r.get("Location.Y", 0))
        text = r.get("Name", "") or r.get("Text", "")
        ports.append({"name": text, "x": lx, "y": ly})
    elif rtype == "27": # Wire
        # Parse wire vertices
        # Altium wire has Location.X, Location.Y, Corner.X, Corner.Y or multiple vertices
        # or Location.X_Frac etc.
        # Check vertex count
        vert_count = int(r.get("LocationCount", 0))
        verts = []
        if vert_count > 0:
            for v in range(1, vert_count + 1):
                vx = float(r.get(f"X{v}", 0))
                vy = float(r.get(f"Y{v}", 0))
                verts.append((vx, vy))
        else:
            # check Location and Corner
            x1 = float(r.get("Location.X", 0))
            y1 = float(r.get("Location.Y", 0))
            x2 = float(r.get("Corner.X", x1))
            y2 = float(r.get("Corner.Y", y1))
            verts = [(x1, y1), (x2, y2)]
        wires.append(verts)
    elif rtype == "29": # Junction
        lx = float(r.get("Location.X", 0))
        ly = float(r.get("Location.Y", 0))
        junctions.append((lx, ly))

print(f"Summary:")
print(f"Components: {len(components)}")
print(f"Pins: {len(pins)}")
print(f"Power Ports: {len(power_ports)}")
print(f"Net Labels: {len(net_labels)}")
print(f"Ports: {len(ports)}")
print(f"Wires: {len(wires)}")
print(f"Junctions: {len(junctions)}")

# List all components by designator
comp_list = sorted(components.values(), key=lambda c: c['designator'] or 'ZZZ')
print("\n--- SAMPLE COMPONENTS ---")
for c in comp_list[:30]:
    print(f"Ref: {c['designator']:<10} Value/Comment: {c['comment']:<20} LibRef: {c['lib_ref']:<25} Footprint: {c['footprint']:<20} Pins: {len(c['pins'])}")
