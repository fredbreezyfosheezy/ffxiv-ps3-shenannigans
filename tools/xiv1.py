"""Reads the map files of FINAL FANTASY XIV 1.23b (game version 2012.09.19.0001).

Only reads. Give it the folder that holds ffxivgame.exe.

  game = Game('/path/to/FINAL FANTASY XIV')
  layout = game.layout('61/5A/00/0A.DAT')   resources and placements of one map
  model = game.model(resource)              meshes and materials
  tex = game.texture(resource)              format, size, mip levels

Where the numbers come from: the chunk, texture and layout formats were first worked out by Seventh Umbral (BSD licence,
Jean-Philip Desjardins), further facts by XIVLegacy's notes. The code is our own. Model, texture and index data are
big-endian in the PC files, the layout and the material block little-endian.
"""
import collections, math, os, re, struct

import numpy as np

Resource = collections.namedtuple('Resource', 'name kind id path')
Material = collections.namedtuple('Material', 'name mode alpha params samplers files')
Mesh = collections.namedtuple('Mesh', 'name material count stride elements vertices indices')
Texture = collections.namedtuple('Texture', 'format width height mips cube')
Placement = collections.namedtuple('Placement', 'name part matrix')
Part = collections.namedtuple('Part', 'name resource low high')

POSITION, NORMAL, COLOUR, BINORMAL, UV, TANGENT, INDEX = 0, 2, 3, 4, (8, 9, 10, 11), 13, 255
SIZES = {0: 2, 1: 4, 2: 2, 3: 1, 4: 2, 6: 1}
FORMATS = {3: 'xrgb', 4: 'argb', 0x18: 'dxt1', 0x19: 'dxt3', 0x1a: 'dxt5'}


class FormatError(Exception):
    pass


def text(data, at):
    end = data.find(b'\0', at)
    return data[at:end if end >= 0 else None].decode('latin1')


def path_of(number):
    return 'data/%02X/%02X/%02X/%02X.DAT' % (number >> 24, number >> 16 & 255, number >> 8 & 255, number & 255)


def chunks(data, at, count):
    """The children of a chunk container: type, start of the payload, size of the payload."""
    for _ in range(count):
        kind, size, step = data[at:at + 4], *struct.unpack_from('>II', data, at + 8)
        yield kind.rstrip(b'\0').decode('latin1'), at + 16, size
        if not step:
            break
        at += step


def children(data, payload):
    """What is inside a container chunk. Its payload starts with the number of children and three spare words."""
    return chunks(data, payload + 16, struct.unpack_from('>I', data, payload)[0])


def rotation(x, y, z):
    """X first, then Y, then Z, for column vectors."""
    a, b, c, d, e, f = math.cos(x), math.sin(x), math.cos(y), math.sin(y), math.cos(z), math.sin(z)
    rx = np.array([[1, 0, 0], [0, a, -b], [0, b, a]])
    ry = np.array([[c, 0, d], [0, 1, 0], [-d, 0, c]])
    rz = np.array([[e, -f, 0], [f, e, 0], [0, 0, 1]])
    return rz @ ry @ rx


def transform(position, angles, scale):
    m = np.eye(4)
    m[:3, :3] = rotation(*angles) * np.array(scale)
    m[:3, 3] = position
    return m


class Section:
    """A SEDB file: a header of 48 bytes, for RES followed by a directory of further sections."""

    def __init__(self, data, at=0, path='', kind=''):
        if data[at:at + 4] != b'SEDB':
            raise FormatError('no SEDB at %#x' % at)
        self.data, self.at, self.path, self.kind = data, at, path, kind
        self.type = data[at + 4:at + 8].rstrip(b'\0 ').decode('latin1')
        self.body = at + 0x30

    def entries(self):
        d, at = self.data, self.body
        count, strings_at, strings, _ = struct.unpack_from('<4I', d, at)
        table = [struct.unpack_from('<4I', d, at + 16 + 16 * i) for i in range(count)]
        base = at + 16 + 16 * count
        kinds = [d[base + table[-2][1] + 4 * i:base + table[-2][1] + 4 * i + 4][::-1].strip(b'\0').decode('latin1')
                 for i in range(count)]
        names, p = [], base + strings_at
        for _ in range(strings):
            names.append(text(d, p))
            p += len(names[-1]) + 1
        for i, (_, offset, size, flag) in enumerate(table):
            if flag and size and d[base + offset:base + offset + 4] == b'SEDB':
                yield Section(d, base + offset, names[i] if i < len(names) else '', kinds[i])


class Model:
    def __init__(self, data):
        root = Section(data)
        self.materials, self.meshes, self.shapes = [], [], 0
        models = []
        def walk(section):
            for e in section.entries():
                if e.kind in ('brt', 'trb', 'bin'):
                    walk(e)
                elif data[e.body:e.body + 4] == b'SHD\0':
                    self.materials.append(self.material(data, e))
                elif data[e.body:e.body + 4] == b'WRB\0':
                    models.append(e)
        walk(root)
        for e in models:
            self.read(data, e.body)

    @staticmethod
    def material(data, section):
        files, found = [], None
        for kind, at, size in children(data, section.body + 16):
            if kind == 'FILE':
                _, _, code = struct.unpack_from('>3I', data, at)
                length = struct.unpack_from('>I', data, at + code + 16)[0]
                files.append((text(data, at + 12), data[at + code + 32:at + code + 32 + length]))
            elif kind == 'PRAM':
                mode, _, alpha, count, _, _, samplers = struct.unpack_from('<HHfIIII', data, at)
                found = at, mode, alpha, count, samplers
        if not found:
            raise FormatError('material without PRAM')
        at, mode, alpha, count, samplers = found
        lists, p = [], at + 32
        for n in (count, count, samplers, samplers):
            lists.append(struct.unpack_from('<%dI' % n, data, p))
            p += 4 * n
        params, maps = {}, {}
        for a, b in zip(lists[0], lists[1]):
            pixel, _, n, _ = struct.unpack_from('<4B', data, at + a)
            params[('ps_' if pixel else 'vs_') + text(data, at + b)] = struct.unpack_from('<%df' % n, data, at + a + 16)
        for a, b in zip(lists[2], lists[3]):
            strings, p = [], at + a + 32
            while data[p]:
                strings.append(text(data, p))
                p += len(strings[-1]) + 1
            maps[text(data, at + b)] = strings
        return Material(section.path, mode, alpha, params, maps, files)

    def read(self, data, at):
        kind, payload, _ = next(chunks(data, at, 1))
        for kind, p, _ in children(data, payload):
            if kind != 'MDLC':
                continue
            for kind, p, _ in children(data, p):
                if kind != 'MDL':
                    continue
                # Every one is a shape of its own: the rock, the beams, a layer over both. None is for the distance.
                self.shapes += 1
                for kind, q, _ in children(data, p):
                    if kind == 'MESH':
                        self.mesh(data, q)

    def mesh(self, data, payload):
        name, streams = '', []
        for kind, p, size in children(data, payload):
            if kind == 'STR':
                name = text(data, p)
            elif kind == 'STMS':
                count, vertices, stride, _ = struct.unpack_from('>4I', data, p)
                elements = {}
                for i in range(count):
                    _, offset, form, parts, usage, _ = struct.unpack_from('>HHIIHH', data, p + 16 + 16 * i)
                    elements[usage] = offset, form, parts
                start = p + 16 + 16 * count
                streams.append((elements, vertices, stride, data[start:start + vertices * stride]))
        index = [s for s in streams if INDEX in s[0]]
        vertex = [s for s in streams if POSITION in s[0]]
        if len(index) != 1 or len(vertex) != 1:
            raise FormatError('mesh %s has %d streams' % (name, len(streams)))
        indices = np.frombuffer(index[0][3], '>u2')
        elements, count, stride, raw = vertex[0]
        if len(indices) % 3 or (len(indices) and indices.max() >= count):
            raise FormatError('mesh %s: bad indices' % name)
        self.meshes.append(Mesh(name, self.find(name), count, stride, elements, raw, indices))

    def find(self, name):
        """A mesh names its material. The path of the material's section ends with that name."""
        for i, m in enumerate(self.materials):
            if os.path.basename(m.name).split('.')[0] == name:
                return i
        for i, m in enumerate(self.materials):
            if name in m.name:
                return i
        return -1


def element(mesh, usage):
    """One attribute of all vertices as numbers, or None."""
    if usage not in mesh.elements:
        return None
    offset, form, parts = mesh.elements[usage]
    kind = {0: '>u2', 1: '>f4', 2: '>f2', 3: 'u1', 4: '>i2', 6: 'i1'}[form]
    raw = np.frombuffer(mesh.vertices, 'u1').reshape(mesh.count, mesh.stride)
    return raw[:, offset:offset + SIZES[form] * parts].copy().view(kind).reshape(mesh.count, parts)


def walls(data):
    """What one bumps into, out of a file of kind bhp: corners (n x 3), triangles (n x 3) and what each is made of, a number."""
    at = data.find(b'PHB.GBD')
    if data[:7] != b'SEDBPHB' or at < 0:
        raise FormatError('not a collision file')
    corners, n = struct.unpack_from('<II', data, at + 0x38)
    faces, m = struct.unpack_from('<II', data, at + 0x60)
    p = np.frombuffer(data, '<f4', 3 * n, at + corners).reshape(-1, 3)
    f = np.frombuffer(data, '<u2', 4 * m, at + faces).reshape(-1, 4)
    low, high = (np.frombuffer(data, '<f4', 3, at + k) for k in (0x40, 0x50))
    if f[:, :3].max(initial=0) >= n or np.any(p < low - .01) or np.any(p > high + .01):
        raise FormatError('its corners do not lie in its box')
    return p, f[:, :3], f[:, 3]


class Layout:
    def __init__(self, data):
        if data[:16] != b'MapLayoutResourc':
            raise FormatError('not a map layout')
        self.data = data
        header, count = struct.unpack_from('<II', data, 0x20)
        self.resources = {}
        for i in range(count):
            name, kind, number = struct.unpack_from('<16s4sI', data, 0x40 + 32 * i)
            if number:
                # A model and its collision file can have the same name, so the kind belongs to the key.
                name, kind = name.split(b'\0')[0].decode('latin1'), kind.rstrip(b'\0').decode('latin1')
                self.resources[kind, name] = Resource(name, kind, number, path_of(number))
        self.base = header + 0x30
        _, _, _, nodes = struct.unpack_from('<IIHH', data, self.base)
        self.nodes = struct.unpack_from('<%dI' % nodes, data, self.base + 24)[1:]
        self.kinds = {n: self.string(self.word(self.word(n + 4) + 8)) for n in self.nodes if self.word(n + 4)}

    def word(self, at):
        return struct.unpack_from('<I', self.data, self.base + at)[0]

    def floats(self, at, n=3):
        return struct.unpack_from('<%df' % n, self.data, self.base + at)

    def string(self, at):
        return text(self.data, self.base + at)

    def name(self, node):
        return self.string(self.word(node + 8))

    def part(self, node):
        return Part(self.name(node), self.string(self.word(node + 0x20)), self.floats(node + 0x3c), self.floats(node + 0x48))

    def matrix(self, at, turn, scale):
        return transform(self.floats(at), self.floats(self.word(turn)), self.floats(self.word(scale)))

    def placements(self, walls=False):
        """Every model in the map with where it stands. With walls: every collision file instead, as (its name, where it stands)."""
        found = []
        def follow(node, matrix, name, depth):
            kind = self.kinds.get(node, '')
            if kind == 'BaseObjects/Attribute/AttributeBaseObject':
                if walls:
                    found.append((self.string(self.word(node + 0x24)), matrix))
            elif kind in ('BaseObjects/BG/BGPartsBaseObject', 'BaseObjects/BG/BGChipBaseObject'):
                if not walls:
                    found.append(Placement(name, self.part(node), matrix))
            elif kind == 'RefObjects/UnitTree/UnitTreeObject' and depth < 8:
                items, count = self.word(node + 0x30), self.word(node + 0x34)
                for i in range(count):
                    at = items + 48 * i
                    follow(self.word(at + 24), matrix @ self.matrix(at, at + 12, at + 16), name, depth + 1)
        for node in self.nodes:
            if self.kinds.get(node) == 'RefObjects/InstanceObject':
                follow(self.word(node + 0x3c), self.matrix(node + 0x20, node + 0x2c, node + 0x30), self.name(node), 0)
        return found


class Game:
    def __init__(self, folder):
        self.folder = folder
        with open(os.path.join(folder, 'game.ver')) as f:
            self.version = f.read().strip()

    def load(self, path):
        with open(os.path.join(self.folder, path), 'rb') as f:
            return f.read()

    def layout(self, path):
        return Layout(self.load(path if path.startswith('data/') else 'data/' + path))

    def model(self, resource):
        return Model(self.load(resource.path))

    def texture(self, resource):
        return texture(self.load(resource.path))


def texture(data):
    at = data.find(b'GTEX')
    if at < 0:
        raise FormatError('no GTEX')
    form, count, _, flags = struct.unpack_from('4B', data, at + 6)
    width, height, _, table, start = struct.unpack_from('>HHHII', data, at + 10)
    if form not in FORMATS:
        raise FormatError('texture format %#x' % form)
    if data[:4] == b'PWIB':  # The pixels are in the second half of the file.
        base = struct.unpack_from('>I', data, 12)[0] if not start else at + start
    else:
        base = at + start
    mips = []
    for i in range(count):
        offset, size = struct.unpack_from('>II', data, at + table + 8 * i)
        mips.append(data[base + offset:base + offset + size])
    return Texture(FORMATS[form], width, height, mips, bool(flags & 1))
