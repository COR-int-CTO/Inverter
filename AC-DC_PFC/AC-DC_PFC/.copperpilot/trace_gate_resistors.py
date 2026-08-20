from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

print("=== TRACING ALL GATE DRIVE CONNECTIONS TO MOSFETS ===\n")

# Find all resistors connected to OUTH / OUTL / CLMPI / MOSFET Gates
for cid, comp in sorted(components.items(), key=lambda x: x[1]['location'][1], reverse=True):
    cname = comp_names[cid]
    if cname.startswith("R_") or cname.startswith("C_") or cname.startswith("D_") or cname.startswith("Q_"):
        # check if it connects to gate or driver
        is_gate_circuit = False
        for p in comp['pins']:
            pkey = f"{cname}.{p['pin_num']}({p['pin_name']})"
            net = pin_to_net.get(pkey, "")
            items = named_nets.get(net, [])
            if any("UCC21710" in it[1] or "C3M" in it[1] or "MGJ2" in it[1] for it in items if it[0] == "PIN"):
                is_gate_circuit = True
                break
        
        if is_gate_circuit and ("R_" in cname or "D_" in cname or "Q_" in cname):
            print(f"--- {cname} ({comp['comment']}) at {comp['location']} ---")
            for p in comp['pins']:
                pkey = f"{cname}.{p['pin_num']}({p['pin_name']})"
                net = pin_to_net.get(pkey, "UNCONNECTED")
                other_pins = [it[1] for it in named_nets[net] if it[0] == "PIN" and it[1] != pkey]
                other_labels = [f"[{it[0]}: {it[1]}]" for it in named_nets[net] if it[0] != "PIN"]
                print(f"   Pin {p['pin_num']} -> Net {net:<12} : {', '.join(other_labels + other_pins)}")

