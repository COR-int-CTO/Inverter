import sys, os
sys.path.insert(0, os.path.abspath('.copperpilot'))
from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

for cid, comp in components.items():
    if 'T9A' in comp['comment'] or 'NT90' in comp['comment'] or 'K?' in comp['designator']:
        cname = comp_names[cid]
        print(f"\nRelay: {cname} | Lib: {comp['lib_ref']} | Comment: {comp['comment']} | Loc: {comp['location']}")
        for p in comp['pins']:
            pkey = f"{cname}.{p['pin_num']}({p['pin_name']})"
            net = pin_to_net.get(pkey, 'UNCONNECTED')
            other_pins = [it[1] for it in named_nets.get(net, []) if it[0] == "PIN" and it[1] != pkey]
            other_labels = [f"[{it[0]}: {it[1]}]" for it in named_nets.get(net, []) if it[0] != "PIN"]
            conn_str = ", ".join(other_labels + other_pins)
            print(f"  Pin {p['pin_num']:<4} ({p['pin_name']:<12}) at {p.get('location')} -> Net: {net:<15} | Conn to: {conn_str}")
