from parse_all_components import components

hash_comps = {}
for c in components.values():
    lib = c['lib_ref']
    if len(lib) > 20 and not lib.startswith("UCC") and not lib.startswith("C3M") and not lib.startswith("MGJ") and not lib.startswith("AMC") and not lib.startswith("BLM") and not lib.startswith("TSV") and not lib.startswith("REF") and not lib.startswith("CAP") and not lib.startswith("RES") and not lib.startswith("Kle"):
        if lib not in hash_comps:
            hash_comps[lib] = []
        hash_comps[lib].append(c)

for hlib, clist in hash_comps.items():
    c0 = clist[0]
    print(f"=== LibRef: {hlib} (Count: {len(clist)}) ===")
    print(f"  Desc: {c0['desc']}")
    print(f"  Comment: {c0['comment']}")
    print(f"  Footprint: {c0['footprint']}")
    print(f"  Params: {c0['params']}")
    print(f"  Pins ({len(c0['pins'])}):")
    for p in c0['pins']:
        print(f"    Pin {p['pin_num']}: {p['pin_name']} (elec: {p['electrical']})")
