import sys
sys.path.insert(0, ".copperpilot")
from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

for j in ["J_4", "J_5", "J_6", "J_7", "J_8", "J_9"]:
    for pin_str, net in pin_to_net.items():
        if j in pin_str:
            print(f"{pin_str:40} -> {net}")
