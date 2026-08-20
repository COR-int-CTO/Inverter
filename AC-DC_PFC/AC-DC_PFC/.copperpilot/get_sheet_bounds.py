import sys
sys.path.insert(0, ".copperpilot")
from altium_netlist_extractor import get_netlist
from altium_parser import parse_cfbf

components, comp_names, named_nets, pin_to_net = get_netlist()

min_x, max_x = float('inf'), float('-inf')
min_y, max_y = float('inf'), float('-inf')

for cid, c in components.items():
    loc = c.get('location', (0,0))
    min_x = min(min_x, loc[0])
    max_x = max(max_x, loc[0])
    min_y = min(min_y, loc[1])
    max_y = max(max_y, loc[1])

print(f"Components Bounding Box: X from {min_x} to {max_x}, Y from {min_y} to {max_y}")

# Check Document Options in records
streams = parse_cfbf("AC-DC_PFC.SchDoc")
header = streams['FileHeader']

# Find Document record
import re
recs = [r for r in header.split(b'|RECORD=') if r]
for r in recs[:5]:
    try:
        t = r.decode('latin-1')
        if 'SHEETWIDTH' in t or 'DOCUMENT' in t:
            print("Doc props:", t[:200])
    except:
        pass
