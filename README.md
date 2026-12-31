# FFXIV 1.23b on PS3

A new client for the original FINAL FANTASY XIV, for one player offline with planned AI companions. It reads the files of your own 1.23b install. Square Enix's program does not run on the PS3, and nothing here is translated from it.

Started December 29, 2026. So far it is five maps to walk around in and dodos to fight, with no server and no sign-in. See [the 1.23b comparisons](docs/retail.md) for the offline reference workflow.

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
| Right stick | Look around him | Look |
| R2, L2 | Nearer, further | Up, down |
| L1 | Look where he looks | |
| R1 | Take the spear in the hand, or put it away | Faster |
| ✕ | Next to somebody: aim at them. Once more: talk to them | Next spot |
| ✕ | Up to 16 m from a dodo: aim at it. Once more: fight it. After that: use the skill that is chosen | |
| ←, → | Aim at the next one who stands as near. With the spear in the hand: choose a skill | |
| ↑, ↓ | With the spear in the hand: the next enemy | |
| ○ | Stop fighting, and then let go of the one aimed at | |
| Start | Main Menu | The same |
| △ | The map, as large as the screen | The same |
| □ | Take off | Land him under the eye |
| Select | Everything that lies over the picture, on and off | The same |

In the menus the arrows move, ✕ chooses, ○ goes back and Start closes all of it. **Teleport** goes to the other maps, and to six or so places of the one you are on. **Support Desk** has flying, the time of day, the weather and who you are. **Actions & Traits** says what each skill does. **Configuration** has shadows in three steps (Off, Light, Deep), dark creases, the blur in the distance and the one when the view turns, swinging hair and clothes, names, log, round map, the other people, and a number for the pictures a second. It is kept in `settings.txt` beside the program. What is grey in the Main Menu says what it is waiting for.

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
| Materials | New highlight adjustment awaiting visual and console checks. Bumps within 30 m, shine, the game's own tints of stone, glass that glows in lamps. **On the console** before the adjustment they cost 2 to 5 ms and look as they should |
| Sky and light | A day of 70 minutes as in Eorzea, by the game's own tables for Thanalan: colours of the sky, sun, moon, stars, **Dalamud as large as in 1.23**, clouds, haze, sunlight, moonlight, and what comes from the sky and the ground. Four kinds of weather, which change in five seconds: fair, clear, overcast, fog. Checked against the pictures of the surroundings that lie in the game, see `docs/sky.md`. **On the console** it costs 0.4 to 1.4 ms. The mine keeps a light of its own, set by eye in `tools/maps.py`, which is less than half as bright since its lamps burn |
| What is hidden | `tools/seen.cpp` works out for every 6 m of ground (16 m in Central Thanalan) what can be seen from there, and the viewer leaves out the rest. In Ul'dah that is 265 of 3,535 places on average, and the view over the square needs 1,004 pieces instead of 6,863. Checked from 2,500 other places: at most a scrap was missing, once in a hundred looks. It holds while the eye is less than 11 m over ground one can walk on. **On the console** it saves 11.4 of 24.3 ms in the first view of Ul'dah |
| Shadows of the world | From the sun by day and the moon by night, 160 m around, fine within 20 m. Nothing that throws one ever moves, so a set of them is made bit by bit over 16 pictures and used again. People walk through them and keep a spot for a shadow of their own, as in FINAL FANTASY XII: Fred's idea, and it is what makes this affordable. See `docs/shadows.md`. **On the console** they cost 3.9 ms in Ul'dah and 7 in Central Thanalan. What is far away looks them up more cheaply now |
| Scenery texture quality | In Configuration use left or right for Normal, High or Very High. The choice is saved on close. All five areas have parchment maps. Enemy targets use turning crescents and inward darts |
| Out of focus | Maximum blur is now 0.18. What is further than 26 m away loses its sharpness, most of all from 220 m on. The game has seven numbers for this, but no map of it sets them, so the distances are ours. **On the console** it costs 1.7 ms |
| Blur when the view turns | What goes by is drawn out as by the shutter of a camera, he himself stays sharp. Fred's idea, after the games of that console. It takes the place of the last step of the blur in the distance. See `docs/shadows.md`. **On the console** it costs 1 to 2.5 ms while the view turns |
| Deep shadows | Fred's wish: people, beasts and the spear throw shadows of their own shape, three rings instead of two (20, 60 and 180 m), darker shade. Dark creases soften scenery shading before characters. Deep gives shaded normals directional sky light. Dodos keep their breast feathers. See `docs/shadows.md`. **On the console** Deep costs 0.8 to 1.8 ms more than Light, and the creases 3 to 3.5 |
| Limsa Lominsa | The city and its insides together, by day and by night: the docks, the plaza, the Drowning Wench, the guilds, Coral Tower, the market hall. The game's doors open by themselves, so their collision is left out, and twelve gaps in the bridges where moving pieces belong have a floor of their own (`HOLES` in `tools/maps.py`). The airship deck can only be reached with the lift, which does not run yet. It needs 102 MB of video memory, the most of all, and the first build for the console had no room for it. That is mended, but **not on the console yet** |
| Lower La Noscea | Some 660,000 m² to walk on, from Cedarwood to Bearded Rock, Moraby Bay and the Widow Cliffs, under a sky and a light of its own. **On the console** 52 to 60 pictures a second with deep shadows, most of the time 60 |
| Battle footwork | While engaged, strafe or backpedal facing the enemy. Move or use a ready skill to leave late recovery. [What to check](docs/battle.md). Awaiting play test. |
| Battle effects | Four directional hit reactions, spear trails with a bright edge and contact flashes. [Timing and limits](docs/battle.md). Awaiting play test. |
| Battle animation | Two-handed spear stance, body-specific draw and sheathe, directional hit reactions and attack trails timed to the swing. [Motion checks](docs/motion.md) passed. Awaiting play test. |
| Fighting | Dodos by Cedarwood, five skills of a lancer, TP, daze, misses, critical hits, experience and levels, by rules of our own (`ps3/battle.h`) with the game's motions, dodos and spear. The interface follows the fight in Fred's recording. See `docs/battle.md`. **On the console** the rules cost 0.7 ms with ten dodos about. The bar of skills costs too much, see `docs/worklog.md` |
| Lamps | The 292 lanterns of Ul'dah, the camps of Central Thanalan and the torches and lanterns of the mine, where the game has them, with walls that keep their light off. In Ul'dah they burn from dusk to dawn, in the mine always. See `docs/lamps.md`. **On the console** |
| Still missing in it | Rain and sandstorm: their tables are read the same way, but the drops and the dust are effects |
| Character | **On the console**: a body with face, hair and clothes stands, walks and runs by the game's own motions. Bending him takes the main processor 0.8 ms. The dyes are ours |
| People | Up to 41 besides him (40 in Ul'dah, 12 in Central Thanalan, 6 in the mine; the last number in `MAPS`) stand and talk or walk about, and turn up again further on when he leaves them behind. 21 characters of all nine peoples of 1.0, men and women as the game had them, each with a face, hair and outfit of their own: `CAST` in `tools/chara.py`. The rest are the same again in other shades. Far ones have a simpler body (from 6, 12 and 28 m) and a new pose only every 2nd (from 12 m) or 4th picture (from 28 m), in turns, as in A Realm Reborn on the PS3: Fred's idea. In the test view of Ul'dah, 26 people in sight, that makes 14 new poses a picture instead of 27. **On the console** they take 5.6 ms instead of 30.6 |
| Collision | The game's own. All 578 collision files of the three maps are read, see `docs/collision.md`. He walks on their triangles, up steps and down, over bridges and under them, slides along walls, and goes round people instead of through them. The eye behind him stays on his side of a wall. The others keep to cells made of the same triangles. **On the console** |
| Interface | Names, gauges, log, round map with the time, the one aimed at, Main Menu with its windows, a map as large as the screen, talking with a choice of questions. The pictures and letters are the game's, and where things are follows Fred's recording of 1.23b, with letters a sixth larger for a television. See `docs/interface.md`. The names and what people say are made up for this viewer, and level and experience are saved locally. The maps are drawn from the ground, as the game's own have not been found yet. **On the console** it costs 0.5 to 1 ms of the main processor and nothing that can be measured of the graphics chip |
| Aiming | ✕ selects a person or enemy. Windows slide and grow, the highlight glides and flashes, the log rolls, the gauges fill and flow |
| Physics | Hair, ears, tails, the feather or tassel of a hat, pouches, aprons and skirts swing, on him and on everybody within 12 m. They hang on the joints the game keeps for this, `folk.h` who the people are and what they say, `battle.h` how fights go, says what its own files hold. Bodies lean into turns, and heads turn to whom they talk to or notice. **On the console** the swinging costs 0.09 ms in the middle of Ul'dah's crowd |
| Walking camera and pace | [Offline client comparison](docs/retail.md). Start at 5.9 m, zoom from 1.5 to 10 m before collision. Trying a 45.5° vertical view and player walk/run targets of 2 and 5 m/s outside battle. Awaiting a visual check. |
| Weight | Ordinary travel uses the client's fallback speed curves and a three-tick walk delay. Direction changes before the body finishes turning. Look for foot sliding when stopping. [Movement checks](docs/retail.md) |
| Face lighting | Reduced the skin highlight on faces. The eyes keep their shine. See [characters](docs/characters.md). |
| Battle interface | Animated damage gauges, skill feedback and cooldown rings. Five local 1.23b icons and five local interface effects. Three crescents turn on selection and change into darts when combat starts. Skill feedback and the default close chime are synthesized. Preview Battle voice and Menu close under Start → Support Desk. Toggle them under Start → Configuration → Sound effects. [Details](docs/interface.md). Playback awaiting verification. |
| Offline play | Local fights and progress. Steps, spear swings, hits, dodos and player voices use local samples. Ambient sound, companions and guildleves still to come. See the [retail audit](docs/retail.md) |

## Folders

| Folder | What is in it |
| --- | --- |
| `tools/` | `xiv1.py` reads the game's files, `pack.py` makes a pack of a map, `far.cpp` adds simpler models for the distance with the meshoptimizer library, `xivchar.py` and `chara.py` read characters and put one together, `slim.cpp` makes simpler bodies of it, `fight.py` packs the dodos, the spear and the motions for fighting, `sky.py` reads the sky and the light of a day, `walls.cpp` puts the game's collision together and finds where one can walk, `lamps.py` and `lamps.cpp` what the lamps light, `seen.cpp` what can be seen from where (with `ground.cpp`, which guesses the ground from the scenery), `ui.py` takes the windows and letters of the interface and draws the maps, `maps.py` runs all of them for both viewers. `look.c` draws a pack of `pack.py` without a graphics card, `spots.c` finds places to stand |
| `ps3/` | The PS3 viewer. `ui.h` puts the interface together, `play.h` says what it shows and what the buttons do, `folk.h` who the people are and what they say, `walls.h` what he bumps into, `lamps.h` the light of the lamps. `rsxutil`, `local.h` and `split.py` come from the Vana port, with its lessons about a real console's RSX |
| `ps3/desk/` | Runs the PS3 viewer without a PS3, on an emulated PowerPC: `check.sh`, or `docker.sh` on the Mac. `shaders.py` runs compiled shaders and checks what they work out. The kit on this Mac has the `rsx-cgc` of December 17 to 22, 2026 (PSL1GHT 90882e3 to d39070a), which is stricter than later ones: compile with that one before sending shaders over |
| `docs/` | What the files look like (`formats.md`, `characters.md`, `sky.md`), how the shadows and the blur are made (`shadows.md`), the lamps (`lamps.md`), the collision (`collision.md`), the interface (`interface.md`), how people move and swing (`motion.md`), and fighting (`battle.md`), and what comes from where |

## Where this goes

Not the whole of FINAL FANTASY XIV, but a small one of its own, as Fred has it in mind: the adventurer arrives in the city, does the first steps, and then it is **guildleves with companions**, with his own locally stored leves at the heart of it.

## Next

1. Limsa Lominsa on the console, and whether the creases look right there. Then the bar of skills, which costs 5 ms too much.
2. Remaining audio work includes surface and voice selection, the town, the sea, music. It lies in `data/` as files that begin with `SEDBSSCF`: 77,694 of them, 3 GB, most of it voices.
3. Companions who fight beside him, and the first leve: so many dodos in so much time, with the window of Fred's recording.
4. Feet that stand on steps and slopes (`asi_fix_ik` in the game's skeletons).
5. Keep party, journal and rewards in a local character save.
6. The arrival in the city. The game's own gates for it are there already, see `docs/collision.md`.
7. Rain and sandstorm, dyes, lifts and doors that move, more maps when a leve wants them, the game's own maps if they turn up.

If the main processor runs out of time: the PS3 has six more (SPUs), and none of them does anything yet. Bending bodies, 3 to 9 ms of 16.7 now, is the first thing to give them. The game's own motion files are already cut for that: their data is called `SpuBinary`.
