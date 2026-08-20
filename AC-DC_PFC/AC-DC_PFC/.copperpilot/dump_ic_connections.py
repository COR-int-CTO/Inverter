from full_netlist import components, named_nets, comp_names, named_items

# Invert named_nets to find net for every pin
pin_to_net = {}
for net_name, items in named_nets.items():
    for it in items:
        if it[0] == "PIN":
            pin_to_net[it[1]] = net_name

print("=== ALL INTEGRATED CIRCUITS & TRANSISTORS DETAILED CONNECTIONS ===\n")

# Group components by LibRef
for cid, comp in sorted(components.items(), key=lambda x: x[1]['lib_ref']):
    cname = comp_names[cid]
    lib = comp['lib_ref']
    comment = comp['comment']
    if any(k in lib for k in ['UCC', 'MGJ', 'AMC', 'REF', 'TSV', 'C3M', 'US1', '1d1b', 'f708', 'd715']):
        print(f"--------------------------------------------------")
        print(f"Component: {cname} | Lib: {lib} | Value: {comment}")
        print(f"Location: {comp['location']}")
        for p in comp['pins']:
            pin_key = f"{cname}.{p['pin_num']}({p['pin_name']})"
            net = pin_to_net.get(pin_key, "UNCONNECTED")
            print(f"   Pin {p['pin_num']:<3} ({p['pin_name']:<12}) -> Net: {net}")

