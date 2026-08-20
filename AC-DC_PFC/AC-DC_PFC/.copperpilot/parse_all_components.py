from altium_parser import parse_cfbf
import struct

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
    props["_INTERNAL_ID"] = idx - 1 # Since record 0 is header
    records.append(props)

# Map internal_id -> record
rec_by_id = {r["_INTERNAL_ID"]: r for r in records}

components = {}
for r in records:
    if r.get("RECORD") == "1":
        cid = r["_INTERNAL_ID"]
        components[cid] = {
            "internal_id": cid,
            "lib_ref": r.get("LibReference", ""),
            "desc": r.get("ComponentDescription", ""),
            "unique_id": r.get("UniqueID", ""),
            "designator": "",
            "comment": "",
            "footprint": "",
            "location": (float(r.get("Location.X", 0)), float(r.get("Location.Y", 0))),
            "pins": [],
            "params": {}
        }

# Attach parameters, designator, models, pins
for r in records:
    rtype = r.get("RECORD")
    owner = int(r.get("OwnerIndex", -999))
    if owner in components:
        comp = components[owner]
        if rtype == "34": # Designator
            comp["designator"] = r.get("Text", "")
        elif rtype == "41": # Parameter
            pname = r.get("Name", "")
            ptext = r.get("Text", "")
            comp["params"][pname] = ptext
            if pname == "Comment":
                comp["comment"] = ptext
        elif rtype == "2": # Pin
            pin_num = r.get("Designator", "")
            pin_name = r.get("Name", "")
            px = float(r.get("Location.X", 0))
            py = float(r.get("Location.Y", 0))
            comp["pins"].append({
                "pin_num": pin_num,
                "pin_name": pin_name,
                "x": px,
                "y": py,
                "electrical": r.get("Electrical", ""),
                "unique_id": r.get("UniqueID", "")
            })
    elif rtype == "45": # Footprint Model
        # Owner of 45 is RECORD=44, whose owner is Component
        owner_rec = rec_by_id.get(owner)
        if owner_rec and owner_rec.get("RECORD") == "44":
            comp_owner = int(owner_rec.get("OwnerIndex", -999))
            if comp_owner in components:
                mname = r.get("ModelName", "")
                if not components[comp_owner]["footprint"]:
                    components[comp_owner]["footprint"] = mname

# Print statistics of components
print(f"Total parsed components: {len(components)}")
from collections import Counter
lib_counts = Counter(c["lib_ref"] for c in components.values())
print("\nUnique LibReferences:")
for lib, cnt in lib_counts.most_common():
    print(f"  {lib:<40}: {cnt}")

