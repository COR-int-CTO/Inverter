import sys, os
sys.path.insert(0, os.path.abspath('.copperpilot'))
from altium_netlist_extractor import get_netlist
from collections import Counter

components, comp_names, named_nets, pin_to_net = get_netlist()
print(f'Total components: {len(components)}')
lib_counts = Counter(c['lib_ref'] for c in components.values())
for lib, cnt in lib_counts.most_common():
    print(f'{cnt:3d} x {lib}')

print("\n--- All components with lib_ref containing RELAY, FUSE, KLEMA, RES, CAP, CONN, or IND ---")
for cid, comp in components.items():
    cname = comp_names[cid]
    lib = comp.get('lib_ref', '')
    comm = comp.get('comment', '')
    des = comp.get('designator', '')
    loc = comp.get('location', (0,0))
    if not any(k in lib.upper() for k in ['RES', 'CAP', 'UCC21710', 'TSV914', 'AMC3330', 'REF2033', 'MGJ2D', 'C3M']):
        print(f"{cname} | Lib: {lib} | Des: {des} | Comm: {comm} | Loc: {loc}")
