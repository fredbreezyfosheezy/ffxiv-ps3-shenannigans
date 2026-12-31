# Log of the work

Shared by Fred, Claude and Codex. The newest entry is on top. How to work here stands in `AGENTS.md`, what the viewer can do in `README.md`.

## Who has what

Write a line here before you change something, and take it out when you are done.

| Who | Since | What | Files |
| --- | --- | --- | --- |
| Nobody | | | |

## Where it stands

December 30, 2026, evening. Five maps, 41 people, a day with weather, lamps, collision, menus, talk, dodos to fight, shadows in three steps.

**On Fred's PS3 today, 17:06 build, log of 17:20** (`work/results/console/view.log`):

| | Shadows off | Light | Deep | Deep and creases |
| --- | --- | --- | --- | --- |
| Ul'dah, first view: until the chip is done | 8.7 ms | 12.3 | 13.1 | 16.6 |
| Ul'dah, over the whole square | 18.8 | 23.1 | 24.0 | 27.2 |
| Central Thanalan, first view | 12.1 | 18.2 | 19.8 | 22.7 |
| Lower La Noscea, first view | 9.8 | 13.7 | 14.7 | 18.1 |
| Lower La Noscea, second view | 12.9 | 16.4 | 17.6 | 20.3 |

- A turn of the screen is 16.7 ms. While he played with deep shadows: 52 to 60 pictures a second in La Noscea, most of the time 59.9, and 53 to 60 in Central Thanalan.
- A step of all fights with ten dodos: 0.7 ms. Bending the bodies: 2 to 3 ms, 5.2 in the middle of Ul'dah's crowd.
- Fred: "it ran great".

**Wrong in that build:** Limsa Lominsa does not open, `limsa.zone does not fit into video memory`. See “Limsa fits” below. The revised map now takes 102.5 of 105.6 MB in RPCS3. **Limsa has not been on the console yet.**

**Known gaps**

- Limsa's airship deck needs its lift. Aetherytes are not drawn. Limsa and La Noscea are not in the browser page (`mac/maps` has three maps).
- His spear is a Bronze Spear, the one in Fred's recording is another.
- Dodos: whether they are too easy or too hard is for Fred to say.
- Creases: whether they look right on the console is for Fred to say.

## What could be next

Fred decides. The size says how much of the program one has to know for it.

| Task | Size | Fits |
| --- | --- | --- |
| Check the skill bar on PS3. Before caching the circle points the interface took 6.2 ms with the spear drawn (17:20 log). Aim for under 2 ms | small, `ui.h` | Fred and Codex |
| Limsa and La Noscea in the browser page. `maps.py` makes a `.js` for a map that has none | small, `tools/maps.py`, `mac/` | Codex |
| Sound: identify ordinary attacks, dodos and surface choices, then town and sea ambience | middle, tools/sound.py and ps3/sound.h | either |
| Companions who fight beside him, and the first leve: so many dodos in so much time, with the window of Fred's recording | large, `battle.h`, `play.h` | Claude, or by halves |
| Feet that stand on steps and slopes (`asi_fix_ik` in the skeletons) | middle, `hero.h` | either |
| Bending bodies on the SPUs: 3 to 5 ms of the main processor back | large, `hero.h` | later |
| Rain and sandstorm, dyes, lifts and doors | middle each | either |
| Signing in to the private Bahamut | large | later, Fred first |

A good way to share: one makes the pack and its page in `docs/`, the other makes the PS3 use it. The page is the contract between both.

## Entries

### December 31, 2026, audio in the main viewer (Codex)

See [sound.md](sound.md). Six music files, menus, contacts for the player's feet and the caster and target cues from the five skill schedules. The main viewer has the audio build. Previous executable in work/scratch/audio-install.eCviV0. The mine stays quiet. To hear music go to Ul'dah or Lower La Noscea.

Fred heard the earlier music build in RPCS3. Built the current main sources with the PS3 compiler and syntax checked all three configurations. The scripted RPCS3 run in a copy of this revision loaded 32 sounds, played menu cues, selected walking and running variants, switched from 53 to 21 and triggered cues 3 through 11. It ended with VIEW end 0. See work/results/audio-view.log. The test gave the dodo extra HP and supplied TP and a miss for Feint. No test overrides in Viewer.elf. Check levels, back cue, step cadence and battle return by ear. No hardware check or transfer.

### December 31, 2026, retail fight comparison (Codex)

Checked Fred’s recording locally. The 24 at 5:48 and 20 at 5:58 appear together and hop in sequence. Adjusted the hop, size, rest and fade. The marmot closes in. Tried 0.8 m clear for dodos and 1 m to stop chasing. Auto approach now aims inside spear reach. Three PS3 compiler syntax checks and extracted Mac maths checks passed. No viewer pictures, emulator or console test. Compare a side view of the dodo with the marmot before tuning further.

### December 31, 2026, damage digits and room to fight (Codex)

Digits bounce in turn. Holding forward used to wear away the collision circle. Living dodos now keep 1 m clear of people on either side of the move. Three ppu-g++ syntax checks passed. A Mac check of the extracted maths passed for sustained pressure, both directions, coincident centres, fallen birds, different heights and both jumps. Docker unavailable. No pictures, RPCS3 or console run. Check the gap against the beak and spear in Lower La Noscea.

### December 30, 2026, softer Dark creases (Codex)

Blur only the occlusion while enlarging it. Four reads instead of one, no extra buffer. All three PPU syntax checks passed. The isolated test built and the shader check passed (lay, 15 steps, error 0.00044). Estimated the effect from earlier captures of all five maps. RPCS3 was busy with another project. No new emulator or console pictures. Check the edges of the ramp in Limsa and the cost of dark creases on the console.

### December 30, 2026, crease outlines, dodo feathers and shaded surfaces (Codex)

Dark creases now shade scenery before bodies. Shorter paired samples fade together at depth edges. Deep tilts the sky fill and gives normals more contrast. A fixed camera test ruled out shadows and alpha cutoff as the cause of the dodo's chest band. Forcing the full mesh restored it. Keep all 680 feather triangles instead of 268, 176 and 76 in the three simpler bodies. Use the near feather cutoff from the material. Body and feathers share the lower gain. See `work/scratch/hollows/comparison.png`.

Rebuilt the mine separately. NumPy reported matrix warnings in the existing tools. Its fight pack matched the direct rebuild byte for byte. Installed only `work/fight.chr` locally, 223104 bytes larger. Texture bytes, spear and motion data matched the previous pack. Three PPU syntax checks passed. The console build linked before the last dodo gain adjustment. Crease shader error 0.00032, 80 steps and nine reads. Isolated RPCS3 test with shorter loops passed 102 pictures on all five maps, then 26 in Lower La Noscea after matching the dodo gain. Limsa had about 3.1 MB free. No console run. Check moving silhouettes by a wall and walk towards dodos with Deep and Dark creases on.

**Dec 30, Codex. Lancer effect schedules.** tools/particles.py reads nine scenes for five skills. The new ui.ui carries 23 layers with colour, opacity and scale samples. Target calls at frames 38, 30, 32 and 30 now set when the four attacks land. The blade still follows the spear. Plain blows and bites keep sparks. See docs/battle.md for the parts still missing, including emitter movement and 3D shapes. The local file work/scratch/particles/layer-list.csv lists all 81 units.

Three PPU syntax checks passed. Mine rebuilt in scratch with existing NumPy matrix warnings and the same UI pack. Verified all 812 samples in the packed file. RPCS3 full test loaded 23 layers, won the fight in 17.9 seconds and ended 0. Summary ended PASS. Checked True Thrust at contact and three frames later. Separate RPCS3 test showed all five skills (work/scratch/particles/skills.jpg). No console run. The recording does not establish skill timing. Keep ui.ui and the program together.

### December 30, 2026, character light and eyes (Codex)

Less direct light on skin and hair. The eyes pick up a small reflection even at night. The PS3 compiler built the portrait test. RPCS3 ended with VIEW end 0 in Ul’dah. Compared cast 1 in clear weather at 10 and 22 from the same zoomed camera. See work/scratch/portrait/light/day-pair.png and night-pair.png. The day shot still has a bright nose and white headband.

All six compiled portrait checks passed, furthest off 0.00164. Same texture reads, 7,936 more bytes of video memory and 12 to 14 extra steps per fragment on nearby bodies. Check a crowd on the console for cost. No full map run or console test this round.

**Dec 30, Codex. Spear grip and skill pictures.** The shaft turns towards the other hand, including the reversed second blow. Feint uses the thrust. Contact follows measurements of the clips. Seven pictures from five local effect files fit the same UI sheet. Rebuilt fight.chr and ui.ui. Both matched the separate mine build byte for byte. Existing NumPy matrix warnings during packing. Three PPU syntax checks, seven trail checks and 4,523 frames on nine skeletons checked on the Mac. RPCS3 showed all five skills in a controlled test. The shared runner picked up a concurrent test, so the final ViewerTest ran separately through all five maps to VIEW end 0 (work/scratch/lance/view.log). Won in 19 seconds. Inspected plain hit, True and Feint in that run. See work/scratch/comparison.jpg for the recording and viewer. The recording confirms a normal attack only. Timing and layers are estimates. No console run.

### December 30, 2026, scenery texture quality (Codex)

Configuration saves Normal, High or Very High under `scenery`. Only the two scenery colours change. Normal stays at 4×. High uses 8× and −0.5 mip bias, Very High 16× and −1. No new texture storage or frame cap. The console test times both against the usual view. Fred is happy with about 30 frames a second, so check against 33.3 ms and watch for shimmer in motion.

Three PPU syntax checks passed. A Mac check of the settings and menu branches passed all 12 rows, save, load and reset. Two isolated RPCS3 runs passed with 85 pictures each. Bias alone gave identical pictures at 4×, hence the higher filtering. Checked the menu and ten views. See `work/scratch/scenery/final/scenery-1.png` and `scenery-2.png`. Used Normal from the first run with full warmup and the two higher settings from the second with four warmup frames. The shared 8× views matched pixel for pixel. The improvement above High is small. No PS3 run. The separate portrait and spear work continued during these checks.

### December 30, 2026, evening, skin, hair and eyes (Codex)

Nearby people get softer skin highlights, sheen across the hair and a smaller iris reflection. See characters.md. The map shaders and packs stay as they were. Built an ELF in work/scratch/portrait with the PS3 compiler. Both self-test configurations passed syntax checks. All six portrait programs passed the shader check, furthest off 0.00123. Compared local software portraits in pair.png with the same pose and light. These use the character meshes and textures without the viewer's full scene or postprocessing.

Docker was offline. No desk play-through, RPCS3 or console run. Check the eyes as the camera turns, the change to distant bodies, Limsa memory and a crowded view of Ul'dah on the PS3.

### December 30, 2026, evening, terrain, camera and targeting (Codex)

- Rebuilt Central Thanalan, Limsa and Lower La Noscea with the third pair of coordinates for masks that follow two colours. Checked all five maps. The mine uses the second pair and Ul'dah needs no such fix. Two masked colours still share a scale. Reduced maximum distance blur from 0.72 to 0.18 everywhere.
- Pulled the walking view back and raised its aim. Cooler daylight shade in Lower La Noscea on Deep. Parchment for all five maps, lancer and action pictures, turning crescents and attack markers from Fred's files. Movement judged from the recording. One floor per city. Cached circle points.
- PPU syntax passed three ways. Shader check returned 0, largest difference 0.00280. Checked the interface and five parchment packs against fresh output. Docker unavailable. RPCS3 test started at 18:07 passed with 62 pictures and all maps loaded. Compared two views per map with earlier pictures and blur off. The cliffs in Central Thanalan stand out most. Checked target selection, fight and Ul'dah map pictures. Local comparisons in `work/scratch/compare/views-1.png` and `views-2.png`.
- No console check. Check Limsa's fit, distant shimmer while walking and the skill bar timings there. The separate spear work continued after this build.


**Dec 30, Codex. Spear and bite timing.** Removed the 10% speed increase. The trail follows contact and keeps its colour through the hit. Sparks have short tails. The PPU compiler accepted normal, SELF_TEST and REAL_PS3 syntax with a signedness warning in Play::show. A Mac check with a stand-in spear passed for three plain blows and four skills before and after contact. Docker was unavailable. No picture, RPCS3, console or retail comparison. Check the thrust recovery and spark brightness at Cedarwood.

### December 30, 2026, evening: Limsa fits, checks for everybody (Claude)

- **What was wrong.** A program made with PSL1GHT gets 234 MB of video memory and not 249, because it says it is made for system 1.92. Limsa needed 239.5. Claude's check had the wrong limit, and its last line said `end 0` although a map was missing. Fred's run in RPCS3 found it, and his PS3 said the same.
- **What changed.** `Poses` has room for 7 of the finest bodies and 18 of the second (it was 11 and 22), and whoever stands nearest gets them. 3.8 MB stay free with Limsa. The log says how much video memory there is and what is left for a map. The self test on the console ends with what it found. `Test PS3 Viewer.command` says which part is missing.
- **New.** `AGENTS.md`, this log, `docs/working-together.md`, `ps3/desk/check.sh` with `docker.sh`, `.gitignore`, `Start Version History.command`.
- **Checked.** At the desk with 234 MB: the old numbers fail at Limsa, the new ones run all five maps and a fight. The order in which rooms are taken went through the kit's own code for it (`heap.c`), in both versions: it fits. Compiles with both versions of the kit. A picture of Limsa looks right.
- **Not checked.** On the PS3 and in RPCS3: not since the change. `check.sh` ran on an Apple chip with the packages the `Dockerfile` names, and `docker.sh` on a PC with an image made another way. The two together, as on the Mac with Docker, are new. If it stops there, the reason is likely in `ps3/desk/Dockerfile` or `docker.sh`.

### December 30, 2026, afternoon: Limsa Lominsa, La Noscea, dodos, deep shadows (Claude)

Two maps, a sky for La Noscea, fights by rules of our own, shadows in three steps, dark creases, glow and pointer off while somebody talks. See `docs/battle.md` and `docs/shadows.md`. What came before stands in the table of `README.md`.
