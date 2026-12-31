# The interface

What lies over the picture: `tools/ui.py` makes its pictures, `ps3/ui.h` puts them together, `ps3/play.h` says what is shown and what the buttons do, and `drawOver` in `ps3/main.cpp` draws it.

## Scenery texture quality

The second row of Configuration changes the colour textures of scenery immediately. Left and right cycle both ways. ✕ steps forward. Closing the menu saves `scenery` in `settings.txt`. Old settings and a reset give Normal.

| Choice | Saved | Mip bias | Maximum anisotropy |
| --- | --- | --- | --- |
| Normal | 0 | 0 | 4× |
| High | 1 | −0.5 | 8× |
| Very High | 2 | −1 | 16× |

The two colour layers use the mip levels already packed. A negative bias favours a finer level at the same distance. Textures with only one level stay as they were. Masks, bumps, shine, shadows, bodies, sky, interface and geometry keep their settings. Distance blur is a separate switch.

Compare `as it is`, `scenery High` and `scenery Very High` under the same spot in the console log. Look at the time until the RSX is done. A frame at 30 per second has 33.3 ms, at 60 it has 16.7 ms. Also walk through grass to check shimmer. RPCS3 saves matching views with `-high-` and `-very-high-` in their names.

## What comes from the game, and what does not

| What | From where |
| --- | --- |
| Windows, frames, buttons, gauges, the golden cursor | `client/sqwt/common/default.win32.gtex`, one sheet of 1024 x 1024 points for everything. Which part is what was found by looking at it, see `SPRITES` in `ui.py` |
| Letters | `data/27/95/00/01.DAT`, the serif of the game at 36 points. `02.DAT` is one without serifs |
| Where things are, colours, how wide letters stand | Measured in Fred's recording of 1.23b on his own server, December 30, 2026 |
| Lay-outs of the windows (`.form`, `.tpl`, `.skin`, `.style` in `client/sqwt`) | **Not read.** They are encrypted, and stay so. Many have an `.sd` version, made for a television of the old kind: a trace of the PS3 version |
| Maps | The game's parchment tiles in `data/75` for all five places. New places without a match still use the walkable ground |
| Discs of the sun and the moon, signs of the buttons, the arrow on the map | Drawn in `ui.py` |
| Names and words | Made up, in `ps3/folk.h` |

## Finding a place on the parchment

Each file is a 256 by 256 DXT1 tile. Read across, then down. Tile 256 is `01/00.DAT`. The joins show the width of each sheet. Matching roads and walls to the walkable ground gives the scale and the place of world (0, 0) in the sheet. See `CHARTS` in `tools/ui.py`. The fields have one point per metre and the towns and mine have two. Both maps on the screen use the same 1024 square crop and the old bounds. A town shows one floor, even on the upper deck.

To make one again, run `python3 tools/ui.py "$HOME/Games/FINAL FANTASY XIV" work/lower-la-noscea.map work/lower-la-noscea.ground`. For the bar and markers run `python3 tools/ui.py "$HOME/Games/FINAL FANTASY XIV" work/ui.ui`. The viewer and its 62 sprites go together. Twelve are skill effects. Their samples follow the sheet in ui.ui and stay in main memory. See battle.md.

## The font

Chunks of a name, a size (little-endian) and their bytes. `GTEX` holds a picture of 16 bits a point, which is four pictures of 4 bits each. `HTBL` gives a page for the high byte of a letter's code (255 is none), `LTBL` 256 numbers a page (little-endian, 0xffff is none), `GLYP` 14 bytes for each number: picture, layer, right (signed), down, width, height, step, line, 1 and the place in the picture (x and y). `BSLN` is the line the letters stand on, 38.

## How it is drawn

- Everything is a square with a place in one picture of 1024 x 512, so all of it goes to the graphics chip in a handful of pieces. Some 700 squares while walking, 1,000 with a menu open, 4,096 at most.
- The squares are put together anew for every picture in main memory and then sent over, into one of four buffers in turn, so that none is changed while it is read.
- Places are points of 1280 x 720. Letters are drawn on whole points, which keeps them sharp. Only names further away are drawn smaller.
- It is drawn after the blur, straight on the screen. The depth of the world is still there then, so a name disappears behind a house.
- Three sizes of letters: 36, 18 and 15 points. The game's own on a PC are some 13 to 16. On a television they have to be read from a sofa.

## What moves

- `Ui::Way` moves, grows and fades everything that is put down while it is set. Windows open in 0.16 s and close in 0.14, the menu slides, the highlight follows the row at 26 times the way left a second, a chosen row flashes for 0.22 s.
- Three crescents turn around the selected NPC or enemy. They fade in conversation. During combat three darts point inward at the engaged target. The class badge, range chips and selection ring come from the install.
- The one aimed at is drawn a second time by `glow.vcg` and `glow.fcg`, adding light: some all over, more at the edges, and once more 16 mm larger with only its back faces, which leaves a rim around him. It beats once in 0.9 s, about as in the recording.
- As soon as a dialog opens, the glow fades within 0.22 s, and when it closes he is let go of. Nobody is aimed at by himself. ✕ aims at whoever is within 4 m and in front, the nearest one, counted further the more he would have to turn. Once more ✕ talks. Whoever is 7 m away is let go of. Fred's idea, and what one expects with a pad in the hand.

## Fighting

After the fight in Fred's recording (5:40 to 6:30), with letters a little larger:

- With the spear in the hand there is a bar of ten places over the gauges. The first five hold the skills, each with its TP to the left below and its number to the right. The five pictures come from the installed action textures. The order follows the recording. See [the resource IDs](retail.md). What cannot be used now is dim, and one that has to rest counts down.
- For three seconds after another one was chosen a window above the bar says what it does.
- Numbers jump off whoever is hit and rise: white for a plain blow, gold for a skill or a critical one, red for him, grey for a miss. Experience floats up beside him as in the game.
- Names of beasts are yellow, and orange when they are angry, with what is left of their HP below. The window of the one aimed at has a gauge.
- The blade leaves a trail of light for a sixth of a second, and sparks fly where it lands.
- What happens is written into the log, his blows in pale yellow, what he suffers in red.

## Buttons

`play.h` gets the buttons as bits and gives back a wish, `Play::Wish`, for what only the program can do between two pictures: another map, another spot, landing, another body, the end. The self test and `ps3/desk/` press buttons the same way.

The interactive viewer tries Limsa first. Start opens the menu. Teleport highlights the current map, so Lower La Noscea is one row down from Limsa in the five-map list. Go up one to come back.

If the log says ui.ui is not for this viewer, rebuild that pack with this checkout's tools/ui.py and the local install. The XUI1 header alone is insufficient. This viewer expects 50 sprites, three font sizes and 224 character slots starting at 32. An incompatible pack also prevents the chart buffer from being allocated.

## Battle feedback and interface audio

The ten-place layout still follows Fred's recording. The gold cursor moves with the selection. The bar slides in over 0.22 seconds and eases away on sheathing. A gold rim fills clockwise around a cooling skill. Gold flashes when its timer expires, even if another condition still prevents use. The selected skill sounds ready only if usable when the timer ends. An attempted skill flashes pale for acceptance or red for refusal. Lost HP stays gold for 0.12 seconds before draining. These timings and colours are local choices.

Start → Configuration → Sound effects switches the cues on or off. Closing Configuration saves the choice under sound. The interactive build reads five local effects for menu opening, navigation, accepting, backing out and targeting. Skill acceptance, refusal and readiness have separate synthesized tones. Main menu close defaults to a synthesized descending chime. Backing out one level uses cancel. It uses a 48 kHz stereo CellAudio port, 32 blocks of 256 samples each. If the port fails, the viewer continues silently. Check work/results/walk.log for VIEW interface audio. The desk and self test do not start audio. Run `c++ -std=c++17 ps3/desk/cues.cpp -o work/scratch/cues && work/scratch/cues work/ui.ui` to check the samples, buffer wrap, mute and HP animation.

The atlas stays 1024 × 512. The end of ui.ui holds mono 48 kHz signed 16-bit big-endian samples, then SFX2 and 24 big-endian sample counts. The interactive viewer reads 1,208,928 bytes of samples into main memory. Footsteps use toe and heel heights against the current motion’s standing pose. They alternate with contact changes during movement, with a 1.65 m fallback and a 160 ms minimum interval. Faster steps play louder. Limsa uses one pair and the other maps share another. Only the five system sounds get synthesized substitutes if the sound section cannot be loaded. Rebuild with `python3 tools/ui.py "$HOME/Games/FINAL FANTASY XIV" work/ui.ui`. Keep the new viewer and UI pack together.

Start → Support Desk has two preview rows. Left, right or ✕ changes the choice and plays it. Battle voice selects one of the two existing sets for all bodies. Menu close compares Chime, Back, Confirm and Open. Start closes the whole menu with that choice. Circle uses it at the root. Leaving Support Desk saves both settings.
