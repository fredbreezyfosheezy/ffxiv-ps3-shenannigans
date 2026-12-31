#!/usr/bin/env python3
"""The lamps of a map: where they hang and how far they reach, from the game's layout. lamps.cpp works out what they light.

The game has two things for it. A light (LightBaseObject) says how far it reaches and has no picture, and a flame (VFXBaseObject)
is what one sees in a lantern or a torch. In the mine and at the camps both are in the same place. In Ul'dah a few wide lights
stand for many lanterns, so there every lantern gets a small light of its own as well. Timelines whose names end in `yoru`, night,
turn the flames there on, so they are lit from dusk to dawn here, too.
"""
import subprocess

# Beginnings of the names of flames: how high the flame is over the place, how far it lights and how much, and how large its glow is.
# The place is where the lantern stands on or hangs from. Heights in metres, found from the sizes of the lanterns and by looking.
FLAMES = (('vfx_lamp02a', 2.05, 13, 1.7, 1.), ('vfx_lamp02b', -1.05, 13, 1.7, 1.), ('vfx_lamp02c', -.28, 10, 1.2, .6), ('vfx_lamp02e', .22, 9, 1.1, .55), ('vfx_lamp02f', .33, 9, 1.1, .6), ('vfx_lamp02g', -.9, 10, 1.1, .8),
          # Limsa Lominsa's, found by where the glass is that glows. Those with a g in their number are second pictures of the same flames.
          ('vfx_slamp0', -.41, 12, 1.5, .9), ('vfx_lamp001', 2.18, 13, 1.7, 1.), ('vfx_lamp002', -.35, 11, 1.2, .7), ('vfx_lamp003', -.42, 11, 1.2, .75), ('vfx_lamp004', .26, 9, 1.1, .55), ('vfx_lamp005', -.28, 9, 1.1, .5),
          ('vfx_lamp006', -.29, 9, 1.1, .5), ('vfx_lamp10', -.38, 11, 1.2, .7), ('vfx_lamp20', -.35, 11, 1.2, .7), ('vfx_lamp302', -.35, 10, 1.2, .6), ('vfx_fire00', .15, 10, 1.3, 1.1), ('vfx_toudai1', 0, 40, 2., 6.), ('vfx_monolmp', .2, 9, 1.1, .7),
          ('vfx_torch', 1.88, 11, 1.2, 1.5), ('vfx_takibi', .45, 15, 1.6, 2.1), ('vfx_aetlamp', .22, 11, 1.1, .8), ('vfx_lmp', -.4, 11, 1.1, 1.), ('vfx_glow001', .05, 0, 0, .8), ('vfx_glow003', .05, 0, 0, .8))
# Colours of light: how red, green and blue, from what the game's own lights have, a little less strong.
COLOURS = {'mine': (1., .60, .28), 'uldah': (1., .66, .32), 'central-thanalan': (1., .56, .24), 'limsa': (1., .74, .40), 'lower-la-noscea': (1., .60, .28)}


def found(layout):
    lights, flames = [], []

    def follow(node, matrix, depth):
        kind = layout.kinds.get(node, '')
        if kind == 'BaseObjects/Light/LightBaseObject':
            red, _, blue = layout.floats(node + 0x20)
            strength, reach = layout.floats(node + 0x2c, 1)[0], layout.floats(node + 0x3c, 1)[0]
            if reach > 2 and red > blue:  # Some are blue or do not reach anything.
                lights.append((*matrix[:3, 3], reach, strength))
        elif kind == 'BaseObjects/VFX/VFXBaseObject':
            for name, up, reach, much, size in FLAMES:
                if layout.name(node).startswith(name):
                    flames.append((*(matrix[:3, 3] + matrix[:3, 1] * up), reach, much, size))
        elif kind == 'RefObjects/UnitTree/UnitTreeObject' and depth < 8:
            items, count = layout.word(node + 0x30), layout.word(node + 0x34)
            for i in range(count):
                at = items + 48 * i
                follow(layout.word(at + 24), matrix @ layout.matrix(at, at + 12, at + 16), depth + 1)
    for node in layout.nodes:
        if layout.kinds.get(node) == 'RefObjects/InstanceObject':
            follow(layout.word(node + 0x3c), layout.matrix(node + 0x20, node + 0x2c, node + 0x30), 0)
    return lights, flames


def write(layouts, key, always, walls, out, tool):
    """layouts: all that the map is made of. tool: lamps.cpp, built. always: whether they are lit by day, too. Where there is a layout
    for the insides, the second one, those in there are."""
    lines = []
    for n, layout in enumerate(layouts):
        lines += listed(*found(layout), 'lf' if n else 'LF')
    subprocess.run([tool, walls, out, *(str(c) for c in COLOURS[key]), str(2 if len(layouts) > 1 else int(always))], input='\n'.join(sorted(set(lines))), text=True, check=True, stdout=subprocess.DEVNULL)


def listed(lights, flames, letters):
    lines = []
    for x, y, z, reach, strength in lights:
        own = any((x - f[0]) ** 2 + (y - f[1]) ** 2 + (z - f[2]) ** 2 < 4 for f in flames)  # A light with its flame. The others fill a room or a street.
        lines.append(letters[0] + ' %f %f %f %f %f' % (x, y, z, reach * (1.4 if own else 1), 1.2 if own and reach < 13 else .7))
    for x, y, z, reach, much, size in flames:
        if reach and not any((x - l[0]) ** 2 + (y - l[1]) ** 2 + (z - l[2]) ** 2 < 4 for l in lights):
            lines.append(letters[0] + ' %f %f %f %f %f' % (x, y, z, reach, much))
        lines.append(letters[1] + ' %f %f %f %f' % (x, y, z, size))
    return lines
