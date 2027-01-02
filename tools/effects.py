"""Pictures inside the effect packs. Keep the order of the last sprites in Ui."""
from pathlib import Path
import re
import struct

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
    extra, animation = [], []
    for i, (path, models) in enumerate(zip(particles.SPELLS, particles.SPELL_MODELS)):
        data = (Path(game) / 'client/vfx' / path).read_bytes()
        textures = particles.pictures(data)
        base = {}
        for block in particles.sections(data, b'veff'):
            for part in particles.scene(block, textures, flat=True):
                model = part['model']
                if model not in particles.SCROLL and model not in particles.SHEETS:
                    continue
                count = particles.frames(part)
                for j in range(count):
                    name = particles.picture(part, j)
                    t = part['length'] * (j + .5) / count
                    offset, scale = (particles.sample(part['curves'][50, lane], t) for lane in (0, 1))
                    pixels = projected(data, model, textures[model], offset, scale, j)
                    if name == model:
                        base[model] = pixels
                    else:
                        animation.append((name, pixels))
        for model in models + particles.EXTRA.get(i, ()):
            pixels = base[model] if model in base else projected(data, model, textures[model])
            if model in models:
                yield model, pixels
            else:
                extra.append((model, pixels))
    yield from extra
    yield from animation
    data = (Path(game) / 'client/vfx' / particles.SPELLS[0]).read_bytes()
    textures = particles.pictures(data)
    for model in particles.DEBRIS:
        image = texture_image(data, textures[model])
        block = next(b for b in particles.sections(data, b'vmdl') if particles.string(b, particles.word(b, 24)) == model)
        h = particles.word(block, 24)
        mesh = block[particles.word(block, h+44):][:particles.word(block, h+48)]
        a = next(i for i in range(0, len(mesh)-20, 4) if particles.word(mesh, i) == 11 and particles.word(mesh, i+12) >> 16 == 4 and mesh[i+16] == 28)
        first = a + 8 + particles.word(mesh, a+4) - 4 * 28
        uv = np.ndarray((4, 2), '<f2', mesh, first+12, (28, 2))
        box = tuple(np.rint(np.array([uv.min(0), uv.max(0)]) * image.size).astype(int).flat)
        yield model, np.asarray(image.crop(box).resize((24, 24), Image.Resampling.LANCZOS))


def projected(data, model, texture, offset=(0, 0), scale=(1, 1), frame=0):
    """Bake a front view of the effect mesh into the sheet. Keep its UV seams and vertex opacity."""
    image = texture_image(data, texture)
    if model in particles.SURFACES:
        # Two repeats let a triangle cross a seam without sampling the next picture in the atlas.
        return np.tile(np.asarray(image.resize((48, 48), Image.Resampling.LANCZOS)), (2, 2, 1))
    if model in particles.SHEETS:
        # The 28-byte quads step across the texture in row order. Ice repeats the same 16 cells.
        side = particles.SHEETS[model]
        width, height = image.width // side, image.height // side
        x, y = frame % side * width, frame // side * height
        return np.asarray(image.crop((x, y, x + width, y + height)))
    if texture == 'smok_f02t':  # A single animated quad with a different vertex format.
        return np.asarray(image.resize((64, 64), Image.Resampling.LANCZOS))
    faces, xyz, uv, tint = geometry(data, model)
    uv = uv * scale + offset
    # A slight view from above keeps horizontal rings visible.
    xy = xyz[:, :2].copy()
    if np.ptp(xyz[:, 2]) > .1:
        xy[:, 1] = .94 * xy[:, 1] + .34 * xyz[:, 2]
    xy *= 62 / np.abs(xy).max()
    xy[:, 1] *= -1
    xy += 63.5
    source = np.asarray(image)
    out = np.zeros((128, 128, 4), 'u1')
    for face in faces:
        tri = xy[face]
        x0, y0 = np.floor(tri.min(0)).astype(int)
        x1, y1 = np.ceil(tri.max(0)).astype(int)
        y, x = np.mgrid[y0:y1+1, x0:x1+1]
        base = tri[1:] - tri[0]
        if abs(np.linalg.det(base)) < 1e-6:
            continue
        weights = (np.stack((x, y), -1) - tri[0]) @ np.linalg.inv(base)
        weights = np.dstack((1 - weights.sum(-1), weights))
        inside = weights.min(-1) >= -1e-6
        w, x, y = weights[inside], x[inside], y[inside]
        u, v = ((w @ uv[face] % 1) * [image.width, image.height]).astype(int).T
        colour = source[v, u] * (w @ tint[face])
        keep = colour[:, 3] >= out[y, x, 3]
        out[y[keep], x[keep]] = colour[keep].clip(0, 255)
    side = 40 if model in particles.SCROLL else 64
    return np.asarray(Image.fromarray(out).resize((side, side), Image.Resampling.LANCZOS))


def texture_image(data, texture):
    at = next(m.start() for m in re.finditer(b'GTEX', data) if data[m.start()-34:m.start()-24].rstrip(b'\0') == texture.encode())
    t = xiv1.texture(data[:16] + bytes(at - 16) + data[at:])
    if t.format in ('dxt1', 'dxt5'):
        image = Image.frombytes('RGBA', (t.width, t.height), t.mips[0], 'bcn', 1 if t.format == 'dxt1' else 3)
    elif t.format in ('argb', 'xrgb'):
        image = Image.frombytes('RGBA' if t.format == 'argb' else 'RGB', (t.width, t.height), t.mips[0], 'raw',
                                'BGRA' if t.format == 'argb' else 'BGRX').convert('RGBA')
    else:
        raise xiv1.FormatError(texture)
    return image


def geometry(data, model):
    block = next(b for b in particles.sections(data, b'vmdl') if particles.string(b, particles.word(b, 24)) == model)
    h = particles.word(block, 24)
    mesh = block[particles.word(block, h+44):][:particles.word(block, h+48)]
    word = particles.word
    a = next(i for i in range(0, len(mesh)-20, 4) if word(mesh, i) == 11 and word(mesh, i+8) == 1 and word(mesh, i+12) >> 16)
    n, step = word(mesh, a+12) >> 16, mesh[a+16]
    b = a + 8 + word(mesh, a+4)
    first = b - step*n
    end, count = b + 8 + word(mesh, b+4), word(mesh, b+12)
    if step not in (20, 24) or word(mesh, b) != 12 or count % 3 or end > len(mesh):
        raise xiv1.FormatError(model)
    faces = np.frombuffer(mesh[end-2*count:end], '<u2').reshape(-1, 3)
    xyz = np.ndarray((n, 3), '<i2', mesh, first, (step, 2)) / 32767
    uv = np.ndarray((n, 2), '<f2', mesh, first+16, (step, 2)).astype(float)
    tint = np.ndarray((n, 4), 'u1', mesh, first+12, (step, 1)) / 255
    if faces.max() >= n:
        raise xiv1.FormatError(model)
    return faces, xyz, uv, tint


def surface(data, part, layer, count):
    model = part['model']
    faces, xyz, uv, tint = geometry(data, model)
    block = next(b for b in particles.sections(data, b'vmdl') if particles.string(b, particles.word(b, 24)) == model)
    h = particles.word(block, 24)
    distortion = None
    if particles.word(block, h+36) == 2:
        name = particles.string(block, particles.word(block, h+32)+24)[6:]
        distortion = np.asarray(texture_image(data, name).convert('RGBA'))[:, :, :2] / 255 - .5
    out = [struct.pack('>4I', layer, len(xyz), len(faces), part['facing']),
           np.column_stack((xyz, tint)).astype('>f4').tobytes(), faces.astype('>u4').tobytes()]
    for j in range(count):
        def track(group, lane):
            return particles.sample(part['curves'][group, lane], j * .5)
        out.append(struct.pack('>3f', track(51, 1)[2], *track(65587, 0)[:2]))
        coords = uv * track(50, 1) + track(50, 0)
        if distortion is not None:
            # Approximate a second texture lookup at the vertices. Both meshes have identical UV pairs.
            x, y = ((uv * track(50, 3) + track(50, 2)) % 1 * distortion.shape[1::-1]).astype(int).T
            coords += distortion[y, x] * track(49, 0)[0]
        out.append(coords.astype('>f4').tobytes())
    return b''.join(out)
