from inspect_components import records

for i in [0, 1, 2, 29, 30, 31, 32, 33, 34, 50, 100, 200, 500]:
    if i < len(records):
        print(f"--- RECORD {i} ---")
        print(records[i])
