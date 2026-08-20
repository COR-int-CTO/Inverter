import sys, os
sys.path.insert(0, os.path.abspath('.copperpilot'))
from altium_parser import parse_schdoc

records = parse_schdoc('AC-DC_PFC.SchDoc')

print("="*60)
print("RECORDS NEAR RELAYS (X: 2800..3600, Y: 4400..5200)")
print("="*60)

for idx, r in enumerate(records):
    rec_type = r.get('RECORD')
    # Try to find x, y
    x = float(r.get('X', r.get('LOCATION.X', 0))) if (r.get('X') or r.get('LOCATION.X')) else None
    y = float(r.get('Y', r.get('LOCATION.Y', 0))) if (r.get('Y') or r.get('LOCATION.Y')) else None
    
    if x is not None and y is not None:
        if 2800 <= x <= 3600 and 4400 <= y <= 5200:
            print(f"Record {rec_type} at ({x}, {y}): {r}")
    elif rec_type in ['2', '25', '27']: # Port, NetLabel, PowerPort
        print(f"Label/Port Record {rec_type}: Name={r.get('TEXT', r.get('NAME'))}, Pos=({r.get('X', r.get('LOCATION.X'))}, {r.get('Y', r.get('LOCATION.Y'))})")
