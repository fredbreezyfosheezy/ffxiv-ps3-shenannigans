#!/usr/bin/env python3
"""What a fight needs: beasts, a spear, and how each people of Eorzea moves with it.

  fight.py GAME OUT.chr SLIM     SLIM is slim.cpp made into a program

The pack holds game data, so keep it to yourself. It is a file of characters like that of chara.py, with THINGS below in
it, and behind them the motions for him, see write.
"""
import os, struct, sys

import numpy as np

import chara, xiv1, xivchar

MONSTER, WEAPON = 'client/chara/mon/%s/', 'client/chara/wep/%s/'
# The folder, its clothes, and which one of their pictures. All three dodos are one model. Keep Johnny's Bone Harpoon at 3. The hunts follow it in Battle::kind order.
THINGS = (('mon', 'm032', 'e001', 0), ('mon', 'm032', 'e001', 1), ('mon', 'm032', 'e001', 2), ('wep', 'w161', 'e001', 0),
          ('mon', 'm002', 'e001', 0), ('mon', 'm511', 'e001', 0), ('mon', 'm020', 'e001', 0))
# With the weapon in the hand he stands, starts, runs, stops and turns in another way. The names on the left are those of MOTIONS in chara.py,
# in whose place these come. On the right the file of motions and the name in it.
# Target-relative loops. Only the forward start and stop have standalone clips in this set.
STANCE = dict(cbnm_id0=('bid/base/0000', 'cbbm_id0'), cbnm_01f_lp0=('bid/base/0000', 'cbbm_03f_lp0'), cbnm_02f_lp0=('bid/base/0000', 'cbbm_03f_lp0'), cbnm_02f_f_ls=('bid/base/0000', 'cbbm_03f_f_ls'),
              cbnm_02f_stp_ls=('bid/base/0000', 'cbbm_03f_stp_ls'), cbnm_02f_stp_rs=('bid/base/0000', 'cbbm_03f_stp_ls'), cbnm_trn_l=('bid/base/0000', 'cbbm_trn_l'), cbnm_trn_r=('bid/base/0000', 'cbbm_trn_r'))
for direction in "lrb":
    name = "cbbm_03" + direction + "_lp0"
    STANCE[name] = ("bid/base/0000", name)
# What is done once, by the names in enum Act of hero.h. The second one follows on the first.
ACTS = dict(draw=(('bid/base/0000', 'cbbm_activ'),), sheathe=(('bid/base/0000', 'cbbm_deact'),), hit1=(('atk/base/0001', 'cbbm_atk1'),), hit2=(('atk/base/0001', 'cbbm_atk2'),), hit3=(('atk/base/0001', 'cbbm_atk3'),),
            slash=(('wsc/base/0001', 'cbbm_ws_z_1'), ('wsc/base/0001', 'cbbm_ws_z_2')), thrust=(('wsc/base/0002', 'cbbm_ws_t_1'), ('wsc/base/0002', 'cbbm_ws_t_2')), able=(('bid/base/0001', 'cbbm_abl_1'),),
            hurt=(('bid/base/0001', 'cbbm_dmgm_f'),), back=(('bid/base/0001', 'cbbm_dmgm_b'),), left=(('bid/base/0001', 'cbbm_dmgm_l'),), right=(('bid/base/0001', 'cbbm_dmgm_r'),), fall=(('bid/base/0001', 'cbbm_ded'),), cheer=(('em1/base/2001', 'cbbm_em_victory'),))
BEAST = dict(cbnm_id0=('bid/base/0000', 'cbbm_id0'), cbnm_01f_lp0=('bid/base/0000', 'cbbm_01f_lp0'), cbnm_02f_lp0=('bid/base/0000', 'cbbm_02f_lp0'))
BITES = dict(draw=(('bid/base/0000', 'cbbm_activ'),), sheathe=(('bid/base/0000', 'cbbm_deact'),), hit1=(('btl/base/0001', 'cbbm_atk_a_1'), ('btl/base/0001', 'cbbm_atk_a_2')), hit2=(('btl/base/0001', 'cbbm_atk_b_1'), ('btl/base/0001', 'cbbm_atk_b_2')),
             slash=(('wss/base/0002', 'cbbm_sp_a01'),), thrust=(('wss/base/0005', 'cbbm_sp_a02'),), able=(('wss/base/0008', 'cbbm_sp_b01'),), hurt=(('bid/base/0000', 'cbbm_dmgm_f'),), back=(('bid/base/0000', 'cbbm_dmgm_b'),), left=(('bid/base/0000', 'cbbm_dmgm_l'),), right=(('bid/base/0000', 'cbbm_dmgm_r'),), fall=(('bid/base/0000', 'cbbm_ded'),))
# Feathers his harpoon has not got in the recording.
WITHOUT = dict(w161=('atr_tv_a', 'atr_tv_b', 'atr_tv_c'))
# A spear is as long as it is made for c001. For the others it goes by how far apart the hands are on it. On a Lalafell that is 0.55, and the recording says 0.51 to 0.59.
SPAN = .652
PEOPLES = ['c00%d' % i for i in range(1, 10)]


def motion(files, folder, file, name):
    """The game's own motion file, cut out of the one it lies in"""
    if file not in files:
        files[file] = xivchar.Motions(open(os.path.join(folder, file), 'rb').read())
    m = files[file]
    at = dict.__getitem__(m, name)
    return m.data[at:min([o for o in chara.ends(m.data) if o > at], default=len(m.data))]


def listed(files, folder, stance, acts):
    """'=' and the name of a motion for what it takes the place of, '!' and the name of an act, with '+' for what follows on it"""
    for name, (file, which) in stance.items():
        yield '=' + name, motion(files, folder, file, which)
    for name, parts in acts.items():
        for part, more in zip(parts, ('', '+')):
            if os.path.exists(os.path.join(folder, part[0])):  # Not every people has a cheer.
                yield '!' + name + more, motion(files, folder, *part)


class Thing(chara.Character):
    """A beast or a weapon: one model, and pictures that need no mixing of colours."""

    def __init__(self, game, kind, folder, clothes, look):
        self.kind, self.wears = kind, dict(body=folder, without=dict(top=WITHOUT.get(folder, ())))
        self.meshes, self.pictures, self.bumps, self.shines = [], {}, {}, {}
        base = os.path.join(game, (MONSTER if kind == 'mon' else WEAPON) % folder)
        load = lambda p: open(os.path.join(base, p), 'rb').read()
        model, pictures = xivchar.CharacterModel(load('equ/%s/top_mdl/0001' % clothes)), {}
        pictures = xivchar.pictures(load('equ/%s/top_tex2/%04d' % (clothes, look)))
        self.skeleton = xivchar.Skeleton(load('skl/0001'))
        self.motions, self.more = None, []
        if kind == 'mon':
            files = {}
            self.motions = xivchar.Motions(load('act/emp_emp/bid/base/0000'))
            # Some beasts have only one set of travelling loops, even when calm.
            for name in chara.MOTIONS[1:3]:
                if name not in self.motions:
                    self.motions[name] = dict.__getitem__(self.motions, BEAST[name][1])
            # Slash and thrust hold each beast's own specials. The buzzard drops, then lands.
            attacks = BITES if folder == 'm032' else {k: v for k, v in BITES.items() if k not in ('slash', 'thrust', 'able')}
            if folder == 'm002':
                attacks['slash'] = (('wss/base/0003', 'cbbm_sp_b01'),)
                attacks['thrust'] = (('wss/base/0002', 'cbbm_sp_a01_1'), ('wss/base/0002', 'cbbm_sp_a01_2'))
            if folder in ('m511', 'm020'):
                attacks['slash'] = (('wss/base/0003' if folder == 'm511' else 'wss/base/0002', 'cbbm_sp_a01'),)
            if folder == 'm020':
                attacks['fall'] = (('bid/base/0000', 'cbbm_ft_ded_1'), ('bid/base/0000', 'cbbm_ft_ded_3'))
            self.more = list(listed(files, os.path.join(base, 'act/emp_emp'), BEAST, attacks))
        for i, mesh in enumerate(model.meshes):
            self.add('top', model, i, mesh, pictures)
        for m in self.meshes:
            m['part'] = 1 if m['feathers'] else 2

    def add(self, kind, model, i, mesh, pictures):
        super().add(kind, model, i, mesh, pictures)
        self.meshes[-1]['feathers'] = mesh.name.endswith('_b') and self.kind == 'mon'

    def paint(self, kind, name, a, pictures):
        maps = {v[0].split('.')[0].rsplit('_', 1)[1]: v[0].split('.')[0] for k, v in a.samplers.items() if k.startswith('_sampler')}
        key = maps['d']
        if key not in self.pictures:
            out, shine = chara.picture(pictures[maps['d']]).copy(), chara.picture(pictures[maps['s']])
            # What one can see through stands in the red of a beast's shine, and in the last part of a weapon's.
            out[..., 3] = chara.fit(shine[..., :1] if self.kind == 'mon' and ('hir' in key or self.wears['body'] == 'm020') else shine[..., 3:] if self.kind == 'wep' else np.ones_like(shine[..., 3:]), out)[..., 0]
            self.pictures[key] = np.clip(out, 0, 1)
            much = np.clip(shine[..., 1] * (1.6 if self.kind == 'mon' else .8), 0, 1)
            self.shines[key] = np.concatenate([np.repeat(much[..., None], 3, 2), np.ones_like(shine[..., :1])], 2)
            bump = pictures[maps['n']]
            # These three travel in memory even in Limsa. Keep their gloss and normals at diffuse resolution.
            if self.kind == 'mon' and self.wears['body'] != 'm032':
                self.shines[key] = chara.fit(self.shines[key], out)
                if bump.width > out.shape[1]:
                    normal = chara.fit(chara.picture(bump), out)
                    bump = xiv1.Texture('dxt1', out.shape[1], out.shape[0], [chara.squeezed(normal, False)], False)
            self.bumps[key] = bump
        return key

    def stand(self):
        if self.motions:
            return super().skinned(self.skeleton.pose(self.motions[chara.MOTIONS[0]], 0))
        return ((m, m['places'], m['normals']) for m in self.meshes)


def carried(folder, files):
    """Where the spear hangs on the back, as j_sebo_c has it: slantwise, the blade over the right shoulder. The game's own joints
    for that hold it in a way that was not understood, so this follows a recording of the game."""
    s = xivchar.Skeleton(open(os.path.join(folder, 'skl/0001'), 'rb').read())
    motion(files, os.path.join(folder, 'act/2sp_emp'), 'bid/base/0000', 'cbnm_id0')
    pose = s.pose(files['bid/base/0000']['cbnm_id0'], 0)
    joint = s.names.index
    middle = (pose[joint('j_buki_sebo_r')][3, :3] + pose[joint('j_buki_sebo_l')][3, :3]) / 2
    back = np.eye(4)
    up = np.array([-.70, .71, -.07])
    up /= np.linalg.norm(up)
    out = np.array([0, up[2], up[1]]) * -1  # Away from the back
    side = np.cross(up, out)
    side /= np.linalg.norm(side)
    back[0, :3], back[1, :3], back[2, :3] = side, up, np.cross(side, up)
    back[3, :3] = 0, middle[1] - .03 * pose[joint('j_kao')][3, 1], middle[2] - .028 * pose[joint('j_kao')][3, 1]
    return s, joint('n_buki_r'), joint('j_sebo_c'), joint('j_sebo_a'), back @ np.linalg.inv(pose[joint('j_sebo_c')]), pose


def write(game, path, slim):
    """Every number is big-endian. First everything as chara.py has it, with THINGS as the characters. Then

      people   128 bytes  for each of PEOPLES: where its motions begin and how many bytes they are, how many, the joint of the hand behind,
                          that of the back, from which one on the body belongs to the arms, how long a spear is for them (f32), the joint that carries the spear, n_buki_l (zero if absent),
                          3 rows of 4: how it hangs on the back, seen from that joint; spare
      cast       1 byte   for each one in CAST of chara.py: which one of PEOPLES
      motion    32 bytes  name (24), offset from where its people's begin, size, and then the motions themselves

    The head says at 16 where `people` begins and at 20 where `cast` does, and how many there are at 24.
    """
    things = [Thing(game, *t) for t in THINGS]
    bodies, pixels, known, entries = [], bytearray(), {}, []
    for c in things:
        data, told = chara.body(c, slim, pixels, known, chara.MOTIONS[:3] if c.motions else ())
        if c.more:
            data = more(data, c.more)
        bodies.append(data)
        stand = np.concatenate([p for _, p, _ in c.stand()])
        entries.append((stand[:, 1].max(), 2 * np.percentile(abs(stand[:, 0]), 97)))
        print('%s %.2f m: %s, %d KB' % (c.wears['body'], entries[-1][0], told, len(data) // 1024), flush=True)
    people, arms = [], []
    for c in PEOPLES:
        folder, files = os.path.join(game, chara.FOLDER % c), {}
        s, hand, back, arm, hung, pose = carried(folder, files)
        all_, at, table, seen = bytearray(), 0, [], {}
        for name, data in listed(files, os.path.join(folder, 'act/2sp_emp'), STANCE, ACTS):
            if data not in seen:
                seen[data] = len(all_)
                all_ += data + bytes(-len(data) % 16)
            table.append((name, seen[data], len(data)))
        head = 32 * len(table)
        arms.append(b''.join(struct.pack('>24sII', n.encode(), head + o, z) for n, o, z in table) + bytes(all_))
        tall = pose[s.names.index('j_kao')][3, 1] * 1.13
        ready = s.pose(files['bid/base/0000']['cbbm_id0'], 0)
        apart = np.linalg.norm(ready[s.names.index('n_buki_l')][3, :3] - ready[hand][3, :3])
        people.append((len(arms[-1]), len(table), hand, back, arm, s.names.index("n_buki_l"), apart / SPAN, hung[:, :3].T))
        print('%s: %d motions, %d KB, %.2f m tall' % (c, len(table), len(arms[-1]) // 1024, tall), flush=True)
    at, table = 128 + 16 * len(things), []
    for data, (tall, wide) in zip(bodies, entries):
        at += -at % 128
        table.append(struct.pack('>2I2f', at, len(data), tall, wide))
        at += len(data)
    at += -at % 128
    pixels += bytes(-len(pixels) % 128)
    whom = at + len(pixels)
    who = whom + 128 * len(people)
    first = who + len(chara.CAST)
    first += -first % 128
    out = bytearray(struct.pack('>4s6I', b'XCHP', len(things), at, len(pixels), whom, who, len(chara.CAST)).ljust(128, b'\0') + b''.join(table))
    for data in bodies:
        out += bytes(-len(out) % 128) + data
    out += bytes(-len(out) % 128) + pixels
    for size, count, hand, back, arm, left, large, hung in people:
        out += struct.pack('>6IfI12f', first, size, count, hand, back, arm, large, left, *hung.flatten()).ljust(128, b'\0')
        first += size + -size % 128
    out += bytes(PEOPLES.index(w['body']) for w in chara.CAST)
    for data in arms:
        out += bytes(-len(out) % 128) + data
    open(path, 'wb').write(out)
    print('%s: %.1f MB, of it %.1f MB of pictures' % (os.path.basename(path), len(out) / 1048576, len(pixels) / 1048576))


def more(data, motions):
    """A character with these motions, too. The blocks of motions are the eighth and ninth, and come anew at the end."""
    head = list(struct.unpack_from('>18I', data, 4))  # 7 counts, 11 places
    count, table_at, clips_at, bodies_at, size = head[5], head[7 + 7], head[7 + 8], head[7 + 9], head[7 + 10]
    table, clips = bytearray(data[table_at:table_at + 32 * count]), bytearray(data[clips_at:bodies_at])
    for name, d in motions:
        clips += bytes(-len(clips) % 16)
        table += struct.pack('>24sII', name.encode(), len(clips), len(d))
        clips += d
    bodies = data[bodies_at:size]
    out = bytearray(data[:table_at])
    places = []
    for b in (table, clips, bodies):
        out += bytes(-len(out) % 128)
        places.append(len(out))
        out += b
    head[5] = len(table) // 32
    head[14:18] = *places, len(out)
    struct.pack_into('>18I', out, 4, *head)
    return bytes(out)


if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    write(*sys.argv[1:])
