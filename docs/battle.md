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

## Cedarwood wildlife

In Lower La Noscea, the level above a beast is its current level, including guildleve difficulty. An exclamation mark means it can start a fight. Both target panels spell out Aggressive or Passive. The name still changes colour when the fight starts. Guildleve marks keep their three-second grace period. Old Stumpfoot is a passive boss.

| Beast | Level | Starting home (x, z) | Notices you within |
| --- | --- | --- | --- |
| Aldgoat | 11 | (570, −10), (620, 10) | Only fights back |
| Rock Crab | 10 | (580, 30), (650, 20) | Only fights back |
| Bomb | 12 | (540, −50), (660, −10) | 8 yalms |
| Jellyfish | 10 | (540, 10), (630, 50) | 7 yalms |

All three named bosses start at (530, 40), (680, −40) and (660, 90), with a random rotation of which lives where. Cindermaw is a level 14 bomb, Ironcarapace a level 14 crab and Stormhorn a level 15 aldgoat. Each wears its own species' usual appearance. They notice you within 12 yalms and return three minutes after defeat. Ordinary beasts return after 45 seconds. Aggressive beasts wait for you to leave their home radius plus three yalms before returning. Walls and height differences over three yalms block notice. Lead one over 45 yalms from home to shake it.

Beyond Cedarwood the same 21 beasts cover Lower La Noscea. Old Stumpfoot keeps his home. Calm beasts at full health fade beyond 78 yalms. After 85 yalms for ordinary enemies or 165 for bosses, the viewer can reuse a faded body on open ground connected to the player, 32 to 64 yalms away (44 to 64 for bosses). New boss homes must be at least 105 yalms from other boss homes. Search checks one beast and up to 16 sites every 0.12 s. Targets, fights, dead beasts and guildleve marks stay in place. The active count stays within the existing pose budget.

The bomb lies within a few centimetres of the ground in its own idle motion. The viewer raises its joints, target, gaze and hit points by one yalm. Its feet for movement and its shadow stay on the ground. Cindermaw shares that lift. On defeat both lose the extra yalm over about 0.45 seconds as the fall plays. They hover again when they return. The timing is a local choice.

The placements, stats, labels and encounter rules are local choices. The pack adds bodies 10 through 13 after the cane. Bomb and jellyfish have a two-part fall. The jellyfish has one ordinary attack, used in both slots. Older packs skip the new beasts.

## Optional stamina

Start → Configuration → Stamina. This works with either HUD. Off gives the usual auto-attack. On gives manual normal attacks. With an enemy selected, press ✕ to draw. Wait for the draw, step into reach and tap ✕ for each blow. It goes on release. Attack sits just before the first equipped action. Use → to reach the skills, ← from the first to return. The extra command takes no saved slot. Companion timing stays the same. Enemies answer sooner with Stamina on.

### What to try

- Tap ✕ on Attack for a free hit. Three ordinary hits earn enough TP for True Thrust or Fast Blade. At 0.6 s the pad pulses for a free strong strike. At 1.2 s a second pulse means a heavy strike is ready. It spends one slice and can interrupt a bite. With none, release for a strong hit or wait for a slice.
- The hold counts when his hands are free. He walks while preparing. ○, taking a hit, moving the cursor or losing the target cancels it. Drawing, opening the bar or settling a party choice never prepares a blow.
- With Stamina on, drawing the weapon stops autorun. Press or hold L1 to guard even before a foe turns angry. With the weapon away or Stamina off, L1 toggles autorun. A held press keeps its meaning until released. For every class, raising the guard spends one blue slice and restarts the shield refill, which waits while the guard is up. Orange slices are unaffected. A refused press costs nothing. The first frontal blow within 0.45 s costs nothing more. At equal levels a parry stops 25% of the damage and a ready shield stops 40% and opens Phalanx. Compare the blocking shield or parrying weapon to the foe. Add one percentage point per level ahead or subtract one per level behind, up to five points either way. Unknown gear gets the equal-level rate. The weapon’s guard goes up on the press, from its fourth frame as the first three hardly move. It stays up for 0.45 s after a tap and as long as L1 is held otherwise. A later frontal blow takes another slice. A held guard stops 10% with a weapon or 20% with a shield, with the same level adjustment. With none left it is still softened and breaks the guard. Once the good moment is over, holding also takes a slice a second (`Stamina::Drain`). With none left at the end of a second the guard drops, and L1 has to be pressed again. From three slices that is 3.45 s without a blow. He cannot strike behind it and walks slowly. The guard may break off the recovery of a swing. During the swing itself it waits for the contact, for 0.4 s after a tap or as long as L1 is held. A blow sends him into the second clip, the recoil, at contact. He stands still for its first 0.3 s, as only his upper body shows it while he moves. He lowers it by going back through the first clip at four fifths of its speed, also after a recoil. cbbm_grdNid_3 of the game takes a second and is not used. A gladiator raises his left arm with a shield and parries with the sword when the off hand is empty. There is no separate guard cooldown.
- True Thrust, Fast Blade and Feint take one orange slice and rest for 3 s. Vorpal Thrust and Savage Blade take two and rest for 5 s. Heavy Thrust takes all three and rests for 8 s. The three slices are shared across rows. All orange weapon skills wait for the same timer, even with spare slices. Orange slices return one at a time every 4.25 s, independently of the recast. Each orange spend restarts the refill. True Thrust followed by Vorpal Thrust at 3 s leaves none. Without bonuses the next slice comes at 7.25 s and the next weapon skill can start at 8 s if one slice is enough. Critical hits restore one missing orange slice. A kill fills both hands but leaves the timer running. Spells, medicines, Rampart, Blood for Blood and Cleric Stance are free of stamina. Phalanx and Aegis Boon each take one blue slice. TP, HP, MP, timing and equipment checks still apply.
- The gold cue runs the large motor at 150 for 200 ms and the small one for 120 ms, also in the middle of a swing, where the shield stays blue. Pressing L1 ends it, so that the blow stands out. A successful L1 guard plays the Hoplon impact and pulses both motors. The small motor runs for 100 ms and the large one at 210 for 150 ms. For nine animation frames the hit ring, glow and core flash gold at contact. The HUD shield also flashes so the camera can be behind him. A fatal hit keeps the usual fall effect. The damage number remains.
- A blue slice returns in 1.65 s. With Stamina on there is no passive block. For 30 s Aegis Boon extends both the gold cue and the guard window to 0.6 s. With Stamina off the old passive chance goes from 20% to 70%. Its own recast is 60 s. A block opens Phalanx for 8 s. It costs 250 TP and has a 5 s recast. The small strips show those separate timers. Passive blocks cost no blue slices.
- Try True Thrust then Vorpal Thrust, or Fast Blade then Savage Blade. During the eight-second combo the second costs half the listed TP. Plain blows can build TP in between without ending or extending the window. The bar and tip show the current cost. Stamina off keeps the original TP costs.

These are local choices. The two switches are independent. The old auto-attack game has no held attacks or timed guard.

### Finding Old Stumpfoot

From the Cedarwood stand at (591.125, −4.125), go about 44 yalms east and four north. Old Stumpfoot roams within about eight yalms of (635, −8). He is the level 14 dodo and stays peaceful until hit. His home is 68 yalms from the centre of the 30-yalm guildleve circle. The old spot at (688, −96) had holes in the ground cells within his surroundings. The new spot has continuous ground within eleven yalms. On the Mac, work/scratch/guard/walk.cpp checked the straight approach in 300 steps and 72 radial paths out to ten yalms using the Lower La Noscea walls pack. The floor and clearance checks passed.

### Enemy timing with Stamina on

Watch the shield behind Attack. Blue gives up to 0.30 s of notice. Press L1 when it flashes gold. The earliest incoming hit takes priority. The cue checks facing, reach, aim and blue slices. In the middle of his own blow it stays blue. It goes out while the guard is up. Attacks aimed at K'rhesa alone give no cue. Tail Chase can hit both of you. Contact is tested at the moment of impact within the frame, before the guard window ticks down.

Ordinary attacks land at the frame of their own species (`BeastBlow` in feedback.h). Before, every one landed at the dodo's 19 or 27. Frames at 30 a second, first and second attack:

| Beast | Contact | Call | Strike sound |
| --- | --- | --- | --- |
| Dodo | 20, 24 | 17, 15 | 18, 18 |
| Sea puk | 18, 19 | 6, 9 | 15, 17 |
| Yarzon | 29, 27 | 19, 14 | 23, 24 |
| Buzzard | 20, 24 | 0, 0 | 7, 3 |
| Bomb | 21, 15 | 16, 7 | 16, 7 |
| Aldgoat | 30, 29 | 26, 24 | 26, 24 |
| Rock crab | 30, 29 | 26, 15 | 27, 27 |
| Jellyfish | 30, 30 | 13, 13 | 24, 24 |

Named specials and the dodo's headbutt and leap keep their frames. The bomb's second attack gives 0.5 s, less than the whole blue glow.

**How often a guard catches.** On the Mac, work/scratch/holdguard/pad.py let a made-up player answer the cue after 0.23 to 0.43 s, 1500 dodo attacks a row at 30 Hz, with the real battle.h and a stand-in world. Old is the 0.32 s window that needed free hands. The rest were hit or evaded. Real hands will do worse.

| He answers | Old | Now |
| --- | --- | --- |
| Gold, standing | 6% | 94% |
| Gold, while attacking | 3% | 80% |
| Blue, standing | 99% | 99% |
| Blue, while attacking | 52% | 100% |

The first attack can start after 0.45 to 0.85 s, once the beast has finished drawing, turned and come within reach. Ordinary attacks aim for 2.45 to 2.85 s between starts. A special leaves 3.6 s until the next start. These clocks run during the motion and during daze. After a complete motion the beast always rests at least 0.45 s. The old 4.2 s wait after the motion still applies with Stamina off.

A hit still flashes during a windup. A fully charged swing that lands before contact can stop the attack. After an interruption the beast resists another heavy until a strike reaches its contact frame, even if Johnny dodges. A successful daze can still stop it for four seconds. A killing blow always wins. The animation speed, damage per hit and player controls stay the same.

On the Mac, work/scratch/counter/compare.cpp repeated the free attack trial at 30 Hz with the same 400 seeds per class. Counting attacks that took HP from Johnny, mixed lancer fights went from 0.36 to 1.67 hits, gladiator from 0.78 to 2.07 and conjurer from 1.66 to 3.08. All three won all 400 against the dodo. The Stamina off results matched the earlier run. In a separate close-range trial against level 14 Old Stumpfoot, a level 12 solo conjurer won 57 of 400 without healing and 400 of 400 trying Cure below 65% HP. These trials use a stand-in world and no manual guard.

### Early reference and timing

[Patch 1.18](https://forum.square-enix.com/ffxiv/threads/17007) replaced stamina and manual normal attacks with auto-attack. A [2010 guide preserved on Lowyat](https://forum.lowyat.net/topic/1554742/%2B2000) describes independent weapon and shield gauges. [4Gamer’s beta report](https://document.4gamer.net/games/092/G009287/20100630075/) describes about two seconds between sword attacks and illustrates five slashes or eight stabs. [Gamer Escape at E3](https://gamerescape.com/2010/06/16/e3-wrap-up-day-1/) estimated a 30 second refill from empty and described a cost marker. These are early observations from different builds. They do not identify the exact version of the screenshots.

The screenshots are from the alpha, which worked differently from the reports above. [4Gamer](https://www.4gamer.net/games/092/G009287/20100713064/) says the alpha had an action gauge and a separate effect gauge, which the beta made into one. [GAME Watch](https://game.watch.impress.co.jp/docs/news/360223.html) played it. The alpha's times come from [a recording of it](https://www.youtube.com/watch?v=-6oiev4WTuc), read picture by picture on January 1, 2027. ps3/stamina.h began as a copy of that. Fred found it slow to play. Then the gauge held three actions and the steps were only a bonus, which grew while the gauge was full. In a fight it hardly ever is, so they stayed away, and two things in three pieces said different things. Now a piece is one unit of stamina. The idea of the alpha stays: act fast, or hold back for a stronger action.

| What | Here | In the alpha, and where that is from |
| --- | --- | --- |
| The action gauge | fills by itself and becomes a slice when it is full, then begins again. With three slices it stays full | It had to be full and was empty after one action. Recording and reports |
| Time to fill | 4.25 s per orange slice, 1.65 s per blue slice | 4.25 s in the recording, two stretches. 7.2 s while weakened after a raise, which the viewer does not have |
| The slices round the ring | three at most per hand. Spending any number restarts the refill on that hand. Spells leave both running | An effect gauge of three steps, 2.4 s each, gone with the action. Some stretches with a full gauge show no step, and some show them during a held spell. Fred's picture of Circle Slash has one dim step left beside a full gauge |
| What holding back is worth | Spending from three or two slices gives 20% or 10% more damage. A charged heavy from three also earns 15% more TP. No extra misses | Ours. The reports only say stronger and less accurate |
| What a good fight gives back | a slice for a critical hit, all three for a beast that he fells himself | Ours |
| A plain blow | tap, strong and heavy do 0.5, 1 and 1.6 times an automatic blow before bonuses. They earn 334, 500 and 667 TP | Ours |
| The shield's own | shared by Guard on every class, Phalanx and Aegis Boon | It has its own strip and steps in the pictures. Times and the choice of actions are ours |
| Spells | cost no slices. Both hands refill while casting | The cast bar stands in the gauge's place there. In the alpha a finished spell waited for a second press. Here it goes off by itself |

**When the next action may begin.** The gauge was only half of why it felt slow. A skill's motion has 110 frames and a plain blow's 34 to 39. A plain blow waited for the end of either, and for the end of a hit that he took. Now, with Stamina on only, the next may begin 6 frames after a tap lands, 9 after a held blow, 10 and its delay after a skill, 8 after a spell, 0.7 s after a stance and 0.6 s after drawing (`Battle::recovery`). He may also walk then. The motions keep their speed, the next one takes over.

**A moment too early** counts. Up to 0.6 s before it can go off a press is kept and the ring of the action glows (`Play::ask`, `due`). ○ takes it back. Earlier than that he hears that it is refused and nothing is kept. If it was for want of a slice the gauge's frame flashes red. What else is missing, such as TP or reach, he hears at once.

**Weapon skills with enough TP.** On the Mac at 30, 60 and 120 Hz, a minute from full pressing as soon as both timers allowed gave 15 True Thrusts, 8 Vorpal Thrusts or 5 Heavy Thrusts. Returning all spent slices at recast gave 20, 12 or 8. Alternating True and Vorpal gave 10 instead of 16. These are stamina rules alone, without critical hits, kills or other actions.

**Free attack trial before the enemy timing change.** On the Mac, work/scratch/tactile/compare.cpp ran the rules at 30 Hz against a level 11 dodo. Each level 12 class fought alone 400 times per choice, using a stand-in world. Each won every time. The mixed run tries available skills first and taps between them. The conjurer uses Stone and Aero. No holds, guard or medicine. These times only compare the rules.

| Class | Taps only | Mixed |
| --- | --- | --- |
| Lancer | 12.9 s | 6.8 s |
| Gladiator | 13.9 s | 9.8 s |
| Conjurer | 13.9 s | 11.9 s |

### Earlier trials with paid taps

Measured on the Mac with the whole of battle.h round a stand-in world (work/scratch/claude-slices/fights.cpp), a lancer of level 12 alone against a dodo of level 11, 400 fights each, pressing as soon as anything goes:

| | One action every | Longest wait | The fight | HP it costs him |
| --- | --- | --- | --- | --- |
| Stamina off, his own blows and every skill | | | 16.0 s | 16% |
| Full gauge for an action, 3.2 s | 3.8 s | 6.4 s | 23.0 s | 19% |
| Three actions in the gauge, steps apart | 1.1 s | 1.5 s | 9.8 s | 15% |
| Slices, the gauge kept after the last one | 1.0 s | 1.4 s | 9.2 s | 15% |
| One slice for every action, pressing at once | 1.2 s | 1.5 s | 10.3 s | 16% |
| One slice for every action, always waiting for all three | 1.4 s | 4.3 s | 10.5 s | 15% |
| Hybrid, pressing at once | 0.98 s | 1.42 s | 8.4 s | 14% |
| Hybrid, waiting for three after empty | 1.24 s | 3.77 s | 10.0 s | 15% |
| 1.65 s, keeping progress when going from two slices to one | 1.17 s | 1.65 s | 10.1 s | 15% |
| Earlier, 1.65 s from each spend, pressing at once | 1.18 s | 1.66 s | 10.2 s | 15% |
| Trial at 1.8 s per slice, pressing at once | 1.22 s | 1.78 s | 10.5 s | 15% |

Rechecked the 1.65 s setting with the viewer's battle rules at 30 Hz on the Mac. With a fresh timer on each spend (work/scratch/refill/fights.cpp), the lancer averaged 10.2 s, the gladiator 13.6 s and the conjurer 16.9 s, alone and pressing at once. Each won 400 of 400. An uninterrupted refill from empty takes 4.95 s. At 30 Hz the first slice arrives on frame 50, at 60 Hz on frame 99. A critical hit can bring it back earlier.

The earlier hybrid and trial rows use work/scratch/hybrid/fights.cpp on the Mac. Automatic taps only, no holds or timed guards. At 1.5 s per slice, the gladiator pressing at once took 12.1 s against 29.3 s off, the conjurer 16.6 s against 19.5 s. These are simulated fights. Test by hand before changing the refill rate.

**Why every spend restarts the refill.** At 30, 60 and 120 Hz, Attack followed 1.60 s later by True Thrust spent two slices. The old strip was already 97% full when the second blow started. A tenth of a second later he had two slices again. With the restart he has one and the strip is 6% full (work/scratch/refill/pad.py). A press kept for later spends only when the blow starts. A refused press changes nothing.

**Earlier trials with the last slice.** At first what was on its way stayed then too. When a lancer of level 50 ran out for the first time with his skills, the gauge was 87% full on average, and he struck again after 0.85 s, which is as long as the blow itself takes. Fred noticed that nothing stopped him. Clearing the gauge made it a full 1.5 s then (work/scratch/claude-slices/last.cpp). That wait was later 1.65 s. A critical hit can give a slice back early. There was a second reason: a press that was kept took the new slice in the same picture in which it came, so that it was never drawn. Of 44 blows in a minute 36 went off with no slice to see. Now it is seen to drift off (`Beat::follow`).

A stopped spell costs nothing. Recast, TP, MP, range and equipment checks still apply. Putting the weapon away changes nothing. The option is independent of Alpha HUD. The Mac check in ps3/desk/stamina.cpp covers the rules at 30, 60 and 120 Hz.

## Equipment

The weapon makes the class, see [equipment](equipment.md) for the gladiator and how to add another one. This page is about the lancer and what all of them share.

## Room to fight

At 5:58.85 in Fred’s recording the lancer and marmot are about one standing lancer height apart across the picture, centre to centre. By 6:00.8 the gap looks closer to half a height. The camera turns and the marmot moves. This gives no exact scale for a dodo.

The lancer stops approaching within spear reach. A living dodo and a person leave 0.8 m between their circles even when the stick stays forward. Both use Person::apart. The dodo stops chasing at a gap of 1 m and follows again past 1.25 m. Spear and bite ranges still count from the circles. Fallen birds let him through.

## Files of the game

- A dodo is `client/chara/mon/m032`: 58 joints, one model, and three sets of pictures (`top_tex2/0000` lesser, `0001`, `0002` fat). What one can see through of its feathers stands in the red of the `_s` picture, and how much it shines in the green.
- Its motions lie in `act/emp_emp`: `bid/base/0000` for standing, walking and running in peace (`cbnm`) and in anger (`cbbm`), getting angry (`activ`), being hit and falling; `btl/base/0001` for its two bites, each in two halves; `wss/base/0001` to `0008` for what it does now and then.
- The spear is the Bone Harpoon of Fred's recording: `client/chara/wep/w161`, clothes `e001`. Its parts `atr_tv_a`, `b` and `c` (another blade and feathers) are left out: the recording shows three pieces of bone and no feathers. It hangs on the joint `n_buki_l`. That joint is in the front hand and moves with the motion, also while the spear is drawn. The shaft lies along its second axis, and the hand behind is on it by itself: at most 3.3 cm off in the stance of all nine bodies (`tools/contacts.py`). Until December 31 we hung it on `n_buki_r`, the hand behind, and turned it towards the other one. So he held it near the tip.
- How large it is: made for c001, for the others by how far apart the hands are in the stance (0.65 m for c001). That gives 0.55 for a Lalafell. Three pictures of the recording say 0.51 to 0.59. For the other peoples it is the same rule, not checked.
- How somebody moves with a spear lies in `client/chara/pc/cNNN/act/2sp_emp` for every people: `bid` stance, battle run with its own start and stop, turning, drawing and putting away; `atk` three plain blows; `wsc/0001` and `0002` the slash and the thrust of the skills; `em1/2001` a cheer, which only some have.
- The joints for a weapon on the back (`j_buki_sebo_l` and `_r`) hold it by a rule that is known by now, see [equipment](equipment.md). It was not when this was made, so the way it hangs there follows Fred's recording: slantwise, the blade over the right shoulder, a sixth longer than he is tall.

`tools/fight.py` puts all of it into `work/fight.chr` (7.7 MB).

## How it is done here

- **Two manners.** Every body can stand, start, run, stop and turn. Who carries a weapon has a second set of these. The feet are watched in both, so nobody slides (see `motion.md`).
- **Acts.** A blow, a bite, a hit taken lie over whatever the legs do. While he runs only the upper body does them, and with a skill he stands still until it has landed. From one thing to the next the last pose fades out within an eighth of a second.
- **When a blow lands.** Plain attacks land at frames 13, 13 and 11, where tools/contacts.py measures the furthest reach. A skill lands when its schedule calls the target: 38, 30, 32 and 30. Dodos use 19 for the first bite and 27 for the others. These are visual cues used for the rules here. They do not tell us the original server timing.
- **Beasts stand among the people** of the crowd, so aiming, names, drawing and bumping into them needed nothing new. A dodo walks about within 8 m of its home, follows whoever hit it for 45 m, and then goes home and is well again. One that has fallen lies there, fades, and is back after 45 s if nobody stands there.
- **His level is his own.** Level and experience are kept in `settings.txt` and grow with every dodo. Nothing leaves the console.

## Guildleves

How to make another one: [making guildleves](making-guildleves.md).

`ps3/leve.h` has the rules and a table of plates, with seven rows, and knows nothing of beasts. `battle.h` puts the first plate’s six Eggbreaker Dodos around (575, -40) in Lower La Noscea and counts them. `play.h` has the windows. How it goes follows Fred's recording: levemete, plate, difficulty, 30 minutes, a count, the reward. What it is about, whom it is for and what it pays is ours.

- It can be begun within 58 m of that place. The stand in Cedarwood is within it. Levels 10, 12 and 14 pay 240, 360 and 480 gil and 900, 1,350 and 1,800 experience, and 100 gil more if done within five minutes.
The three other dodo hunts use the same 30 m circle, 58 m starting distance and 30 minute limit. Pay below is for level 10, before experience from each kill. Levels 12 and 14 add half the base pay per step. The time bonus is 80 gil. These times still need a play-through.

| Plate | Marked beasts | Gil | Experience | Bonus within |
| --- | --- | --- | --- | --- |
| Seed Money | 4 lesser dodos | 140 | 500 | 90 s |
| A Toll in Fish | 5 dodos | 220 | 750 | 120 s |
| Against the Grain | 3 fat dodos | 200 | 650 | 105 s |

The three new hunts use the same clearing and level choices. Only the marked beasts appear for these jobs. Each has two ordinary attacks. The dodos keep their headbutt and leap. The other beasts have their own specials below. The bonus is 100 gil. Pay increases by half the base amount per step.

| Plate | Targets | HP each at 10 | Hit | EXP per kill | Gil | EXP on completion | Bonus within |
| --- | --- | --- | --- | --- | --- | --- | --- |
| A Puk Too Far | 5 sea puks | 200 | 16 | 140 | 210 | 750 | 120 s |
| Eight Legs Too Many | 4 yarzon scavengers | 285 | 21 | 200 | 230 | 800 | 120 s |
| Death from Above | 6 nestling buzzards | 185 | 16 | 130 | 240 | 900 | 150 s |

On the first hit a beast becomes angry. On its next step it changes stance. Neither the sea puk nor the yarzon has the pair of foot roles that `Body::feet` needs. Both the motion and standing foot samples are empty. `Manner::soled` now returns a zero pose in that case, before wrapping the frame by the sample count. The usual standing fallback still applies to bodies with feet.

The new models use 512 px normals and gloss. From the Mac packs, pictures add 2,009,472 bytes. With indices and vertex colours and coordinates, the extra video memory comes to 2.21 MiB before allocator overhead. None increases the largest pose at any distance. Check Limsa on hardware.

- When time is up, or he leaves the map, it has failed, and he may begin again with the same plate. If he falls, he keeps what he has done.
- A plate that is taken is kept in `settings.txt` (`leve`, its row counted from 1), one that runs is kept as taken. `gil` and `leves` (how many are done) are there too.

**K'rhesa Volh** is one of the crowd with a mind of her own (`Battle::Ally`). She follows, draws when he does, hits what he hits, and uses a stronger thrust now and then. A beast goes for whoever hurt it more, and her thrusts count double for that. If she falls she gets up when the fight is over. If a ledge keeps her from a fight for 2.5 seconds she turns up beside him. She is always drawn at full detail, because only that body has learnt to hold a spear.

**Defense.** Every piece of gear has some (8, 18, 7, 12, 9, 3, together 57). Damage is multiplied by 157 / (100 + defense), so fully dressed all is as it was. Ours.

Eggs for Cedarwood was played on the Mac with the real maps and bodies, by a program that walks up and uses every skill: with her 127 to 225 seconds, alone 136 to 263, won all six times. Alone at level 14 he came down to 97 HP. Whether it is too easy is for Fred to say.

Check: `c++ -std=gnu++17 -O2 ps3/desk/leve.cpp -o work/scratch/leve-check && work/scratch/leve-check`. The self test in the viewer plays every plate in Lower La Noscea; look for `a guildleve:` in the log.

## Selecting a target

With the weapon put away, ✕ chooses whoever is near and in front, and a second ✕ talks to people and draws against a beast. On K'rhesa or himself it opens the bar and leaves the weapon where it is. To talk to her there is the first row of the menu. ← and → go through the people in the order of the screen. ↑ and ↓ browse the party, and ✕ on the marked one opens the bar at once. R3 cannot lock onto himself. They do that whatever stands on the bar.

With the weapon equipped but put away, the bar allows actions that need no enemy (Armoury::Alone). Cure and Protect finish even if ○ closes the bar. Drawing interrupts the cast. An attack cannot pick up an old enemy while the weapon is away.

Closing the bar hides it on either HUD. TP stays, and so do the action and its gauges as long as the weapon is drawn and somebody is the target or marked. With nobody they fade too (`Play::beside`), but not before an action that is on its way. For an hour the closed bar stayed on the screen with no slot raised, as in the alpha's pictures of a fight. Fred pressed ○, saw nothing happen and took it for an old build. In the alpha's recording one can hear the bar being closed.

| | Closed | Open |
| --- | --- | --- |
| ←, → | through the beasts, in the order of the screen | along the bar |
| ↑, ↓ | mark one of the party | the same |
| L2 + ↑, ↓ | mark one of the party | go to the closest filled column on the next occupied row |
| ✕ | open the bar on the one that is chosen. If none is, the one in front or else the nearest is marked | act, or make the marked one of the party the target |
| ○ | let go of target, lock and fight, then put the weapon away | close the bar |

- Select an NPC or enemy with ← or →. Holding R2 locks on the confirmed target with either weapon stance. The lock has no distance check of its own. Releasing frees the camera and keeps the target. R3 still toggles a lasting lock. Three arrows show a lock from either button. Release both locks and the crescents return, even when the beast is still engaged.
- With no target, R3 or holding R2 for 0.15 s selects and locks the nearest living enemy attacking Johnny within 50 yalms, even behind him. It leaves peaceful beasts and those chasing K'rhesa alone. It never starts a swing. A party mark or Cure choice blocks this search. Tapping R2 centres once. Without an attacker, a hold centres once and waits for release.
- Choosing a beast and ✕ with the weapon away draws and opens the bar. So does R1 with somebody chosen.
- Nothing is struck that was not marked before. In a fight the fight goes along when ✕ opens the bar on another beast.
- **Healing her in a fight:** ↓, ✕, → to Cure, ✕. Once the spell begins he is back at the beast that he fights, and the camera locks again if R3 was set. ↓, → to Cure, ✕ does it too, without leaving the beast at all: on Cure ✕ casts on whoever is marked.
- With nobody of the party marked or chosen, Cure asks. ✕ marks whoever needs it more, with the turning crescents and the name in gold. Until ✕ casts it or ○ takes it back all four arrows go between the two, and none of them moves the bar. If he is alone, ✕ casts at once.
- An attack while one of the party is the target goes to the beast that he fights, and he is back there. If he fights none, he is told so. Until January 1 it took the beast in front without a word.
- One of the party stays the target when the camera does not see them. Until January 1 that was 1.5 s, as for a beast.
- The weapon goes away by itself 9 s after the last fight, but not within 9 s of a press or an R2 lock and never while Cure asks.
- When the target falls, the nearest beast that is already after him comes next, and the bar stays open. Beasts that mind their own business are left alone. If there is none the bar closes.
- ○ first takes back what is marked, asked or pressed too early. The place on the bar stays.

With Stamina off ✕ on a beast begins his own blows, as before, and the next ones are the skill. This is ours. The original's order of windows is in [retail](retail.md).

## Moving around a target

Engage a dodo, hold R2 or toggle R3 to lock on, then move the stick left, right or back. The stick still follows the camera. The lancer turns towards the opponent and picks a loop relative to it. Near diagonals the last direction wins until the new direction scores 0.1 higher. The nearest foot pose starts the new loop. Toe movement along its axis sets the stride rate. Side and back steps brake directly because the forward stop travels the wrong way. He never runs up to an enemy by himself. Walk into reach with the stick. Too far away, a skill says so and costs nothing. Older fight.chr packs fall back to forward travel.

With Stamina off thrust and slash allow movement in the second clip. After 15 frames of recovery, movement fades out the remaining pose or a ready skill can replace it. Standing still lets it finish. Contact, TP and cooldown checks still apply. See [the client observations](retail.md).

## Impacts and reactions

The light of a hit is the game's own. One hit plays three scenes out of data/15/D9/00/00.DAT at once: how strong, what kind of attack, and with what result. See [the selector](retail.md).

| When | Scenes |
| --- | --- |
| Spear hits | dkpv_l, dkpa_totu, dkdt_norm |
| Sword hits | dkpv_l, dkpa_zan, dkdt_norm |
| Critical | dkpv_crit in place of dkpv_l |
| The last one | dkdt_kill in place of dkdt_norm |
| A dodo's bite | dkpv_l, dkpa_da, dkdt_norm |
| Miss and evade | dmt_sway |

- The game's server said which. That ordinary hits are the large ones comes from the recording: also 4 points of damage on Johnny have the rays (375.75 s). Blunt for bites, and thrust for the blow with the butt, are our choice.
- Skills play them too, over their own schedule: 1, 2, 0 and 6 frames after the target is called (True, Vorpal, Feint, Heavy).
- The number comes 0.1 s after the light, as at 348.13 and 348.23 s.
- `ps3/hits.h` works out the corners. Pictures: colour, size and angle from the file. Some face the eye and some stand in the world, as the file says. The rings are bent flat once by `tools/effects.py`, with the part of the picture they show at frame 3. In the game it goes on moving.
- Lines: number, colours, life, speed, drag, fall, length and widths from the file. **By eye:** how fast they run out, how wide a width of 1 is, how rays fade, and that some rays are fainter.
- There is no trail behind the spear any more. The recording shows none.
- Check: `c++ -std=gnu++17 -O2 ps3/desk/hits.cpp -o work/scratch/hits-check && work/scratch/hits-check work/ui.ui`. It can also draw a hit over a picture. `work/scratch/hit-effects/compare.png` has the recording in rows 1 and 3 and ours below each.

When free to react, both sides use front, back, left or right damage motions. Normal hits preserve a bite already in progress. With Stamina off, skills and critical hits can interrupt it. With Stamina on, see [enemy timing](#enemy-timing-with-stamina-on). A fatal blow goes directly to the fall. See [the selector and cue measurements](retail.md).

## Two hands and the light of a hit

The word at byte 28 in each 128-byte people record in `fight.chr` names `n_buki_l`, which carries the spear. Zero means the hand itself. Nothing is corrected by hand any more. All three plain blows lead with the blade. The sling on the back is where it was. With the new sizes the butt stays 8 cm over the ground on a Lalafell and more than 40 on all others.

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
- `tools/effects.py` reads twelve lancer GTEX pictures into the same 1024 by 928 sheet. After its pixels, VFX4 holds three counts and five target times. Each layer has four words and five floats, the last three an angle. The hits of the section above follow in the same lists, and four sprays of lines behind them. Each of the 5320 samples has ten floats for RGBA, two scales, three offsets and rotation, followed by the sprite number. All of it stays in main memory. Layers start separately, including the second True Thrust flash at 41.5. Blood for Blood can keep playing during the next attack.

Fred's recording around 5:47 to 5:49 shows the diagonal guard and a brief gold burst for a plain attack. The viewer borrows the True Thrust hit for that burst. The tooltips change but the log does not confirm a cast of either thrust there. The self test saves the last contact of each kind as `test-lower-la-noscea-skill-N.ppm`. 0 to 3 follow the table. 5 is a plain blow. Blood for Blood has no target hit. The test also saves surviving skill hits three frames later as `test-lower-la-noscea-light-N.ppm`.

## Combat feedback, December 31

The second attack and every third attack after it can be a special. The move name and a filling bar appear before contact. Other than Tail Chase these hit the current opponent. The two puks next to one another in the list start with different moves, then alternate. An older fight.chr without the special clips falls back to ordinary attacks.

| Beast | Move | Contact frame at 30 Hz | Reach from the edge of the body |
| --- | --- | --- | --- |
| Sea puk | Backflip | 30 | 1.9 m |
| Sea puk | Tail Chase | 17 | 6 m all round, can hit both party members |
| Yarzon scavenger | Corrosive Spit | 32 | 5 m, within 0.38 radians either side |
| Nestling buzzard | Wing Cutter | 30 | 3 m, within 0.72 radians either side |

Damage uses the strong attack rule. Distance and angle are checked at contact. Spit deals direct damage only. The timing, reach and damage here are local choices. Run `c++ -std=gnu++17 ps3/desk/feedback.cpp -o work/scratch/feedback && work/scratch/feedback` for timing and range checks.

## When a hunt starts

For the first three seconds the marked beasts leave Johnny alone unless attacked. Once visible they notice him within 7 m horizontally and 3 m vertically. Where collision data is loaded, a solid wall between the two blocks detection. They give warning, pursue, choose between the two fighters by damage, and go home beyond 45 m from their starting place. Ordinary dodos still wait for a blow. These distances are our choices. Try approaching two marked beasts together and check that both can break off.

## Thaumaturge

Equip the Weathered Scepter in Gear → Main Hand. Thunder takes 2 seconds and costs 75 MP. Blizzard and Fire take 3 seconds and cost 90 and 105 MP. All three hit one enemy within 20 yalms. Fire does not yet hit the surrounding area. The order follows the early actions with our usual level 1–5 progression.

Parsimony halves the next attack spell’s MP cost, rounded up. Necrogenesis heals half the HP that spell takes. Both last until used or a class change. They can be used together. Our traits add 8% spell damage at level 8 and reduce attack spell costs by 5 MP before Parsimony at 12. On disk Q through U still mean medicines. V through Z hold the new actions.

## Conjurer

The [Weathered Cane](equipment.md) gives a 20 yalm spell range. MP is spent when the cast finishes. Putting the cane away interrupts a cast. The cooldown starts on pressing the button. The cane still strikes at close range.

Our rules give 157 MP, returning 6 a second in combat and 16 otherwise. Cure restores 8 HP per level. Cleric Stance halves that and adds a quarter to attack spell damage. Protect lasts five minutes and reaches companions within eight yalms. Changing class clears both effects.

For whom Cure is stands under [Selecting a target](#selecting-a-target). This also works for borrowed Cure. The automatic lower-HP rule remains for scripted calls. K'rhesa must be present, standing and within 20 yalms. If she becomes unavailable before release the cast fails without spending MP.

For flat attack layers only, multiply the projected size by 1.8 and cap the unit at 300 pixels before applying each layer’s size curves. Other lights keep the 230 pixel unit cap. This compensates for missing spread in the projected effects.

`spellfit.h` fits that to whoever is hit. The light hangs in the middle of the body and used to come 0.85 m towards the eye, whatever the body. An aldgoat reaches 1.67 m from its middle and a rock crab 1.97, so the light stayed inside them. Now it comes as far as the body reaches plus 0.15 m, and never less than 0.85. `Body::round` is that reach, the 97th percentile over the corners at rest, found when the body is loaded. When he stands in front, the light stays behind him unless that would be less than 0.85 m. It also grows with the larger of height and width over the 1.46 m of a dodo, up to 1.8 times, and the cap with it up to 420 pixels. A dodo keeps its size. Both limits are by eye. `desk/spellfit.cpp` checks the numbers.

Hits on a foe and the lancer's skills come forward by the same rule. They grow by the square root of it, up to 1.34 times, as they were right on a dodo. Their sprays grow with them. What hits him or his companion stays as it was. Right inside the reach of an aldgoat, 1.5 m from its middle, part of the light is still hidden, as it must not lie over the player.

Offensive spells play their own target layers and sound on a valid hit, including when borrowed. They omit the shared physical flash and pain call. Death still plays the fall.

The five Conjurer sets follow the eight shared hits in VFX4. At release Stone and Aero stay at impact. Cure and Cleric Stance follow the recipient. Protect appears on the caster and on K'rhesa within the same 8 yalms as the damage reduction. Their clocks are separate from the lancer sounds.

Fire, Thunder, Cure and Protect draw their main meshes in three dimensions. VFX4 follows the sprays with a mesh count. Each mesh gives the layer index, vertex and triangle counts, facing flag, positions and colours, triangle indices, then depth scale, two turns and a UV pair per vertex at each half frame. The third turn is in the layer samples. The UI sheet stays 1024 by 928. Use the matching viewer and ui.ui together.

The mesh uses the three scale curves directly. Attack meshes still grow with the body. Close up, the limits above still apply. Each triangle takes one square of the UI buffer. Its last corner is repeated so the second triangle has no area. One additive pass bounds the cost. The remaining flat glows, flashes and particles keep their own brightness rules.

Channel 54 sets the number of children we start over time. Stone alternates its two debris pictures. Aero repeats its wind and debris, Blizzard cycles its ice sheet four times. The placement around the emitter, the way we share the brightness between simultaneous copies and the distortion at vertices are approximations. See retail.md for measurements.

The cast sound begins at frame 10. Fire starts its target schedule one frame after release. The foe can flinch 13 frames after Stone, 10 after Thunder, 8 after Fire and 1 after Blizzard. Aero reacts at release. A new bite, death or leaving combat takes precedence. The number keeps its further 0.1 s delay. HP, death and vibration still follow the battle rules at release.

## Medicines

In Actions & Traits go left or right to Items. Choose a bottle with ✕ and place it on any row. A bottle on the bar can be removed with ✕. No additional action slot is needed. The initial kit holds five Potions, two Hi-Potions, three Ethers, two Hi-Ethers and one Elixir. The first four restore 30% or 60% of maximum HP or MP respectively. Elixir restores half of both. All affect only Johnny. Using one takes half a second of recovery and starts a common 20 s recast. A use with no effect spends nothing. Counts carry between classes and saves. A successful guildleve replenishes the kit.

With the bar open a medicine takes priority over a party highlight. The enemy stays selected. A press with up to one second of recovery remaining waits for free hands. Circle cancels the request. Stock and need are checked again before drinking. A held guard or active medicine recast refuses the press. The 20 s timer and stock change only on use.

## Additional actions

Each class now learns its five actions at levels 1 through 5 with either stamina setting. Existing levels and experience stay as they were. The numbers at the top are historical references.

All 30 places are open. Copies share recasts and stock. If all places are full, a new class action takes the last duplicate. Learn a skill on its own class first. Phalanx, Aegis Boon, Cleric Stance, Parsimony and Necrogenesis stay on their classes. The two fighting classes can share their other weapon skills. All four can use Blood for Blood, Rampart, Stone, Cure, Aero, Protect, Thunder, Blizzard and Fire. A borrowed spell uses its own timer, MP, sound and light without a cane motion. A borrowed weapon skill uses the held weapon’s motions. Moving a skill keeps its recast.

The level 8 and 12 traits work only on their own class. These effects are our interpretation of the earlier tables. Lancer gets 8% more physical damage and then 5% more TP per ordinary hit. Gladiator gets 8 Defense and then shares Rampart within eight yalms. Conjurer gains 8 HP per Cure before stance adjustments and then Protect reduces damage by 33% instead of 25%. Protect and Rampart have separate clocks and do not stack. Removing the shield disables blocks, Phalanx and Aegis Boon.
