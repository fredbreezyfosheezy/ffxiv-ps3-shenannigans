"""Prepare local music and effects from the 1.23b installation."""
import argparse
import array
import re
import struct
import sys
import wave
from pathlib import Path


def read(path, slot=0):
    data = path.read_bytes()
    if data[:8] != b'SEDBSSCF' or len(data) < 64 or struct.unpack_from('<H', data, 52)[0] <= slot:
        raise ValueError(f'{path}: missing stream')
    table, = struct.unpack_from('<I', data, 60)
    at, = struct.unpack_from('<I', data, table+4*slot)
    size, channels, rate, codec, start, end, extra = struct.unpack_from('<7I', data, at)
    pos = at + 32 + extra
    if not at or not size or pos + size > len(data) or channels not in (1, 2) or not 8000 <= rate <= 96000:
        raise ValueError(f'{path}: invalid or unsupported stream')
    return codec, channels, rate, data[at+32:pos], data[pos:pos+size]


def music(path):
    codec, channels, rate, _, data = read(path)
    if (codec, channels, rate) != (6, 2, 44100) or not data.startswith(b'OggS\0\2'):
        raise ValueError(f'{path}: expected plain stereo Ogg')
    # The Ogg loop comments count samples. The enclosing file uses byte positions.
    tags = dict(re.findall(rb'Loop(Start|End)=(\d+)', data[:8192]))
    first, last = int(tags[b'Start']), int(tags[b'End'])
    if not 0 <= first < last:
        raise ValueError('bad loop')
    print(path.name, first, last)
    return data


def effect(path, slot=0):
    codec, channels, rate, header, data = read(path, slot)
    if codec != 12 or struct.unpack_from('<H', header)[0] != 2:
        raise ValueError(f'{path}: expected Microsoft ADPCM')
    block, bits, _, frames, count = struct.unpack_from('<5H', header, 12)
    if bits != 4 or block < channels * 7 or len(data) % block or frames != 2 + (block - channels * 7)*2//channels:
        raise ValueError('invalid block size')
    pairs = list(struct.iter_unpack('<hh', header[22:22+count*4]))
    scale = (230, 230, 230, 230, 307, 409, 512, 614, 768)
    pcm = array.array('h')
    for at in range(0, len(data), block):
        weights = [pairs[i] for i in data[at:at+channels]]
        values = struct.unpack_from('<' + 'h'*channels*3, data, at+channels)
        step, recent, older = [list(values[i:i+channels]) for i in range(0, len(values), channels)]
        pcm.extend(older + recent)
        for byte in data[at+channels*7:at+block]:
            for c, code in ((0, byte >> 4), (channels-1, byte & 15)):
                a, b = weights[c]
                prediction = int((recent[c]*a + older[c]*b)/256)
                sample = prediction + step[c]*(code if code < 8 else code-16)
                older[c], recent[c] = recent[c], max(-32768, min(32767, sample))
                step[c] = max(16, step[c]*scale[code if code < 8 else 16-code]//256)
                pcm.append(recent[c])
    return channels, rate, pcm


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game', type=Path)
    args = parser.parse_args()
    work = Path(__file__).resolve().parents[1]/'work'
    scratch = work/'scratch'
    scratch.mkdir(parents=True, exist_ok=True)
    for song in (21, 25, 53, 59, 62, 66):
        data = music(args.game/f'data/07/FE/00/{song:02X}.DAT')
        (work/f'music{song}.ogg').write_bytes(data)
    # Order shared with Sound. The caster and target resources come from the five skill schedules.
    effects = [('cursor', 0x035b0003), ('accept', 0x035b0004), ('back', 0x035b0006),
               ('true', 0x33fe003f), ('vorpal', 0x33fe008f), ('feint', 0x33fe003d),
               ('heavy', 0x33fe00d4), ('blood', 0x33fc0019),
               ('true-hit', 0x33fe0041), ('vorpal-hit', 0x33fe0091),
               ('feint-hit', 0x33fe005f), ('heavy-hit', 0x33fe00d5)]
    with (work/'effects.pcm').open('wb') as pack:
        pack.write(b'SFX1')
        for name, number in effects + [('walk', 0x08070280), ('run', 0x080700bd)]:
            path = args.game/'data'/('/'.join(f'{b:02X}' for b in number.to_bytes(4, 'big'))+'.DAT')
            for slot in range(10 if name in ('walk', 'run') else 1):
                channels, rate, pcm = effect(path, slot)
                if sys.byteorder == 'big':
                    pcm.byteswap()
                if not slot:
                    with wave.open(str(scratch/f'{name}.wav'), 'wb') as out:
                        out.setparams((channels, 2, rate, 0, 'NONE', ''))
                        out.writeframes(pcm.tobytes())
                pcm.byteswap()
                pack.write(struct.pack('>III', rate, channels, len(pcm)))
                pack.write(pcm.tobytes())


if __name__ == '__main__':
    main()
