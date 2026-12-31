# Getting started

For whoever wants to build this, by hand or with Codex or Claude Code. The code is here. The game is not: nothing of it is in this repository, and nobody can give it to you here.

## What you bring

| What | For | Where it goes |
| --- | --- | --- |
| Your own install of FINAL FANTASY XIV **1.23b**, the one from before A Realm Reborn | Maps, bodies, motions, icons, sounds | Anywhere. You give its path to the tools |
| A Mac | The `.command` files use macOS's own tools. The Python and C++ tools and the desk may run on Linux, which has been tried little | |
| Python 3 with numpy and Pillow, a C and a C++ compiler | Making packs | `python3 -m pip install numpy Pillow`, `xcode-select --install` |
| [PSL1GHT](https://github.com/ps3dev/PSL1GHT) with its compiler, `rsx-cgc`, and libogg and libvorbis from its portlibs | Building for the PS3 | `export PS3DEV=/where/ps3dev`. The code was built with the versions of December 17 to 22, 2026 (90882e3 to d39070a) |
| Docker | Checks without a PS3. Not needed to play | |
| [RPCS3](https://rpcs3.net) | Playing on the Mac | `export RPCS3=/where/RPCS3.app` |
| A PS3 of your own that runs homebrew, with webMAN | Playing on the console | Its address on your network, alone on a line in `work/ps3-address.txt` |

## First steps

1. **See that it compiles.** With Docker running: `bash ps3/desk/docker.sh syntax`. The first time it makes an image, which takes some minutes. It needs neither the game nor the toolchain, and ends with `PASS no errors and no warnings`.
2. **Make one map.** `python3 tools/maps.py "/path/to/FINAL FANTASY XIV" mine`. The mine is the smallest. This also makes the characters, the sky and the interface. Everything lands in `work/`, which git leaves out.
3. **Make the sounds**, if you want them: `python3 tools/sound.py "/path/to/FINAL FANTASY XIV"`.
4. **Play it through without a picture**: `bash ps3/desk/docker.sh quick mine`. It has to end with PASS.
5. **Make the other maps**: the same as step 2 without `mine`. That takes long. The guildleve needs `lower-la-noscea`.
6. **Play.** In the shell where `PS3DEV` and `RPCS3` are set: `bash "Fly in PS3 Viewer.command"`. For the console: `bash "Send Viewer to PS3.command"`. A double click in Finder does not see what you have set in a shell.

Buttons are in the [README](../README.md). For the first guildleve talk to Idrielle, by the docks of Limsa Lominsa or in Cedarwood. She has a sign beside her name. To make your own, or have an agent make it, see [making guildleves](making-guildleves.md).

## With Codex or Claude Code

Open this folder in either. Codex reads `AGENTS.md` by itself, and Claude Code gets the same page through `CLAUDE.md`. A good first message:

> Read AGENTS.md, docs/getting-started.md and docs/worklog.md. My game is at (path), my toolchain at (path). Check what is set up, tell me what is missing, and do not change anything yet.

What helps after that:

- One subject at a time, small enough to try in ten minutes.
- Ask it to say what it only built, what it saw drawn, and what ran on a real console. Those are three things.
- `docs/worklog.md` has the history and, near the top, what could be next.

## Sharing what you made

Code, notes and numbers are welcome. Leave out everything made from the game: packs, pictures, sounds, dialogue, and screenshots in issues as well. `.gitignore` keeps out `work/` and the usual endings, but look yourself before you push. New sources get a line in [sources.md](sources.md), and code under the AGPL is not copied in.

This is a fan's project. It has nothing to do with Square Enix, who own FINAL FANTASY XIV.
