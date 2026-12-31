# Fighting

What a monster can do, how much a blow hurts and who wins was never in the game's files. The server knew it. In the files are the bodies, the pictures, the motions and the weapons. So the rules here are our own, in one file, `ps3/battle.h`, which draws nothing. The rules stay local. See the [retail audit](retail.md) for the lancer actions to check.

## What is known, and from where

| What | From |
| --- | --- |
| Skills of a lancer up to level 11, what they cost and how soon they can be used again: True Thrust (level 1, 1,000 TP, 10 s), Vorpal Thrust (2, 1,500, 20), Feint (4, 250, 10), Blood for Blood (6, none, 60), Heavy Thrust (10, 1,500, 20) | The tables of the Bahamut server. Only the numbers: its code is under the AGPL, and none of it was taken |
| A third of 1,000 TP for every hit (330, 665, 995 in a row), 20 to 24 points a hit at level 11, HP 342, MP 157, 4,859 of 5,900 experience | Fred's recording |
| Feint only right after a miss, True Thrust surer from the front | The texts of the game in that recording |
| A spear strikes every 3.5 s, a dodo bites every 4.2 s, dodos do nothing until somebody hits them | The server's tables |
| Where they live, by Cedarwood | The server's tables. There they are of level 26 to 33. Here they are of 9 to 14, so that a lancer of level 11 can fight them |
| Damage, misses, critical hits, daze, experience for a dodo, and Old Stumpfoot | Ours |

## Room to fight

At 5:58.85 in Fred’s recording the lancer and marmot are about one standing lancer height apart across the picture, centre to centre. By 6:00.8 the gap looks closer to half a height. The camera turns and the marmot moves. This gives no exact scale for a dodo.

The lancer stops approaching within spear reach. A living dodo and a person leave 0.8 m between their circles even when the stick stays forward. Both use Person::apart. The dodo stops chasing at a gap of 1 m and follows again past 1.25 m. Spear and bite ranges still count from the circles. Fallen birds let him through.

## Files of the game

- A dodo is `client/chara/mon/m032`: 58 joints, one model, and three sets of pictures (`top_tex2/0000` lesser, `0001`, `0002` fat). What one can see through of its feathers stands in the red of the `_s` picture, and how much it shines in the green.
- Its motions lie in `act/emp_emp`: `bid/base/0000` for standing, walking and running in peace (`cbnm`) and in anger (`cbbm`), getting angry (`activ`), being hit and falling; `btl/base/0001` for its two bites, each in two halves; `wss/base/0001` to `0008` for what it does now and then.
- The bronze spear is `client/chara/wep/w161`, clothes `e003`, 2.81 m long as it is made. It hangs on the joint `n_buki_r` of the hand and normally points along its second axis. In battle stance we aim the shaft through the left palm (`n_buki_l`) while keeping the right grip fixed. The correction fades with the stance during movement and attacks. This is our own adjustment. Across the nine bodies, `tools/contacts.py` measured gaps of up to 8.3 cm on both Lalafell and 40.2 cm on c003 before correction.
- How somebody moves with a spear lies in `client/chara/pc/cNNN/act/2sp_emp` for every people: `bid` stance, battle run with its own start and stop, turning, drawing and putting away; `atk` three plain blows; `wsc/0001` and `0002` the slash and the thrust of the skills; `em1/2001` a cheer, which only some have.
- The joints for a weapon on the back (`j_buki_sebo_l` and `_r`) hold it in a way that was not understood. So the way it hangs there follows Fred's recording: slantwise, the blade over the right shoulder, a sixth longer than he is tall.

`tools/fight.py` puts all of it into `work/fight.chr` (7.7 MB).

## How it is done here

- **Two manners.** Every body can stand, start, run, stop and turn. Who carries a weapon has a second set of these. The feet are watched in both, so nobody slides (see `motion.md`).
- **Acts.** A blow, a bite, a hit taken lie over whatever the legs do. While he runs only the upper body does them, and with a skill he stands still until it has landed. From one thing to the next the last pose fades out within an eighth of a second.
- **When a blow lands.** Plain attacks land at frames 13, 13 and 11, where tools/contacts.py measures the furthest reach. A skill lands when its schedule calls the target: 38, 30, 32 and 30. Dodos use 19 for the first bite and 27 for the others. These are visual cues used for the rules here. They do not tell us the original server timing.
- **Beasts stand among the people** of the crowd, so aiming, names, drawing and bumping into them needed nothing new. A dodo walks about within 8 m of its home, follows whoever hit it for 45 m, and then goes home and is well again. One that has fallen lies there, fades, and is back after 45 s if nobody stands there.
- **His level is his own.** Level and experience are kept in `settings.txt` and grow with every dodo. Nothing leaves the console.

## Moving around a target

Engage a dodo, then move the stick left, right or back. The stick still follows the camera. The lancer turns towards the opponent and picks a loop relative to it. Near diagonals the last direction wins until the new direction scores 0.1 higher. The nearest foot pose starts the new loop. Toe movement along its axis sets the stride rate. Side and back steps brake directly because the forward stop travels the wrong way. He never runs up to an enemy by himself. Walk into reach with the stick. Too far away, a skill says so and costs nothing. Older fight.chr packs fall back to forward travel.

Thrust and slash allow movement in the second clip. After 15 frames of recovery, movement fades out the remaining pose or a ready skill can replace it. Standing still lets it finish. Contact, TP and cooldown checks still apply. See [the client observations](retail.md).

## Trails, impacts and reactions

The three basic trails begin at frames 8, 6 and 5. Skills using slash and thrust start five frames before estimated contact. The trail keeps each sample's colour after damage resolves. A slim line follows the tip so a thrust stays visible when the swept area is small. At most 32 samples last for 0.16 seconds.

A plain blow or a bite gets a short flash and eight sparks. A skill plays its own schedule instead. Trail and sparks are ours: the recording shows neither, see the audit in [retail](retail.md). They do not consume combat random numbers. At most 96 sparks.

When free to react, both sides use front, back, left or right damage motions. Normal hits preserve a bite already in progress. Strong or critical spear hits can interrupt it. A fatal blow goes directly to the fall. See [the selector and cue measurements](retail.md).

## Two hands and the light of a hit

The spare word at byte 28 in each 128-byte people record in `fight.chr` now names `n_buki_l`. Zero keeps the old right-hand grip. With the spear out, the rear hand holds the centre and the shaft turns towards the other hand. It can slide along the shaft. Where the hands come together or the wrist turns across the shaft the correction eases off. The second plain blow leads with the butt. The sling on the back is unchanged.

Measured on the Mac with the game clips and the viewer's grip maths. Across nine skeletons the average distance from the left weapon joint to the shaft in each standing clip rounded to 0.00 cm. For c001 the first half of the thrust went from 21.09 to 0.85 cm. These are joint distances, not measurements of fingers. In that clip the tip is only 0.44 m forward at frame 28 and 1.63 m at 31. In the slash it reaches forward at 30.

| Skill | Motion under 2sp_emp | Pictures under client/vfx |
| --- | --- | --- |
| True Thrust | wsc/base/0002 | wsc/1030 hit and spiral |
| Vorpal Thrust | wsc/base/0002 | wsc/1032 hit and fire |
| Feint | wsc/base/0002 | wsc/0039 flash |
| Heavy Thrust | wsc/base/0001 | wsc/1031 flash |
| Blood for Blood | bid/base/0001 ability | abl/0689 aura |

## Schedules in the install

Run `python3 tools/particles.py "$HOME/Games/FINAL FANTASY XIV"` to list the five packs, the actions, the unit numbers and the keys. Keep that output in work/. Rebuild `work/ui.ui` with tools/ui.py and use the matching viewer. The console and emulator read the same file.

| Skill | Caster starts | Target starts | Layers drawn |
| --- | ---: | ---: | ---: |
| True Thrust | 28 | 38 | 6 |
| Vorpal Thrust | 0 | 30 | 7 |
| Feint | 29 | 32 | 5 |
| Heavy Thrust | 27 | 30 | 3 |
| Blood for Blood | 0 on self | none | 2 |

Frames at 30 per second. The SCB motion clip for the first half of a thrust ends at 650000, the second at 1100000. The two clips have 65 and 45 frames. So 10000 ticks are one frame. ActionClip gives the local start. RaptureCasterSchClip calls the target schedule. The leaf and the resource paths tie the action to the scene. Heavy Thrust has its target first in the file.

- A veff uses offsets from 48 bytes after SEDBveff. The word at 24 points to the header. From header + 48 come the control, label, unit and order tables. The root's time list indexes the order table after the root. The first word in each 72-byte order entry picks a 56-byte unit. Its time at +4 agrees with the root. Units can point at a DrawResource through their controls. Follow that name to a vmdl and its texture.
- Group 52 lane 0 gives red, green, blue and opacity. Group 51 lane 1 gives scale. Each key stores the channel count and degree, then the coefficients per channel. For an interval of t frames the quadratic is x + 2t(y + tz). On the Mac 414 of 418 channel intervals in the selected layers reached the next key within 0.002. The remaining four use straight lines. Keep values above one until drawing.
- The reader lists 81 units in nine scenes. It follows eight GenerateMaster links to their child units. Group 54 holds a rising counter. Emission direction, attachment and mesh deformation still need work. The viewer plays 23 layers on flat pictures, with our depth and placement. It skips subtractive effects and does not distort the scene. The caster geometry for Feint and Heavy Thrust has no matching flat layer yet.
- `tools/effects.py` reads twelve GTEX pictures into the same 1024 by 512 sheet. After its pixels, VFX1 holds two counts and five target times. Each layer has four words and two floats. Each of 812 samples has six floats for RGBA and two scales. The 20072 bytes stay in main memory. Layers start separately, including the second True Thrust flash at 41.5. Blood for Blood can keep playing during the next attack.

Fred's recording around 5:47 to 5:49 shows the diagonal guard and a brief gold burst for a plain attack. The viewer borrows the True Thrust hit for that burst. The tooltips change but the log does not confirm a cast of either thrust there. The self test saves the last contact of each kind as `test-lower-la-noscea-skill-N.ppm`. 0 to 3 follow the table. 5 is a plain blow. Blood for Blood has no target hit. The test also saves surviving skill hits three frames later as `test-lower-la-noscea-light-N.ppm`.
