#!/usr/bin/env python3
"""Prepares the sky for the PS3 viewer: how it and the light change over a day in four kinds of weather, the stars, the
sun, the moon, Dalamud and the clouds.

  sky.py GAME OUT.sky [REGION]     thanalan or noscea

The game keeps the weather of a region in map layouts of their own: one layout with what stands in the sky and one for each
weather. In these lie timelines ("SEDBSCB"), which name who they move and carry curves
over a day of 240 steps, ten an hour. See docs/sky.md for what each number turned out to mean. Needs Python 3 and numpy.
"""
import collections, os, struct, sys

import numpy as np

import xiv1

WEATHERS = [('fair', 'suny'), ('clear', 'fine'), ('overcast', 'clod'), ('fog', 'mist')]  # What the viewer calls it, and the game's word
# Where a region has its layouts, the one of the sky, and those of the weathers in this order.
REGIONS = {'thanalan': ('61/5A/00/', '0F', ('11', '10', '12', '13')), 'noscea': ('29/D9/00/', '0E', ('10', '0F', '11', '12'))}
STEPS = 240
BLEND, ADD = 1, 8  # As in pack.h
STARS, MOON, SUN, DALAMUD, CLOUD = range(5)
# A row of a day, in this order. sky.h says the same.
ROW = [('high', 3), ('low', 3), ('lowShape', 3), ('band', 3), ('bandShape', 3), ('bandSide', 3), ('band2', 3), ('band2Shape', 3), ('band2Side', 3),
       ('sunGlow', 3), ('sunWide', 3), ('sunNarrow', 3), ('moonGlow', 3), ('moonWide', 3), ('moonNarrow', 3),
       ('light', 3), ('up', 3), ('down', 3), ('haze', 3), ('hazeShape', 4), ('stars', 1), ('sun', 1), ('moon', 1), ('cloudLight', 3), ('cloudShade', 3)]


def text(d, at):
    return d[at:d.index(b'\0', at)].decode('latin1')


class Timeline:
    """Who a timeline moves, and the curves for each of them."""
    def __init__(self, d):
        self.curves, at = [], d.find(b'SEDBmtb\0', 1)
        while at > 0:
            self.curves.append(self.curve(d, at))
            at = d.find(b'SEDBmtb\0', at + 1)
        self.who, self.of = [], collections.defaultdict(list)
        at = d.index(b'@CACT') + 16
        while d[at:at + 4] != b'@CDP' and at < len(d):
            size, number = d[at], d[at + 3]
            if size < 16 or number != len(self.who):
                break
            self.who.append(text(d, at + 4))
            at += size
        at = d.index(b'Block000') + 48
        count, = struct.unpack_from('<I', d, at - 24)
        for _ in range(count):
            w = struct.unpack_from('<8I', d, at)
            size, actor = w[0] & 0xffff, w[0] >> 24
            n = w[6] >> 16 if w[4] == 10000 * STEPS else w[5]  # Two kinds of entries, and in one the length comes first.
            if actor < len(self.who) and n < len(self.curves):
                self.of[self.who[actor]].append(self.curves[n])
            at += size

    @staticmethod
    def curve(d, at):
        """{group: channels}. A channel is a number, or keys of (step, value, slope before, slope after) or (step, value)."""
        p, lists, out = at + struct.unpack_from('<H', d, at + 14)[0], [], {}
        for _ in range(3):
            n, = struct.unpack_from('<I', d, p)
            lists.append(struct.unpack_from('<%dI' % n, d, p + 4))
            p += 4 + 4 * n
        types, groups = ([text(d, at + o) for o in l] for l in lists[1:])
        for o in lists[0]:
            kind, = struct.unpack_from('<I', d, at + o)
            if types[kind] != 'Curve':
                continue
            group, n, _ = struct.unpack_from('<IHH', d, at + o + 16)
            p, channels = at + o + 24, []
            for _ in range(n):
                form, count = struct.unpack_from('<2H', d, p)
                p += 4
                if form == 0:
                    channels.append(struct.unpack_from('<f', d, p)[0])
                    p += 4
                elif form == 2:
                    channels.append([struct.unpack_from('<4f', d, p + 16 * i) for i in range(count)])
                    p += 16 * count
                elif form == 4:
                    channels.append([struct.unpack_from('<fI', d, p + 8 * i)[::-1] for i in range(count)])
                    p += 8 * count
                else:
                    raise xiv1.FormatError('curve of form %d' % form)
            out[groups[group & 0xffff]] = channels
        return out

    def group(self, who, name):
        for c in self.of[who]:
            if name in c:
                return c[name]
        raise xiv1.FormatError('no curve %s for %s' % (name, who))


def value(channel, t):
    if isinstance(channel, float):
        return channel
    if t <= channel[0][0]:
        return channel[0][1]
    for a, b in zip(channel, channel[1:]):
        if t < b[0]:
            s = b[0] - a[0]
            u = (t - a[0]) / s
            if len(a) == 2:
                return a[1] + (b[1] - a[1]) * u
            return (2 * u**3 - 3 * u * u + 1) * a[1] + (u**3 - 2 * u * u + u) * a[3] * s + (3 * u * u - 2 * u**3) * b[1] + (u**3 - u * u) * b[2] * s
    return channel[-1][1]


def around(game, path):
    """What comes from above and from below in a picture of the surroundings, of 1 at most."""
    d = game.load(path)
    at = d.find(b'GTEX')
    wide, = struct.unpack_from('>H', d, at + 10)
    table, start = struct.unpack_from('>II', d, at + 16)
    base = at + start if start else struct.unpack_from('>I', d, 12)[0]
    side = sum((wide >> k) ** 2 * 4 for k in range(d[at + 7]))
    s = (np.arange(wide) + .5) / wide * 2 - 1
    x, y = np.meshgrid(s, s)
    size = (1 + x * x + y * y) ** -.5
    # The height above the horizon on each of the six sides: four around, one above, one below.
    high = [-y * size, -y * size, size, -size, -y * size, -y * size]
    sums = np.zeros((2, 4))
    for f in range(6):
        c = np.frombuffer(d, 'u1', wide * wide * 4, base + side * f).reshape(wide, wide, 4)[..., 2::-1] / 255.
        for k, h in enumerate((high[f], -high[f])):
            w = np.maximum(h, 0) * size ** 3
            sums[k] += [*(c * w[..., None]).sum((0, 1)), w.sum()]
    return sums[:, :3] / sums[:, 3:]


def day(game, name, word):
    """240 rows for one weather"""
    layout = game.layout(name + '.DAT')
    lines = {}
    for node, kind in layout.kinds.items():
        if kind.endswith('TimeLineBaseObject'):
            at, size = layout.word(node + 0x14), layout.word(node + 0x18)
            if at:
                lines[layout.name(node)] = Timeline(layout.data[layout.base + at:layout.base + at + size])
    sky, open_, cloud = (lines['time_dwev_' + n] for n in ('sky', '00', 'cld'))
    dome = lambda n: sky.group('sky0_sphere', n)
    light = lambda line, who: line.group(who, 'Color')
    # Pictures of the surroundings at midnight, 5, 6, noon, 18 and 19 o'clock. They are what shines are made of in the game,
    # and here they say how much light comes from the sky and from the ground.
    files = sorted(r.path for (k, n), r in layout.resources.items() if k == 'bxt' and n[7:].startswith('0f_%s_' % word[:4]))
    if len(files) != 6:
        raise xiv1.FormatError('%d pictures of the surroundings instead of 6 in %s' % (len(files), name))
    times = [0, 50, 60, 120, 180, 190]
    # They are as dark as the scene was made for the screen at that hour. That factor stands in every colour.
    seen = [around(game, p) / value(dome('Ambient')[0], t) for p, t in zip(files, times)]
    keys = [0, 50, 60, 100, 179, 190, 210, 240]  # From when on which one counts.
    which = [0, 1, 2, 3, 4, 5, 0, 0]
    rows = []
    for t in range(STEPS):
        v = lambda channels: [value(c, t) for c in channels]
        r = {}
        r['high'] = [a + b for a, b in zip(v(dome('Ambient'))[3:], v(dome('Diffuse'))[3:])]
        for n, to in ((0, 'low'), (1, 'band'), (2, 'band2')):
            shape = v(dome('Virtical_Key%d' % n))
            r[to] = v(dome('Virtical_Key%d_Color' % n))[3:]
            if n:
                r[to + 'Side'], r[to + 'Shape'] = shape[:3], shape[3:]
            else:
                r[to + 'Shape'] = shape[:3]
        r['sunGlow'], r['moonGlow'] = v(light(sky, 'main_lght_sky'))[3:], v(light(sky, 'sub_lght_sky'))[3:]
        r['sunWide'], r['sunNarrow'], r['moonWide'], r['moonNarrow'] = (v(dome(n)) for n in ('MainLight_Key0', 'MainLight_Key1', 'SubLight_Key0', 'SubLight_Key1'))
        main, sub, more = (v(light(open_, n))[3:] for n in ('main_lght_00', 'sub_lght_00', 'amb_lght_00'))
        r['light'] = main if 58 <= t <= 182 else sub  # The sun by day and the moon by night. Both are dark when they change.
        k = max(i for i, s in enumerate(keys) if s <= t)
        u = (t - keys[k]) / (keys[k + 1] - keys[k])
        both = seen[which[k]] * (1 - u) + seen[which[k + 1]] * u
        r['up'], r['down'] = both[0] + more, both[1] + more
        fog = v(open_.group('fog_00', 'Color'))
        r['haze'], shape = fog[4:7], v(open_.group('fog_00', 'Fog'))
        r['hazeShape'] = [shape[0], 1 / (shape[1] - shape[0]), shape[2], fog[3]]
        a = v(sky.group('sky0_star', 'Alpha'))
        r['stars'] = [max(0, min(1, -.6 * a[0] + a[1])) ** a[2]]  # Some 37 degrees up. It asks for the way inwards.
        r['sun'], r['moon'] = v(sky.group('sky0_sun', 'Alpha'))[1:2], v(sky.group('sky0_moon', 'Alpha'))[1:2]
        clouds = [v(light(cloud, n))[3:] for n in ('main_lght_cld', 'sub_lght_cld', 'amb_lght_cld')]
        r['cloudLight'] = clouds[0] if 58 <= t <= 182 else clouds[1]
        r['cloudShade'] = clouds[2]
        flat = []
        for n, count in ROW:
            if len(r[n]) != count:
                raise xiv1.FormatError('%s has %d numbers' % (n, len(r[n])))
            flat += [float(x) for x in r[n]]
        rows.append(flat)
    return np.array(rows)


class Effect:
    """The model in a SEDBvmdl, as clouds and Dalamud are made of. It has seventeen numbered parts."""
    FORMS = {3: ('<i2', 2), 7: ('<f2', 2), 8: ('u1', 1)}
    PLACE, NORMAL, UV, UV2, TANGENT, COLOUR = 0x0a, 0x0d, 0x0e, 0x0f, 0x13, 0x19

    def __init__(self, d):
        at, part = d.index(b'mxfv'), {}
        for a in range(at, at + 0x200, 4):  # The first two parts, which are names, show where they begin.
            k, size, n = struct.unpack_from('<3I', d, a)
            if k == 0 and n == 1 and 0 < size < 256 and struct.unpack_from('<I', d, a + 8 + size)[0] == 1:
                at = a
                break
        else:
            raise xiv1.FormatError('effect model without parts')
        for k in range(18):
            number, size = struct.unpack_from('<2I', d, at)
            if number != k:
                raise xiv1.FormatError('effect model: part %d instead of %d' % (number, k))
            part[k] = at + 8
            at += 8 + size
        a = part[11]
        self.count, stride, n = struct.unpack_from('<3H', d, a + 6)
        kinds = [struct.unpack_from('<BBHI', d, a + 32 + 8 * i) for i in range(n)]
        at = a + 32 + 8 * n
        where = struct.unpack_from('<%dH' % n, d, at)
        raw = np.frombuffer(d, 'u1', self.count * stride, at + 2 * n + d[a + 19]).reshape(self.count, stride)
        self.of = {}
        for (parts, form, usage, _), o in zip(kinds, where):
            kind, wide = self.FORMS[form]
            self.of[usage] = raw[:, o:o + parts * wide].copy().view(kind).reshape(self.count, parts)
        a = part[12]
        n, = struct.unpack_from('<I', d, a + 4)
        self.indices = np.frombuffer(d, '<u2', n, a + 16 + d[a + 15])
        self.low, self.high = np.array(struct.unpack_from('<6f', d, part[14] + 12)).reshape(2, 3)


class Heaven:
    def __init__(self):
        self.vertices, self.indices, self.pixels, self.meshes, self.textures, self.known = bytearray(), bytearray(), bytearray(), [], [], {}

    def texture(self, game, resource):
        if resource.path not in self.known:
            t = xiv1.texture(game.load(resource.path))
            formats = {'dxt1': 1, 'dxt3': 3, 'dxt5': 5}
            self.pixels += bytes(-len(self.pixels) % 128)
            data, mips, w, h = b'', 0, t.width, t.height
            for m in t.mips:
                need = max(1, (w + 3) // 4) * max(1, (h + 3) // 4) * (8 if t.format == 'dxt1' else 16)
                data, mips, w, h = data + m[:need], mips + 1, max(1, w // 2), max(1, h // 2)
            self.known[resource.path] = len(self.textures)
            self.textures.append(struct.pack('>2B3H2I', formats[t.format], mips, t.width, t.height, 0, len(self.pixels), len(data)))
            self.pixels += data
        return self.known[resource.path]

    def mesh(self, what, weather, flags, base, bump, low, high, place, normal, colour, uv, uv2, tangent, indices, tint, drift=(0, 0)):
        n = len(place)
        out = np.zeros((n, 28), 'u1')
        out[:, 0:8] = np.ascontiguousarray(np.concatenate([place, np.full((n, 1), 32767)], 1).clip(-32767, 32767).astype('>i2')).view('u1').reshape(n, 8)
        out[:, 8:11], out[:, 12:16] = normal, colour
        out[:, 16:24] = np.ascontiguousarray(np.concatenate([uv, uv2], 1).astype('>f2')).view('u1').reshape(n, 8)
        out[:, 24:27], out[:, 27] = tangent, 255
        self.meshes.append(struct.pack('>4I2i3I12f', what, weather, flags, n, base, bump, len(self.vertices), len(self.indices), len(indices),
                                       *(np.add(low, high) / 2), *(np.subtract(high, low) / 2), *tint, *drift))
        self.vertices += out.tobytes()
        self.indices += np.asarray(indices).astype('>u2').tobytes()

    def write(self, path, days):
        head, at, offsets = 256, 256, []
        rows = np.array(days).astype('>f4')
        blocks = [rows.tobytes(), b''.join(self.meshes), b''.join(self.textures), bytes(self.vertices), bytes(self.indices), bytes(self.pixels)]
        for b in blocks:
            at += -at % 128
            offsets.append(at)
            at += len(b)
        h = struct.pack('>4s12I', b'XSKY', at, *rows.shape, len(self.meshes), len(self.textures), *offsets)
        h += b''.join(n.encode().ljust(16, b'\0') for n, _ in WEATHERS)
        with open(path, 'wb') as f:
            f.write(h.ljust(head, b'\0'))
            for o, b in zip(offsets, blocks):
                f.write(bytes(o - f.tell()) + b)
        return at


def plain(m, usage, count):
    """Colours of a map model as bytes"""
    c = xiv1.element(m, usage).astype('f8')[:, :count]
    return c if m.elements[usage][1] == 3 else (np.nan_to_num(c).clip(0, 1) * 255)


def heaven(game, out, name):
    layout = game.layout(name + '.DAT')
    parts = {layout.name(n): layout.part(n) for n, k in layout.kinds.items() if k.endswith('BGPartsBaseObject')}
    picture = lambda name: out.texture(game, next(r for (k, n), r in layout.resources.items() if k in ('bxt', 'xetv') and name in n))
    everywhere = 0xffffffff

    def thing(name, wanted, what, flags, tint, uv=None, colour=None):
        p = parts[name]
        model = game.model(layout.resources['brt', p.resource])
        for m in model.meshes:
            if m.name != wanted:
                continue
            first = model.materials[m.material].samplers.get('_sampler_00')  # The names in the layout are cut short, and two are the same then.
            base = out.texture(game, layout.resources[first[3], first[2]]) if first else -1
            place = xiv1.element(m, xiv1.POSITION).astype('i4')[:, :3]
            low, high = np.array(p.low), np.array(p.high)
            if what == SUN:  # A disc lying flat, whose box stands upright already.
                place, low[2], high[2] = place[:, [0, 2, 1]], 0, 0
            n = len(place)
            at = np.zeros((n, 2)) if uv is None else xiv1.element(m, uv).astype('f8')[:, :2] * [1, -1] + [0, 1]
            c = np.full((n, 4), 255.) if colour is None else plain(m, colour, 4)
            out.mesh(what, everywhere, flags, base, -1, low, high, place, np.full((n, 3), 128), c, at, at, np.full((n, 3), 128), m.indices, tint)
            return
        raise xiv1.FormatError('no mesh %s in %s' % (wanted, name))
    thing('sky0_star', 'sky0_ad_star_2h', STARS, ADD, (2.4, 2.4, 2.4, 1), xiv1.UV[0])
    thing('sky0_star', 'sky0_ad_const_1h', STARS, ADD, (1.1, 1.1, 1.1, .9), xiv1.UV[0])
    thing('sky0_moon', 'sky0_ad_moon0_4h', MOON, BLEND, (1.9, 1.95, 2.05, 1), xiv1.UV[0], 3)
    thing('sky0_sun', 'sky0_ad_sunx0_1h', SUN, ADD, (1, 1, 1, 1), None, 3)
    # Dalamud as it hangs there in 1.23, 51.2 times the size of its parts: a halo behind it, the moon itself, fire on it, a
    # halo before it and the lines that glow. Sizes and colours stand in its effect file, the place in the layout.
    grown = 51.2
    for model, base, flags, size, tint in (('moonglw1o', 'moonglw1o', ADD, (6.7, 6.7, -.5), (.4844, .0076, .0223, 1)), ('moonmaino', 'moonmaino', BLEND, (5, 5, 1), (1.2, .22, .25, 1)),
                                           ('moonglw2o', 'moonglw2o', ADD, (3.8, 3.8, 1), (.6, .11, .04, 1)), ('moonglw1o', 'moonglw1o', ADD, (6.6, 6.6, 1), (.6, .083, .056, 1)),
                                           ('moonlineo', 'moonlineo', ADD, (4.5, 4.5, 1), (.55, .5, .75, 1))):
        r = next(r for (k, n), r in layout.resources.items() if k == 'ldmv' and model in n)
        m = Effect(game.load(r.path))
        uv = m.of[m.UV].astype('f8')
        s = np.array(size) * grown
        out.mesh(DALAMUD, everywhere, flags, picture(base), -1, m.low * s, m.high * s, m.of[m.PLACE][:, :3], m.of[m.NORMAL][:, :3], m.of[m.COLOUR], uv, uv,
                 np.full((m.count, 3), 128), m.indices, tint, (.006, .0) if model == 'moonglw2o' else (0, 0))


def clouds(game, weather, name, out):
    layout = game.layout(name + '.DAT')
    found = sorted((n[6:], r) for (k, n), r in layout.resources.items() if k == 'ldmv' and 'clod' in n)
    picture = {n[6:]: r for (k, n), r in layout.resources.items() if k == 'xetv'}
    for n, r in reversed(found):  # The low ones along the horizon stand behind the high ones.
        m, second = Effect(game.load(r.path)), 'clod2' in n
        base, bump = out.texture(game, picture['clod0002s' if second else 'clod0001s']), out.texture(game, picture['normal'])
        out.mesh(CLOUD, weather, BLEND, base, bump, m.low, m.high, m.of[m.PLACE][:, :3], m.of[m.NORMAL][:, :3], m.of[m.COLOUR], m.of[m.UV].astype('f8'), m.of[m.UV2].astype('f8'),
                 m.of[m.TANGENT][:, :3], m.indices, (1, 1, 1, 1 if second else 0), (.0006, .0002) if second else (.0032, .0018))


def main():
    if len(sys.argv) not in (3, 4):
        sys.exit(__doc__)
    write(*sys.argv[1:])


def write(folder, path, region='thanalan'):
    game, out = xiv1.Game(folder), Heaven()
    place, above, layouts = REGIONS[region]
    heaven(game, out, place + above)
    days = []
    for i, (_, word) in enumerate(WEATHERS):
        days.append(day(game, place + layouts[i], word))
        clouds(game, i, place + layouts[i], out)
    size = out.write(path, days)
    print('sky of ' + region + ': %d weathers, %d meshes, %d pictures, %.1f MB' % (len(days), len(out.meshes), len(out.textures), size / 1048576))


if __name__ == '__main__':
    main()
