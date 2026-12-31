#!/usr/bin/env python3
"""Packs one map of FFXIV 1.23b for the viewers.

  pack.py GAME MAP OUT.zone [--name NAME] [--eye X Y Z DEGREES]     MAP is the layout file, such as 61/5A/00/0A.DAT

The pack holds game data, so keep it to yourself. Every number in it is big-endian, which is how the PS3 reads and how
the game stores its models: vertices and texture blocks go in unchanged apart from their order.

  header   512 bytes   'XZN1', counts, offsets, whole size, name, colour of the sky, places to stand, light, people, see Packer.write
  texture   16 bytes   format (1, 3 or 5 for DXT, 8 for ARGB), mips, width, height, 1 if its green is in alpha, offset, size
  material  32 bytes   flags and what glows (3 bits red, 3 green, 2 blue in the high byte), alpha reference, textures: base,
                       second layer, mask, bumps, tint, bumps of the second layer, shine (-1 for none)
  mesh      24 bytes   material, vertices, first vertex (bytes), first index (bytes), indices, spare
  model     40 bytes   first mesh, meshes, middle and half size of the box its corners are measured in, spare
  place     68 bytes   model, middle and radius of a ball around it, 3 rows of 4
  vertex    32 bytes   position (4 x s16), normal (4 x u8), colour (4 x u8), 2 texture positions (2 x half), the way up the
                       picture (4 x u8, the last says on which side its width lies), blend (4 x u8)
"""
import argparse, os, struct, sys

import numpy as np

import chara, xiv1

BLEND, TEST, TWOSIDED, ADD, SHADEONLY, WATER = 1, 2, 4, 8, 16, 32
# The way to the sun, three colours (of the sun, of the light from below, and of how much more comes from above), and
# how bright the character is in it: the maps have shade painted into their corners, and he does not.
LIGHT = (.4, .8, .45), (1.08, .94, .72), (.60, .54, .48), (.40, .47, .60), .95
CODES = {'dxt1': 1, 'dxt3': 3, 'dxt5': 5, 'argb': 8, 'xrgb': 8}


def layers(material):
    """The pictures of a material in the order of its samplers, by what the end of their name says: ch is colour, ah is
    a mask, sh is shine, nh is the normal map."""
    found = {'ch': [], 'ah': [], 'sh': [], 'nh': []}
    for name, strings in sorted(material.samplers.items()):
        if name.startswith('_sampler') and len(strings) > 3 and strings[3] == 'bxt':
            kind = strings[0].split('.')[0].split('_')[-1]
            found.setdefault(kind, []).append(strings[2])
    return found


class Packer:
    def __init__(self, game, layout):
        self.game, self.layout = game, layout
        self.textures, self.materials, self.meshes, self.models, self.places = [], [], [], [], []
        self.pixels, self.vertices, self.indices = bytearray(), bytearray(), bytearray()
        self.known, self.skipped = {}, []

    def texture(self, name, bump=False):
        key = 'texture', name
        if key not in self.known:
            t = self.game.texture(self.layout.resources['bxt', name])
            self.pixels += bytes(-len(self.pixels) % 128)
            at, data = len(self.pixels), b''.join(t.mips)
            if t.cube:
                raise xiv1.FormatError('cube map as a surface: ' + name)
            self.pixels += data
            self.known[key] = len(self.textures)
            # Bump pictures in DXT5 keep in alpha what others have in green. Marked, and the graphics chip swaps them.
            self.textures.append(struct.pack('>BBHHHII', CODES[t.format], len(t.mips), t.width, t.height, bump and t.format == 'dxt5', at, len(data)))
        return self.known[key]

    def material(self, m):
        maps = layers(m)
        base = [self.texture(n) for n in maps['ch'][:2]] + [-1, -1]
        shade = self.texture(maps['ah'][0]) if maps['ah'] else -1
        bumps = [self.texture(n, True) for n in maps['nh'][:2]] + [-1, -1]
        shine = self.texture(maps['sh'][0]) if maps['sh'] else -1
        flags = (BLEND if m.mode & 1 else 0) | (TEST if m.mode & 2 else 0) | (0 if m.mode & 0x10 else TWOSIDED) | (ADD if m.mode & 0x100 else 0)
        if not maps['ch']:
            flags |= SHADEONLY if maps['ah'] else WATER if maps['nh'] else SHADEONLY
        def param(name, default=(1, 1, 1, 1)):
            return np.array((tuple(m.params.get('ps_' + name, default)) + (1, 1, 1, 1))[:4])
        def tinted(name, otherwise='diffuseColor'):  # Taken as shares of light, of which half looks like 73% on a screen.
            return np.clip(param(name, tuple(param(otherwise))) * param('modulateColor'), 0, None) ** (1 / 2.2)
        tint, two = tinted('diffuseColor'), None
        if shade >= 0 and base[1] < 0 and not flags & (BLEND | TEST):
            # One picture in two colours, such as clean and grimy, and the mask says where which. That goes into the colours
            # of the corners, see weathered, which saves reading the mask.
            other = tinted('multiDiffuseColor')
            top = np.maximum(np.maximum(tint, other), 1e-3)
            two, tint, shade = (maps['ah'][0], tint / top, other / top), top, -1
        tint = tuple(float(v) for v in tint)
        # Where there is a picture for the shine, its green says where it glows. In these maps that is next to nothing: a few
        # panes in shutters. So only what has none glows here, which is the glass of the lamps.
        glow = np.zeros(3) if maps['sh'] else np.clip(param('emissiveColor', (0, 0, 0))[:3], 0, 1)
        flags |= (round(glow[0] * 7) << 5 | round(glow[1] * 7) << 2 | round(glow[2] * 3)) << 8
        key = flags, round(m.alpha * 255), base[0], base[1], shade, tint, bumps[0], bumps[1], shine
        if ('material', key) not in self.known:
            self.known['material', key] = len(self.materials)
            self.materials.append(struct.pack('>HHhhhh4fhh', flags, round(m.alpha * 255), base[0], base[1], shade, bumps[0], *tint, bumps[1], shine))
        # In the fields the colours come first, then the mask. In the mine the mask lies between them.
        third = m.samplers.get('_sampler_02', ())
        mask_last = base[1] >= 0 and shade >= 0 and len(third) > 2 and third[2] == maps['ah'][0]
        return self.known['material', key], two, mask_last

    @staticmethod
    def leaves(corners):
        """Leaves are flat and light goes through them, so lit by their sides they would be black from below. So they look
        more to the sky."""
        out = np.frombuffer(corners, 'u1').reshape(-1, 32).copy()
        n = out[:, 8:11] / 127.5 - 1
        n = n * .5 + [0, 1.001, 0]
        out[:, 8:11] = np.round((n / np.linalg.norm(n, axis=1, keepdims=True) + 1) * 127.5)
        return out.tobytes()

    def weathered(self, mesh, corners, two):
        """The corners of a mesh, coloured by how much of each of its two colours there is around them."""
        name, first, second = two
        if ('mask', name) not in self.known:
            self.known['mask', name] = chara.picture(self.game.texture(self.layout.resources['bxt', name]))[..., 0]
        mask = self.known['mask', name]
        h, w = mask.shape
        out = np.frombuffer(corners, 'u1').reshape(mesh.count, 32).copy()
        at = xiv1.element(mesh, xiv1.UV[1] if xiv1.UV[1] in mesh.elements else xiv1.UV[0])[:, :2].astype('f8')
        triangles = np.asarray(mesh.indices).reshape(-1, 3)
        total, weight = np.zeros(mesh.count), np.zeros(mesh.count)
        steps = 8  # Points all over every triangle. Each counts for a corner by how near to it it is.
        for i in range(steps):
            for j in range(steps - i):
                share = np.array([i + 1 / 3, j + 1 / 3, steps - i - j - 2 / 3]) / steps
                p = np.tensordot(share, at[triangles], (0, 1))
                m = mask[np.floor((1 - p[:, 1]) % 1 * h).astype(int) % h, np.floor(p[:, 0] % 1 * w).astype(int) % w]
                for k in range(3):
                    np.add.at(total, triangles[:, k], m * share[k] ** 3), np.add.at(weight, triangles[:, k], share[k] ** 3)
        part = (total / np.maximum(weight, 1e-9))[:, None]
        out[:, 12:15] = np.clip(out[:, 12:15] * (first * (1 - part) + second * part)[:, :3] + .5, 0, 255)
        return out.tobytes()

    def vertex(self, mesh, mask_last=False):
        raw = np.frombuffer(mesh.vertices, 'u1').reshape(mesh.count, mesh.stride)
        out = np.zeros((mesh.count, 32), 'u1')
        def take(usage, to, size):
            if usage in mesh.elements:
                at, form, parts = mesh.elements[usage]
                n = min(size, xiv1.SIZES[form] * parts)
                if (usage == 0 and form == 4) or (usage in xiv1.UV and form == 2) or (usage in (2, 3, 4, 13) and form == 3):
                    out[:, to:to + n] = raw[:, at:at + n]
                    return True
                if usage in (3, 4) and form == 2:  # Some colours and weights are half floats.
                    c = np.nan_to_num(xiv1.element(mesh, usage).astype('f4'))
                    out[:, to:to + 4] = np.clip(c * 255 + .5, 0, 255).astype('u1')
                    return True
                raise xiv1.FormatError('attribute %d stored as %d' % (usage, form))
        if not take(0, 0, 8):
            raise xiv1.FormatError('no positions')
        out[:, 6:8] = 0x7f, 0xff
        if not take(2, 8, 4):
            out[:, 8:12] = 128, 255, 128, 0
        if not take(3, 12, 4):
            out[:, 12:16] = 128, 128, 128, 255
        # On layered grass the first two sets tile the colours. Only the third follows the mask.
        second = xiv1.UV[2] if mask_last and xiv1.UV[2] in mesh.elements else xiv1.UV[1]
        for i, u in enumerate((xiv1.UV[0], second)):
            if not take(u, 16 + 4 * i, 4) and i:
                out[:, 16 + 4 * i:20 + 4 * i] = out[:, 12 + 4 * i:16 + 4 * i]
        # The game counts v from the bottom of a picture. Turned here once, so that no viewer has to.
        v = out[:, [18, 19, 22, 23]].copy().view('>f2')
        v[:] = 1 - v
        out[:, [18, 19, 22, 23]] = v.view('u1')
        if not take(xiv1.TANGENT, 24, 4):  # Without one no bumps can be lit. Any way along the surface will do.
            out[:, 24:28] = 128, 128, 255, 255
        take(4, 28, 4)
        return out.tobytes()

    def model(self, part):
        key = 'model', part.resource, part.low, part.high
        if key not in self.known:
            shape = 'shape', part.resource
            if shape not in self.known:
                m, first = self.game.model(self.layout.resources['brt', part.resource]), len(self.meshes)
                for s in m.meshes:
                    if not len(s.indices):
                        continue
                    at, start = len(self.vertices), len(self.indices)
                    material, two, mask_last = self.material(m.materials[s.material])
                    corners = self.vertex(s, mask_last)
                    if two:
                        corners = self.weathered(s, corners, two)
                    if m.materials[s.material].mode & 2 and m.materials[s.material].mode & 0x410 != 0x10:  # 0x400: plants
                        corners = self.leaves(corners)
                    self.vertices += corners
                    self.indices += s.indices.astype('>u2').tobytes()
                    self.meshes.append(struct.pack('>6I', material, s.count, at, start, len(s.indices), 0))
                self.known[shape] = first, len(self.meshes) - first
            low, high = np.array(part.low), np.array(part.high)
            self.known[key] = len(self.models)
            self.models.append((self.known[shape], (low + high) / 2, (high - low) / 2))
        return self.known[key]

    def place(self, p):
        n = self.model(p.part)
        (_, count), middle, half = self.models[n]
        if not count:
            return
        m = p.matrix
        centre, radius = m[:3, :3] @ middle + m[:3, 3], float(np.abs(m[:3, :3] @ np.diag(half)).sum(1) @ np.ones(3))
        radius = min(radius, float(np.linalg.norm(half) * np.abs(np.linalg.svd(m[:3, :3])[1]).max()))
        self.places.append((n, struct.pack('>I4f12f', n, *centre, radius, *m[:3].ravel()).ljust(68, b'\0')[:68], centre))

    def slab(self, top, thick=.45):
        """A slab with these four upper corners, made of what the floor at its first end is made of."""
        top = np.asarray(top, float)
        middle, best = (top[0] + top[1]) / 2, None
        for n, raw, centre in self.places:
            if np.abs(centre - middle).max() > 80:
                continue
            m, ((first, count), mid, half) = np.array(struct.unpack('>12f', raw[20:68])).reshape(3, 4), self.models[n]
            for mesh in self.meshes[first:first + count]:
                material, corners, at, start, indices, _ = struct.unpack('>6I', mesh)
                v = np.frombuffer(self.vertices, 'u1', 32 * corners, at).reshape(-1, 32)
                w = (v[:, :6].copy().view('>i2') / 32767 * half + mid) @ m[:, :3].T + m[:, 3]
                t = w[np.frombuffer(self.indices, '>u2', indices, start).astype(int)].reshape(-1, 3, 3)
                up = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])
                flags = struct.unpack('>H', self.materials[material][:2])[0]
                flat = (np.abs(up[:, 1]) > .95 * np.linalg.norm(up, axis=1)) & (np.abs(t[:, :, 1].mean(1) - middle[1]) < .25)
                if flags & (BLEND | SHADEONLY | WATER) or not flat.any():
                    continue
                d = np.linalg.norm(t[flat].mean(1) - middle, axis=1) - np.sqrt(np.linalg.norm(up[flat], axis=1) / 2)
                if best is None or d.min() < best[0]:
                    best = d.min(), material, v[np.frombuffer(self.indices, '>u2', indices, start).astype(int).reshape(-1, 3)[flat][d.argmin()]][:, 12:15].mean(0)
        low, high = top.min(0) - [0, thick, 0], top.max(0)
        mid, half = (low + high) / 2, np.maximum((high - low) / 2, .01)
        under = top - [0, thick, 0]
        faces = [top[[0, 1, 2, 3]], *(np.array([top[a], top[b], under[a], under[b]]) for a, b in ((1, 0), (0, 2), (2, 3), (3, 1)))]
        vertices, indices = b'', b''
        for f in faces:
            n = np.cross(f[1] - f[0], f[2] - f[0])
            n /= np.linalg.norm(n)
            turned = f is faces[0] and n[1] < 0
            n = -n if turned else n
            along = f[1] - f[0]
            along /= np.linalg.norm(along)
            v = np.cross(n, along)
            at, out = len(vertices) // 32, np.zeros((4, 32), 'u1')
            out[:, :6] = np.ascontiguousarray(np.round((f - mid) / half * 32767).clip(-32767, 32767).astype('>i2')).view('u1').reshape(4, 6)
            out[:, 6:8], out[:, 8:11], out[:, 11], out[:, 12:15], out[:, 15] = (127, 255), np.round((n + 1) * 127.5), 0, best[2], 255
            uv = np.stack([(f - f[0]) @ along, (f - f[0]) @ v], 1) / 4
            out[:, 16:24] = np.ascontiguousarray(np.concatenate([uv, uv], 1).astype('>f2')).view('u1').reshape(4, 8)
            out[:, 24:27], out[:, 27] = np.round((v + 1) * 127.5), 255
            vertices += out.tobytes()
            order = (0, 2, 1, 1, 2, 3) if turned else (0, 1, 2, 2, 1, 3)
            indices += np.array([at + i for i in order], '>u2').tobytes()
        self.vertices += bytes(-len(self.vertices) % 32)
        self.indices += bytes(-len(self.indices) % 2)
        self.meshes.append(struct.pack('>6I', best[1], len(vertices) // 32, len(self.vertices), len(self.indices), len(indices) // 2, 0))
        self.vertices += vertices
        self.indices += indices
        self.models.append(((len(self.meshes) - 1, 1), mid, half))
        self.places.append((len(self.models) - 1, struct.pack('>I4f12f', len(self.models) - 1, *mid, float(np.linalg.norm(half)), 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0).ljust(68, b'\0'), mid))

    def write(self, path, name, spots, sky=(12, 14, 20), light=LIGHT, people=0, outside=False):
        """Spots are x, y, z and the way one looks, in degrees from +z. Sixteen at most. For the light see LIGHT. People are
        how many the viewer lets walk around. Outside, 1 or more, the light comes from the sky of that number, and the light here only counts without one."""
        self.places.sort(key=lambda p: p[0])
        blocks = [b''.join(self.textures), b''.join(self.materials), b''.join(self.meshes),
                  b''.join(struct.pack('>II6fII', *s, *a, *b, 0, 0) for s, a, b in self.models),
                  b''.join(p[1] for p in self.places), bytes(self.vertices), bytes(self.indices), bytes(self.pixels)]
        at, offsets = 512, []
        for b in blocks:
            at += -at % 128
            offsets.append(at)
            at += len(b)
        head = struct.pack('>4s5I', b'XZN1', len(self.textures), len(self.materials), len(self.meshes), len(self.models), len(self.places))
        head += struct.pack('>9I', *offsets, at) + name.encode('latin1')[:59].ljust(60, b'\0') + struct.pack('>4B', 0, *sky)
        head += struct.pack('>I', len(spots[:16])) + b''.join(struct.pack('>4f', *s) for s in spots[:16])
        with open(path, 'wb') as f:
            f.write(head.ljust(384, b'\0') + struct.pack('>13f2I', *(v for part in light[:4] for v in part), light[4], people, outside).ljust(128, b'\0'))
            for o, b in zip(offsets, blocks):
                f.write(bytes(o - f.tell()))
                f.write(b)
        return at


def main():
    a = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    a.add_argument('game'), a.add_argument('map'), a.add_argument('out')
    a.add_argument('--name', default='')
    a.add_argument('--eye', nargs=4, type=float)
    o = a.parse_args()
    game = xiv1.Game(o.game)
    layout = game.layout(o.map)
    p = Packer(game, layout)
    for q in layout.placements():
        p.place(q)
    if not p.places:
        sys.exit('nothing to draw in this map')
    eye = o.eye or [*np.median([c for _, _, c in p.places], 0), 0]
    size = p.write(o.out, o.name or o.map, [eye])
    print('%s: %d textures, %d materials, %d meshes, %d models, %d places, %.1f MB (%.1f vertices and indices, %.1f pixels)' % (
        os.path.basename(o.out), len(p.textures), len(p.materials), len(p.meshes), len(p.models), len(p.places), size / 1048576,
        (len(p.vertices) + len(p.indices)) / 1048576, len(p.pixels) / 1048576))


if __name__ == '__main__':
    main()
