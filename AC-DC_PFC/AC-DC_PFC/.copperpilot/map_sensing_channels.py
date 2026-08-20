from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

channels = {
    "Phase A (Channel 1)": (0, 900),
    "Phase B (Channel 2)": (900, 1800),
    "Phase C (Channel 3)": (1800, 2800)
}

for ch_name, (ymin, ymax) in channels.items():
    print(f"\n=======================================================")
    print(f"  {ch_name} Components and Signal Flow")
    print(f"=======================================================")
    comps = [c for c in components.values() if ymin <= c['location'][1] <= ymax and c['location'][0] < 1500]
    comps.sort(key=lambda x: x['location'][1], reverse=True)
    for c in comps:
        cname = comp_names[c['internal_id']]
        print(f"  {cname:<25} at {c['location']} (LibRef: {c['lib_ref']}, Comment: {c['comment']})")
