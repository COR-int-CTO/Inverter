import sys
sys.path.insert(0, ".copperpilot")
from altium_netlist_extractor import get_netlist

netlist, components, signals = get_netlist()
print(f"Extracted {len(components)} components, {len(signals)} signals.")

# Search for relays, sensing inputs, input connectors
for cid, c in components.items():
    if any(k in c.get('comment', '').upper() or k in c.get('lib_ref', '').upper() for k in ['RELAY', 'T9A', 'NT90', 'M5', 'PCB', 'C4AE', 'AMC']):
        print(f"Comp {cid}: {c.get('designator', '?')} | {c.get('lib_ref', '')} | {c.get('comment', '')} | Loc: {c.get('location')} | Pins: {len(c.get('pins', []))}")
        for p in c.get('pins', []):
            print(f"   Pin {p.get('designator')} ({p.get('name')}) at {p.get('coord')} -> Net: {p.get('net')}")
