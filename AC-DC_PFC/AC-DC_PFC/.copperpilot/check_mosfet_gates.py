from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

print("=== CHECKING ALL MOSFET GATES AND SOURCES ===\n")

mosfets = [c for c in components.values() if any(k in c['lib_ref'] for k in ['C3M', 'f708'])]
mosfets.sort(key=lambda x: x['internal_id'])

for m in mosfets:
    mname = comp_names[m['internal_id']]
    print(f"\nMOSFET {mname} ({m['lib_ref']}) at {m['location']}:")
    for p in m['pins']:
        pkey = f"{mname}.{p['pin_num']}({p['pin_name']})"
        net = pin_to_net.get(pkey, "UNCONNECTED")
        other_pins = [it[1] for it in named_nets[net] if it[0] == "PIN" and it[1] != pkey]
        other_labels = [f"[{it[0]}: {it[1]}]" for it in named_nets[net] if it[0] != "PIN"]
        print(f"  Pin {p['pin_num']} ({p['pin_name']:<13}) -> Net {net:<15} : {', '.join(other_labels + other_pins)}")

