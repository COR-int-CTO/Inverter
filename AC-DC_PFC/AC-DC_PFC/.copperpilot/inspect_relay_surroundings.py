import sys
sys.path.insert(0, ".copperpilot")
from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

for cid, c in components.items():
    loc = c.get('location', (0,0))
    if 2800 <= loc[0] <= 3600 and 4500 <= loc[1] <= 5100:
        cname = comp_names[cid]
        print(f"Comp: {cname:35} at {loc}")
        for p in c.get('pins', []):
            pnum = p.get('pin_num')
            pname = p.get('pin_name')
            px, py = p.get('x'), p.get('y')
            key = f"{cname}.{pnum}({pname})"
            print(f"   Pin {pnum} ({pname}) at ({px}, {py}) -> Net: {pin_to_net.get(key, '?')}")
