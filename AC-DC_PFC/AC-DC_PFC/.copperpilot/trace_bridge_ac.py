import sys
sys.path.insert(0, ".copperpilot")
from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

for pin_str, net in pin_to_net.items():
    if any(q in pin_str for q in ["Q_1_", "Q_4_", "Q_5_", "Q_6_", "Q_11_", "Q_12_", "Q_13_", "Q_14_", "Q_15_", "Q_16_", "Q_17_", "Q_18_"]):
        print(f"{pin_str:40} -> {net}")
