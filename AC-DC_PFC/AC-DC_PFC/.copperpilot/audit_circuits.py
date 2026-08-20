from altium_netlist_extractor import get_netlist
from collections import defaultdict

components, comp_names, named_nets, pin_to_net = get_netlist()

def inspect_subcircuit(title, comp_filter):
    print(f"\n{'='*70}\n{title}\n{'='*70}")
    for cid, comp in sorted(components.items(), key=lambda x: x[1]['location'][1], reverse=True):
        cname = comp_names[cid]
        if comp_filter(cname, comp):
            print(f"\n--- Component: {cname} ({comp['lib_ref']}) ---")
            print(f"  Designator: {comp['designator']}, Value/Comment: {comp['comment']}")
            print(f"  Location: {comp['location']}")
            for p in comp['pins']:
                pkey = f"{cname}.{p['pin_num']}({p['pin_name']})"
                net = pin_to_net.get(pkey, "UNCONNECTED")
                # Also list other pins on the same net
                other_pins = [it[1] for it in named_nets[net] if it[0] == "PIN" and it[1] != pkey]
                other_labels = [f"[{it[0]}: {it[1]}]" for it in named_nets[net] if it[0] != "PIN"]
                other_str = ", ".join(other_labels + other_pins)
                print(f"  Pin {p['pin_num']:<3} ({p['pin_name']:<12}) -> Net: {net:<15} | Conn to: {other_str}")

# 1. Gate Drivers UCC21710 and isolated supplies MGJ2
inspect_subcircuit("GATE DRIVERS (UCC21710) & ISOLATED SUPPLIES (MGJ2)", 
                   lambda name, c: any(k in c['lib_ref'] for k in ['UCC21710', 'MGJ2D', 'US1Q', '1d1b']))

