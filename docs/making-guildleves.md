# How to make a guildleve

For an agent, or anybody, who is asked to make one. Read `AGENTS.md` first, then this page from top to bottom, then `ps3/leve.h`: it is short, and all the rules of a leve are in it. How fights work is in [battle](battle.md).

The leves are a table, `Leve::plate` in `ps3/leve.h`. The first of seven rows is "Eggs for Cedarwood". Find out which kind of work you have been given:

| Work | Where to go |
| --- | --- |
| Another leve of the same kind: fell so many beasts in a place | "Adding one". One row, no other code |
| Change one: text, pay, number, place | Its row |
| A beast outside the table | "Choosing beasts and numbers", the last point. Before the leve and by itself |
| Another kind of goal: guard, collect, one that flees | "Another kind of goal". Ask Fred first |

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
None --take(row)--> Taken --begin(stars)--> Running --felled(), the last one--> Won --paid()--> None
                   ^                        |
                   +------again()------ Lost <-- time is up, or he leaves the map
```

1. He talks to Idrielle (`Battle::clerk` places her in Limsa and in Lower La Noscea). The page `Leves` lists the table, and `Play::sheet` shows the one he picks: Accept, Decline.
2. The plate is `Taken`. The maps show the yellow circle. It is kept in `settings.txt`.
3. Within `near` metres he opens the journal, Begin, and picks one of three levels. `Battle::begin` calls `mark`, which puts the beasts on ground he can walk to.
4. `Battle::kill` counts, whoever struck the last blow. Only beasts of the leve count.
5. `Won`: pay, light, and four seconds later the reward. `Lost`: four seconds later the plate is `Taken` again.

`leve.h` holds rules only. It draws nothing and knows nothing of the PS3 or the crowd. Keep it so, or `ps3/desk/leve.cpp` can no longer test it on any computer.

## Adding one

1. Put a row at the **end** of the table in `Leve::plate` and make `Plates` one higher. Never move or remove a row: `settings.txt` keeps its number.

   | Field | What |
   | --- | --- |
   | `title` | At most 28 letters |
   | `client` | Who asks for it, one line |
   | `about` | Why, at most 160 letters. Two or three sentences |
   | `task` | The line under the title while it runs, at most 42 letters |
   | `beasts` | More than one of them, within a sentence: "dodos" |
   | `map`, `place` | The map as in `MAPS` of `tools/maps.py`, and what the place is called, at most 28 letters. It is read as "Go to *place* in Lower La Noscea" |
   | `x`, `z`, `around`, `near` | Middle of the area, how far it goes, and from how far he can begin. Metres |
   | `time`, `quick` | Seconds. Whoever is done before `quick` gets the bonus |
   | `kind`, `goal` | Row of `Battle::kind`, counted from 0, and how many of them |
   | `level`, `gil`, `exp` | Of the easiest of three steps |
   | `levelMore`, `gilMore`, `expMore`, `bonus` | How much more for each step, and the gil for being quick |

2. If it wants a beast of its own name or strength, put a row at the end of `kind` in `ps3/battle.h` and make `Kinds` one higher. An ordinary beast will do too: those of the leve are marked one by one, and the wild ones do not count.
3. Run the checks below. The rules check goes through every row and says what does not fit.

The menu at Idrielle's, journal, maps, tracker, reward and saving follow the table by themselves. The self test plays every leve of the map.

## What stands where

Search for the name. Line numbers move.

| What | File | Name |
| --- | --- | --- |
| The table and the rules | `ps3/leve.h` | `Plate`, `plate`, `take` ... `paid` |
| Beasts: strength, size | `ps3/battle.h` | `kind` |
| Placing them, 30% more HP for each step | `ps3/battle.h` | `mark` |
| Counting and paying | `ps3/battle.h` | `kill` |
| Where the levemete stands: Limsa and Lower La Noscea | `ps3/battle.h` | `clerk` |
| What she says | `ps3/folk.h` | `clerkGreeting` `clerkQuestion` `clerkAnswer` |
| Choosing, accepting, journal, difficulty, reward | `ps3/play.h` | pages `Leves` `Offer` `Journal` `Hard` `Reward`, drawn by `sheet` and `reward` |
| What stands on the left above while it runs | `ps3/play.h` | `guild` |
| Yellow circle, sign on the rim | `ps3/play.h` | `around`, `large`, `zone` |
| Where "Return to ..." brings him: where one comes in on this map | `ps3/play.h` | `camp` |
| Kept between two evenings: 0 for none, else the row counted from 1 | `ps3/play.h`, `ps3/main.cpp` | `Settings::leve`, `fought`, and `play.settings.leve` at the start |
| The test that plays them | `ps3/main.cpp` | search `Every guildleve of this map` |

## Choosing a place

- The map has to be one of `MAPS` in `tools/maps.py`: `mine`, `uldah`, `central-thanalan`, `limsa`, `lower-la-noscea`. Dodos live in the last one only, and only that one has been tried, so leves elsewhere also want a reason for the beast to be there.
- **To find coordinates**: fly there (Support Desk) in `Fly in PS3 Viewer.command` and quit. `work/results/walk.log` has lines with `eye at X height Z`. RPCS3 opens on Fred's screen, so ask before the first run. Coordinates also stand in `Home` in `battle.h` and in the list of places in `play.h`. The large map's numbers are squares of 50 m, not coordinates.
- `around` 30 m holds six beasts well. More of them want more room.
- `near` has to be larger than `around`, by no more than 45 m. **`mark` only looks 55 m around the player** for ground he can walk to. If he can begin much further away, no beast finds a place in the area and they appear around him instead.
- `mark` keeps beasts at least 9 m from him. In a narrow cave little may be left: look for `no room for` in the log.
- Leave the homes of the ordinary dodos (`homes`) outside the area if you can. They do not count, and players take that for a fault.

## Choosing beasts and numbers

Dodos use bodies 0 to 2. The spear stays at 3. Sea puk, yarzon scavenger and nestling buzzard use bodies 4 to 6 and kinds 5 to 7 respectively. `size` makes them larger. A row of `kind` is name, name within a sentence, body, level, HP, strength of a bite, experience, size. The level in that row is not used for beasts of a leve: they get the level of the leve.

What is known to work with a lancer of level 11 and the companion: six beasts with 210 HP and bites of 17, at levels 10, 12 and 14, take 127 to 225 seconds. Alone it takes 136 to 263, and at level 14 he came down to 97 of 342 HP. An ordinary Old Stumpfoot has 640 HP and bites of 29. Start from these and change one number at a time.

- Every beast also pays its own experience when it falls. Count that in before setting `exp`.
- `quick` has to be reachable, but not by everybody.
- **No more than 42 people and beasts on a map** (`Most` in `main.cpp`), with him, his companion and the levemete. `Battle::most` keeps the places free by leaving out townspeople, for the largest goal on the map. The rules check allows up to 8.
- **Another beast** out of the game is work of its own: a row in `THINGS` in `tools/fight.py`, **behind the spear**, because the spear is `gear.bodies[3]` in several places. The names of its motions have to match `BEAST` and `BITES` there, and it needs its sounds in `tools/sound.py`: update `Cues::beast` too. Check video memory in Limsa, especially after the three new hunts. Do that first and by itself, then the leve.

## Another kind of goal

Ask Fred before you begin, with two or three sentences on how it plays. Then:

- The rule goes into `leve.h` as a question with a clear answer: when is it won, when is it lost? Test that in `ps3/desk/leve.cpp` before anything is drawn.
- `felled()` is the only way to win so far. Add another one beside it and leave `felled` alone.
- The count, the tracker (`guild`) and the journal say "fell" and show a beast. Each goal needs its own words there.
- The companion only knows how to fight what he fights (`Battle::help`). To guard or follow somebody is new for her.
- One strong beast is no new kind: goal 1, more HP and size.

## Checks

In this order. Say which ones ran.

1. The rules and every row, on any computer, in a second. It ends with `PASS`:

   ```bash
   mkdir -p work/scratch && c++ -std=gnu++17 -O2 ps3/desk/leve.cpp -o work/scratch/leve-check && work/scratch/leve-check
   ```

2. It compiles: `bash ps3/desk/docker.sh syntax`
3. It can be won and lost, with real ground and beasts: `bash ps3/desk/docker.sh quick lower-la-noscea`, or whichever map it is on. In `work/desk/quick/log` look for the line `a guildleve: <title>, won after ... seconds`, and that there is no `no room for`.
4. It looks right. `LEVE` is the row counted from 0, `AT` a place within `near`, `V` takes and begins it, `;` waits a second, `T` opens the large map:

   ```bash
   LEVE=0 AT=600,-14 bash ps3/desk/docker.sh look lower-la-noscea -99 0 "V;;;"
   ```

   Open `work/desk/look/look.png`. Look also at the journal and the difficulty: no text may run out of its window.
5. In RPCS3, and on the console: Fred only.

Checks 3 and 4 need packs made from the game. Without them say that they did not run.

## Before you say it is done

- [ ] Title, texts and names are our own
- [ ] Every beast of the area can be reached on foot, and the circle is where they are
- [ ] Begun, won, failed by time, failed by leaving the map, begun again, given up
- [ ] Falling in the middle keeps the count
- [ ] Quit with the plate taken, start again: it is still the same one, not another
- [ ] Paid once, not twice
- [ ] Settings of before still load, and the first leve plays as before
- [ ] `docs/battle.md` has its numbers, `docs/sources.md` a line for whatever is new, `README.md` its name, `docs/worklog.md` an entry
- [ ] Fred was told where to go, what to look for, and what nobody has tried yet
