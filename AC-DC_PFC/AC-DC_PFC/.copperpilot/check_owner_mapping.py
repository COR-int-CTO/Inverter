from inspect_components import records

print(f"Total raw records: {len(records)}")

for i in range(len(records)):
    r = records[i]
    rtype = r.get("RECORD")
    if rtype == "1":
        print(f"Rec {i}: Component LibRef={r.get('LibReference')}")
        # print next 10 records
        for j in range(i+1, min(i+15, len(records))):
            rj = records[j]
            print(f"   Rec {j}: Type={rj.get('RECORD')} OwnerIndex={rj.get('OwnerIndex')} Text={rj.get('Text')} Name={rj.get('Name')} Model={rj.get('ModelName')} Des={rj.get('Designator')}")
        break
