import os
import struct
import re

def parse_cfbf(file_path):
    with open(file_path, "rb") as f:
        data = f.read()

    # Check magic: D0 CF 11 E0 A1 B1 1A E1
    if not data.startswith(b"\xd0\xcf\x11\xe0\xa1\xb1\x1a\xe1"):
        print("Not standard CFBF, scanning for raw records...")
        return None

    sector_shift = struct.unpack_from("<H", data, 0x1E)[0]
    sector_size = 1 << sector_shift
    mini_sector_shift = struct.unpack_from("<H", data, 0x20)[0]
    mini_sector_size = 1 << mini_sector_shift

    fat_sectors_count = struct.unpack_from("<I", data, 0x2C)[0]
    first_dir_sector = struct.unpack_from("<I", data, 0x30)[0]
    first_mini_fat_sector = struct.unpack_from("<I", data, 0x3C)[0]
    mini_fat_sectors_count = struct.unpack_from("<I", data, 0x40)[0]

    # Read DIFAT (first 109 entries in header)
    difat = list(struct.unpack_from("<109I", data, 0x4C))
    
    # Read FAT
    fat = []
    for sec_id in difat[:fat_sectors_count]:
        if sec_id >= 0xFFFFFFFC:
            continue
        offset = (sec_id + 1) * sector_size
        fat_entries = struct.unpack_from(f"<{sector_size//4}I", data, offset)
        fat.extend(fat_entries)

    def get_chain(start_sec):
        chain = []
        curr = start_sec
        while curr < 0xFFFFFFFA and curr < len(fat):
            chain.append(curr)
            curr = fat[curr]
        return chain

    def read_stream(start_sec, size):
        chain = get_chain(start_sec)
        stream_bytes = bytearray()
        for sec in chain:
            offset = (sec + 1) * sector_size
            stream_bytes.extend(data[offset:offset+sector_size])
        return bytes(stream_bytes[:size])

    # Read Directory
    dir_chain = get_chain(first_dir_sector)
    dir_bytes = bytearray()
    for sec in dir_chain:
        offset = (sec + 1) * sector_size
        dir_bytes.extend(data[offset:offset+sector_size])

    entries = []
    for i in range(0, len(dir_bytes), 128):
        entry_data = dir_bytes[i:i+128]
        if len(entry_data) < 128:
            break
        name_len = struct.unpack_from("<H", entry_data, 64)[0]
        if name_len == 0:
            continue
        raw_name = entry_data[:name_len-2].decode("utf-16le", errors="ignore")
        entry_type = entry_data[66]
        start_sec = struct.unpack_from("<I", entry_data, 116)[0]
        size = struct.unpack_from("<Q", entry_data, 120)[0]
        entries.append((raw_name, entry_type, start_sec, size))

    streams = {}
    # Mini FAT handling if needed
    root_entry = [e for e in entries if e[1] == 5]
    mini_stream_data = b""
    if root_entry:
        mini_stream_data = read_stream(root_entry[0][2], root_entry[0][3])

    # Read MiniFAT
    mini_fat = []
    if first_mini_fat_sector < 0xFFFFFFFA:
        mini_fat_chain = get_chain(first_mini_fat_sector)
        for sec in mini_fat_chain:
            offset = (sec + 1) * sector_size
            mini_fat_entries = struct.unpack_from(f"<{sector_size//4}I", data, offset)
            mini_fat.extend(mini_fat_entries)

    for name, etype, ssec, size in entries:
        if etype == 2: # Stream
            if size >= 4096: # Regular stream
                streams[name] = read_stream(ssec, size)
            else: # Mini stream
                # chain in mini_fat
                chain = []
                curr = ssec
                while curr < 0xFFFFFFFA and curr < len(mini_fat):
                    chain.append(curr)
                    curr = mini_fat[curr]
                sbytes = bytearray()
                for msec in chain:
                    offset = msec * mini_sector_size
                    sbytes.extend(mini_stream_data[offset:offset+mini_sector_size])
                streams[name] = bytes(sbytes[:size])

    return streams

streams = parse_cfbf("AC-DC_PFC.SchDoc")
print("Found streams:", list(streams.keys()) if streams else "None")
