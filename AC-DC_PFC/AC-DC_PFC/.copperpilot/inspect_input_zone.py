import sys
import os

with open("AC-DC_PFC.SchDoc", "rb") as f:
    data = f.read()

print(f"File read: {len(data)} bytes")

import olefile
ole = olefile.OleFileIO("AC-DC_PFC.SchDoc")
header = ole.openstream("FileHeader").read()

def parse_records(stream_data):
    records = []
    pos = 0
    while pos < len(stream_data):
        if pos + 4 > len(stream_data):
            break
        rec_len = int.from_bytes(stream_data[pos:pos+4], 'little')
        pos += 4
        if rec_len == 0 or pos + rec_len > len(stream_data):
            break
        rec_bytes = stream_data[pos:pos+rec_len]
        pos += rec_len
        try:
            rec_str = rec_bytes.decode('latin-1')
            records.append(rec_str)
        except Exception as e:
            pass
    return records

recs = parse_records(header)
print(f"Total parsed records: {len(recs)}")

for r in recs:
    if "RECORD=1" in r: # Component
        parts = dict(kv.split('=', 1) for kv in r.strip('|').split('|') if '=' in kv)
        lib_ref = parts.get('LIBREFERENCE', '')
        comm = parts.get('COMMENT', '')
        x = float(parts.get('LOCATION.X', 0))
        y = float(parts.get('LOCATION.Y', 0))
        if 2000 <= x <= 3600 and 4400 <= y <= 5200:
            print(f"Comp: LibRef={lib_ref:20} Comm={comm:15} at ({x}, {y})")

print("\n--- PORTS / LABELS ---")
for r in recs:
    parts = dict(kv.split('=', 1) for kv in r.strip('|').split('|') if '=' in kv)
    rec_type = parts.get('RECORD', '')
    x = float(parts.get('LOCATION.X', 0))
    y = float(parts.get('LOCATION.Y', 0))
    if 2000 <= x <= 3600 and 4400 <= y <= 5200:
        if rec_type == '17': # Power Object
            print(f"Power: {parts.get('TEXT', '')} at ({x}, {y})")
        elif rec_type == '18': # Port
            print(f"Port: {parts.get('NAME', '')} at ({x}, {y})")
        elif rec_type == '25': # Net Label
            print(f"NetLabel: {parts.get('TEXT', '')} at ({x}, {y})")
