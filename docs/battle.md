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
- Damage and the spear trail use the same estimated contact frames. Plain attacks use 13, 13 and 11. Heavy Thrust uses 29 and the other thrusts use 30. The second swing leaves a trail from the butt. Dodos use 19 for the first bite and 27 for the others. See [the motion measurements](retail.md).
- **Beasts stand among the people** of the crowd, so aiming, names, drawing and bumping into them needed nothing new. A dodo walks about within 8 m of its home, follows whoever hit it for 45 m, and then goes home and is well again. One that has fallen lies there, fades, and is back after 45 s if nobody stands there.
- **His level is his own.** Level and experience are kept in `settings.txt` and grow with every dodo. Nothing goes to the server.

## Moving around a target

Engage a dodo, then move the stick left, right or back. The stick still follows the camera. The lancer turns towards the opponent and picks a loop relative to it. Near diagonals the last direction wins until the new direction scores 0.1 higher. The nearest foot pose starts the new loop. Toe movement along its axis sets the stride rate. Side and back steps brake directly because the forward stop travels the wrong way. Older fight.chr packs fall back to forward travel.

Thrust and slash allow movement in the second clip. After 15 frames of recovery, movement fades out the remaining pose or a ready skill can replace it. Standing still lets it finish. Contact, TP and cooldown checks still apply. See [the client observations](retail.md).

## Trails, impacts and reactions

The three basic trails begin at frames 8, 6 and 5. Skills using slash and thrust start five frames before estimated contact. The trail keeps each sample's colour after damage resolves. A slim line follows the tip so a thrust stays visible when the swept area is small. At most 32 samples last for 0.16 seconds.

A landed blow gets a short flash and eight sparks, or sixteen for a critical, weapon skill or strong bite. Spear hits use the last sampled tip height clamped to the target's torso. The effects share a limit of 96 particles, use the existing flare and draw with scene depth. They no longer consume combat random numbers, so old deterministic playthroughs can give different rolls.

When free to react, both sides use front, back, left or right damage motions. Normal hits preserve a bite already in progress. Strong or critical spear hits can interrupt it. A fatal blow goes directly to the fall. See [the selector and cue measurements](retail.md).
