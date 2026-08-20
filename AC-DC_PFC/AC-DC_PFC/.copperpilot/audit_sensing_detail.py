from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

def audit_block(y_min, y_max, name):
    print(f"\n=======================================================")
    print(f"SENSING BLOCK: {name} (Y from {y_min} to {y_max})")
    print(f"=======================================================")
    block_comps = [c for c in components.values() if y_min <= c['location'][1] <= y_max and c['location'][0] < 1500]
    block_comps.sort(key=lambda x: x['location'][1], reverse=True)
    
    for c in block_comps:
        cname = comp_names[c['internal_id']]
        print(f"\nComponent {cname} ({c['lib_ref']}) Value='{c['comment']}' at {c['location']}:")
        for p in c['pins']:
            pkey = f"{cname}.{p['pin_num']}({p['pin_name']})"
            net = pin_to_net.get(pkey, "UNCONNECTED")
            other_pins = [it[1] for it in named_nets[net] if it[0] == "PIN" and it[1] != pkey]
            other_labels = [f"[{it[0]}: {it[1]}]" for it in named_nets[net] if it[0] != "PIN"]
            print(f"  Pin {p['pin_num']:<2} ({p['pin_name']:<12}) -> Net {net:<15} : {', '.join(other_labels + other_pins)}")

audit_block(0, 900, "CHANNEL 1 (Phase A)")
audit_block(900, 1800, "CHANNEL 2 (Phase B)")
audit_block(1800, 2800, "CHANNEL 3 (Phase C)")

