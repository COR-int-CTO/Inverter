import struct
import math
from collections import defaultdict
from altium_parser import parse_cfbf

def get_netlist():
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
        props["_INTERNAL_ID"] = idx - 1
        records.append(props)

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

    pins = []
    power_ports = []
    net_labels = []
    ports = []
    wires = []
    junctions = []

    for r in records:
        rtype = r.get("RECORD")
        owner = int(r.get("OwnerIndex", -999))
        if owner in components:
            comp = components[owner]
            if rtype == "34":
                comp["designator"] = r.get("Text", "")
            elif rtype == "41":
                pname = r.get("Name", "")
                ptext = r.get("Text", "")
                comp["params"][pname] = ptext
                if pname == "Comment":
                    comp["comment"] = ptext
            elif rtype == "2":
                pnum = r.get("Designator", "")
                pname = r.get("Name", "")
                px = float(r.get("Location.X", 0))
                py = float(r.get("Location.Y", 0))
                pc = int(r.get("PinConglomerate", 0))
                rot = pc & 0x03
                plen = float(r.get("PinLength", 20))
                if rot == 0: tx, ty = px + plen, py
                elif rot == 1: tx, ty = px, py + plen
                elif rot == 2: tx, ty = px - plen, py
                elif rot == 3: tx, ty = px, py - plen
                else: tx, ty = px, py
                
                tx = round(tx, 2)
                ty = round(ty, 2)
                
                pin_obj = {
                    "comp_id": owner,
                    "pin_num": pnum,
                    "pin_name": pname,
                    "x": tx,
                    "y": ty,
                    "raw_x": px,
                    "raw_y": py,
                    "elec": r.get("Electrical", ""),
                    "unique_id": r.get("UniqueID", "")
                }
                comp["pins"].append(pin_obj)
                pins.append(pin_obj)
        elif rtype == "45":
            owner_rec = rec_by_id.get(owner)
            if owner_rec and owner_rec.get("RECORD") == "44":
                comp_owner = int(owner_rec.get("OwnerIndex", -999))
                if comp_owner in components:
                    mname = r.get("ModelName", "")
                    if not components[comp_owner]["footprint"]:
                        components[comp_owner]["footprint"] = mname
        elif rtype == "17": # Power Port
            px = round(float(r.get("Location.X", 0)), 2)
            py = round(float(r.get("Location.Y", 0)), 2)
            ptext = r.get("Text", "")
            power_ports.append({"name": ptext, "x": px, "y": py})
        elif rtype == "25": # Net Label
            px = round(float(r.get("Location.X", 0)), 2)
            py = round(float(r.get("Location.Y", 0)), 2)
            ptext = r.get("Text", "")
            net_labels.append({"name": ptext, "x": px, "y": py})
        elif rtype == "18": # Port
            px = round(float(r.get("Location.X", 0)), 2)
            py = round(float(r.get("Location.Y", 0)), 2)
            ptext = r.get("Name", "") or r.get("Text", "")
            ports.append({"name": ptext, "x": px, "y": py})
        elif rtype == "27": # Wire
            vert_count = int(r.get("LocationCount", 0))
            verts = []
            if vert_count > 0:
                for v in range(1, vert_count + 1):
                    vx = round(float(r.get(f"X{v}", 0)), 2)
                    vy = round(float(r.get(f"Y{v}", 0)), 2)
                    verts.append((vx, vy))
            else:
                x1 = round(float(r.get("Location.X", 0)), 2)
                y1 = round(float(r.get("Location.Y", 0)), 2)
                x2 = round(float(r.get("Corner.X", x1)), 2)
                y2 = round(float(r.get("Corner.Y", y1)), 2)
                verts = [(x1, y1), (x2, y2)]
            wires.append(verts)
        elif rtype == "29": # Junction
            px = round(float(r.get("Location.X", 0)), 2)
            py = round(float(r.get("Location.Y", 0)), 2)
            junctions.append((px, py))

    # Auto naming components
    comp_names = {}
    type_counters = defaultdict(int)
    for cid, comp in components.items():
        des = comp["designator"]
        lib = comp["lib_ref"]
        comment = comp["comment"]
        if not des or des.endswith("?"):
            prefix = "U"
            if "RES" in lib or "RES" in comment: prefix = "R"
            elif "CAP" in lib or "CAP" in comment or any(u in comment for u in ["uF", "pF", "nF", "uf"]): prefix = "C"
            elif "C3M" in lib or "C3M" in comment: prefix = "Q"
            elif "US1" in comment or "DIODE" in lib: prefix = "D"
            elif "MGJ" in lib or "MGJ" in comment: prefix = "PS"
            elif "Klem" in lib or "Klem" in comment: prefix = "J"
            elif "BLM" in lib or "BLM" in comment: prefix = "FB"
            type_counters[prefix] += 1
            comp_names[cid] = f"{prefix}_{type_counters[prefix]}_{comment or lib}"
        else:
            comp_names[cid] = f"{des}_{comment or lib}"

    # DSU graph
    parent = {}
    def find(i):
        if parent[i] == i:
            return i
        parent[i] = find(parent[i])
        return parent[i]

    def union(i, j):
        root_i = find(i)
        root_j = find(j)
        if root_i != root_j:
            parent[root_i] = root_j

    all_points = set()
    wire_segments = []
    for w in wires:
        for i in range(len(w) - 1):
            p1, p2 = w[i], w[i+1]
            wire_segments.append((p1, p2))
            all_points.add(p1)
            all_points.add(p2)

    named_items = []
    for p in pins:
        pt = (p["x"], p["y"])
        all_points.add(pt)
        cname = comp_names[p["comp_id"]]
        named_items.append(("PIN", f"{cname}.{p['pin_num']}({p['pin_name']})", pt, p))

    for pp in power_ports:
        pt = (pp["x"], pp["y"])
        all_points.add(pt)
        named_items.append(("POWER", pp["name"], pt, pp))

    for nl in net_labels:
        pt = (nl["x"], nl["y"])
        all_points.add(pt)
        named_items.append(("NET_LABEL", nl["name"], pt, nl))

    for pt_port in ports:
        pt = (pt_port["x"], pt_port["y"])
        all_points.add(pt)
        named_items.append(("PORT", pt_port["name"], pt, pt_port))

    for pt in all_points:
        parent[pt] = pt

    for p1, p2 in wire_segments:
        union(p1, p2)

    def point_on_segment(px, py, x1, y1, x2, y2, tol=1.0):
        if min(x1, x2) - tol <= px <= max(x1, x2) + tol and min(y1, y2) - tol <= py <= max(y1, y2) + tol:
            cross = (y2 - y1) * (px - x1) - (x2 - x1) * (py - y1)
            seg_len = max(1.0, math.hypot(x2 - x1, y2 - y1))
            if abs(cross) / seg_len <= tol:
                return True
        return False

    for pt in all_points:
        px, py = pt
        for p1, p2 in wire_segments:
            if point_on_segment(px, py, p1[0], p1[1], p2[0], p2[1]):
                union(pt, p1)

    # Also connect power ports with identical names across the entire sheet!
    # In Altium, Global Power Ports with the same Name are always connected.
    pwr_by_name = defaultdict(list)
    for it in named_items:
        if it[0] == "POWER":
            pwr_by_name[it[1]].append(it[2])
    
    for pname, pts in pwr_by_name.items():
        for i in range(len(pts) - 1):
            union(pts[i], pts[i+1])

    # Also connect Ports / NetLabels with identical names across the sheet!
    ports_by_name = defaultdict(list)
    for it in named_items:
        if it[0] in ["PORT", "NET_LABEL"]:
            ports_by_name[it[1]].append(it[2])
    
    for pname, pts in ports_by_name.items():
        for i in range(len(pts) - 1):
            union(pts[i], pts[i+1])

    # Group by root
    net_groups = defaultdict(list)
    for item_type, name, pt, meta in named_items:
        root = find(pt)
        net_groups[root].append((item_type, name, pt, meta))

    named_nets = {}
    pin_to_net = {}
    net_idx = 0
    for root, items in net_groups.items():
        pwr = [it[1] for it in items if it[0] == "POWER"]
        ports_n = [it[1] for it in items if it[0] == "PORT"]
        labels = [it[1] for it in items if it[0] == "NET_LABEL"]
        
        names_priority = pwr + ports_n + labels
        if names_priority:
            net_name = names_priority[0]
        else:
            net_idx += 1
            net_name = f"Net_Auto_{net_idx}"
        
        named_nets[net_name] = items
        for it in items:
            if it[0] == "PIN":
                pin_to_net[it[1]] = net_name

    return components, comp_names, named_nets, pin_to_net

if __name__ == "__main__":
    components, comp_names, named_nets, pin_to_net = get_netlist()
    print(f"Total Nets: {len(named_nets)}")
    print(f"Total Connected Pins in Pin-To-Net map: {len(pin_to_net)}")
    
    # Check top power nets
    for pnet in ["+12", "+3V3", "+5", "GND", "N_GND", "VDD_BIAS_A", "V_SENS_A", "+3V3_REF_A"]:
        items = named_nets.get(pnet, [])
        pins_on_net = [it[1] for it in items if it[0] == "PIN"]
        print(f"\nNet '{pnet}' has {len(pins_on_net)} pins:")
        for p in pins_on_net[:15]:
            print(f"  {p}")
        if len(pins_on_net) > 15:
            print(f"  ... and {len(pins_on_net)-15} more.")
