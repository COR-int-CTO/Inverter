import sys
sys.path.insert(0, ".copperpilot")
from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

print("=== ALL COMPONENT GROUPS BY LOCATION ===")
regions = {}
for cid, c in components.items():
    loc = c.get('location', (0,0))
    rx = int(loc[0] // 1000) * 1000
    ry = int(loc[1] // 1000) * 1000
    reg = (rx, ry)
    if reg not in regions:
        regions[reg] = []
    regions[reg].append((cid, comp_names[cid], loc))

for reg in sorted(regions.keys()):
    print(f"\nRegion X:{reg[0]}..{reg[0]+1000}, Y:{reg[1]}..{reg[1]+1000} ({len(regions[reg])} components):")
    for cid, name, loc in regions[reg][:8]:
        print(f"   {name:35} at {loc}")
    if len(regions[reg]) > 8:
        print(f"   ... and {len(regions[reg])-8} more")
