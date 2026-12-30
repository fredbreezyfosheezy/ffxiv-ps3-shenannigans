# Log of the work

Shared by Fred, Claude and Codex. The newest entry is on top. How to work here stands in `AGENTS.md`, what the viewer can do in `README.md`.

## Who has what

Write a line here before you change something, and take it out when you are done.

| Who | Since | What | Files |
| --- | --- | --- | --- |
| nobody | | | |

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

**Wrong in that build:** Limsa Lominsa does not open, `limsa.zone does not fit into video memory`. Mended, see the first entry below. **Limsa has not been on the console yet.**

**Known gaps**

- Limsa's airship deck needs its lift. Aetherytes are not drawn. Limsa and La Noscea are not in the browser page (`mac/maps` has three maps).
- His spear is a Bronze Spear, the one in Fred's recording is another. The pictures of the skills were not found in the game's files, so the bar has medals of our own.
- Dodos: whether they are too easy or too hard is for Fred to say.
- Creases: whether they look right on the console is for Fred to say.

## What could be next

Fred decides. The size says how much of the program one has to know for it.

| Task | Size | Fits |
| --- | --- | --- |
| **The bar of skills costs too much.** With the spear in the hand the interface takes the main processor 6.2 ms a picture instead of 0.8 (console, 17:20), and fights fall to 53 to 57 pictures a second where there is much to see. `Play::skills` draws some 33 discs, and `UI::round` works out 40 sines and cosines anew for each, twice over. A table made once should do it. It has to look the same. Done when a log from the console says less than 2 ms with the spear in the hand | small, `ui.h` | Codex, first |
| Limsa and La Noscea in the browser page. `maps.py` makes a `.js` for a map that has none | small, `tools/maps.py`, `mac/` | Codex |
| Sound, first half: read the game's sound files. 77,694 of them in `data/` begin with `SEDBSSCF`, 3 GB, most of it voices. Find out how they are built, write `tools/sound.py` and `docs/sound.md`, and turn a few into `.wav` in `work/scratch/` for Fred to hear: the cursor, steps, a blow, a dodo, the sea, music. Coast sounds are named `fcss` in the layouts of the weather | middle, a file of its own | Codex |
| Sound, second half: play it on the PS3 without a hitch, with places and distances | middle, new `ps3/sound.h` | either |
| Companions who fight beside him, and the first leve: so many dodos in so much time, with the window of Fred's recording | large, `battle.h`, `play.h` | Claude, or by halves |
| Feet that stand on steps and slopes (`asi_fix_ik` in the skeletons) | middle, `hero.h` | either |
| Icons of the skills, the game's own maps: somewhere in `data/`, not found yet | middle, `tools/` | Codex |
| Bending bodies on the SPUs: 3 to 5 ms of the main processor back | large, `hero.h` | later |
| Rain and sandstorm, dyes, lifts and doors | middle each | either |
| Signing in to the private Bahamut | large | later, Fred first |

A good way to share: one makes the pack and its page in `docs/`, the other makes the PS3 use it. The page is the contract between both.

## Entries

### December 30, 2026, evening: Limsa fits, checks for everybody (Claude)

- **What was wrong.** A program made with PSL1GHT gets 234 MB of video memory and not 249, because it says it is made for system 1.92. Limsa needed 239.5. Claude's check had the wrong limit, and its last line said `end 0` although a map was missing. Fred's run in RPCS3 found it, and his PS3 said the same.
- **What changed.** `Poses` has room for 7 of the finest bodies and 18 of the second (it was 11 and 22), and whoever stands nearest gets them. 3.8 MB stay free with Limsa. The log says how much video memory there is and what is left for a map. The self test on the console ends with what it found. `Test PS3 Viewer.command` says which part is missing.
- **New.** `AGENTS.md`, this log, `docs/working-together.md`, `ps3/desk/check.sh` with `docker.sh`, `.gitignore`, `Start Version History.command`.
- **Checked.** At the desk with 234 MB: the old numbers fail at Limsa, the new ones run all five maps and a fight. The order in which rooms are taken went through the kit's own code for it (`heap.c`), in both versions: it fits. Compiles with both versions of the kit. A picture of Limsa looks right.
- **Not checked.** On the PS3 and in RPCS3: not since the change. `check.sh` ran on an Apple chip with the packages the `Dockerfile` names, and `docker.sh` on a PC with an image made another way. The two together, as on the Mac with Docker, are new. If it stops there, the reason is likely in `ps3/desk/Dockerfile` or `docker.sh`.

### December 30, 2026, afternoon: Limsa Lominsa, La Noscea, dodos, deep shadows (Claude)

Two maps, a sky for La Noscea, fights by rules of our own, shadows in three steps, dark creases, glow and pointer off while somebody talks. See `docs/battle.md` and `docs/shadows.md`. What came before stands in the table of `README.md`.
