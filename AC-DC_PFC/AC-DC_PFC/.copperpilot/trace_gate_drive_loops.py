from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

print("=== TRACING GATE DRIVER OUTPUTS TO MOSFET GATES & KELVIN SOURCES ===\n")

# Find all UCC21710
drivers = [c for c in components.values() if "UCC21710" in c["lib_ref"]]
drivers.sort(key=lambda x: x["location"][1], reverse=True)

for d in drivers:
    dname = comp_names[d["internal_id"]]
    print(f"\n=======================================================")
    print(f"Driver: {dname} (at Y={d['location'][1]})")
    
    # Check OUTH, OUTL, CLMPI, COM, AIN, OC
    for p in d["pins"]:
        pname = p["pin_name"]
        pkey = f"{dname}.{p['pin_num']}({pname})"
        net = pin_to_net.get(pkey, "UNCONNECTED")
        
        # find what is on this net
        pins_on_net = [it[1] for it in named_nets[net] if it[0] == "PIN" and it[1] != pkey]
        labels = [f"[{it[0]}: {it[1]}]" for it in named_nets[net] if it[0] != "PIN"]
        print(f"  Pin {p['pin_num']:<2} ({pname:<10}) -> Net: {net:<15} -> {', '.join(labels + pins_on_net)}")

