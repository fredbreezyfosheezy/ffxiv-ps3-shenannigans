# What comes from where

| Source | Licence | Used for |
| --- | --- | --- |
| [Seventh Umbral](https://github.com/jpd002/SeventhUmbral), Jean-Philip Desjardins | BSD, 2 clauses | The formats of chunks, textures and layouts. Read, then written anew |
| [XIVLegacy decomp](https://github.com/XIVLegacy/xivl-decomp) | AGPL 3 or later | Facts: the order of the angles, the layout of skeletons and motions, which picture is what. No text or code taken |
| [XIVLegacy opcodes](https://github.com/XIVLegacy/xivl-opcodes) | MIT, data CC BY 4.0 | Later, for the network. Name them if data is used |
| [Bahamut](https://github.com/BahamutXIV/bahamut), the server | AGPL 3 | The private server. Zone names and places. Do not copy its code into the client unless the client is to be AGPL too |
| [Bahamut launcher](https://github.com/BahamutXIV/bahamut-launcher) | MIT | Later, for signing in |
| [XIV on Anything](https://github.com/ff-on-anything/xiv-on-anything) | MIT | The real client on the Mac, to compare with |
| [meshoptimizer](https://github.com/zeux/meshoptimizer) 1.3, Arseny Kapoulkine | MIT, see `tools/meshoptimizer/LICENSE.md` | Simpler models, and a better order of their corners |
| Vana port: `rsxutil`, `local.h`, `split.py` | `rsxutil` from PSL1GHT's samples, see `ps3/LICENSE-PSL1GHT` | Screen, writing to video memory, shaders for a console |

The game's own shaders and program are not used and not translated. The light is our own: a sun or a moon, more from above than from below, and one highlight. How strong and in what colours comes from the game's tables, and how they make a sky was worked out from their names and from the pictures of the surroundings in the game.

## The private server

In `~/Documents/Codex/2026-12-20/the-bahamut-server-code-has-been`, run in Docker by `work/server.sh`. It listens on this Mac only: 8080 for accounts, 54994 for the lobby, 54992 for the world. A console on the home network will need those opened to it. Trusts: `!trust hire Ysolde` from class level 5.
