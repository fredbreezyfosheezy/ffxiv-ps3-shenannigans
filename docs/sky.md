# The sky and the light of 1.23b

Read by `tools/sky.py` into `work/sky.sky`, drawn by `ps3/sky.h` and `ps3/main.cpp`. Meant is the sky of Thanalan, `61/5A`.

## Where it is

| Layout | What is in it |
| --- | --- |
| `61/5A/00/0F.DAT`, `sky_celestial` | The dome, stars, sun, moon, Dalamud |
| `10` `wtr_fine`, `11` `wtr_suny`, `12` `wtr_clod`, `13` `wtr_mist`, `14` `wtr_rain`, `15` `wtr_sand` | One kind of weather each: clear, fair, overcast, fog, rain, sandstorm. Four are used so far |
| `16` to `24` | More, for events and seasons |

The other regions have the same, with their own numbers.

## Timelines, `SEDBSCB`

They hang on the `TimeLineBaseObject` of a layout. Little-endian.

- `@CACT`: who is moved. Entries begin with their own size (u8) and their number (byte 3), then the name at 4.
- `Block000`: which curve is for whom. Entries begin with their size (u16) and the number of who it is (byte 3). The number of the curve is the upper half of word 6 when word 4 is 2,400,000, the length of a day, and word 5 otherwise.
- The curves are files of their own, `SEDBmtb` with the types `Header` and `Curve`. A curve has a group ("Color", "Fog", "Virtical_Key0" and so on) and some channels. A channel is a number (form 0), keys of step, value, slope before and slope after (form 2), or keys of value and step with a straight line between them (form 4).
- **A day has 240 steps, ten an hour.** One more field in most colours is a factor that is 1 by night and about 0.5 by day, for the screen. The colours here are without it.

## What the numbers mean

The sun: angles 90, 225, 90. It rises in the east (+x) at six, stands 45 degrees high in the south (+z) at noon, sets in the west at six. The moon is always opposite. The stars go round the pole, 45 degrees up in the north.

The colour of the sky in a direction with the height y (0 to 1), after the names of the groups:

    c = Diffuse + Key0_Color * sat(b - a*y)^p                         a, b, p from Virtical_Key0
    c towards Key1_Color, Key2_Color by sat(b2 - a2*y)^p2 * side      bands along the horizon
    c = c + sunlight * (sat(dot*a + b)^p + sat(dot*a' + b')^p')       MainLight_Key0 and 1, dot to the sun
      + moonlight * (the same with SubLight_Key0 and 1)

This is worked out from the names and from pictures, not read out of the game's shaders. Every weather has pictures of the surroundings (cubes of 128 points) at midnight, 5, 6, noon, 18 and 19 o'clock, taken by the makers on the coast of Thanalan. **At noon in clear weather the formula with the game's numbers, all times 0.79, is within 0.02 of the picture's points (0 to 1) in 96% of that sky.** Where the 0.79 comes from is not known, and it is left out here. At dawn and dusk the pictures show other colours than the tables, as if the tables had been changed later. Which side the two bands lie on at dawn is our reading.

The same pictures say how much light comes from the sky and how much from the ground at each hour. The sun (`main_lght_00`) and the moon (`sub_lght_00`) come from the timelines, and the haze (`fog_00`): where it begins, where it ends, how it grows (a power of about 0.3 to 0.5) and how much of it there is at most.

Our own is how it is shown: a share of light goes to the screen by the power of 0.6, and the scenery is made 1.1 times as bright by day and up to 1.75 times by night.

## Dalamud

`sky_celestial` still has every size it had: a small companion of the moon in 1.17, larger models in 1.18 and 1.20, and three effects for 1.21, 1.22 and 1.23 that differ only in one number: 16, 28.8 and **51.2** times. The last one hangs at (1286, 1435, 2598), 26 degrees up in the south-south-east, day and night, eight degrees wide. It is made of flat pictures: a halo behind, the moon with its spikes, fire, a halo before, and the glowing lines.

## Effect models, `SEDBvmdl`

Clouds and Dalamud. Behind `mxfv` come numbered parts: number, size, then the content. Part 11 has the corners (number of corners, size of one, number of fields, then for each field parts, form, use), part 12 the indices, part 14 the box, 2 the pictures. Forms: 3 signed 16 bits, 7 half floats, 8 bytes. Uses: 0x0a position, 0x0d normal, 0x0e and 0x0f texture positions, 0x13 the way up the picture, 0x19 colour. Here v counts from the top.

The clouds are two domes, one for the high ones and one along the horizon. Their pictures hold bumps, and how thick the cloud is in alpha. How fast they drift is ours.
