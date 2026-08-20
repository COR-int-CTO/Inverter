from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

print("=== UCC21710 OC / DESAT AND GATE DRIVE PERIPHERALS ===")

for i in range(1, 7):
    uname = f"U_{i}_UCC21710QDWQ1"
    print(f"\n--- DRIVER {uname} ---")
    ucomp = [c for c in components.values() if comp_names[c['internal_id']] == uname][0]
    
    # Find all components within bounding box of driver (dx=600, dy=300)
    ux, uy = ucomp['location']
    nearby = [c for c in components.values() if abs(c['location'][0] - ux) < 700 and abs(c['location'][1] - uy) < 250]
    nearby.sort(key=lambda c: c['location'][0])
    for c in nearby:
        cname = comp_names[c['internal_id']]
        if cname != uname:
            pins_desc = []
            for p in c['pins']:
                pkey = f"{cname}.{p['pin_num']}({p['pin_name']})"
                net = pin_to_net.get(pkey, "UNCONNECTED")
                pins_desc.append(f"p{p['pin_num']}->{net}")
            print(f"  {cname:<20} Val={c['comment']:<10} Lib={c['lib_ref']:<20} : {', '.join(pins_desc)}")

