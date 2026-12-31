# Equipment for the viewer

One fight pack describes one shared set. Johnny and his companion each have their own copy on screen. The original pack needs no change. Gear still shows Main Hand and the Bone Harpoon. Draw it, make three plain attacks, then put it away. Check both fighters and try turning motion blur on. A paired set appears as Weapon Set and the same button equips or removes both pieces.

This is a loader for prepared models and motions. Lancer skills, skill effects, damage and reach still apply. There is no class switch or shield block. The viewer has one effects bank for both fighters.

## What to supply for a sword and shield

Keep any game files on the Mac. For a new set, original or otherwise shareable materials can be supplied in these interchange formats. Filenames are suggestions. They need conversion before the viewer can use them.

| Material | Useful files and details |
| --- | --- |
| Sword and shield | Two GLB files, or one with two named objects. Include textures and materials. Mark the grip point and orientation on each model. Give the size in metres and show where each item rests when stowed. |
| Rig | A bind pose, joint hierarchy, right and left attachment joints and back joint. The animation file can include all of this. For a first fit, supply one body and identify it. Both fighters need compatible rigs for a full test. |
| Motion | GLB or FBX with named clips. Start with combat idle, draw, sheathe and three basic attacks. For a full set add walk, run, strafe both ways, retreat, starts, stops, turns, skill actions, flinches and fall. Include a guard pose and block reaction for future blocking. |
| Timing | Source frame rate, grip change on draw and sheathe, voice, swing and contact on each attack. Note where each loop starts and ends. |
| Effects | Separate dry WAV files for two swing variations and one impact. Optional draw, sheathe and block sounds can be kept for later. Prefer mono 16-bit PCM at 48 kHz. No music needed. |

## Preparing a viewer pack

The current input to the viewer is still fight.chr, hero.chr and effects.pcm. The following example describes an already prepared fight.chr with the main item at index 3 and a second item at 7. Entries 0–2 and 4–6 belong to beasts. Both items must already have their grip origin and orientation baked into their meshes. Back uses the body's stowed transform. Hidden removes the item until drawn.

Save the example as set.json. Its numbers are illustrative. All frames use the viewer's 30 Hz clock. Each attack lists voice, swing and hit in that order.

```json
{
  "name": "Sword and Shield",
  "draw": 6,
  "sheathe": 17,
  "items": [
    {"model": 3, "drawn": "right", "stowed": "back", "percent": 100},
    {"model": 7, "drawn": "left", "stowed": "left", "percent": 100}
  ],
  "attacks": [[5, 8, 12], [4, 7, 10], [4, 7, 10]]
}
```

Run `python3 tools/equipment.py work/scratch/prepared.chr work/scratch/set.json work/scratch/test.chr`. It creates a new file, leaves the source alone and changes only bytes 28 through 127. It cannot add a missing mesh, import GLB or FBX, retarget clips or convert WAV files. The seven-entry Lancer pack has no index 7. A rebuild with tools/fight.py still produces the regular Lancer set.

The existing motion table supplies the clips for every body. Custom sets using the left hand require a distinct nonzero support joint. The existing Swing, Reverse and Impact slots in effects.pcm supply the sounds. Only the three plain attacks use the new timing table. There are no new sound slots.

## Header and checks

At byte 28 of the XCHP header, four zero bytes select the original model 3, left-hand grip with right-hand fallback, back transform and per-body draw timing. Otherwise the following offsets are relative to byte 28. Numeric fields in this extension are unsigned bytes.

| Offset | Meaning |
| --- | --- |
| 0 | EQP1 |
| 4–6 | Item count, draw frame, sheathe frame |
| 8 and 12 | Model index, drawn mount, stowed mount, scale in percent. Left 0, back 1, right 2, hidden 3. |
| 16, 19 and 22 | Three attack triples |
| 25 | Up to 24 printable ASCII bytes for Gear, padded with zeroes |

Compile `c++ -std=gnu++17 ps3/desk/equipment.cpp -o work/scratch/equipment-test` and run `work/scratch/equipment-test work/fight.chr` with the original pack. A second optional path checks the example's header. This tests metadata only. Check hands, shadows, blur and memory on the console with each new set. A larger model can increase the memory needed by every pose slot.
