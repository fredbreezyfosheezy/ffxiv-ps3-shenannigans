"""Read camera and gait constants locally. Never execute the game or write its contents."""
import hashlib
import json
import math
from pathlib import Path
import struct
import sys

root = Path(__file__).resolve().parents[2]
metadata = Path(sys.argv[1]) if len(sys.argv) > 1 else root / 'work/scratch/xiv/recomp/meta/ffxivgame.1.23b.meta.json'
game = Path.home() / 'Games/FINAL FANTASY XIV/ffxivgame.exe'
data = game.read_bytes()
index = json.loads(metadata.read_text())
if index['build'] != '1.23b' or hashlib.sha256(data).hexdigest() != index['sha256']:
    sys.exit('The executable does not match the 1.23b function index.')
functions = {f['entry']: f['ranges'] for f in index['functions']}

# The matching PE has equal section and file alignment. These are virtual addresses.
def read(address, fmt='f'):
    return struct.unpack_from('<' + fmt, data, address - index['image_base'])[0]

def constant(entry, instruction, fmt='f'):
    if not any(start <= instruction < end for start, end in functions[entry]):
        sys.exit(f'Unexpected function boundary at {instruction:x}')
    # Absolute memory operand of the scalar loads and comparisons listed in docs/retail.md.
    return read(read(instruction + 4, 'I'), fmt)

distance = constant(0x61b5a0, 0x61bc31)
near = constant(0x611350, 0x611350)
far = constant(0x611350, 0x611375, 'd')
wide = constant(0x6195d0, 0x619957)
long = constant(0x6195d0, 0x61997f)
gate = read(read(0x6199b8 + 2, 'I'), 'd')
walk = constant(0x58b4e0, 0x58b9f0)
run = constant(0x58b4e0, 0x58ba00)
print(f'Distance {distance:g} ({near:g} to {far:g}), lens {wide:g} to {long:g}, gate {gate:g}')
print(f'Wide angle {math.degrees(2 * math.atan(gate / (2 * wide))):.3f} degrees')
print(f'Default movement entries 1 and 2: {walk:g}, {run:g}')

yaw = constant(0x7f3ba0, 0x7f3fcb, 'd')
lift = constant(0x7f3ba0, 0x7f40de, 'd')
low = constant(0x7f3ba0, 0x7f4103)
high = constant(0x7f3ba0, 0x7f4123)
threshold = constant(0x661270, 0x661484, 'd')
delay = read(read(0x6614c9 + 3, 'I'))
power = constant(0x7afd90, 0x7b0382)
start = constant(0x7afd90, 0x7b038a)
stop = constant(0x7afd90, 0x7b03d2)
print(f'Per tick at unit sensitivity: yaw {yaw:g}, lift {lift:g}, height {low:g} to {high:g}')
print(f'Run threshold {threshold:g}, walk delay {delay:g} ticks')
print(f'Fallback speed curve: {start:g} ticks at power {power:g}, stop in {stop:g} ticks')
