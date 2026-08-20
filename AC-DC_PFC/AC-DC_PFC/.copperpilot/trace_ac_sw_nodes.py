import sys
sys.path.insert(0, ".copperpilot")
from altium_netlist_extractor import get_netlist

components, comp_names, named_nets, pin_to_net = get_netlist()

for net_name in ["Net_Auto_115", "Net_Auto_116", "Net_Auto_117", "Net_Auto_134"]:
    print(f"\nNet: {net_name}")
    for it in named_nets.get(net_name, []):
        print(f"  {it[0]:10} : {it[1]:40} at {it[2]}")
