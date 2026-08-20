from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

print("=== DESAT NETS & CONNECTIONS ===")
for net_name, items in named_nets.items():
    if "DESAT" in net_name:
        print(f"\nNet '{net_name}':")
        for it in items:
            print(f"   [{it[0]}] {it[1]}")

