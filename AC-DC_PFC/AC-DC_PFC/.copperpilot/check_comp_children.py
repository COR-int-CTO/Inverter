from inspect_components import records

for i in range(29, 60):
    r = records[i]
    print(f"Rec {i} (internal {i-1}): Type={r.get('RECORD')} OwnerIndex={r.get('OwnerIndex')} Text={r.get('Text')} Name={r.get('Name')} Model={r.get('ModelName')} Des={r.get('Designator')} LibRef={r.get('LibReference')}")
