# What comes from where

| Source | Licence | Used for |
| --- | --- | --- |
| Local viewer and recording | Our own code | Terrain mask coordinates, parchment fits, camera framing, three scenery filters, feather detail, sky fill and softened creases. Enemy marker timing judged from Fred’s recording. Images from his local install |
| [XIV on Anything](https://github.com/ff-on-anything/xiv-on-anything) | MIT | 1.23b function metadata at 77f6df6 for local icon and sound lookup, camera and movement analysis, client architecture, D3D9 sampler settings and scripted input reference for the retail audit. No code imported |
| Square Enix [1.19](https://forum.square-enix.com/ffxiv/threads/24910-patch1.19-Patch-1.19-Notes) and [1.20](https://forum.square-enix.com/ffxiv/threads/32606) | Square Enix | Earlier leve and lancer rules for comparison |
| [Seventh Umbral](https://github.com/jpd002/SeventhUmbral), Jean-Philip Desjardins | BSD, 2 clauses | The formats of chunks, textures and layouts. Read, then written anew |
| [XIVLegacy decomp](https://github.com/XIVLegacy/xivl-decomp) | AGPL 3 or later | Facts: the order of the angles, the layout of skeletons and motions, which picture is what. No text or code taken |
| [XIVLegacy opcodes](https://github.com/XIVLegacy/xivl-opcodes) | MIT, data CC BY 4.0 | Later, for the network. Name them if data is used |
| [Bahamut](https://github.com/BahamutXIV/bahamut), the server | AGPL 3 | The private server. Zone names and places. Do not copy its code into the client unless the client is to be AGPL too |
| [Bahamut launcher](https://github.com/BahamutXIV/bahamut-launcher) | MIT | Later, for signing in |
| [XIV on Anything](https://github.com/ff-on-anything/xiv-on-anything) | MIT | The real client on the Mac, to compare with |
| [meshoptimizer](https://github.com/zeux/meshoptimizer) 1.3, Arseny Kapoulkine | MIT, see `tools/meshoptimizer/LICENSE.md` | Simpler models, and a better order of their corners |
| Local 1.23b data/1C/5D and data/03/5B, Fred’s Dec 30 recording | Private local assets | Lancer icons, UI effects and menu timing. Decoded locally with tools/interface.py |
| Local PSL1GHT audio/audio.h and audiotest | See ps3/LICENSE-PSL1GHT | CellAudio port format and read index. Interface mixer and synthesized fallback in ps3/cues.h |
| Vana port: `rsxutil`, `local.h`, `split.py` | `rsxutil` from PSL1GHT's samples, see `ps3/LICENSE-PSL1GHT` | Screen, writing to video memory, shaders for a console |

The PS3 build uses our own shaders and code. Local reverse engineering for comparison is allowed under AGENTS.md. The light is our own: a sun or a moon, more from above than from below, and one highlight. How strong and in what colours comes from the game's tables, and how they make a sky was worked out from their names and from the pictures of the surroundings in the game.

## The private server

In `~/Documents/Codex/2026-12-20/the-bahamut-server-code-has-been`, run in Docker by `work/server.sh`. It listens on this Mac only: 8080 for accounts, 54994 for the lobby, 54992 for the world. A console on the home network will need those opened to it. Trusts: `!trust hire Ysolde` from class level 5.

## Local effects, December 31

XIV on Anything 77f6df6 supplied function locations. Fred’s local 1.23b action records, top_snd tables, voice tables, MS ADPCM effects and recording supplied the comparisons in docs/retail.md. Only the pack builder and playback code belong in git.

The follow-up uses the same XIV on Anything index and local recording for menu and target observations. The tapered arc geometry and four synthesized feedback tones are original. No assets were added.
