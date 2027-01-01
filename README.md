# FFXIV 1.23b on PS3

A new client for the original FINAL FANTASY XIV, for one player offline, with AI companions. It reads the files of your own 1.23b install. Square Enix's program does not run on the PS3, and nothing here is translated from it.

Started December 29, 2026. So far it is five maps to walk around in, four kinds of beast to fight, and seven Cedarwood guildleves with a companion, with no server and no sign-in. See [the 1.23b comparisons](docs/retail.md) for the offline reference workflow.

**New here?** [Getting started](docs/getting-started.md) says what you need to bring, first of all your own 1.23b install, and how to build it. Agents such as Codex and Claude Code find their rules in [AGENTS.md](AGENTS.md).

## Use it

| Open | What it does |
| --- | --- |
| `mac/index.html` | Fly through the maps in a browser on the Mac. Mouse and W A S D, or a gamepad. |
| `Test PS3 Viewer.command` | Builds the PS3 viewer and lets it draw two spots of every map, him, the people, and the sky at four hours of a day in RPCS3. It closes by itself. Results go to `work/results`. |
| `Fly in PS3 Viewer.command` | Start in Limsa Lominsa. Press Start, choose Teleport, then move down one row to Lower La Noscea and press ✕. Its log goes to `work/results/walk.log`. |
| `Send Viewer to PS3.command` | Builds it for your real PS3 and sends it over webMAN. The first time as a package to install, after that only what changed. The title is `1.23b Map Viewer` (XIVV00001). It times some views first, about five minutes, or press START to skip that. Then you can walk, fight and fly. |
| `Get PS3 Results.command` | Brings its log and test pictures from the PS3 to `work/results/console`. |
| `Start Version History.command` | Starts a history of the code and the notes with git, on this Mac only. It shows what would go in and asks first. |

Three work on this by turns: Fred, Claude and Codex. `AGENTS.md` says how, `docs/worklog.md` where things stand, and `docs/working-together.md` is the page for Fred.

On the PS3 and in RPCS3:

| Control | Walking | Flying |
| --- | --- | --- |
| Left stick | Walk, or run when pushed all the way | Fly |
| Camera at the start | 5.9 m back, aimed near head height. Walls bring it closer | At the map’s first view |
| Right stick | Look around him | Look |
| R2 | Tap to centre once. Hold to lock on a selected NPC or enemy, even with the weapon away. Release keeps the selection and frees the camera unless R3 is set. With no selection, hold for the nearest beast attacking you. If there is none, R2 centres once until released. | Up |
| L2 held | Right stick up and down adjusts zoom. With the action bar open, L2 + ↑ or ↓ changes rows, skipping empty rows and keeping the nearest filled column. | Down |
| L1 | Run on by himself. Either stick steers. Once more, or left stick back: stop | |
| R1 | Take the weapon in the hand, or put it away | Faster |
| ✕ | Weapon put away: choose a visible character by distance and facing. If nobody qualifies, yourself. Press again to talk within 5 m, or to draw against a beast. On K'rhesa or yourself it draws and opens the action bar. Talk to K'rhesa from the first row of the Start menu. | Next spot |
| ✕ | Weapon drawn: open the action bar on the one that is chosen. Bar open: use the chosen action, or make the marked one of the party the target. Cure goes to whoever of the party is marked or chosen, and otherwise asks. | |
| ←, → | Bar open, move within this row and skip gaps. Bar closed: through the beasts. Weapon put away: through everybody in sight, in the order of the screen. While Cure asks for whom, they choose. | |
| ↑, ↓ | Mark yourself or K'rhesa, in a fight too. ✕ confirms and ○ goes back. | |
| R3 | Toggle a lasting lock on a confirmed character other than yourself. With no selection, pick the closest beast attacking you. Releasing R2 keeps this lock. Use the right stick to orbit and adjust height. Party browsing keeps the original target. | |
| ○ | Take back a choice first. Then close the action bar, which goes off the screen. Then let go of target, lock and fight together. Then put the weapon away. | |
| Start | Main Menu | The same |
| △ | The map, as large as the screen | The same |
| □ | Take off | Land him under the eye |
| Select | Everything that lies over the picture, on and off | The same |

In the menus the arrows move, ✕ chooses, ○ goes back and Start closes all of it. **Teleport** goes to the other maps, and to six or so places of the one you are on. **Support Desk** has flying, the time of day, the weather and who you are. **Gear** changes weapons, shield and clothing. **Inventory** lists equipment and medicine counts. **Journal** has the guildleve, and **Party** says whether K'rhesa walks with him. **Actions & Traits** saves three rows per class. On the list, ← and → cycle the classes and Items. Outside combat press ✕ on a skill or medicine and ✕ on its destination. On the bar, ✕ moves a class action or removes a borrowed action or medicine. ○ cancels a move. Left and right skip empty slots in battle. **Configuration** has shadows in three steps (Off, Light, Deep), dark creases, the blur in the distance and of motion, swinging hair and clothes, names, log, round map, the other people, and a number for the pictures a second, and the highest frame rate, 60 or 30. The blur in the distance is off at first. It is kept in `settings.txt` beside the program. What is grey in the Main Menu says what it is waiting for.

Five maps are ready: a mine in Thanalan, Ul'dah, Central Thanalan, Limsa Lominsa and Lower La Noscea. To add one, give it a line in `MAPS` in `tools/maps.py` and run

    python3 tools/maps.py "$HOME/Games/FINAL FANTASY XIV" KEY

That needs Python 3 with numpy and Pillow, and a C and C++ compiler. `work/` and `mac/maps/` hold pictures and models out of the game. Keep them to yourself.

## State

| Part | State |
| --- | --- |
| Reading maps, models, materials and textures | All 287 maps of 1.23b read without an error. 143 of them hold scenery, 144 only effects, sky or sound |
| Mac viewer | Works. Tested in Chrome with all three maps |
| PS3 viewer | **Runs on the console** (December 29, 2026), right in every picture |
| Simpler models for the distance | **On the console**: the heaviest view of Central Thanalan went from 69 to 10 ms of the graphics chip. A turn of the screen is 16.7 ms |
| Speed | **On the console** (December 30, 2026, with shadows, blur and the lists of what is hidden, and the interface): 59.9 pictures a second on nearly all of a walk through Ul'dah with 40 people, 53 to 60 in Central Thanalan. The view over the whole square takes the graphics chip 13.5 ms, where it was 26.7. A turn of the screen is 16.7 ms |
| Room for materials | **On the console**: hidden points found early save 1 to 3 ms, memory in tiles another 1 to 3. Near things first or in any order: no difference |
| Materials | New highlight adjustment awaiting visual and console checks. Fred reports smooth play at 30 fps with a 60 m cutoff in Lower La Noscea. The next test fades layered ground and cliffs from full bumps at 52.5 m to none at 90 m. Other surfaces keep 30 m. Shine, the game's own tints of stone, glass that glows in lamps. **On the console** before the adjustment they cost 2 to 5 ms and look as they should |
| Sky and light | A day of 70 minutes as in Eorzea, by the game's own tables for Thanalan: colours of the sky, sun, moon, stars, **Dalamud as large as in 1.23**, clouds, haze, sunlight, moonlight, and what comes from the sky and the ground. Four kinds of weather, which change in five seconds: fair, clear, overcast, fog. Checked against the pictures of the surroundings that lie in the game, see `docs/sky.md`. **On the console** it costs 0.4 to 1.4 ms. The mine keeps a light of its own, set by eye in `tools/maps.py`, which is less than half as bright since its lamps burn |
| What is hidden | `tools/seen.cpp` works out for every 6 m of ground (16 m in Central Thanalan) what can be seen from there, and the viewer leaves out the rest. In Ul'dah that is 265 of 3,535 places on average, and the view over the square needs 1,004 pieces instead of 6,863. Checked from 2,500 other places: at most a scrap was missing, once in a hundred looks. It holds while the eye is less than 11 m over ground one can walk on. **On the console** it saves 11.4 of 24.3 ms in the first view of Ul'dah |
| Shadows of the world | From the sun by day and the moon by night, 160 m around, fine within 20 m. Nothing that throws one ever moves, so a set of them is made bit by bit over 16 pictures and used again. People walk through them and keep a spot for a shadow of their own, as in FINAL FANTASY XII: Fred's idea, and it is what makes this affordable. See `docs/shadows.md`. **On the console** they cost 3.9 ms in Ul'dah and 7 in Central Thanalan. What is far away looks them up more cheaply now |
| Scenery texture quality | In **Configuration**, press ←, → or ✕. Normal keeps the original filtering. High favours finer colour detail and raises filtering on sloping surfaces from 4× to 8×. Very High goes further with 16×. Try High first and watch for shimmer in the grass while moving. The choice is saved when the menu closes |
| Out of focus | Start → Configuration → Blur in the distance, off at first. The sky and distant ridges now blur together. The client defaults give 25 to 195 m. Strength stays at 0.45 from the recording. The earlier version cost 1.7 ms on the console. [Skyline check](docs/shadows.md#out-of-focus) |
| Motion blur | What goes by is drawn out as by the shutter of a camera. Fred's idea, after the games of that console. It takes the place of the last step of the blur in the distance. See `docs/shadows.md`. **On the console** it costs 1 to 2.5 ms while the view turns. New, and not yet run on a chip: arms, legs, spears and bodies near the camera are drawn out along their own movement |
| Cedarwood hunts | A Puk Too Far (5 sea puks), Eight Legs Too Many (4 yarzon scavengers), Death from Above (6 nestling buzzards). Take one from Idrielle and begin at level 10 in the Journal. The beasts appear only during their hunt. The hunts require the seven-body `fight.chr` and SFX4 `effects.pcm`. Fred confirmed the first-hit fix. Rebuild the fight and effects packs for the new moves and sounds. |
| More Cedarwood guildleves | Seed Money, A Toll in Fish and Against the Grain. Take one from Idrielle and choose level 10, 12 or 14 in the Journal. Rules checked only. |
| First guildleve | "Eggs for Cedarwood": take the plate from Idrielle by the docks of Limsa or in Cedarwood, begin it in the journal, fell six dodos within 30 minutes, be paid. Three levels. K'rhesa Volh walks and fights beside him. Played through and drawn at the desk. **Not yet run in RPCS3 or on the console.** See `docs/battle.md` |
| Actions & Traits | Learn one skill per level from 1 to 5, mix compatible actions and keep three rows of ten per class. A level 11 lancer can borrow two actions. Traits at 8 and 12 apply automatically. See [rules](docs/battle.md#additional-actions). |
| Medicines | The second row starts with five medicines if both spare rows were empty. They share a 20 s cooldown across classes and refill after a successful guildleve. Use ✕ to restore your own HP or MP. |
| Gear | Inventory lists the packed equipment. A gladiator can remove the shield independently. General Attributes on the left, eight slots around the character, equipment and comparisons on the right. Rotate with the right stick. Use the arrows to select a slot and ✕ to choose an item or Remove. Highlight a choice to compare weapon damage and delay or clothing Defense. Only Johnny Carbuncle can change clothes. See [possible item IDs](docs/equipment.md#johnnys-clothing-ids). **Not yet run in RPCS3 or on the console** |
| Deep shadows | Fred's wish: people, beasts and the spear throw shadows of their own shape, three rings instead of two (20, 60 and 180 m), darker shade. Deep also gives shaded surfaces directional sky light. Dark creases soften the ambient occlusion on scenery before characters are drawn. Dodos keep their breast feathers at every distance. See `docs/shadows.md`. **On the console** Deep costs 0.8 to 1.8 ms more than Light, and the creases 3 to 3.5 |
| Limsa Lominsa | The city and its insides together, by day and by night: the docks, the plaza, the Drowning Wench, the guilds, Coral Tower, the market hall. The game's doors open by themselves, so their collision is left out, and twelve gaps in the bridges where moving pieces belong have a floor of their own (`HOLES` in `tools/maps.py`). The airship deck can only be reached with the lift, which does not run yet. It needs 102.5 MB of video memory, the most of all, and the first build for the console had no room for it. That is mended: **on the console** it opened on December 30 and ran at 38 to 42 pictures a second |
| Lower La Noscea | Some 660,000 m² to walk on, from Cedarwood to Bearded Rock, Moraby Bay and the Widow Cliffs, under a sky and a light of its own. The field mask has its own coordinates. Deep gives cooler shade by day and the distant ridges stay sharper. The following timings predate these changes. **On the console** 52 to 60 pictures a second with deep shadows, most of the time 60 |
| Battle footwork | While locked with a drawn weapon, strafe or backpedal facing the enemy. Move or use a ready skill to leave late recovery. [What to check](docs/battle.md). Awaiting play test. |
| Battle effects | The game's own light for hits, critical hits, killing blows and evading, with rays, sparks and rings. Four directional hit reactions. [Timing and limits](docs/battle.md). Awaiting play test. |
| Battle animation | Spear held with both hands, body-specific draw and sheathe, directional hit reactions. [Motion checks](docs/motion.md) passed. Awaiting play test. |
| [Classes](docs/equipment.md) | In Gear → Main Hand, press ✕ to open the list. Choose from Bone Harpoon (lancer), Bronze Gladius and Bronze Hoplon (gladiator), Weathered Cane (conjurer) and empty hands. Each class keeps its level and experience. Conjurer starts at 10 with Stone, Cure, Aero, Protect and Cleric Stance. All five actions have their own effects. With the cane drawn, select Cure with ← or →. Press ✕ to see the recipient, then ↑ or ↓ to change it. Confirm within 20 yalms. The enemy stays selected. Console play-through pending. |
| Fighting | Dodos by Cedarwood, five skills of a lancer, TP, daze, misses, critical hits, experience and levels, by rules of our own (`ps3/battle.h`) with the game's motions, dodos and spear. Spear attacks and bites play at 30 frames a second. Both hands hold the spear as the game's motions have it. Five skills use 23 layers of light with timing, colours and scale from the game. The viewer draws them on flat pictures. Plain blows have the game's own hits as well. The interface follows the fight in Fred's recording. See `docs/battle.md`. **On the console** the rules cost 0.7 ms with ten dodos about. The five skill pictures, turning crescents and three lock markers come from the install. The new bar still needs timing on the PS3 |
| Lamps | The 292 lanterns of Ul'dah, the camps of Central Thanalan and the torches and lanterns of the mine, where the game has them, with walls that keep their light off. In Ul'dah they burn from dusk to dawn, in the mine always. See `docs/lamps.md`. **On the console** |
| Still missing in it | Rain and sandstorm: their tables are read the same way, but the drops and the dust are effects |
| Character | **On the console**: a body with face, hair and clothes stands, walks and runs by the game's own motions. Bending him takes the main processor 0.8 ms. The dyes are ours. The earlier face lighting was checked in RPCS3 in Ul’dah at 10 and 22. The latest eyes were checked on the Mac. Console timing still to check |
| People | Up to 41 besides him (40 in Ul'dah, 12 in Central Thanalan, 6 in the mine; the last number in `MAPS`) stand and talk or walk about, and turn up again further on when he leaves them behind. 21 characters of all nine peoples of 1.0, men and women as the game had them, each with a face, hair and outfit of their own: `CAST` in `tools/chara.py`. One of them is Fred's own Johnny Carbuncle, after his recording. The rest are the same again in other shades. Far ones have a simpler body (from 6, 12 and 28 m) and a new pose only every 2nd (from 12 m) or 4th picture (from 28 m), in turns, as in A Realm Reborn on the PS3: Fred's idea. In the test view of Ul'dah, 26 people in sight, that makes 14 new poses a picture instead of 27. **On the console** they take 5.6 ms instead of 30.6 |
| Collision | The game's own. All 578 collision files of the three maps are read, see `docs/collision.md`. He walks on their triangles, up steps and down, over bridges and under them, slides along walls, and goes round people instead of through them. The eye behind him stays on his side of a wall. The others keep to cells made of the same triangles. **On the console** |
| Action bar | Both layouts slide and fade the row and pulse the gauges beside the target. Menu and bar movement and confirmation use [Fred’s local sounds](docs/sound.md). Try Cure or Protect with a spear or sword for the [casting motions](docs/equipment.md). |
| Stamina | Start → Configuration → Stamina turns on manual attacks. On Attack, tap ✕ for one blow. Hold for 0.6 or 1.2 seconds once ready, then release. ○ cancels. Taps and strong holds are free. A fully charged swing takes one orange slice or falls back to strong at zero. Weapon skills take one to three. Spending restarts that hand’s 1.65 s refill. A spent slice flashes brightly and a returning one glows softly. Shield skills use blue slices. More in hand means more damage. → goes to your skills. [Costs and timing](docs/battle.md#optional-stamina) |
| Cedarwood wildlife | Both HUDs show level and temperament. An exclamation mark means the enemy attacks on sight. Look for aldgoats, rock crabs, bombs and jellyfish. One of three aggressive bosses roams northeast or southwest each visit. See [Fighting](docs/battle.md#cedarwood-wildlife). |
| Old Stumpfoot | From the Cedarwood starting point head east about 44 yalms, slightly north. Look for the big level 14 dodo outside the guildleve grounds. He stays peaceful until attacked. |
| Enemy attacks | With Stamina on, enemies answer sooner and finish their windups through normal hits, criticals and most skills. Interrupt with a charged heavy before contact or a successful daze. After an interrupt, guard with L3 or step clear of the next attack. |
| Guard | With Stamina on and weapon drawn, face the attacker and press L3 when the little shield above it flashes gold. Let your last swing land and recover first. It works even at zero. Catch it to recover a slice. With a shield, try Phalanx straight afterwards. |
| Alpha HUD | Start → Configuration → Alpha HUD. Both options start off. ✕ opens the bar and ○ closes it. The full-width EXP gauge below TP shows your class and level. Both gauges stay when the action row closes. Orange is the main hand, blue the shield. The small bars under skills show recast. On both HUDs the icon glows briefly when its last requirement clears. K'rhesa's gauges sit above yours. Use the matching ui.ui. [Layout and limits](docs/interface.md#alpha-hud) |
| Interface | Names, gauges, log, round map with the time, the one aimed at, Main Menu with its windows, a map as large as the screen, talking with a choice of questions. The pictures and letters are the game's, and where things are follows Fred's recording of 1.23b, with letters a sixth larger for a television. See `docs/interface.md`. The names and what people say are made up for this viewer, and his level and experience are kept on the console. The round and full maps use the game’s parchment for all five places. Towns show one floor. **On the console** it costs 0.5 to 1 ms of the main processor and nothing that can be measured of the graphics chip |
| Aiming | ✕ chooses a target. Selected enemies pulse yellow and other characters pulse blue-white. Locking with R2 or R3 draws three arrows inward. Unlocking brings back the turning ring even in combat. Windows slide and grow, the highlight glides and flashes, the log rolls, the gauges fill and flow |
| Physics | Hair, ears, tails, the feather or tassel of a hat, pouches, aprons and skirts swing, on him and on everybody within 12 m. They hang on the joints the game keeps for this, `folk.h` who the people are and what they say, `battle.h` how fights go, says what its own files hold. Bodies lean into turns, and heads turn to whom they talk to or notice. **On the console** the swinging costs 0.09 ms in the middle of Ul'dah's crowd |
| Walking camera and pace | R2 and R3 ease into lock and between targets. [Offline client comparison](docs/retail.md). Start at 5.9 m, zoom from 1.5 to 10 m before collision. Trying a 45.5° vertical view and player walk/run targets of 2 and 5 m/s outside battle. Awaiting a visual check. |
| Weight | Ordinary travel uses the client's fallback speed curves and a three-tick walk delay. Direction changes before the body finishes turning. Look for foot sliding when stopping. [Movement checks](docs/retail.md) |
| Face lighting | Softer eye reflections, more iris detail and less skin colour in the whites. Use the new hero.chr with the new program. See [characters](docs/characters.md). |
| Combat feedback | Living leve targets have the leve sign beside their name, and on both maps the red dot of the game with a ring that closes in on it. They attack within 7 m. Watch the move name and bar before a special. Switch vibration off under Configuration → Controller vibration. Johnny and K’rhesa have traded voices. Drawing and stowing are silent. Hardware checks pending. |
| Battle interface | Animated damage gauges and cooldown rings of our own. Skill icons in the order of the recording. Preview Battle voice and Menu close under Start → Support Desk. Turn effects off under Start → Configuration → Sound effects. [Details](docs/interface.md) |
| [Sound](docs/sound.md) | Music for four maps and battles, menu sounds, footsteps, spear swings and hits, five lancer skills, four kinds of beast and two player voices, all from the install. Camera lock and unlock use quieter versions of Target and Cancel. The mine has no music. Prepare with `python3 tools/sound.py "$HOME/Games/FINAL FANTASY XIV"` |
| Offline play | Local fights, progress, and seven guildleves with a companion. Ambient sound and more guildleves still to come. See the [retail audit](docs/retail.md) |

## Folders

| Folder | What is in it |
| --- | --- |
| `tools/` | `xiv1.py` reads the game's files, `pack.py` makes a pack of a map, `far.cpp` adds simpler models for the distance with the meshoptimizer library, `xivchar.py` and `chara.py` read characters and put one together, `slim.cpp` makes simpler bodies of it, `fight.py` packs the beasts, the spear and the motions for fighting, `sky.py` reads the sky and the light of a day, `walls.cpp` puts the game's collision together and finds where one can walk, `lamps.py` and `lamps.cpp` what the lamps light, `seen.cpp` what can be seen from where (with `ground.cpp`, which guesses the ground from the scenery), `ui.py` packs the windows, letters, skill pictures and parchment maps, `maps.py` runs all of them for both viewers. `look.c` draws a pack of `pack.py` without a graphics card, `spots.c` finds places to stand |
| `ps3/` | The PS3 viewer. `ui.h` puts the interface together, `play.h` says what it shows and what the buttons do, `folk.h` who the people are and what they say, `walls.h` what he bumps into, `lamps.h` the light of the lamps. `rsxutil`, `local.h` and `split.py` come from the Vana port, with its lessons about a real console's RSX |
| `ps3/desk/` | Runs the PS3 viewer without a PS3, on an emulated PowerPC: `check.sh`, or `docker.sh` on the Mac. `shaders.py` runs compiled shaders and checks what they work out. The kit on this Mac has the `rsx-cgc` of December 17 to 22, 2026 (PSL1GHT 90882e3 to d39070a), which is stricter than later ones: compile with that one before sending shaders over |
| `docs/` | What the files look like (`formats.md`, `characters.md`, `sky.md`), how the shadows and the blur are made (`shadows.md`), the lamps (`lamps.md`), the collision (`collision.md`), the interface (`interface.md`), how people move and swing (`motion.md`), and fighting (`battle.md`), and what comes from where |

## Where this goes

Not the whole of FINAL FANTASY XIV, but a small one of its own, as Fred has it in mind: the adventurer arrives in the city, does the first steps, and then it is **guildleves with companions**, with his own locally stored leves at the heart of it.

## Next

1. Try the combined viewer in RPCS3 and on the console. Limsa ran at 38 to 42 pictures a second there.
2. Target rings and level up with the game's own effects, then ambience. See the audit in `docs/retail.md`.
3. More guildleves (how to make one: `docs/making-guildleves.md`), and the game's own light and jingles for their beginning and end.
4. Feet that stand on steps and slopes (`asi_fix_ik` in the game's skeletons).
5. An inventory, and items as reward. Gil, gear and the plate are kept already.
6. The arrival in the city. The game's own gates for it are there already, see `docs/collision.md`.
7. Rain and sandstorm, dyes, lifts and doors that move, more maps when a leve wants them, the game's own maps if they turn up.

If the main processor runs out of time: the PS3 has six more (SPUs), and none of them does anything yet. Bending bodies, 3 to 9 ms of 16.7 now, is the first thing to give them. The game's own motion files are already cut for that: their data is called `SpuBinary`.
