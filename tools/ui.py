#!/usr/bin/env python3
"""The interface for the PS3 viewer: windows, gauges and cursors as the game has them, and its lettering, all in one picture.

  ui.py GAME OUT.ui                       what is always on the screen
  ui.py GAME OUT.map IN.ground            the map of one place, using the parchment where known

The game keeps its pictures in client/sqwt, one large sheet of them for everything, and its letters in data/27/95. How its
windows are laid out is locked, and stays so: where things go is said in ps3/play.h, and which part of the sheet is what was
found by looking at it.

OUT.ui, big-endian: 'XUI1', width, height, sprites, sizes of letters, first letter, letters, then where the sprites, the letters
and the points begin and how long the file is (u32 all). A sprite is a name (12 letters) and x, y, width, height (u16). A size
is how far one line is from the next and where letters stand in it (f32), then for every letter x, y, width, height (u16) and
how far right and down it goes and how far on the next one stands (f32). Points are alpha, red, green, blue.
OUT.map: 'XMP1', points a side (u32, 1024), metres of one (f32), x and z of the first corner (f32), 12 spare bytes, DXT1 with 1 level.
"""
import math, os, struct, sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

import effects, particles, xiv1
import interface as assets

SHEET = 'client/sqwt/common/default.win32.gtex'
FONT = 'data/27/95/00/01.DAT'
WIDTH, HEIGHT = 1024, 896
# Name, and where it lies on the sheet: left, top, right, bottom. The order is the one of enum Sprite in ps3/ui.h.
SPRITES = (
    ('blue', 348, 249, 509, 331), ('ornate', 522, 516, 595, 590), ('weave', 114, 670, 162, 718), ('row', 674, 722, 720, 752), ('button', 806, 567, 880, 596), ('pressed', 391, 553, 465, 583),
    ('star', 457, 837, 471, 851), ('line', 183, 160, 330, 174), ('strip', 176, 174, 330, 214), ('soft', 765, 210, 922, 274), ('edge', 930, 264, 952, 276), ('swoosh', 905, 281, 1018, 299), ('gauge', 992, 264, 1020, 276),
    ('point0', 193, 755, 231, 785), ('point1', 961, 756, 999, 786), ('point2', 869, 760, 907, 790), ('point3', 823, 738, 861, 768),
    ('hp', 644, 400, 772, 408), ('mp', 130, 397, 258, 405), ('tp', 644, 390, 772, 398), ('hpflow', 130, 367, 258, 375), ('mpflow', 130, 377, 258, 385), ('tpflow', 130, 387, 258, 395), ('more', 222, 866, 238, 879),
    ('checked', 455, 855, 477, 876), ('unchecked', 478, 855, 498, 875),
    ('horn', 409, 736, 450, 753), ('dart', 822, 861, 838, 895), ('select', 231, 602, 297, 673),
    ('weapon', 441, 758, 483, 792), ('hostile', 770, 110, 950, 141), ('ready', 586, 422, 614, 434), ('distant', 315, 695, 343, 707))
OWN = 'white', 'dot', 'me', 'cross', 'circle', 'triangle', 'square', 'sun', 'moon', 'close', 'flare'  # Drawn here
STRIPS = {'hp', 'mp', 'tp', 'hpflow', 'mpflow', 'tpflow', 'weave', 'edge'}  # They go on at their edges
SIZES = 1., .5, .42  # Of the game's 36: names of places, speech and numbers, everything else. The game's own are some 15 % smaller, for a desk.
FIRST, COUNT = 32, 224
# Small signs of the game's, and how large they are here. The order is the one at the end of enum Sprite in ps3/ui.h, after the plate of a leve in two sizes
# and the light that marks its area on a map. The numbers are those of the files.
SIGNS = ('clock', 0x1c59006f, 22), ('gil', 0x1c5900e8, 22), ('leve', 0x1c590254, 20), ('hat', 0x1c590400, 20), ('coat', 0x1c590402, 20), ('belt', 0x1c590403, 20), ('legs', 0x1c590404, 20), ('limbs', 0x1c590405, 20), ('shield', 0x1c59040b, 20), \
    ('sword', 0x1c5d04fb, 28), ('fast', 0x1c5d0462, 44), ('savage', 0x1c5d0464, 44), ('phalanx', 0x1c5d046a, 44), ('rampart', 0x1c5d045e, 44), ('aegis', 0x1c5d045d, 44)  # The gladiator: his badge and his skills


SIGNS += (('cane', 0x1c5d0500, 28), ('stone', 0x1c5d04b5, 44), ('cure', 0x1c5d04ac, 44), ('aero', 0x1c5d04b3, 44),
          ('protect', 0x1c5d04b1, 44), ('cleric', 0x1c5d04aa, 44))

# Equipment follows the map markers so the effect indices in existing packs stay put.
EQUIPMENT = (('harpoon', 70124), ('gladius', 70096), ('weathered', 70186),
             ('hoplon', 70155), ('pothelm', 80588), ('survival', 81257))


def sign(game, number):
    t = xiv1.texture(assets.resource(game, number))
    if t.format == 'argb':
        return Image.frombytes('RGBA', (t.width, t.height), t.mips[0], 'raw', 'BGRA')
    return Image.frombytes('RGBA', (t.width, t.height), t.mips[0], 'bcn', dict(dxt1=1, dxt3=2, dxt5=3)[t.format])


def signs(game):
    """The plate of the battlecraft leve in the recording lies in its bronze frame. Then the light on the map, and the small ones."""
    plate = sign(game, 0x1c5b0015)
    plate.alpha_composite(sign(game, 0x1c5b0005))
    plate = plate.crop((47, 0, 211, 256))
    for name, wide, high in (('plate', 109, 170), ('plaque', 45, 70)):
        yield name, np.asarray(plate.resize((wide, high), Image.LANCZOS))
    with open(os.path.join(game, 'client/sqwt/common/mapMarker.win32.gtex'), 'rb') as f:
        t = xiv1.texture(f.read())
    markers = Image.frombytes('RGBA', (t.width, t.height), t.mips[0], 'raw', 'BGRA')
    yield 'area', np.asarray(markers.crop((0, 0, 200, 200)).resize((64, 64), Image.LANCZOS))
    for name, number, size in SIGNS:
        yield name, np.asarray(sign(game, number).resize((size, size), Image.LANCZOS))
    # What a guildleve is after, on the maps: the red dot, and the ring that closes in on it.
    yield 'mark', np.asarray(markers.crop((500, 50, 510, 60)))
    yield 'ring', np.asarray(markers.crop((220, 20, 240, 40)))
    for name, icon in EQUIPMENT:
        group, index = divmod(icon, 10000)
        item = sign(game, 0x1c590000 + group * 65536 + index)
        yield name, np.asarray(item.resize((40, 40), Image.LANCZOS))

    # Keep earlier sprite numbers stable. The two four-row strips are the game's gold and blue fills.
    for name, number in (('sheathed', 121), ('drawn', 122), ('links', 123), ('bag', 125), ('speech', 126),
                         ('menu', 127), ('objective', 25), ('amber', 838), ('azure', 984)):
        picture = sign(game, 0x1c590000 + number)
        if picture.width == picture.height:
            picture = picture.resize((24, 24), Image.LANCZOS)
        yield name, np.asarray(picture)


    yield from alpha(game)


# The alpha HUD of 2010. Its plates and free-standing signs are still in the install, though nothing in 1.23b shows them together.
# Which sign stands for which of our skills is ours. The order is the one of Armoury::skill.
TILTED = (('ovalplate', 0x1c590080), ('steelplate', 0x1c590081), ('bronzeplate', 0x1c590082), ('oliveplate', 0x1c590083))
FACING = (('ovalface', 0x1c5900c2), ('steelface', 0x1c5900c3), ('bronzeface', 0x1c5900c4), ('oliveface', 0x1c5900c5))
FREE = ('lancesign', 0x26), ('swordsign', 0x22), ('canesign', 0x27), \
    ('truesign', 0x30), ('vorpalsign', 0x48), ('feintsign', 0x35), ('heavysign', 0x46), ('bloodsign', 0x3b), \
    ('fastsign', 0x3d), ('savagesign', 0x39), ('phalanxsign', 0x2d), ('rampartsign', 0x44), ('aegissign', 0x29), \
    ('stonesign', 0x4c), ('curesign', 0x3a), ('aerosign', 0x49), ('protectsign', 0x41), ('clericsign', 0x36)
# Parts of the same sheet as SPRITES that only the alpha HUD uses.
RAIL, SLIM, CHEVRON, NEEDLE = (984, 857, 1004, 908), (281, 776, 315, 792), (258, 874, 282, 896), (480, 878, 497, 892)


def trimmed(picture):
    return picture.crop(picture.getchannel('A').point(lambda a: 255 * (a > 8)).getbbox())


def alpha(game):
    for name, number in TILTED:
        plate = trimmed(sign(game, number))
        yield name, np.asarray(plate.resize((50, round(50 * plate.height / plate.width)), Image.LANCZOS))
    for name, number in FACING:
        plate = trimmed(sign(game, number))
        yield name, np.asarray(plate.resize((round(46 * plate.width / plate.height), 46), Image.LANCZOS))
    for name, number in FREE:
        yield name, np.asarray(sign(game, 0x1c5d0400 + number).resize((44, 44), Image.LANCZOS))
    with open(os.path.join(game, SHEET), 'rb') as f:
        t = xiv1.texture(f.read())
    sheet = Image.frombytes('RGBA', (t.width, t.height), t.mips[0], 'raw', 'BGRA')
    # The gauge with brass ends stands upright on the sheet. In the alpha it lies.
    # Its light comes from one side there, so the far end is the near one turned round.
    rail = np.asarray(trimmed(sheet.crop(RAIL)).transpose(Image.Transpose.ROTATE_90))
    yield 'rail', np.concatenate([rail[:, :20], rail[:, :20][:, ::-1]], 1)
    for name, box in (('slim', SLIM), ('chevron', CHEVRON), ('needle', NEEDLE)):
        yield name, np.asarray(trimmed(sheet.crop(box)))
    yield 'orb', np.asarray(trimmed(sign(game, 0x1c5903f2)).resize((20, 20), Image.LANCZOS))
    # No trace was found of these. They are drawn after the pictures of 2010, with colours measured there.
    yield 'warmbar', capsule(WARM)
    yield 'coolbar', capsule(COOL)
    yield 'warmarc', arc(WARM, 35.5)
    yield 'coolarc', arc(COOL, 26.)
    yield 'band', band()
    yield 'saying', saying()
    yield 'ovalrim', rim(trimmed(sign(game, TILTED[0][1])))
    yield 'hexrim', rim(trimmed(sign(game, TILTED[3][1])))


# Red, green, blue from the rim of a strip to its middle.
WARM = (160, 112, 90), (186, 134, 104), (236, 186, 146), (255, 228, 190)
COOL = (66, 94, 132), (88, 124, 170), (138, 176, 218), (200, 226, 248)


def glow(far, colours):
    """far: 0 in the middle of a strip, 1 at its rim. What lies outside fades to nothing."""
    at = np.array([0, .3, .65, 1])
    rgb = np.stack([np.interp(far, at, [c[i] for c in colours[::-1]]) for i in range(3)], -1)
    solid = np.interp(far, [0, .85, 1.1, 1.6], [255, 245, 110, 0])
    return np.concatenate([rgb, solid[..., None]], -1)


def smaller(picture, by):
    """Averages by x by points. Colours count as much as they are seen."""
    h, w = picture.shape[0] // by, picture.shape[1] // by
    p = picture.reshape(h, by, w, by, 4)
    a = p[..., 3:]
    seen = a.sum((1, 3))
    rgb = (p[..., :3] * a).sum((1, 3)) / np.maximum(seen, 1e-6)
    return np.concatenate([rgb, seen / by / by], -1).clip(0, 255).round().astype('u1')


def capsule(colours, wide=32, high=12, half=3.6):
    y, x = (np.mgrid[:high * 4, :wide * 4] + .5) / 4
    reach = wide / 2 - high / 2
    along = np.maximum(0, np.abs(x - wide / 2) - reach)
    return smaller(glow(np.hypot(along, y - high / 2) / half, colours), 4)


def arc(colours, radius, wide=32, high=14, half=2.9, turn=math.radians(19)):
    """One step of the effect gauge, as it lies at twelve o'clock."""
    y, x = (np.mgrid[:high * 4, :wide * 4] + .5) / 4
    dx, dy = x - wide / 2, y - 5 - radius
    way = np.arctan2(dx, -dy)
    # Blunt ends: a strip that stops, not one that is rounded off.
    past = np.maximum(0, (np.abs(way) - turn) * radius + half)
    return smaller(glow(np.maximum(np.abs(np.hypot(dx, dy) - radius), past) / half, colours), 4)


def band(side=64, radius=29.):
    """The dark metal round the chosen action. Thick on the left, and it thins out to both ends."""
    y, x = (np.mgrid[:side * 4, :side * 4] + .5) / 4 - side / 2
    far, way = np.hypot(x, y), np.degrees(np.arctan2(x, -y)) % 360  # As a clock goes, from twelve
    along = ((way - 207) % 360) / 180  # From seven o'clock over nine to one
    thick = np.where(along <= 1, 2.6 + 4.4 * np.sin(np.pi * np.clip(along, 0, 1)) ** .7, 0)
    into = (radius - far) / np.maximum(thick, .01)  # 0 at the outer rim, 1 at the inner one
    on = (into >= 0) & (into <= 1) & (thick > 0)
    metal = np.stack([np.interp(into, [0, .18, .45, 1], c) for c in ((92, 176, 104, 30), (84, 164, 98, 29), (66, 138, 84, 25))], -1)
    out = np.concatenate([metal, np.where(on, 240., 0)[..., None]], -1)
    hair = ~on & (np.abs(far - radius + 1.5) < .7)  # The rest of the circle is a hairline.
    out[hair] = 120, 116, 96, 90
    return smaller(out, 4)


def saying(wide=40, high=26):
    """The sign over the bar that says what the button does: blue in a rim of steel, round at both ends."""
    im = Image.new('RGBA', (wide * 8, high * 8), (150, 154, 160, 0))
    d = ImageDraw.Draw(im)
    for n, c in ((0, (20, 20, 24, 150)), (8, (196, 199, 204, 255)), (18, (70, 72, 82, 255)), (25, (14, 12, 54, 250))):
        d.rounded_rectangle((n, n, wide * 8 - 1 - n, high * 8 - 1 - n), (high * 4 - n) * .86, c)
    return np.array(im.resize((wide, high), Image.LANCZOS))


def rim(plate):
    """The gold round the plate of the chosen action. It follows the plate's own edge."""
    solid = plate.getchannel('A').point(lambda a: 255 * (a > 225))
    a = np.asarray(solid.filter(ImageFilter.GaussianBlur(1))).astype(float) / 255
    inner = [np.asarray(solid.filter(ImageFilter.MinFilter(n)).filter(ImageFilter.GaussianBlur(1))).astype(float) / 255 for n in (7, 17)]
    line, slope = a - inner[0], inner[0] - inner[1]
    seen = np.clip(line + .8 * slope, 0, 1)
    rgb = (np.array([226, 212, 160.]) * line[..., None] + np.array([134, 116, 60.]) * .8 * slope[..., None]) / np.maximum(line + .8 * slope, 1e-3)[..., None]
    picture = Image.fromarray(np.concatenate([rgb, seen[..., None] * 255], -1).clip(0, 255).round().astype('u1'))
    return np.asarray(picture.resize((50, round(50 * plate.height / plate.width)), Image.LANCZOS))


class Font:
    """Letters of 16 bits a point: four pictures in one, 4 bits each."""
    def __init__(self, data):
        self.sheets, self.parts, at = [], {}, 0
        while at < len(data) - 8:
            name, (size,) = data[at:at + 4], struct.unpack_from('<I', data, at + 4)
            part = data[at + 8:at + 8 + size]
            at += 8 + size
            if name == b'GTEX':
                wide, high = struct.unpack_from('>HH', part, 10)
                table, start = struct.unpack_from('>II', part, 16)
                first, length = struct.unpack_from('>II', part, table)
                self.sheets.append(np.frombuffer(part[start + first:start + first + length], '<u2').reshape(high, wide))
            else:
                self.parts[name.decode()] = part
        self.base = struct.unpack('<I', self.parts['BSLN'])[0]

    def letter(self, code):
        """Its picture from 0 to 1, how far right and down it goes, and how far on the next one stands."""
        page = self.parts['HTBL'][code >> 8]
        number = struct.unpack_from('<H', self.parts['LTBL'], 512 * page + 2 * (code & 255))[0] if page != 255 else 0xffff
        if number == 0xffff:
            return None
        sheet, layer, right, down, wide, high, step, _, _, x, y = struct.unpack_from('<BBbBBBBBHHH', self.parts['GLYP'], 14 * number)
        return (self.sheets[sheet][y:y + high, x:x + wide] >> 4 * layer & 15) / 15, right, down, step


class Shelf:
    """Puts pictures next to each other."""
    def __init__(self, wide, high):
        self.all, self.free = np.zeros((high, wide, 4), 'u1'), [(0, 0, wide, high)]

    def add(self, picture, goes_on=False):
        high, wide = picture.shape[:2]
        w, h = wide + 2, high + 2
        fits = [f for f in self.free if f[2] >= w and f[3] >= h]
        if not fits:
            raise SystemExit('ui.py: the picture is full')
        x, y, fw, fh = best = min(fits, key=lambda f: (min(f[2] - w, f[3] - h), f[1]))
        self.free.remove(best)
        self.free += [(x + w, y, fw - w, h), (x, y + h, fw, fh - h)] if fw - w < fh - h else [(x + w, y, fw - w, fh), (x, y + h, w, fh - h)]
        self.all[y:y + h, x:x + w] = np.pad(picture, ((1, 1), (1, 1), (0, 0)), 'edge') if goes_on else np.pad(picture, ((1, 1), (1, 1), (0, 0)))
        if not goes_on:  # The colour at the edge goes on where nothing is seen of it, or it would get a dark rim.
            self.all[y:y + h, x:x + w, :3] = np.pad(picture, ((1, 1), (1, 1), (0, 0)), 'edge')[..., :3]
        return x + 1, y + 1, wide, high


def flare():
    """The light round a lamp, for what lies in the world. It is softest at its rim."""
    y, x = np.mgrid[:48, :48] / 23.5 - 1
    far = np.sqrt(x * x + y * y)
    much = np.clip(1 - far, 0, 1) ** 2 * .72 + np.exp(-(far / .16) ** 2) * .28
    return np.concatenate([np.full((48, 48, 3), 255.), much[..., None] * 255], -1).round().astype('u1')


def own(name):
    """What the game's sheet does not have, four times as large and then made small."""
    if name == 'flare':
        return flare()
    n = {'white': 4, 'dot': 10, 'me': 20, 'sun': 26, 'moon': 26, 'close': 16}.get(name, 22)
    im = Image.new('RGBA', (n * 4, n * 4), (255, 255, 255, 255 if name == 'white' else 0))
    d, m, r = ImageDraw.Draw(im), n * 2, n * 2 - 4
    if name == 'dot':
        d.ellipse((2, 2, n * 4 - 3, n * 4 - 3), (0, 0, 0, 200)), d.ellipse((8, 8, n * 4 - 9, n * 4 - 9), (255, 255, 255, 255))
    elif name == 'me':  # Points up, a kite of brass
        d.polygon([(m, 2), (n * 4 - 12, n * 4 - 16), (m, n * 4 - 4), (12, n * 4 - 16)], (38, 32, 14, 255))
        d.polygon([(m, 12), (n * 4 - 20, n * 4 - 20), (m, n * 4 - 12), (20, n * 4 - 20)], (214, 204, 112, 255)), d.polygon([(m, 12), (m, n * 4 - 12), (20, n * 4 - 20)], (164, 152, 72, 255))
    elif name == 'sun':
        d.ellipse((4, 4, n * 4 - 5, n * 4 - 5), (74, 120, 190, 255), (28, 48, 96, 255), 5), d.ellipse((16, 16, n * 4 - 17, n * 4 - 17), (170, 206, 236, 255)), d.ellipse((26, 26, n * 4 - 27, n * 4 - 27), (255, 252, 232, 255))
    elif name == 'moon':
        d.ellipse((4, 4, n * 4 - 5, n * 4 - 5), (30, 30, 78, 255), (16, 16, 44, 255), 5), d.ellipse((16, 16, n * 4 - 17, n * 4 - 17), (232, 224, 190, 255)), d.ellipse((20, 24, 40, 44), (206, 196, 160, 255)), d.ellipse((46, 52, 62, 68), (210, 200, 166, 255))
    elif name == 'close':
        for w, c in ((14, (0, 0, 0, 200)), (8, (235, 235, 235, 255))):
            d.line((14, 14, n * 4 - 15, n * 4 - 15), c, w), d.line((14, n * 4 - 15, n * 4 - 15, 14), c, w)
    elif name != 'white':
        d.ellipse((m - r, m - r, m + r, m + r), (24, 26, 34, 255), (120, 124, 136, 255), 4)
        colour = dict(cross=(142, 178, 236), circle=(240, 122, 114), triangle=(92, 208, 176), square=(226, 146, 206))[name] + (255,)
        s = 17
        if name == 'cross':
            d.line((m - s, m - s, m + s, m + s), colour, 8), d.line((m - s, m + s, m + s, m - s), colour, 8)
        elif name == 'circle':
            d.ellipse((m - s - 3, m - s - 3, m + s + 3, m + s + 3), None, colour, 8)
        elif name == 'square':
            d.rectangle((m - s, m - s, m + s, m + s), None, colour, 8)
        else:
            d.line([(m, m - s - 4), (m + s + 4, m + s - 4), (m - s - 4, m + s - 4), (m, m - s - 4), (m + s + 4, m + s - 4)], colour, 8, 'curve')
    return np.array(im.resize((n, n), Image.LANCZOS)) if name != 'white' else np.full((n, n, 4), 255, 'u1')


def small(font, code, size):
    """A letter with a dark rim that keeps it readable on anything: the letter in the colours, both together in alpha."""
    found = font.letter(code)
    if not found:
        return None
    picture, right, down, step = found
    if code == 0x2019:
        step = 11  # As wide as the straight one. The game's own would leave a hole.
    room = 6
    im = Image.fromarray((np.pad(picture, room) * 255).astype('u1'))
    rim = im.filter(ImageFilter.MaxFilter(3 if size > .8 else 5)).filter(ImageFilter.GaussianBlur(1.1 / size))
    rim = Image.fromarray(np.minimum(255, np.array(rim) * (1.15 if size > .8 else 1.35)).astype('u1'))
    # Made small around whole points of the result, so that all letters are sharp in the same way.
    high, wide = np.array(im).shape
    w, h = int(np.ceil(wide * size)) + 1, int(np.ceil(high * size)) + 1
    box = 0, 0, w / size, h / size
    grown = [Image.new('L', (int(np.ceil(box[2])), int(np.ceil(box[3])))) for _ in range(2)]
    grown[0].paste(im), grown[1].paste(rim)
    core, both = (np.array(g.resize((w, h), Image.LANCZOS, box)).astype(float) for g in grown)
    both = np.maximum(core, both)
    left, top = (right - room) * size, (down - room) * size
    ys, xs = np.where(both > 6)
    if not len(ys):
        return np.zeros((1, 1, 4), 'u1'), 0, 0, step * size
    a, b, c, e = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
    shade = np.where(both > 0, core / np.maximum(both, 1), 0).clip(0, 1) * 255
    out = np.stack([shade, shade, shade, both], -1)[a:b, c:e]
    return out.round().astype('u1'), left + c, top + a, step * size


def interface(game, out):
    with open(os.path.join(game, SHEET), 'rb') as f:
        t = xiv1.texture(f.read())
    sheet = np.frombuffer(t.mips[0], 'u1').reshape(t.height, t.width, 4)[..., [2, 1, 0, 3]]
    with open(os.path.join(game, FONT), 'rb') as f:
        font = Font(f.read())
    shelf, items = Shelf(WIDTH, HEIGHT), []
    for i, (name, a, b, c, d) in enumerate(SPRITES):
        items.append((c - a, d - b, ('s', i), sheet[b:d, a:c], name in STRIPS))
    for i, name in enumerate(OWN):
        p = own(name)
        items.append((p.shape[1], p.shape[0], ('s', len(SPRITES) + i), p, name == 'white'))
    badge = xiv1.texture(assets.resource(game, 0x1c5d04fe))
    lance = np.asarray(Image.frombytes("RGBA", (badge.width, badge.height), badge.mips[0], "bcn", 3).resize((28, 28), Image.Resampling.LANCZOS))
    items.append((28, 28, ('s', len(SPRITES) + len(OWN)), lance, False))
    for i, (_, number) in enumerate(assets.ICONS, 1):
        items.append((44, 44, ('s', len(SPRITES) + len(OWN) + i), assets.icon(game, number), False))
    extra = []
    for name, pixels in effects.pictures(game):
        items.append((len(pixels), len(pixels), ('s', len(SPRITES) + len(OWN) + 1 + len(assets.ICONS) + len(extra)), pixels, False))
        extra.append(name)
    for name, pixels in signs(game):
        items.append((pixels.shape[1], pixels.shape[0], ('s', len(SPRITES) + len(OWN) + 1 + len(assets.ICONS) + len(extra)), pixels, False))
        extra.append(name)
    letters = {}
    for s, size in enumerate(SIZES):
        for code in range(FIRST, FIRST + COUNT):
            if 127 <= code < 160 or (s == 0 and code > 126):
                continue
            made = small(font, 0x2019 if code == 39 and font.letter(0x2019) else code, size)
            if made:
                letters[s, code] = made[1:]
                items.append((made[0].shape[1], made[0].shape[0], ('l', s, code), made[0], False))
    where = {key: shelf.add(p, on) for _, _, key, p, on in sorted(items, key=lambda i: (-i[1], -i[0]))}
    names = [s[0] for s in SPRITES] + list(OWN) + ['lance'] + [name for name, _ in assets.ICONS] + extra
    sprites = b''.join(struct.pack('>12s4H', n.encode(), *where['s', i]) for i, n in enumerate(names))
    fonts = b''
    for s, size in enumerate(SIZES):
        fonts += struct.pack('>2f', 44 * size, font.base * size)
        for code in range(FIRST, FIRST + COUNT):
            key = (s, code) if (s, code) in letters else (s, ord('?'))
            fonts += struct.pack('>4H3f', *where[('l',) + key], *letters[key])
    head, points = 40, shelf.all[..., [3, 0, 1, 2]].tobytes()
    at = head + len(sprites), (head + len(sprites) + len(fonts) + 127) & ~127
    light = particles.pack(game, names)
    with open(out, 'wb') as f:
        f.write(struct.pack('>4s9I', b'XUI1', WIDTH, HEIGHT, len(names), len(SIZES), FIRST, COUNT, head, at[0], at[1]))
        f.write((sprites + fonts).ljust(at[1] - head, b'\0') + points + light)
    used = (shelf.all[..., 3].any(1)).nonzero()[0].max() + 1
    print('interface: %d pictures, %d letters, %d of %d rows, %.1f MB' % (len(names), len(letters), used, HEIGHT, os.path.getsize(out) / 1048576))


def dxt1(rgb):
    """Blocks of 4 x 4 points with two colours and what lies between them."""
    h, w = rgb.shape[:2]
    b = rgb.reshape(h // 4, 4, w // 4, 4, 3).transpose(0, 2, 1, 3, 4).reshape(-1, 16, 3).astype(float)
    middle = b.mean(1, keepdims=True)
    d = b - middle
    axis = np.linalg.eigh(np.einsum('nij,nik->njk', d, d))[1][:, :, -1]
    along = np.einsum('nij,nj->ni', d, axis)
    ends = [np.clip(middle[:, 0] + axis * along.max(1)[:, None], 0, 255), np.clip(middle[:, 0] + axis * along.min(1)[:, None], 0, 255)]
    word = [(np.round(e[:, 0] / 255 * 31).astype(int) << 11) | (np.round(e[:, 1] / 255 * 63).astype(int) << 5) | np.round(e[:, 2] / 255 * 31).astype(int) for e in ends]
    p, q = np.maximum(*word), np.minimum(*word)
    colour = lambda v: np.stack([(v >> 11) / 31, (v >> 5 & 63) / 63, (v & 31) / 31], -1) * 255
    table = np.stack([colour(p), colour(q), (2 * colour(p) + colour(q)) / 3, (colour(p) + 2 * colour(q)) / 3], 1)
    pick = ((b[:, :, None] - table[:, None]) ** 2).sum(-1).argmin(-1)
    pick[p == q] = 0
    bits = (pick.astype('u8') << (2 * np.arange(16)).astype('u8')).sum(1).astype('<u4')
    return np.rec.fromarrays([p.astype('<u2'), q.astype('<u2'), bits], names='p,q,b').tobytes()


def blur(a, s):
    n = np.arange(-int(3 * s + 1), int(3 * s + 1) + 1)
    k = np.exp(-(n / s) ** 2 / 2)
    k /= k.sum()
    for _ in range(2):  # Down, and across
        a = np.apply_along_axis(np.convolve, 0, np.pad(a, ((len(n) // 2,) * 2, (0, 0)), 'edge'), k, 'valid').T
    return a


# Tiles across, tiles down, points per metre, and where world (0, 0) lies on the whole sheet.
# Fitted to the walkable ground. The towns show the lower streets.
CHARTS = {
    'mine': ('65', 10, 8, 2, 1344, 1024),
    'uldah': ('6B', 10, 8, 2, 1280, 1024),
    'limsa': ('62', 10, 8, 2, 1536, 1024),
    'central-thanalan': ('6A', 22, 22, 1, 2688, 3072),
    'lower-la-noscea': ('60', 18, 18, 1, 2528, 3008),
}


def parchment(game, key, x, z, metres, side):
    folder, wide, high, scale, u, v = CHARTS[key]
    left, top, span = u + x * scale, v + z * scale, metres * side * scale
    if min(left, top) < 0 or left + span > wide * 256 or top + span > high * 256:
        raise ValueError('ground outside the parchment for ' + key)
    # Only decode the tiles around this zone. One resize keeps the seams together.
    a, b = int(left), int(top)
    sheet = Image.new('RGB', (int(span) + 2, int(span) + 2))
    for row in range(b // 256, math.ceil((top + span) / 256)):
        for col in range(a // 256, math.ceil((left + span) / 256)):
            n = row * wide + col
            path = os.path.join(game, 'data', '75', folder, '%02X' % (n >> 8), '%02X.DAT' % (n & 255))
            with open(path, 'rb') as f:
                t = xiv1.texture(f.read())
            if (t.width, t.height, t.format) != (256, 256, 'dxt1'):
                raise xiv1.FormatError('expected a parchment tile at ' + path)
            tile = Image.frombytes('RGBA', (256, 256), t.mips[0], 'bcn', (1, 'DXT1'))
            sheet.paste(tile, (col * 256 - a, row * 256 - b))
    box = (left - a, top - b, left - a + span, top - b + span)
    return np.asarray(sheet.resize((side, side), Image.Resampling.LANCZOS, box=box))


def ground(out, path, game=None):
    with open(path, 'rb') as f:
        d = f.read()
    wide, long = struct.unpack_from('>HH', d, 4)
    cell, x0, z0, lowest, unit = struct.unpack_from('>5f', d, 8)
    side, most = 1024, max(wide, long) * cell
    metres = most * 1.08 / side
    left, top = (side * metres - wide * cell) / 2, (side * metres - long * cell) / 2  # It lies in the middle, with some room around it.
    key = os.path.splitext(os.path.basename(path))[0]
    def save(rgb):
        data = dxt1(rgb)
        with open(out, 'wb') as f:
            f.write(struct.pack('>4sI3f12x', b'XMP1', side, metres, x0 - left, z0 - top) + data)
    if game and key in CHARTS:
        save(parchment(game, key, x0 - left, z0 - top, metres, side))
        print('parchment:', key)
        return
    h = np.frombuffer(d, '>u2', wide * long, 64).reshape(long, wide).astype(float)
    free = h != 65535
    h = np.where(free, h * unit, np.nan)
    # Where one can walk is light, with a dark line around it, and slopes are shaded as on an old map.
    down, across = (((np.arange(side) + .5) * metres - n) / cell - .5 for n in (top, left))
    inside = np.outer((down > -.5) & (down < long - .5), (across > -.5) & (across < wide - .5))

    def seen(a):  # As fine as the map is, even between the middles of four cells
        for axis, at in enumerate((down, across)):
            at = np.clip(at, 0, a.shape[axis] - 1)
            i = at.astype(int)
            k = (at - i).reshape((-1, 1) if axis == 0 else (1, -1))
            a = np.take(a, i, axis) * (1 - k) + np.take(a, np.minimum(i + 1, a.shape[axis] - 1), axis) * k
        return a * inside
    share = seen(blur(free * 1., max(1.1, metres / cell / 2)))
    filled = np.where(free, h, 0)
    even = blur(filled, 2) / np.maximum(blur(free * 1., 2), 1e-3)
    gz, gx = np.gradient(np.where(free, even, 0), cell)
    slope = np.clip(seen(np.where(free, gx * .7 + gz * .7, 0)), -.6, .6)
    grain = blur(np.random.default_rng(3).normal(0, 1, (side, side)), 1.2) * 9
    # Beside it the paper is brown and hatched, as on the maps in the game.
    walk, wall = np.array([222, 208, 168.] if cell < .6 else [216, 180, 98.]), np.array([172, 132, 66.] if cell < .6 else [150, 106, 48.])  # Towns are pale, the open country is yellow
    s = np.clip((share - .35) / .3, 0, 1)[..., None]
    y, x = np.mgrid[:side, :side]
    hatch = np.clip(1.25 - np.abs((x + y + blur(np.random.default_rng(5).normal(0, 1, (side, side)), 6) * 22) % 7 - 3.5), 0, 1)[..., None]
    deep = np.clip((share < .5) * (1 - np.clip(seen(blur(np.pad(free * 1., 1), 8 / cell)[1:-1, 1:-1]) * 3.2, 0, 1)), 0, 1)[..., None]
    rgb = wall * (1 - .42 * hatch) + (walk - wall * (1 - .42 * hatch)) * s
    rgb = rgb * (1 - .45 * deep * (1 - s)) * (1 + slope * .3)[..., None]
    line = np.clip(1 - np.abs(share - .5) / .3, 0, 1)[..., None]
    rgb = rgb * (1 - .7 * line) + np.array([66, 40, 18.]) * .7 * line + grain[..., None]
    save(np.clip(rgb, 0, 255))
    print('map: %d points of %.2f m' % (side, metres))


if __name__ == '__main__':
    if len(sys.argv) == 3:
        interface(sys.argv[1], sys.argv[2])
    elif len(sys.argv) == 4:
        ground(sys.argv[2], sys.argv[3], sys.argv[1])
    else:
        sys.exit(__doc__)
