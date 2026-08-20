import os
import shutil
import struct
import sys

def parse_and_patch_schdoc(sch_path, apply_patch=False):
    if not os.path.exists(sch_path):
        print(f"Error: {sch_path} not found.")
        return

    with open(sch_path, "rb") as f:
        data = bytearray(f.read())

    # Check magic: D0 CF 11 E0 A1 B1 1A E1
    if not data.startswith(b"\xd0\xcf\x11\xe0\xa1\xb1\x1a\xe1"):
        print("Error: File is not a standard Compound Binary Document.")
        return

    sector_shift = struct.unpack_from("<H", data, 0x1E)[0]
    sector_size = 1 << sector_shift
    first_dir_sector = struct.unpack_from("<I", data, 0x30)[0]
    difat = list(struct.unpack_from("<109I", data, 0x4C))
    
    fat = []
    for sec_id in difat:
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
        entries.append((raw_name, entry_type, start_sec, size, i))

    fileheader_entry = None
    for e in entries:
        if e[0] == "FileHeader" and e[1] == 2:
            fileheader_entry = e
            break

    if not fileheader_entry:
        print("Error: FileHeader stream not found in OLE structure.")
        return

    name, etype, ssec, stream_size, dir_offset = fileheader_entry
    chain = get_chain(ssec)
    
    # Read stream chunks
    stream_bytes = bytearray()
    for sec in chain:
        offset = (sec + 1) * sector_size
        stream_bytes.extend(data[offset:offset+sector_size])
    stream_data = stream_bytes[:stream_size]

    # Parse records
    idx = 0
    records = []
    while idx < len(stream_data):
        if idx + 4 <= len(stream_data):
            rec_len = struct.unpack_from("<I", stream_data, idx)[0]
            if 0 < rec_len < 500000 and idx + 4 + rec_len <= len(stream_data):
                chunk = stream_data[idx+4 : idx+4+rec_len]
                if b"|RECORD=" in chunk or chunk.startswith(b"|"):
                    try:
                        text = chunk.decode("utf-8", errors="ignore")
                        records.append({
                            "start": idx,
                            "len": rec_len,
                            "text": text,
                            "chunk": chunk
                        })
                        idx += 4 + rec_len
                        continue
                    except:
                        pass
        pos = stream_data.find(b"|RECORD=", idx)
        if pos == -1:
            break
        next_pos = stream_data.find(b"\x00", pos)
        if next_pos != -1:
            chunk = stream_data[pos:next_pos]
            text = chunk.decode("utf-8", errors="ignore")
            records.append({"start": pos, "len": len(chunk), "text": text, "chunk": chunk})
            idx = next_pos + 1
        else:
            chunk = stream_data[pos:]
            text = chunk.decode("utf-8", errors="ignore")
            records.append({"start": pos, "len": len(chunk), "text": text, "chunk": chunk})
            break

    # Determine changes
    changes = []
    new_records = []
    for r in records:
        text = r["text"]
        props = {}
        items = text.strip("|").rstrip("\x00").split("|")
        for item in items:
            if "=" in item:
                k, v = item.split("=", 1)
                props[k] = v
        
        rtype = props.get("RECORD")
        x = float(props.get("Location.X", 0))
        y = float(props.get("Location.Y", 0))
        
        new_props = dict(props)
        modified = False

        # Case-insensitive property lookup helper
        def get_prop(key):
            for k, v in props.items():
                if k.lower() == key.lower():
                    return v
            return ""

        def set_prop(key, new_val):
            for k in list(new_props.keys()):
                if k.lower() == key.lower():
                    new_props[k] = new_val
                    return
            new_props[key] = new_val

        # 1. Ports (Record 18)
        if rtype == "18":
            name = get_prop("NAME")
            # Phase B Sense
            if 900 <= y < 1800 and x < 2000:
                if name == "OUT_P_A":
                    set_prop("NAME", "OUT_P_B")
                    changes.append(f"Phase B Sense: Port OUT_P_A -> OUT_P_B at ({x}, {y})")
                    modified = True
                elif name == "OUT_N_A":
                    set_prop("NAME", "OUT_N_B")
                    changes.append(f"Phase B Sense: Port OUT_N_A -> OUT_N_B at ({x}, {y})")
                    modified = True
                elif name == "VDD_BIAS_A":
                    set_prop("NAME", "VDD_BIAS_B")
                    changes.append(f"Phase B Sense: Port VDD_BIAS_A -> VDD_BIAS_B at ({x}, {y})")
                    modified = True
                elif name == "V_SENS_A":
                    set_prop("NAME", "V_SENS_B")
                    changes.append(f"Phase B Sense: Port V_SENS_A -> V_SENS_B at ({x}, {y})")
                    modified = True
                elif name == "ZVD_A":
                    set_prop("NAME", "ZVD_B")
                    changes.append(f"Phase B Sense: Port ZVD_A -> ZVD_B at ({x}, {y})")
                    modified = True

            # Phase C Sense
            elif 1800 <= y < 2800 and x < 2000:
                if name == "OUT_P_A":
                    set_prop("NAME", "OUT_P_C")
                    changes.append(f"Phase C Sense: Port OUT_P_A -> OUT_P_C at ({x}, {y})")
                    modified = True
                elif name == "OUT_N_A":
                    set_prop("NAME", "OUT_N_C")
                    changes.append(f"Phase C Sense: Port OUT_N_A -> OUT_N_C at ({x}, {y})")
                    modified = True
                elif name == "VDD_BIAS_A":
                    set_prop("NAME", "VDD_BIAS_C")
                    changes.append(f"Phase C Sense: Port VDD_BIAS_A -> VDD_BIAS_C at ({x}, {y})")
                    modified = True
                elif name == "V_SENS_A":
                    set_prop("NAME", "V_SENS_C")
                    changes.append(f"Phase C Sense: Port V_SENS_A -> V_SENS_C at ({x}, {y})")
                    modified = True
                elif name == "ZVD_A":
                    set_prop("NAME", "ZVD_C")
                    changes.append(f"Phase C Sense: Port ZVD_A -> ZVD_C at ({x}, {y})")
                    modified = True

            # Driver 3 (Phase 2 Upper)
            elif 3550 <= y < 4150 and x > 4500:
                if name == "GATE_1_1":
                    set_prop("NAME", "GATE_2_1_1")
                    changes.append(f"Driver 3: Port GATE_1_1 -> GATE_2_1_1 at ({x}, {y})")
                    modified = True
                elif name == "GATE_1_2":
                    set_prop("NAME", "GATE_2_1_2")
                    changes.append(f"Driver 3: Port GATE_1_2 -> GATE_2_1_2 at ({x}, {y})")
                    modified = True
                elif name == "SOURSE_1":
                    set_prop("NAME", "SOURSE_2_1")
                    changes.append(f"Driver 3: Port SOURSE_1 -> SOURSE_2_1 at ({x}, {y})")
                    modified = True
                elif name == "PWM_1_1":
                    set_prop("NAME", "PWM_2_1")
                    changes.append(f"Driver 3: Port PWM_1_1 -> PWM_2_1 at ({x}, {y})")
                    modified = True
                elif name == "DESAT_1_1":
                    set_prop("NAME", "DESAT_2_1")
                    changes.append(f"Driver 3: Port DESAT_1_1 -> DESAT_2_1 at ({x}, {y})")
                    modified = True

            # Driver 4 (Phase 2 Lower)
            elif 2950 <= y < 3550 and x > 4500:
                if name == "GATE_1_1":
                    set_prop("NAME", "GATE_2_2_1")
                    changes.append(f"Driver 4: Port GATE_1_1 -> GATE_2_2_1 at ({x}, {y})")
                    modified = True
                elif name == "GATE_1_2":
                    set_prop("NAME", "GATE_2_2_2")
                    changes.append(f"Driver 4: Port GATE_1_2 -> GATE_2_2_2 at ({x}, {y})")
                    modified = True
                elif name == "SOURSE_1":
                    set_prop("NAME", "SOURSE_2_2")
                    changes.append(f"Driver 4: Port SOURSE_1 -> SOURSE_2_2 at ({x}, {y})")
                    modified = True
                elif name == "PWM_1_2":
                    set_prop("NAME", "PWM_2_2")
                    changes.append(f"Driver 4: Port PWM_1_2 -> PWM_2_2 at ({x}, {y})")
                    modified = True
                elif name == "DESAT_1_2":
                    set_prop("NAME", "DESAT_2_2")
                    changes.append(f"Driver 4: Port DESAT_1_2 -> DESAT_2_2 at ({x}, {y})")
                    modified = True

            # Driver 5 (Phase 3 Upper)
            elif 2300 <= y < 2950 and x > 4500:
                if name == "GATE_1_1":
                    set_prop("NAME", "GATE_3_1_1")
                    changes.append(f"Driver 5: Port GATE_1_1 -> GATE_3_1_1 at ({x}, {y})")
                    modified = True
                elif name == "GATE_1_2":
                    set_prop("NAME", "GATE_3_1_2")
                    changes.append(f"Driver 5: Port GATE_1_2 -> GATE_3_1_2 at ({x}, {y})")
                    modified = True
                elif name == "SOURSE_1":
                    set_prop("NAME", "SOURSE_3_1")
                    changes.append(f"Driver 5: Port SOURSE_1 -> SOURSE_3_1 at ({x}, {y})")
                    modified = True
                elif name == "PWM_1_1":
                    set_prop("NAME", "PWM_3_1")
                    changes.append(f"Driver 5: Port PWM_1_1 -> PWM_3_1 at ({x}, {y})")
                    modified = True
                elif name == "DESAT_1_1":
                    set_prop("NAME", "DESAT_3_1")
                    changes.append(f"Driver 5: Port DESAT_1_1 -> DESAT_3_1 at ({x}, {y})")
                    modified = True

            # Driver 6 (Phase 3 Lower)
            elif 1650 <= y < 2300 and x > 4500:
                if name == "GATE_1_1":
                    set_prop("NAME", "GATE_3_2_1")
                    changes.append(f"Driver 6: Port GATE_1_1 -> GATE_3_2_1 at ({x}, {y})")
                    modified = True
                elif name == "GATE_1_2":
                    set_prop("NAME", "GATE_3_2_2")
                    changes.append(f"Driver 6: Port GATE_1_2 -> GATE_3_2_2 at ({x}, {y})")
                    modified = True
                elif name == "SOURSE_1":
                    set_prop("NAME", "SOURSE_3_2")
                    changes.append(f"Driver 6: Port SOURSE_1 -> SOURSE_3_2 at ({x}, {y})")
                    modified = True
                elif name == "PWM_1_2":
                    set_prop("NAME", "PWM_3_2")
                    changes.append(f"Driver 6: Port PWM_1_2 -> PWM_3_2 at ({x}, {y})")
                    modified = True
                elif name == "DESAT_1_2":
                    set_prop("NAME", "DESAT_3_2")
                    changes.append(f"Driver 6: Port DESAT_1_2 -> DESAT_3_2 at ({x}, {y})")
                    modified = True

        # 2. Power Objects (Record 17)
        elif rtype == "17":
            text_val = get_prop("TEXT")
            # Phase B Sense
            if 900 <= y < 1800 and x < 2000:
                if text_val == "PH_A":
                    set_prop("TEXT", "PH_B")
                    changes.append(f"Phase B Sense Input: Power Object PH_A -> PH_B at ({x}, {y})")
                    modified = True
                elif text_val == "+3V3_REF_A":
                    set_prop("TEXT", "+3V3_REF_B")
                    changes.append(f"Phase B Sense Ref: Power Object +3V3_REF_A -> +3V3_REF_B at ({x}, {y})")
                    modified = True
            # Phase C Sense
            elif 1800 <= y < 2800 and x < 2000:
                if text_val == "PH_A":
                    set_prop("TEXT", "PH_C")
                    changes.append(f"Phase C Sense Input: Power Object PH_A -> PH_C at ({x}, {y})")
                    modified = True
                elif text_val == "+3V3_REF_A":
                    set_prop("TEXT", "+3V3_REF_C")
                    changes.append(f"Phase C Sense Ref: Power Object +3V3_REF_A -> +3V3_REF_C at ({x}, {y})")
                    modified = True

        if modified:
            new_text = "|" + "|".join(f"{k}={v}" for k, v in new_props.items()) + "\x00"
            new_records.append((r["start"], r["len"], new_text.encode("utf-8")))
        else:
            new_records.append((r["start"], r["len"], r["chunk"]))

    print(f"Total objects identified for renaming: {len(changes)}")
    for c in changes:
        print(f"  * {c}")

    if not apply_patch:
        print("\n[DRY RUN COMPLETED] To apply changes directly to .SchDoc, pass --apply flag.")
        return

    # Reconstruct FileHeader stream
    new_stream = bytearray()
    for start, old_len, chunk in new_records:
        rec_len_bytes = struct.pack("<I", len(chunk))
        new_stream.extend(rec_len_bytes)
        new_stream.extend(chunk)

    print(f"Original stream size: {len(stream_data)}, New stream size: {len(new_stream)}")

    # Backup original file
    backup_path = sch_path + ".bak"
    shutil.copyfile(sch_path, backup_path)
    print(f"Created backup: {backup_path}")

    # If stream size changed, handle sector allocation
    # Since we only renamed fixed-length or similar strings, let's see size diff
    diff = len(new_stream) - len(stream_data)
    print(f"Stream size delta: {diff} bytes")

    # Allocate additional sectors in FAT if needed
    needed_sectors = (len(new_stream) + sector_size - 1) // sector_size
    current_sectors = len(chain)
    
    if needed_sectors > current_sectors:
        # Add sectors to FAT
        print(f"Extending stream from {current_sectors} to {needed_sectors} sectors...")
        for _ in range(needed_sectors - current_sectors):
            # Find next free sector
            new_sec = len(fat)
            fat.append(0xFFFFFFFE) # End of chain
            fat[chain[-1]] = new_sec
            chain.append(new_sec)
            # Expand data buffer
            data.extend(b"\x00" * sector_size)

    # Write new stream into sectors
    for i, sec in enumerate(chain):
        chunk = new_stream[i*sector_size : (i+1)*sector_size]
        if len(chunk) < sector_size:
            chunk = chunk + b"\x00" * (sector_size - len(chunk))
        offset = (sec + 1) * sector_size
        data[offset : offset+sector_size] = chunk

    # Update size in directory entry
    struct.pack_into("<Q", data, dir_offset + 120, len(new_stream))

    # Write back modified file
    with open(sch_path, "wb") as f:
        f.write(data)
    print(f"[SUCCESS] Updated {sch_path} successfully!")

if __name__ == "__main__":
    apply = "--apply" in sys.argv
    parse_and_patch_schdoc("AC-DC_PFC.SchDoc", apply_patch=apply)
