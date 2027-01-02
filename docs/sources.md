# What comes from where

| Source | Licence | Used for |
| --- | --- | --- |
| Friendly actions | Fred’s request and local controller tests | Opening the bar and casting with the weapon put away are viewer choices. |
| Weapon skill timing | Fred’s play report and local tests | The recorded action gauge took 4.25 s (see battle.md). Using that time per orange slice and keeping a separate shared recast are viewer choices. |
| Medicine input and feedback | Fred’s play report and local controller tests | Self-use priority, buffering and floating results are viewer choices. |
| Attack spell motion | Local 1.23b mgc/0513, 0510, 0503, 0502, 0501 | Model names, tracks, UVs and atlas cells. Frame budgets, timing of the sheet cells, camera-relative motion and glow strength are local choices. |
| Spell size | Local 1.23b VFX and packed UI | Counted textured models in the five attack scenes. The larger scale and close camera cap are our choices. |
| Guard, action slots and spell contact | Local 1.23b schedules and Fred’s play feedback | Manual blocks, longer Boon timing, duplicate slots and removal of overlapping hit feedback are local decisions. Sound IDs checked against the five attack schedules. |
| Weathered Scepter and Thaumaturge | Local install and Bahamut SQL (AGPL, facts only) | Item 5020001, icon 70160, graphics, damage and delay. Actions 27313, 27304, 27308, 27303 and 27310 give the order by level, schedules, costs and recasts. Motions, meshes, sound tables, pictures and effects come from the install. Icon matches by eye, traits, healing and MP rules are local choices. |
| Lower La Noscea travel and bomb height | Local ground and wall packs, m028 idle motion | At frames 0 and 15 the lowest points measured +0.055 and −0.007 m. One yalm of lift, encounter spacing and NPC visibility are local choices. |
| Cedarwood wildlife | Local Bahamut SQL (AGPL, numbers only), local 1.23b install | actor_class and actor_class_graphic IDs 2101601, 2102301, 2107601 and 2105401 point to m028, m035, m013 and m510. Models, motions and sounds from the install. Names of bosses, encounter rules and HUD treatment are ours. |
| Menu and bar feedback | Fred’s two local WAVs, his description and [alpha footage at 12 s](https://youtu.be/-6oiev4WTuc?t=12) | Move and Accept only. HUD timing and scale estimated here. |
| Borrowed spells | Local 1.23b weapon motion files | Short and long casts for sword and spear. See equipment.md. |
| L1 by stance | Fred’s suggestion | With Stamina on, drawing ends autorun and L1 guards before a foe attacks. |
| Guard on L1 | Installed UI and each weapon’s bid/base/0001 | The Aegis sign and band mark the guard window. Both halves of cbbm_grd1_f play for spear, unshielded sword and cane, cbbm_grd2_f for sword with shield and scepter. The button, sharing blue slices, holding the first clip and starting the second at contact are local choices. |
| Contact of ordinary attacks | Each beast’s btl/base/0001 in the local install | Motion and sound times of the attack schedules. Reading the earlier motion change as contact is ours. See retail.md. |
| Timed guard feedback | Local Bronze Hoplon sound table and existing hit textures | Timed and passive blocks use slot 1 with the installed hit ring, glow, core and HUD flare. Choice, colour and timing are ours. |
| Guard cue and Old Stumpfoot | Local 1.23b install, existing UI and collision packs | Aegis sign 0x1c5d0429 and the brass band from the common sheet. Cue, timing and placement in Cedarwood are local choices. |
| Enemy response in manual combat | Fred’s play feedback and local simulations | Local choice of delays and interruption rules. Existing contact frames and damage. See battle.md. |
| Medicines and manual attacks | Fred’s install and controls, local Bahamut sql/item.sql (AGPL, numeric item and icon IDs only) | Five icons measured in retail.md. Stock, effects, skill progression, stamina costs, paging and attacker selection are our own. |
| Camera lock sounds | Local 1.23b install and Fred’s choice | Existing Target and Cancel clips at reduced gain. See sound.md and retail.md. |
| Shield and effect gauge | [4Gamer’s first alpha test](https://www.4gamer.net/games/092/G009287/20100409070/) | Waiting increased the effect of an action. The cost in slices and the Aegis Boon timer in the viewer are local rules. |
| Action readiness and lock arrows | Fred’s feedback and the existing 1.23b HUD pack | The icon and flare light together. The installed crescents and darts now follow camera lock. Timings are local choices. See interface.md. |
| Shared stamina and refill glow | Fred’s feedback and local timing tests | Restart on spend, cost labels and softer light on the existing arcs are local choices. See battle.md and interface.md. |
| R2 with a confirmed target and spent slice light | Fred’s controls and close-up of a stamina slice, local 1.23b install | The camera uses the existing selection. The flash uses the same curved gold and blue fills. Timing and additive light are local choices. |
| Enemy highlight and R2 tap | Fred’s recollection, existing recording notes and local 1.23b meshes | Yellow tint and strength estimated here. Feather coverage checked in fight.chr. Capturing the heading on press is a local control choice. |
| Temporary battle lock, casting and UI sound | Fred’s control idea, [alpha recording](https://www.youtube.com/watch?v=-6oiev4WTuc&t=18s) and local 1.23b install | Timing and camera transition are ours. Spell colour estimated from the recording. Existing TP and audio assets, local sample interpolation. See retail.md. |
| Class and EXP below TP | Local layout | Existing class badges, brass rail and blue fill from the local install. The TP marks reuse the brass seam measured against Fred’s two early screenshots in retail.md. The class values are those of the regular HUD. |
| Hybrid combat | Local design | Hold and guard windows, costs, combo discount, damage and TP bonuses. Motions and contact times remain the installed ones. |
| Action ring and tabs | Fred’s screenshots and installed 1.23b common sheets | Window edge, tabs, ring and map arrow measured in retail.md. The way the fills bend into slices is ours. |
| Optional stamina | [4Gamer on alpha and beta](https://www.4gamer.net/games/092/G009287/20100713064/), [GAME Watch in the alpha](https://game.watch.impress.co.jp/docs/news/360223.html), [recording of the alpha](https://www.youtube.com/watch?v=-6oiev4WTuc), [Patch 1.18](https://forum.square-enix.com/ffxiv/threads/17007) | The two gauges, their times in the alpha and the fading. Slices as actions in hand, 1.65 s for one and what they are worth are ours. |
| Alpha HUD | Fred’s early screenshots and local 1.23b install | Layout measurements, data/1C/59 icons 121–123 and 125–127, objective 25 and strips 838 and 984 in decimal. Recast and swing mapping is ours. |
| Action gauge preview | Fred’s screenshots and local 1.23b client | Strip positions, widget names and offline comparison. No combat rules inferred. |
| Early HUD comparison | Fred’s two supplied screenshots and local Windows 1.23b install | Visual matches and candidate resource IDs in retail.md. Images stay local. |
| Cure selection | Local design | Manual party choice over the existing enemy selection. The original pad mapping is unverified. |
| Character eyes | Fred’s local 1.23b install | Iris shine parameters from 21 face materials, eye joints and texture channels. The colour mix and extra reflection are ours. |
| Equipment loader | Our own | Optional EQP1 header, mount choices, cue timing and synthetic test data. |
| Hunt reactions | Our own | Detection ranges, line of sight and the use of the existing leve sign. |
| [XIV on Anything](https://github.com/ff-on-anything/xiv-on-anything) | MIT | 1.23b function metadata at 77f6df6 for local icon and sound lookup, camera and movement analysis, client architecture, D3D9 sampler settings and scripted input reference for the retail audit. No code imported |
| Square Enix [1.19](https://forum.square-enix.com/ffxiv/threads/24910-patch1.19-Patch-1.19-Notes) and [1.20](https://forum.square-enix.com/ffxiv/threads/32606) | Square Enix | Earlier leve and lancer rules for comparison |
| Damage numbers and room to fight | Fred’s recording | 5:48.2 and 5:58.7 for digit motion, 5:58.85 to 6:00.8 for spacing. Timings and heights estimated from frames. Dodo distances are ours |
| Dark creases, sky fill and dodo feathers | Our own | Paired depth falloff, four-sample occlusion blur, sky direction and feather gain tuned from local viewer captures. Feather geometry and transparency threshold from Fred’s m032 model |
| Scenery texture quality | Our own | Three choices of mip bias and anisotropic filtering. The local PSL1GHT `rsxTextureFilter` writes the low 13 bits of the bias |
| Fred’s install and recording, Bahamut actions table | Local files and AGPL facts only | Both weapon joints, motion and effect numbers, seven pictures in client/vfx. The guard and plain hit at 5:47–5:49. See battle.md. |
| Fred’s local 1.23b effect files | Local only | SCB clip starts, leaf and model links, layer times, RGBA and scale curves in wsc/1030, 1032, 0039, 1031 and abl/0689. Read from data with tools/particles.py. Five more glow textures. |
| Battle timing and light | Our own | Plain contact frames, how fast and wide the lines of a hit are. The clips come from Fred’s install (see battle.md). |
| Blur in the distance | Fred's install | Blend and default distances read in ffxivgame.exe, strength measured on his recording. The shader is written anew (see shadows.md) |
| Fred's 1.23b install, recording and La Noscea reference picture | Local only | `data/1C` skill and class icons, `data/75` parchment, `common/default.win32.gtex` target and selection sprites, terrain coordinates from the meshes. Marker movement at 5:30–5:35 and framing at 6:05–6:29 measured by eye. Only the readers and coordinates belong in Git |
| Fred’s 1.23b install and recording | Local only | Sound headers, music loops, skill schedules, steps and menu comparisons |
| Bahamut zones.sql and music.yaml | AGPL 3 or later | Zone and battle music numbers and fade modes only |
| Local 1.23b data/15/D9/00/00.DAT, client/vfx/btl and mgc | Private local assets | Pictures, meshes, timing and curves of the shared hit effects, drawn by hits.h |
| Xiph libogg, libvorbis and libvorbisfile from the installed PS3 toolchain | BSD | Streaming playback in sound.h |
| [Seventh Umbral](https://github.com/jpd002/SeventhUmbral), Jean-Philip Desjardins | BSD, 2 clauses | The formats of chunks, textures and layouts. Read, then written anew |
| [XIVLegacy decomp](https://github.com/XIVLegacy/xivl-decomp) | AGPL 3 or later | Facts: the order of the angles, the layout of skeletons and motions, which picture is what. No text or code taken |
| [XIVLegacy opcodes](https://github.com/XIVLegacy/xivl-opcodes) | MIT, data CC BY 4.0 | Later, for the network. Name them if data is used |
| [Bahamut](https://github.com/BahamutXIV/bahamut), the server | AGPL 3 | The private server. Zone names and places. Do not copy its code into the client unless the client is to be AGPL too |
| [Bahamut launcher](https://github.com/BahamutXIV/bahamut-launcher) | MIT | Later, for signing in |
| [XIV on Anything](https://github.com/ff-on-anything/xiv-on-anything) | MIT | The real client on the Mac, to compare with |
| [meshoptimizer](https://github.com/zeux/meshoptimizer) 1.3, Arseny Kapoulkine | MIT, see `tools/meshoptimizer/LICENSE.md` | Simpler models, and a better order of their corners |
| Local 1.23b data/1C/5D and data/03/5B, Fred’s Dec 30 recording | Private local assets | Lancer icons, UI effects and menu timing. Decoded locally with tools/interface.py |
| Local PSL1GHT audio/audio.h and audiotest | See ps3/LICENSE-PSL1GHT | CellAudio port format and read index in ps3/sound.h |
| Vana port: `rsxutil`, `local.h`, `split.py` | `rsxutil` from PSL1GHT's samples, see `ps3/LICENSE-PSL1GHT` | Screen, writing to video memory, shaders for a console |

The portrait highlights are our own estimates from the local character textures, mesh directions and matched RPCS3 views in Ul’dah at 10 and 22. No reference shader was used.

The PS3 build uses our own shaders and code. Local reverse engineering for comparison is allowed under AGENTS.md. The light is our own: a sun or a moon, more from above than from below, and one highlight. How strong and in what colours comes from the game's tables, and how they make a sky was worked out from their names and from the pictures of the surroundings in the game.

## The private server

In `~/Documents/Codex/2026-12-20/the-bahamut-server-code-has-been`, run in Docker by `work/server.sh`. It listens on this Mac only: 8080 for accounts, 54994 for the lobby, 54992 for the world. A console on the home network will need those opened to it. Trusts: `!trust hire Ysolde` from class level 5.

## Local effects, December 31

XIV on Anything 77f6df6 supplied function locations. Fred’s local 1.23b action records, top_snd tables, voice tables, MS ADPCM effects and recording supplied the comparisons in docs/retail.md. Only the pack builder and playback code belong in git.

The follow-up uses the same XIV on Anything index and local recording for menu and target observations. The four synthesized feedback tones it added have been taken out again. No assets were added.

Johnny's looks, the grip and size of the spear and the parts of faces come from Fred's install and his recording alone. That Bone Harpoon is w161/e001 was checked against the numbers in the Bahamut server's item tables.

## The first guildleve, December 31

The plate, its frame and the signs are icons of Fred's install, picked at build time. The order of events, the windows and the places on the screen come from his recording. The text, the people's names, the rules of the companion, the pay and defense are our own.

## Three more Cedarwood guildleves, December 31

Seed Money, A Toll in Fish and Against the Grain have original requests, counts, pay and bonus times. They use the existing dodos and the clearing from Eggs for Cedarwood.

## Three Cedarwood hunts, December 31

Bahamut’s Lower La Noscea mobs, mob pools and actor_class_graphic tables supplied species and model numbers only. Models, actions and sound tables come from the local install. The requests, rewards, scaling, counts and choice of look 0000 are ours.

## Combat feedback, December 31

Bahamut mob pools, skill lists 5047, 5063 and 5060 and action rows 23058, 23059, 23139 and 23234 supplied names and target types. Animations and sound banks come from the local install. The marker request and confirmation of the earlier first-hit fix came from Fred. Motor controls follow the local PSL1GHT io/pad.h. Timing, damage, warning bars and sound assignments are ours.

## Gladiator, December 31

Item and action tables of the Bahamut server supplied facts only: which model and look the Bronze Gladius and the Bronze Hoplon have, and names, levels, TP and waits of the skills. Models, motions, frames, icons and sounds come from the local install, the look of the leve targets from Fred's recording. The words on the skills, blocking, Rampart, Aegis Boon and the level he begins with are ours.

## Conjurer, December 31

Bahamut item and graphics row 5030101 and actions 27355, 27346, 27353, 27351 and 27342 supplied names, model, look, levels, costs, range, times and schedule numbers. The local install supplied the cane, motions, commands, icons and sounds. The choice of clips and icons, level 10 start, damage, healing and MP recovery are ours.

## Conjurer effects and Cure, December 31

The local install supplied the scenes, meshes, textures, curves and timing in mgc/0513, 0101, 0510, 1085 and abl/0692. The front views, choice of layers, automatic Cure target and range check at release are ours. Fred asked for companion healing and local PS3 preparation after future changes.

Gear and action windows. Installed SQWT widget filenames and sizes only. See [retail](retail.md) for the XIV on Anything revision. The picker and detail panel use our own layout and existing class data.

Gear preview uses the existing hero.chr and fight.chr models, the UI atlas and the viewer’s pose and portrait drawing code. No new assets.

Gear details use numeric facts from the local Bahamut catalog item and weapon tables. See retail.md for row numbers. Clothing Defense remains our own rule.

Johnny’s clothing candidates use numeric facts from the local Bahamut item, equipment and item_graphics tables. The installed c005 models, c001 and c005 texture directories and GTEX headers supplied the checks in retail.md.

Gear layout follows the screenshot Fred supplied January 1. The viewer draws its own controls from the existing UI pack.

- Actions & Traits, January 1. Fred’s supplied Lancer level 12 screenshot shows two additional places, three rows of ten and the details panel. The borrowing rules and controls are ours. Icons and action data come from the existing viewer packs and Armoury.

Square Enix patch notes for [1.16a](https://forum.square-enix.com/ffxiv/threads/4823), [1.17b](https://forum.square-enix.com/ffxiv/threads/11466) and [1.21](https://forum.square-enix.com/ffxiv/threads/39024) supplied targeting facts only. See the January 1 target controls in retail.md. No new assets.

- January 1, Armoury. [Square Enix 1.20](https://forum.square-enix.com/ffxiv/threads/32606) for assignment, caps, compatibility and trait facts. [1.21](https://forum.square-enix.com/ffxiv/threads/threads/39024-patch1.21-Patch-1.21-Notes?mode=hybrid) for accessories and jobs. Local 1.23b client control references and six installed icons via the previously documented catalog matches. See retail.md and equipment.md. Menu positions, pad controls and the translation of potency into damage and healing are ours.

Field targeting uses local observations of the installed 1.23b executable and XIV on Anything function index 77f6df6. See retail.md for cursor dispatch, scoring, lock and cancel addresses. No assets added.

Party cursor display states and locked camera measurements come from the local 1.23b executable and XIV on Anything index 77f6df6. See retail.md. The party pad sequence and attachment heights are viewer choices.

January 1, 2027. Fred requested the Cedarwood start, Johnny shortcut and paler skin. The controls and tint are local choices. No new assets.

January 1, 2027. Circle steps back from the action bar to the list at Fred’s request.

January 1, 2027. Johnny’s complexion is estimated from Fred’s paired outdoor portraits. The face and its shading come from the local c005 f001 textures.

Guard balance (January 2). The item levels come from the existing GearStats catalog. The reductions and five-level limit are local tuning.

Show headgear is a local option requested by Fred. It uses the existing wardrobe masks in hero.chr.

January 2, spell playback. Fred's local 1.23b client/vfx and data/15/D9/00/00.DAT supplied the mesh records, generator links, texture tracks and schedule times in retail.md. The triangle drawing, emitter placement and displacement calculation are ours.
