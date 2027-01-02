# Characters in 1.23b

Used by `tools/xivchar.py`, `tools/chara.py` and `ps3/hero.h`. The layouts of skeletons and motions are facts from [XIVLegacy's notes](https://github.com/XIVLegacy/xivl-decomp), checked here on the files of body `c001`. All code is our own.

## Peoples

`client/chara/pc/` has a folder for every body. `mon`, `wep` and `bgobj` are built the same way.

| Body | Who | Tall |
| --- | --- | --- |
| c001, c002 | Hyur of the Midlands, man and woman | 1.76, 1.66 m |
| c003, c004 | Elezen, man and woman | 2.01, 1.90 m |
| c005, c006 | Lalafell, man and woman | 0.93, 1.01 m with the hair |
| c007 | Roegadyn, man | 2.26 m |
| c008 | Miqo'te, woman | 1.60 m |
| c009 | Hyur of the Highlands, man | 1.77 m |

The names come from looking at them. c010 and c021 to c025 are not looked at yet. All have a skeleton and motions of their own, up to 130 joints, and in all of them the feet go about 2 m a second walking and 4.5 to 5 running.

**Clothes borrow.** Every body has its own models of every outfit, but often not the pictures. The name of a picture in the material says where it lies: `c001e002t_d` is with body c001, clothes e002. The tail of a Miqo'te is in the mesh of her brows, in the face. Some outfits come without shoes or trousers (e007, e011, e012, e014, e016): their files are empty.

## Files

| Path | What it is |
| --- | --- |
| `skl/0001` | The skeleton, 95 joints |
| `kao/f001/fac_mdl/0001`, `fac_tex2/0000` | A face and its pictures. `h001/hir_*` is hair |
| `equ/e002/top_mdl/0001`, `top_tex2/0000` | Clothes: `met` head, `top`, `dwn` legs, `glv` hands, `sho` feet. `tex1` are smaller pictures |
| `act/emp_emp/bid/base/0000` | 46 motions with empty hands |

They are PWIB files: at 8 where the directory begins, at 12 where the pixels begin, both big-endian.

## Models

- As in the maps, but every MDL carries its own box: chunk AABB, in it COMP with the lowest and highest corner.
- Usage 15 are four joints per corner, -1 for none. Usage 14 are their weights, 255 is one. A joint number counts the ENVD chunks of the mesh, whose first number leads to the joint's name.
- PGRP chunks name parts that can be left out (`atr_...`): how many triangles, where their numbers begin (u16), where the name is, each u32. `without` in `tools/chara.py` leaves them out. `atr_fv_a` to `e` in a face are what a player can choose: beards, painted cheeks and noses, scars, earrings. Until December 31 all of them were drawn at once, which looked like hair coming through the skin. `has` in `one()` says which somebody has. `atr_kam` is the hair under a hat. `atr_mv_`, `atr_tv_`, `atr_sv_` are extra pieces of hats, coats and shoes, `atr_sne` and `atr_hiz` shins and knees of trousers.
- **Simpler bodies** (from 6 m): skin and hair are made simpler one by one, so the scalp came through the hair. Now the scalp lies up to 3 cm deeper wherever hair or a hat covers it (`covered`), but not the ears.
- Face and hair bring joints of their own. Their parent has the top bit set, the low 16 bits are a joint of the body (47, the head).

## Skeleton

176 bytes a joint: name (0), moved (0x10), turn as x, y, z, w (0x1c), scale (0x2c), parent (0x38). Points are rows: p' = p × joint × parent. A joint's scale is handed on to its children, but does not lengthen the way to them.

## Motions

`SEDBmtb`. Tables little-endian, `SpuBinary` big-endian. 30 frames a second. 17 groups of joints, each with channels; a channel names its joint by number.

| Kind | What |
| --- | --- |
| 0 | Turns, 48 bits each: frame within its 32 (bits 43 to 47), negate all (42), negate x, y, z (41, 40, 39), 22 bits for the direction, 17 for the angle |
| 4 to 9 | Moved x, y, z and scale x, y, z: base + reach × share, a share of 7 or 15 bits and its sign |
| 11 to 16 | The same six, one number for the whole motion |

| Name | What | Frames |
| --- | --- | --- |
| `cbnm_id0` | standing | 203 |
| `cbnm_01f_lp0` | walking, 2 m a second by its feet | 32 |
| `cbnm_02f_lp0` | running, 5 m a second by its feet | 20 |

## Dodo feathers

The breast depends on the feather mesh. Simplifying it dropped whole groups and exposed a dark band about seven metres from the camera. Keep all 680 feather triangles at each distance. The rest of the body still gets simpler. In the near models the alpha cutoff is 19/255 from the material. The distant models use the atlas cutout. The body and feathers share 62% of the usual character gain so the two meet without a bright line and show more detail in sun. Rebuild `fight.chr` with `tools/fight.py` or `tools/maps.py`.

## Pictures

- Clothes: `_d` colour, `_s` shine with what one can see through in its alpha, `_n` normals, red to the side and green up as in the maps. **The blue of `_n` marks the part of the cloth that takes the second dye.**
- The second letter of the family in a mesh's name says what it is: `tc` cloth, `ts` skin, `hh` hair, `fi` eyes. Skin is nearly white, its colour comes from outside and is ours (`SKINS`).
- Hair and eyes are grey in the red of `_s`, hair can be seen through by its green. Their colour comes from outside.
- For the console every picture of his is three: colour, bumps (the game's own blocks), and shine. The pack keeps 28% of face green, full green for other skin and 22% of hair red. The iris keeps its own green channel.

### Light on the face

Bodies with bumps use `portrait.fcg`. The mask number in `near.vcg` is free on a body. In `drawPeople` it carries -1 for part 0 of hero.chr (skin and eyes), -2 for part 1 (hair and brows, including any trim in that part) and zero elsewhere. The map keeps its own programs. No pack needs rebuilding.

On those two parts the outward normal is the square root of what remains of unit length squared, with a small floor for compressed normals. Skin takes 46% of direct diffuse light with 0.06 added to the cosine before clamping to soften the shadow edge. Hair takes 74%. The sky and lamps keep their strength. Skin takes 0.20 of a broad highlight (power 8). Hair uses the vertical texture direction as the direction of the locks. A broad highlight fades as the halfway vector points along them. This is an approximation and depends on how the hair was unwrapped.

### Eyes and other materials, December 31

All 21 iris materials in the local 1.23b cast give 160 for ps_shininess and 0.58 for ps_specularInfluence. The old viewer used power 64 and constant shine. Now the shine picture has red 1 and blue 0 only on the iris. Green controls the strength of the highlight. The small extra reflection falls from 0.68 to 0.2176. The colour gets 1.26 times the previous tint and 0.16 times green cubed. These choices match the Mac comparison Fred picked. The use of green and the lighting equation are estimates. The original reflection map and Fresnel response remain to be matched.

The whites share a picture with the cheeks. Use triangles attached to the left and right eye joints. Leave shared texels alone, including those on c002 f003. Undo the skin dye there and mix 45% of the original colour with 70% of its grey value. This keeps some warmth and lifts the shadows. The mask was checked on all 21 faces before compression. Replace hero.chr and the program together.

On Johnny, c005 f001 has 50 iris vertices and 64 triangles across both eyes. His hair h004 crosses one eye in the standing pose. His hair and brows have normal power 0.5 and two shininess values, 2 and 4. The viewer uses full bumps and one highlight across the strands. The face requests a light tone map. We use softened sunlight instead. The e013 coat, gloves, boots and cap share the viewer's power 16 highlight. Their files give shininess 1 and multiShininess 1. The Windows shader may transform these values. They are not necessarily exponents.

The plain portrait program takes 67 steps and three reads in the compiled shader check. The old one took 65 steps. Check timing in a crowd on the console.

## Simpler bodies

`tools/chara.py` writes the full body and three simpler ones. What was learned:

- Thin cloth and strands of hair have a front and a back in the same place. The simplifier folds them into each other, and skirt and hair are gone. Held 4 mm apart meanwhile, they keep 90 to 100% of their surface.
- Fingers, face and the small joints of the clothes go first: 38, 22 and 19 joints are left of 82. What hung on them hangs on the next joint up.
- The two farthest have one small picture for everything and no bumps, so six draws and no change of pictures.

| Body | Corners | Joints | Off by | Time for a pose, against the full one |
| --- | --- | --- | --- | --- |
| Full | 4561 | 82 | | 1 |
| 1 | 2351 | 38 | 8 mm | 0.5 |
| 2 | 1310 | 22 | 16 mm | 0.24 |
| 3 | 551 | 19 | 36 mm | 0.11 |

That is the first of the cast. On average the first 21 had 6296, 2996, 1633 and 604 corners before K'rhesa changed clothes.

## Not yet

The game's table of dyes (the colours are ours, in `tools/chara.py`), the parts to leave out, blinking and faces that move, weapons.

## Face shine, December 31

Fred saw plastic-looking faces. In tools/chara.py the fs material used the full green channel of the shine picture. Try 28% before compression. This is a visual choice. Eye highlights, brows, clothes and the world shader stay as they were. A fresh build with the old tool and one with this change differed in one shine texture per character across all 21. Check cheeks and forehead in sunlight and shade, with the targeting glow off.

## Johnny Carbuncle

`JOHNNY` in `tools/chara.py`, place 3 of `CAST`, who Fred walks around with. Read off the recording of December 30, 2026, at 0:24, 0:40 and 3:50. Nothing came from the server or its database.

| | |
| --- | --- |
| Body, face, hair | c005, f001, h004 without the part under the cap, no beard |
| Cap, coat, gloves, boots | e013, the coat in colouring 6, all without their extra pieces |
| Trousers, belt | e005, `pch` e006 |

January 1, 2027. Fred’s side-by-side portrait shows a pale peach face and pink cheeks. Both outfits use the same skin dye in `tools/chara.py`. The blush follows the red already in the face texture, excluding eye whites and deep shadows. The iris has its own texture. The earlier tint in `wear()` also lightened the eyes, so replace hero.chr and the viewer together. Check the cheeks in daylight in Cedarwood.

The colours are by eye. **Not as in the recording:** his collar is dark here and light olive there, the skirt has diamonds in two tones and there it has one, and which of the faces f001 to f008 is his is a guess.

**Hair and cap, December 31.** The hair through his face came from the cap, as Fred thought: hair that a cap covers was cut at the cap's rim, and pieces of it stuck out in front. `tuck()` in `tools/chara.py` now leaves out only what is really inside the cap. Without the cap he has all his hair.

**What comes off.** A mesh says for each of the six `SLOTS` whether it needs it worn or bare (6 bits each in its flags, see `body()`). `Slot` in `hero.h` has the same order. Only Johnny has the bare parts, as they cost memory. All other people keep their clothes.

## The Storm Sergeant's outfit

`sergeant()` in `tools/chara.py`. K'rhesa (place 2 of `CAST`) wears it, and Johnny owns it beside his first clothes, see below. Fred chose it on January 1, 2027, from two pictures of a Miqo'te lancer and the icon of the tabard.

| Slot | Item | Model / look | Icon |
| --- | --- | --- | --- |
| Body | Storm Sergeant's Tabard with its plate | e011 top, parts below | 82583 |
| Hands | Dated Brass Vambraces (Red) | e011 glv / 0005 | 80278 |
| Waist | Steel Plate Belt | e003 pch / 0000 | 80352 |
| Feet | Dated Tarred Leather Thighboots | e002 sho / 0006 | 80301 |
| Legs | Grey chausses, a guess | e005 dwn / 0000 | |

The tabard in the two pictures is the Explorer's Tabard (e011, icon 80147): the same model in a darker red, with white sleeves and no plate. Names, models and looks were matched with the Bahamut server's item tables, and then with the icons. The dyes are by eye.

- **Parts.** `atr_tv_a` is the plate with its straps, `atr_tv_b` the iron on the shoulders. The iron is left out, as it hides the white. `atr_ude` is the whole lower sleeve of mail. Without it there is a gap at the elbow.
- **Sleeves.** Looks 5 to 11 have the shadow of the iron painted on the sleeves, the Sergeant's own look 10 too. Look 3 has clean ones.
- **Cloth in a mesh of skin.** The laced panel is in the mesh of the throat (`ts_c`), and the blue of the normal map marks it. `sewn` gives such a mesh a colour for that part. Without it the panel comes out like skin.
- K'rhesa has hair h007, a bob with a straight fringe and a white band. In c008, h001 to h008 look like 1 to 8 in the lists of A Realm Reborn.
- There may be a townswoman dressed as K'rhesa, as place 2 is in the crowd too.

## Two things for a slot

Johnny's body in hero.chr carries all he owns: what he came in, and `SECOND` in `tools/chara.py`. In Gear he chooses between them for each slot but the head. The setting `clothes` has a bit for every slot with the second thing, in the order of `enum Slot`, beside `worn`. Names and icons are in `garment()` in `play.h`.

- **Format.** The number of a mesh's part takes 4 bits. Above it are 6 for the slots whose second thing it belongs to, and 6 for those whose first. After the size in the header stands how many corners show at most. Both are 0 for everybody else.
- **Only what shows is kept.** All of it is 11462 corners. Bending that in every picture, with room for 28 poses of that size, was too much. So `Body::dress` reads the finest body again when he changes and `wardrobe.h` leaves out what does not show, also the skin under his clothes. At most 5748 stay, where he had 7811. The largest body of all has 7359 now, so the poses take 0.58 MB less.
- **The simpler bodies** have his first clothes. Somebody in the crowd with his body never gets the finest one, which is dressed as he is.
- **Boots hide the legs of either trousers.** The joints of both belts are in the skeleton, matched by place, since names may be there twice.
- His limit of pictures went from 64 to 96. He has 76.
- `ps3/desk/wardrobe.cpp` tries the rule, and with hero.chr as its argument all 4096 mixes: `clang++ -std=c++17 -O2 ps3/desk/wardrobe.cpp -o work/scratch/wardrobe && work/scratch/wardrobe work/hero.chr`. The self test puts on 30 of them, dresses him in Gear with the buttons and logs `VIEW clothes`.
- Another thing for a slot: a third one needs more bits. To change a second one, change `SECOND`, `garment()` and, for its icon, `GARMENTS` in `tools/ui.py` with the end of `enum Sprite`.
