import sys
sys.path.insert(0, ".copperpilot")
from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

print("=== RELAY AND AC NETS ===")
for net_name, items in named_nets.items():
    if any(k in net_name for k in ["PH_", "AC_", "J_", "N_GND", "Relay", "Net_Auto_219", "Net_Auto_220", "Net_Auto_221", "Net_Auto_222", "Net_Auto_223", "Net_Auto_224", "Net_Auto_225", "Net_Auto_226", "Net_Auto_227", "Net_Auto_228", "Net_Auto_229", "Net_Auto_230"]):
        print(f"\nNet: {net_name}")
        for it in items:
            print(f"  {it[0]:10} : {it[1]:40} at {it[2]}")

print("\n=== SENSING VOLTAGE DIVIDER HIGH-SIDE / LOW-SIDE CONNECTIONS ===")
for r_name in ["R_91", "R_96", "R_104", "R_109", "R_117", "R_122", "C_83", "C_84", "C_85", "J_7", "J_8", "J_9", "U_26", "U_27", "U_28"]:
    for pin_str, net in pin_to_net.items():
        if r_name in pin_str:
            print(f"  {pin_str:50} -> {net}")
