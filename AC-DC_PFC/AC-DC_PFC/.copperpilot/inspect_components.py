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
            if 0 < rec_len < 200000 and idx + 4 + rec_len <= len(data):
                chunk = data[idx+4 : idx+4+rec_len]
                if b"|RECORD=" in chunk or chunk.startswith(b"|"):
                    try:
                        text = chunk.decode("utf-8", errors="ignore")
                        records.append(text)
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
            records.append(text)
            idx = next_pos + 1
        else:
            chunk = data[pos:]
            text = chunk.decode("utf-8", errors="ignore")
            records.append(text)
            break
    return records

raw_recs = extract_records(file_header)
records = []
for r in raw_recs:
    props = {}
    items = r.strip("|").split("|")
    for item in items:
        if "=" in item:
            k, v = item.split("=", 1)
            props[k] = v
    records.append(props)

# Look at components and their parameters
components = []
current_comp = None

# Let's inspect RECORD=1 (components), RECORD=2 (pins), RECORD=17 (power ports), RECORD=25 (net labels), RECORD=34 (designators), RECORD=41 (parameters)
for r in records:
    rec_type = r.get("RECORD")
    if rec_type == "1":
        components.append(r)

print(f"Total components (RECORD=1): {len(components)}")
for i, c in enumerate(components[:20]):
    print(f"Comp {i}: LibRef={c.get('LIBREFERENCE')} SourceLib={c.get('SOURCELIBRARYNAME')} Designator={c.get('DESIGNATOR')} Desc={c.get('COMPONENTDESCRIPTION')}")

