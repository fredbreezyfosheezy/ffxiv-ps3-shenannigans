# The interface

What lies over the picture: `tools/ui.py` makes its pictures, `ps3/ui.h` puts them together, `ps3/play.h` says what is shown and what the buttons do, and `drawOver` in `ps3/main.cpp` draws it.

## What comes from the game, and what does not

| What | From where |
| --- | --- |
| Windows, frames, buttons, gauges, the golden cursor | `client/sqwt/common/default.win32.gtex`, one sheet of 1024 x 1024 points for everything. Which part is what was found by looking at it, see `SPRITES` in `ui.py` |
| Letters | `data/27/95/00/01.DAT`, the serif of the game at 36 points. `02.DAT` is one without serifs |
| Where things are, colours, how wide letters stand | Measured in Fred's recording of 1.23b on his own server, December 30, 2026 |
| Lay-outs of the windows (`.form`, `.tpl`, `.skin`, `.style` in `client/sqwt`) | **Not read.** They are encrypted, and stay so. Many have an `.sd` version, made for a television of the old kind: a trace of the PS3 version |
| Maps | Drawn from the ground one can walk on. The game's own parchment maps lie somewhere in `data/` and have not been found: pictures of 256 points and more with one size only are the candidates |
| Discs of the sun and the moon, signs of the buttons, the lance, the arrow on the map | Drawn in `ui.py` |
| Names and words | Made up, in `ps3/folk.h` |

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
- When somebody is chosen, a ring of three arcs closes round him in 0.24 s, breaks, and three darts of light glide towards him from below and from both sides while they fade for half a second (`Play::aimedAt`). That is what the recording shows at 5:32, picture by picture: three arcs, then in the next picture three darts, 120 degrees apart, each with its tip to the middle. The dart is drawn in `ui.py`, after that recording.
- After that there is only a dart over his head, which bobs and turns about itself, and his glow. In the game the ring stays; that was too much of it, Fred found.
- The one aimed at is drawn a second time by `glow.vcg` and `glow.fcg`, adding light: some all over, more at the edges, and once more 16 mm larger with only its back faces, which leaves a rim around him. It beats once in 0.9 s, about as in the recording.
- As soon as a dialog opens, the glow fades within 0.22 s, and when it closes he is let go of. Nobody is aimed at by himself. ✕ aims at whoever is within 4 m and in front, the nearest one, counted further the more he would have to turn. Once more ✕ talks. Whoever is 7 m away is let go of. Fred's idea, and what one expects with a pad in the hand.

## Fighting

After the fight in Fred's recording (5:40 to 6:30), with letters a little larger:

- With the spear in the hand there is a bar of ten places over the gauges. The first five hold the skills, each with its TP to the left below and its number to the right. The game has round pictures for them that have not been found yet, so there are medals of our own with the golden dart of the interface. What cannot be used now is dim, and one that has to rest counts down.
- For three seconds after another one was chosen a window above the bar says what it does.
- Numbers jump off whoever is hit and rise: white for a plain blow, gold for a skill or a critical one, red for him, grey for a miss. Experience floats up beside him as in the game.
- Names of beasts are yellow, and orange when they are angry, with what is left of their HP below. The window of the one aimed at has a gauge.
- The blade leaves a trail of light for a sixth of a second, and sparks fly where it lands.
- What happens is written into the log, his blows in pale yellow, what he suffers in red.

## Buttons

`play.h` gets the buttons as bits and gives back a wish, `Play::Wish`, for what only the program can do between two pictures: another map, another spot, landing, another body, the end. The self test and `ps3/desk/` press buttons the same way.
