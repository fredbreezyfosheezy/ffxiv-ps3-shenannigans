"""contacts.py GAME [c001 ...] checks local battle commands and measures forward reach."""
import os
import re
import struct
import sys

import numpy as np

import chara
import fight
import xiv1
import xivchar


def swing_cues(data):
    # The attack RES contains a selector followed by one scheduler block per swing.
    for block in data.split(b'SEDBSCB')[2:]:
        types = re.findall(rb'\w+Clip', block)
        start = block.index(b'Block000')
        count = struct.unpack_from('<I', block, start + 24)[0]
        at = start + 48
        sounds = []
        for _ in range(count):
            size, kind, when = struct.unpack_from('<HHI', block, at)
            if size < 16 or at + size > len(block) or kind >= len(types):
                raise ValueError('Unexpected swing scheduler record')
            if types[kind] == b'RaptureCharaActionSoundClip':
                sounds.append(when / 10000)
            at += size
        yield sounds


def commands(data, name):
    # Only the MCB layout in the spear and dodo packs. The block clock has 10,000 units per frame.
    data = xivchar.parts(data)[0]
    entry = next(e for e in xiv1.Section(data).entries() if e.type == 'MCB' and e.path.endswith(name))
    size = struct.unpack_from('<I', data, entry.at + 16)[0]
    block = data[entry.at:entry.at + size]
    types = re.findall(rb'\w+Clip', block)
    start = block.index(b'@BLK')
    count = struct.unpack_from('<H', block, start + 16)[0]
    at = start + 24
    for _ in range(count):
        length, kind, when = struct.unpack_from('<HHI', block, at)
        if length < 16 or at + length > len(block) or kind >= len(types):
            raise ValueError('Unexpected command layout in ' + name)
        if types[kind] == b'RapturePhysicsIgnoreLookAtClip':
            yield 'ignore', when / 10000, struct.unpack_from('<I', block, at + 20)[0] / 10000
        if types[kind] == b'RaptureWeaponAutoConstClip':
            yield 'weapon', when / 10000, 0
        at += length


def measure(game, race):
    beast = race == 'dodo'
    if beast:
        folder = os.path.join(game, fight.MONSTER % 'm032', 'act/emp_emp')
        skeleton = fight.Thing(game, *fight.THINGS[0]).skeleton
        joint = skeleton.names.index('j_kao')
        cues = dict(hit1=19, hit2=27, slash=27, thrust=27)
    else:
        base = os.path.join(game, chara.FOLDER % race)
        files = {}
        skeleton, joint, _, _, _, _ = fight.carried(base, files)
        left = skeleton.names.index('n_buki_l')
        assert left == joint - 1
        stance = files['bid/base/0000']['cbbm_id0']
        # The motions carry the spear on n_buki_l. The other hand has to lie on the shaft behind it by itself.
        gaps, behind, right, joint = [], [], joint, left
        for frame in range(int(stance.length)):
            pose = skeleton.pose(stance, frame)
            reach, axis = pose[right][3, :3] - pose[joint][3, :3], pose[joint][1, :3]
            gaps.append(np.linalg.norm(np.cross(reach, axis))), behind.append(-reach @ axis)
        assert min(behind) > .3 and max(gaps) < .05
        print(race, 'stance frames', len(gaps), 'rear hand off the shaft by at most', round(max(gaps) * 100, 1), 'cm,', round(np.mean(behind) * 100), 'cm behind the front one')
        folder = os.path.join(base, 'act/2sp_emp')
        scale = np.linalg.norm(skeleton.pose(stance, 0)[left][3, :3] - skeleton.pose(stance, 0)[right][3, :3]) / fight.SPAN
        cues = dict(hit1=13, hit2=13, hit3=11, slash=29, thrust=30)
    for name, parts in (fight.BITES if beast else fight.ACTS).items():
        points = []
        for part, (path, key) in enumerate(parts):
            if name == 'cheer':
                continue
            with open(os.path.join(folder, path), 'rb') as source:
                data = source.read()
            if not beast and name == 'hit1':
                assert list(swing_cues(data)) == [[8, 11], [6, 10], [5, 9]]
            motion = xivchar.Motions(data)[key]
            assert motion.rate == 30 and not motion.adds
            expected = []
            if name in ('draw', 'sheathe'):
                if not beast:
                    draw, sheathe = [(7, 25), (8, 24), (7, 25), (8, 24), (7, 26), (7, 26), (7, 25), (8, 24), (8, 23)][fight.PEOPLES.index(race)]
                    expected = [('weapon', draw if name == 'draw' else sheathe, 0)]
            else:
                duration = motion.length
                if part:
                    duration = 15
                elif name in ('hurt', 'back', 'left', 'right'):
                    duration = 35 if beast else 15
                elif not beast and name.startswith('hit'):
                    duration -= 10
                expected = [('ignore', 0, duration)]
            actual = list(commands(data, key))
            if actual != expected:
                raise ValueError((race, name, part, actual, expected))
            if name in cues:
                points.extend(skeleton.pose(motion, i)[joint] for i in range(int(motion.length)))
        if not points:
            continue
        # The trail follows the end that strikes. Compare with the four frames on each side.
        cue = cues[name]
        point = np.asarray(points)
        reach = point[:, 3, 2].copy()
        if not beast:
            ends = [reach + point[:, 1, 2] * scale * end for end in (1.42, -1.34)]
            print(race, name, 'furthest forward: tip %.2f m at %d, butt %.2f m at %d' % tuple(v for e in ends for v in (e.max(), e.argmax())))
            reach = ends[0]
        print(race, name, 'frames', len(points), 'cue', cue, 'forward metres', reach[cue-4:cue+5].round(2))


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for race in sys.argv[2:] or fight.PEOPLES + ['dodo']:
        measure(sys.argv[1], race)
