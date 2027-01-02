# How close are we to 1.23b?

December 31, 2026, at b4188e9. Review of the source and project notes. No new run, recording comparison or network test. Retail here means the last Windows 1.x game at patch 1.23b. The PS3 is our target hardware.

**Keep the PS3 game self-contained.** One player, local saves, AI party members and Fred's own leves. No account, server process, sockets or online checks needed to play. The Mac commands for transferring a build and collecting logs are separate. To test that boundary, cold boot with networking disabled, play a leve, quit and reload. Also check the linked program for network calls. That test remains open.

## What XIV on Anything gives us

December 31, 2026. Rechecked the local executable against the SHA-256 field of [the 1.23b index at 77f6df6](https://github.com/ff-on-anything/xiv-on-anything/blob/77f6df69552804abb7ba2bc88f68b64971fb2435/recomp/meta/ffxivgame.1.23b.meta.json). It matches. This identifies the build only. No class or weapon assignments were measured in this check.

[XIV on Anything](https://github.com/ff-on-anything/xiv-on-anything) translates the original Windows client locally. Its documented play path uses a private server. Its listed platforms omit PS3. Use it as a client reference. Keep the existing PS3 renderer, pack tools and local simulation. The MIT licence covers the project's own work. Keep game files, generated client output and captures private.

Its [scripted input](https://github.com/ff-on-anything/xiv-on-anything/blob/main/docs/scripted-input.md) can replay buttons and sticks and take pictures. For screens reachable offline, record the revision, resolution, input times and frame of each visible change. Repeat with the desk controls. For in-world scenes use existing local footage where available. Never assume a private server's result proves a retail formula. No installer or server needed for this review.

## What changes the first evening of play

| Area | Evidence in this tree | First comparison or change |
| --- | --- | --- |
| Starting out | `ps3/play.h` starts at lancer 11 with 4,859 EXP. Support Desk changes bodies. `ps3/folk.h` supplies invented people and conversations. | Keep quick start for tests. Give the player a local character, a guild contact and a reason to go to camp. |
| Guildleves | Journal is disabled in `Play`. Aetherytes are missing. Dodos already live in Lower La Noscea. | Offer one regional leve, show it in Journal, start at camp, select difficulty, mark the area, show time and progress, resolve success or failure and return. |
| Party | Party is disabled. `ps3/battle.h` takes damage from one hero's HP pool. Crowd animation alone cannot take a hit for him. | Give one ally HP, a target and enmity. Show both party rows. Test a change of enemy target, healing, defeat and regrouping. AI decisions are our addition. |
| Progress | Level and EXP survive in settings. Gear has a slot picker. Inventory and Point Allotment are disabled. HP grows by 26 per level. | Store character, gear, leve and reward state together. Reload after payout and verify the reward arrives once. Keep display choices separate and migrate existing progress. |
| Travel | Five playable maps. Teleport also jumps to viewpoints. `docs/collision.md` and the worklog describe unfinished access in Limsa. | Walk the guild-to-camp route without flight or viewpoint jumps. Check zone transitions, obstacles, map markers and return location. Leave shortcuts in test controls. |
| Interface | `docs/interface.md` describes a reconstruction. Fonts are enlarged for TV, maps derived from terrain and skill icons substitutes. | Compare target selection, cancel order, action readiness, log timing and leve windows at equal scale. Keep TV legibility as an option. |
| Movement and appearance | Original motion data, custom blending and spear placement. Four weather choices, custom lighting and shadows. See `motion.md`, `battle.md` and `sky.md`. | Compare stops, turns, slopes and weapon contact before adjusting lighting. Match camera, hour and weather first. No measured visual error yet. |
| Sound | Local music, UI, player, spear and dodo effects. | Verify close, surface and voice assignments. Check whether a hit sounds on the same frame as its effect. |

## Rules to pin down before balancing

The official [1.19 notes](https://forum.square-enix.com/ffxiv/threads/24910-patch1.19-Patch-1.19-Notes) describe four allowances every 12 hours, capped at 99, and three enemy levels per difficulty step above solo. These are historical reference values. Verify later changes before locking them in. Keep an offline clock policy separate from the leve definition. Unlimited custom runs would be a deliberate option.

The [1.20 lancer table](https://forum.square-enix.com/ffxiv/threads/32606) gives a useful earlier baseline. Check later revisions before changing `ps3/battle.h`. In particular:

- True Thrust and Vorpal Thrust match the listed 1,000/1,500 TP and 10/20 second recasts. Front accuracy is guaranteed here. The notes only promise an increase.
- Here True Thrust opens eight seconds for 40% more Vorpal damage. A landed auto-attack clears that window. The earlier table pairs True with Heavy for longer stun. Our Heavy rolls 75% for four seconds regardless of who the enemy attacks. Test with an ally holding its attention and an auto-attack between skills.
- Feint requires a miss in both. The 1.20 table says 500 TP. The tooltip at 348.9 s of the recording says 250, so 250 is right for 1.23b.
- The Cedarwood levels were deliberately lowered from Bahamut's 26–33 to 9–14. Damage, EXP and Old Stumpfoot are local designs. Keep test spawns separate from leve targets. See [battle notes](battle.md).

## First playable check

Take one timed dodo leve with one ally. Kill an unrelated dodo and check the counter stays put. Let the ally finish a marked one and count it once. Run out of time and verify no success payout. Retry, finish, return and reload offline. Check EXP, reward, party and journal. Repeat solo. Record the differences between those runs before adding a second leve or a wider class roster.

## First comparison, December 31

Source review only. XIV on Anything files on main, identified by Git blob. No server or client was launched.

- [Scripted input](https://github.com/ff-on-anything/xiv-on-anything/blob/main/docs/scripted-input.md) (`3d7ad7033635315af1e7f7187b857aab69ab3736`) describes camera-relative movement, positive Y forward and half stick for walking. Our `main.cpp` also moves relative to the camera. It drops each axis below 0.2 and runs at magnitude 0.8. `Meant::hear` filters brief walk inputs for 120 ms in some transitions. Those thresholds remain unverified against retail.
- At full right stick our horizontal rate is 2.2 radians/s and vertical rate is 1.6. Walking pitch stops at −1.4 and +0.5 radians. A 500 ms horizontal push should turn us about 63 degrees without target assist. Measure against a stationary landmark before changing camera speed. The desk's `c` key jumps 45 degrees and cannot measure this rate.
- [D3D9 implementation](https://github.com/ff-on-anything/xiv-on-anything/blob/main/runtime/portable/winapi/d3d9.c) (`039b22509f40d99d5281864a459616a30173c314`) advertises up to 16× anisotropy and forwards the sampler's setting. That does not establish the game's choice. Our mipmapped world textures use 4×. Leave that cost alone pending a matched view of receding paving.
- For the HUD, compare the same target's name, gauge and menu against the frame edges at 1280×720. Record pixel bounds and the first and last frame of the opening animation separately. No reference measurements yet.

### Repeatable movement sample

From the project root, with a local pack and the desk image already available:

    python3 ps3/desk/reference.py xiv > work/scratch/movement.txt
    bash ps3/desk/docker.sh look central-thanalan 0 -0.15 "$(python3 ps3/desk/reference.py desk)" 0

The first command only writes an input file. It assumes a controllable character at the first frame. The documented server path cannot supply this offline. Keep it for an offline reference scene. Use existing local footage for in-world evidence meanwhile. Keep shots under work/. Match a clear stretch, heading, camera distance, character and gear.

Compare p0 through p5 in work/desk/look/run with still, walk, accelerate, run, brake and rest at 500, 1500, 1700, 2500, 2700 and 3500 ms. Check planted foot, body lean, distance to a fixed landmark and camera height. Desk keys drive the animation directly, bypassing input filtering. Each picture advances UI time by 1 ms. Use this for poses, not input latency.

## Direct offline comparison, December 31

XIV on Anything [77f6df6](https://github.com/ff-on-anything/xiv-on-anything/tree/77f6df69552804abb7ba2bc88f68b64971fb2435) supplied the 1.23b function ranges. The SHA-256 in its index matches Fred's installed ffxivgame.exe (game.ver 2012.09.19.0001). Read local x86 instructions with objdump. No client execution, launch, credentials or game connection. To repeat the numeric checks run `python3 ps3/desk/retail.py` with the local metadata path as an optional argument. Addresses below are virtual addresses for this build.

| What was traced | What changed |
| --- | --- |
| CameraActorContextTPS update 0x7f3ba0 reads the distance through 0x60e970 and writes it through 0x611350. The camera constructor at 0x61b5a0 initializes four distance slots to 4.5. The setter clamps to 1.5–10. | Start at 4.5 instead of 3.4. Zoom to 1.5–10 instead of 1.2–9. Walls can still bring the eye closer. |
| 0x6195d0 clamps the lens to 18–28 and calculates twice the arctangent of 15.0876 divided by twice the lens. 0x610f00 feeds the angle into projection. The camera object starts at 18, another settings object at 0x566380 uses 22. | Try 18 for the walking camera, interpreted as 45.477 degrees vertically. The axis and live setting need visual confirmation. Flight keeps 60 degrees. |
| MoveCharacter dispatch at 0x58950a stores signed axes. The same object's initialization at 0x58b9f0 sets entries 1, 2 and 3 to 2, 5 and 5. Lookup 0x58eb40 is used in a speed comparison at 0x588fa5. 0x58d052 can replace table entries. | Interpret 1 and 2 as normal walk and run. Use 2 and 5 m/s on the player outside battle. No claim that all retail states use these defaults. |

No change to pitch limits, acceleration, combat, zoom rate or stick thresholds. The earlier input notes describe our assumptions. The movement script still bypasses pad filtering. Test on level ground with a short character, then compare with a tall one. Check for foot sliding and for the camera clipping through a doorway at both zoom limits. Old framing and console timings need fresh comparisons.

## Turning, acceleration and stopping, December 31

Same local executable and XIV on Anything index as above. The earlier 0.8 run threshold and fixed pitch speed describe the previous build. Run `python3 ps3/desk/retail.py` to check the constants.

- The camera update at 0x6195d0 converts elapsed time to 30 ticks/s. The ordinary third-person context at 0x7f3ba0 divides each signed axis by 100. At unit sensitivity yaw changes by 0.0625 radians per tick at full stick. Half a second is about 54°. The camera starts with sensitivity 1 at 0x61b63f. Settings can change it through message 5. We use 1.
- The vertical axis changes height by 0.15 per tick, starting at 0.5 above the pivot (0x7f61dc), limited to −5 through 8. Above 6 it eases back towards 6 on release. We halve the excess per tick, interpolating between ticks. Zoom is horizontal distance. Our pivot, wall clearance, pad dead zone and target assist still need comparison. Flight keeps its own controls.
- MoveCharacter passes four bytes through 0x58e04b and 0x662d78 to 0x665220. The ordinary branch at 0x661441 uses magnitude at most 0.01 for rest, at least 0.99 for run and waits three ticks for walk. A real controller must reach that threshold. Check all four directions. Our PS3 still filters each axis below 0.2 before this decision.
- Direction is stored at 0x7afffb and used for displacement at 0x7a7f2f. The viewer now changes travel direction independently of the visible body's turn. The body's easing is our approximation, adjusted for frame rate. The direction sectors at 0x7b00b3 do not establish a body turn rate.
- 0x7b036b supplies fallback speed transitions. 0x7a7bd0 and 0x7a4db0 interpolate start and target speeds. We use the square-root rise over 30 ticks and linear stop over ten ticks for ordinary player travel. Other branches can replace these with motion-specific values or immediate changes. Which branch plays for each clip remains open. Stopping mid-stride may slide. Keep the prior foot-driven logic for other people and battle.

The small test in `ps3/desk/travel.cpp` checks the isolated curves and stick transitions at 30, 60 and 120 Hz. It cannot tell whether the feet match the ground. In Limsa start with half stick, push fully, turn 90°, reverse and release. Compare both zoom extremes and L1. Try the same in open country.

## Battle motions

Using the XIV on Anything index and the local 1.23b client, I traced RapturePhysicsIgnoreLookAtClip (type at 0x10160a4). Its two handlers at 0x822320 and 0x822400 switch the same setting at 0x65e880 on and off. WeaponAutoConst has its type at 0x10267e4. The frame numbers come from the local MCB command blocks.

Run `python3 tools/contacts.py "$HOME/Games/FINAL FANTASY XIV"` with the map tools' Python environment. It checks command windows and clip rates for nine lancer bodies and the dodo, skipping the cheer. It prints forward reach around each proposed hit. Measured from `n_buki_l`, all three plain blows lead with the blade. Head position is only a rough guide for bites, particularly the dodo skills. Neither the retail playback multiplier nor the server's hit time is known.

## Battle movement dispatch

With the same XIV on Anything 1.23b function index, I followed the installed client's CharaStatusBattle delegate with eGear and eTargetMoveDirection arguments. The delegate table at 0x105a8ec calls through 0x8c1a40. Registration at 0x8c043d supplies 0x8bf0a0. That callback takes a separate path at 0x8bf12c into 0x8af060, where a state dispatch precedes a four-entry direction table at 0x8afcf8. This is one path through the controller. I have not established the enum order, angle thresholds or the full set of transition rules.

All nine 2sp_emp/bid/base/0000 sets have four cbbm_03 loops. For c005, forward, left, right and back contain 10, 16, 14 and 15 frames. Low-foot displacement confirms positive local X for left and negative X for right. The viewer uses its own diagonal tolerance, stance speeds, turn limit and skill interruption rules. The command ending 15 frames into the second skill clip controls look tracking. Using it as the end of protected recovery is a play-test choice.

## Damage direction and swing cues

Using the same XIV on Anything function index, I checked the installed client's selector at 0x7bbdd0. One branch uses the table at 0x7bc0b8. Values 1, 2, 4 and 8 lead to front, right, back and left damage motions. The side and rear cases can fall back to the front. The viewer assigns the nearest quadrant using the direction of the attacker. The actual client angle thresholds remain unknown.

The 2sp_emp attack file atk/base/0001 includes the s_atk01 scheduler. Its three attack blocks contain pairs of RaptureCharaActionSoundClip records at frames 8 and 11, 6 and 10, 5 and 9. tools/contacts.py checks all nine sets. The first cues also guide visual timing. The stored commands do not establish the trail appearance or the damage time.

## Interface resources and timing

Using the XIV on Anything 77f6df6 function ranges against the local Windows client, I traced the icon lookup at 0x4b6670. Groups of 10,000 start at 0x1c590000 with a stride of 0x10000. I matched the lancer bar in the 361.0 s recording frame to the 44 × 44 DXT5 images in group 4. From left to right the IDs are 41168, 41172, 41175, 41166 and 41171. Slot four has no TP label. Slot five has 1500. This is the recorded loadout, not a requirement for every player.

The sound call at 0x865cf9 adds a local index to 0x035b0000. The installed SEDBSSCF effects used here contain MS ADPCM. I compared decoded samples with the local recording using normalized waveform correlation. The event assignments are inferred from nearby frames. Index 11 matches menu openings at 195.409 and 280.209 s. Index 6 matches targeting at 328.977, 356.134 and 363.131 s. Index 3 matches navigation, 1 backing out and 4 accepting a choice or advancing dialogue. These sound choices are independent of the local volume and mono mix.

MainMenuWidget at 0xf9ef0c binds separate main and system lists. The action equipment widget binds icon, TP cost and recast controls around 0x5239c0. The recording shows the right panel partway in at 195.5 s and settled by 195.7 s. At 280.2 s the left edge is just visible and it settles around 280.4 s. The viewer uses a 260 ms eased slide and 220 ms fade. It hides the interaction heading without a target, uses the recorded action spacing and approximates the gold selection ring. The exact curves, cooldown animation and HUD visibility timers are still estimates. Encrypted forms and styles stayed locked.

## Lock sounds, January 1, 2027

Viewer base eaee45e with the lock arrows. Windows 1.23b, same XIV on Anything index 77f6df6. LockTarget at 0x565e83 calls 0x561bb0 and jumps to 0x566079. The nearby sound request for 0x3B at 0x56606a is on a failed selection path. Neither branch of the lock toggle establishes a sound ID. The display command alone does not identify one either. The SQEX layouts remain locked.

Checked all 83 DAT entries under 03/5B/00 locally. The installed 06 and 01 match Target and Back in effects.pcm byte for byte after decoding. Their use for lock and unlock is Fred’s choice. No dedicated pair confirmed and no Windows run.

## Sound checks on December 31

System effect 04 matches two menu selections that closed the panel at 199.206 and 282.555 seconds (correlations .498 and .442). The previous build used 04 for Start and top-level cancel. Neither was isolated in the recording. Dedicated skill cues remain unidentified.

The local XIV on Anything index helped trace action clips through 0x829040 and the group offsets at 0x103f900. The spear w161/e003 top_snd slots 4 and 5 supply swings, with slot 0 a candidate for contact. Dodo m032/e001 slots 32 and 33 give calls at frames 17 and 15, followed by slots 99 and 100 at frame 18. Slot 31 is the fall at frame 10. Hurt sounds and skill timings are provisional. Two player samples match at 378.235 and 353.702 seconds. Support Desk selects voice set 5 or 14. The choice stays with the player across body changes.

The step lookup at 0x4b77e0 uses the 0807 family. The viewer uses 08070280 for walking and 080700bd for running, which match the recording. Terrain, footwear, volume and distance attenuation still need comparison.

## Menu and targeting follow-up

The 1.23b MainMenuWidget table at 0xf9ef0c leads to list binding at 0x50f4e0. The MenuClose strings around 0x1062978 are associated with boot menus. Neither establishes an in-world sound ID. Effect 04 also matches ordinary confirmations at 202.299 and 203.195 seconds. A match during a selection cannot establish the sound for cancelling the main menu alone. The chime and skill tones made up here were taken out again on December 30. A clean capture opening and cancelling without navigating would help isolate the close event.

Frames at 331.9–332.5 s show the target glow continuing after acquisition. The local reticle spins 3.7 radians with a decelerating sweep, then fades into three inward darts. Motion and radii are viewer choices. The desk preview checks geometry alone.

January 1, 2027, working tree based on cba7127. The earlier recording notes put the pulse near 0.9 s. The viewer uses 7 radians per second. The bright yellow comes from Fred’s recollection. Its RGB multipliers (1, 0.91, 0.18) and intensity are local estimates. No exact retail colour or intensity curve verified. In fight.chr the closest two levels of each dodo have 2,040 feather indices and the buzzard has 2,292, with flags 3 and alpha cutoff 19. The old light skipped these blended meshes. Checked a dodo in its rest pose at 0.20, 0.67 and 1.12 s with simplified lighting in work/scratch/gold. The preview checks the light on the texture. The PS3 still needs a check in motion.

## Audit of interface, battle and sound, December 30, 2026

Made on the combined tree. The recording was compared frame by frame around 346.9 to 349.2 s, and at single frames elsewhere. The combined viewer itself was built but not drawn, so its side of the comparison is the code and older RPCS3 pictures.

### The game's own hit effects

`data/15/D9/00/00.DAT` holds the effects all fights share: 248 schedules, 197 scenes. `normal_dam` in it is the schedule every plain attack of the spear calls. It holds only an ActionSelectDamageMcc clip.

What that picks was read in the client at 0x7a1810 with llvm-objdump. One word of the result decides. Bits 27 to 30 say what sort of result it is, 1 for damage. Then:

| Bits | Picks | Values |
| --- | --- | --- |
| 0 and 1 | Strength | 0 dkpv_s, 1 dkpv_m, 2 dkpv_l, 3 dkpv_crit |
| 2 to 5 | Attack | 1 dkpa_zan, 2 dkpa_totu, 3 dkpa_da, 4 dkpa_sya, 5 dkpa_mu |
| 6 to 8 | One more, 1 to 3 | Not followed |
| 9 to 14 | Result | 1 dkdt_sway and nothing else, 3 dkdt_norm, 4 dkdt_kill, 6 dkdt_pier, 7 to 10 shields and magic shields, 11 to 20 knocked back, 24 dkdt_blin |

All of them play together. The word came from the server, so the files do not say when a hit is large.

Lines without a picture (line_middle, rline) are ManyGenerateDrawLine: sprays of lines with their number, life, two colours, speed, drag, fall, length and widths. The second byte of MatrixRoot is 4 for what faces the eye and 5 for what stands in the world. That is a reading of ours: it fits every scene that has angles.

| Group in the pack | Names | Length in frames | What it says |
| --- | --- | ---: | --- |
| vomume | dkpv_s, dkpv_m, dkpv_l, dkpv_crit | 38 | How hard the hit was |
| damtype | dkdt_norm, dkdt_kill | 38 | An ordinary hit or the last one |
| buturi | dkpa_zan, dkpa_totu, dkpa_da, dkpa_sya | 12 to 18 | Slash, thrust, blunt, shot |
| | dmt_sway, dkbl_prot, dkdt_blin | 22 to 28 | Evaded, protected, blind |
| | comb_lv1 to comb_lv4 | 36 to 42 | Probably combos, with sounds 8BE0004D to 50 |

dkpv_m is a glow of glo_4_0: warm white for 2.5 frames, twice as wide by 4.5, pink-brown and gone by 15. dkdt_norm is a ring of hit_sonic over 22 frames. dkpa_totu is three layers of kona1 over 9 to 12. The recording shows the same at 348.2 to 348.5 s: white-gold, then a pink-brown haze. There is no trail behind the spear. Rays and thin sparks do fly: an earlier version of this page said they do not, which was wrong. They are the sprays above.

The target schedules of the skills hold ActionSelectDamageMcc 1, 2, 0 and 6 frames after they begin (True, Vorpal, Feint, Heavy). Ours shows the number at 0 for all.

client/vfx/btl/0001 and 0002 are named shoot_at and belong to bows, though their schedule is called nas_vfx like the one the spear asks for.

### Ours and the game's

| Part | From the game | Ours |
| --- | --- | --- |
| Plain hit | Motion, voice and swing frames, swing and hit sounds, the light of the hit | Contact frame (measured from the motion). How fast and wide the lines are |
| Skills | Motions, schedules, sounds, 23 of 81 effect units | Flat drawing, placement, no meshes, no distortion |
| Hurt | Four directions, motions | Angle limits. How much a light hit shows |
| Dodo | Body, motions, calls, spacing by eye | When it bites, reach, wandering, levels 9 to 14, a named one |
| Numbers | Font, hop timed from the recording | Large gold ones for skills and critical hits. No picture of those in the recording |
| Rules | Costs, recasts, about a third of a thousand TP a hit | Damage, hit, critical, daze, experience, healing, automatic turning to the enemy |
| Victory | The motion | That he cheers after every fight. Not seen at 361 or 378 s |
| Level up, falling | Fall motion | Words on the screen, no effect or sound |
| Target ring | Crescent and dart pictures | Its motion. mark_bt in client/vfx/lib/3109 and 3110 is not it: a glowing ring on the ground that the files name after the quest man406. system/ingame has forms for TargetCursor and LockonImage without pictures of their own |
| Skill bar | Icons, order, plate, ring, places | Cooling rim, flash when ready, red and white flash on use |
| Gauges | Pictures, places | Gold remainder after a loss. Level and hint under the target |
| Menu | Sheet, cursor, letters, sound | Filled blue row (the recording has a thin frame), grey rows, button hints, speeds. Support Desk is a test menu |
| Log | Place, colours | One window. The recording has General and Battle. "from behind" is "from the rear" there |
| Top right | Parchment, sun and moon idea | Drawn discs, weather in words. The recording has the moon's phase, date, hour, S and R |
| Not there | | Leve window, party list, icons before names, row of status icons at the lower right |
| Music | Songs, loops, which map | Fade, starting over after a fight |
| Steps | Both banks | Which bank for walking and running, the same on every ground |
| Voices | Two sets | That everybody shares them |
| Silent | | Towns, sea, wind, doors, drawing the spear, skill refused |

The small light at the left of the target gauge is green for near and red for far here. In the recording it is red at 348.3 s in the middle of a hit, so that reading is probably wrong.

### Order of work

1. Done on December 31: hits, critical hits and killing blows from 15/D9. See [battle](battle.md).
2. Words, two log windows, row frame and target panel as in the recording. Remove what is only for tests from the player's menu.
3. Drawing the spear, ground under the feet, ambience.
4. The leve window, party list and status icons, together with the first leve and companion.

## Fred's console, December 31, 2026

Log of 10:49 to 10:51 (`work/results/console/view.log`), the build with the retail hits and the blur of 0.45. The self test ended with 0 errors.

| Where | Pictures a second while playing |
| --- | --- |
| Limsa Lominsa, deep shadows | 30 to 35 |
| Lower La Noscea, light shadows | 58 to 60 |
| Lower La Noscea, deep shadows and creases | mostly 49 to 60, down to 43 |

The blur in the distance costs 1.7 ms in the mine. Outside, leaving it out changes little, because far models are then drawn finer. Creases cost 3 to 4 ms. The heaviest view is the sky of Ul'dah at 18 o'clock: 6077 draws, 33.8 ms.

## A guildleve in the recording, December 31, 2026

What the recording shows, in order: levemete's menu, "Leve Selection", a window with title, client, text, reward, duration 30 minutes, place and objective with the plate on the right, then a window for the difficulty. The plate glows over him for about two seconds. Title, objective, clock and count stand on the left above, the target's name with a sign. At the end a line across the picture and a blue column of light, then a window with gil, bonus and the time taken, and a choice where to go.

Ours follows that order. Different on purpose: no allowances, and a failed plate can be begun again at once. The levemete lists the leves there are, so far one. Not done: aetheryte nodes, the game's own light for beginning and end, its jingles, and items as reward.

Console, log of 12:55 on December 31: 30.0 pictures a second with the setting of 30, and the test ended with 0 errors. That is the build before this one.

## Three Cedarwood hunts, December 31

Local 1.23b files checked with the seven-body pack. Sea puk m002, yarzon m511 and buzzard m020 have battle travel loops but lack the two calm travel loops. We reuse the battle loops. Attack A and B first clips last 29/28, 40/37 and 37/45 frames respectively. The buzzard fall joins ft_ded_1 and ft_ded_3. Sound slots 32, 99, 35 and 31 come from each top_snd/0000. Slot meanings, strike timing, buzzard transparency and the fall transition need visual and listening checks. These are local choices, not measured Windows behaviour.

## Combat feedback, December 31

Local install 1.23b. The packed actions for m002 use wss/base/0002 (63 and 33 frames, vertical roll) and 0003 (55 frames, horizontal spin). For m511 and m020 the a01 clips are 70 and 76 frames. The choice of motion for each ability is inferred. Bahamut lists Backflip and Tail Chase for sea puks. No fire move was added. The flashing red targets follow Fred’s description. Blink rate, vibration, audio choices and attack rules have not been timed against Windows.

## Leve targets on the map

December 31, 2026. Fred's recording at 330 to 333 s, 15 pictures a second, 2548 points wide. Points below are those of a screen of 1280.

- Every target has a red dot about 7 across that stays as it is. It does not blink.
- Round it a faint red ring of 25 to 28 closes in until it is as large as the dot, and gets more solid on the way. Then it begins anew, every 0.456 s.
- There is no sign and no dark disc under it. Over the beast the leve sign stands beside the name.
- Both pictures are in `client/sqwt/common/mapMarker.win32.gtex`: the dot at 500 to 510, 50 to 60, the ring at 220 to 240, 20 to 40.

Ours goes from 27 to 9. How solid it is grows evenly, which is by eye.

## Sword and shield

December 31, 2026, from the local 1.23b install. Joints, frames, schedules and sounds stand in [equipment](equipment.md). Checked for all nine peoples: hand and stow joint lie on each other in the frame of the hand-over, and drawing and putting away agree within 5 cm. The recording shows a lancer only, so no picture of a gladiator was compared.

## Weathered Cane, December 31, 2026

Measured against the local 1.23b install from project revision eac3721. The `2st_emp` draw and stow commands put the cane in the right hand and on the right of the back. Comparing the two offsets gave 0 to 7.6 cm difference across c001–c009. The sole basic attack has voice at frame 10 and swing at 12. Rotation of the right weapon joint changes fastest at 14 across all nine, where we place contact. The casting clips total 90–131 and 103–138 frames. The [cast times](equipment.md) come from server data. No Windows playback comparison.

## Conjurer effects, December 31, 2026

Local 1.23b packs, project base eac3721. The target schedules for Stone, Cure, Aero, Protect and Cleric Stance start at 0 and last 32, 64, 39, 35 and 60 frames. The Stone root list has four entries. Its order table has eight besides the root, including the hit and glow at 6.5 frames. For the selected meshes the vertex block is 11, with 20 or 24 bytes per vertex, followed by block 12 with 16-bit triangle indices. The 2D projection is a viewer approximation. No retail playback comparison.

January 1, 2027. The installed client/sqwt/widget has EquipWidget.form (89,421 bytes), EquipItemListWidget.tpl, ActionEquipWidget.form (33,340 bytes), ActionEquipListWidget.form (5,108 bytes) and ActionEquipDetailWidget.form (3,408 bytes). Layouts stayed locked. Reviewed [scripted input at 77f6df6](https://github.com/ff-on-anything/xiv-on-anything/blob/77f6df69552804abb7ba2bc88f68b64971fb2435/docs/scripted-input.md). It supports frame capture and pad input. No retail frames measured. Window positions and controls are our choices.

The central Gear view uses our own spacing, light and right stick rotation. The eight available places follow the local equipment model. No retail dimensions measured.

## Gear catalog, January 1, 2027

The local Bahamut catalog gives these item IDs, icon IDs, levels, damage and intervals. The installed data/1C/60/00 GTEX headers confirm four 64 by 64 DXT1 resources with one 2,048 byte mip. The lookup follows the 77f6df6 client trace above. These measurements do not verify combat formulas. The viewer still uses slot symbols. See [clothing candidates](equipment.md#johnnys-clothing-ids).

| Piece | Item | Icon | Level | Damage | Seconds |
| --- | --- | --- | --- | --- | --- |
| Bone Harpoon | 4080005 | 70124 | 5 | 13 | 3.3 |
| Bronze Gladius | 4030001 | 70096 | 7 | 10 | 2.5 |
| Bronze Hoplon | 4100709 | 70155 | 8 | — | — |
| Weathered Cane | 5030101 | 70186 | 1 | 4 | 4.0 |

January 1, 2027. Checked the six model sampler names and the sorted texture filenames selected by tools/chara.py. Joined the catalog by equipment point and checked against item categories. Treating the clothing texture number as variant gave 22 rows and 16 distinct icons. The four hand equipment icons and all 16 clothing icons have GTEX format 0x18, 64 × 64 pixels and 2,080 bytes each. The action reader expects 44 × 44 DXT5. The general sign reader already supports DXT1. No artwork added.

Gear layout, January 1. The supplied 2388 × 1254 screenshot shows general attributes on the left, slots over the field and a list above details on the right. The 1280 × 720 spacing and eight-slot navigation are our adaptation. No repair, elemental values or inventory counts inferred.

## Target controls, January 1, 2027

Base 2fd9740 with local Gear, Actions and Cure changes. Square Enix notes for [1.16a](https://forum.square-enix.com/ffxiv/threads/4823), [1.17b](https://forum.square-enix.com/ffxiv/threads/11466) and [1.21](https://forum.square-enix.com/ffxiv/threads/39024) describe party and field cycling in mode A, the default mode and the separate action target enabled by default. See dev1035, dev1083 and dev1302. No new executable trace or frame measurements.

We model mode A with action subtargets enabled. The other filter modes and settings are absent. Screen wrap, tie order, distance limits, priority for attackers, party shortcuts to Cure, R3 lock, camera response and the order of cancel steps are local choices. Check these against 1.23b play. The earlier targeting notes describe the artwork.

## Armoury comparison, January 1, 2027

Project base 2fd9740 with the local targeting changes. Windows 1.23b executable, XIV on Anything index 77f6df6. References to the action list and class selector at 0x52444f and 0x5244da, casting and compatibility fields at 0x523f0a and 0x524010. Gear references include main hand at 0xf0841f, condition warning at 0xf083a0, neck at 0xf091b8 and backpack at 0xf09de7. These establish controls, not the active layout. Forms remain locked.

The [1.20 class tables](https://forum.square-enix.com/ffxiv/threads/32606) guide assignment, cross-class restrictions, caps and the first two traits. These are an earlier baseline. Kept the recorded 250 TP for Feint. [1.21](https://forum.square-enix.com/ffxiv/threads/threads/39024-patch1.21-Patch-1.21-Notes?mode=hybrid) describes five accessory positions and the conditional soul crystal slot. Those remain open. See battle.md for our combat assumptions.

An isolated Mac check used the actual drawing methods and rebuilt sheet at 1280 × 720. With a lancer and borrowed Cure it counted 868 squares in Actions, 701 in Gear, 655 in the picker and 529 in Inventory. These omit the field, log, character and surrounding menus. No retail pixel or input timing comparison.

## Field targeting in the installed client, January 1, 2027

Base 2fd9740 with the local Armoury changes. Static inspection of game.ver 2012.09.19.0001. The executable SHA-256 matched the [XIV on Anything 77f6df6 index](https://github.com/ff-on-anything/xiv-on-anything/tree/77f6df69552804abb7ba2bc88f68b64971fb2435). Addresses are Windows virtual addresses. This supersedes the earlier targeting estimates.

- The handler at 0x565e10 treats input 9 as confirm. With a character it goes to 0x562c60. With none it calls 0x5655f0 with the facing check enabled, then sets the cursor at 0x562d30. If the search fails, 0x565660 uses the local character from 0x4d72e0. The same pointer anchors directional search and cannot take a lock.
- The cursor starts with range 50 at 0x566aa3. The accessor at 0x569870 reads the current value, which scripts can change. 0x5346d0 checks visible bounds, 3D range and a separate validity callback. It measures horizontal distance at 0x534a5e. Beyond 2 the forward dot must reach 0.5. The near path skips that test. 0x569890 returns 0.75. The comparison at 0x534ad2 favours the highest sum of 0.75 times remaining range and 0.25 times 90 times forward dot. We use 1 for nearby characters.
- 0x5639b0 tries directions 0 or 1, then 2 or 3 when already targeting. 0x534bd0 compares projected horizontal positions. We use the head position and crowd order to break ties. The client uses projected bounds. When starting without a target and the requested side has no match, 0x565ffc calls the search without the facing test. We then take the nearest eligible character, or self if none qualifies.
- LockTarget at 0x565e6c inverts the current flag. 0x561bb0 rejects the local character and requires the first cursor for a new lock. Unlock clears the stored ID and squared distance at 0x561d32. Input 10 at 0x565e94 passes a null candidate through a validity check and calls 0x562d30 for the active cursor. 0x55e7ed writes the empty ID. There is no separate unlock step in that branch.
- Confirm and cancel names follow the observed branches. The script filters, active range overrides, physical buttons, party starting order, bar transitions, auto-attack stop and camera smoothing have not been established by this trace. Those remain viewer choices. No Windows execution or encrypted layout inspection.

## Party cursor and locked third-person camera, January 1, 2027

Local Windows 1.23b executable and XIV on Anything 77f6df6, same hash as the field targeting trace. Project base 2fd9740 plus the shared Armoury and targeting changes. Static inspection only.

The table at 0x56226c routes display states 6 and 7 to DisplayPartyTarget and DisplayPartyTargetDecided at 0x56217e and 0x5621d2. The first uses the control at offset 0x84. The decided state shares offset 0x78 with the main and enemy decided displays. The script binding at 0x739607 leads through 0x6e52e0 and 0x75f060 to 0x777f50, which selects a cursor by index. The setter at 0x75b6c0 supplies an index and character separately. These establish distinct displays and cursors. The first row, cycling order and exact confirmation rules remain unverified. We use ↑ for self and ↓ for the companion initially. Browsing preserves the primary target. Confirm changes it, cancel keeps it, and Cure uses the temporary recipient.

The CameraActorContextTPS_Lock table at 0xff110c points to update 0x7f7260. This is the locked counterpart of the ordinary TPS camera we use. The client also contains other camera contexts.

- Entry 0x7f1bd0 or 0x7f4ce0 starts at zero horizontal offset and steps the camera 30 times. One path retains eye height relative to the old focus, the other sets 0.5. We use 0.5.
- At 0x7f6759 the focus moves from the target towards the player by 0.3 plus 0.6 times the absolute orbit angle divided by 120 degrees. Straight on, this puts it 70 percent of the way from the player to the target.
- At unit sensitivity, full horizontal input changes the angle by 0.04 rad per 30 Hz tick with a 110 degree limit each way. It also moves the eye sideways by 1.5 divided by one plus half the eye-to-focus distance per tick. The neutral branch near 0x7f6a32 returns the angle by the smaller of 0.03 and one tenth of the remaining magnitude at one tick. Height changes by 0.15 per tick, bounded at −5 and 8 before clearance.
- 0x7f4b20, 0x7f6330 and 0x7f63f0 give the preferred eye, radius and permitted displacement. The horizontal allowance blends from the smaller of 4 and zoom minus 0.3 towards 1.5 over 15 units. Eye and focus each move halfway to their goal per tick, scaled linearly with elapsed ticks up to a full step at 0x7f7353.
- The viewer uses the player's existing pivot and the target's chest in place of the client attachment transforms at 0x663f80 and 0x663ce0. It keeps the PS3 wall and terrain checks. Test full horizontal travel, close zoom, slopes and tall opponents. The eye can retain a sideways offset after release. At close zoom and large separation a character can leave the frame. No Windows or PS3 comparison in motion yet.

January 1, 2027, at cba7127. The 30 entry steps remain in the solver. The viewer now uses their result as a destination and swings into it with the free camera spring. The R2 hold, 150 ms threshold and easing are local choices. A Mac check swept starting angles every 10 degrees with three zooms, three target heights and two clearances. For a stationary target the largest first yaw change was 8.90 degrees at 30 Hz, 2.91 at 60 and 1.01 at 120. These figures use a fixed clearance in work/scratch/spring/turn.cpp, without scene geometry.

## Early HUD icons

January 1, 2027, at 6990000. Compared Fred's two undated screenshots with local Windows 1.23b textures. The images do not establish a patch date. IDs below are hexadecimal.

| Picture | Installed resource |
| --- | --- |
| Hungry, Hungry Opo-opos | 1C5B0016 with frame 1C5B0005 |
| Herbal Remedy | 1C5B0015 with the same frame, already used by tools/ui.py |
| Clock | 1C59006F, already packed |
| Sheathed and drawn swords beside the bar | 1C590079 and 1C59007A |
| Blue symbol, bag and menu | 1C59007B, 1C59007D and 1C59007F |

Composited the frame and cropped the same 164 by 256 region as tools/ui.py. At 80 by 125, RGB correlation over opaque pixels within three pixels of the card position was 0.82 and 0.81 respectively. Swapping the pictures gave 0.36 and 0.34.

Of the 476 square 64 pixel pictures in 1C/5C, 1C5C00C7, 1C5C00C8 and 1C5C00CC resemble slots 1, 2 and 4. Slot 2 is weak. The speech symbol 1C59007E also differs. No clear match for the other seven actions including the Circle Slash burst in these pictures or the 174 square 44 pixel icons in 1C/5D. This does not establish their absence elsewhere. No skill IDs, stamina costs or timings inferred.

## Early action gauges

January 1, 2027, at 6990000. The Windows 1.23b executable names Window_ActionGaugeWidget at file offset 0xbc1b5c beside Window_ActionMenuWidget. The ActionGaugeWidget form and template filenames survive in standard and SD versions under client/sqwt/widget. Their contents stayed locked. No literal stamina in the ASCII or UTF-16LE strings checked. A widget name does not identify its rules.

The two later uploads match the original Herbal Remedy picture pixel for pixel. In that 1277 by 715 picture, the ten small fills start around (424 + 44 × slot, 658), counting from zero. The visible interiors are about 32 by 6. Slot 4 is blue. Slot 6 has about five lit pixels across. Its fill is full in the other scene. TP lies below. Beside Circle Slash the orange and blue strips occupy roughly (848,463) to (974,470) and (806,473) to (908,479), excluding the far edge. These are visible lengths. The maximums, costs, recovery and relation to stamina remain unknown.

January 1, 2027, again. More of the alpha's screen is in the install than was thought. 1C590080 to 83 are the tilted plates under the slots (round, steel, bronze, olive), 1C5900C2 to C5 the same from the front. 1C5D0422 to 044C are free-standing signs, 64 points wide: 0422 is the sword of slot 1, 0429 the shield of slot 4, 0444 resembles Rampart. The gauge with brass ends stands upright at (984,857) to (1004,908) of default.win32.gtex. Not found: the orange and blue strips with a pale middle (that sheet has blue, green and pink ones with a dark middle), the steps of the effect gauge, the ring, the signs of slots 2, 3, 5, 8, 9 and 10, and the speech sign.

Sounds: 1,712 short clips from seven folders were compared with the recording of the alpha by how their loudness rises in 24 bands. data/03/5B/00/03, the cursor, comes first of all at eleven moments, three of them slot changes (0.39 to 0.73). 03/5B/00/01, going back, comes first at 37.47 s and 44.11 s, when the bar is closed. The viewer already plays both there. Nothing stood out when an action was confirmed. Spells were not identified.

January 1, 2027, at cba7127. Around [18 seconds in the alpha recording](https://www.youtube.com/watch?v=-6oiev4WTuc&t=18s), the Scourge and Exaltation sequence shows a pale lavender strip in a dark indigo track. The tint and use of the top of TP are our approximation. Checked the seven UI effects in effects.pcm against the decoded local 03/5B/00 files. All seven matched byte for byte. This confirms the pack contents only. The earlier alpha sound comparison above remains the evidence for the two matches.

January 1, 2027, starting from 8c88a70. Compared the two supplied early screens with the installed default.win32.gtex. The dark tabs at (165,715) and (726,707) measure 44 × 26 and 40 × 23. The 120 × 120 crop at (779,324) is a four-point metal ring. The strip at (187,303) is the foot of a window. The gold arrow at (200,20) in mapMarker.win32.gtex points up. These are visible art matches for use here. There is no proof of which windows used them. The two 32 × 4 fills used for stamina are gold and blue. We tint the gold and bend both into slices. No rules or button timings inferred.

January 1, 2027, at 5e97556. Fred’s close-up shows the curved orange slice. Checked dimensions of 1,151 decoded pictures under data/1C/59. The only strips up to 24 pixels high and at least 1.6 times as wide as high were the two 32 × 4 fills above. No separate glowing slice confirmed. The viewer brightens the same arc for the first 0.20 s of a spend. This does not establish how the early client did it.

Compared six vertical RGB samples per strip against common, common_c and system/common default.win32.gtex at native scale. No exact column match. Scaling, tint and blending could change the colours. The local preview uses the supplied pictures for the scene and fill samples, including the dark part of slot 6 for empty space. It establishes placement only.

January 1, 2027, TP dividers on the working tree at 8c88a70. The magnified crop of our viewer shows a plain 2 by 10 rectangle from `alphaPoints`. Both earlier screenshots have five shaded marks, 72 pixels apart. The bright centres begin at x 494 and 495 respectively. All ten have the same 11-pixel centre profile. The top is brighter than the foot.

Checked 207 GTEX sheets under client/sqwt and 9,960 readable textures in data/1C. Fifteen other DAT files had no GTEX header. Looked for narrow pictures and compared 3 by 11 samples with bright centres and darker sides in both orientations. No confirmed standalone match. The closest sample in that search came from the seam at (989,864) on common/default.win32.gtex, 11 by 3 in the upright gauge. The pack already has it turned on its side in Rail. We use it with the bright end up. This is a visual choice. The search cannot rule out a differently sized, tinted or combined sprite.


## Medicine icons

January 1, 2027, starting from 7447c89. Checked five item icons against the local 1.23b install. In Potion, Hi-Potion, Ether, Hi-Ether and Elixir order, the item IDs in the local Bahamut table are 3020001, 3020002, 3020101, 3020102 and 3020201. Their icon numbers are 60019, 60020, 60023, 60024 and 60027. The textures at 0x1c5f0013, 0x1c5f0014, 0x1c5f0017, 0x1c5f0018 and 0x1c5f001b are packed at 44 × 44. The sheet still fits in 896 rows, with 895 used. The buttons, kit, recovery amounts, timing, earlier skill levels and attack costs are local choices.

## Timed guard impact

January 1, 2027. Starting from 3271498, verified again with the 98-clip pack after 7f5aba2. The Bronze Hoplon table client/chara/wep/w031/equ/e008/top_snd/0000 points to 0x8a290002 at byte 4. Stream 0 decoded to 18,944 mono samples at 22,022 Hz. The packed samples matched exactly. This identifies the shield bank. The retail selection for a successful guard remains unconfirmed.

### January 1, 2027 — Scepter and magic

Local 1.23b files, project base 5aaa605. In c001 stf_emp the hand takes the weapon at frame 17. The stow command is at 21 but the hand is still sliding along the shaft. By 24 the left hip agrees with the draw pose. Using three extra frames passed the 8 cm check on all nine skeletons. Attack cues at 6 and 7, right hand furthest forward at 10 on c001. Shared rhand_nmg and lhand_nmg both request 615e0001 at frame 10. Starting it on acceptance is our choice. No recording comparison.

### January 1, 2027 — Sword and shield guard

Local 1.23b files, project base 5aaa605. In c001 swd_sld bid/base/0001, frame 0 to 10 of cbbm_grd1_f_1 raises n_buki_r from 0.850 to 1.123 and n_buki_l from 0.805 to 0.880. In cbbm_grd2_f_1 the right ends at 0.786 and the left at 1.152. At frame 8 the left has moved forward from 0.369 to 0.588. Both pairs are present for c001 through c009. We choose the second pair with a shield and the first without. Retail selection was not measured.

### January 1, 2027 — Spell contact

Local 1.23b, project base 5aaa605. The RaptureSoundClip IDs for mgc/0513, 0510, 0503, 0502 and 0501 are 286d00e6, 286d0026, 286d00f1, 286d005f and 286d0089. Stream zero matched packed PCM at 74, 76, 99, 101 and 103 byte for byte. This checks the clips, not the retail mix. Inspected projected layers at frames 5, 9 and 15. No retail capture comparison.

### January 1, 2027 — Attack spell size

Local 1.23b, project base 5aaa605. Counted distinct textured models returned by particles.scene with flat=True against SPELL_MODELS. We select 4 of 4 for Stone, 4 of 5 for Aero, 2 of 3 for Thunder, 2 of 4 for Blizzard and 2 of 3 for Fire. This does not measure how many are visible together. Mesh motion and UV animation are missing.

In work/scratch/impactsize/preview.py at frame 9, approximate camera depth 12, the Fire pixels reaching at least 24 in any channel covered a box 38 by 110 before and 69 by 199 after. Black background and nearest sampling. This compares two desk projections, with no matched Windows or console frame.

### January 1, 2027, spells inside big enemies

Local 1.23b, project base 5aaa605. work/scratch/spellfit/preview.cpp draws the packed layers over the bodies of fight.chr with a depth buffer, at rest and seen from the front, one moment per spell. Share of the light over the body that shows, eye 7 m from its front, before: dodo 97 to 99%, Old Stumpfoot 0 to 19, aldgoat 0 to 2, rock crab 54 to 80, puk, yarzon, buzzard and bomb 100. After: 98 to 100 for all. The same at 2.5 and 15 m within three points. No walls, no player in the picture and no matched Windows recording. How the client places these effects on big bodies was not measured.

Weapon hits in work/scratch/hitfit/preview.cpp, the same way with the player 2 m from the middle and the eye 5.9 m behind him. Three sets of shared hits and two lancer skills, without the sprays. Before: aldgoat 4 to 34%, Old Stumpfoot 93 to 98, rock crab 95 to 98, the others 98 to 100. After: aldgoat 95 to 100, all others 99 to 100. At 1.5 m the aldgoat goes from 4 to 34% to 40 to 65.

### January 1, 2027 — Spell motion

Local 1.23b, project base 5aaa605. The five attack scenes now select all 19 distinct textured models found by the flat reader, in 24 layers. This count excludes model alternatives on generators. Channel 51 lane 0 gives three offsets. Aero channel 65587 lane 0 turns from 1.011 to −11.074 radians on Z. We apply that roll in the camera plane. Channel 50 lanes 0 and 1 drive texture offset and scale in our projection. We sample twelve Fire frames and eight each for the two Aero wind layers and ring. Some late ring frames are identical.

The Thunder afterglow and Blizzard dust have four-vertex blocks of stride 28. The UVs at byte 12 advance in halves and quarters respectively. Thunder uses four cells. Ice repeats sixteen cells over 64 blocks. We show one cycle across the layer life. The 32% glow strength, sampling and timing are viewer choices. Checked seven desk frames per spell without a matched Windows recording.

### January 1, 2027, when ordinary attacks land

Local 1.23b files, project base 5aaa605. In client/chara/mon/*/act/emp_emp/btl/base/0001 every ordinary attack has two schedules. They share their sounds and differ in when the second motion begins. The first waits for the whole first motion, the second leaves earlier. Those frames, first and second attack: m032 20 and 24, m002 18 and 19, m511 29 and 27, m020 20 and 24, m028 21 and 15, m035 30 and 29, m013 30 and 29, m510 30. Measured over the joints, the furthest reach forward falls within four frames for the dodo, sea puk, buzzard, rock crab, jellyfish and the first bomb attack. The yarzon's reach has several peaks, two of them at 29 and 27. The second bomb attack and both of the aldgoat show no clear peak. We take the earlier change as contact. Probably it is the attack thrown back by a guard, as the files also hold cbbm_atk_a_rac. That is a guess from the name and the times.

The player's guards, cbbm_grd1_f and cbbm_grd2_f, are 10 and 35 frames. The first raises the weapon or shield, in the second the hips go back 12 to 36 cm within twenty frames and return to the raised pose. So the second is read as the recoil of a blow. Both mostly end close to the loop cbbm_grdNid_2lp, except the unshielded sword on c004, which is not used yet. Nor are cbbm_grdNid_3, which lowers it, and cbbm_dmg_brace.

### January 2, 2027, casting and spell meshes

Local Windows 1.23b files at project base da82cf2. Both shared hand schedules put 615e0001 at frame 10. There is also a sound instruction for 07fe0007 at 14 after ChantSync. Its role is unclear and we left it out. The ten release clips match decoded stream zero byte for byte in the staged effects.pcm. The target sound instruction is at target frame zero. Fire calls the target at frame 1, the other four attack spells at 0. RaptureActionSelectDamageMccClip is at target frame 13 for Stone, 0 for Aero, 10 for Thunder, 1 for Blizzard and 7 for Fire. Using those for visible reactions is our interpretation.

Cure has two layers using the same 315 vertices and 480 triangles. The turns about X run from −1.21 to 2.72 and −0.27 to 3.91 radians. Protect has two tracks ending 0.48 m above and below their start. Thunder uses textured surfaces of 384 and 288 triangles. Fire has 49 vertices and 80 triangles on the flame. The two texture references on Fire and Cure include dist01 and dist_uv_f respectively. We use the second image's red and green channels and group 49 lane 0 for displacement at each vertex. The shader equation, rotation order, world scale and distribution of generated particles have not been confirmed against Windows playback.

Channel 54 on Fire's flame generator starts at 5. Cure's glow generator rises from 1 to 5 in 17.5 frames starting at frame 20. Thunder's GenerateTimeArea points to the afterglow and rises from 1 to 6 over 7 frames starting at 8. We count crossings at half frames. The two Stone alternatives are 52 bytes apart and use opposite halves of the rock texture.

At the desk, using the viewer's projection code over black at 10 m in work/scratch/magic, peak square counts sampled every quarter frame were Fire 406, Thunder 666, Cure 960 and Protect 832 per recipient. Starting all ten effects together with Protect twice reached 3727 of 4096 before the HUD. This is a stress check. No console times or matched Windows frames.
