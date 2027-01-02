"""Read 1.23b skill schedules, the hits all fights share and their drawing curves. Run with GAME to inspect the packs."""
from pathlib import Path
import math
import re
import struct
import sys

PACKS = ('wsc/1030', 'wsc/1032', 'wsc/0039', 'wsc/1031', 'abl/0689')
# Conjurer schedules begin on the recipient at release. Their sets follow the shared hits.
SPELLS = ('mgc/0513', 'mgc/0101', 'mgc/0510', 'mgc/1085', 'abl/0692')
SPELLS += ('mgc/0503', 'abl/0568', 'mgc/0502', 'abl/0695', 'mgc/0501')
# The draw models we can flatten, in Ui order. Protect wraps the same gradient round two different meshes.
SPELL_MODELS = (('1WkA6aso1roc1t', '3yhlhHsmk_c02t', '32THVccr0htm02t', '4vtGuLpl0glw01t'), ('3OpOV2gl00', '2TVKo9pr02'),
                ('0VUF7Psp0wid02t', '1mLExNpl0fla01t', '2lfOo0pl0glw01t', '3c9nopcr0snc12t'),
                ('3hkdnlcr1non01t', '4vhFbHcr1non03t'), ('2njVynpl0glo01w', '3FA15Zpl0aur02w', '31d31crg0aur02w'))
SPELL_MODELS += (('1gere3cr0ele01k', '2h0e41ds0ele01k'), ('1zfhPdrx0arc01w', '4EcLEPrx0line01'),
                 ('2wZVs1pl0smk06t', '2wu9udcr0kir01t'), ('0Gpqtvds2aur04w', '0ydaKCcr2aur02w'),
                 ('0b07QJuv_fire0', '4fRJ4ehit01'))
# Extra models follow FlameHit. The two wind layers have different UV tracks.
EXTRA = {2: ('0bqDdmpl0dst01t',), 5: ('3dgxhHele_c01k',), 7: ('011xOfdst_c01k', '3rp8ETpl0kir01t'), 9: ('0FQ0iLgl00',)}
DEBRIS = ('3zplUqroc_c01t', '3zplUTroc_c02t')
SHEETS = {'3dgxhHele_c01k': 2, '011xOfdst_c01k': 4}
SCROLL = {'0VUF7Psp0wid02t': 8, '3c9nopcr0snc12t': 8}


# Keep the indexed surfaces. The other layers still use pictures projected by effects.py.
SURFACES = {SPELL_MODELS[1][1], *SPELL_MODELS[5], SPELL_MODELS[9][0], *SPELL_MODELS[3]}


def frames(part):
    model = part['model']
    if model in SHEETS:
        return SHEETS[model] ** 2
    return SCROLL.get(model, 1)


def picture(part, frame):
    model = part['model']
    if not frame and not (model == '0VUF7Psp0wid02t' and part['id'] == 3):
        return model
    return f"{model}.{part['id']}.{frame}"


# The client plays one strength, one kind of attack and one result for every hit (0x7a19e1). The order is Hits::Set in ps3/hits.h.
SHARED = 'data/15/D9/00/00.DAT'
HITS = ('dkpv_l', 'dkpv_crit', 'dkdt_norm', 'dkdt_kill', 'dkpa_totu', 'dkpa_da', 'dmt_sway', 'dkpa_zan')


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


def scene(data, models, flat=False):
    h = word(data, 24)
    controls, _, labels, _, parts, count, order, entries, duration, _, types = struct.unpack_from('<11I', data, h+48)
    if count != entries:
        raise ValueError('incomplete layer list')
    # The root orders the layers by time. Its indices omit the root itself.
    start, total = struct.unpack_from('<II', data, parts+16)
    # Nested flashes (Stone) are absent from the root list. Their order entries still give absolute start times.
    for j in range(entries - 1 if flat else total):
        if flat:
            tick, index = word(data, order + 72*(j+1) + 4), j
        else:
            tick, index = struct.unpack_from('<II', data, start + 8*j)
        entry = order + 72*(index+1)
        if index+1 >= entries or tick != word(data, entry+4):
            raise ValueError('inconsistent start time')
        part = parts + 56*word(data, entry)
        label = string(data, word(data, entry+28))
        ids, number = struct.unpack_from('<II', data, part)
        model, children, facing, spray = None, [], True, {}
        choices = ()
        for k in struct.unpack_from('<%dH' % number, data, ids):
            control = controls + 36*word(data, labels+28*k+20)
            resource, kind = struct.unpack_from('<II', data, control+24)
            name = string(data, word(data, types+24*kind+16))
            if name.endswith('/DrawResource'):
                # A table of alternatives (Stone debris) has pointers here instead of an inline model name.
                if not flat or word(data, resource+12) == 1:
                    model = string(data, resource+16)
                elif word(data, resource+12) == 2:
                    table = word(data, resource+8)
                    if table + 104 <= len(data) and data[table+28:table+32] == b'ldmv' and data[table+80:table+84] == b'ldmv':
                        choices = tuple(string(data, table+12+52*j) for j in range(2))
            elif name.endswith(':MatrixRoot'):
                facing = data[resource+1] == 4  # 5 keeps its place in the world.
            elif name.endswith('/ManyGenerateFormSphere'):
                spray['up'] = data[resource+22] == 2
            elif name.endswith('/ManyGenerateMotionEmission'):
                f = struct.unpack_from('<12f', data, resource)
                spray.update(speed=f[3], vary=f[7], fall=f[9], drag=f[11])
            elif name.endswith('/ManyGenerateDrawLine'):
                spray.update(life=word(data, resource+44), colours=struct.unpack_from('<8f', data, resource+48),
                             trail=word(data, resource+80), wide=tuple(data[resource+84:resource+86]))
            elif flat and name.endswith('/GenerateTimeArea'):
                pointer = word(data, resource+12)
                if parts < pointer < parts+56*count and not (pointer-parts) % 56:
                    children.append((pointer-parts)//56)
            elif name.endswith('/GenerateMaster'):
                master = word(data, resource)
                if flat and (master + 36 > len(data) or word(data, resource+4) != 1):
                    continue
                at, many = struct.unpack_from('<II', data, master+28)
                if flat:
                    many &= 255  # Fire sets the next flag byte on its single child.
                    if many != 1 or at + 4 > len(data):
                        continue
                for pointer in struct.unpack_from('<%dI' % many, data, at):
                    child, rest = divmod(pointer-parts, 56)
                    if rest or not 0 < child < count:
                        if flat:
                            continue
                        raise ValueError('bad generator link')
                    children.append(child)
        tracks, number = struct.unpack_from('<II', data, part+24)
        curves = {}
        for p in range(tracks, tracks+12*number, 12):
            group, at, lanes = struct.unpack_from('<III', data, p)
            for lane in range(lanes):
                curves[group, lane] = curve(data, at+12*lane)
        yield dict(id=word(data, entry), children=children, choices=choices, name=label, start=tick/10000, length=word(data, part+40)/10000,
                   texture=models.get(model) if flat else models[model] if model else None, model=model, curves=curves, facing=facing, spray=spray)


def pictures(data):
    models = {}
    for block in sections(data, b'vmdl'):
        h = word(block, 24)
        if word(block, h+36):
            models[string(block, h)] = string(block, word(block, h+32))[6:]
    return models


def bound(data):
    # A leaf ties the scene to the action. Heavy Thrust stores its target before its caster.
    paths = data.split(b'\0')
    bindings = {paths[i-1].split(b'\\')[-1]: item.split(b'\\')[-4].decode()
                for i, item in enumerate(paths) if b'\\VLeafIns\\bin\\' in item}
    leaves = {}
    for leaf in sections(data, b'leaf'):
        action = bindings.get(string(leaf, word(leaf, 24)+32).encode())
        marker = leaf.index(b'ffev')
        leaves[string(leaf, marker-16)] = action
    return leaves


def shared(game):
    data = (Path(game) / SHARED).read_bytes()
    leaves, models, found = bound(data), pictures(data), {}
    models = {name: 'ring_' + picture if 'ring' in name or 'sonic' in name else picture for name, picture in models.items()}
    for block in sections(data, b'veff'):
        action = leaves.get(string(block, word(block, 24)+4))
        if action in HITS:
            found[action] = list(scene(block, models))
    return [found[name] for name in HITS]


def read(game, path):
    raw = (Path(game) / 'client/vfx' / path).read_bytes()
    data = raw[:struct.unpack_from('>I', raw, 12)[0]]
    calls, target = schedules(data)
    models, leaves = pictures(data), bound(data)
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


def instances(parts, spell):
    # Channel 54 rises through whole numbers. Interpret each crossing as one birth.
    # The files give the emitter bounds but we do not have the client's random sequence.
    parents = {child: p for p in parts for child in p['children'] if (54, 0) in p['curves']}
    for part in parts:
        parent = parents.get(part['id'])
        if parent is None or spell not in (0, 1, 2, 5, 7, 9) or not (part['texture'] or part['choices'] == DEBRIS):
            yield part
            continue
        keys = parent['curves'][54, 0]
        births = []
        for frame in range(math.ceil(keys[-1][0]*2)+1):
            amount = math.floor(sample(keys, frame/2)[0] + .00001)
            births.extend([frame/2] * (amount - len(births)))
        if not births:
            yield part
            continue
        for j, time in enumerate(births):
            model = DEBRIS[j % 2] if part['choices'] == DEBRIS else part['model']
            yield dict(part, model=model, texture=model, start=parent['start'] + time,
                       emitter=parent, birth=time, direction=math.tau * j / len(births), copies=births.count(time))


def pack(game, names, surface):
    """After the UI pixels. One pair of samples per motion frame, in main memory only."""
    layers, points, sprays, hits = [], [], [], [0.] * len(PACKS)

    meshes = []

    def add(which, part, start, length, where):
        texture = part['texture']
        if texture not in names or '減算' in part['name'] or '_sub' in part['name']:
            return
        colour, size, turn = part['curves'][52, 0], part['curves'][51, 1], part['curves'].get((65587, 0))
        count = math.ceil(length * 2) + 1
        layers.append(struct.pack('>4I5f', which, names.index(texture), len(points), count, start + part['start'], where,
                                  *(v[0] for v in turn[0][1])) if where == 2 else
                      struct.pack('>4I5f', which, names.index(texture), len(points), count, start + part['start'], where, 0, 0, 0))
        moving = which >= len(PACKS) + len(HITS)
        if texture in SURFACES:
            meshes.append(surface(data, part, len(layers)-1, count))
        images = [names.index(picture(part, j)) for j in range(frames(part))] if moving else [names.index(texture)]
        for i in range(count):
            time = i * .5
            rgba, xy = sample(colour, time), sample(size, time)[:2]
            if not all(math.isfinite(x) for x in rgba+xy):
                raise ValueError(texture)
            shift, angle = [0., 0., 0.], 0.
            if moving:
                shift = sample(part['curves'][51, 0], time)
                if turn and (len(turn) > 1 or texture in SURFACES or which - len(PACKS) - len(HITS) in (1, 9)):
                    angle = sample(turn, time)[2]
            if 'emitter' in part:
                parent, direction = part['emitter']['curves'], part['direction']
                origin = sample(parent[51, 0], part['birth'] + time)
                extent = sample(parent[51, 1], part['birth'] + time)
                shift = [x + y for x, y in zip(shift, origin)]
                shift[0] += math.cos(direction) * extent[0] * .5
                shift[1] += math.sin(direction) * extent[1] * .5
                if texture in DEBRIS:
                    angle += direction
                rgba[3] /= part['copies']
            # The three additive glows share the centre on our flat sheet. Keep the flame visible below them.
            if texture == '0FQ0iLgl00':
                rgba = [*rgba[:3], rgba[3] * .32]
            if not all(math.isfinite(x) for x in (*shift, angle)):
                raise ValueError(texture)
            cycles = 4 if texture == '011xOfdst_c01k' else 1
            image = images[min(cycles*len(images)-1, int(time * cycles * len(images) / part['length'])) % len(images)]
            points.append(struct.pack('>10fI', *rgba, *xy, *shift, angle, image))

    for skill, path in enumerate(PACKS):
        for action, target, start, duration, parts in read(game, path):
            if target:
                hits[skill] = start
            for part in parts:
                add(skill, part, start, min(part['length'], duration - part['start']), float(target))
    for i, path in enumerate(SPELLS):
        data = (Path(game) / 'client/vfx' / path).read_bytes()
        calls, target = schedules(data)
        leaves = bound(data)
        models = {model: model for model in SPELL_MODELS[i] + EXTRA.get(i, ())}
        seen = set()
        for block in sections(data, b'veff'):
            action = leaves[string(block, word(block, 24)+4)]
            if action is None and path == 'abl/0568':  # Skip the unbound scene.
                continue
            start, duration = calls[action]
            for part in instances(list(scene(block, models, flat=True)), i):
                if not part['texture']:
                    continue
                length = min(part['length'], duration / 10000 - part['start'])
                if length <= 0:
                    continue
                add(len(PACKS) + len(HITS) + i, part, (target + start) / 10000, length, 1.)
                seen.add(part['texture'])
        if seen != set(models) | (set(DEBRIS) if i == 0 else set()):
            raise ValueError('missing spell layer in ' + path)
    for i, parts in enumerate(shared(game)):
        for part in parts:
            if part['texture']:
                add(len(PACKS) + i, part, 0, part['length'], 1. if part['facing'] else 2.)
            elif 'trail' in part['spray']:
                f, tint = part['spray'], sample(part['curves'][52, 0], 0)
                colours = [c * tint[k % 4] for k, c in enumerate(f['colours'])]
                sprays.append(struct.pack('>3I16f', len(PACKS) + i, int(sample(part['curves'][53, 0], 0)[0]), f['up'], part['start'],
                                          f['life'], f['speed'], f['vary'], f['fall'], f['drag'], f['trail'], *f['wide'], *colours[:3], colours[3], *colours[4:7]))
    if not all(0 < t < 65 for t in hits[:4]):
        raise ValueError('missing skill contact')
    print('effects: %d layers, %d samples, %d sprays, target frames %s' % (len(layers), len(points), len(sprays), hits[:4]))
    return struct.pack('>4s3I5f', b'VFX4', len(layers), len(points), len(sprays), *hits) + b''.join(layers + points + sprays) + struct.pack('>I', len(meshes)) + b''.join(meshes)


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
    for name, layers in zip(HITS, shared(sys.argv[1])):
        print(name)
        for layer in layers:
            print(' ', layer['id'], layer['start'], layer['length'], layer['texture'], layer['name'], 'faces the eye' if layer['facing'] else 'stands', layer['spray'] or '')
