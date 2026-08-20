import sys, os
sys.path.insert(0, os.path.abspath('.copperpilot'))
from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

print("="*60)
print("RELAYS AND SURROUNDING CONNECTIONS")
print("="*60)

for cid in ['U_26_T9AS1D12-48', 'U_27_T9AS1D12-48', 'U_28_NT90RNCS12CB']:
    if cid in components:
        comp = components[cid]
        cname = comp_names[cid]
        print(f"\n--- {cname} ({comp['lib_ref']}) ---")
        print(f"Designator: {comp['designator']}, Value: {comp['comment']}, Loc: {comp['location']}")
        for p in comp['pins']:
            pkey = f"{cname}.{p['pin_num']}({p['pin_name']})"
            net = pin_to_net.get(pkey, "UNCONNECTED")
            other_pins = [it[1] for it in named_nets.get(net, []) if it[0] == "PIN" and it[1] != pkey]
            other_labels = [f"[{it[0]}: {it[1]}]" for it in named_nets.get(net, []) if it[0] != "PIN"]
            conn_str = ", ".join(other_labels + other_pins)
            print(f"  Pin {p['pin_num']:<4} ({p['pin_name']:<12}) -> Net: {net:<15} | Conn to: {conn_str}")

print("\n" + "="*60)
print("ALL COMPONENTS WITH X > 2500 AND Y > 4000")
print("="*60)
for cid, comp in components.items():
    loc = comp.get('location', (0,0))
    if loc[0] > 2200 and loc[1] > 4000:
        cname = comp_names[cid]
        print(f"{cname:<30} | Des: {comp['designator']:<5} | Comm: {comp['comment']:<20} | Loc: {loc}")
