"""Reads the characters of FINAL FANTASY XIV 1.23b: models with joints, skeletons and motions.

  body = CharacterModel(open('client/chara/pc/c001/equ/e001/top_mdl/0001', 'rb').read())
  skeleton = Skeleton(open('client/chara/pc/c001/skl/0001', 'rb').read())
  motions = Motions(open('client/chara/pc/c001/act/emp_emp/bid/base/0000', 'rb').read())
  pose = skeleton.pose(motions['cbnm_id0'], frame)      one 4x4 for every joint, points are rows: p' = p @ m

What the files look like is known from XIVLegacy's notes on 1.23b (facts only) and from Seventh Umbral. The code is our own.
"""
import math, struct

import numpy as np

import xiv1


def parts(data):
    """A PWIB file: its directory, and where the pixels of its pictures begin."""
    if data[:4] != b'PWIB':
        return data, len(data)
    first, second = struct.unpack_from('>I', data, 8)[0], struct.unpack_from('>I', data, 12)[0]
    return data[first:], second - first


def sections(section):
    for e in section.entries():
        yield e
        if e.kind in ('brt', 'trb', 'bin') and section.data[e.at + 4:e.at + 8] == b'RES ':
            yield from sections(e)


class CharacterModel(xiv1.Model):
    """meshes as in xiv1.Model. For each mesh there are in joints: the names its corners count, and in groups: the names of
    parts that can be left out with their indices. box: what the positions are measured in."""

    def __init__(self, data):
        data, _ = parts(data)
        self.joints, self.groups, self.boxes, self.box, self.skeletons = [], [], [], None, []
        super().__init__(data)
        for e in sections(xiv1.Section(data)):
            if e.type == 'SKL':
                self.skeletons.append(Skeleton(data, e.at))

    def read(self, data, at):
        kind, payload, _ = next(xiv1.chunks(data, at, 1))
        for kind, p, _ in xiv1.children(data, payload):
            if kind != 'MDLC':
                continue
            for kind, p, _ in xiv1.children(data, p):
                if kind != 'MDL':
                    continue
                inside = list(xiv1.children(data, p))
                box = None
                for kind, q, _ in inside:
                    if kind == 'AABB':
                        for kind, r, _ in xiv1.children(data, q):
                            if kind == 'COMP':
                                box = struct.unpack_from('>6f', data, r)
                for kind, q, _ in inside:
                    if kind == 'MESH':
                        self.mesh(data, q)
                        self.boxes.append(box)
                        self.extras(data, q)

    def extras(self, data, payload):
        joints, groups = [], []
        for kind, p, size in xiv1.children(data, payload):
            if kind == 'ENVD':
                joints.append(xiv1.text(data, p + struct.unpack_from('>H', data, p)[0]))
            elif kind == 'PGRP':
                groups.append((data[p:p + size]))
        self.joints.append(joints), self.groups.append(groups)


def turned(q):
    """The matrix of a quaternion x, y, z, w for points as rows. Takes many at once."""
    x, y, z, w = np.moveaxis(np.asarray(q, float), -1, 0)
    return np.stack([np.stack([1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w)], -1),
                     np.stack([2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w)], -1),
                     np.stack([2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y)], -1)], -2)


class Skeleton:
    """names, parents (-1 for none), and how every joint stands to its parent: moved, turn (x, y, z, w), scale."""

    def __init__(self, data, at=None):
        if at is None:
            data, _ = parts(data)
            at = next(e.at for e in sections(xiv1.Section(data)) if e.type == 'SKL')
        count, strings_at, strings = struct.unpack_from('<3I', data, at + 0x30)
        first = at + 0x40 + 16 * count
        size = struct.unpack_from('<I', data, at + 0x48)[0]
        if data[at:at + 8] != b'SEDBSKL ' or size % 176:
            raise xiv1.FormatError('not a skeleton')
        table, p = [], first + strings_at
        for _ in range(strings):
            table.append(xiv1.text(data, p))
            p += len(table[-1]) + 1
        self.names, self.parents, self.moved, self.turn, self.scale = [], [], [], [], []
        for r in range(first, first + size, 176):
            self.names.append(table[struct.unpack_from('<I', data, r)[0]])
            self.parents.append(struct.unpack_from('<i', data, r + 0x38)[0])
            self.moved.append(struct.unpack_from('<3f', data, r + 0x10))
            self.turn.append(struct.unpack_from('<4f', data, r + 0x1c))
            self.scale.append(struct.unpack_from('<3f', data, r + 0x2c))
        self.moved, self.turn, self.scale = (np.array(v, float).reshape(-1, n) for v, n in ((self.moved, 3), (self.turn, 4), (self.scale, 3)))
        self.rest = None if any(p < -1 for p in self.parents) else self.matrices(self.moved, self.turn, self.scale)

    def joined(self, others):
        """With the joints that a face or hair brings along. Their first ones hang on a joint of the body."""
        s = Skeleton.__new__(Skeleton)
        s.names, s.parents = list(self.names), list(self.parents)
        for o in others:
            base = len(s.names)
            s.names += o.names
            s.parents += [p & 0xffff if p < 0 else base + p for p in o.parents]
        s.moved, s.turn, s.scale = (np.concatenate([getattr(k, n) for k in (self, *others)]) for n in ('moved', 'turn', 'scale'))
        s.rest = s.matrices(s.moved, s.turn, s.scale)
        return s

    def matrices(self, moved, turn, scale):
        """A joint's scale does not lengthen the way to its children, it is only handed on to them."""
        local, out, sizes, turns = turned(turn), [], [], []
        for i, p in enumerate(self.parents):
            over = out[p] if p >= 0 else np.eye(4)
            m = np.eye(4)
            sizes.append(scale[i] * (sizes[p] if p >= 0 else 1))
            turns.append(local[i] @ (turns[p] if p >= 0 else np.eye(3)))
            m[:3, :3] = sizes[-1][:, None] * turns[-1]
            m[3, :3] = (np.append(moved[i], 1) @ over)[:3]
            out.append(m)
        return np.array(out)

    def pose(self, motion, frame):
        moved, turn, scale = self.moved.copy(), self.turn.copy(), self.scale.copy()
        motion.apply(frame, moved, turn, scale)
        return self.matrices(moved, turn, scale)

    def bends(self, pose):
        """What takes a corner from where it was made to where it goes."""
        return np.linalg.inv(self.rest) @ pose


def key(raw):
    """48 bits: the frame within its 32, and a turn as three numbers. See the table in docs/characters.md."""
    v = int.from_bytes(raw, 'big')
    t = (v & 0x1ffff) / 131071
    w = 1 - t * t
    s = math.sqrt(max(0, 1 - w * w))
    m = v >> 17 & 0x3fffff
    i = math.isqrt(m)
    a, b = (1 - i / 2047) * math.pi / 2, math.pi / 2 * (m - i * i) / (2 * i) if i else 0
    x, y, z = math.cos(b) * math.cos(a) * s, math.sin(a) * s, math.sin(b) * math.cos(a) * s
    x, y, z = -x if v >> 41 & 1 else x, -y if v >> 40 & 1 else y, -z if v >> 39 & 1 else z
    q = np.array([x, y, z, w])
    return v >> 43 & 31, -q if v >> 42 & 1 else q


def between(a, b, t):
    d = float(a @ b)
    if d < 0:
        a, d = -a, -d
    if d < .999:
        h = math.acos(d)
        q = (math.sin((1 - t) * h) * a + math.sin(t * h) * b) / math.sin(h)
    else:
        q = (1 - t) * a + t * b
    return q / np.linalg.norm(q)


class Motion:
    """turns: joint -> [(frame, quaternion)], lanes: (joint, 0..2 moved or 3..5 scale) -> [(frame, value)]."""

    def __init__(self, data, at):
        size, = struct.unpack_from('<H', data, at + 14)
        p, tables = at + size, []
        for _ in range(3):
            n, = struct.unpack_from('<I', data, p)
            tables.append(struct.unpack_from('<%dI' % n, data, p + 4))
            p += 4 + 4 * n
        names = [xiv1.text(data, at + o) for o in tables[1]]
        self.groups = [xiv1.text(data, at + o) for o in tables[2]]
        found = {names[struct.unpack_from('<I', data, at + o)[0]]: at + o + 16 for o in tables[0]}
        head = found['Header']
        self.rate, self.length = struct.unpack_from('<2f', data, head)
        self.adds = bool(data[head + 12] & 1)
        self.turns, self.lanes, self.pairs = {}, {}, []
        if 'SpuBinary' not in found:
            raise xiv1.FormatError('a motion without SpuBinary')
        b = found['SpuBinary'] + 16
        for pair in range(data[b]):
            where, count = struct.unpack_from('>II', data, b + 16 + 8 * pair)
            used = set()
            for d in range(b + where, b + where + 8 * count, 8):
                c, _, channels, _ = struct.unpack_from('>IHBB', data, d)
                c += b
                for _ in range(channels + 1):
                    joint, _, kind, n = struct.unpack_from('>HBBH', data, c)
                    used.add(joint)
                    if kind < 2:
                        groups = data[c + 8:c + 8 + (n & 0xff7f)]
                        q, keys = c + 8 + (len(groups) + 3 & ~3), []
                        if not n & 0x80:
                            raise xiv1.FormatError('the other kind of turn')
                        for g, many in enumerate(groups):
                            for _ in range(many):
                                f, turn = key(data[q:q + 6])
                                keys.append((32 * g + f, turn))
                                q += 6
                        if keys:
                            self.turns[joint] = keys
                        c = q
                    elif 4 <= kind <= 9:
                        base, reach = struct.unpack_from('>2f', data, c + 8)
                        counts, wide = data[c + 16:c + 16 + (n & 0x7fff)], n >> 15
                        q, keys = c + 16 + len(counts), []
                        for g, many in enumerate(counts):
                            for i in range(many):
                                if wide:
                                    v, = struct.unpack_from('>H', data, q + many + 2 * i)
                                    v = (v & 0x7fff) / 32767 * (-1 if v >> 15 else 1)
                                else:
                                    v = data[q + many + i]
                                    v = (v & 0x7f) / 127 * (-1 if v >> 7 else 1)
                                keys.append((255 * g + data[q + i], base + reach * v))
                            q += many * (3 if wide else 2)
                        if keys:
                            self.lanes[joint, kind - 4] = keys
                        c = b + (q - b + 3 & ~3)
                    elif 11 <= kind <= 16:
                        self.lanes[joint, kind - 11] = [(0, struct.unpack_from('>f', data, c + 8)[0])]
                        c += 12
                    else:
                        raise xiv1.FormatError('channel of kind %d' % kind)
            self.pairs.append(used)

    @staticmethod
    def around(keys, frame):
        if frame <= keys[0][0]:
            return keys[0], keys[0], 0
        for a, b in zip(keys, keys[1:]):
            if frame < b[0]:
                return a, b, (frame - a[0]) / (b[0] - a[0])
        return keys[-1], keys[-1], 0

    def apply(self, frame, moved, turn, scale):
        for joint, keys in self.turns.items():
            a, b, t = self.around(keys, frame)
            turn[joint] = between(a[1], b[1], t) if t else a[1]
        for (joint, lane), keys in self.lanes.items():
            a, b, t = self.around(keys, frame)
            (moved if lane < 3 else scale)[joint, lane % 3] = a[1] + (b[1] - a[1]) * t


class Motions(dict):
    """The motions of one file by the last part of their names."""

    def __init__(self, data):
        super().__init__()
        data, _ = parts(data)
        for e in xiv1.Section(data).entries():
            if data[e.at:e.at + 8] == b'SEDBmtb\0':
                self[e.path.replace('\\', '/').split('/')[-1]] = e.at
        self.data = data

    def __getitem__(self, name):
        at = super().__getitem__(name)
        return Motion(self.data, at)


def pictures(data):
    """The pictures of a texture file by name, c001e001t_d and the like."""
    whole = data
    data, _ = parts(data)
    found = {}
    base = struct.unpack_from('>I', whole, 12)[0]
    for e in xiv1.Section(data).entries():
        if e.type != 'txb':  # Gloves bring the sound of clapping.
            continue
        at = data.find(b'GTEX', e.at)
        form, count, _, flags = struct.unpack_from('4B', data, at + 6)
        width, height, _, table, start = struct.unpack_from('>HHHII', data, at + 10)
        mips = []
        for i in range(count):
            offset, size = struct.unpack_from('>II', data, at + table + 8 * i)
            mips.append(whole[base + start + offset:base + start + offset + size])
        found[e.path.replace('\\', '/').split('/')[-1]] = xiv1.Texture(xiv1.FORMATS[form], width, height, mips, bool(flags & 1))
    return found
