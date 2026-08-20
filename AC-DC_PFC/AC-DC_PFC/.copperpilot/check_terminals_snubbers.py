from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

print("=== CHECKING J_7, J_8, J_9 AND C_83..C_85 ===")
for ref in ["J_7_M5 PCB", "J_8_M5 PCB", "J_9_M5 PCB", "C_83_4.7uF_630V", "C_84_4.7uF_630V", "C_85_4.7uF_630V"]:
    comp = [c for c in components.values() if comp_names[c['internal_id']] == ref]
    if comp:
        c = comp[0]
        print(f"\nComponent {ref} at {c['location']}:")
        for p in c['pins']:
            pkey = f"{ref}.{p['pin_num']}({p['pin_name']})"
            net = pin_to_net.get(pkey, "UNCONNECTED")
            items = named_nets.get(net, [])
            other_pins = [it[1] for it in items if it[0] == "PIN" and it[1] != pkey]
            other_labels = [f"[{it[0]}: {it[1]}]" for it in items if it[0] != "PIN"]
            print(f"  Pin {p['pin_num']} -> Net {net:<15} : {', '.join(other_labels + other_pins)}")

