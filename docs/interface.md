# The interface

What lies over the picture: `tools/ui.py` makes its pictures, `ps3/ui.h` puts them together, `ps3/play.h` says what is shown and what the buttons do, and `drawOver` in `ps3/main.cpp` draws it.

## Filling the bar

Actions & Traits counts occupied slots across all three rows. Select a learned, compatible action or medicine. At its destination ✕ moves or swaps, L2 + ✕ copies. Press ✕ directly on a duplicate to clear it. Keep one of each learned class action. L2 + up or down changes rows in battle.

## Using a medicine

With the bar open, L2 + down goes to the next populated row. Select the bottle and press ✕. The green number over the player shows the actual gain, including a partial refill. Grey text explains full HP or MP, empty stock, busy hands or seconds left on recast. These messages also appear in the log.

## Who appears

Configuration → Townspeople and levemetes starts off, including on old saves without a `visitors` line. Turn it on to see and talk to Idrielle and the other townspeople. Hidden people cannot be targeted and do not block the path. The separate People and enemies switch keeps the old `people` setting. Turning that off hides everyone except the player. Party still controls K'rhesa.

## Opening and closing the action bar

The standard log sits 88 points higher during play so its frame clears the L2 label. Both layouts keep the log still as the bar opens and closes. Gear keeps its old layout.

Both layouts use the same clock. The bar rises 128 points over 0.24 s, then travels back down in 0.17 s when closed. Opacity follows time and travel eases near the resting position. TP and EXP stay put. The gauges beside the target grow from 68% to 109%, settle at 100% and expand as they fade over 0.16 s. The two clocks are separate so a cast can keep the gauges visible after the bar closes. Timings are local estimates from Fred’s description.

## Alpha HUD

Start → Configuration → Alpha HUD. Press ✕ and close the menu. The choice is saved as `alphaHud` in settings.txt. Old settings and a reset leave it off. Use the matching EBOOT.BIN and ui.ui even with the option off.

The layout in ps3/alpha.h was measured on the [early screenshots](retail.md#early-action-gauges) on a 1280 by 720 screen. The map clock is hidden. The latency display at the lower left of the pictures is left out, because there is no server. The side icons are visual cues. The controls are the same with either HUD. See [Selecting a target](battle.md#selecting-a-target).

TP and EXP use the same 447-point brass gauge at x 416. Their centres are at 675.5 and 693.5 on the 720-line screen. The class and level sit on the lower edge of EXP on the left, the count on the right. The badge belongs to the weapon in hand. Both gauges stay when the bar closes, with either stamina setting. Level 50 shows a full gauge and EXP MAX. K'rhesa has no separate EXP total. This is a local addition to the early layout. See `alphaPoints` in ps3/alpha.h.

The five marks on TP divide it every 500 points. Each reuses three columns from the brass end of the rail. The exact early divider remains unidentified. EXP has no divisions. The action row and its tip moved up 14 points to leave space above TP. During play the log sits 54 points above its original position so the tenth line clears even the raised attack icon.

The crescents of 1.23b turn around the selection. Three darts point inward while the camera is locked. Both are the game's own. The pictures have an orange circle in three pieces instead, and "Talk" in blue over the bar. Copies of both were here for a day. Fred did not want them, and neither was found in the install.

The orange and blue gauges beside the target sit in the slim frame of the cast bar, with a dark ground for what is missing (`alphaCased`). With Stamina on each of them fills once for a slice (`alphaStamina`). It flashes white when it becomes one, and the frame turns red for a press that came much too early without enough slices in that hand. In the pictures both are bare strips. Fred liked the cast bar's look better. The small strips under the slots are still bare.

With [Stamina](battle.md#optional-stamina) on, Attack stays left of all ten saved slots on each row. L2 and the row number sit to its left. The bar fades and sinks 16 points over about a fifth of a second when closed. TP stays. While the weapon is out with a target or party member marked, the action ring and the gauges stay visible. Each hand can hold three slices. A spent slice flashes in place, then drifts out after 0.07 s and disappears at 0.35 s. The light uses the same arc drawn additively along its centre and either side. All spent pieces flash together. Each hand remembers the spent positions, so even an immediate refill leaves the flash in the right place.

A returning slice starts at 65% opacity and settles over 0.16 s. A single pass of the same arc adds light, strongest at 0.08 s and gone by 0.34 s. The strip flashes more faintly for 0.18 s. When a queued blow spends the new slice immediately, only the spent flash appears on that arc.

A held attack shows its progress above the action. On both HUDs a spell fills the main-hand gauge in pale lavender. With Stamina on, both hands keep refilling during the cast and the slices stay visible. During a manual swing the orange bar fills from release through weapon contact and recovery. If a slice is coming back, the upper half tracks the swing and the lower half keeps the slice refill visible. With Stamina on, both HUDs show the installed Aegis sign and brass ring behind Attack for every class. The three blue slices serve Guard and shield skills. Only L1 sits beside the shield. Both light up when he can guard, even before a fight. They dim while he strikes or blue slices are empty. Tips on both HUDs name shared and shield slices. The alpha ring shows the cost beside the name in gold for the weapon and blue for the shield. It goes red if short. Only a fully charged heavy shows x1 on Attack. Attack has no recast strip. Skills and medicines show their own recast below. The count on a bottle is the stock left. With Stamina off, the cast replaces the orange recast and blue shows the automatic swing. In both cases spells use the pale top three rows of the TP strip tinted lavender over dark indigo. The moving MP texture belongs to MP alone.

On both HUDs, `watchActions` checks the recast, stamina, TP, MP and conditions such as a recent block. When the last of those clears with a valid target in reach, the icon glows for 0.32 s. It peaks at 0.08 s with the returning slice. An extra pass of the icon and the existing flare gives weapon skills a warm light and shield skills a blue one. The short recovery between blows, selecting a target and walking into reach do not trigger a flash.

With Stamina on and the weapon drawn, both HUDs keep the gauge in view during combat even without a selection. The Aegis sign and band begin to glow blue 0.75 s before a hit. They brighten gently for 0.30 s and flash gold when a frontal blow would land within 0.45 s and the guard is available. The shield stays warm during the guard, and its strip empties with the slice that holding uses up. A ring and flare mark a successful block for 0.30 s. Named specials keep their labels and bars over the attacker. See Battle::guardCue and guardIndicator in alpha.h.

The party member marked for Cure appears at the target with Confirm. The name fits the width of the rail. K'rhesa has the same HP and MP rails above the player's. The separate party box and thin bars under names are absent in this HUD. The warning over a beast preparing a special stays.

| Piece | Where it is from |
| --- | --- |
| Plates, tilted under the slots and upright in the ring | The install, 1C590080 to 83 and 1C5900C2 to C5 |
| Free-standing signs of the actions | The install, 1C5D0422 to 044C. Sword, shield and Rampart are those of the pictures. Which sign stands for which other skill is ours |
| Gauge with brass ends, arrows, line with a curl, cast frame | The install, client/sqwt/common/default.win32.gtex |
| Action ring, tabs and lower edge of the leve window | Crops of default.win32.gtex. The chosen plate rises without an extra painted rim |
| Orange and blue strips, slices | The installed four-row fills 1C590346 and 1C5903D8, tinted and bent around the two rings. Their use here is ours |
| Player arrow | mapMarker.win32.gtex, 20 by 20 at (200,20) |

No screenshot pixels go into the pack. The sheet uses 927 of 928 rows at 1024 pixels across. Spell animation adds 128 KiB of video memory over the 896-row version. The new frames sit before Plate. Rebuild the executable and sheet together.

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
| Lancer and five skills | Six DXT5 pictures from `data/1C`. `ICONS` in `tools/interface.py` has them in the order of the bar, `Play::action` turns a place on the bar into a skill of `battle.h` |
| Discs of the sun and the moon, signs of the buttons | Drawn in `ui.py` |
| Names and words | Made up, in `ps3/folk.h` |

## Finding a place on the parchment

Each file is a 256 by 256 DXT1 tile. Read across, then down. Tile 256 is `01/00.DAT`. The joins show the width of each sheet. Matching roads and walls to the walkable ground gives the scale and the place of world (0, 0) in the sheet. See `CHARTS` in `tools/ui.py`. The fields have one point per metre and the towns and mine have two. Both maps on the screen use the same 1024 square crop and the old bounds. A town shows one floor, even on the upper deck.

To make one again, run `python3 tools/ui.py "$HOME/Games/FINAL FANTASY XIV" work/lower-la-noscea.map work/lower-la-noscea.ground`. For the bar and markers run `python3 tools/ui.py "$HOME/Games/FINAL FANTASY XIV" work/ui.ui`. The viewer and its 247 sprites go together. Ninety-seven are effects of skills and hits, including animation frames. Their samples follow the sheet in ui.ui and stay in main memory. See battle.md.

## The font

Chunks of a name, a size (little-endian) and their bytes. `GTEX` holds a picture of 16 bits a point, which is four pictures of 4 bits each. `HTBL` gives a page for the high byte of a letter's code (255 is none), `LTBL` 256 numbers a page (little-endian, 0xffff is none), `GLYP` 14 bytes for each number: picture, layer, right (signed), down, width, height, step, line, 1 and the place in the picture (x and y). `BSLN` is the line the letters stand on, 38.

## How it is drawn

- Everything is a square with a place in one picture of 1024 x 896, so all of it goes to the graphics chip in a handful of pieces. Some 700 squares while walking, 1,000 with a menu open, 4,096 at most.
- The squares are put together anew for every picture in main memory and then sent over, into one of four buffers in turn, so that none is changed while it is read.
- Places are points of 1280 x 720. Letters are drawn on whole points, which keeps them sharp. Only names further away are drawn smaller.
- It is drawn after the blur, straight on the screen. The depth of the world is still there then, so a name disappears behind a house.
- Three sizes of letters: 36, 18 and 15 points. The game's own on a PC are some 13 to 16. On a television they have to be read from a sofa.

## What moves

- `Ui::Way` moves, grows and fades everything that is put down while it is set. Windows open in 0.16 s and close in 0.14, the menu slides, the highlight follows the row at 26 times the way left a second, a chosen row flashes for 0.22 s.
- At 5:30.5 in Fred's recording three gold crescents turn around the chosen beast. At about 5:32.2 three points face inwards and stay through the fight. Both shapes are on the common sheet. `Play::aimedAt` spaces them 120 degrees apart. The spin of 4.2 radians a second and the time to close are estimates. Here the darts move in over 0.22 s when R2 or R3 locks the camera. They move out and fade over 0.20 s when the last lock is released. The crescents return even during a fight. A change of target starts fresh. Talking fades the ring.
- The target panel uses the sheet's gauge, pink band and two small lights. Here green means within spear reach and red means further away. The level and short hints stay for the pad.
- The one aimed at is drawn a second time by `glow.vcg` and `glow.fcg`, adding light: some all over, more at the edges, and once more 16 mm larger with only its back faces, which leaves a rim around him. It beats once in 0.9 s, about as in the recording. An enemy pulses yellow from the moment of selection. The first peak is brighter. Locking the camera keeps the rhythm. Up close, feathers receive the surface light with their own alpha cutoff. The rim stays on the solid body. Other characters keep their blue-white light.
- With no target, Cross uses the [client facing and distance test](retail.md) and falls back to yourself. Up selects yourself directly. Look for the light, your name and HP, and Self. Talking still requires 5 m. The glow fades within 0.22 s as a dialog opens.

## Fighting

After the fight in Fred's recording (5:40 to 6:30), with letters a little larger:

- Drawing the weapon or confirming a beast opens a bar of ten places over the gauges. The first five hold the skills, each with its TP to the left below and its number to the right. The five pictures come from the installed action textures. The order follows the recording. See [the resource IDs](retail.md). What cannot be used now is dim, and one that has to rest counts down.
- For three seconds after another one was chosen a window above the bar says what it does.
- At 5:48.2 and 5:58.7 the whole hit appears large, shrinks and hops left digit first. The viewer delays each hop by 85 ms. At 720p the first hop is 17 pixels over 0.28 s, the rebound 3 over 0.15 s. The digits rest together until 0.78 s and lift away by 1 s. Colours: white for a plain blow, gold for a skill or a critical one, red for him, grey for a miss. Experience floats up beside him as in the game.
- Names of beasts are yellow, and orange when they are angry, with what is left of their HP below. The window of the one aimed at has a gauge.
- Where a blow lands the game's own light bursts. See [battle](battle.md).
- What happens is written into the log, his blows in pale yellow, what he suffers in red.

## Guildleve, gear and party

- Plate, frame and signs come from the game's icons (`SIGNS` in `tools/ui.py`, in the order of the last sprites in `ui.h`). The yellow light on the large map is `mapMarker`.
- While it runs: plate, title, clock and count on the left above, as in the recording. A sign before the names of those who take part. Both maps show a yellow circle of 30 m where the dodos are (`Play::zone`), from the moment the plate is taken. On the round map it is cut off at the rim, and while he is further away a sign on the rim points there. The recording tints the whole round map instead; the circle is Fred's wish.
- The column of light where it began and ended is squares of our own, not the game's effect. That one has not been looked for yet.
- Gear and Inventory share the loaded weapons, shield and wardrobe. Inventory shows what is worn and what needs a different weapon. Cross goes to that item in Gear. A second Cross confirms. Circle leaves the item as it was.
- Actions & Traits shows a list beside three rows of ten. Left and right on the list cycle the three classes and Items. Up and down pass through the five actions and the bar rows. The gold numbers are row and position. Grey means unavailable. The two traits below the list always belong to the active class.
- Cross picks an action and Cross places it. An action already on the bar swaps with the destination. Circle cancels a move and returns to the point of pickup. With nothing in hand, Circle on the bar returns to the last list entry in the same category. Circle on the list closes the editor. On the bar alone Cross moves a class action or removes a borrowed action or item. Class actions stay on the bar. Closing saves bar0 through bar2. A means empty and B through P follow skill icon order. Q through U save medicines. The five counts use medicine0 through medicine4. Old saves gain the medicine row only if both spare rows were empty. Loading restores missing learned class actions to free places and clears invalid entries individually.
- Up and down move a temporary mark through the party, in a fight too. Confirm on the party row means ✕ will select that member, or on Cure cast on them. Target marks the confirmed selection. ○ cancels browsing without losing the previous target. With nobody of the party marked or chosen ✕ on Cure asks for the recipient, and all four arrows choose. Red warns that K'rhesa cannot receive Cure.
- With the bar open, left and right stay within the row even when the weapon is put away. With the bar closed and weapon drawn they cycle through beasts by screen position. L2 with up or down changes rows while the bar is open. It skips blank rows and keeps the closest occupied column. With the bar closed and weapon away, left and right go through everybody. Circle closes the bar, and then clears the target, the lock and the fight together. See [Selecting a target](battle.md#selecting-a-target). R3 toggles lock on a confirmed character other than yourself. Hold R2 for a temporary lock on a confirmed NPC or enemy. Without a selection, either lock picks the closest enemy attacking Johnny. An R2 tap still centres once. Without an attacker, holding R2 does the same and waits for release. Both lock modes show Locked and allow strafing in combat. Releasing R2 leaves the R3 choice alone. The right stick orbits and changes height. The camera looks between the two characters. See the [locked camera trace](retail.md).
- Names, HP and MP of the party stand on the right below, away while a menu is open.

## Buttons

`play.h` gets the buttons as bits and gives back a wish, `Play::Wish`, for what only the program can do between two pictures: another map, another spot, landing, another body, the end. The self test and `ps3/desk/` press buttons the same way.

The interactive viewer tries Limsa first. Start opens the menu. Teleport highlights the current map, so Lower La Noscea is one row down from Limsa in the five-map list. Go up one to come back.

If the log says ui.ui is not for this viewer, rebuild that pack with this checkout's tools/ui.py and the local install. The XUI1 header alone is insufficient. This viewer expects 247 sprites, the effect samples, three font sizes and 224 character slots starting at 32. An incompatible pack also prevents the chart buffer from being allocated.

## Battle feedback and interface audio

The ten-place layout still follows Fred's recording. The gold cursor moves with the selection. The bar slides in over 0.22 seconds and eases away on sheathing. A gold rim fills clockwise around a cooling skill. The icon lights when the last requirement clears. An attempted skill flashes pale for acceptance or red for refusal. Lost HP stays gold for 0.12 seconds before draining. These timings and colours are local choices.

Start → Configuration → Max frame rate is 60 or 30 (`half` in `settings.txt`). At 30 the chip waits before every flip until the screen has turned twice (`ps3/rsxutil.cpp`, `eachFor`), so pictures come evenly. The game's clock is the real time and runs the same. A picture that takes longer than two turns still comes late. A settings file from before this row has the blur in the distance switched off once.

Start → Configuration → Sound effects switches the effects on or off, not the music. Skill readiness and refusal have no sound, because none has been found in the game's files. See [sound](sound.md).

Play starts in Cedarwood when Lower La Noscea is listed. Otherwise it prefers Limsa, then the first map. A failed load still tries the next map. The regular console build skips the timed views.

On Start → Support Desk → You are, left and right cycle through the cast. ✕ goes straight to Johnny. Leaving Support Desk saves the choice.

Start → Support Desk has two preview rows. Left, right or ✕ changes the choice and plays it. Battle voice previews Johnny’s bank. K’rhesa uses the other. Menu close compares Back, Confirm and Open. Leaving Support Desk saves both settings.

## Combat feedback, December 31

Living marked targets have the leve sign beside their name, as in the recording. On both maps they are the game's red dot with a ring that closes in on it, see [retail](retail.md). The one that is aimed at has a slightly larger dot. On the round map the rim shows the direction to distant targets. With Names off the sign stands over the beast by itself. The word of warning before a special remains.

Configuration → Controller vibration is on by default. Its key is `vibration` after `sound`. Hits give a short tap, skills and criticals a firmer one. Incoming damage runs the large motor longer. Blood for Blood pulses on use. Misses and the companion’s own blows do not shake the pad. Only interactive play drives port zero.

## Gear preview

The supplied screenshot guides the layout. General Attributes and the log sit on the left. Head and feet join two columns of three slots around the character. The arrows move between slots. The right stick rotates the view. The right panel lists what is worn. Cross opens compatible choices and Circle cancels. The viewer has no repair or capacity rules. The three weapons, shield, head and belt use item icons. Four clothing slots still use slot symbols.

On foot the camera tries to fit a standing body in 264 of 720 lines. The world stays in view. If a wall cuts the distance by roughly a tenth, or while flying, the separate preview draws the hero and carried items alone. Both paths restore the travel camera. No extra picture in video memory.

## Equipment details

Configuration → Show headgear starts on. Turn it off to see the hair normally covered by the helm. Gear and Inventory still show the helm equipped. Defense stays the same. The choice saves as `headgear` and applies to bodies with a separate head slot.

The panel below the item list shows the highlighted choice. Green means higher damage or Defense, or a shorter delay. Red means the reverse. Empty hands have no delay. Circle leaves the equipment unchanged. Clothing uses Battle::guard and the current total. Weapon damage and delay are catalog information only. The local fight rules are unchanged.

## Main Hand

Cross on Main Hand opens the weapon list. Cross again equips the selection or removes the weapon. Only confirming a different weapon changes class. A sword permits a shield. Off Hand remembers the choice in `shield`, on by default for old saves. `level` and `exp` in the settings are those of the lancer, `gladiatorLevel` and `gladiatorExp` those of the gladiator. The conjurer uses `conjurerLevel` and `conjurerExp`. The bar shows spell costs in MP and the name of the person Cure will heal.
