from inspect_components import records

print("Sample RECORD=1 keys:", list(records[3].keys()) if len(records)>3 else "")
for i in range(min(50, len(records))):
    r = records[i]
    rtype = r.get("RECORD")
    if rtype in ["1", "34", "41", "2", "17", "25", "27"]:
        print(f"Rec {i}: TYPE={rtype}, TEXT={r.get('TEXT')}, NAME={r.get('NAME')}, VAL={r.get('VALUE')}, DES={r.get('DESIGNATOR')}, PIN={r.get('PINCONGLOMERATE')}, OWNER={r.get('OWNERINDEX')}")
