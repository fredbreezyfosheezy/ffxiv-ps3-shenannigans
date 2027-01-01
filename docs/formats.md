# What the files of 1.23b look like

Found out or confirmed on game version 2012.09.19.0001 while writing `tools/xiv1.py`.

**Where a file is.** A resource has a 32-bit number. `0xA09B0000` is `data/A0/9B/00/00.DAT`.

**Byte order.** Models, textures, indices and animations are big-endian in the PC's files, the PS3's own order. Layouts and the material block PRAM are little-endian. Nearly every action file of players and monsters holds a section named `SpuBinary`.

## Map layout, `MapLayoutResourceData`

- 0x20: size of the header, number of resources. From 0x40, 32 bytes each: name (16), kind (4, written backwards), number. **A model and its collision file can have the same name**, so look up by kind and name. What lies in the collision files, kind `bhp`, is in `collision.md`.
- Behind the header a SEDB section, then the block of nodes. Pointers count from the start of that block. A node begins with its number, a pointer to its kind, a pointer to its name.
- `RefObjects/InstanceObject`: position at 0x20, pointers to angles at 0x2c and scale at 0x30, what it places at 0x3c. Angles are radians, turned about X, then Y, then Z.
- `RefObjects/UnitTree/UnitTreeObject`: a group. Items at pointer 0x30, count at 0x34, 48 bytes each: position, pointers to angles and scale, name, node at 24.
- `BaseObjects/Light/LightBaseObject`: a light, placed like a model. From 0x20 its colour, at 0x2c how strong, at 0x3c how far it reaches in metres. Ul'dah has 138, the mine 152, Central Thanalan 32. See `lamps.md`.
- `BaseObjects/VFX/VFXBaseObject`: an effect, placed the same way. Its name says which: `vfx_lamp01a`, `vfx_torch_l`, `vfx_rain001`.
- `BaseObjects/Attribute/AttributeBaseObject`: a collision file, its name at 0x24. See `collision.md`.
- `BaseObjects/TimeLine/TimeLineBaseObject`: position and size of a timeline at 0x14 and 0x18, see `sky.md`.
- `BaseObjects/BG/BGPartsBaseObject` and `BGChipBaseObject`: name of the model at 0x20, the corners of its box at 0x3c and 0x48.

| Folder 61/5A | Map |
| --- | --- |
| 00 | What is seen of Thanalan from afar |
| 01 | Ul'dah, in coordinates of its own |
| 04, 05, 06, 07, 08 | Central, Eastern, Western, Northern, Southern Thanalan |
| 0A | A mine. Which one is not settled |
| 0F, 10 to 15 | The sky of Thanalan, and its weather: clear, fair, overcast, fog, rain, sandstorm. See `sky.md` |

| Folder 29/D9 | Map |
| --- | --- |
| 00 | What is seen of La Noscea from afar |
| 01, 02 | Limsa Lominsa, and the insides of its houses. Both fit together as they are. In x they are 448 m more and in z 192 m less than the server's numbers |
| 03, 04, 05, 06 | Lower, Western, Eastern and Upper La Noscea. 03 has the same coordinates as on the server |
| 08 to 0D | Caves and houses |
| 0E, 0F to 14 | The sky of La Noscea, and its weather: clear, fair, overcast, fog, rain, gale. The pictures of its surroundings are called `s0f_` and not `w0f_` |

29/B0 is the Black Shroud and 28/D9 Coerthas; neither has been looked at more closely.

## Models, kind `brt`

- A SEDB RES directory with materials (`sdrb`) and one model (`wrb`). Chunks have a type, a size and the step to the next one.
- **Every MDL in a model belongs to it**: the rock, the beams, a layer over both (`_mul_a`). They are not versions for the distance.
- Positions are signed 16-bit numbers from -1 to 1 within the box of the part. Texture positions are half floats.
- **v counts from the bottom of a picture.** With v as it stands, rock looks right and leaves do not.
- Usage 0 position, 2 normal, 3 colour, 4 weights of layers, 8 to 11 texture positions, 13 the way up the picture. Colours and weights are mostly bytes, sometimes half floats.
- Usage 13 as bytes from -1 to 1: x, y, z go **up the picture, along v as stored**. The fourth is -1 or 1. The way to the side is cross(usage 13, normal) × the fourth. Checked against the texture positions of characters and maps: they agree to 0.94 to 0.99.

## Materials, PRAM

- 16 bits of flags, then at +4 the limit of the alpha test as a float. Seen to hold: 1 blend, 2 alpha test, 0x10 leave out the back, 0x100 add.
- A sampler lists names for its picture. The third is the name in the layout.
- The end of a picture's name says what it is: `ch` colour, `nh` normals, `sh` shine, `ah` a mask.
- Bumps (`nh`): red to the side, **green up**, both from -1 to 1. The way out of the surface is worked out from them. Pictures in **DXT5 have the way up in alpha** and nothing in green. Found by whether the slopes of a picture fit together: 0.44 that way, 0.61 to 1.59 every other way.
- Shine (`sh`): how much, in red. **Green says where it glows**, as in the panes of Ul'dah's shutters. There it covers at most 7% of a triangle and is left out. Glass without such a picture glows as a whole by `ps_emissiveColor`: the lamps.
- `ps_diffuseColor` tints the picture, 0.5 for most of Ul'dah's stone and 1 for rock and ground. Read here as a share of light, so 0.5 looks like 73% on a screen. That is our reading: with it one kind of light suits all three maps.
- One colour picture with a mask: `ps_multiDiffuseColor` is a second tint, and the mask at the second texture position says where. So grime runs down walls and domes turn from blue to brown towards the top. `tools/pack.py` puts it into the colours of the corners.
- Ground with two colours: second layer × weight (usage 4, red) × mask, the mask at the second texture position. The masks are a sheet of ragged edges. A layer over the ground: alpha of its colour × mask. This was found by looking at the result, not read out of the game's shaders.

When two colours come before the mask (`_sampler_02` names the first mask), take the third pair of coordinates (usage 10) where present. This occurs in Central Thanalan, Limsa Lominsa and Lower La Noscea, including `2GJH7Ys0f_00_00`. Ul'dah has no such surfaces. On a hill the first two pairs run from 0 to 8 and the third from 0 to 1. Repeating the mask eight times made streaks. The 28-byte corner still has room for two pairs. With a mask the two colours share the first and the mask takes the other. Without a mask the second colour and its bumps get the second pair. A masked surface with two different colour scales is still an approximation. Do not assume every third pair is a mask. The mine has one on usage 9.

The viewer uses a second colour as the sign of layered terrain. This includes the main rock faces in Lower La Noscea. Single-layer rock keeps the shorter range. The pack has no separate terrain flag. In `main.cpp` each mesh takes its own cutoff using the distance to the model's bounding sphere. In `near.vcg` the corners fade by camera depth, from 52.5 to 90 m for two colours and 17.5 to 30 m otherwise. These distances are our choice for the PS3.

## Textures, GTEX

- 6 format, 7 levels, 10 width, 12 height, 16 table of levels, 20 start of the points. Formats 4 ARGB, 0x18 DXT1, 0x19 DXT3, 0x1a DXT5.

## Sizes

| | |
| --- | --- |
| Largest map of these three as a pack | 54 MB |
| Mine, Ul'dah, Central Thanalan | 15.6, 38.9 and 27.6 MB, with bumps, shine and models for the distance 21.1, 50.6 and 45.7 MB |
| Files of the largest single map | 117 MB, with sound, collision and effects |
| Worst outdoor case: region with two neighbouring fields | 199 MB of files, 65 MB of it textures |

Limsa Lominsa is the largest now, with 102.2 MB as a pack.

A PS3 has 256 MB of video memory. How much of it a program gets goes by the system it says it was made for: 249 MB from 2.20 on, 242 from 2.00, and **234 MB** from 1.90. PSL1GHT says 1.92, so 234 it is, on the console as in RPCS3.
