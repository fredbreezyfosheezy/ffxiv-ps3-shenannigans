#!/usr/bin/env python3
"""Gives every step of a vertex program to one unit.

A step may use the vector unit and the scalar unit at once. Of a program with some of these steps the RSX of a console
drew nothing at all, while RPCS3 takes them all. Which ones exactly is not known: taking apart only the step where both
units write one register was not enough, and one where each writes its own did no harm. So none is left. It costs a dozen
steps in the longest program.

  split.py FILE...      in place, what rsx-cgc -profile rsx_vp -bin wrote
"""
import struct, sys

VEC_SRC = {1: (0,), 2: (0, 1), 3: (0, 2), 4: (0, 1, 2), 13: (0,), 14: (0,), 15: (0,), 17: (), 21: (), 22: (0,)}
JUMPS = {8, 9, 10, 11, 12, 17, 18}


def source(step, k):
    """Kind (1 temporary), number, and the parts it reads."""
    a, b, c, d = step
    v = ((b & 255) << 9 | c >> 23, c >> 6 & 0x1ffff, (c & 63) << 11 | d >> 21)[k]
    return v & 3, v >> 2 & 63, {v >> s & 3 for s in (14, 12, 10, 8)}


def fields(step):
    a, b, c, d = step
    return {
        'vec': b >> 22 & 31, 'sca': b >> 27, 'vec_to': a >> 15 & 63, 'sca_to': d >> 7 & 63,
        'vec_parts': {i for i in range(4) if d >> 16 - i & 1}, 'sca_parts': {i for i in range(4) if d >> 20 - i & 1},
    }


def halves(step):
    a, b, c, d = step
    f = fields(step)
    if f['sca'] in JUMPS or a >> 26 & 1 or a >> 10 & 7 != 7 or a >> 13 & 1 or a >> 14 & 1 or a >> 29 & 1 or d >> 1 & 1:
        sys.exit('split.py: a step that cannot be taken apart: %08x %08x %08x %08x' % step)
    out = a >> 30 & 1  # The output belongs to the vector unit.
    va, vb, vc, vd = a, b & ~(31 << 27), c, d & ~(15 << 17) | 63 << 7
    if not out:
        vd |= 31 << 2
    if 2 not in VEC_SRC.get(f['vec'], (0, 1)):
        vc, vd = vc & ~63 | 3, vd & 0x1fffff | 0x302 << 21
    sa, sb, sc, sd = a & ~(1 << 30) | 63 << 15, b & ~(31 << 22) & ~255 | 13, 0x8106c080 | c & 63, d & ~(15 << 13)
    if out:
        sd |= 31 << 2
    vector, scalar = (va, vb, vc, vd & ~1), (sa, sb, sc, sd & ~1)
    # Each half must still find what the other had not written yet.
    kind, number, parts = source(step, 2)
    late = kind == 1 and number == f['vec_to'] and parts & f['vec_parts']
    early = any(source(step, k)[0] == 1 and source(step, k)[1] == f['sca_to'] and source(step, k)[2] & f['sca_parts']
                for k in VEC_SRC.get(f['vec'], (0, 1)))
    if late and early:
        sys.exit('split.py: the halves of a step need each other')
    both = [scalar, vector] if late else [vector, scalar]
    both[1] = both[1][:3] + (both[1][3] | d & 1,)
    return both


def split(data):
    magic, version, profile, size, code, length, params = struct.unpack('>IHHIIII', data[:24])
    if magic != 0x52535853 or version != 1 or profile != 1:
        sys.exit('split.py: not a vertex program of rsx-cgc')
    steps, made = [struct.unpack('>4I', data[i:i + 16]) for i in range(code, code + length, 16)], []
    for step in steps:
        f = fields(step)
        both = f['vec'] and f['sca']
        made += halves(step) if both else [step]
    more = (len(made) - len(steps)) * 16
    if not more:
        return data, 0
    out = bytearray(data[:code] + b''.join(struct.pack('>4I', *s) for s in made) + data[code + length:])
    end = code + length
    def move(at, form='>I'):
        v = struct.unpack('>I', out[at:at + 4])[0]
        if v >= end:
            out[at:at + 4] = struct.pack('>I', v + more)
    struct.pack_into('>I', out, 8, size + more)
    struct.pack_into('>I', out, 16, length + more)
    for at in (20, 28, 32):
        move(at)
    struct.pack_into('>H', out, 48, len(made))
    count = struct.unpack('>H', out[24:26])[0]
    for i in range(count):
        for at in (8, 12):
            move(params + more + 28 * i + at)
    return bytes(out), len(made) - len(steps)


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for name in sys.argv[1:]:
        data, n = split(open(name, 'rb').read())
        if n:
            open(name, 'wb').write(data)
        print('%s: %d steps taken apart' % (name, n))
