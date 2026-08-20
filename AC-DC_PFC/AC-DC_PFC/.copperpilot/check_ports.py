import struct
import os

def check():
    with open("AC-DC_PFC.SchDoc", "rb") as f:
        data = f.read()

    from altium_parser import parse_cfbf
    streams = parse_cfbf("AC-DC_PFC.SchDoc")
    stream_data = streams["FileHeader"]

    idx = 0
    records = []
    while idx < len(stream_data):
        if idx + 4 <= len(stream_data):
            rec_len = struct.unpack_from("<I", stream_data, idx)[0]
            if 0 < rec_len < 500000 and idx + 4 + rec_len <= len(stream_data):
                chunk = stream_data[idx+4 : idx+4+rec_len]
                if b"|RECORD=" in chunk or chunk.startswith(b"|"):
                    records.append(chunk.decode("utf-8", errors="ignore"))
                    idx += 4 + rec_len
                    continue
        pos = stream_data.find(b"|RECORD=", idx)
        if pos == -1: break
        next_pos = stream_data.find(b"\x00", pos)
        if next_pos != -1:
            records.append(stream_data[pos:next_pos].decode("utf-8", errors="ignore"))
            idx = next_pos + 1
        else:
            records.append(stream_data[pos:].decode("utf-8", errors="ignore"))
            break

    ports = []
    power = []
    for r in records:
        props = {}
        for item in r.strip("|").rstrip("\x00").split("|"):
            if "=" in item:
                k, v = item.split("=", 1)
                props[k] = v
        rtype = props.get("RECORD")
        x = float(props.get("LOCATION.X", props.get("Location.X", 0)))
        y = float(props.get("LOCATION.Y", props.get("Location.Y", 0)))
        if rtype == "18":
            ports.append((props.get("NAME", props.get("Name", "")), x, y))
        elif rtype == "17":
            power.append((props.get("TEXT", props.get("Text", "")), x, y))

    print(f"Total Ports: {len(ports)}")
    for p in sorted(ports, key=lambda item: (item[2], item[1])):
        print(f"Port: {p[0]:<15} at ({p[1]:>6.1f}, {p[2]:>6.1f})")

    print(f"\nTotal Power Objects: {len(power)}")
    for p in sorted(power, key=lambda item: (item[2], item[1])):
        print(f"Power: {p[0]:<15} at ({p[1]:>6.1f}, {p[2]:>6.1f})")

if __name__ == "__main__":
    check()
