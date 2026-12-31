"""Pictures inside the effect packs. Keep the order of the last sprites in Ui."""
from pathlib import Path
import re

import numpy as np
from PIL import Image

import xiv1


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
