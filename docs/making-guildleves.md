# How to make a guildleve

For an agent, or anybody, who is asked to make one. Read `AGENTS.md` first, then this page from top to bottom, then `ps3/leve.h`: it is short, and all the rules of a leve are in it. How fights work is in [battle](battle.md).

**As of December 31, 2026 the program holds exactly one leve**, "Eggs for Cedarwood". Its place, texts and numbers are constants of `struct Leve`, and some words about it stand in `play.h`. So there are three kinds of work. Find out which one you have been given:

| Work | Where to go |
| --- | --- |
| Change the leve there is: text, pay, number, place | "What stands where" |
| Add another one of the same kind: fell so many beasts in a place | "The second leve", first the table, once, then a row for each leve |
| Another kind of goal: guard, collect, one strong beast that flees | All of the above, then "Another kind of goal". Ask Fred first |

## The order to give

Whoever wants a leve fills this in and gives it to the agent together with this page. What is left open the agent chooses, and says so.

```
Make a guildleve for the FFXIV PS3 project. Follow AGENTS.md and docs/making-guildleves.md.

Title:            (made up, not one out of the game)
Who asks for it:
What happened:    (one or two sentences)
What to do:       fell N of which beast
Where:            map, and near what
Levels:           three steps, for instance 10, 12, 14
Pay:              gil and experience for the easiest, and how much more for each step
Feels like:       (easy walk, hard fight, race against the clock)
```

## What always holds

- **Offline**, one player, one companion. She fights on her own.
- **Everything the player reads is made up**, short, dry, and in the tone of the others. No sentence, title or name of a leve out of the game, the Bahamut server or a wiki.
- Pictures, beasts and sounds come out of the player's own install, by the tools. None of them goes into git.
- What follows retail and what is ours is written down: `docs/retail.md` and `docs/sources.md`.
- No allowances. A failed leve can be begun again at once. These are Fred's decisions.

## How one goes

```
None --take()--> Taken --begin(stars)--> Running --felled(), the last one--> Won --paid()--> None
                   ^                        |
                   +------again()------ Lost <-- time is up, or he leaves the map
```

1. He talks to Idrielle (`Battle::clerk` places her in Limsa and in Lower La Noscea). `Play::sheet` shows the leve: Accept, Decline.
2. The plate is `Taken`. The maps show the yellow circle. It is kept in `settings.txt`.
3. Within `Near` metres he opens the journal, Begin, and picks one of three levels. `Battle::begin` calls `mark`, which puts the beasts on ground he can walk to.
4. `Battle::kill` counts, whoever struck the last blow. Only beasts of the leve count.
5. `Won`: pay, light, and four seconds later the reward. `Lost`: four seconds later the plate is `Taken` again.

`leve.h` holds rules only. It draws nothing and knows nothing of the PS3 or the crowd. Keep it so, or `ps3/desk/leve.cpp` can no longer test it on any computer.

## What stands where

Search for the name. Line numbers move.

| What | File | Name |
| --- | --- | --- |
| Title, client, text, map, place, number, time, pay, levels | `ps3/leve.h` | `title` `client` `about` `map` `X` `Z` `Around` `Near` `Goal` `Time` `Quick` `level` `gil` `bonus` `exp` |
| Which beast, its strength and size | `ps3/battle.h` | the last row of `kind`, and `Marked`, its number |
| HP by difficulty: 30% more for each step | `ps3/battle.h` | `mark` |
| "Fell %d dodos within ..." | `ps3/battle.h` | `begin` |
| Objective under the title, on the left above | `ps3/play.h` | `guild` |
| "Go to Cedarwood ..." and "You can only begin it near Cedarwood ..." | `ps3/play.h` | `case Offer`, `case Journal` where a row is chosen |
| Reward from and to, place, who issued it | `ps3/play.h` | `facts` in `sheet` |
| "Return to Cedarwood" | `ps3/play.h` | `case Reward`, twice. `Wish::Back` goes to where one comes in on **this** map |
| Yellow circle, sign on the rim, light on the large map | `ps3/play.h` | `around`, `large`. They follow `X`, `Z` and `Around` |
| Where the levemete stands | `ps3/battle.h` | `clerk` |
| What she says | `ps3/folk.h` | `clerkGreeting` `clerkQuestion` `clerkAnswer` |
| Kept between two evenings | `ps3/play.h`, `ps3/main.cpp` | `Settings::leve`, `fought`, and where `play.settings.leve` is read at the start |
| The test that plays a whole one | `ps3/main.cpp` | search `A whole guildleve` |
| The rules alone | `ps3/desk/leve.cpp` | |

`Reward 240 to 480 gil` in `facts` is typed by hand and does not follow `gil()`. Change both.

## Choosing a place

- The map has to be one of `MAPS` in `tools/maps.py`: `mine`, `uldah`, `central-thanalan`, `limsa`, `lower-la-noscea`. Dodos live in the last one only, so leves elsewhere also want a reason for the beast to be there.
- **To find coordinates**: fly there (Support Desk) in `Fly in PS3 Viewer.command` and quit. `work/results/walk.log` has lines with `eye at X height Z`. RPCS3 opens on Fred's screen, so ask before the first run. Coordinates also stand in `Home` in `battle.h` and in the list of places in `play.h`. The large map's numbers are squares of 50 m, not coordinates.
- `Around` 30 m holds six beasts well. More of them want more room.
- `Near` has to be larger than `Around`. **`mark` only looks 55 m around the player** for ground he can walk to. If he can begin much further away, no beast finds a place in the area and they appear around him instead.
- `mark` keeps beasts at least 9 m from him. In a narrow cave little may be left: look for `no room for` in the log.
- Leave the homes of the ordinary dodos (`homes`) outside the area if you can. They do not count, and players take that for a fault.

## Choosing beasts and numbers

There are three bodies, all of one dodo: 0 lesser, 1 ordinary, 2 fat. `size` makes them larger. A row of `kind` is name, name within a sentence, body, level, HP, strength of a bite, experience, size. The level in that row is not used for beasts of a leve: they get `level(stars)`.

What is known to work with a lancer of level 11 and the companion: six beasts with 210 HP and bites of 17, at levels 10, 12 and 14, take 127 to 225 seconds. Alone it takes 136 to 263, and at level 14 he came down to 97 of 342 HP. An ordinary Old Stumpfoot has 640 HP and bites of 29. Start from these and change one number at a time.

- Every beast also pays its own experience when it falls. Count that in before setting `exp()`.
- `Quick` has to be reachable, but not by everybody.
- **No more than 42 people and beasts on a map** (`Most` in `main.cpp`), with him, his companion and the levemete. `Battle::most` keeps the places free by leaving out townspeople, so a goal of 15 empties Cedarwood. Up to 8 is fine.
- **Another beast** out of the game is work of its own: a row in `THINGS` in `tools/fight.py`, **behind the spear**, because the spear is `gear.bodies[3]` in several places. The names of its motions have to match `BEAST` and `BITES` there, and it needs its sounds in `tools/sound.py`: today every beast calls like a dodo. It costs video memory as well, and Limsa has 3.8 MB left. Do that first and by itself, then the leve.

## The second leve

**First, once, the table.** This has not been done yet. If `struct Plate` is in `leve.h` by now, skip to "Then a row". Make it a change of its own in which nothing the player sees is different, and run all checks before going on.

1. In `leve.h`, put what differs from leve to leve into a struct, and the leves into a list:

   ```cpp
   struct Plate {
       const char *title, *client, *about, *task; // task: the short line on the left above
       const char *map, *place;                   // place: as in "Cedarwood in Lower La Noscea"
       float x, z, around, near;
       unsigned kind, goal, level, gil, exp;      // kind: its row in Battle::kind. The last three are for the easiest step
   };
   enum { Plates = 1 };
   static const Plate &plate(unsigned i);         // Our leves, in an order that never changes: settings.txt keeps the number
   unsigned which = 0;
   const Plate &is() const { return plate(which); }
   ```

2. `take(unsigned i)` sets `which`. Let `begin`, `felled`, `level`, `gil` and `exp` use `is()`.
3. Replace every `Leve::X`, `Leve::Goal`, `Leve::title()` and so on by the leve that is carried: `grep -n 'Leve::' ps3/*.h ps3/main.cpp`. Also the sentences with Cedarwood and dodos typed into `play.h` and `battle.h`, see the table above.
4. **What marks a beast of the leve** is today its kind (`Battle::marked`). Give `Foe` a `bool leve` that `mark` sets, and let `marked` read that. Then a leve can use ordinary dodos without the wild ones counting. `clear` relies on them being the last in `foes`: keep that.
5. `Battle::clerk` puts the levemete on `Leve::map()`. Give her a fixed list of maps instead.
6. `Battle::most` keeps places free for `Goal`. Take the largest goal of all leves on this map, for he may begin one later without the crowd being filled anew.
7. **Saving**: `settings.leve` is 0 for none and 1 for carrying. Write `which + 1`. Then what Fred has saved goes on working, and 1 is still the first leve. In `fought`, `carries` has to be that number as well. A number above `Plates` counts as none.
8. **Choosing**: `Page::Offer` shows one leve. Put a page with a list before it, a row for each leve, and let `sheet` show the chosen one before it is accepted. He carries one plate at a time.
9. Let `ps3/desk/leve.cpp` and the self test in `main.cpp` go through all plates. In the self test only those on the map that is open.

**Then a row for each leve**: a row in the list, `Plates` one higher, always at the end, and a row in `kind` if the beast is new. Rows in `kind` go at the end too.

## Another kind of goal

Ask Fred before you begin, with two or three sentences on how it plays. Then:

- The rule goes into `leve.h` as a question with a clear answer: when is it won, when is it lost? Test that in `ps3/desk/leve.cpp` before anything is drawn.
- `felled()` is the only way to win so far. Add another one beside it and leave `felled` alone.
- The count, the tracker (`guild`) and the journal say "fell". Each goal needs its own words there.
- The companion only knows how to fight what he fights (`Battle::help`). To guard or follow somebody is new for her.
- One strong beast is no new kind: goal 1, more HP and size.

## Checks

In this order. Say which ones ran.

1. The rules, on any computer, in a second. It ends with `PASS`:

   ```bash
   mkdir -p work/scratch && c++ -std=gnu++17 -O2 ps3/desk/leve.cpp -o work/scratch/leve-check && work/scratch/leve-check
   ```

2. It compiles: `bash ps3/desk/docker.sh syntax`
3. It can be won and lost, with real ground and beasts: `bash ps3/desk/docker.sh quick lower-la-noscea`, or whichever map it is on. In `work/desk/quick/log` look for the line `a guildleve: won after ... seconds`, and that there is no `no room for`.
4. It looks right. `V` takes and begins the leve, `;` waits a second, `T` opens the large map:

   ```bash
   bash ps3/desk/docker.sh look lower-la-noscea -99 0 "V;;;"
   ```

   Open `work/desk/look/look.png`. Look also at the journal and the difficulty: no text may run out of its window. `V` begins the first leve only. For another one, change it in `ps3/desk/patch.py`.
5. In RPCS3, and on the console: Fred only.

Checks 3 and 4 need packs made from the game. Without them say that they did not run.

## Before you say it is done

- [ ] Title, texts and names are our own
- [ ] Every beast of the area can be reached on foot, and the circle is where they are
- [ ] Begun, won, failed by time, failed by leaving the map, begun again, given up
- [ ] Falling in the middle keeps the count
- [ ] Quit with the plate taken, start again: it is still the same one
- [ ] Paid once, not twice
- [ ] Settings of before still load, and the first leve plays as before
- [ ] `docs/battle.md` has its numbers, `docs/sources.md` a line for whatever is new, `README.md` its name, `docs/worklog.md` an entry
- [ ] Fred was told where to go, what to look for, and what nobody has tried yet
