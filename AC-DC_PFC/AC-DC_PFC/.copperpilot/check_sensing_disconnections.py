from altium_netlist_extractor import get_netlist
from parse_all_components import records

components, comp_names, named_nets, pin_to_net = get_netlist()

print("=== CHECKING RESISTORS R89, R90, R102, R103, R115, R116 ===")
for cid, c in components.items():
    cname = comp_names[cid]
    if any(r in cname for r in ["R_89", "R_90", "R_102", "R_103", "R_115", "R_116"]):
        print(f"\n{cname} at {c['location']}:")
        for p in c['pins']:
            pkey = f"{cname}.{p['pin_num']}({p['pin_name']})"
            net = pin_to_net.get(pkey, "UNCONNECTED")
            print(f"  Pin {p['pin_num']} tip=({p['x']}, {p['y']}) raw=({p['raw_x']}, {p['raw_y']}) -> Net {net}")

print("\n=== CHECKING PORTS NEARBY ===")
for r in records:
    if r.get("RECORD") == "18":
        name = r.get("Name")
        x = float(r.get("Location.X", 0))
        y = float(r.get("Location.Y", 0))
        if 550 <= x <= 750:
            print(f"Port '{name}' at ({x}, {y})")
