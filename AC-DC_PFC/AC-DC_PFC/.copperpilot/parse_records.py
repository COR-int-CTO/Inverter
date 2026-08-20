import struct
import re
from altium_parser import parse_cfbf

streams = parse_cfbf("AC-DC_PFC.SchDoc")
file_header = streams['FileHeader']

def extract_records(data):
    records = []
    idx = 0
    while idx < len(data):
        # In Altium SchDoc, each record is preceded by a 32-bit length or similar, or starts with '|'
        if idx + 4 <= len(data):
            rec_len = struct.unpack_from("<I", data, idx)[0]
            # check if valid
            if 0 < rec_len < 100000 and idx + 4 + rec_len <= len(data):
                chunk = data[idx+4 : idx+4+rec_len]
                if b"|RECORD=" in chunk or chunk.startswith(b"|"):
                    try:
                        text = chunk.decode("utf-8", errors="ignore")
                        records.append(text)
                        idx += 4 + rec_len
                        continue
                    except:
                        pass
        # Fallback: search for '|RECORD='
        pos = data.find(b"|RECORD=", idx)
        if pos == -1:
            break
        # find end of record (null byte or next record)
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

records = extract_records(file_header)
print(f"Extracted {len(records)} records.")

parsed_records = []
for r in records:
    props = {}
    items = r.strip("|").split("|")
    for item in items:
        if "=" in item:
            k, v = item.split("=", 1)
            props[k] = v
    parsed_records.append(props)

# Count record types
record_types = {}
for p in parsed_records:
    rec_type = p.get("RECORD", "UNKNOWN")
    record_types[rec_type] = record_types.get(rec_type, 0) + 1

print("Record Types:", record_types)
