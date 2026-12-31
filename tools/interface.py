"""Read local 1.23b interface resources. No playback or network access."""
from pathlib import Path
import struct
import numpy as np


def resource(game, number):
    a, b, c, d = number.to_bytes(4, 'big')
    return (Path(game) / 'data' / f'{a:02X}/{b:02X}/{c:02X}/{d:02X}.DAT').read_bytes()


def sound(game, number):
    """One MS ADPCM effect from the system bank. Return mono samples at its native rate."""
    return effect(game, 0x035b0000 + number)


def effect(game, number, variant=0):
    data = resource(game, number)
    if data[:8] != b'SEDBSSCF' or not 0 <= variant < struct.unpack_from('<H', data, 52)[0]:
        raise ValueError('Missing effect variant')
    table, = struct.unpack_from('<I', data, 60)
    at, = struct.unpack_from('<I', data, table + 4 * variant)
    size, channels, rate, codec, _, _, extra, _ = struct.unpack_from('<8I', data, at)
    wave = at + 32
    block, = struct.unpack_from('<H', data, wave + 12)
    if codec != 12 or channels not in (1, 2) or not block or size % block or size > 250000:
        raise ValueError('Unexpected effect format')
    coeff = [struct.unpack_from('<hh', data, wave + 22 + i * 4) for i in range(7)]
    adapt = (230,230,230,230,307,409,512,614,768,614,512,409,307,230,230,230)
    start = wave + extra
    output = []
    for pos in range(start, start + size, block):
        predictors = [coeff[k] for k in data[pos:pos+channels]]
        delta, last, prior = [list(struct.unpack_from('<' + fmt * channels, data, pos + n * channels)) for fmt, n in [('H', 1), ('h', 3), ('h', 5)]]
        output.extend(prior)
        output.extend(last)
        for byte in data[pos + 7 * channels:pos + block]:
            for ch, k in ((0, byte >> 4), (channels - 1, byte & 15)):
                a, b = predictors[ch]
                value = int((a * last[ch] + b * prior[ch]) / 256) + (k if k < 8 else k - 16) * delta[ch]
                prior[ch], last[ch] = last[ch], min(32767, max(-32768, value))
                delta[ch] = max(16, adapt[k] * delta[ch] // 256)
                output.append(last[ch])
    return rate, np.asarray(output, dtype='f').reshape(-1, channels).mean(1) / 32768


# In the order visible on the lancer bar in the 1.23b recording.
ICONS = (('true', 41168), ('vorpal', 41172), ('feint', 41175), ('blood', 41166), ('heavy', 41171))


def icon(game, number):
    from PIL import Image
    import xiv1
    group, index = divmod(number, 10000)
    tex = xiv1.texture(resource(game, 0x1c590000 + group * 65536 + index))
    if (tex.format, tex.width, tex.height) != ('dxt5', 44, 44):
        raise ValueError('Unexpected action icon format')
    return np.asarray(Image.frombytes('RGBA', (44, 44), tex.mips[0], 'bcn', 3))
