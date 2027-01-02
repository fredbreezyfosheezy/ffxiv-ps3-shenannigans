# Weapons and classes: how the armoury works, and how to add to it

For agents who are asked for another class or another weapon, and for whoever wants to know how it hangs together. As in 1.0 **the weapon in the main hand is the class**. The choices are lancer (Bone Harpoon), gladiator (Bronze Gladius and Bronze Hoplon), conjurer (Weathered Cane) and thaumaturge (Weathered Scepter). The gladiator is the example on this page.

**Everything comes out of the person's own install.** Models, how they are held, motions, timing, icons and sounds are all in there, and `tools/` reads them. Nobody has to supply GLB, FBX or WAV files. Do not stretch another weapon into the shape, and do not make motions up. What gets committed is the tool that reads it, never what it read.

## What to ask for

What is left open the agent chooses, and says so.

```
Add a class to the FFXIV PS3 project. Follow AGENTS.md and docs/equipment.md.

Class:            (one of 1.23b)
Weapon:           (its name in 1.23b, one for a beginner)
Skills:           (five; without a wish those of the lowest levels)
Level it begins:  (10 fits the beasts by Cedarwood, which are 9 to 14)
```

## Where everything stands

| What | Where |
| --- | --- |
| Name, bar and five skills of a class | `ps3/armoury.h`: `Work`, `work()`, `skill()` |
| How a skill is played out | `ps3/battle.h`, by the bits in `Armoury::Rule` |
| Model of the weapon | `THINGS` in `tools/fight.py`, always at the end |
| Motions, how it is held, frames of the blows | `SETS` in `tools/fight.py`, in the order of `Work` |
| Icons and badge | `SIGNS` in `tools/ui.py`, in the order of `enum Sprite` in `ps3/ui.h`; `icon()` and `badge()` in `ps3/play.h` |
| Sounds | `tools/sound.py`, in the order of `enum Sound` in `ps3/cues.h` |
| Level and experience of each class | `Settings` in `ps3/play.h`: two numbers, two lines in `his()`, one in `grown()` |
| Changing | Gear → Main Hand. `Play::arm` takes the selected weapon or removes it, `Battle::become` does the rest |

## Step by step

### 1. The model

Weapons are in `client/chara/wep/wNNN/equ/eNNN`: `top_mdl/0001` the model, `top_tex2/NNNN` its looks, `top_snd/NNNN` its sounds. Which number belongs to which name is in the game's item tables. The `item_graphics` table of the Bahamut server has them too, and as facts they may be used (put them into `sources.md`). **The look is the variant divided by ten**: the Bronze Gladius has variant 100 and so look `0010`.

| Item | Weapon | Equipment | Look |
| --- | --- | --- | --- |
| Bone Harpoon | w161 | e001 | 0000 |
| Bronze Gladius | w076 | e001 | 0010 |
| Bronze Hoplon | w031 | e008 | 0000 |
| Weathered Cane | w331 | e001 | 0002 |
| Weathered Scepter | w281 | e001 | 0010 |

The scepter uses stf_emp with the off hand empty. It goes from the left hip to the right hand. The first attack supplies all three swings. In Gear, check for 3 damage and a 3.0 second delay. The timing of automatic blows still follows the common battle rule.

Add a row to `THINGS`, behind all others. The numbers 0 to 6 are the dodos, the spear and the hunts, and are used by number elsewhere.

### 2. The motions

`client/chara/pc/c001` to `c009` are the nine peoples, and `act/` in each has a folder for every way of fighting. These have a stance, blows and weapon skills: `2sp_emp` (spear), `swd_sld` (sword and shield), `swd_emp`, `2ax_emp`, `2bw_emp`, `2st_emp`, `clw_clw`, `stf_emp`, `stf_sld`. The cane uses `2st_emp`. The rest goes by their names.

**Spear and sword use the same names for files and clips**, so `STANCE` and `ACTS` serve both. Try them on the new folder first. What differs gets a small table of its own, as `SWORD_ACTS`. A new act needs its place in `Body::Act` and `actName` in `ps3/hero.h`, at the end, before `Acts`.

| Act | File | Clip | Frames for c001 |
| --- | --- | --- | --- |
| Three blows | `atk/base/0001` | `cbbm_atk1`, `2`, `3` | 35, 39, 33 |
| Weapon skill | `wsc/base/0001` | `cbbm_ws_z_1`, `_2` | 65 and 45 |
| Block | `bid/base/0001` | `cbbm_grd1_f_1`, `_2` | 10 and 35 |
| Rampart | `mgc/base/0002` | `cbbm_abl_3_pow` | 90 |
| Aegis Boon | `mgc/base/0022` | `cbbm_abls_3` | 90 |

### 3. How it is held

The skeleton has joints for weapons in the hand and put away. Do not place anything by eye. Drawing and putting away have a command, `RaptureWeaponAutoConstClip`, for the frame in which the weapon changes hands (its last number: 0 main hand, 1 off hand). **In that frame both joints lie on each other**, so `hand · inverse(put away)` is how it hangs. `mounts()` in `tools/fight.py` works that out for each people, and stops if drawing and putting away differ by more than 8 cm.

| | In the hand | Put away | Seen from there |
| --- | --- | --- | --- |
| Sword | `n_buki_r` | `j_buki_kosi_l`, left hip | X = (0, 1, 0), Y = (1, 0, 0), about −.15 m along X |
| Shield | `n_buki_tate_l` | `j_buki_sebo_l`, back | X = (0, −1, 0), Y = (−1, 0, 0), about .20 m along X |
| Spear | `n_buki_l` | `j_buki_sebo_r`, back | X = (0, −1, 0), Y = (−1, 0, 0), about .15 m along X |

The spear is not drawn that way yet: it still hangs as the recording shows it, see [battle](battle.md).

`mounts()` knows the sword on the hip, the shield on the left of the back and the cane on the right. The viewer knows the mounts left, back, right, hidden and hip (`Equipment::Mount`).

### 4. The frames of the blows

`SETS` has voice, swing and hit of the three blows, 30 frames a second. Voice and swing are commands in `atk/base/0001` (`swing_cues` in `tools/contacts.py` reads them). The hit is ours: a frame after the blade is fastest. For the sword: 6, 10, 12 and 9, 11, 13 and 6, 10, 12.

### 5. The skills

Names, levels, TP and waits are those of 1.23b. Every skill has a folder in `client/vfx`: `wsc/` for weapon skills, `abl/` for the others. Its schedule says in which frame the sound begins, when it calls its target, and how many frames later the damage comes. Those are the last three numbers of a skill in `armoury.h`.

| Skill | Schedule | Sound, frame | Target | Damage | Sound of the hit | Icon |
| --- | --- | --- | --- | --- | --- | --- |
| Fast Blade | wsc/1023 | 33fe0077, 0 | 30 | +1 | 33fe0080 | 41122 |
| Savage Blade | wsc/1025 | 33fe0078, 20 | 34 | 0 | 33fe0079 | 41124 |
| Phalanx | wsc/0032 | 33fe006a, 27 | 30 | +2 | 33fe00a5 | 41130 |
| Rampart | abl/0536 | 33fc0069, 0 | | | | 41118 |
| Aegis Boon | abl/0583 | 33fc0082, 0 | | | | 41117 |

What is special about a skill is one of the bits in `Armoury::Rule`: never misses, only after a miss or a block, stronger after another one, for himself alone. Use those that are there. A new one is a line in `Rule` and one place in `Battle::wrong`, `use` or `strike`. How much it does is ours, as the server knew that.

### 6. Icons and sounds

- Icons are 44 x 44 points in `data/1C`. The number of the file is `0x1c590000 + 0x10000 * (icon / 10000) + icon % 10000`. The fifteen of the gladiator are 41116 to 41130. **Which is which was taken from their order**, not from a table.
- Badges: `0x1c5d04fb` sword, `fc` fist, `fd` axe, `fe` spear, `ff` bow.
- The interface uses 703 of 704 rows. The next class needs a larger `HEIGHT` in `tools/ui.py`. 64 rows are 256 KB of video memory, and Limsa has little to spare.
- `top_snd` of a weapon is a table of sound numbers. Slots 4 and 5 are the swings, slot 0 the hit.

### 7. Put it together and check

```bash
c++ -std=c++11 -O2 -o work/scratch/slim tools/slim.cpp tools/meshoptimizer/*.cpp
```

```bash
python3 tools/fight.py "$HOME/Games/FINAL FANTASY XIV" work/fight.chr work/scratch/slim
```

```bash
python3 tools/sound.py "$HOME/Games/FINAL FANTASY XIV" --effects-only
```

```bash
python3 -c "import sys; sys.path.insert(0, 'tools'); import ui; ui.interface(sys.argv[1], 'work/ui.ui')" "$HOME/Games/FINAL FANTASY XIV"
```

Seconds each, with numpy and Pillow. Viewer and packs belong together: a new viewer refuses an old `ui.ui`. An old `fight.chr` still works and has the lancer only.

- `c++ -std=c++17 -o work/scratch/equipment ps3/desk/equipment.cpp && work/scratch/equipment`: every skill has its place, mounts, frames of the hands.
- `bash ps3/desk/docker.sh syntax`, then `quick`. The self test has every class fight a beast. Look for `a fight as a ...` and that every skill was used.
- Pictures, with `CLASS=1` for the gladiator: `CLASS=1 NOWORLD=1 bash ps3/desk/docker.sh look lower-la-noscea 0.6 -0.1 "cccA;;" 0`. Look at him with the weapon put away, drawn, in a blow, and as a Lalafell and a Roegadyn (`ME=3`, `ME=5`). `b` lifts the shield.
- As both Miqo'te women (`ME=2`, `ME=11`). One of them is also the body of K'rhesa, and two people cannot share one body with two weapons.

## Trying the conjurer

Choose the Weathered Cane under Gear → Main Hand. The off hand should be empty. Draw with R1. Try Stone and Aero before the dodo comes close, then Cure after a bite. Protect helps a companion within 8 yalms too. Cleric Stance toggles after a 30 second wait. Switch away and back to check the level. For a desk picture use `CLASS=2`.

When Johnny borrows a spell on lancer or gladiator, the viewer plays the short or long cast from that weapon’s own folder (`2sp_emp` or `swd_sld`). The two clips use the same names as the cane clips below. Separate slots keep both physical attacks intact. The spell still lands on its own timer, including with an older fight.chr that lacks these motions.

The cane has one basic attack. All three turns use it. The short and long casts occupy the slash and thrust slots. On c002, c004 and c008 the short motion ends on frame 90, too soon for a three second spell. Both casts start with `bid/base/0001` clip `cbbm_abl_1`. The second clip is `mgc/base/0004` for two seconds or `0001` for three.

| Action | Level | MP | Cast / recast in seconds | Schedule | Sound |
| --- | --- | --- | --- | --- | --- |
| Stone | 1 | 75 | 2 / 6 | mgc/0513 | 286d00e6 |
| Cure | 2 | 40 | 2 / 5 | mgc/0101 | 286d0068 |
| Aero | 4 | 75 | 3 / 6 | mgc/0510 | 286d0026 |
| Protect | 6 | 80 | 3 / 30 | mgc/1085 | 286d00b9 |
| Cleric Stance | 10 | 0 | 0 / 30 | abl/0692 | 33fc0002 |

The badge and action icons are inferred from the order and pictures in the install. The five actions have their own [effects](battle.md#conjurer). Stone and Aero deal direct damage only.

With the cane drawn, choose Cure with ← or →. Look for Self or K'rhesa above the icon. Press ✕ to heal that person without losing the enemy. Try once with her HP bar lower than yours, once the other way round. The effect should follow the one healed and the log should give the amount. With her out of the party, Cure should always say Self.

## What is ours

A shield catches one blow in five from the front, seven in ten with Aegis Boon, and lets 40 % through. Not while he strikes. Rampart takes a quarter off for a minute, for a companion within 8 m as well. A follow-up counts for 8 seconds. The gladiator begins at level 10 where the game begins at 1, as the beasts here are 9 to 14.

## What is missing

- **The skills of the gladiator have no light of their own**, only that of the hit (`dkpa_zan`, the cut all fights share). `tools/particles.py` reads the schedules of Phalanx and Rampart. In those of Fast Blade and Savage Blade it stops at models it has no pictures for, and in Aegis Boon at a link between generators.
- Timed guards and passive blocks play the Hoplon sound. With the shield equipped Johnny raises it on the left. Without it he parries on the right.
- One weapon for each class, and no inventory to choose from.
- K'rhesa is always a lancer.

## The file

`fight.chr` has `EQP2` at byte 28 of its head, then how many sets there are, where they begin, and that there are nine peoples. `write` in `tools/fight.py` has the details. Each set begins with these 100 bytes, or with zeros for the spear:

| Offset | Meaning |
| --- | --- |
| 0 | EQP1 |
| 4 to 6 | How many items, frame of drawing, frame of putting away |
| 8 and 12 | Model, mount in the hand, mount put away, size in percent. Left 0, back 1, right 2, hidden 3, hip 4 |
| 16, 19 and 22 | Voice, swing and hit of the three blows |
| 25 | Name for Gear, up to 24 letters |

Before there were classes the head held one such set by itself. `tools/equipment.py` still puts one into such an older pack.

## Inspecting gear

The catalog in ps3/gearstats.h matches the packed names. A renamed weapon gets no guessed values. Run the isolated check with `clang++ -std=c++17 ps3/desk/gear.cpp -o work/scratch/gear-check && work/scratch/gear-check`. Check the Bone Harpoon against the Bronze Gladius for 13 to 10 damage and 3.3 to 2.5 seconds. Removing a coat from a fully dressed Johnny should show 57 to 39 Defense.

## Johnny’s clothing IDs

The six c005 models refer to c001 textures except the belt, which refers to c005. The texture indices in JOHNNY select the files below. Matching the catalog equipment point, model and variant gives these candidates. Each entry pairs an item ID with its icon ID. A range advances both numbers together.

| Slot | Point | Model / texture | Item → icon |
| --- | --- | --- | --- |
| Head | 9 | e013 met / 0000 | 8011501 → 80588 |
| Body | 11 | e013 top / 0006 | 8030813–8030816 → 80774–80777, 8030818 → 80776 |
| Hands | 14 | e013 glv / 0000 | 8070801–8070802 and 8070807–8070808 → 81077–81078 |
| Waist | 16 | e006 pch / 0000 | 8090301 → 81257 |
| Legs | 13 | e005 dwn / 0000 | 8050301–8050304 → 80207–80210 |
| Feet | 15 | e013 sho / 0000 | 8081101–8081104 → 81199–81202, 8081118 → 81199, 8081119 → 81202, 8081123 → 81201 |

The head matches Dated Sheepskin Pot Helm and the waist matches Dated Leather Survival Belt under this lookup. The others belong to the acton, mitts, chausses and leggings families. The recording supplied an appearance. The viewer uses hand-picked colours and mesh parts. There is no saved item ID in the worn bits. A matching icon alone cannot distinguish dated and ordinary items sharing it.

## Inventory and shield

The bag reads each weapon and its optional shield from fight.chr and each changeable slot from the current wardrobe. The number of items depends on the wardrobe and weapon packs. There is one choice per clothing slot. The four unresolved pieces still use slot signs. The other six icons come from EQUIPMENT in tools/ui.py, after the map markers in Ui::Sprite. Rebuild ui.ui with this viewer. No change in texture dimensions.

The saved shield choice survives a change to a two-handed weapon and back. Off Hand controls the second carried model and the ability to block. The companion keeps her own equipment. There are no accessory models, condition, repair, materia, item rewards or jobs in this inventory yet.
