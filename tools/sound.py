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


def menu_sound(path):
    with wave.open(str(path), 'rb') as source:
        channels, rate, frames = source.getnchannels(), source.getframerate(), source.getnframes()
        if (source.getsampwidth() != 2 or channels not in (1, 2) or
                not 8000 <= rate <= 96000 or not 0 < frames * channels <= 262144):
            raise ValueError(f'{path}: expected a short mono or stereo 16-bit PCM WAV')
        pcm = array.array('h', source.readframes(frames))
        if len(pcm) != frames * channels:
            raise ValueError(f'{path}: incomplete sound')
        if sys.byteorder == 'big':
            pcm.byteswap()
        return channels, rate, pcm


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game', type=Path)
    parser.add_argument('--effects-only', action='store_true')
    args = parser.parse_args()
    work = Path(__file__).resolve().parents[1]/'work'
    scratch = work/'scratch'
    scratch.mkdir(parents=True, exist_ok=True)
    for song in () if args.effects_only else (21, 25, 53, 59, 62, 66):
        data = music(args.game/f'data/07/FE/00/{song:02X}.DAT')
        (work/f'music{song}.ogg').write_bytes(data)
    # The order of Cues::Sound in cues.h. The caster and target sounds come from the five skill schedules.
    one = lambda first, *all: [(first + n, (0,)) for n in all]
    effects = one(0x035b0000, 3, 4, 1, 6, 11)
    effects += one(0x33fe0000, 0x3f, 0x8f, 0x3d, 0xd4) + one(0x33fc0000, 0x19)
    effects += one(0x33fe0000, 0x41, 0x91, 0x5f, 0xd5)
    effects += [(0x08070280, range(10)), (0x080700bd, range(10))]  # Walking and running
    effects += one(0x5df60000, 6, 5, 3)  # The spear
    effects += one(0x36720000, 0x84, 0x85, 0xc5, 0xc6, 0x87, 0x83)  # The dodo
    effects += [(base + n, (slot,)) for base in (0x5b320000, 0x5b3b0000) for n, slot in ((2, 1), (3, 1), (5, 0))]  # Two voices
    for model in ('m002', 'm511', 'm020'):
        table = (args.game/f'client/chara/mon/{model}/equ/e001/top_snd/0000').read_bytes()
        effects += [(struct.unpack_from('<I', table, slot * 4)[0], (0,)) for slot in (32, 99, 35, 31)]
    effects += one(0x035b0000, 8, 5)  # Refused, reward
    # The gladiator: the sounds of his skills begin and hit by wsc/1023, 1025, 0032, abl/0536 and 0583. His blows are the fifth, sixth and first
    # entry in the table of the gladius, w076/equ/e001/top_snd, as those of the spear are in its own.
    effects += one(0x33fe0000, 0x77, 0x78, 0x6a) + one(0x33fc0000, 0x69, 0x82) + one(0x33fe0000, 0x80, 0x79, 0xa5)
    table = (args.game/'client/chara/wep/w076/equ/e001/top_snd/0010').read_bytes()
    effects += [(struct.unpack_from('<I', table, slot * 4)[0], (0,)) for slot in (4, 5, 0)]
    # mgc/0513, 0101, 0510, 1085 and abl/0692. The cane has just one swing.
    effects += one(0x286d0000, 0xe6, 0x68, 0x26, 0xb9) + one(0x33fc0000, 2)
    table = (args.game/'client/chara/wep/w331/equ/e001/top_snd/0002').read_bytes()
    effects += [(struct.unpack_from('<I', table, slot * 4)[0], (0,)) for slot in (4, 0)]
    # Timed guard uses the second impact in the Bronze Hoplon table.
    table = (args.game/'client/chara/wep/w031/equ/e008/top_snd/0000').read_bytes()
    effects.append((struct.unpack_from('<I', table, 4)[0], (0,)))
    for model, look in (('m028', 0), ('m035', 0), ('m013', 1), ('m510', 0)):
        table = (args.game/f'client/chara/mon/{model}/equ/e001/top_snd/{look:04d}').read_bytes()
        effects += [(struct.unpack_from('<I', table, slot * 4)[0], (0,)) for slot in (32, 99, 35, 31)]
    # Shared rhand_nmg, then Thunder, Parsimony, Blizzard, Necrogenesis and Fire.
    effects += one(0x615e0000, 1) + one(0x286d0000, 0xf1) + one(0x33fc0000, 0x7c)
    effects += one(0x286d0000, 0x5f) + one(0x33fc0000, 0xb6) + one(0x286d0000, 0x89)
    table = (args.game/'client/chara/wep/w281/equ/e001/top_snd/0010').read_bytes()
    effects += [(struct.unpack_from('<I', table, slot * 4)[0], (0,)) for slot in (4, 0)]
    if sum(len(slots) for _, slots in effects) != 106:
        raise ValueError('Cues::Sound says otherwise')
    # Fred's two local menu sounds take the places of Move and Accept. Keep Back and the camera cues.
    menu = {number: menu_sound(path) for number, filename in ((0x035b0003, 'tab.wav'), (0x035b0004, 'ffxiv-alpha-confirm-chime-rebuilt.wav'))
            if (path := work/'sounds'/filename).is_file()}
    with (work/'effects.pcm').open('wb') as pack:
        pack.write(b'SFX4')
        for number, slots in effects:
            path = args.game/'data'/('/'.join(f'{b:02X}' for b in number.to_bytes(4, 'big'))+'.DAT')
            name = f'{number:08x}'
            for slot in slots:
                channels, rate, pcm = menu[number] if number in menu else effect(path, slot)
                if number == 0x615e0001:
                    pcm = pcm[:3 * rate * channels]  # Longest cast
                if sys.byteorder == 'big':
                    pcm.byteswap()
                with wave.open(str(scratch/f'{name}-{slot}.wav'), 'wb') as out:
                    out.setparams((channels, 2, rate, 0, 'NONE', ''))
                    out.writeframes(pcm.tobytes())
                pcm.byteswap()
                pack.write(struct.pack('>III', rate, channels, len(pcm)))
                pack.write(pcm.tobytes())


if __name__ == '__main__':
    main()
