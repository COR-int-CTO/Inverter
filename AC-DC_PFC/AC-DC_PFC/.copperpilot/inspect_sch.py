import sys
import os

try:
    import olefile
    has_ole = True
except ImportError:
    has_ole = False

print(f"Python: {sys.version}")
print(f"has olefile: {has_ole}")

sch_path = "AC-DC_PFC.SchDoc"
if os.path.exists(sch_path):
    print(f"File size: {os.path.getsize(sch_path)} bytes")
