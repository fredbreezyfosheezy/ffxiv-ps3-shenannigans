"""Read 1.23b skill schedules and their drawing curves. Run with GAME to inspect the five packs."""
from pathlib import Path
import math
import re
import struct
import sys

PACKS = ('wsc/1030', 'wsc/1032', 'wsc/0039', 'wsc/1031', 'abl/0689')


def word(data, at):
    return struct.unpack_from('<I', data, at)[0]


def string(data, at):
    return data[at:data.index(b'\0', at)].decode('cp932')


def sections(data, kind):
    for match in re.finditer(b'SEDB' + kind + b'\0', data):
        start = match.start()
        yield data[start+48:start+word(data, start+16)]


def schedules(data):
    # The clip number indexes the string offsets, starting after the actor name.
    calls = {}
    target = None
    for block in sections(data, b'SCB'):
        names = block.index(b'String\0') + 16
        resources = block.index(b'RIDT\0') + 16
        header = block.index(b'Block000')
        at = header + 48
        for _ in range(word(block, header+24)):
            size, kind, actor, tick = struct.unpack_from('<HBBI', block, at)
            if size < 16 or at + size > len(block):
                raise ValueError('bad schedule clip')
            offset, = struct.unpack_from('<H', block, names + 2*(kind+1))
            clip = string(block, names + offset)
            if clip == 'ActionClip':
                action = string(block, resources + 16*word(block, at+16))
                calls[action] = tick, word(block, at+32)
            elif clip == 'RaptureCasterSchClip':
                target = tick
            at += size
    return calls, target


def curve(data, at):
    indirect, times, count = struct.unpack_from('<III', data, at)
    pos = word(data, indirect)
    keys = []
    for j in range(count):
        shape = word(data, pos)
        channels, degree = divmod(shape, 256)
        if not 1 <= channels <= 4 or degree > 2:
            raise ValueError('unknown curve')
        pos += 4
        values = []
        for _ in range(channels):
            values.append(struct.unpack_from('<%df' % (degree+1), data, pos))
            pos += 4 * (degree+1)
        tick = word(data, times + 4*j)
        keys.append((tick / 10000, values))
    return keys


def scene(data, models):
    h = word(data, 24)
    controls, _, labels, _, parts, count, order, entries, duration, _, types = struct.unpack_from('<11I', data, h+48)
    if count != entries:
        raise ValueError('incomplete layer list')
    # The root orders the layers by time. Its indices omit the root itself.
    start, total = struct.unpack_from('<II', data, parts+16)
    for j in range(total):
        tick, index = struct.unpack_from('<II', data, start + 8*j)
        entry = order + 72*(index+1)
        if index+1 >= entries or tick != word(data, entry+4):
            raise ValueError('inconsistent start time')
        part = parts + 56*word(data, entry)
        label = string(data, word(data, entry+28))
        ids, number = struct.unpack_from('<II', data, part)
        model, children = None, []
        for k in struct.unpack_from('<%dH' % number, data, ids):
            control = controls + 36*word(data, labels+28*k+20)
            resource, kind = struct.unpack_from('<II', data, control+24)
            name = string(data, word(data, types+24*kind+16))
            if name.endswith('/DrawResource'):
                model = string(data, resource+16)
            elif name.endswith('/GenerateMaster'):
                master = word(data, resource)
                at, many = struct.unpack_from('<II', data, master+28)
                for pointer in struct.unpack_from('<%dI' % many, data, at):
                    child, rest = divmod(pointer-parts, 56)
                    if rest or not 0 < child < count:
                        raise ValueError('bad generator link')
                    children.append(child)
        tracks, number = struct.unpack_from('<II', data, part+24)
        curves = {}
        for p in range(tracks, tracks+12*number, 12):
            group, at, lanes = struct.unpack_from('<III', data, p)
            for lane in range(lanes):
                curves[group, lane] = curve(data, at+12*lane)
        yield dict(id=word(data, entry), children=children, name=label, start=tick/10000, length=word(data, part+40)/10000,
                   texture=models[model] if model else None, model=model, curves=curves)


def read(game, path):
    raw = (Path(game) / 'client/vfx' / path).read_bytes()
    data = raw[:struct.unpack_from('>I', raw, 12)[0]]
    calls, target = schedules(data)
    models = {}
    for block in sections(data, b'vmdl'):
        h = word(block, 24)
        if word(block, h+36):
            models[string(block, h)] = string(block, word(block, h+32))[6:]
    # A leaf ties the scene to the action. Heavy Thrust stores its target before its caster.
    paths = data.split(b'\0')
    bindings = {paths[i-1].split(b'\\')[-1]: item.split(b'\\')[-4].decode()
                for i, item in enumerate(paths) if b'\\VLeafIns\\bin\\' in item}
    leaves = {}
    for leaf in sections(data, b'leaf'):
        action = bindings[string(leaf, word(leaf, 24)+32).encode()]
        marker = leaf.index(b'ffev')
        leaves[string(leaf, marker-16)] = action
    for block in sections(data, b'veff'):
        action = leaves[string(block, word(block, 24)+4)]
        start, duration = calls.pop(action)
        on_target = action.endswith(('tar', 'hit')) and path.startswith('wsc/')
        if on_target:
            start += target
        yield action, on_target, start/10000, duration/10000, list(scene(block, models))
    if calls:
        raise ValueError('unbound action')


def sample(keys, frame):
    """Each value is followed by coefficients in half-frame units."""
    for (start, a), (end, b) in zip(keys, keys[1:]):
        if frame >= end:
            continue
        t, span = max(0, frame-start), end-start
        values = []
        for lane, following in zip(a, b):
            value, speed, bend = (*lane, 0, 0)[:3]
            # Some channels have keys at different times. Only use the polynomial if it lands on the next key.
            if abs(value + 2*span*(speed + span*bend) - following[0]) > .002:
                values.append(value + (following[0]-value)*t/span)
            else:
                values.append(value + 2*t*(speed + t*bend))
        return values
    return [lane[0] for lane in keys[-1][1]]


def pack(game, names):
    """After the UI pixels. One pair of samples per motion frame, in main memory only."""
    layers, points, hits = [], [], [0.] * len(PACKS)
    for skill, path in enumerate(PACKS):
        for action, target, start, duration, parts in read(game, path):
            if target:
                hits[skill] = start
            for part in parts:
                texture = part['texture']
                if texture not in names or '減算' in part['name'] or '_sub' in part['name']:
                    continue
                colour, size = part['curves'][52, 0], part['curves'][51, 1]
                length = min(part['length'], duration - part['start'])
                count = math.ceil(length * 2) + 1
                layers.append(struct.pack('>4I2f', skill, names.index(texture), len(points), count,
                                          start + part['start'], float(target)))
                for i in range(count):
                    time = i * .5
                    rgba = sample(colour, time)
                    xy = sample(size, time)[:2]
                    if not all(math.isfinite(x) for x in rgba+xy):
                        raise ValueError(action)
                    points.append(struct.pack('>6f', *rgba, *xy))
    if not all(0 < t < 65 for t in hits[:4]):
        raise ValueError('missing skill contact')
    print('skills: %d layers, %d samples, target frames %s' % (len(layers), len(points), hits[:4]))
    return struct.pack('>4sII5f', b'VFX1', len(layers), len(points), *hits) + b''.join(layers + points)


if __name__ == '__main__':
    for path in PACKS:
        for action, target, start, duration, layers in read(sys.argv[1], path):
            print(path, action, 'target' if target else 'caster', start, duration)
            for layer in layers:
                print(' ', layer['id'], start + layer['start'], layer['length'], layer['texture'], layer['name'])
                if layer['children']:
                    print('    child units', layer['children'])
                for key, label in [((54, 0), 'generator'), ((52, 0), 'RGBA'), ((51, 1), 'scale')]:
                    for time, values in layer['curves'].get(key, []):
                        print('   ', label, '%g' % (start+layer['start']+time), *(round(v[0], 5) for v in values))
