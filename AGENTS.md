# FFXIV 1.23b on PS3: how to work on this

For Codex, for Claude, and for anybody else who changes something here. Fred owns the project and decides. Read this, then `docs/worklog.md` (where things stand and who has which files), and then the page in `docs/` about the part you touch. `README.md` says what the viewer can do and how to steer it.

New here, or not on Fred's Mac? Read "On another machine" below as well, and [docs/getting-started.md](docs/getting-started.md) for how to set it up.

## What it is

A new client for the original FINAL FANTASY XIV (1.23b), written from nothing for a real PlayStation 3. It reads the files of Fred's own install. It is for one player, him, with AI companions. **Permanently offline.** Gameplay, saves, progression and AI run locally, including on first launch. No server, sign-in, telemetry or network dependency. Fred’s separate transfer and results commands remain his to start. The aim: the adventurer arrives in the city, does the first steps, and then does guildleves with companions, with Fred's own leves at the heart of it.

The programs: Python and C++ tools on the Mac turn the game's files into packs (`tools/`, output in `work/`). A C++17 program for the PS3 draws them and holds the rules (`ps3/`). A page in the browser shows maps on the Mac (`mac/index.html`).

## On another machine

This page was written on Fred's Mac, and other people work with it too. If you are an agent on somebody else's machine:

- **Fred** in the rules on asking, sending, starting and committing means the person you work for. What the project should become is still Fred Brown's to decide: put larger changes of direction to him in an issue or a pull request first.
- **The paths are his.** `~/Games/FINAL FANTASY XIV` is where his install is, `~/Documents/Codex/...` his toolchain and other projects. Ask where the same things are here, and pass them on: `PS3DEV` for the toolchain, `RPCS3` for the emulator, the first word of `tools/maps.py` for the game. Do not write somebody's own paths into the scripts.
- **`work/` is empty in a fresh copy**, and so there is no recording and no log from a console either. Where a page here says "the recording" or "the log", take its numbers as given. Do not look for the files, and never offer to download the game, its files, keys or firmware: everybody brings their own.
- **Without the game** you can still compile everything (`bash ps3/desk/docker.sh syntax`), run `ps3/desk/leve.cpp` and `travel.cpp`, and work on rules, texts and docs. Say which checks could not run for want of packs.
- **Before anything is pushed**, look at `git status` and at what is new: no picture, sound, pack or text out of the game, no address, no password. That holds in issues, pull requests and their screenshots too.

## Rules that hold always

1. **Retail reference.** Aim for Windows 1.23b behaviour on PS3, with offline play, AI companions and Fred's own guildleves as deliberate differences. Use [XIV on Anything](https://github.com/ff-on-anything/xiv-on-anything) as the primary client reference. Local reverse engineering of Fred's install is allowed, including disassembly, decompilation, shader analysis and static recompilation. Keep generated code, dumps and captures in ignored `work/`. Record the revision and measurements in `docs/retail.md`. Distinguish client observations from server rules and our own guesses. Leave encrypted layouts locked.
2. **Licences.** The Bahamut server and the XIVLegacy decomp are AGPL: facts from them (numbers, ids, places, the meaning of a field) are fine, code and texts are not. Whatever is new gets its line in `docs/sources.md`.
3. **Game data stays on this Mac and on Fred's PS3.** That is `work/`, `mac/maps/`, the recording (`*.mov`), every picture of the viewer, and the game's folder. Never commit it, upload it, paste it into a web page or send it anywhere. `.gitignore` leaves it out: keep it so.
   **Assets come out of the install.** Models, motions, icons, sounds, effects and timing are read from the person's own copy of the game by `tools/` and packed into `work/`. So do not make up stand-ins, do not scale one model into another, and do not ask Fred for GLB, FBX or WAV files. Look in the install first: `client/chara/wep` (weapons), `client/chara/pc/cNNN/act` (motions, one folder for each kind of weapon), `client/chara/mon` (beasts), `client/vfx` (skills), `client/sqwt/common` (interface), `data/` (icons and sounds by number). [docs/equipment.md](docs/equipment.md) shows it with a sword and a shield. What gets committed is the tool that reads it, never what it read. If something really is not in there, say so and ask.
4. **Secrets.** Do not open, search or print `work/private.password` or `work/bahamut/.env` in the Bahamut project, `work/ps3/helper.txt` in the Vana port, or any other password or key. If something needs one, Fred types it in himself.
5. **Only read what is outside this folder**: the game (`~/Games/FINAL FANTASY XIV`), the toolchain (`~/Documents/Codex/2026-12-26/wou/work`), the Bahamut project (`~/Documents/Codex/2026-12-20/the-bahamut-server-code-has-been`). Other projects of Fred's live there. Do not start, stop or change his server.
6. **Fred starts what goes to the PS3.** Do not send files to it, delete any there, or scan his network. Say what to open and what to look for. RPCS3 opens on his screen, so ask before the first run.
7. **Do not overwrite what somebody else changed.** Three work on this by turns. See "Working together" below.
8. **Say only what was seen.** "Drawn at the desk", "runs in RPCS3" and "on the console" are three different things. Never write that something runs on the console before a log from there says so (`work/results/console/view.log`).

## Where things are

| Path | What |
| --- | --- |
| `ps3/main.cpp` | Start, maps, shaders and their variants (`Programs`), drawing the world, shadows (`Shadows`), blur (`Focus`), creases (`Creases`), the self test, the main loop |
| `ps3/hero.h` | Bodies, motions, bending, swinging, walking (`Ground`, `Person`, `Poses`, `Crowd`) |
| `ps3/play.h` | Settings, menus, buttons, what the interface shows. Included in the middle of `main.cpp` |
| `ps3/battle.h` | Rules of a fight. Draws nothing and says nothing. Included in `main.cpp` as well |
| `ps3/armoury.h` | What one can be: classes and their skills. `battle.h` includes it |
| `ps3/leve.h` | Rules of a guildleve: taking, time, count, pay. `battle.h` includes it |
| `ps3/wardrobe.h` | Which meshes of his body show, of all the clothes he owns |
| `ps3/smear.h` | Blur of what moves by itself. Included in `main.cpp` |
| `ps3/ui.h` | Puts squares, letters and frames together for the interface |
| `ps3/sky.h` `lamps.h` `walls.h` `hidden.h` `folk.h` | Sky and light, lamps, collision, what can be seen from where, who the people are and what they say |
| `ps3/pack.h` `local.h` `rsxutil.*` | Format of a map, writing to video memory, the screen |
| `ps3/*.vcg` `*.fcg` | Shaders. `build.sh` makes every variant, `split.py` makes them fit for a console, `data.S` puts them into the program |
| `ps3/desk/` | Checks without a PS3, see below |
| `tools/xiv1.py` `xivchar.py` | Read the game's files |
| `tools/maps.py` | Makes everything in `work/`. `MAPS` lists the maps. The other tools are run by it |
| `docs/making-guildleves.md` | **Asked to make a guildleve? Begin here** |
| `docs/equipment.md` | **Asked for another class or weapon? Begin here** |
| `docs/` | One page for every subject: what the files look like, how it is done here, what was tried and did not work |
| `work/` | Packs, results, scratch. Not in git. `work/scratch/` is for whatever you need for a while |

`main.cpp`, `hero.h` and `play.h` are where people collide. Prefer a file of its own for something new, as `lamps.h` and `battle.h` are.

## Build and check

Smallest first. Run what fits the change, and say which ones you ran.

| Check | Command | Shows |
| --- | --- | --- |
| Compiles, no warnings | `bash ps3/desk/docker.sh syntax` | Seconds. All three ways the commands build it |
| Runs, everything fits | `bash ps3/desk/docker.sh quick` | About a minute. Self test and a play-through of every map: memory, bad reads, a fight, menus. No pictures |
| Looks right | `bash ps3/desk/docker.sh look limsa 0.6 -0.12 "..." 0` | Minutes. One whole picture in `work/desk/look/look.png`. **Open it and look** |
| Shaders do their maths | `python3 ps3/desk/shaders.py ps3` after a build on the Mac | Runs the finished chip code step by step and compares. `furthest off` has to stay near 0 |
| In the emulator | `Test PS3 Viewer.command` | Builds with the real compiler, draws in RPCS3. `work/results/summary.txt` has to end with PASS. **Every line counts, also one like "does not fit"** |
| By hand | `Fly in PS3 Viewer.command` | Fred plays. Log in `work/results/walk.log` |
| On the console | `Send Viewer to PS3.command`, then `Get PS3 Results.command` | Fred only. Log and pictures in `work/results/console` |

- `ps3/desk/check.sh` holds the details of the first three, with all the letters for buttons. `docker.sh` runs it in a container that sees this project only. The first time it builds an image, which needs the network and Docker, so ask Fred. On Linux `check.sh` runs without Docker, with `KIT` set to PSL1GHT's source.
- Changed a tool or a format? Make one map anew: `python3 tools/maps.py "$HOME/Games/FINAL FANTASY XIV" mine` (needs numpy and Pillow). The mine is the fastest. All of them take long, `seen.cpp` most of all.
- The desk draws with a stand-in for the graphics chip (`desk.cpp`), not with the real shaders. It finds wrong memory, wrong order and wrong pictures, but says nothing about speed. Speed comes from the console's log only: RPCS3 is no measure for it.
- Look at the time in the console's log before making something faster, and compare the same lines afterwards.

## What the PS3 does not forgive

RPCS3 lets all of these pass. The console does not.

- **Writing to video memory**: whole aligned words only. Make it in main memory and copy it with `toLocal()` (`local.h`). No `memcpy`, no struct written straight into it.
- **234 MB of video memory, not 249.** PSL1GHT says the program is made for system 1.92, and that is what such a program gets. The log's line `video memory` says what is left for a map. Limsa needs 102.3 MB and leaves 3.8. Whatever is new in video memory has to be counted against that.
- **Main memory** is 256 MB for everything, with packs, bodies and system in it.
- **What the chip still reads must not change.** It is up to two pictures behind. Room is used again three pictures later (`Poses` in `hero.h`, `Turns` in `ui.h` and `main.cpp`, `Slots` in `sky.h`). `waitRsx()` before something is freed or replaced as a whole.
- **`settle()`** after drawing into a picture and before looking it up.
- **Vertex programs** go through `split.py`: a console drew nothing with steps that use both units at once.
- **Numbers patched into fragment programs** have their two halves swapped, and the chip needs a copy for every picture in flight. See `Programs`.
- **The compiler for shaders** (`rsx-cgc`, December 17 to 22, 2026) is stricter than later ones. Compile with the one in the toolchain.
- **Three pictures in turn**, 16.7 ms each at 60 a second. The chip and the main processor work side by side, so each has its own 16.7 ms.
- **Big-endian**: the tools write the packs that way.

## Numbers that stand in two places

Change both, or it breaks in quiet ways.

| Here | And there |
| --- | --- |
| `CAST` in `tools/chara.py` (order) | `Folk::people` in `folk.h`, and `me` in the settings |
| `ROLES` in `tools/chara.py` | `enum Role` in `hero.h` |
| `MOTIONS` in `tools/chara.py` | `Body::motionName` in `hero.h` |
| `SETS` in `tools/fight.py` (order) | `Armoury::Work` in `armoury.h` |
| Sounds in `tools/sound.py` (order) | `Cues::Sound` in `cues.h` |
| `HITS` in `tools/particles.py` (order) | `Hits::Set` in `hits.h` |
| `ACTS`, `BITES` in `tools/fight.py` | `Body::actName` in `hero.h` |
| `THINGS` in `tools/fight.py` (order) | `gear.bodies[...]` in `main.cpp`, kinds in `battle.h` |
| Structs in `pack.h`, `hero.h`, `sky.h`, `ui.h`, `walls.h`, `lamps.h`, `hidden.h` | The writer in `tools/`. `static_assert` says which one |
| `SPRITES` and then `SIGNS` in `tools/ui.py` (order) | `enum` of sprites in `ui.h` |
| `SLOTS` in `tools/chara.py` (order) | `enum Slot` in `hero.h`, the bits of `worn` in the settings, `guard` in `battle.h` |
| `SECOND` in `tools/chara.py`, `GARMENTS` in `tools/ui.py` (order) | `garment()` in `play.h`, the end of the sprites in `ui.h` |
| `MAPS` in `tools/maps.py` | `work/maps.txt` (written by it), names of places in `play.h` |
| Distances in `Shadows` (`main.cpp`) | `shade.fcg` |
| Rows of Configuration in `play.h` | `Settings::entries`: the same order. Keys in `settings.txt` keep their names, or Fred loses what he chose |
| A new shader or variant | `build.sh`, `data.S`, `Programs` in `main.cpp`, the list in `desk/desk.cpp`, `desk/shaders.py` |
| Homes of the dodos in `battle.h` | The ground of `lower-la-noscea`: they have to be reachable from where he begins |

## How the code is written

- Names are plain English words that say what a thing is for a reader of the game: `crowd.leave`, `hero.firm`, `battle.fallen`. No prefixes, no abbreviations but the usual ones.
- A comment says why, or what was tried and failed. It does not repeat the line.
- Wide lines are fine, small helpers too. No new library without asking Fred.
- Nothing is allocated while a picture is made, but vectors that keep their size.
- Texts for the player are short and in the game's tone. They are made up. Do not copy sentences out of the game.
- `docs/` and commit messages in the same plain way: short sentences, what and why, numbers with where they were measured.
- Change what the task needs and leave the rest. No reformatting of files.

## Working together

1. **Before**: read `docs/worklog.md`. If somebody has claimed a file you need, ask Fred. Otherwise write your line under "Who has what" with the files you will change.
2. **Start from what is on this Mac**, not from an older copy. With git: look at `git status` first. What is changed there and not yours belongs to somebody, so ask. Commit only what your task changed, with Fred's yes, and push only when he asks for it.
3. **One subject at a time**, small enough that Fred can try it in ten minutes.
4. **After**: run the checks, look at the pictures, bring the page in `docs/` and the table in `README.md` up to date, take your line out of "Who has what", and write an entry at the top of the log: what changed, how it was checked, what was not, what the next one should know.
5. **Leave changes ready for Fred to test on his PS3.** For changes that affect the viewer, rebuild the affected packs and the real console build locally. Stage the matching EBOOT.BIN and packs in ignored `work/console/pkg/USRDIR` and verify them. Preserve his map selection and saves. If anything prevents this, say exactly what is missing. Stop before any console or network step. Only Fred starts the transfer and retrieves results.
6. **For Fred**, at the end: what to open, what he should see, what to look out for. Plain words.

Claude works from a copy in the cloud and puts files back into this folder. So Claude compares every file with the one here before writing, and does not write over one that has changed since. Claude cannot commit from there, so Fred or Codex does it. Codex works in the folder itself.
