from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

print("=== TRACING OUT_P_A AND OUT_N_A ===")
for net_name in ["OUT_P_A", "OUT_N_A", "ZVD_A", "V_SENS_A", "VDD_BIAS_A", "+3V3_REF_A"]:
    print(f"\nNet '{net_name}':")
    for it in named_nets.get(net_name, []):
        print(f"  [{it[0]}] {it[1]}")

