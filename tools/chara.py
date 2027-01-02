#!/usr/bin/env python3
"""Puts characters of FFXIV 1.23b together for the viewer: body, face, hair, clothes, joints and motions.

  chara.py GAME OUT.chr SLIM     who they are and what they wear stands in CAST below, SLIM is slim.cpp made into a program

The pack holds game data, so keep it to yourself. See write and body for what is in it.
"""
import os, re, struct, subprocess, sys

import numpy as np

import xiv1, xivchar

FOLDER = 'client/chara/pc/%s/'
WEARS = dict(body='c001', face='f001', hair='h001', top='e002', dwn='e002', glv='e002', sho='e002', met=None)


# Beards, painted noses, scars and earrings: every face has up to five of them and the game shows only what was chosen. All at once they look like hair that comes through the skin.
FEATURES = tuple('atr_fv_' + v for v in 'abcde')


def one(body, face, hair, clothes, hat=False, has=''):
    shoes = dict(e007='e005', e016='e004').get(clothes, clothes)  # These two come without.
    return dict(body=body, face='f%03d' % face, hair='h%03d' % hair, top=clothes, dwn=clothes, glv=clothes, sho=shoes, met=clothes if hat else None,
                without=dict(fac=tuple(v for v in FEATURES if v[-1] not in has), hir=('atr_kam',) if hat else ()))  # atr_kam is the hair a hat covers


# Fred's own adventurer, Johnny Carbuncle: a Lalafell of the Plainsfolk, as he stands in the recording of December 30, 2026 (0:24, 0:40 and 3:50).
# Read off the picture: which models, which of their colourings and which parts of them. The colours are by eye, and so is the face.
# without: parts by the names the game has for them. bare: what he has on where a slot of his is empty, in the same make for every slot.
# His body carries all of it, and the viewer draws what the slots say, see SLOTS. inside: parts of the first that show only while the second is empty.
FIRST = dict(body='c005', face='f001', hair='h004', top='e013', dwn='e005', glv='e013', sho='e013', met='e013', pch='e006', looks=dict(top=6),
              without=dict(hir=('atr_kam',), fac=FEATURES, met=tuple('atr_mv_' + v for v in 'abc'), top=tuple('atr_tv_' + v for v in 'abcd') + ('atr_kos',), pch=('atr_pcb',), sho=('atr_sv_a', 'atr_sv_b', 'atr_lpd')),
              dyes=dict(met=((.78, .48, .27), (.44, .31, .25)), top=((.84, .69, .57), (.70, .63, .52)), mtc001e013tc_b=((.84, .69, .57), (1, .95, .82)), mtc005e001tc_a=((.62, .58, .50), (.50, .44, .36)), mtc005e001ds_a=((.52, .46, .38), (.44, .38, .30)), glv=((.36, .23, .18), (.36, .23, .18)),
                        sho=((.64, .56, .46), (.32, .30, .29)), dwn=((.36, .32, .28), (.36, .32, .28)), pch=((.42, .42, .44), (.42, .42, .44))),
              hairs=(.68, .55, .46), eyes=(.20, .38, .36), skin=(1.22, 1.23, 1.13), blush=True,
              bare='e001', inside=(('dwn', ('atr_sne', 'atr_hiz'), 'sho'), ('bare dwn', ('atr_sne', 'atr_hiz', 'atr_mom'), 'sho')))
# The Storm Sergeant's Tabard with its plate, as Fred chose it on January 1, 2027, with the white sleeves of the Explorer's Tabard. With it go the Dated Brass
# Vambraces (Red), Steel Plate Belt and Dated Tarred Leather Thighboots of his two pictures. The grey chausses are a guess, as hardly any of them shows.
# The colours are by eye, from the pictures and the game's icons. Each cloth has two: as it is, and where the blue of its normal map marks it.
# atr_tv_a is the plate and atr_tv_b iron on the shoulders, which would hide the white. The Sergeant's own cloth, look 10, has the shadow of that iron
# painted on its sleeves. So it is look 3, made to go without.
def sergeant(body):
    steel, khaki, leather = (1.05, 1.05, 1.06), (.72, .66, .48), (.42, .13, .11)
    return dict(body=body, top='e011', glv='e011', sho='e002', dwn='e005', pch='e003', met=None, looks=dict(top=3, glv=5, sho=6),
                without=dict(fac=FEATURES, top=('atr_tv_b',), dwn=('atr_sne', 'atr_hiz')),
                dyes={'mt%se011tc_a' % body: ((1.02, .33, .24), (1.36, 1.35, 1.34)), 'mt%se011tc_b' % body: (steel, (.66, .64, .60)),
                      'mtc001e011gc_a': ((.80, .77, .52), (.56, .52, .34)), 'mtc001e011gc_b': (leather, (.36, .36, .38)), 'mtc001e002sc_a': ((.27, .26, .26), (.98, .80, .54)), 'mtc001e002sc_b': ((1.30, 1.25, 1.16), (.90, .74, .50)),
                      'top': (steel, steel), 'glv': (leather, leather), 'sho': (leather, leather), 'dwn': ((.48, .49, .52), (.42, .43, .46)), 'pch': ((.52, .55, .47), (1.25, 1.18, .95))}, sewn={'mt%se011ts_c' % body: khaki})

KRHESA = dict(sergeant('c008'), face='f001', hair='h007')  # Fred's companion, with the bob and white band he chose
# What Johnny can put on instead, piece by piece, in Gear. All of it is in his body in the file, and the viewer keeps only what he has chosen, see
# ps3/wardrobe.h. The legs of these trousers show as long as he has no boots on, as with his first ones.
SECOND = dict(sergeant('c005'), **{k: FIRST[k] for k in ('face', 'hair', 'hairs', 'eyes', 'skin')}, inside=(('dwn', ('atr_sne', 'atr_hiz'), 'sho'),))
SECOND['without'] = dict(SECOND['without'], dwn=())
JOHNNY = dict(FIRST, second=SECOND)
# What can be put on and taken off. A mesh says in six bits what has to be worn for it to show, and in six more what must not be.
# The same order as enum Slot in ps3/hero.h.
SLOTS = 'met', 'top', 'glv', 'dwn', 'sho', 'pch'
# The first one is the one who is walked around with, the others make up the crowd. c001 and c002 are Hyur of the
# Midlands, man and woman, c003 and c004 Elezen, c005 and c006 Lalafell, c007 Roegadyn, c008 Miqo'te, c009 Highlander.
CAST = (one('c001', 1, 1, 'e002'), one('c002', 1, 1, 'e004'), KRHESA, JOHNNY, one('c003', 1, 2, 'e006', has='b'),
        one('c007', 1, 1, 'e002', has='ab'), one('c002', 3, 4, 'e007', True), one('c009', 1, 2, 'e016', has='a'), one('c006', 2, 2, 'e007', True, 'e'), one('c004', 2, 3, 'e005', True),
        one('c001', 2, 3, 'e005', has='a'), one('c008', 3, 4, 'e010'), one('c007', 3, 3, 'e009', has='a'), one('c005', 3, 3, 'e004', has='e'), one('c004', 4, 6, 'e004'),
        one('c003', 3, 5, 'e007', has='b'), one('c002', 5, 6, 'e010'), one('c006', 4, 4, 'e016', has='e'), one('c009', 3, 3, 'e013', has='ab'), one('c008', 5, 7, 'e002'), one('c001', 5, 5, 'e016'))
# The game keeps its dyes in a table that is not read yet, so these are chosen here: the cloth, and the part of it that
# the blue of the normal map marks. The same for skin, which is nearly white in the pictures.
DYES = dict(top=((.33, .42, .40), (.62, .52, .38)), dwn=((.46, .38, .29), (.38, .31, .24)), glv=((.55, .42, .30), (.5, .4, .3)), sho=((.75, .6, .48), (.7, .55, .42)), met=((.46, .38, .30), (.36, .40, .38)))
OUTFITS = dict(e004=dict(top=((.50, .30, .24), (.62, .52, .38))), e005=dict(top=((.60, .52, .40), (.42, .24, .20)), dwn=((.34, .32, .34), (.3, .28, .28)), met=((.44, .26, .22), (.6, .5, .36))),
               e006=dict(top=((.38, .40, .52), (.40, .30, .22)), dwn=((.42, .36, .30), (.36, .30, .26)), met=((.40, .40, .50), (.5, .42, .32))), e007=dict(top=((.30, .30, .42), (.60, .50, .30)), met=((.28, .28, .40), (.55, .46, .3))),
               e009=dict(top=((.44, .42, .40), (.50, .34, .26)), dwn=((.40, .34, .28), (.34, .28, .24))), e010=dict(top=((.62, .58, .50), (.36, .42, .34)), dwn=((.36, .34, .30), (.30, .28, .26))),
               e013=dict(top=((.56, .46, .30), (.32, .36, .34)), dwn=((.38, .33, .30), (.5, .36, .26))), e016=dict(top=((.34, .44, .46), (.72, .68, .60)), dwn=((.50, .44, .36), (.3, .26, .24))))
SKINS = dict(c001=(.98, .86, .76), c002=(1, .89, .80), c003=(.96, .85, .77), c004=(.98, .88, .80), c005=(1, .87, .74), c006=(1, .88, .76), c007=(.86, .80, .72), c008=(1, .86, .74), c009=(.92, .77, .64))
HAIR, EYES = (.42, .27, .16), (.45, .62, .75)
# Standing, walking and running. Then what is played once: how both begin, how both end on the left and on the right foot, and
# turning round on the spot by a quarter and by a half.
MOTIONS = ('cbnm_id0', 'cbnm_01f_lp0', 'cbnm_02f_lp0', 'cbnm_01f_f_ls', 'cbnm_02f_f_ls', 'cbnm_01f_stp_ls', 'cbnm_01f_stp_rs', 'cbnm_02f_stp_ls', 'cbnm_02f_stp_rs',
           'cbnm_trn_l', 'cbnm_trn_r', 'cbnm_trn_bl', 'cbnm_trn_br')
# What a joint is for, by how its name begins: what swings by itself, and what the viewer turns. The numbers are those of enum
# Role in ps3/hero.h. A tail has every joint twice. The motions turn one, and the other, phx, waits for the physics.
ROLES = (('j_kami_', 1), ('n_sippo_phx_', 2), ('j_ex_m', 3), ('j_ex_h', 1), ('j_mimi_', 4), ('j_pch_', 5), ('j_maedare_', 6), ('j_skirt_', 6),
         ('n_root', 7), ('j_sebo_c', 8), ('j_kubi', 9), ('j_kao', 10), ('j_asi_d_l', 11), ('j_asi_d_r', 12))
BLEND, TEST, TWOSIDED = 1, 2, 4
# What can have a colour of its own in a crowd: 0 is skin, 1 hair.
PARTS = dict(fac=0, hir=1, top=2, dwn=3, glv=4, sho=5, met=4, pch=5)
# Three simpler bodies for the distance. How far they may be off in metres, how many joints may hold a corner, and which
# joints they do without: what hangs on those then hangs on the next one up. The last two have one small picture for
# everything, see atlas, and no bumps.
HANDS = 'j_hito_ j_naka_ j_oya_ j_ko_ j_kusu_ j_kou_ j_f_ j_ago j_kami_ j_ex_'.split()
ROUGH = HANDS + 'j_pch_ j_maedare_ n_h j_asi_e j_mimi_'.split()
LEVELS = (.008, 3, HANDS, False), (.016, 2, ROUGH, True), (.036, 2, ROUGH + 'j_sebo_b j_sako_'.split(), True)


def blocks(raw, width, height, kind):
    """A DXT picture as RGBA from 0 to 1."""
    n = max(1, width // 4) * max(1, height // 4)
    raw = np.frombuffer(raw, 'u1')[:n * (8 if kind == 'dxt1' else 16)].reshape(n, -1)
    c = raw[:, -8:]
    ends = c[:, :4].copy().view('<u2').astype(int)
    rgb = np.stack([(ends >> 11) / 31, (ends >> 5 & 63) / 63, (ends & 31) / 31], -1)
    a, b = rgb[:, 0], rgb[:, 1]
    four = (kind != 'dxt1') | (ends[:, 0] > ends[:, 1])
    table = np.zeros((n, 4, 4))
    table[..., 3] = 1
    table[:, 0, :3], table[:, 1, :3] = a, b
    table[:, 2, :3] = np.where(four[:, None], (2 * a + b) / 3, (a + b) / 2)
    table[:, 3, :3] = np.where(four[:, None], (a + 2 * b) / 3, 0)
    table[~four, 3, 3] = 0
    bits = c[:, 4:8].copy().view('<u4')[:, 0]
    pick = bits[:, None] >> 2 * np.arange(16) & 3
    out = table[np.arange(n)[:, None], pick]
    if kind == 'dxt5':
        lo, hi = raw[:, :1].astype(float), raw[:, 1:2].astype(float)
        i = np.arange(1, 7)
        t = np.where(lo > hi, ((7 - i) * lo + i * hi) / 7, np.where(i < 5, ((5 - i) * lo + i * hi) / 5, np.where(i == 5, 0, 255)))
        t = np.concatenate([lo, hi, t], 1) / 255
        v = sum(raw[:, 2 + k].astype('u8') << np.uint64(8 * k) for k in range(6))
        out[..., 3] = t[np.arange(n)[:, None], (v[:, None] >> (3 * np.arange(16)).astype('u8') & np.uint64(7)).astype(int)]
    elif kind == 'dxt3':
        v = raw[:, :8].copy().view('<u8')[:, 0]
        out[..., 3] = (v[:, None] >> (4 * np.arange(16)).astype('u8') & np.uint64(15)).astype(float) / 15
    w, h = max(1, width // 4), max(1, height // 4)
    return out.reshape(h, w, 4, 4, 4).swapaxes(1, 2).reshape(4 * h, 4 * w, 4)


def picture(t):
    if t.format == 'argb':
        return np.frombuffer(t.mips[0], 'u1').reshape(t.height, t.width, 4)[..., [2, 1, 0, 3]] / 255
    return blocks(t.mips[0], t.width, t.height, t.format)


def fit(a, like):
    """The picture a at the size of another one. All sizes are powers of two."""
    for axis in (0, 1):
        while a.shape[axis] < like.shape[axis]:
            a = np.repeat(a, 2, axis)
        while a.shape[axis] > like.shape[axis]:
            a = (a.take(np.arange(0, a.shape[axis], 2), axis) + a.take(np.arange(1, a.shape[axis], 2), axis)) / 2
    return a


class Character:
    """meshes: name, places, normals, colours, uv, joints (4 each), weights, indices, picture, flags, limit."""

    def __init__(self, folder, wears):
        self.folder, self.wears = folder, wears
        load = lambda p, body=wears['body']: open(os.path.join(folder, FOLDER % body, p), 'rb').read()
        models, self.meshes, self.pictures, self.bumps, self.shines = [], [], {}, {}, {}
        for kind, name in (('fac', wears['face']), ('hir', wears['hair'])):
            m = xivchar.CharacterModel(load('kao/%s/%s_mdl/0001' % (name, kind)))
            models.append((kind, m, self.borrowed(m, kind)))
        for kind in ('top', 'dwn', 'glv', 'sho', 'met', 'pch'):
            if wears.get(kind):
                m = xivchar.CharacterModel(load('equ/%s/%s_mdl/0001' % (wears[kind], kind)))
                models.append((kind, m, self.borrowed(m, kind)))
        second = Character(folder, wears['second']) if wears.get('second') else None
        self.hangs = [(kind, s) for kind, m, _ in models for s in m.skeletons if s.names]
        self.skeleton = xivchar.Skeleton(load('skl/0001')).joined([s for _, s in self.hangs] + ([s for kind, s in second.hangs if kind in SLOTS] if second else []))
        self.motions = xivchar.Motions(load('act/emp_emp/bid/base/0000'))
        bare = [] if not wears.get('bare') else [(kind, m, self.borrowed(m, kind, 0)) for kind in SLOTS if os.path.exists(os.path.join(folder, FOLDER % wears['body'], 'equ/%s/%s_mdl/0001' % (wears['bare'], kind))) and kind in ('top', 'dwn', 'glv', 'sho')
                                                  for m in [xivchar.CharacterModel(load('equ/%s/%s_mdl/0001' % (wears['bare'], kind)))]]
        slot, without = lambda *kinds: sum(1 << SLOTS.index(k) for k in kinds), wears.get('without', {})
        for kind, m, pictures, under in [v + (False,) for v in models] + [v + (True,) for v in bare]:
            left = () if under else without.get(kind, ())
            on, off = (0, slot(kind)) if under else (slot(kind) if bare and kind in SLOTS else 0, 0)
            ways = [(left, (), on, off, kind == 'hir' and bool(wears.get('met')))]
            for whose, parts, other in wears.get('inside', ()):
                if whose == ('bare ' if under else '') + kind:
                    ways = [(left + parts, (), on, off, False), (left, parts, on, off | slot(other), False)]
            if bare and kind == 'hir':  # All of it again for when the cap is off.
                ways = [ways[0][:2] + (slot('met'), 0, True), ((), (), 0, slot('met'), False)]
            for left, only, on, off, tucked in ways:
                for i, mesh in enumerate(m.meshes):
                    self.add(kind, m, i, mesh, pictures, left, only, dict(on=on, off=off, tucked=tucked))
        self.tuck()
        if second:
            self.choose(second)

    def choose(self, other):
        """Takes in what another one of the same build has on, as the second choice for these slots. first: not while the second of a slot is chosen."""
        # Both belts may have a joint of the same name in different places. So the joints go by where they stand: those of the body, the face and the
        # hair are the same here and there, and what hangs on the other clothes comes last in both.
        last = sum(len(s.names) for kind, s in other.hangs if kind in SLOTS)
        here, there = len(self.skeleton.names), len(other.skeleton.names)
        assert self.skeleton.names[:there - last] == other.skeleton.names[:there - last] and self.skeleton.names[here - last:] == other.skeleton.names[there - last:]
        takes = np.concatenate([np.arange(there - last), np.arange(here - last, here)])
        theirs = [m for m in other.meshes if m['kind'] in SLOTS]
        for m in self.meshes:
            if m['on'] and m['kind'] in {t['kind'] for t in theirs}:
                m['first'] = 1 << SLOTS.index(m['kind'])
        for m in theirs:
            bit = 1 << SLOTS.index(m['kind'])
            self.meshes.append(dict(m, joints=takes[m['joints']], picture=('second',) + m['picture'], on=bit, second=bit))
        for mine, its in ((self.pictures, other.pictures), (self.shines, other.shines), (self.bumps, other.bumps)):
            mine.update({('second',) + k: v for k, v in its.items() if any(m['picture'] == k for m in theirs)})

    def tuck(self):
        """Hair under a hat. It is as thick as without one and would come through, so whatever lies outside the hat goes back in, on the line to
        the middle of the head. What hangs out below stays as it is, and nothing is cut off: a strand that begins on the forehead shows its end."""
        hat = [m for m in self.meshes if m['kind'] == 'met']
        if not hat:
            return
        t = np.concatenate([m['places'][m['indices'].reshape(-1, 3)] for m in hat])
        low, high = t.reshape(-1, 3).min(0), t.reshape(-1, 3).max(0)
        middle = np.array([0, low[1] + (high[1] - low[1]) * .35, (low[2] + high[2]) / 2])
        n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])
        t = t[~((abs(n[:, 1]) > .7 * np.linalg.norm(n, axis=1)) & (t[..., 1].mean(1) < middle[1]))]  # A cap is closed below, inside the head.
        a, e, f = t[:, 0], t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]
        for m in self.meshes:
            if not m['tucked']:
                continue
            m['places'] = m['places'].copy()
            for i, at in enumerate(m['places']):
                way = at - middle
                far = np.linalg.norm(way)
                way = way / max(far, 1e-6)
                side = np.cross(way, f)
                with np.errstate(all='ignore'):
                    k = 1 / (side * e).sum(1)
                    u = (side * (middle - a)).sum(1) * k
                    q = np.cross(middle - a, e)
                    v, d = (q @ way) * k, (q * f).sum(1) * k
                hit = d[(u >= -.01) & (v >= -.01) & (u + v <= 1.01) & (d > .02)]
                if len(hit) and far > hit.min() - .008:
                    m['places'][i] = middle + way * (hit.min() - .008)
        # What is the same with a hat and without one is there once.
        with_, without = ([m for m in self.meshes if m['kind'] == 'hir' and m[k]] for k in ('on', 'off'))
        def triangles(m):
            corners = [c.tobytes() for c in np.concatenate([m['places'], m['uv'], m['normals']], 1)]
            return [tuple(corners[i] for i in t) for t in m['indices'].reshape(-1, 3)]
        def part(m, stays, on, off):
            used, indices = np.unique(m['indices'].reshape(-1, 3)[stays], return_inverse=True)
            return dict({k: v[used] if isinstance(v, np.ndarray) and k != 'indices' else v for k, v in m.items()}, indices=indices.reshape(-1), on=on, off=off)
        for m, w in zip(with_, without):
            a, b = triangles(m), triangles(w)
            same = set(a) & set(b)
            both, bare = np.array([t in same for t in b]), np.array([t in same for t in a])
            self.meshes = [v for v in self.meshes if v is not m and v is not w] + [part(*v) for v in ((w, both, 0, 0), (w, ~both, 0, w['off']), (m, ~bare, m['on'], 0)) if v[1].any()]

    def borrowed(self, model, kind, look=None):
        """The pictures a model asks for. Not every body has its own: c001e002t_d lies with body c001 and clothes e002."""
        found, seen = {}, set()
        for a in model.materials:
            for name, v in a.samplers.items():
                m = re.match(r'(c\d+)([efh]\d+)', v[0]) if name.startswith('_sampler') else None
                if not m or m.groups() in seen:
                    continue
                seen.add(m.groups())
                at = os.path.join(self.folder, FOLDER % m[1], 'equ' if m[2][0] == 'e' else 'kao', m[2], kind + '_tex2')
                files = sorted(os.listdir(at)) if os.path.isdir(at) else ()
                if files:  # The first one is as it was made, the others have other colours.
                    found.update(xivchar.pictures(open(os.path.join(at, files[self.wears.get('looks', {}).get(kind, 0) if look is None else look]), 'rb').read()))
        return found

    def add(self, kind, model, i, mesh, pictures, left=(), only=(), worn={}):
        box = np.array(model.boxes[i]).reshape(2, 3)
        places = xiv1.element(mesh, 0)[:, :3] / 32767 * (box[1] - box[0]) / 2 + box.mean(0)
        normals = xiv1.element(mesh, 2)[:, :3] / 127.5 - 1
        uv = np.nan_to_num(xiv1.element(mesh, 8).astype(float))
        uv[:, 1] = 1 - uv[:, 1]
        weights = xiv1.element(mesh, 14) / 255
        joints = np.array([self.skeleton.names.index(n) for n in model.joints[i]])[np.maximum(xiv1.element(mesh, 15).astype(int), 0)]  # -1 is none
        colours = xiv1.element(mesh, 3) / 255
        ups = xiv1.element(mesh, 13) / 127.5 - 1
        a = model.materials[mesh.material]
        flags = (BLEND if a.mode & 1 else 0) | (TEST if a.mode & 2 else 0) | (0 if a.mode & 0x10 else TWOSIDED)
        family = mesh.name.rsplit('_', 1)[0][-2:]
        indices = mesh.indices.astype(int)
        if left or only:  # What the game leaves out: hair under a cap, a beard he has not got, the other makes of a coat
            stays, picked = np.ones(len(indices) // 3, bool), np.zeros(len(indices) // 3, bool)
            for g in model.groups[i]:
                count, first, called = struct.unpack_from('>3I', g)
                if xiv1.text(g, called) in left:
                    stays[np.frombuffer(g, '>u2', count, first)] = False
                if xiv1.text(g, called) in only:
                    picked[np.frombuffer(g, '>u2', count, first)] = True
            if only:
                stays &= picked
            if not stays.any():
                return
            used, indices = np.unique(indices.reshape(-1, 3)[stays], return_inverse=True)
            indices = indices.reshape(-1)
            places, normals, colours, uv, ups, joints, weights = (v[used] for v in (places, normals, colours, uv, ups, joints, weights))
        whole = dict(name=mesh.name, kind=kind, part=1 if family[1] == 'h' else 0 if family[1] == 's' or family == 'fi' else PARTS[kind], small=family == 'fi', brows=False, places=places, normals=normals,
                     colours=colours, uv=uv, ups=ups, joints=joints, weights=weights, indices=indices, picture=self.paint(kind, mesh.name, a, pictures), flags=flags, limit=a.alpha, **worn)
        if kind == 'fac' and family == 'fs':
            # The whites share the face atlas. Follow the eye joints, since the patch moves from face to face.
            from PIL import Image, ImageDraw
            rgb = self.pictures[whole['picture']][..., :3]
            eye = np.array([self.skeleton.names[j].startswith('j_f_eye_') for j in joints[:, 0]])
            triangles = indices.reshape(-1, 3)
            mask = Image.new('1', rgb.shape[1::-1])
            draw = ImageDraw.Draw(mask)
            # c002 f003 shares some texels. Leave anything used by the rest of the face alone.
            for fill, group in ((1, eye[triangles].all(1)), (0, ~eye[triangles].all(1))):
                for triangle in triangles[group]:
                    points = uv[triangle]
                    for tile in np.unique(np.floor(points), axis=0):
                        draw.polygon(list(map(tuple, (points - tile) * mask.size)), fill=fill)
            whites = np.asarray(mask)
            # Retain the original warm shadows, without the character's complexion.
            original = rgb[whites] / self.wears.get('skin', SKINS[self.wears['body']])
            rgb[whites] = np.clip(.45 * original + .70 * original.mean(1, keepdims=True), 0, 1)
            if self.wears.get('blush'):
                # Follow the warmth already in the cheeks. Leave the eye whites and deep shadows alone.
                pink = np.clip((rgb[..., 0] - rgb[..., 1] - .095) / .055, 0, 1)
                pink *= np.clip((rgb[..., 0] - .55) / .20, 0, 1)
                pink[whites] = 0
                rgb *= 1 + pink[..., None] * np.array((.055, -.035, .015))
        if kind != 'fac' or family[1] != 'h':
            self.meshes.append(whole)
            return
        # The brows, and in the same mesh the tail of a Miqo'te. Those two go apart, as far away nobody needs brows.
        tail = np.isin(joints[:, 0], [j for j, n in enumerate(self.skeleton.names) if 'sippo' in n])[whole['indices'].reshape(-1, 3)[:, 0]]
        for these, brows in ((~tail, True), (tail, False)):
            if these.any():
                left = whole['indices'].reshape(-1, 3)[these].reshape(-1)
                used, indices = np.unique(left, return_inverse=True)
                self.meshes.append(dict({k: v[used] if isinstance(v, np.ndarray) and len(v) == len(places) and k != 'indices' else v for k, v in whole.items()}, indices=indices.reshape(-1), brows=brows))

    def paint(self, kind, name, a, pictures):
        """What the game mixes in its shaders, mixed once here: colour, tint and how much one sees through it."""
        family = name.rsplit('_', 1)[0][-2:]
        maps = {v[0].split('.')[0].rsplit('_', 1)[1]: v[0].split('.')[0] for k, v in a.samplers.items() if k.startswith('_sampler')}
        cloth, skin = family[1] == 'c' and (kind in DYES or kind in self.wears.get('dyes', ())), family[1] == 's'
        own = self.wears.get('dyes', {})
        dyes = own.get(name) or own.get(kind) or OUTFITS.get(self.wears.get(kind), {}).get(kind) or DYES.get(kind)
        key = maps.get('d', maps['s']), cloth, skin, name if name in own or name in self.wears.get('sewn', ()) else ''
        if key not in self.pictures:
            shine = picture(pictures[maps['s']])
            if family[1] == 'h':    # Hair and brows: grey, the colour comes from outside.
                out = np.concatenate([shine[..., :1] * np.array(self.wears.get('hairs', HAIR)) * 1.5, shine[..., 1:2]], -1)
            elif family == 'fi':
                iris = shine[..., :1] * np.array(self.wears.get('eyes', EYES)) * (1.4 * 1.26)
                out = np.concatenate([iris + .16 * shine[..., 1:2] ** 3, np.ones_like(shine[..., :1])], -1)
            else:
                out = picture(pictures[maps['d']]).copy()
                out[..., 3] = fit(shine[..., 3:], out)[..., 0]
                if cloth:
                    mark = fit(picture(pictures[maps['n']])[..., 2:3], out)
                    plain, marked = (np.array(c) for c in dyes)
                    out[..., :3] *= plain + (marked - plain) * mark
                elif skin:  # Every glove with bare fingers has a skin of its own. All as the face.
                    light, sewn = out[..., :3].reshape(-1, 3), None
                    if name in self.wears.get('sewn', ()):  # A tabard's laced panel is in the mesh of the throat. The mark says which is cloth, and the rest of its picture is grey.
                        sewn, light = out[..., :3] * np.array(self.wears['sewn'][name]), light[light[:, 0] > light[:, 2] * 1.2]
                    bright = light.sum(1)
                    tone = np.median(light[(bright > np.percentile(bright, 40)) & (bright < np.percentile(bright, 97))], 0)
                    if kind == 'fac':
                        self.tone = tone
                    out[..., :3] *= np.array(self.wears.get('skin', SKINS[self.wears['body']])) * np.clip(self.tone / np.maximum(tone, .01), .7, 1.3)
                    if sewn is not None:
                        mark = fit(picture(pictures[maps['n']])[..., 2:3], out)
                        out[..., :3] += (sewn - out[..., :3]) * mark
            self.pictures[key] = np.clip(out, 0, 1)
            # The normalized highlight washes out cheeks at close range. Keep the eyes separate.
            much = shine[..., 0] * .22 if family[1] == 'h' else shine[..., 1]
            if family == "fs":
                much = much * .28
            self.shines[key] = np.concatenate([np.repeat(np.clip(much, 0, 1)[..., None], 3, 2), np.ones_like(shine[..., :1])], 2)
            if family == 'fi':
                # Red minus blue marks the iris. Green keeps the original variation in shine.
                self.shines[key][..., 0] = 1
                self.shines[key][..., 2] = 0
            self.bumps[key] = pictures[maps['n']]
        return key

    def skinned(self, pose):
        bends = self.skeleton.bends(pose)
        for m in self.meshes:
            b = (bends[m['joints']] * m['weights'][..., None, None]).sum(1)
            p = (np.concatenate([m['places'], np.ones((len(m['places']), 1))], 1)[:, None] @ b)[:, 0, :3]
            n = (m['normals'][:, None] @ b[:, :3, :3])[:, 0]
            yield m, p, n / np.maximum(np.linalg.norm(n, axis=1), 1e-6)[:, None]


def squeezed(a, holes):
    """A picture as DXT1, or DXT5 when one can see through it. For each 4 x 4 points two colours on a line and two between."""
    h, w = a.shape[:2]
    a = np.pad(a, ((0, -h % 4), (0, -w % 4), (0, 0)), 'edge')
    b = a.reshape(a.shape[0] // 4, 4, a.shape[1] // 4, 4, 4).swapaxes(1, 2).reshape(-1, 16, 4)
    rgb, n = b[..., :3], len(b)
    middle = rgb.mean(1, keepdims=True)
    d = rgb - middle
    spread = d.swapaxes(1, 2) @ d
    axis = np.full((n, 3), .577)
    for _ in range(6):
        axis = (spread @ axis[..., None])[..., 0] + 1e-9
        axis /= np.linalg.norm(axis, axis=1, keepdims=True)
    along = (d @ axis[..., None])[..., 0]
    low, high = along.min(1, keepdims=True), along.max(1, keepdims=True)
    inset = (high - low) / 24
    ends = np.clip(middle + axis[:, None] * np.stack([high - inset, low + inset], 1), 0, 1)
    five = np.round(ends * [31, 63, 31]).astype(int)
    code = five[..., 0] << 11 | five[..., 1] << 5 | five[..., 2]
    turn = code[:, 0] < code[:, 1]
    code[turn] = code[turn, ::-1]
    five[turn] = five[turn, ::-1]
    e = five / [31, 63, 31]
    table = np.stack([e[:, 0], e[:, 1], (2 * e[:, 0] + e[:, 1]) / 3, (e[:, 0] + 2 * e[:, 1]) / 3], 1)
    pick = ((rgb[:, :, None] - table[:, None]) ** 2).sum(-1).argmin(-1)
    pick[code[:, 0] == code[:, 1]] = 0
    bits = (pick << 2 * np.arange(16)).sum(1).astype('<u4')
    colour = np.concatenate([code.astype('<u2').view('u1').reshape(n, 4), bits.view('u1').reshape(n, 4)], 1)
    if not holes:
        return colour.tobytes()
    v = np.round(b[..., 3] * 255).astype(int)
    lo, hi = v.min(1), v.max(1)
    steps = np.concatenate([hi[:, None], lo[:, None], ((7 - np.arange(1, 7)) * hi[:, None] + np.arange(1, 7) * lo[:, None]) // 7], 1)
    pick = np.abs(v[:, :, None] - steps[:, None]).argmin(-1).astype('u8')
    pick[hi == lo] = 0
    bits = (pick << (3 * np.arange(16)).astype('u8')).sum(1).astype('<u8').view('u1').reshape(n, 8)[:, :6]
    return np.concatenate([hi[:, None].astype('u1'), lo[:, None].astype('u1'), bits, colour], 1).tobytes()


def smaller(a):
    for axis in (0, 1):
        if a.shape[axis] > 1:
            a = (a.take(np.arange(0, a.shape[axis], 2), axis) + a.take(np.arange(1, a.shape[axis], 2), axis)) / 2
    return a


def atlas(c, meshes):
    """One small picture for all of these, and where each finds its own in it."""
    size, area, span, out = 256, {}, {}, np.zeros((256, 256, 4))
    for m in meshes:
        t, key = m['places'][m['indices'].reshape(-1, 3)], m['picture']
        area[key] = area.get(key, 0) + np.linalg.norm(np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]), axis=1).sum() / 2 * (4 if m['kind'] == 'fac' else 1)
        low, high = span.get(key, (np.zeros(2), np.ones(2)))
        span[key] = np.minimum(low, m['uv'].min(0)), np.maximum(high, m['uv'].max(0))
    def shelves(fine):  # As large as their share, in rows from the highest to the lowest. None when they do not fit.
        cells = []
        for key, much in area.items():
            low, high = span[key]
            h, w, _ = c.pictures[key].shape
            shape = w * (high[0] - low[0]) / (h * (high[1] - low[1]))
            side = [int(np.clip(round(np.sqrt(much * fine * v) / 8) * 8, 16, 128)) for v in (shape, 1 / shape)]
            cells.append((side[1], side[0], key))
        x = y = row = 0
        where = {}
        for h, w, key in sorted(cells, key=lambda v: (-v[0], -v[1], v[2])):
            if x + w > size:
                x, y, row = 0, y + row, 0
            if y + h > size:
                return None
            where[key] = x, y, w, h
            x, row = x + w, max(row, h)
        return where
    where = next(w for w in map(shelves, 60000 * .93 ** np.arange(120)) if w)
    for key, (x, y, w, h) in where.items():
        (low, high), a, n = span[key], c.pictures[key], 8  # So many samples each way for every point. What one can see through counts less.
        u = low[0] + (high[0] - low[0]) * (np.arange(w * n) + .5) / (w * n)
        v = low[1] + (high[1] - low[1]) * (np.arange(h * n) + .5) / (h * n)
        q = a[(v % 1 * a.shape[0]).astype(int)][:, (u % 1 * a.shape[1]).astype(int)].reshape(h, n, w, n, 4)
        alpha = q[..., 3:].sum((1, 3))
        out[y:y + h, x:x + w] = np.concatenate([(q[..., :3] * (q[..., 3:] + 1e-3)).sum((1, 3)) / (alpha + 1e-3 * n * n), alpha / (n * n)], -1)
    def place(m):
        (low, high), (x, y, w, h) = span[m['picture']], where[m['picture']]
        return (np.array([x, y]) + .75 + (m['uv'] - low) / (high - low) * (np.array([w, h]) - 1.5)) / size
    return out, place


def apart(places, normals):
    """Thin cloth and strands of hair have a front and a back in the same place, which would fold into each other when made
    simpler. So the two are held apart meanwhile."""
    of, out = {}, places.copy()
    for i, p in enumerate(np.round(places, 4)):
        of.setdefault(tuple(p), []).append(i)
    for g in of.values():
        for i, facing in zip(g, (normals[g] @ normals[g].T).min(1)):
            if facing < -.3:
                out[i] += normals[i] * .004
    return out


def dressed(c):
    """The meshes that show while he wears everything. The bodies for the distance are made of these."""
    return [m for m in c.meshes if not m.get('off') and not m.get('second')]


def covered(c, m):
    """Which corners of the skin of the head have hair or a hat over them, at most 6 cm away. Not the ears: fur grows on some of them."""
    hidden = np.zeros(len(m['places']), bool)
    way = m['normals'] / np.maximum(np.linalg.norm(m['normals'], axis=1, keepdims=True), 1e-6)
    for over in dressed(c):
        if over['kind'] not in ('hir', 'met'):
            continue
        t, clear = over['indices'].reshape(-1, 3), c.pictures[over['picture']][..., 3]
        clear = clear.reshape(clear.shape[0] // 8, 8, -1, 8).mean((1, 3))  # Cropped hair is all dots.
        a, b, d = (over['places'][t[:, i]] for i in range(3))
        for i, (at, up) in enumerate(zip(m['places'], way)):
            side = np.cross(up, d - a)
            with np.errstate(all='ignore'):
                k = 1 / (side * (b - a)).sum(1)
                u = (side * (at - a)).sum(1) * k
                q = np.cross(at - a, b - a)
                v, far = (q @ up) * k, (q * (d - a)).sum(1) * k
                hit = np.nonzero((u >= 0) & (v >= 0) & (u + v <= 1) & (far > -.004) & (far < .06))[0]
            if len(hit):
                uv = over['uv'][t[hit]]
                uv = (uv[:, 0] + (uv[:, 1] - uv[:, 0]) * u[hit, None] + (uv[:, 2] - uv[:, 0]) * v[hit, None]) % 1
                hidden[i] |= (clear[(uv[:, 1] * clear.shape[0]).astype(int) % clear.shape[0], (uv[:, 0] * clear.shape[1]).astype(int) % clear.shape[1]] > .3).any()
    ears = [j for j, n in enumerate(c.skeleton.names) if 'mim' in n]
    return hidden & ~(np.isin(m['joints'], ears) & (m['weights'] > 0)).any(1)


def simpler(c, slim):
    """The three bodies for the distance, as lists of meshes."""
    s = c.skeleton
    meshes = dressed(c)
    solid = [m for m in meshes if not m['brows']]
    small, place = atlas(c, solid)
    c.pictures['atlas'] = small
    under = {id(m): covered(c, m) for m in meshes if m.get('kind') == 'fac' and 'fs_' in m['name']}
    for may, holds, without, one in LEVELS:
        def carried(j):
            while any(s.names[j].startswith(w) for w in without):
                j = s.parents[j]
            return j
        takes = np.array([carried(j) for j in range(len(s.names))])
        level = []
        for part in sorted(set(PARTS.values())) if one else range(len(meshes)):
            of = [m for m in solid if m['part'] == part] if one else [meshes[part]]
            if not of:
                continue
            got, starts = {}, np.cumsum([0] + [len(m['places']) for m in of])
            for k in ('places', 'normals', 'colours', 'ups', 'joints', 'weights'):
                got[k] = np.concatenate([m[k] for m in of])
            # Simpler skin and simpler hair do not lie on each other as they did, and the scalp came through. So it lies deeper where nobody sees it.
            got['places'] = got['places'] - np.concatenate([(m['normals'] * under[id(m)][:, None] if id(m) in under else np.zeros_like(m['places'])) for m in of]) * min(may * 2, .03)
            got['uv'] = np.concatenate([place(m) if one else m['uv'] for m in of])
            indices = np.concatenate([m['indices'] + n for m, n in zip(of, starts)])
            # Pruning drops whole groups of a dodo's feathers. They form the breast itself.
            if any(m.get('feathers') for m in of) or (of[0]['small'] and not one):
                left = indices
            else:
                told = struct.pack('=2If', len(got['places']), len(indices), may * {0: .5, 1: .7}.get(of[0]['part'], 1)) + np.concatenate([apart(got['places'], got['normals']), got['normals'], got['uv']], 1).astype('=f4').tobytes() + indices.astype('=u4').tobytes()
                left = np.frombuffer(subprocess.run([slim], input=told, stdout=subprocess.PIPE, check=True).stdout[8:], '=u4').astype(int)
            if not len(left):
                continue
            used, first, indices = np.unique(left, return_index=True, return_inverse=True)
            order = np.argsort(first)  # Corners in the order of their first use.
            used, indices = used[order], np.argsort(order)[indices.reshape(-1)]
            got = {k: v[used] for k, v in got.items()}
            # Fewer joints for every corner, the heaviest.
            joints, weights = takes[got['joints']], got['weights'].copy()
            for i in range(4):
                for j in range(i):
                    same = joints[:, i] == joints[:, j]
                    weights[same, j] += weights[same, i]
                    weights[same, i] = 0
            order = np.argsort(-weights, axis=1, kind='stable')
            weights, joints = np.take_along_axis(weights, order, 1), np.take_along_axis(joints, order, 1)
            weights[:, holds:] = 0
            got['joints'], got['weights'] = joints, weights / weights.sum(1, keepdims=True)
            got['colours'] = got['colours'].copy()
            hair = of[0]['part'] == 1
            got.update(indices=indices, part=of[0]['part'], picture='atlas' if one else of[0]['picture'], flags=(TEST | TWOSIDED if hair else 0) if one else of[0]['flags'], limit=.4 if one and hair else of[0]['limit'])
            level.append(got)
        yield level


def write(cast, path, slim):
    """Every number is big-endian.

      header   128 bytes  'XCHP', how many characters there are, where the pixels of all of them begin and how many bytes they are
      entry     16 bytes  for every character: where it begins, how many bytes it is without its pixels, how tall and how wide it is in metres (f32)
      characters, see body
      pixels              every picture once, though several may wear the same
    """
    bodies, pixels, known, entries = [], bytearray(), {}, []
    cast = list(cast)
    for c in cast:
        bodies.append(body(c, slim, pixels, known))
        stand = np.concatenate([p for _, p, _ in c.skinned(c.skeleton.pose(c.motions[MOTIONS[0]], 0))])
        entries.append((stand[:, 1].max(), 2 * np.percentile(abs(stand[:, 0]), 97)))
        print('%s %.2f m: %s' % (c.wears['body'], entries[-1][0], bodies[-1][1]), flush=True)
    at, table = 128 + 16 * len(cast), []
    for (data, _), (tall, wide) in zip(bodies, entries):
        at += -at % 128
        table.append(struct.pack('>2I2f', at, len(data), tall, wide))
        at += len(data)
    at += -at % 128
    with open(path, 'wb') as f:
        f.write(struct.pack('>4s3I', b'XCHP', len(cast), at, len(pixels)).ljust(128, b'\0') + b''.join(table))
        for data, _ in bodies:
            f.write(bytes(-f.tell() % 128) + data)
        f.write(bytes(-f.tell() % 128) + pixels)
        size = f.tell()
    print('%s: %d characters, %.1f MB, of it %.1f MB of pictures' % (os.path.basename(path), len(cast), size / 1048576, len(pixels) / 1048576))


def body(c, slim, pixels, known, names=MOTIONS):
    """One character. Offsets count from its own beginning, those of the pixels from where the pixels of all begin.

      header   128 bytes  'XCH4', counts: joints, textures, meshes, corners, indices, motions, bodies; offsets of the blocks below, whole size,
                          and how many corners of the full body show at most, whatever he puts on. 0 if he has nothing to choose
      joint     48 bytes  parent (s32), moved (3 f32), turn (4 f32), scale (3 f32), what it is for, see ROLES
      back      48 bytes  for every joint 3 columns of 4: takes a corner from where it was made to the joint
      texture   16 bytes  as in a map; always three together: colour, bumps, shine. The last one stands alone, for the bodies without bumps
      mesh      16 bytes  flags (4 bits, then 6 for the SLOTS that have to be worn and 6 for those that must not be), alpha limit x 255, texture, which part of the character it is, see PARTS (4 bits, then 6 for
                          the SLOTS whose second choice it belongs to and 6 for those whose first one) (u16 each), first index, indices
      corner    28 bytes  place (3 f32), normal (4 x s8), joints (4 x u8), weights (4 x u8, sum 255),
                          the way up the picture (3 x s8) and on which side its width lies (s8)
      look      12 bytes  for every corner: colour (4 x u8), texture place (4 x half)
      index      2 bytes  counted from the first corner of the body
      motion    32 bytes  name (24), offset, size; what is there is the game's own motion file (SEDBmtb)
      body      32 bytes  the full one and the simpler ones: first mesh, meshes, first corner, corners, how far it is off in metres (f32),
                          1 if it has bumps, spare
    """
    s, seen, textures = c.skeleton, {}, []
    meshes, corners, looks, indices, count, bodies, told = [], [], [], bytearray(), 0, [], []
    def pictures(key):
        if key in seen:
            return seen[key]
        seen[key] = len(textures)
        bump = c.bumps.get(key)
        for a, first in ((c.pictures[key], None),) + (((picture(bump), bump.mips[0] if bump.format == 'dxt1' else None), (c.shines[key], None)) if bump else ()):
            holes, mips, q, made = a[..., 3].min() < .99, 0, a, bytearray()
            while True:  # The game's own blocks where they can stay as they are.
                made += first if first and not mips else squeezed(q, holes and not first)
                mips += 1
                if max(q.shape[:2]) <= (4 if bump else 32):  # What lies side by side must not run together.
                    break
                q = smaller(q)
            made = bytes(made)
            if made not in known:
                known[made] = len(pixels)
                pixels.extend(made + bytes(-len(made) % 128))
            textures.append(struct.pack('>BBHHHII', 5 if holes and not first else 1, mips, a.shape[1], a.shape[0], 0, known[made], len(made)))
        return seen[key]
    full = sorted(c.meshes, key=lambda m: m['flags'] & BLEND)
    levels = [(0, True, full)] + [(l[0], not l[3], sorted(b, key=lambda m: m['flags'] & BLEND)) for l, b in zip(LEVELS, simpler(c, slim))]
    for m in full:
        pictures(m['picture'])
    for off, bumps, body in levels:
        begin, start, triangles = count, len(meshes), len(indices)
        for m in body:
            flags = m['flags'] if c.pictures[m['picture']][..., 3].min() < .99 or m['flags'] & BLEND else m['flags'] & ~TEST
            n, v = len(m['places']), np.zeros((len(m['places']), 28), 'u1')
            weights = np.round(m['weights'] * 255).astype(int)
            order = np.argsort(-weights, axis=1, kind='stable')
            weights, joints = np.take_along_axis(weights, order, 1), np.take_along_axis(m['joints'], order, 1)
            weights[:, 0] += 255 - weights.sum(1)
            v[:, :12] = m['places'].astype('>f4').view('u1').reshape(n, 12)
            v[:, 12:15] = np.round(m['normals'] * 127).astype('i1').view('u1')
            v[:, 16:20], v[:, 20:24] = np.where(weights, joints, 0), weights
            v[:, 24:28] = np.round(np.clip(m['ups'], -1, 1) * 127).astype('i1').view('u1')
            k = np.zeros((n, 12), 'u1')
            k[:, :4] = np.round(m['colours'] * 255)
            k[:, 4:12] = np.concatenate([m['uv'], m['uv']], 1).astype('>f2').view('u1').reshape(n, 8)
            meshes.append(struct.pack('>4H2I', flags | m.get('on', 0) << 4 | m.get('off', 0) << 10, round(m['limit'] * 255), pictures(m['picture']), m['part'] | m.get('second', 0) << 4 | m.get('first', 0) << 10, len(indices) // 2, len(m['indices'])))
            corners.append(v.tobytes()), looks.append(k.tobytes())
            indices += (m['indices'] + count - begin).astype('>u2').tobytes()
            count += n
        bodies.append(struct.pack('>4IfI', start, len(meshes) - start, begin, count - begin, off, bumps).ljust(32, b'\0'))
        told.append('%d/%d/%d' % (count - begin, (len(indices) - triangles) // 6, len(np.unique(np.concatenate([m['joints'][m['weights'] > 0] for m in body])))))
    shows = lambda m, worn, c: not (m['on'] & ~worn or m['off'] & worn or m.get('second', 0) & ~c or m.get('first', 0) & c)
    ways = range(1 << len(SLOTS)) if any(m.get('second') for m in full) else ()
    most = max((sum(len(m['places']) for m in full if shows(m, worn, c)) for worn in ways for c in ways), default=0)
    if count > 65535 or len(s.names) > 255:
        raise xiv1.FormatError('too much for one character')
    joints = b''.join(struct.pack('>i3f4f3fI', p, *s.moved[i], *s.turn[i], *s.scale[i], next((r for n, r in ROLES if s.names[i].startswith(n)), 0)) for i, p in enumerate(s.parents))
    back = np.linalg.inv(s.rest)[:, :, :3].swapaxes(1, 2).astype('>f4').tobytes()
    motions, clips = [], bytearray()
    for name in names:
        at = dict.__getitem__(c.motions, name)
        end = min([o for o in ends(c.motions.data) if o > at], default=len(c.motions.data))
        motions.append(struct.pack('>24sII', name.encode(), len(clips), end - at))
        clips += c.motions.data[at:end]
        clips += bytes(-len(clips) % 16)
    blocks = [joints, back, b''.join(textures), b''.join(meshes), b''.join(corners), b''.join(looks), bytes(indices), b''.join(motions), bytes(clips), b''.join(bodies)]
    at, offsets = 128, []
    for b in blocks:
        at += -at % 128
        offsets.append(at)
        at += len(b)
    head = struct.pack('>4s7I', b'XCH4', len(s.names), len(textures), len(meshes), count, len(indices) // 2, len(motions), len(bodies)) + struct.pack('>12I', *offsets, at, most)
    out = bytearray(head.ljust(128, b'\0'))
    for o, b in zip(offsets, blocks):
        out += bytes(o - len(out)) + b
    return bytes(out), '%d joints, %d meshes, %d pictures, bodies of corners/triangles/joints %s' % (len(s.names), len(meshes), len(textures), ' '.join(told))


def ends(data):
    base = xiv1.Section(data).at + 0x40 + 16 * struct.unpack_from('<I', data, 0x30)[0]
    return [base + struct.unpack_from('<I', data, 0x44 + 16 * i)[0] for i in range(struct.unpack_from('<I', data, 0x30)[0])]


if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    write((Character(sys.argv[1], w) for w in CAST), sys.argv[2], sys.argv[3])
