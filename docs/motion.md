# How people move, lean, look and swing

All of it is in `ps3/hero.h`. `tools/chara.py` packs the game's motions and marks what each joint is for (`ROLES`).

## What the game's files say

`client/chara/pc/c*/skl/0001` and every hair and hat (`hir_mdl`, `met_mdl`) hold `SEDBPHB` sections: physics. They can be read as plain tables with names. Only the names and a few limits were looked at, none of it is used as it is.

| Name in there | What it is | Here |
| --- | --- | --- |
| `chain_j_ex_h002_ke_l_001` and the like | A strand of hair or the feather of a hat | `Body::swing` |
| `spring_j_skirt_f_l_j_skirt_f_r_001` ... | Springs between the six joints of a skirt | Each joint swings for itself |
| `sebonemage` | "Bending the spine": -8 to 8 and -10 to 10 degrees | `Person::lean`: the whole body, up to 10 degrees, by speed and turn |
| `look_ik_001` | Head, neck and chest turn to something: limits from 6 to 80 degrees | `Person::look`: half of it the head, a third the neck, the rest the chest |
| `asi_fix_ik_l`, `ude_fix_ik_l`, `hara_fix_ik` | Feet, hands and hips held in place | Not yet |

A tail has every joint twice: `n_sippo_a` is turned by the motions, `n_sippo_phx_a` hangs on it, never moves by itself and carries the corners. So the last one waits for the physics.

## Swinging

- One point for every joint that swings, where its end is: the next joint, or about as far as its corners reach. It keeps going (what is left of its speed after a sixtieth of a second: 0.82 to 0.93), is drawn back to where the motion has it, feels a part of its weight, stays as far from the joint as it is long, and gets only so far from its place (15 to 40 degrees). The joint is turned the shortest way to it, and what hangs on the joint follows.
- It lives in the world, not in the body. So running, stopping and turning move it by themselves.
- Hair, tail, ornament, ear, pouch, cloth: six sets of numbers, `Body::spring`. They are ours, tuned by eye.
- Only for him and people within 12 m, who get a new pose with every picture anyway. 11 to 18 points for each.

## Weight

- Standing, walking and running go on and on. Ten more motions are played once: starting to walk (1.4 s) and to run (1.2 s), stopping on the left or the right foot (1.6 s from a walk, 2.3 s from a run), turning by a quarter or a half to either side.
- `Body::feet` watches the toes when a body is loaded, as they go last from the ground: how high they and the ankle are and how far ahead of him, for every frame of walking, running, starting and stopping. A foot stands if its toes are low, more so if the ankle is low too, and not if it swings forward.
- For the crowd and in battle, the planted foot guides starting and stopping (`Person::step`). In the air his speed goes from what it was to what the landing foot will have.
- A stop begins with the foot and at the frame that fits best how his feet are and go (`Person::alike`). If nothing fits, he takes up to 0.07 s more of a run, or 0.2 s of a walk. The old foot-driven run ended after 1.2 to 1.6 m. Player travel now uses the [client speed curves](retail.md) while the stop clip plays.
- Outside battle the player now aims for 2 m/s walking and 5 running, from the [client movement table](retail.md). The smallest used to walk at about 1.4. Their steps now cycle faster. Other people keep their stride limits.
- A stick that is let go comes by walking on its way back to the middle, for one or two pictures. Taken at its word, he stopped from a walk at the speed of a run, and slid (Fred saw it). `Meant` waits three ticks (0.1 s) before accepting a walk from rest or a run. And a stick on its way out to running begins the run, not the walk.
- How far a standing foot slides after the stick is let go from a run, mean of 24 moments: 60 to 100 cm before, 2 to 4 cm with the previous foot-driven build, for four bodies of different height.
- When a walk starts, the first moments of starting to walk, which only shift the weight, are left out, and a stop can be broken off at any time.
- People in the crowd keep the previous movement rules. They turn round with steps when they are spoken to.

## Heads

He looks at the one he aims at. People look at him when he comes within 4.5 m, some of them and for a few seconds, those who stand together look at each other, and whoever talks to him looks at him, down or up as need be.

## Battle clips

The viewer plays the motions at their stored 30 frames a second. A two-part attack uses the whole first clip, then carries any fraction of a frame into recovery. The spear changes hands on the WeaponAutoConst frame for the body, between frames 7 and 8 when drawn and 23 and 26 when put away.

During IgnoreLookAt the pose controls the head and chest. We ease target tracking back in over the last four frames. A skill keeps its pose through the first clip and 15 frames of recovery. See [the offline measurements](retail.md). Run the clock check with `c++ -std=c++17 ps3/desk/acts.cpp -o work/scratch/acts && work/scratch/acts`.

## Running on, and the view behind him

Fred's wishes of December 31, not the 1.23b client's. The free camera and autorun are in `ps3/travel.h`. `ps3/desk/travel.cpp` checks them at 30, 60 and 120 Hz.

- **L1** lets him run on to where the view looks (`Autorun`), so the right stick steers. The left stick steers as well. L1 again or the left stick pulled back ends it, as do talking, falling, flying and travelling. The large map only makes him wait.
- **R2** remembers his heading on the first press. A tap eases the camera to that one angle in about half a second, even if he turns while running. With no enemy to lock, only a hold of 0.15 s or more follows his turns. Releasing freezes the last heading. The right stick takes over at once.
- With his weapon drawn or under attack he waits 0.15 s before locking. A tap still uses the heading at the press. A hold takes the selected enemy. With no target he looks once along his current heading, even if the camera is looking away. If nothing qualifies, the camera comes behind him. Losing the target or opening a menu cancels the hold until the next press. R3 toggles its own lock.
- `CameraArc` in lock.h uses the same spring as `Center`. On lock or a change of target the old eye swings round him on the shorter arc. The aim follows it. On release he keeps the direction he was looking while the eye comes back behind him. Check near walls and with the enemy directly behind him. See ps3/desk/targeting.cpp.
- **L2 held** turns the right stick's up and down into nearer and further (`zoomed`), as in A Realm Reborn. Left and right still turn.
