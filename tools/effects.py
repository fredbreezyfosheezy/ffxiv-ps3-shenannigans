"""Pictures inside the effect packs. Keep the order of the last sprites in Ui."""
from pathlib import Path
import re

import numpy as np
from PIL import Image

import particles
import xiv1


def ring(data, model, picture, turns, low, high):
    """A ring bent flat into a square. The mesh has three circles of corners: how solid it is and where in the picture depend on them.
    turns, low, high: how often the picture goes round, and which part of its height, about three frames into the hit."""
    block = next(b for b in particles.sections(data, b'vmdl') if particles.string(b, particles.word(b, 24)) == model)
    h = particles.word(block, 24)
    mesh = block[particles.word(block, h+44):][:particles.word(block, h+48)]
    at = next(i for i in range(0, len(mesh)-20, 4) if particles.word(mesh, i) == 11 and particles.word(mesh, i+8) == 1 and particles.word(mesh, i+12) >> 16 > 9)
    count, step = particles.word(mesh, at+12) >> 16, mesh[at+16]
    first = at + 8 + particles.word(mesh, at+4) - count * step
    rows = {}
    for i in range(count):
        v = mesh[first + step*i:][:step]
        x, y = np.frombuffer(v[:4], '<i2') / 32767
        rows[round(float(np.hypot(x, y)), 2)] = v[15] / 255, float(np.frombuffer(v[18:20], '<f2')[0])
    radii = sorted(rows)
    side = 128
    y, x = (np.mgrid[0:side, 0:side] + .5) / (side / 2) - 1
    r, u = np.hypot(x, y), np.arctan2(y, x) / (2 * np.pi) % 1
    solid = np.interp(r, radii, [rows[k][0] for k in radii]) * (r < 1)
    v = low + (high - low) * np.interp(r, radii, [rows[k][1] for k in radii])
    source = np.asarray(picture.convert('RGB')).astype(float)
    tall, wide = source.shape[:2]
    out = np.zeros((side, side, 4), 'u1')
    out[..., :3] = source[(v * tall).astype(int) % tall, (u * turns * wide).astype(int) % wide]
    out[..., 3] = 255 * solid
    return out


def shared(game):
    """Those of the hits all fights share."""
    data = (Path(game) / particles.SHARED).read_bytes()

    def picture(name):
        at = next(m.start() for m in re.finditer(b'GTEX', data) if name + b'\0' in data[m.start()-64:m.start()])
        t = xiv1.texture(data[:16] + bytes(at - 16) + data[at:])
        if t.format == 'dxt1':
            return Image.frombytes('RGBA', (t.width, t.height), t.mips[0], 'bcn', (1, 'DXT1'))
        return Image.frombytes('RGBA', (t.width, t.height), t.mips[0], 'raw', 'BGRA')
    a = np.asarray(picture(b'glo_4_0'))  # A quarter, brightest at the lower right
    a = np.concatenate((a, a[:, ::-1]), axis=1)
    yield 'glo_4_0', np.concatenate((a, a[::-1]))
    yield 'kona1', np.asarray(picture(b'kona1'))
    yield 'ring_hit_sonic', ring(data, '1f0cHHhit_sonic', picture(b'hit_sonic'), 2, .63, .97)
    yield 'ring_uv_0', ring(data, '3OYCNvdst_ring0', picture(b'uv_0'), 2, 0, 1)


def pictures(game):
    for path, names in [('wsc/1030', ('hitm_f01y', 'wave_f01y')), ('wsc/1032', ('hit0_f01y', 'fire_f02y')),
                        ('wsc/0039', ('flah_f04w',)), ('wsc/1031', ('flah_f07w',)), ('abl/0689', ('aura_u05y',)),
                        ('wsc/1030', ('glow_f01y',)), ('wsc/1032', ('glow_f06w',)),
                        ('wsc/0039', ('glow_g00w', 'glow_f04w')), ('wsc/1031', ('glow_f01w',))]:
        data = (Path(game) / 'client/vfx' / path).read_bytes()
        for name in names:
            # The GTEX offsets count from the pixel block of the enclosing PWIB.
            at = next(m.start() for m in re.finditer(b'GTEX', data) if name.encode() in data[m.start()-40:m.start()-24])
            t = xiv1.texture(data[:16] + bytes(at - 16) + data[at:])
            size = t.width, t.height
            if t.format == 'dxt5':
                image = Image.frombytes('RGBA', size, t.mips[0], 'bcn', (3, 'DXT5'))
            elif t.format == 'xrgb':
                image = Image.frombytes('RGB', size, t.mips[0], 'raw', 'BGRX').convert('RGBA')
            elif t.format == 'argb':
                image = Image.frombytes('RGBA', size, t.mips[0], 'raw', 'BGRA')
            else:
                raise xiv1.FormatError(name)
            if name.startswith(('hit', 'flah_f04', 'glow')):
                # Only a quadrant is stored. Its bright centre is at the lower left for hits and glow_f01y, lower right otherwise.
                if name.startswith('hit') or name == 'glow_f01y':
                    image = image.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
                a = np.asarray(image)
                a = np.concatenate((a, a[:, ::-1]), axis=1)
                image = Image.fromarray(np.concatenate((a, a[::-1])))
            side = 32 if name.startswith('glow') else 64
            pixels = np.array(image.resize((side, side), Image.Resampling.LANCZOS))
            if name == 'aura_u05y':
                # The original wraps around a model. Fade the edge of the flat picture.
                y, x = np.ogrid[-31.5:32, -31.5:32]
                pixels[..., 3] = pixels[..., 3] * np.clip((31 - np.hypot(x, y)) / 9, 0, 1)
            elif name.startswith('hit'):
                # Preserve the thin rays when reducing a whole burst to 64 points.
                pixels[..., 3] = np.sqrt(pixels[..., 3].astype(float) * 255)
            yield name, pixels
    yield from shared(game)
