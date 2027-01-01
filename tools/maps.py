#!/usr/bin/env python3
"""Prepares maps for the viewers: a pack for the PS3 in work/, with simpler versions of the models for the distance (far.cpp),
what one bumps into and where one can walk (walls.cpp), what the lamps light (lamps.py), what can be seen from where (seen.cpp,
which takes some minutes a map), a parchment map and the interface (ui.py), the characters (chara.py) and the sky (sky.py). And one as
it comes out of the game as a script for the page in mac/maps/.

  maps.py GAME [KEY ...] [--page]     all of MAPS below without a KEY; --page makes the page's maps again too

Needs Python 3 with numpy and Pillow, and a C and C++ compiler for spots.c, far.cpp, ground.cpp,
walls.cpp, lamps.cpp, slim.cpp and seen.cpp.
"""
import base64, glob, json, os, subprocess, sys, tempfile

import numpy as np

import chara, fight, lamps, pack, sky, ui, xiv1

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
# File or files, what it is, where to begin (x and z; or several places as x, y, z and degrees from +z, that are places to go to as well), the colour of the sky, how fine the ground is, the light (see LIGHT in
# pack.py), how many people walk around, and under which sky it is: 0 for none, or which one of SKIES. The names of the towns and fields
# come from where the server's people and monsters stand. Limsa Lominsa is two layouts, the city and its insides, which fit together
# as they are. There x is 448 more and z 192 less than on the server: 200 of its people have a floor under their feet that way.
SKIES = (None, ('sky.sky', 'thanalan'), ('sea.sky', 'noscea'))
MAPS = {
    'mine': ('61/5A/00/0A.DAT', 'Thanalan mine', (-190.7, 155.5), (12, 14, 20), .5,
             ((.25, .93, .28), (.52, .43, .32), (.78, .66, .54), (.24, .25, .28), 1), 6, 0),
    'uldah': ('61/5A/00/01.DAT', "Ul'dah", (58.5, -140.6), (142, 180, 214), .4,
              ((.45, .66, -.60), (1.60, 1.40, 1.06), (.62, .54, .46), (.48, .56, .74), .85), 40, 1),
    # The widest view can land on an isolated ledge. Start on the connected floor instead.
    'central-thanalan': ('61/5A/00/04.DAT', 'Central Thanalan', [(4.1, 232.11, -780.2, 0)], (142, 180, 214), .75, pack.LIGHT, 12, 1),
    'limsa': (('29/D9/00/01.DAT', '29/D9/00/02.DAT'), 'Limsa Lominsa', [(-352, 8, 46, 90), (-48, 40, 123.5, 0), (5, 40, 3, 90), (-329, 12, 8, 0), (-168, 4.6, 155, 0), (-50, 42.8, 221, 0), (-60, 42.3, -150, 0), (-157, 42, -239, 45), (-295, 16.4, 195, 0), (-245, 16.2, 45.8, 90), (-10, 92, -17, 0)], (142, 180, 214), .4,
              ((.45, .66, -.60), (1.50, 1.40, 1.20), (.58, .56, .52), (.48, .56, .74), .85), 40, 2),
    'lower-la-noscea': ('29/D9/00/03.DAT', 'Lower La Noscea', [(591, 54.2, -4, 152), (45, 45.5, -22, 0), (318, 25, 575, 0), (958, 47, 832, 0)], (142, 180, 214), .75, pack.LIGHT, 12, 2),
}

# Where the gates of a town stand the game puts doors that bring their own piece of floor, and without them there is a hole. These
# lie in the holes: x, y, z, which way over (degrees from +x to +z) and how wide. slabs() measures how long each has to be.
HOLES = {'limsa': ((-372, 8, 45.8, 0, 10.5), (-316, 12, 45.8, 0, 9.5), (-279, 16, 45.8, 0, 9.5), (-216, 16, 45.8, 0, 9.5), (-171, 18, 36, -22.5, 9.5), (-115, 18, 13, -22.5, 9.5),
                   (-48, 40, 157, 90, 6), (-48, 40, 177, 90, 6), (-38, 40, 167, 0, 6), (-122.8, 42, -214.3, 45, 6), (-110.2, 42, -201.7, 45, 6), (-78.8, 42, -169.6, 45, 6))}


def heights(t, x, z):
    """How high the triangles are over a place"""
    a, b, c = t[:, 0], t[:, 1], t[:, 2]
    d = (b[:, 2] - c[:, 2]) * (a[:, 0] - c[:, 0]) + (c[:, 0] - b[:, 0]) * (a[:, 2] - c[:, 2])
    t, a, b, c, d = (v[np.abs(d) > 1e-9] for v in (t, a, b, c, d))
    u = ((b[:, 2] - c[:, 2]) * (x - c[:, 0]) + (c[:, 0] - b[:, 0]) * (z - c[:, 2])) / d
    v = ((c[:, 2] - a[:, 2]) * (x - c[:, 0]) + (a[:, 0] - c[:, 0]) * (z - c[:, 2])) / d
    i = (u >= 0) & (v >= 0) & (u + v <= 1)
    return u[i] * a[i, 1] + v[i] * b[i, 1] + (1 - u[i] - v[i]) * c[i, 1]


def slabs(key, triangles):
    """The four upper corners of each slab, from the floors on both sides of its hole"""
    out = []
    for x, y, z, turn, wide in HOLES.get(key, ()):
        a = np.radians(turn)
        n, w = np.array([np.cos(a), np.sin(a)]), np.array([-np.sin(a), np.cos(a)])
        near = triangles[(np.abs(triangles - [x, y, z]) < [14, 3, 14]).all(2).any(1) | ((triangles.min(1) < [x + 14, y + 3, z + 14]) & (triangles.max(1) > [x - 14, y - 3, z - 14])).all(1)]
        ends = []
        for way in (-1, 1):
            for r in np.arange(0, 10, .05):
                h = [v[np.abs(v - y) < .7] for v in (heights(near, *(np.array([x, z]) + n * way * r + w * o)) for o in (-1.5, 0, 1.5))]
                if all(len(v) for v in h):
                    ends.append((way * (r + .03), float(np.median([v[np.argmin(np.abs(v - y))] for v in h]))))
                    break
        if len(ends) < 2 or ends[1][0] - ends[0][0] < 1:
            sys.exit('no hole at %s %s %s in %s' % (x, y, z, key))
        out.append([[*(np.array([x, z]) + n * r + w * o)[[0]], h, *(np.array([x, z]) + n * r + w * o)[[1]]] for r, h in ends for o in (-wide / 2, wide / 2)])
    return np.array(out)


def order(spots, begin):
    """Where one begins comes first, then up to twelve places. Eyes are 1.6 m above the ground."""
    if isinstance(begin, tuple):
        return sorted(spots[:12], key=lambda t: np.hypot(t[0] - begin[0], t[2] - begin[1]) > 5)
    first = [[x, y + 1.6, z, turn] for x, y, z, turn in begin]
    return (first + [s for s in spots if all(np.hypot(s[0] - t[0], s[2] - t[2]) > 60 for t in first)])[:12]


def layouts(game, files):
    return [game.layout(f) for f in ([files] if isinstance(files, str) else files)]


def collision(game, layouts, out, key='', doors=False):
    """Every triangle one could bump into, as it stands in the world, for walls.cpp. Ul'dah has seven high boxes that nobody sees and
    that close off streets, around where a new adventurer from there arrives, and Central Thanalan has one. They look like gates that
    are only shut during a story, so they are left out, and what they are is printed. In Limsa Lominsa boxes of the same kind stand in the
    doors, half a metre thick, which open by themselves in the game. With doors those are left out. Thicker ones are fences."""
    files, all_ = {}, []
    for layout, name, m in ((l, *p) for l in layouts for p in l.placements(walls=True)):
        if name not in files:
            files[name] = xiv1.walls(game.load(layout.resources['bhp', name].path))
        corners, faces, kinds = files[name]
        world = corners @ np.asarray(m, float)[:3, :3].T + np.asarray(m, float)[:3, 3]
        thick = min(np.linalg.norm(np.asarray(m)[:3, k]) * np.ptp(corners[:, k]) for k in (0, 2))
        if 'col_cube' in name and np.all(kinds == 5) and (doors and .3 < thick < .7 or np.ptp(world[:, 1]) > 10):
            if not doors:
                print('  a gate at %.0f %.0f, left open' % (world[:, 0].mean(), world[:, 2].mean()))
            continue
        t = world[faces]
        if np.linalg.det(np.asarray(m, float)[:3, :3]) < 0:
            t = t[:, ::-1]
        r = np.zeros(len(faces), [('corners', '<f4', 9), ('kind', 'u1')])
        r['corners'], r['kind'] = t.reshape(-1, 9), kinds
        all_.append(r)
    t = np.concatenate(all_)
    over = slabs(key, t['corners'].reshape(-1, 3, 3).astype(float))
    if len(over):
        r = np.zeros(2 * len(over), t.dtype)
        r['corners'] = over[:, [[0, 1, 2], [2, 1, 3]]].reshape(-1, 9)
        t = np.concatenate([t, r])
    t.tofile(out)
    return over


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    again = '--page' in sys.argv
    game, keys = xiv1.Game(sys.argv[1]), [a for a in sys.argv[2:] if a != '--page'] or list(MAPS)
    work, page = os.path.join(ROOT, 'work'), os.path.join(ROOT, 'mac', 'maps')
    os.makedirs(work, exist_ok=True), os.makedirs(page, exist_ok=True)
    scratch = tempfile.mkdtemp()
    finder, far, ground, walls, lamp, slim, seen, plain, wide, triangles = (os.path.join(scratch, n) for n in ('spots', 'far', 'ground', 'walls', 'lamps', 'slim', 'seen', 'plain.zone', 'wide.ground', 'triangles'))
    subprocess.run(['cc', '-O3', '-o', finder, os.path.join(HERE, 'spots.c'), '-lm'], check=True)
    subprocess.run(['c++', '-std=c++11', '-O2', '-o', far, os.path.join(HERE, 'far.cpp'), *glob.glob(os.path.join(HERE, 'meshoptimizer', '*.cpp'))], check=True)
    subprocess.run(['c++', '-std=c++11', '-O2', '-o', ground, os.path.join(HERE, 'ground.cpp')], check=True)
    subprocess.run(['c++', '-std=c++11', '-O2', '-o', walls, os.path.join(HERE, 'walls.cpp'), *glob.glob(os.path.join(HERE, 'meshoptimizer', '*.cpp'))], check=True)
    subprocess.run(['c++', '-std=c++11', '-O2', '-pthread', '-o', lamp, os.path.join(HERE, 'lamps.cpp')], check=True)
    subprocess.run(['c++', '-std=c++11', '-O2', '-o', slim, os.path.join(HERE, 'slim.cpp'), *glob.glob(os.path.join(HERE, 'meshoptimizer', '*.cpp'))], check=True)
    subprocess.run(['c++', '-std=c++11', '-O3', '-pthread', '-o', seen, os.path.join(HERE, 'seen.cpp')], check=True)
    chara.write([chara.Character(sys.argv[1], w) for w in chara.CAST], os.path.join(work, 'hero.chr'), slim)
    fight.write(sys.argv[1], os.path.join(work, 'fight.chr'), slim)
    for file, region in SKIES[1:]:
        sky.write(sys.argv[1], os.path.join(work, file), region)
    ui.interface(sys.argv[1], os.path.join(work, 'ui.ui'))
    known = os.path.join(page, 'list.json')
    listed = json.load(open(known)) if os.path.exists(known) else {}
    for key in keys:
        path, name, begin, colour, cell, light, people, outside = MAPS[key]
        parts, p = layouts(game, path), pack.Packer(game, None)
        for p.layout in parts:
            for q in p.layout.placements():
                p.place(q)
        for top in collision(game, parts, triangles, key, len(parts) > 1):
            p.slab(top)
        out = os.path.join(work, key + '.zone')
        p.write(plain, name, [[*np.median([c for _, _, c in p.places], 0), 0]], colour, light, people, outside)
        found = subprocess.run([finder, plain, '60'], capture_output=True, text=True).stdout.splitlines()
        spots = []
        for line in found:  # The widest first, but not two in the same room.
            s = [float(v) for v in line.split()[:4]]
            if all(np.hypot(s[0] - t[0], s[2] - t[2]) > 45 for t in spots):
                spots.append(s)
        spots = order(spots, begin)
        if spots:
            p.write(plain, name, spots, colour, light, people, outside)
        subprocess.run([far, plain, out], check=True, stdout=subprocess.DEVNULL)
        file = lambda end: os.path.join(work, key + end)
        subprocess.run([walls, triangles, plain, file('.ground'), file('.walls'), str(cell), str(len(begin) if isinstance(begin, list) else 1)], check=True, stdout=subprocess.DEVNULL)
        lamps.write(parts, key, not outside, file('.walls'), file('.lamps'), lamp)
        ui.ground(file('.map'), file('.ground'), sys.argv[1])
        # Squares of 6 m in a town or a cave, 16 m where the map is wide and one sees far anyway. The eyes for it stand wherever it looks
        # as if one could walk (ground.cpp), which is a little more than where one can: the eye behind him gets further than he does.
        subprocess.run([ground, plain, wide, str(cell)], check=True, stdout=subprocess.DEVNULL)
        subprocess.run([seen, out, wide, file('.seen'), '16' if cell > .6 else '6'], check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        if not os.path.exists(os.path.join(page, key + '.js')) or again:  # The page has a light of its own and is fine as it is.
            with open(plain, 'rb') as f, open(os.path.join(page, key + '.js'), 'w') as g:
                g.write('ZONE("' + base64.b64encode(f.read()).decode() + '")\n')
        listed[key] = {'name': name, 'file': key + '.js'}
        print('%-20s %5.1f MB, %d places, %d spots' % (name, os.path.getsize(out) / 1048576, len(p.places), len(spots)), flush=True)
    json.dump(listed, open(known, 'w'), indent=1)
    with open(os.path.join(page, 'list.js'), 'w') as f:
        f.write('window.MAPS = ' + json.dumps([listed[k] for k in MAPS if k in listed], indent=1) + '\n')
    with open(os.path.join(work, 'maps.txt'), 'w') as f:
        f.writelines(k + '\n' for k in MAPS if k in listed)


if __name__ == '__main__':
    main()
