import struct
import os

with open("AC-DC_PFC.SchDoc", "rb") as f:
    data = f.read()

pos = 0
records = []
while True:
    p = data.find(b"|RECORD=", pos)
    if p == -1:
        break
    p_end = data.find(b"\x00", p)
    if p_end == -1:
        p_end = len(data)
    chunk = data[p:p_end]
    try:
        text = chunk.decode("utf-8", errors="ignore")
        records.append(text)
    except:
        pass
    pos = p_end + 1

print(f"Total raw records found: {len(records)}")
