# Log of the work

Shared by Fred, Claude and Codex. The newest entry is on top. How to work here stands in `AGENTS.md`, what the viewer can do in `README.md`.

## Who has what

Write a line here before you change something, and take it out when you are done.

| Who | Since | What | Files |
| --- | --- | --- | --- |
| Nobody | | | |

### January 2, 2027, orange slices recover separately (Codex)

Orange refills one slice every 4.25 s from the last spend. The shared 3, 5 and 8 s recasts no longer refund slices. Blue still takes 1.65 s. Try True Thrust then Vorpal at 3 s with no critical or kill.

Checked sustained use and sanitized controller timing at 30, 60 and 120 Hz. Passed 13 desk units, packed hits, both desk patches and four PPU syntax checks. Both builds passed with the two known unused functions. Signed and verified 20 staged files including the concurrent bomb fall change. No packs changed. Docker unavailable. Checked both HUDs in source only. No RPCS3 or console run.

### January 2, 2027, bombs fall on defeat (Codex)

Bombs and Cindermaw drop the extra yalm in about 0.45 seconds and hover again on return. A sanitized scratch battle test passed two deaths and returns at 30, 60 and 120 Hz, including aldgoat and jellyfish controls. Both builds passed with the two known unused functions. Rebuilt with concurrent stamina changes and verified all 20 staged files. Packs unchanged. Docker unavailable. No visual, RPCS3 or console run. Check where the body rests before it fades.

### January 2, 2027, chat above the action bar (Codex)

Raised the standard log 88 points and the Alpha log another 36 during play. Gear stays as it was. Checked full logs against the L2 label and sample icons in isolated Mac previews. Docker unavailable. Built for the console with the two known unused functions, signed and compared the staged EBOOT.BIN and checked the unchanged packs and maps.txt. No RPCS3 or console test. Try the leftmost action with Stamina on.

### January 2, 2027, friendly actions with the weapon put away (Codex)

Confirming yourself or K'rhesa opens the bar without drawing. Cure, Protect, buffs and medicines work there. Drawing interrupts a cast. Healing during a fight still returns to the foe.

The sanitized controller test in work/scratch/peace passed 12 sequences at 30, 60 and 120 Hz with Stamina on and off, plus interruption and combat return. Passed 13 desk units, packed hits, both desk patches and four PPU syntax checks. Both builds passed with the two known unused functions. Signed and verified all 20 staged files including the concurrent L1 changes. No packs changed. Docker unavailable. No visual, RPCS3 or console run. Check the hands during Cure with the cane put away.

### January 2, 2027, L1 follows Johnny’s stance (Codex)

With Stamina on, drawing ends autorun. L1 guards even before a foe turns angry. Release and press again to change what L1 does. Stamina off is unchanged.

Travel and a sanitized scratch battle check passed at 30, 60 and 120 Hz, including holding through stance changes. Both builds passed with the two known unused functions. Signed and verified the staged EBOOT.BIN and compared all staged packs and maps.txt. No pack changes. Docker unavailable. No visual, RPCS3 or console run. Try R1 during autorun, then hold L1 away from enemies.

### January 2, 2027, spell meshes and sound timing (Codex)

Fire, Thunder, Cure and Protect now use 3D meshes. Added generated layers, Stone debris and four ice cycles. Casting starts sounding at frame 10. Fire waits one frame for its target cue. The reactions follow the target schedules. Keep VFX4 ui.ui with this EBOOT.BIN. Preserved the headgear edits.

Built the mine in scratch and rebuilt the final UI separately. Inspected desk projections. Passed 13 desk units, hits, packed cues, both patches, four PPU syntax checks and both builds with the two existing unused functions. Sanitized checks covered 42 casts and 12 interruptions plus simultaneous lights. Signed and verified all 20 staged files. Map selection unchanged. Docker unavailable. No RPCS3, console or matched Windows playback. Check bright overlaps, size near the camera and the timing of sound against the flinch. See docs/retail.md for approximations.


### January 2, 2027, show headgear (Codex)

Configuration can hide the helm. Only drawing and wardrobe selection use the visible slots. Defense still counts the helm.

The wardrobe test passed on hero.chr. A scratch settings test saved and restored Off with all gear equipped. Built, signed and compared EBOOT.BIN and checked the staged packs against work/. No packs changed. Docker unavailable. No visual, RPCS3 or console test. Check hair and Defense with the helm hidden.


### January 2, 2027, guard strength follows equipment (Codex)

At equal levels a shield stops 40% timed or 20% held. A weapon stops 25% or 10%. Gear can shift these by five points either way. Passive blocks are unchanged.

Desk stamina passed for gaps from -20 to +20. Rebuilt with the concurrent timing edits, signed and staged EBOOT.BIN and compared the staged files. No pack changes. Docker unavailable. No RPCS3 or console run. Compare a gold L1 press with holding early against the same foe.

### January 2, 2027, weapon skill timing (Codex)

With Stamina on, all orange weapon skills wait on the same 3, 5 or 8 second timer. The spent slices return together. Spare slices still work for heavy swings.

Checked each frame at 30, 60 and 120 Hz. The sanitized battle harness in work/scratch/wsclock refused Vorpal Thrust two seconds after True Thrust and allowed it at 3.1 seconds. Desk unit checks, hits, both patches, four PPU syntax checks and both builds passed. Verified 20 staged files. No pack changes, visual check, RPCS3 or console run.

### January 2, 2027, spells fill the main-hand gauge (Codex)

On both HUDs with Stamina on, the pale cast now fills the orange gauge's frame. Only a held attack uses the little bar above. No change to timing or refill.

Real PS3 build passed with the two known unused functions. Signed and verified EBOOT.BIN and checked the staged files against work. Docker unavailable. No picture, RPCS3 or console run. Try Fire and watch the orange gauge return.

### January 1, 2027, second-row medicines (Codex)

Reproduced a party highlight taking ✕ and a refusal with 0.7 s recovery left. Medicines now go to the player without switching targets and can wait through a short recovery. Show actual gains and refusal reasons above the player. Preserved the latest guard and large-enemy changes.

The sanitized controller harness in work/scratch/potion checked 120 cases across all medicines, four classes, both stamina settings and 30, 60 and 120 Hz. Replayed the original cases. Desk checks, four PPU syntax checks and both builds passed with two existing unused functions in the builds. Verified all 20 staged files. Only EBOOT.BIN changed in USRDIR. No pack changes, visual check, RPCS3 or console run. Test with HP missing and look for green text and one fewer Potion.

### January 1, 2027, weapon hits no longer hide in an aldgoat (Claude)

Fred asked for the same as with the spells below. Hits on a foe and the lancer's skills now come as far forward as the body reaches, and grow up to 1.34 times with it. What hits him or his companion is unchanged. Mostly the aldgoat and Stormhorn needed it.

A desk preview with the real bodies went from 4 to 34% of the light showing on an aldgoat to 95 to 100, with him 2 m from its middle. At 1.5 m it is 40 to 65, as the light stays behind him. Thirteen desk checks, hits, both patches, four PPU syntax checks and both builds passed, with the two known unused functions. All 20 staged files verified. Only EBOOT.BIN changed, and it holds the spells too. No full desk run, RPCS3 or console run. Before is in work/scratch/hitfit.

### January 1, 2027, spells no longer hide inside big enemies (Claude)

Fred saw spells inside the mesh or too small. Both were so on big bodies. The light came 0.85 m towards the eye whatever it hit, and an aldgoat reaches 1.67 m. Now it comes as far as the body reaches and grows with it, up to 1.8 times. Dodos look as before. The rule is in spellfit.h, with small changes in play.h, battle.h and hero.h. Fred gave the go for play.h and battle.h while Codex's line still names them.

A desk preview with the real bodies and a depth buffer went from 0 to 2% of the light showing on an aldgoat to 100%. Numbers in retail.md. Thirteen desk checks, hits, both patches, four PPU syntax checks and both builds passed, with the two known unused functions. All 20 staged files verified. Only EBOOT.BIN changed. Docker was down, so no full desk run. No RPCS3 or console run. Before is in work/scratch/spellfit.

Next: watch the frame time with Fire close to a big enemy, as its layers now cover more of the screen.

### January 1, 2027, a stronger warning in the pad (Claude)

Fred asked for a stronger and longer warning. Gold now runs the large motor at 150 for 200 ms with the small one for 120 ms, before 52 for 55 ms. It comes during a swing as well. L1 cuts it off, and a caught blow went from 135 to 210 to stay above it.

Twelve desk checks, hits, both patches, four PPU syntax checks, the button and fight harness and both builds passed, with the two known unused functions. All 20 staged files verified. Only EBOOT.BIN changed. Not felt on any pad yet. Before is in work/scratch/tell.

### January 1, 2027, a held guard tires and comes down softly (Claude)

Fred asked for both. After the good moment a held guard uses up a blue slice a second and then drops. He lowers it by playing the raise backwards, also after a recoil. Pressing again on the way down turns it round where it is.

Twelve desk checks, hits, both patches, four PPU syntax checks, the button and fight harness at 30, 60 and 120 Hz and both builds passed, with the two known unused functions. All 20 staged files verified. Only EBOOT.BIN changed. No desk picture, RPCS3 or console run. Before is in work/scratch/drain. One second a slice is a first guess.

### January 1, 2027, hold L1 to guard (Claude)

Fred tried the build below in RPCS3. Guards were hard to land and he saw no recoil. Whoever answered the gold was too late, a swing refused the guard until its recovery was over, and a moving body shows the recoil from the waist up only. Now the good moment is 0.45 s and Aegis Boon's 0.6, L1 can be held, a guard breaks off a recovery or follows a swing, and he stands still for the start of the recoil. See battle.md for slices, damage and a comparison.

Twelve desk checks, hits, both patches, four PPU syntax checks, the button and fight harness at 30, 60 and 120 Hz and both builds passed, with the two known unused functions. All 20 staged files verified. Only EBOOT.BIN changed. Docker was down, so no desk run and no picture. Not seen in RPCS3 or on the console yet. Before is in work/scratch/holdguard.

Look at a long hold: he stands still in the last frame of the raise. The game has a loop for it, cbbm_grdNid_2lp, which needs a new fight.chr. Damage behind a held guard and the slices are first guesses.

### January 1, 2027, Guard on L1 and blows that land when they look it (Claude)

In a fight with the weapon out and Stamina on, L1 guards. Otherwise it runs on as before. L3 does nothing now. Ordinary attacks land and sound at the frames of each species. The guard goes up sooner, stays up through the window, recoils at the moment of the blow and comes down without a recoil when nothing lands. Fred gave the go for battle.h and play.h while Codex's line above still names them. Codex's medicine changes are in the build.

Twelve desk checks, hits, both patches, four PPU syntax checks and both builds passed, with the two known unused functions. The button and fight harness with the real battle.h and a stand-in body checked the guard at leads from 0.04 to 0.30 s and on a miss, at 30, 60 and 120 Hz. All 20 staged files verified. Only EBOOT.BIN changed. Packs, maps and settings did not. Docker was down, so no full desk run and no picture. No RPCS3 or console run. The files before are in work/scratch/l1guard.

Next: a sound on the blue glow, rumbles that differ in shape, an impact for each weapon, and the beasts' _rac motions. Check on hardware how the jump into the recoil looks, and the bomb's quick second attack.

### January 1, 2027, attack spell animation (Codex)

Added five textured models and seven layers. Position, roll and changing texture frames now play from VFX3 in ui.ui. Use the matching executable. The sheet costs another 128 KiB in video memory. This is still a projected effect. See retail.md for limits.

Rebuilt the mine in scratch and compared the UI pack byte for byte. Inspected seven desk frames per attack spell. Checked 79 layers and ran an extracted draw loop under sanitizers at 30, 60 and 120 Hz at four depths. Desk tests, four PPU syntax checks and both builds passed with the two existing unused functions in the builds. Verified all 20 staged files. No RPCS3, transfer or console run. Check Fire near the enemy, Thunder after contact and Blizzard against bright ground.

### January 1, 2027, larger attack spells (Codex)

Increased projected width and height by up to 80% for Fire, Blizzard, Thunder, Aero and Stone, including borrowed casts. Kept a close camera cap. See retail.md for model coverage and preview measurements.

Inspected the before and after desk preview. Desk tests, 72 packed layers, four PPU syntax checks and both builds passed. Two existing unused function warnings. Verified all 20 staged files. No packs changed. No RPCS3 or console run. Check Fire near the target and at range.

### January 1, 2027, manual shield, spell hits and all 30 slots (Codex)

With Stamina on only L3 blocks. Aegis Boon widens the window to 0.45 s. Attack spells keep their own flash and sound without physical sparks or the pain call. Dropped the borrowing cap. L2 + ✕ copies to another slot. Older viewers may clear duplicates and excess borrowed actions.

Four PPU syntax checks, desk tests, packed mixer and layer checks passed. Sanitized stand-in fights checked 1,000 unguarded blows, Boon, five direct and five borrowed spell hits, and controller timing at 30, 60 and 120 Hz. Compared all five PCM clips with the install and inspected a desk preview. Both builds passed with two existing unused functions. Verified all 20 staged files. No packs changed. No RPCS3 or console run. Check spell visibility and mix on hardware.

### January 1, 2027, shield arm and attack timing (Codex)

The gladiator raises his shield with grd2 and keeps grd1 for a sword parry. Gold gives a single weak pulse. Timed and passive blocks play the louder Hoplon clip, pulse both motors and flash at contact and on the HUD. The orange bar follows a manual swing through recovery. Fixed a rounding delay of one frame.

Measured both hands and compared the packed guard and parry with all nine installed sets. Rebuilt fight.chr and the mine geometry in scratch. Pillow was unavailable so skipped unchanged portraits, UI and parchment. Desk checks, packed mixer test, sanitizer checks at 30, 60 and 120 Hz, four PPU syntax checks and both builds passed. Inspected the HUD preview and verified all 20 staged files. Use fight.chr and EBOOT together. Still to feel and hear on hardware. No RPCS3 or console run.

### January 1, 2027, blue warning before Guard (Codex)

The shield brightens blue up to 0.30 s before gold. The first incoming frontal hit takes priority. Gold still marks the 0.32 s guard window.

Inspected the desk preview. Desk checks, timing tests at 30, 60 and 120 Hz, four PPU syntax checks and both builds passed. Verified all 20 staged files. No pack change, emulator run or console run.

### January 1, 2027, L3 guard motion and timing (Codex)

L3 starts the weapon’s own guard motion and spends a blue slice. After 0.45 s he can guard again if he has another slice. The shield behind Attack flashes gold for a guardable frontal hit. The extra cooldown strip and cue above the enemy are gone.

Checked both motion parts for all 36 weapon and people combinations in fight.chr. The pack matches the mine rebuild. Desk checks, controller tests with sanitizers at 30, 60 and 120 Hz, four PPU syntax checks and both builds passed. Inspected the desk HUD and verified all 20 staged files. No RPCS3 or console run. Check the motion and cue together on hardware.

### January 1, 2027, casting sound and Thaumaturge (Codex)

The shared casting sound stops on release or interruption. Equip the Weathered Scepter for level 10 Thaumaturge. Its five actions have their own cues and effects. Fire hits one enemy. Saved medicines keep their letters. See equipment, sound, battle and retail notes.

Rebuilt the mine in scratch. Its hero, fight and UI packs match. Checked mounts and spell lengths for all nine bodies and inspected packed icons. Actions, gear, equipment, stamina, 106 cues and 72 layers passed. Sanitized simulations with stand-in bodies checked combat, borrowed spells, interrupted MP cost and a separate save round trip. Built and signed the console viewer including guard timing and motion, with two existing unused warnings. Verified all 20 staged files. Docker offline. No full desk run, RPCS3, transfer or console test. Listen for the cast and check the hip transition on hardware.

### January 1, 2027, Guard behind Attack (Codex)

L3 spends one blue shield slice on every class. Phalanx and Aegis Boon use the same three. The blue ring sits behind Attack and the strip under L3 Guard shows its own cooldown. No pack changes needed.

Desk checks, controller tests, four PPU syntax checks and both viewer builds passed. Inspected the desk HUD preview. The staged portrait build has identical viewer ELFs. Verified its EBOOT and the other 19 staged files. No RPCS3 or console run.

### January 1, 2027, Johnny’s outdoor portrait (Codex)

Replaced the whole-face tint with a lighter peach dye and a subtle boost to the existing blush. Use hero.chr and the viewer together. The pack layout is identical. Only Johnny’s seven texture entries changed. His iris is unchanged and eye whites match before compression. Check in Cedarwood daylight against Fred’s paired portraits.

Isolated mine rebuild, all 4096 clothing combinations, twelve Mac checks, hits, both patches, four PPU syntax checks and both builds passed. Signed and verified 20 staged files. Map selection and saves unchanged. No rendered comparison, emulator, transfer or hardware run.

### January 1, 2027, wildlife across Lower La Noscea (Codex)

Three named bosses and roaming enemies reuse distant bodies on reachable ground. Old Stumpfoot stays east of the start. Bombs hover one yalm higher. Townspeople and levemetes start hidden. Enable that switch in Configuration to speak to Idrielle.

Desk simulation with packed ground and walls, real battle and reach code and stand-in people under sanitizers found enemies within 70 yalms at 73 of 73 sampled open sites and bosses at 66. Verified visibility, old settings and the saved toggle. Inspected an idle mesh preview before and after lift. Twelve Mac checks, hits, 98 cues, both patches, two PPU syntax checks and real console build passed with existing unused warnings. Signed and verified all 20 staged files, including concurrent guard changes. Packs, map selection and saves unchanged. Docker offline. No full desk run, RPCS3, transfer or console run. Check encounter density and floating height on hardware.

### January 1, 2027, L3 Guard indicator and cost (Codex)

Both HUDs show L3 Guard above the slices. The shield lights gold during guard and the amber strip tracks its 1.5 s cooldown. A red x1 means the orange hand is empty. Each accepted L3 press spends one orange slice, even on a miss. No refund on success. Passive shield blocks are unchanged.

Checked the installed artwork in both desk HUDs. Tested guard timing, cost, refusal and cooldown at 30, 60 and 120 Hz, including controller tests under sanitizers. Twelve Mac checks, hits, packed cues, both desk patches and four PPU syntax checks passed. Built both viewers with existing unused warnings. Included the concurrent wildlife changes in the source snapshot. Signed and verified all 20 staged files. No packs, maps or saves changed. No RPCS3, transfer or console run.

### January 1, 2027, timed guard feedback (Codex)

L3 on the warning now gives a gold flash at contact, a short pulse on both motors and an installed Bronze Hoplon impact. Try a second blow without guarding to compare. The retail sound choice is unconfirmed. Local mixer preview in work/scratch/parry/guard.wav.

Checked isolated effects and mine builds, desk flash preview, eleven Mac checks, hits, three syntax checks and both builds. The newer Actions back build already includes these changes. Verified its sources, signature header and all 20 staged files. Rechecked the buttons with sanitizers at 30, 60 and 120 Hz and mixed all 98 current clips. Guard samples match the install. No RPCS3, transfer or console run. Check rumble and sound balance on hardware.


### January 1, 2027, Actions & Traits back button (Codex)

Circle on the bar returns to the last list row and category after placement. It still cancels a move first. The hint now says Back to list. Tested the extracted editor with the real ActionBar under sanitizers for all three classes and Items, including placement, cancel and exit.

Both builds, four syntax checks, twelve Mac checks, hits and both desk patches passed. Verified all 20 staged files including the signed viewer with the Cedarwood and Johnny changes. No packs or saves changed. No visual, emulator or console run or transfer.

### January 1, 2027, straight to Cedarwood (Codex)

Console play skips the timed views. Both play builds prefer Lower La Noscea. On Support Desk → You are, arrows cycle and ✕ restores Johnny. His skin and eye material has a paler tint in wear(). Check the face and eyes in daylight. No packs changed.

Four PPU syntax checks, both builds, twelve Mac checks, hits and both desk patches passed. Tested extracted startup, selector and tint logic under sanitizers with four map lists and all 21 choices. Signed and verified 20 staged files. Map list and saves untouched. Docker unavailable. No visual check, RPCS3, transfer or console run.

### January 1, 2027, Cedarwood wildlife (Codex)

Both HUDs show levels and aggression. Two each of four new species roam Lower La Noscea. One named boss per visit attacks on sight. Old Stumpfoot stays passive. See battle.md for directions and ranges. Keep fight.chr, effects.pcm and the viewer together. Both menu WAVs and the casting changes are included.

Checked ten sites against the ground and a local desk copy of the walls. Simulated 99 entries under sanitizers including the old pack, six boss and site combinations, blocked sight, height, pursuit and respawns. Inspected both desk target panels and moved the alpha detail below HP to clear Target. Twelve Mac checks, hits, 98 sounds, both patches, two PPU syntax checks and the console build passed with the existing unused warnings at build. The isolated mine rebuild produced the same fight.chr. Signed and compared all 20 staged files. Map list and saves unchanged.

The new textures, indices, vertex data and pose pools add an estimated 11.5 MiB in video memory from pack sizes and Poses::open. Check the memory line on the console. The city map already exceeded the budget and is outside the two selected maps. Docker offline. No full desk play-through, RPCS3, transfer or console run.

### January 1, 2027, menu sounds, action bar and Johnny’s spells (Codex)

Move and Accept use Fred’s WAVs in `work/sounds`. **Keep these two files when rebuilding effects.pcm for Cedarwood.** The combined pack is 8,328,054 bytes. Back and guard match the previous samples. Both HUDs animate the row and the gauges. Johnny now plays his weapon’s own casting motions for borrowed spells.

Inspected five desk frames of each layout. Checked both pairs of clips in all 18 weapon and body sets. Cure and Protect passed 24 simulated casts at 30, 60 and 120 Hz with sanitizers. Isolated mine build passed before the wildlife additions. Combined build passed twelve Mac checks, hits, both patches, all 98 sounds and three PPU syntax checks. Both viewers built with the existing unused warnings. Signed and verified all 20 staged files. Same maps and saves. No RPCS3, transfer or console run.

### January 1, 2027, the Storm Sergeant's outfit for Johnny and K'rhesa (Claude)

K'rhesa wears the Storm Sergeant's Tabard with its plate and white sleeves, vambraces, plate belt and thighboots, and has the bob with the white band. Johnny owns the same five pieces beside his own clothes and chooses in Gear, slot by slot. Inventory lists all of it. His save begins in his old clothes. hero.chr, fight.chr, ui.ui and the viewer belong together. See characters.md for the items and for how two things for a slot work.

On the Mac: the pack tool gives the same bytes as before for everybody but these two, and fight.chr is the same as before. All 4096 mixes show the right meshes. hero.h itself, built for the Mac, dressed him in 2048 mixes, and his first clothes bend as before to the bit. Looked at the mixes of neighbouring slots in a plain drawing, not with the real shaders. Twelve desk checks, hits, both patches and three PPU syntax checks pass without warnings. Both viewers are built, with Codex's guard changes in them and the known unused warnings. All 20 staged files verified, maps and settings unchanged. The ones before are in work/scratch/outfit/before.

In RPCS3: 30 mixes load, 0.6 ms each. The self test now dresses him in Gear with the buttons, last of all, and takes six pictures (`test-clothes-*.ppm`), on the console too. Gear, the list of items, Inventory and both outfits in Central Thanalan look right. Other pictures differ from before only where somebody wears K'rhesa's clothes. Docker is offline, so no quick or look. No transfer or console run.

**The self test ends with FAIL, and did before.** He falls in "Eight Legs Too Many" after 61 seconds, and as a gladiator he has not won after 200. The last commit (3271498) and the same with Codex's guard changes end the same way, to the second. Nobody has looked into it yet.

For the next one: play.h was changed with Fred's yes while Codex had it, only for Gear, Inventory and the setting `clothes`. Inventory rows move closer together from 13 items on. Video memory left for a map, in RPCS3: 98.4 MB, where the version before had 99.9. Limsa needs 102.3, so it did not fit before and is now 3.9 over by that count. Lower La Noscea needs 53.7. README.md, equipment.md and sources.md are Codex's now, so none of this is in them.

### January 1, 2027, guard cue and Old Stumpfoot (Codex)

With Stamina on, press L3 as the shield above an attacker flashes gold. The installed band closes around the Aegis sign at the opening of the 0.32 s guard window. Old Stumpfoot now roams near (635, −8), about 44 yalms east of the Cedarwood start. The straight approach and ten yalms around him passed checks against the packed walls.

Inspected the four-stage desk preview. Timed guards caught both ordinary attacks and the four named moves in a stand-in world at 30, 60 and 120 Hz under sanitizers. All eleven Mac checks, hits, packed cues and three PPU syntax checks passed. Built both viewers with existing unused warnings, signed and verified all 20 staged files. Same maps, packs and saves. No RPCS3, transfer or console run.

### January 1, 2027, enemy windups and recovery (Codex)

With Stamina on, enemies answer sooner and count recovery from the start of the motion. Only a charged heavy before contact, a daze or a kill stops a windup. After interrupting with a heavy, try L3 on the next bite. See battle.md for timings and trials against the dodo and Old Stumpfoot.

Mac checks passed, including all eleven desk programs, packed cues, hits, three PPU syntax checks and sanitizer checks of contact, heavy interruption and daze at 30, 60 and 120 Hz. Charge and item previews matched the previous pictures. Both viewers built with the existing unused warnings. Signed and verified all 20 staged files. No pack or save changes. No RPCS3, console run or transfer.

### January 1, 2027, free attacks, medicines and attacker lock (Codex)

With Stamina on, tap or hold to the first pulse for free. A second pulse spends one orange slice on release. Try three hits, True Thrust, more taps, then Vorpal Thrust. Skills open at levels 1 to 5. See battle.md for costs and simulated times. Use L2 with up or down on the open bar. Plain up and down still mark party members. Set medicines in Actions & Traits. Both spare rows must be empty for an old save to gain the starter row automatically. A successful leve restores stock. With no target, hold R2 or press R3 to lock the nearest beast attacking Johnny.

All eleven Mac checks, hits, packed cues, a scratch save round trip and three PPU syntax checks passed. Checked buttons with sanitizers at 30, 60 and 120 Hz. Inspected both HUDs and the Items list in the desk renderer. The isolated mine rebuild matched the standalone UI pack. Both viewers built with the usual unused warnings. Signed and checked all 20 staged files. Use the new ui.ui with this build. Map choices and saves left alone. No RPCS3, transfer or console run.

### January 1, 2027, quiet camera lock sounds (Codex)

No dedicated pair confirmed in 1.23b. Fred chose the installed Target and Cancel sounds. Hold R2 on a selection or toggle R3. Only entering and leaving the combined lock plays the quiet cues. The viewer uses 42% of the usual gain. Shield rules unchanged. See battle.md for Aegis Boon and Phalanx.

Checked both clips against the install and rendered work/scratch/locksound/lock-unlock.wav with the mixer. Tested taps, holds, losing the target, R3 handoffs and muting at 30, 60 and 120 Hz with sanitizers. Checked both shield skills in a simulated fight. All eleven Mac checks, hits, packed cues and three PPU syntax checks passed. The HUD previews matched the previous ones. Both viewers built with existing unused warnings. Signed and verified all 20 staged files. Same packs, maps and saves. No RPCS3, transfer or console run.

### January 1, 2027, action lights and lock arrows (Codex)

Kept the little skill strips for recast. Both HUDs light the icon for 0.32 s when the last requirement clears in reach. Try True Thrust with one slice and Heavy Thrust with two. Hold R2 on an NPC or enemy to see three arrows close in. Release during a fight and they drift out as the crescents return. An R3 lock keeps them in place.

All eleven Mac checks, hits, packed cues and three PPU syntax checks passed. Tested light and lock changes at 30, 60 and 120 Hz with sanitizers, including missing TP, target changes, shield skills and both locks together. Inspected isolated draws of both bars and five stages of unlocking in work/scratch/readiness. Both viewers built with existing unused warnings. Signed and verified all 20 staged files. Packs, maps and saves unchanged. No whole scene, RPCS3, transfer or console run.

### January 1, 2027, shared weapon slices and refill glow (Codex)

Attack and True Thrust already drew from the same three slices. Spending the second could leave the third almost ready. Each spend now restarts that hand's 1.65 s refill. Try Attack, then True Thrust just before the strip fills. Expect one slice left unless a bonus gives one back. New slices glow softly. Both HUDs name the shared cost in the tips. The alpha ring shows x1 or x2.

Reproduced the quick return before the change and checked it afterwards at 30, 60 and 120 Hz. All eleven Mac checks, hits, packed cues, button checks with sanitizers and three PPU syntax checks passed. Compared 400 fights per case and inspected isolated draws of both HUDs in work/scratch/refill. Both viewers built with existing unused warnings. Signed the console build and verified all 20 staged files. Same packs, maps and saves. No whole scene, RPCS3, transfer or console run.

### January 1, 2027, manual R2 and a flash on spent slices (Codex)

Fred changed the empty hold. R2 no longer searches. With nobody selected it centres once and ignores the rest of the press. With an NPC or enemy selected, hold for 0.15 s to lock while that target lasts. Release frees the camera unless R3 is set. The usual selection range still applies. Try choosing someone while already holding an empty press, then release and hold again.

The spent orange or blue arc adds light in place before drifting out. A refill no longer shifts or cancels the departing piece. No separate glowing arc confirmed. See retail.md.

All eleven Mac checks, hits, packed cues and three PPU syntax checks passed. Tested presses, distant NPCs, target changes and lost targets at 30, 60 and 120 Hz with both stamina settings. Inspected isolated draws for single and double spends, shield and both HUDs in work/scratch/flash. Both viewers built with existing unused warnings. Signed and verified all 20 staged files. Packs, map choices and saves unchanged. No whole scene, RPCS3, transfer or console run.

### January 1, 2027, R2 finds the nearest enemy ahead (Codex)

With a drawn weapon or under attack and nobody selected, R2 searches once at 0.15 s. It takes the nearest live beast within 50 m and 60 degrees either side of Johnny. Walls block the search. Releasing keeps the selection. Taps, R3 and party choices keep their old jobs. Try facing two dodos with the camera turned away, then turn towards a third during the hold. The first choice should stay.

All eleven Mac checks, hits and three PPU syntax checks passed. Tested the button with both stamina settings at 30, 60 and 120 Hz, including a simulated wall, a lost target, party choice, an incoming attack and a miss. Looked at the isolated Locked HUD. Both viewers built with existing unused warnings. Signed and checked all 20 staged files. Packs, maps and saves unchanged. See work/scratch/ahead. No whole scene, RPCS3, transfer or hardware run.

### January 1, 2027, one turn on R2 and yellow enemy light (Codex)

Each hand refills one slice in 1.65 s. R2 takes the direction at the press for a tap. It used to follow Johnny until the spring settled. A hold starts 0.15 s after the first press, locks on a selected live enemy with the weapon drawn and otherwise follows him. R3 still toggles. Try turning as soon as the button goes down, both with and without a target.

Selected beasts pulse yellow, including the nearby dodo and buzzard feathers. Other characters keep their old blue-white light. The exact yellow is an estimate. Compared the first flash, trough and next peak in an isolated draw of a packed dodo in work/scratch/gold. Check the white breast in sunlight on the TV.

All eleven Mac checks, hits, buttons and three PPU syntax checks passed. Tested both hands and taps while turning at 30, 60 and 120 Hz. Simulated 400 fights per class and setting. The glow shader check differed by 0.00049 at most. Both viewers built with existing unused warnings. Signed and verified all 20 staged files. Packs, map choices and saves unchanged. No full scene, RPCS3, transfer or hardware run.

### January 1, 2027, hold R2 in battle (Codex)

Tap R2 to face forward. With a drawn weapon and a living enemy selected, hold for 0.15 s to lock. Release lets go unless R3 is set. Both use the same spring as the free camera. The solver still sets up the destination in 30 steps. The eye takes the short arc to it. Test a quick release, changing beasts and turning near walls.

Spells use the pale edge of TP over indigo, estimated from the alpha at 18 s. The seven UI sounds match the local files. Cursor and cancel are the two matches to the alpha from the earlier comparison. Other alpha assignments remain open. All effects now interpolate to 48 kHz. Compare before.wav and after.wav in work/scratch/spring. Stamina stays at 1.5 s per slice after trials at 1.65 and 1.8. See battle.md.

All eleven Mac checks, hits, buttons, all 81 packed cues and three PPU syntax checks passed. Looked at isolated casts with both stamina settings. Swept camera angles at 30, 60 and 120 Hz with fixed clearances. Both viewers built with existing unused warnings. Signed and verified the 20 staged files with Lower La Noscea and Central Thanalan. No pack changes. Docker was down. No whole scene, RPCS3, transfer or console run.

### January 1, 2027, EXP as wide as TP (Codex)

Alpha HUD has matching brass gauges for TP and EXP. Class, level and EXP sit on the lower edge. The action row and tip moved up 14 points, the log 18. The old TP dividers were plain rectangles. The five new ones reuse the brass seam of the gauge. No confirmed separate divider found. See retail.md. No pack change.

Compared the ends of both rails in seven isolated Mac draws and looked at the full log, tip, long counts, level cap and open and closed bar. See work/scratch/full-exp. All eleven Mac checks, hits, buttons and three PPU syntax checks passed. Both viewers built with the existing unused warnings. Signed the console build and compared the 20 staged files. No whole scene, RPCS3, transfer or console run. Check the bottom of the EXP numbers on the TV.

### January 1, 2027, class and EXP below TP (Codex)

Alpha HUD shows the active class badge, level and EXP under TP with the bar open and closed. The gauge is full at level 50. K'rhesa has no separate EXP. The regular HUD, packs, settings and progression rules are unchanged.

Checked the row in isolated HUD draws on the Mac with three classes, empty, five-digit and capped values. Checked EXP rollover at 11 and 49 and the cap in battle.h. All eleven Mac checks, hits, buttons and three PPU syntax checks passed. Scratch checks in work/scratch/alpha-progress. Built both viewers with the existing unused warnings, signed the console build and compared all 20 staged files. No full desk scene, RPCS3, transfer or console run. Check that the TV shows the class badge and EXP at the bottom and that changing weapons switches progress.

### January 1, 2027, held blows, guard and the Alpha HUD (Codex)

With Stamina on, tap ✕ on Attack or hold until the first or second pulse and release. ○ cancels. L3 catches a blow from the front even with no slices left. Heavy Thrust takes two. Spells, Feint and most buffs leave the hands' gauges alone. See battle.md for costs and timings. The level 12 lancer in the Mac simulation took 8.4 s against 10.3 s before when pressing at once. Try the pace by hand before changing the 1.5 s refill.

Use the matching ui.ui with 159 sprites. The tabs, action ring, window edge, map arrow and gauge fills come from the install. The curved slices are made from the fills. See interface.md and retail.md. Check long names, Cure while the gauge fills, two slices leaving together and a guard into Phalanx on the TV.

All eleven Mac checks and hits passed. The buttons and battle rules ran together in the scratch world, with held attacks at 30, 60 and 120 Hz. Inspected isolated HUD draws with sample values. The scratch mine rebuild gave the same ui.ui as the separate tool. Three PPU syntax checks clean. Both real builds finished with the existing unused warnings. Signed the console viewer, compared all 20 staged files for Lower La Noscea and Central Thanalan and checked the Fly viewer. Scratch checks in work/scratch/hybrid. Docker offline, no full desk render, RPCS3, transfer or console run.

### January 1, 2027, the last slice empties the gauge (Claude)

Fred could go on striking after the last slice was gone, and wants to be stopped there. Two reasons. What was on its way in the gauge stayed, and so the next slice was there before the blow had landed. And a press that was kept took a new slice in the picture in which it came, so that he struck with none to see. Now the last slice empties the gauge, 1.5 s until the next, and a slice taken at once is drawn leaving. A fight of a lancer takes 10.3 s instead of 9.2. See battle.md. No pack changed.

The eleven checks in ps3/desk, with new lines in stamina.cpp, and hits passed, and three PPU syntax checks without warnings. With the real lines of play.h ✕ was pressed at every picture for a minute: 44 blows, never one without a slice, never less than 1.5 s after the last one but for critical hits, and every slice seen to go. The same test fails with the old rule and with the old drawing (work/scratch/claude-slices/pad.py). Measured the fights again. Built both viewers, staged EBOOT.BIN and work/Viewer.elf, the other files unchanged. Docker offline. This build has not run in RPCS3 or on the console.

### January 1, 2027, K'rhesa opens the bar, and no gauges without a target (Claude)

After Fred's second play in RPCS3, which he liked. With the weapon away ✕ on K'rhesa or himself draws and opens the bar, and ✕ on the marked one does so at once. Until now she was talked to like anybody in the street. Talking to her is the first row of the menu. The action, its ring and the stamina gauges are there only while somebody is the target or marked, with either HUD. No pack changed.

He also saw that the last slice comes back quickly. That is the rule and not a fault in the program: what is on its way in the gauge stays. Measured, and the other way too, see battle.md. Not changed, he decides.

The eleven checks in ps3/desk and hits passed, and three PPU syntax checks without warnings (all of them at once: work/scratch/claude-slices/all.sh). With the real lines of play.h every way to her and to himself led to the bar and on to a Cure that healed, with Stamina on and off, people in the street are still talked to, and the gauges went when the last beast fell (pad.py there). Drew the HUD without a target and half faded, and looked. Built both viewers, staged EBOOT.BIN and work/Viewer.elf, the other files unchanged. Docker offline. This build has not run in RPCS3 or on the console.

### January 1, 2027, a closed bar is gone (Claude)

Fred flew the build below in RPCS3 for 24 seconds and could not close the bar. It was the right build. With Alpha HUD the bar stood there always, also with the weapon away, and closing it only let the chosen slot sink back. Now the bar is there only while it is open, with either HUD, and fades in a fifth of a second. TP and the gauges beside the target stay. The buttons are as before. No pack changed.

The eleven checks in ps3/desk and hits passed on the Mac, and three PPU syntax checks without warnings. With the real lines of play.h the bar was seen to come and go with ✕, ○ and R1, with Stamina on and off and with and without K'rhesa (work/scratch/claude-slices/pad.py). Drew it open, half open, closed and with the weapon away in both HUDs and looked. Built both viewers, staged EBOOT.BIN and work/Viewer.elf, the other files unchanged. Docker offline. This build has not run in RPCS3 or on the console.

### January 1, 2027, a slice is an action, and the bar opens and closes (Claude)

Fred could not read the gauges and could not turn to K'rhesa in a fight. The gauge is one strip again. It fills in 1.5 s and becomes a slice beside the ring, and every action takes one slice off. What stays behind makes the action stronger. The steps that only came with a full gauge are gone. With the weapon drawn the bar is open or closed now: closed, ← and → go through the beasts, open, along the bar. ↑ and ↓ mark the party either way, so changing the beast in a fight is ○, → and ✕. After a Cure he is back at his beast, with the camera lock. Two faults went with it: an attack with K'rhesa as the target took whatever beast stood in front, and she was lost as the target after 1.5 s out of sight. See battle.md. With Alpha HUD the party is shown where the enemy is. The orange circle, the Talk sign and bare strips stay out, Fred said so again. No pack changed.

All eleven checks in ps3/desk that run without packs passed on the Mac, and hits with work/ui.ui. The buttons were tried with the real lines of play.h and the whole of battle.h round a stand-in world, with Stamina on and off (work/scratch/claude-slices/pad.py), and 400 fights for each way of playing (fights.cpp there): as long as before, and waiting for three slices is no longer a loss. Drew the gauges, the party as target and both HUDs with sample values and looked (render.py there). Three PPU syntax checks without warnings. Built both viewers, with the known unused warnings only. Staged EBOOT.BIN, the other files unchanged, and work/Viewer.elf. Docker offline, so no whole desk picture. No RPCS3, transfer or console run. Check first: whether ○, → and ✕ is quick enough for the next beast with several about, and a Cure on K'rhesa behind the camera. Next is the look: thinner labels, calmer HP, slices closer together, the lip of the ring, the tabs of the log.

### January 1, 2027, stamina in thirds, and Cure asks again (Claude)

The gauge holds three actions now and one comes back every 1.5 s. The next action may begin soon after the last has landed instead of at the end of its motion, a press up to 0.6 s too early is kept, and a hit taken no longer costs him his turn. A critical hit gives a step, a felled beast the whole gauge. Plain blows do two thirds. All of that with Stamina on only. See battle.md for the numbers. The crescents and darts of 1.23b are back round the target with Alpha HUD. Cure asks for whom, and until that is settled no arrow touches the bar. With the weapon away ← and → always go through the people again, also on the alpha's screen. The bar no longer fades while he strikes. No pack changed.

All eleven checks in ps3/desk that run without packs passed on the Mac, and hits with the ui.ui of before. The buttons were tried with the real lines of play.h and the whole of battle.h round a stand-in world (work/scratch/claude-beat/pad.py), and 400 fights for each way of playing (fights.cpp there). Drew the gauges and the crescents with sample values and looked. Built both viewers, with the known unused warnings only. Staged EBOOT.BIN, the other files unchanged, and work/Viewer.elf. Docker offline. No RPCS3, transfer or console run. Check first: how one motion goes over into the next with quick presses, whether fights are too short now, above all as a gladiator, and Cure on K'rhesa in the middle of a fight.

### January 1, 2027, how the alpha's bar feels (Claude)

After Fred's first play. Alpha HUD has no circle round the target and no Talk sign any more. An action uses up one step of the effect gauge instead of all three, and the action gauge takes 3.2 s instead of 4.25. Both differ from the recording on purpose, see battle.md. With the weapon drawn ← and → always go along the bar, ↑ and ↓ through the beasts, and ✕ acts at once. The modes Bar and Enemy and the second question "Choose enemy" are gone from targeting.h and play.h. When a target falls the nearest beast already after him comes next. The controls hold for both HUDs and with Stamina off. One sprite less, so the new ui.ui belongs to the new viewer. The stamina gauges beside the target have the cast bar's frame, which the pictures do not.

Stamina, actions, targeting, feedback, gear, leve, travel and hits passed on the Mac. Also the real lines of the buttons and of engaging and manual blows round a stand-in for the world (work/scratch/claude-feel/pad.py). Drew alpha.h with sample values and looked. Built both viewers, with the known unused warnings only. Staged EBOOT.BIN and ui.ui, the other files unchanged, and work/Viewer.elf. Docker offline. No RPCS3, transfer or console run. Check first: whether 3.2 s and one step an action feel right, whether fights became too easy, and the next beast after a kill with several about.

### January 1, 2027, the alpha's screen and stamina again (Claude)

Start → Configuration, Alpha HUD and Stamina both on. The HUD uses the alpha's plates, signs and gauge frame from the install, see interface.md for what had to be drawn. Stamina follows the alpha now and no longer the beta: a full gauge for every action, three steps of the effect gauge. See battle.md for what was measured and what is ours. Needs the new ui.ui, which takes 512 KB more video memory. On branch alpha-hud-fidelity, not committed, together with Codex's uncommitted work.

Stamina, actions, targeting, feedback, gear, leve, travel and hits passed on the Mac. Drew alpha.h at the desk with sample values and compared it with the three pictures (work/scratch/claude-alpha/render.py and side.py). Built both viewers, with the two known unused warnings. Staged EBOOT.BIN and ui.ui, the other 18 files unchanged. battle.h itself was only compiled, its use of the gauges was not tested. Docker offline. No RPCS3, transfer or console run. Check first: video memory in Limsa, the circle on large and small beasts, the fading with quick strikes, and whether a fight is still fair with one action every 4.25 s.

### January 1, 2027, optional stamina and Fly (Codex)

Start → Configuration → Stamina. Independent of Alpha HUD. Confirm an enemy, then ✕ for each normal strike. See battle.md for sources and estimates. Both builds include the earlier Alpha HUD pack changes. No pack change for stamina itself.

Stamina passed at 30, 60 and 120 Hz. Also checked Actions, targeting, feedback, gear, leves, travel, isolated button presses, saved switches and a sample HUD layer. Checked Fly shell syntax and compared its new work/Viewer.elf. Signed the console build and compared all 20 staged files. Existing unused skipped, waitRsx and toLocal warnings. No full desk render, RPCS3, transfer or console run. Check manual strikes after drawing, blue with a shield, and turning Stamina off to resume auto-attack.

### January 1, 2027, optional Alpha HUD (Codex)

Start → Configuration → Alpha HUD, off by default. See interface.md for the layout and live timers. No stamina rules added. Nine installed sprites bring ui.ui to 122. Use it together with the new viewer. The scratch mine build and separate interface build produced identical UI packs. Earlier sprite names and the effect schedule are unchanged.

Mac checks passed for Actions, targeting, feedback, leves, gear, travel and hits. Checked the switch, reset and settings round trip in isolation. Inspected the isolated HUD layer with sample combat values. Built and signed the console viewer with the existing unused waitRsx and toLocal warnings. Compared all 20 staged files for Lower La Noscea and Central Thanalan. Docker offline. No full desk render, RPCS3, transfer or console run. Check the bottom edge on the TV, the party beside the target and a skill on cooldown.

### January 1, 2027, action gauge preview (Codex)

See retail.md for the surviving widget name and measurements. Open work/scratch/alpha-icons/gauges.html locally. Offline Chrome checked the captured reset view, Space comparison and all twelve strips at empty, 35 percent and full. This uses screenshot pixels. No verified stamina texture or rules. No viewer change, pack, build or console test.

### January 1, 2027, early HUD icons (Codex)

Matched both leve cards and six small icons against the install. See retail.md for IDs and uncertain matches. Compared decoded sheets and checked all 14 embedded images in work/scratch/alpha-icons/index.html. No viewer or pack changes. No build or console test. Stamina remains open.

### January 1, 2027, party cursor and locked camera (Codex)

Traced the party display states and TPS lock in the local executable. Party browsing and Cure move the marker independently of the main lock. The camera tracks two points and allows orbit input. See retail.md for the remaining assumptions. Mac targeting and camera checks passed at 30 and 60 Hz, plus travel, Actions, Gear, leve and isolated pad checks. Signed the console build with the existing unused waitRsx and toLocal warnings. Compared all 20 staged files. No packs changed. Docker offline. No desk render, RPCS3, transfer or console run. Check party cancel while locked, full orbit, close zoom and walls.

### January 1, 2027, self and field targeting (Codex)

Traced confirm, directional search, lock and clear in the installed Windows executable. See retail.md for addresses and remaining assumptions. Self has its own cursor, name and HP. Try ↑ with no Cure, R3 on yourself and an enemy, then ○ in the field. Mac targeting, Actions, Gear, leve, isolated pad and target search checks passed. Signed the real console build with existing unused waitRsx and toLocal warnings. Compared all 20 staged files including both selected maps. No pack changes. Docker offline. No desk render, emulator, transfer or console run.

### January 1, 2027, Armoury and equipment inventory (Codex)

Actions now has a class list, mandatory learned actions, additional actions and level 8 and 12 traits. See battle.md for local formulas. Inventory and Gear use the same packed equipment. The shield can come off. Six item icons require the new ui.ui. Kept old settings keys and repaired bars on load. During documentation I overwrote equipment.md, retail.md and sources.md and restored their prior changes from Git and the earlier edit records.

Mac checks passed for Actions, Gear, targeting, travel and leves. Isolated menu checks covered save and reload, cancel, moving actions and changing class with and without the shield. Inspected the four menu layers separately. Built the mine in scratch and compared ui.ui. Built and signed the console viewer with existing unused waitRsx and toLocal warnings. Verified all 20 files staged for Lower La Noscea and Central Thanalan. Docker offline. No full desk picture, RPCS3, transfer or console run. Try Cure and Fast Blade on a lancer, confirm the target and check the shield after returning to gladiator.

### January 1, 2027, field and action targets (Codex)

Separated the field cursor, bar, temporary action target and auto-attack. Added party cycling and R3 lock. See retail.md for assumptions. Mac targeting, Actions, Gear, leve and isolated pad checks passed. Signed the real console build with the existing unused waitRsx and toLocal warnings. Compared all 19 staged files for Lower La Noscea and Central Thanalan. No pack change. Docker offline, no picture, RPCS3, transfer or console run. Check R3 movement, Circle out of the bar, and a second enemy or borrowed Cure while engaged.

### January 1, 2027, manual Cure selection (Codex)

On Cure, ↑ chooses self and ↓ chooses K'rhesa. Circle clears the choice first. Other actions keep enemy cycling. Mac Actions tests and isolated pad and recipient checks passed. Signed the console build and compared EBOOT and 18 unchanged packs for Lower La Noscea and Central Thanalan. No desk picture, emulator, transfer or console run. Check the party label and borrowed Cure while engaged.

### January 1, 2027, standard console build (Codex)

Confirmed the shared source retains the isolated Gear layout, comparisons and navigation alongside Actions. Rebuilt Viewer.elf and signed the matching EBOOT in work/console. Verified 19 staged files, including both selected maps. Gear, navigation and Actions checks passed on the Mac. Existing unused waitRsx and toLocal warnings. No emulator, transfer or console run. Use the regular Send command for both menus.

### January 1, 2027, Actions & Traits (Codex)

Added three saved rows per class and four shareable actions. Passive traits remain pending. Mac bar tests and a settings round trip passed. The combined Gear and Actions console build signed with two existing unused function warnings. Compared staged EBOOT, ui.ui, fight.chr, hero.chr and effects.pcm. No pack changes. Docker unavailable. No desk picture, RPCS3 or console run. Check Cure on row two with a spear, then switch classes and back. The separate Gear build remains untouched.

### January 1, 2027, separate Gear layout build (Codex)

Adapted the supplied layout with a field view and a separate camera fallback. Fred asked for Gear alone while Actions was in progress. Built in work/scratch/gear-only with the pre-Actions battle.h. Verified signed EBOOT and 19 matching files in work/gear-console/pkg/USRDIR. The regular Send command rebuilds from the shared tree. Do not use it to select this snapshot. Isolated navigation, bounds and gear stats checks passed. Existing unused function warnings. Docker offline. No desk picture, RPCS3 or console run. Check the slot spacing and camera near walls.

### January 1, 2027, clothing candidates (Codex)

Matched six model and texture choices against the local catalog by slot and category. See equipment.md for 22 candidates. Checked 20 installed icon headers including the weapons and shield. No artwork copied or viewer changes this pass. No build or run. The four ambiguous slots need item evidence beyond dye and appearance.


### January 1, 2027, Gear comparisons (Codex)

Added catalog details for three weapons and the shield, plus Defense comparisons for six clothing slots. Verified four installed icon headers. Slot symbols remain. See retail.md. The Mac gear check passed. Built and signed the console viewer with the existing two unused function warnings. Compared staged EBOOT, ui.ui, fight.chr and hero.chr. No desk picture, RPCS3 or console run. Check the picker against the opposite panel and cancel before confirming.


### January 1, 2027, central Gear preview (Codex)

Added a rotating view of the equipped hero between two columns of slots. Checked the isolated navigation code for all eight places and the camera maths for five heights with both lenses. Console build and signing passed with unused waitRsx and toLocal warnings. Compared staged EBOOT, hero.chr, fight.chr and ui.ui. Docker offline. No desk picture, RPCS3 or console run. Check framing, lighting, the shield, changing clothes and the view on leaving Gear.


### January 1, 2027, Gear and action details (Codex)

Gear now has an item list. Actions has a separate detail window. See retail.md for the installed widget sizes and client reference. No measured layout, inventory, character preview or passive traits. Built the console ELF, signed and compared the staged EBOOT and checked ui.ui, hero.chr and fight.chr against work. Existing unused waitRsx and toLocal warnings. Docker offline. No desk picture, RPCS3 or console run. Check cancel, class changes, the paired shield and long descriptions.


### December 31, 2026, iris and eye whites (Codex)

Packed the original iris green channel, softened the extra reflection and took skin dye off the whites. See characters.md for the measurements and remaining differences. Compared Johnny and a Hyur with the old and new compressed pictures on the Mac. Inspected Johnny from three angles. All 21 bodies kept the same geometry, joints and motions. hero.chr grew by 11,392 bytes. Rebuilt and verified the console ELF, EBOOT.BIN and hero.chr locally. Map selection unchanged.

Compiled portrait shaders differed by at most 0.00174 in the maths check, including a centred glint. The simulator warned about an invalid cast reading registers. The build warned about unused waitRsx and toLocal. Docker offline. No RPCS3 or console run. Check eye whites and reflections in shade and sun and as the camera pulls back.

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

**Wrong in that build:** Limsa Lominsa does not open, `limsa.zone does not fit into video memory`. See “Limsa fits” below. The revised map now takes 102.5 of 105.6 MB in RPCS3. It opened on the console on December 30 (log of 18:33): 26.3 and 23.7 ms a picture.

**Known gaps**

- Limsa's airship deck needs its lift. Aetherytes are not drawn. Limsa and La Noscea are not in the browser page (`mac/maps` has three maps).
- Johnny's collar and skirt are not quite as in the recording. See [characters](characters.md).
- Dodos: whether they are too easy or too hard is for Fred to say.
- Creases: whether they look right on the console is for Fred to say.

## What could be next

Fred decides. The size says how much of the program one has to know for it.

| Task | Size | Fits |
| --- | --- | --- |
| Check the skill bar on PS3. The log of 18:33 has at most 1.32 ms for the interface. The combined bar draws the empty places again | small, `ui.h` | Fred and Codex |
| Limsa and La Noscea in the browser page. `maps.py` makes a `.js` for a map that has none | small, `tools/maps.py`, `mac/` | Codex |
| Sound: drawing the spear and surface choices, then town and sea ambience | middle, tools/sound.py and ps3/sound.h | either |
| More guildleves, chosen from a list, and the game's own light and jingles for beginning and end | middle, `leve.h`, `battle.h` | either |
| Feet that stand on steps and slopes (`asi_fix_ik` in the skeletons) | middle, `hero.h` | either |
| Bending bodies on the SPUs: 3 to 5 ms of the main processor back | large, `hero.h` | later |
| Rain and sandstorm, dyes, lifts and doors | middle each | either |
| Inventory, items as reward, and a second set of gear | large | after the first leve has been played |

A good way to share: one makes the pack and its page in `docs/`, the other makes the PS3 use it. The page is the contract between both.

## Entries

### December 31, 2026, terrain to 90 m and Central Thanalan (Codex)

Fred reports smooth 30 fps at 60 m. The local console log predates that build. Try a fade from 52.5 to 90 m on layered surfaces. The cap stays as set. Lower La Noscea opens first, then Start → Teleport → Central Thanalan. Rebuilt the six Thanalan files with a fixed [starting floor](collision.md). The view faces +z. The visibility check over 100 eyes missed 0.28 placements per eye on average, at most 15 points for the largest omission. Watch for scenery popping in.

Three PPU syntax checks, travel at 30, 60 and 120 Hz and compiled shader checks passed. Maximum shader error 0.00270. Signed the console build with the same two unused function warnings. Checked both maps' headers, floors and wall indices, then compared the staged ELF, EBOOT.BIN and 19 data files. Docker offline. No picture, RPCS3 run or transfer. Check frame rate in both fields and walking from the Thanalan start.

### December 31, 2026, distance blur at the skyline (Codex)

The sky now gets full distance weight so the wide blur crosses the ridge. Kept 0.45 and the default off. Updated the desk and shader check. [Skyline check](shadows.md#out-of-focus) gives the measurements. With simulated recording softness the 195 m edge went from 2.66 to 3.36 pixels against 2.1–3.4 on the recording. Check stars and a person against the sky next.

Built and signed the real viewer with the current terrain changes. Verified the dome binary in the ELF, staged EBOOT.BIN and compared Lower La Noscea and shared packs byte for byte. Both compiled shader suites passed. The synthetic test is in ignored work/scratch/dof-review/edge.py. Docker unavailable. No full desk picture, RPCS3, transfer or console run.

### December 31, 2026, longer fade on cliffs (Codex)

Layered ground keeps full bumps to 35 m and fades to 60 m. Other surfaces keep 17.5 to 30 m. See [materials](formats.md#materials-pram). The local Lower La Noscea textures and materials matched the staged zone. No pack changes needed.

All three PPU syntax checks passed. The compiled shader check passed both ranges, with maximum error 0.00270 overall. Linked and signed the console build with the two existing unused function warnings for waitRsx and toLocal. Verified the staged ELF, EBOOT.BIN and 13 data files. Lower La Noscea remains selected.

Docker was offline. No viewer picture, RPCS3 run or transfer. Check the cliffs while backing away in daylight and compare the same two console views with and without bumps and shine.

### December 31, 2026, conjurer effects and companion Cure (Codex)

The five actions now have 22 layers from the local install. Cure picks the lower HP percentage within 20 yalms, shows the name above the icon and keeps that choice until release. See [battle](battle.md#conjurer) for the limits of the projections. AGENTS.md now asks for a staged console build after viewer changes. Fred still starts every transfer.

Rebuilt the mine and restored Lower La Noscea as the only selected map. Inspected isolated effect previews. The hits check read 60 layers, 2634 samples and four sprays. Equipment, sound and a scratch Cure check passed, including loss of the recipient during casting. All three syntax checks passed with the PS3 compiler. Linked and signed the real console build using the local GMP path from setup.sh. Two unused function warnings in local.h and rsxutil.h. Verified the ELF, EBOOT.BIN and 13 data files in the local console staging area. No transfer.

Docker was unavailable. No viewer picture, RPCS3 or console run. Try Cure with K'rhesa hurt, then with the player hurt. Check that the light follows the name shown at the start of the cast. Check Limsa memory when that map is next packed.

### December 31, 2026, conjurer (Codex)

Gear → Main Hand now offers the Weathered Cane after the gladius. Level 10, separate progress, four spells and Cleric Stance. See [equipment](equipment.md) for timing and what remains. The self test now asks the conjurer to win and use all five actions.

Rebuilt the mine and the fight, interface and effects packs. Restored the existing Lower La Noscea map selection. Checked the nine sets of staff clips and handoffs, all 81 sounds, the equipment check and a scratch save and reload for all three classes. The PS3 compiler passed all three syntax checks and linked a self-test ELF with unused function warnings for waitRsx and toLocal.

Docker did not answer. No desk play-through or picture, RPCS3 or console run. Next check the grip and spell timing with CLASS=2, especially Aero on c002, c004 and c008. Check Limsa memory with the larger packs.

### December 31, 2026, gladiator, and the dots of a leve (Claude)

**What was wrong.** The two-item header was only a loader. `fight.chr` had no sword or shield in it, every weapon used the motions of the spear, and nothing used the joint of the shield. The dots were an icon of ours with a pulsing rim.

**What is new.** `fight.chr` has two sets: spear, and Bronze Gladius with Bronze Hoplon and the motions of `swd_sld`. The weapon in the main hand makes the class (`ps3/armoury.h`), each with its own level. Blocking, five skills, icons and sounds of the gladiator. Leve targets as in the recording. [equipment.md](equipment.md) is now the guide for another class, and `AGENTS.md` says that assets come out of the install. **Nobody has followed the guide yet**, so correct it where it is wrong.

**Found on the way.** As a gladiator in the body of K'rhesa the viewer crashed: one body cannot know two weapons. She takes her other look then. `docker.sh look` did not compile since `ally.lance` was renamed. It does again, and has `CLASS`.

**Checked.** No warnings in all three builds. Self test and play-through of Lower La Noscea, 0 things wrong, the lancer's fights to the same second as before. The gladiator won with 6 blocks and used all five skills. Pictures at the desk: put away, drawn, a blow and a block on a Lalafell, a Roegadyn, both maps, Gear and Actions. An old `fight.chr` still runs. Console build compiled and signed, not sent. Native equipment, cue and hit checks passed. **Not run in RPCS3 or on the console, and nobody has listened to the sounds.** Limsa was not opened: this needs 0.7 MB more video memory, of the 3.8 it had left.

**Known.** In the self test he falls in "Death from Above", before this change as well. The skills of the gladiator have no light of their own. Viewer, `fight.chr`, `ui.ui` and `effects.pcm` belong together, so make and send all of them.

### December 31, 2026, one or two held items (Codex)

Added the optional EQP1 header to the viewer and a writer for prepared packs. Both fighters use the same set with separate poses. The old pack keeps model 3 and the old timing. Blur now has room for both items. See [equipment](equipment.md) for inputs and limits. No new models, class, guard rules or effects bank. The live packs were left alone.

All three PS3 syntax checks passed. The signed console preflight EBOOT is 715984 bytes. Two unused helper warnings remain. The 80 shader comparisons differed by at most 0.00270. Native equipment, acts, cues, notice and leve checks passed. Read the original Lancer header and a synthetic pair, checked missing models, invalid mounts and overwrite refusal. No two-item geometry test, Docker play-through, RPCS3, console run or transfer. Try Gear, drawing, three blows, stowing and blur on both fighters first.

### December 31, 2026, Lower La Noscea console build (Codex)

Removed the two invented classes, their skills and scaled weapons. Gear shows Bone Harpoon. Lancer still reads level and exp. The voice swap, timing and hunt changes remain. The installed executable matches the XIV on Anything index at 77f6df6.

Built the console ELF and signed a 713088-byte EBOOT in work/console/preflight. Two unused helper warnings. Ran 80 shader comparisons, largest difference 0.00270. Native notice, leve and cue tests passed. Checked the send script syntax and the local map files. Only Lower La Noscea is listed. No RPCS3, transfer or hardware test. Fred’s send command builds again.

### December 31, 2026, weapons and hunt targets (Codex)

Left and right on Gear → Main Hand change class. Two new classes use the same spear rig. Check the back hand, attack timing and separate experience on reload. Johnny and K’rhesa traded voice banks. Removed swing sounds on draw and stow and corrected the second companion swing frame. Clip identities still need listening checks. Marked beasts show the existing leve sign and notice him within 7 m with a clear view. These are local rules.

PS3 compiler syntax passed for all three builds and main.cpp compiled to a console object. Native armoury, leve and cue checks passed with the local effects pack for cues. A scratch test checked both voice migrations and three saved class records. Docker was unavailable. No play-through, picture, RPCS3 or console check.

### December 31, 2026, combat feedback (Codex)

Fred confirmed the earlier first-hit fix. Added controller vibration, red target dots and warnings, Backflip, Tail Chase, Corrosive Spit and Wing Cutter. K'rhesa has footsteps, voice and attack sounds. Added cues for weapon handling, refused skills, rising, retry and rewards. No custom enemy moves. The animation assignments and combat numbers need comparison.

Mac checks passed for feedback, acts, hits, guildleves, older settings, old and new sound packs, 57 hunt motion clips and both desk patches. Three PPU syntax checks passed. Signed the console build with two existing unused function warnings and checked the package size. The transfer should update fight.chr, effects.pcm and EBOOT.BIN. Docker was unavailable. No render, RPCS3, transfer or hardware test. Check motor strength and stopping, markers on the rim, the two-party hit on Tail Chase and the volume of footsteps.

### December 31, 2026, first hit on a sea puk (Codex)

Fred reported a hard freeze on the first hit. The packed sea puk and yarzon lack both foot roles. A Mac harness extracted the stance and sampling code and used the packed roles with synthetic samples. UBSan caught division by zero before the fix. Returning empty soles when no samples exist passed 120 transitions under ASan and UBSan. Leve, hits, cues and three PPU syntax checks passed. Rebuilt and signed the console viewer with two existing unused function warnings. Package size checked. No console log here, no RPCS3 or console retest. Fred can send the new executable with the same packs. Check the first hit and return to calm on both beasts.

### December 31, 2026, sea puks, yarzons and buzzards (Codex)

Appended three level 10 hunts after the four dodo plates. New beasts appear during their hunt only. Rebuild fight.chr and effects.pcm together. The Mac has a Lower La Noscea pack, effects only and Viewer.elf. Rules for all seven, 61 sound clips, 52 new motion clips and three PS3 syntax configurations checked. Viewer linked with unused code warnings. Extra video memory estimated at 2.21 MiB. Docker unavailable, no play-through, pictures, RPCS3 or PS3. Check the seven offers, wing edges, buzzard landing, sounds, hit timing and Limsa memory next.

### December 31, 2026, three more Cedarwood guildleves (Codex)

Appended Seed Money, A Toll in Fish and Against the Grain after Eggs for Cedarwood. All start at level 10. The Mac rules check passed all four. Docker did not answer for syntax and there were no map packs. No viewer, RPCS3 or console run. Check the four offers, marked birds and bonus times in Lower La Noscea next.

### December 31, 2026, room for more guildleves (Claude)

Everything about a leve is one row in `Leve::plate`. Idrielle shows a list first. Beasts of a leve are marked one by one, no longer by their kind. The saved `leve` is the row counted from 1, so what was saved before still means the first one. [The guide](making-guildleves.md) is shorter by the steps that are done now.

Found on the way: K'rhesa on a ledge above a fight never came down, and the dodo that was after her ran on the spot. She now turns up beside him after 2.5 seconds.

Checked with the one leve, and with a second one put in for the test and taken out again: rules, 12 fights on the Mac, menus and windows drawn and looked at, three PS3 builds, signing, the play-through of Limsa and Lower La Noscea at the desk. The first leve plays as before. **Not run in RPCS3 or on the console.** Leves on other maps than Lower La Noscea have not been tried.

### December 31, 2026, a guide for making guildleves (Claude)

[making-guildleves.md](making-guildleves.md), for agents: an order to fill in, what stands where, places, numbers, checks. No code changed. **Nobody has followed it yet**, so correct the page where it is wrong.

### December 31, 2026, circle on the map, L1, L2 and R2 (Claude)

Fred on the first guildleve: "leves are feeling good so far". His wishes: a yellow circle on the maps where the dodos are, L1 to run on, R2 to center softly, L2 held to zoom. See [interface](interface.md) and [motion](motion.md).

Checked: three PS3 builds, signing, `travel.cpp`, the play-through of Limsa and Lower La Noscea at the desk with the new buttons, 0 things wrong. Both maps drawn and looked at. How the spring and the zoom feel is for Fred to say. **Not run in RPCS3 or on the console.**

### December 31, 2026, a repository to share (Claude)

Fred shares the code on GitHub. New: `docs/getting-started.md`, `CLAUDE.md` (points to `AGENTS.md`), and "On another machine" in `AGENTS.md`. `ps3/setup.sh` sets the library path of Fred's toolchain only where it exists. Agents push only when he asks. All files and the history were searched for game data, addresses and passwords. No licence has been chosen yet.

### December 31, 2026, the first guildleve, gear, motion of bodies (Claude)

After Fred's console run ("everything worked great").

- **Guildleve** "Eggs for Cedarwood" with a companion, K'rhesa Volh. New: `ps3/leve.h`, `ps3/desk/leve.cpp`, pages Journal, Party, Difficulty and Reward in `play.h`. See [battle](battle.md) and [interface](interface.md).
- **Gear** in the main menu. Johnny's clothes and everybody's spear come off. Kept in `settings.txt`, as are gil, the plate and the party.
- **Johnny's hair** through his face: the cap was the cause. See [characters](characters.md).
- **Motion blur** follows bodies and spears as well, not only the camera. New: `ps3/smear.h`. See [shadows](shadows.md).

Rebuilt `work/hero.chr` and `work/ui.ui`; an older program refuses the new `ui.ui`, so both have to go over together. The sheet takes 0.5 MB more video memory and `hero.chr` 1.2, the blur 0.13. The desk says 104.6 MB are left for a map, and Limsa needs 102.5.

Checked on the Mac: three PS3 builds, signing, all shaders against their maths (at most 0.0027 off), hits, acts, travel, cues, contacts, leve, both desk patches. The rules and every page ran natively with the real packs turned to little-endian, also with the checks for memory errors: leves won and lost, both falling, settings kept and read, 19 pictures of the interface looked at.

At the desk, in Docker: the self test and a play-through of all five maps, 0 things wrong, the guildleve won after 110 s with 6 of 6. Drawn and looked at: the beginning of the leve, a run, a fight, Johnny dressed, without cap and with nothing on, Limsa. **Not run in RPCS3 or on the console.** The desk found two things: the self test put beasts back without filling the crowd anew, so there was no room for a second leve, and the buttons of the play-through got stuck in Idrielle's question. Both mended, and the desk now stops when its buttons are used up. A body's own blur is held at 23 points, so that six looks do not show as six spears.

Docker for the desk runs in a Colima machine of its own, so that the Bahamut server's stays off: `colima start -p ffxivdesk --activate=false --mount "$PWD:w"`, then `DOCKER_HOST=unix://$HOME/.colima/ffxivdesk/docker.sock bash ps3/desk/docker.sh quick`.

Look first at: the blur around arms and legs (rims, tears), whether Limsa opens, and the time of a fight step with ten beasts and K'rhesa.

### December 31, 2026, Johnny, the spear, hair, 30 or 60 (Claude)

After Fred's console run ("it ran great"). Its numbers are in [retail](retail.md).

- **Spear.** It hangs on `n_buki_l`, as the game's motions have it. Both hands are on the shaft without any correction. `steady()` is gone. New size and the Bone Harpoon. See [battle](battle.md).
- **Johnny Carbuncle** takes the place of the Lalafell at 3. `tools/chara.py` can now give one person belts, colourings, dyes, hair, eyes, and leave parts out. See [characters](characters.md).
- **Hair through skin.** Two causes: all beards, painted noses and scars were drawn at once, and from 6 m on the scalp came through the simpler hair. Both put right in `tools/chara.py`. Hair under hats is left out.
- **Max frame rate**, 60 or 30, in Configuration. **Blur in the distance** is off unless chosen, and switched off once in older settings.

Rebuilt `work/hero.chr` and `work/fight.chr`. The ones before are in `work/scratch/before-johnny`. Pictures take 0.5 MB more video memory; Limsa had 3.1 to spare.

Checked on the Mac: three PS3 builds, console signing, all shaders against their maths, hits, acts, cues, travel, contacts and both desk patches. Hands, spear, Johnny and all 21 heads at three distances were drawn by a small program of our own, not by the viewer. **Not run in RPCS3 or on the console**, and the desk's drawing was not run (Docker is off). Look first at the 30 setting: its gate in front of the flip has never run on a chip.

### December 31, 2026, blur in the distance (Claude)

Compared with the recording, ours was too sharp far away. `lens.fcg` and `move.fcg` now mix as the client's shader does, at most 0.45 instead of 0.18, from 25 to 195 m. The sky counts as 0.5 instead of 0.15. The numbers and how they were measured are in [shadows](shadows.md).

Checked on the Mac: three PS3 builds, all shaders against their maths (lens 0.0013 off, move 0.0027), both desk patches. Not drawn by the viewer yet, neither in RPCS3 nor on the console. The desk's drawing was changed to match but not run. `lens.fcg` has no more looks than before. See whether stars are still there at night.

Ready for the console, but not sent. This folder lacked `work/ps3-address.txt` and `work/console/sent.txt`, so both were copied from `~/Games/ffxiv-ps3`. The console build and its signing were tried here. About 71 MB of packs differ from what was last sent. Send from this folder only: the other one would put the older version back. The packs sent last had no `effects.pcm` and no music, so this is the first time sound runs on the console. A run in RPCS3 at 08:26 loaded all 35 effect layers and ended cleanly at 60 pictures a second. How it looked is for Fred to say. The PS3 changes between two addresses, so `work/ps3-address.txt` may hold several, one to a line. `ps3/setup.sh` tries each and puts the one that answers first. Tried with stand-ins, not with the console.

### December 31, 2026, the game's own hits (Claude)

Our sparks, the trail behind the spear and the flash borrowed from True Thrust are gone. Hits, critical hits, killing blows and evading now play the scenes of data/15/D9/00/00.DAT, and which ones go together was read in the client. New: `ps3/hits.h` and `ps3/desk/hits.cpp`. `ui.ui` is VFX2 now with 66 sprites and was made anew: viewer and pack go together. The sheet had room, so no video memory was added. See [battle](battle.md) and [retail](retail.md).

Checked on the Mac: the three PS3 builds (known warnings only), the hits check, acts, travel, the 49 sounds, both desk patches. Drew a plain hit over a frame of the recording and compared eight moments with it. Critical hits were drawn too, but there is nothing to compare them with. Not checked: not in RPCS3, not on the console, not in Docker. A hit is at most 103 squares, but the large glow covers much of the screen up close. Look at the pictures a second while several are hit.


### December 30, 2026, two versions into one, and an audit (Claude)

Branch `combined` joins the Codex worktree ea42 and `12-30Clean`. Where both had their own answer, the one closer to the recording or the game's files stayed: icons and their order, the grip through every spear motion, skill schedules, directional hurt motions, footwork and camera limits. Feint uses the thrust motion its schedule names. Fred walks up to enemies himself: the automatic approach and its detours are gone, and a skill from too far away only says so.

There is one sound system. `cues.h` names and mixes 49 effects, `sound.h` has the thread and the music. The four synthesized tones are gone. effects.pcm is now SFX3 and ui.ui no longer carries sounds. `ui.ui`, `fight.chr` and `effects.pcm` were made anew, the ones before lie in `work/scratch/before-combined`. Viewer and packs go together.

Checked on the Mac: the PS3 compiler builds the player's, test and both console versions, with only the known unused warnings. Shader maths at most 0.0032 off. Motion contacts, acts, travel and the 49 sounds pass. Both desk patches apply. Not checked: nothing was drawn or heard. Docker was off and RPCS3 was not opened. Memory with the music thread and the longer portrait shaders on a console are open.

Next: see the audit at the end of [retail](retail.md).


### Visual changes from the main workspace

Merged the terrain coordinates, parchment, scenery filtering, camera framing, combat interface, feather detail, lighting and softened creases. Kept the local orbit controls, damage feedback, icon order and audio. NPCs and enemies share the turning crescents from the recording. The existing zones and maps matched. The installed fight pack already has 680 feather triangles in all four levels. Kept its local motion revisions. Rebuilt ui.ui with the existing sound bank.

Both viewer programs built with existing unused code warnings. Three PPU syntax checks, shader maths and all 13 configuration rows passed in a temporary copy. No emulator or hardware check of this merge. Compare NPC selection with a dodo, check the parchment and listen for cues when changing scenery quality.

### December 31, 2026 — Codex, target swirl and sound choices

Three tapered trails close into the targeting darts. Support Desk previews and saves voice and close choices. Footsteps follow foot contact and speed. Close and skill effects are synthesized pending isolated references. Both PS3 builds compiled with unused code warnings. Desk audio, cadence at 30/60/120 fps, settings round trip, play/look patch generation and an isolated three-frame arc preview checked. No RPCS3 or console run. Check close sound and target tracking in motion next.

### December 31, 2026 — Codex, local effects

Rebuilt ui.ui and both PS3 programs with SFX2. Main menu closing uses 04 pending a recording of Start alone. Added steps, spear swings and impacts, dodo and character sounds. See docs/retail.md for guesses. Desk playback of 24 clips, step checks and play/look patch generation passed. Existing unused code warnings remain. No emulator or console run. Listen for overlap, voice choice and foot timing next.

### Dec 31, 2026 — Local interface effects, lancer icons and menu motion

Traced file lookup with XIV on Anything and compared with the recording. Packed five system effects and five lancer icons into ui.ui. Keep the 44-sprite pack with these executables. Blood for Blood is fourth and Heavy Thrust fifth. Adjusted the main menu fade, slide, interaction row, target HP and selection ring. Verified all five packed icon images, playback across the ring at four strides, mute and HP tests, both desk patches, diff whitespace and both PS3 builds. Existing unused-code warnings remain. No RPCS3, console or desk render. Check menu volume and skill order. Three skill cues are still synthesized.

### Dec 31, 2026 — Battle bar, damage gauges and UI sounds

Added action feedback, cooldown rings, a moving gold cursor and HP loss animation. Seven original synthesized cues use CellAudio. The sound setting defaults on. Existing settings keys remain intact. Both PS3 builds passed with existing unused-code warnings. Verified the interactive ELF imports cellAudio. Desk cues.cpp, patch generation and diff check passed. No desk render, emulator or hardware playback test. Check the first menu sound, mute persistence and battle timing. Retail sound bank identification is open.

### Dec 31, 2026 — Spear trails and impacts

Traced the directional reaction selector and swing scheduler. Added two side reactions to each of 12 motion sets (+336,240 bytes). Existing clips and texture bytes matched. Added a bright edge, short contact flash and spark streaks. Effects no longer draw combat rolls. Checked contacts.py, desk acts.cpp, play and look patch generation, diff whitespace and both PS3 builds (existing unused-code warnings). A local C++ check with stub projection exercised 32 overlapping bursts, the particle cap and expiry. No desk render, RPCS3 or console test. Check the second swing, a flank hit and a thrust in bright daylight.

### Dec 31, 2026 — Target-relative battle movement and recovery

Traced one battle direction callback. Added 27 loops to fight.chr (+298,656 bytes), checked existing motions byte for byte and kept the original models and pictures when the full repack produced different meshes and NumPy warnings. Both PS3 builds passed with existing unused-code warnings. Passed desk acts.cpp, play and look patch generation and diff check. Docker unavailable. No render, emulator or console test. Check diagonal changes, feet on release and the trial recovery cutoff after a thrust.

### Dec 31, 2026 — Two-handed spear stance

Kept both weapon joints in the full pose. The left grip guides the spear while standing ready. Attack timing is unchanged. Ran contacts.py and a local C++ check of steadySpear on all 1,447 stance frames, covering nine bodies. The shaft passed through both grips and kept its orthonormal axes. Both PS3 builds passed with existing warnings. No render, emulator or console check. Look at Johnny’s left palm and the transition into the first swing.

### Dec 31, 2026 — Lancer and dodo motions

Used local motion commands for weapon handling and head tracking. Fixed the recovery clock, changed the second trail to follow the spear butt and aligned hits with estimated contact. Check the longer skill recovery and dodo bites in Lower La Noscea. All nine bodies and the dodo passed contacts.py (49 reach samples across attacks). The standalone clock test, desk patch generation, diff check and both PS3 builds passed with existing compiler warnings. No desk render, RPCS3 or console test.

### December 31, 2026, camera, travel and faces (Codex)

Traced the right stick, movement direction and fallback speed curves. See [retail](retail.md). Reduced face highlights in tools/chara.py. Both PS3 builds compiled with unused symbol warnings. Checked the executable constants and both desk patches. Travel test passed at 30, 60 and 120 Hz. Rebuilt the mine in scratch. NumPy warned during matrix products. Two new hero packs matched. A baseline comparison found one changed shine texture per character. Installed the new pack and builds in work/. No new RPCS3 or console run. Check full stick, stop slides, close zoom and face highlights.

### December 31, 2026, Limsa and the missing menu (Codex)

Interactive builds try Limsa first. Start opens the existing menu. Teleport goes down one row to Lower La Noscea. The walk log showed the copied UI pack was rejected. Rebuilt work/ui.ui locally with 39 sprites instead of 62. Checked the interface layout and both chart headers and sizes. Built Viewer.elf with unused symbol warnings. No new emulator or console run. Check the HUD on launch and make the trip both ways.

### December 31, 2026, offline camera and movement (Codex)

Matched Fred's executable to XIV on Anything's 1.23b index. [Measurements and assumptions](retail.md). Changed walking lens, zoom and ordinary player pace. Checked constants with desk/retail.py, generated both desk patches and verified 35 pack files against the local originals. Built Viewer.elf and ViewerTest.elf with unused symbol warnings. No RPCS3, console or retail run. Try the short adventurer's walk and both zoom limits first.

### December 31, 2026, first retail comparison and highlights (Codex)

AGENTS.md now allows local reverse engineering and keeps play offline. Compared movement conventions and sampler settings with XIV on Anything. Generated both movement scripts, see [retail](retail.md). Adjusted nearby shine, see [shadows](shadows.md). PS3 build completed with unused symbol warnings. Checked compiled shaders. No Docker daemon, no desk pictures, no RPCS3, reference client or console run. Check the shine in motion and compare console timings before keeping it permanently.

### December 31, 2026, offline retail audit (Codex)

[Retail comparison](retail.md) against the source, XIV on Anything documentation and earlier Square Enix notes. Removed server sign-in from the roadmap. Check final patch lancer rules before tuning the first leve. Documentation only. Checked links to local files and git whitespace. No emulator, console or client run.
### December 31, 2026, audio in the main viewer (Codex)

See [sound.md](sound.md). Six music files, menus, contacts for the player's feet and the caster and target cues from the five skill schedules. The main viewer has the audio build. Previous executable in work/scratch/audio-install.eCviV0. The mine stays quiet. To hear music go to Ul'dah or Lower La Noscea.

Fred heard the earlier music build in RPCS3. Built the current main sources with the PS3 compiler and syntax checked all three configurations. The scripted RPCS3 run in a copy of this revision loaded 32 sounds, played menu cues, selected walking and running variants, switched from 53 to 21 and triggered cues 3 through 11. It ended with VIEW end 0. See work/results/audio-view.log. The test gave the dodo extra HP and supplied TP and a miss for Feint. No test overrides in Viewer.elf. Check levels, back cue, step cadence and battle return by ear. No hardware check or transfer.

### December 31, 2026, retail fight comparison (Codex)

Checked Fred’s recording locally. The 24 at 5:48 and 20 at 5:58 appear together and hop in sequence. Adjusted the hop, size, rest and fade. The marmot closes in. Tried 0.8 m clear for dodos and 1 m to stop chasing. Auto approach now aims inside spear reach. Three PS3 compiler syntax checks and extracted Mac maths checks passed. No viewer pictures, emulator or console test. Compare a side view of the dodo with the marmot before tuning further.

### December 31, 2026, damage digits and room to fight (Codex)

Digits bounce in turn. Holding forward used to wear away the collision circle. Living dodos now keep 1 m clear of people on either side of the move. Three ppu-g++ syntax checks passed. A Mac check of the extracted maths passed for sustained pressure, both directions, coincident centres, fallen birds, different heights and both jumps. Docker unavailable. No pictures, RPCS3 or console run. Check the gap against the beak and spear in Lower La Noscea.

### December 30, 2026, softer Dark creases (Codex)

Blur only the occlusion while enlarging it. Four reads instead of one, no extra buffer. All three PPU syntax checks passed. The isolated test built and the shader check passed (lay, 15 steps, error 0.00044). Estimated the effect from earlier captures of all five maps. RPCS3 was busy with another project. No new emulator or console pictures. Check the edges of the ramp in Limsa and the cost of dark creases on the console.

### December 30, 2026, crease outlines, dodo feathers and shaded surfaces (Codex)

Dark creases now shade scenery before bodies. Shorter paired samples fade together at depth edges. Deep tilts the sky fill and gives normals more contrast. A fixed camera test ruled out shadows and alpha cutoff as the cause of the dodo's chest band. Forcing the full mesh restored it. Keep all 680 feather triangles instead of 268, 176 and 76 in the three simpler bodies. Use the near feather cutoff from the material. Body and feathers share the lower gain. See `work/scratch/hollows/comparison.png`.

Rebuilt the mine separately. NumPy reported matrix warnings in the existing tools. Its fight pack matched the direct rebuild byte for byte. Installed only `work/fight.chr` locally, 223104 bytes larger. Texture bytes, spear and motion data matched the previous pack. Three PPU syntax checks passed. The console build linked before the last dodo gain adjustment. Crease shader error 0.00032, 80 steps and nine reads. Isolated RPCS3 test with shorter loops passed 102 pictures on all five maps, then 26 in Lower La Noscea after matching the dodo gain. Limsa had about 3.1 MB free. No console run. Check moving silhouettes by a wall and walk towards dodos with Deep and Dark creases on.

**Dec 30, Codex. Lancer effect schedules.** tools/particles.py reads nine scenes for five skills. The new ui.ui carries 23 layers with colour, opacity and scale samples. Target calls at frames 38, 30, 32 and 30 now set when the four attacks land. The blade still follows the spear. Plain blows and bites keep sparks. See docs/battle.md for the parts still missing, including emitter movement and 3D shapes. The local file work/scratch/particles/layer-list.csv lists all 81 units.

Three PPU syntax checks passed. Mine rebuilt in scratch with existing NumPy matrix warnings and the same UI pack. Verified all 812 samples in the packed file. RPCS3 full test loaded 23 layers, won the fight in 17.9 seconds and ended 0. Summary ended PASS. Checked True Thrust at contact and three frames later. Separate RPCS3 test showed all five skills (work/scratch/particles/skills.jpg). No console run. The recording does not establish skill timing. Keep ui.ui and the program together.

### December 30, 2026, character light and eyes (Codex)

Less direct light on skin and hair. The eyes pick up a small reflection even at night. The PS3 compiler built the portrait test. RPCS3 ended with VIEW end 0 in Ul’dah. Compared cast 1 in clear weather at 10 and 22 from the same zoomed camera. See work/scratch/portrait/light/day-pair.png and night-pair.png. The day shot still has a bright nose and white headband.

All six compiled portrait checks passed, furthest off 0.00164. Same texture reads, 7,936 more bytes of video memory and 12 to 14 extra steps per fragment on nearby bodies. Check a crowd on the console for cost. No full map run or console test this round.

**Dec 30, Codex. Spear grip and skill pictures.** The shaft turns towards the other hand, including the reversed second blow. Feint uses the thrust. Contact follows measurements of the clips. Seven pictures from five local effect files fit the same UI sheet. Rebuilt fight.chr and ui.ui. Both matched the separate mine build byte for byte. Existing NumPy matrix warnings during packing. Three PPU syntax checks, seven trail checks and 4,523 frames on nine skeletons checked on the Mac. RPCS3 showed all five skills in a controlled test. The shared runner picked up a concurrent test, so the final ViewerTest ran separately through all five maps to VIEW end 0 (work/scratch/lance/view.log). Won in 19 seconds. Inspected plain hit, True and Feint in that run. See work/scratch/comparison.jpg for the recording and viewer. The recording confirms a normal attack only. Timing and layers are estimates. No console run.

### December 30, 2026, scenery texture quality (Codex)

Configuration saves Normal, High or Very High under `scenery`. Only the two scenery colours change. Normal stays at 4×. High uses 8× and −0.5 mip bias, Very High 16× and −1. No new texture storage or frame cap. The console test times both against the usual view. Fred is happy with about 30 frames a second, so check against 33.3 ms and watch for shimmer in motion.

Three PPU syntax checks passed. A Mac check of the settings and menu branches passed all 12 rows, save, load and reset. Two isolated RPCS3 runs passed with 85 pictures each. Bias alone gave identical pictures at 4×, hence the higher filtering. Checked the menu and ten views. See `work/scratch/scenery/final/scenery-1.png` and `scenery-2.png`. Used Normal from the first run with full warmup and the two higher settings from the second with four warmup frames. The shared 8× views matched pixel for pixel. The improvement above High is small. No PS3 run. The separate portrait and spear work continued during these checks.

### December 30, 2026, evening, skin, hair and eyes (Codex)

Nearby people get softer skin highlights, sheen across the hair and a smaller iris reflection. See characters.md. The map shaders and packs stay as they were. Built an ELF in work/scratch/portrait with the PS3 compiler. Both self-test configurations passed syntax checks. All six portrait programs passed the shader check, furthest off 0.00123. Compared local software portraits in pair.png with the same pose and light. These use the character meshes and textures without the viewer's full scene or postprocessing.

Docker was offline. No desk play-through, RPCS3 or console run. Check the eyes as the camera turns, the change to distant bodies, Limsa memory and a crowded view of Ul'dah on the PS3.

### December 30, 2026, evening, terrain, camera and targeting (Codex)

- Rebuilt Central Thanalan, Limsa and Lower La Noscea with the third pair of coordinates for masks that follow two colours. Checked all five maps. The mine uses the second pair and Ul'dah needs no such fix. Two masked colours still share a scale. Reduced maximum distance blur from 0.72 to 0.18 everywhere.
- Pulled the walking view back and raised its aim. Cooler daylight shade in Lower La Noscea on Deep. Parchment for all five maps, lancer and action pictures, turning crescents and attack markers from Fred's files. Movement judged from the recording. One floor per city. Cached circle points.
- PPU syntax passed three ways. Shader check returned 0, largest difference 0.00280. Checked the interface and five parchment packs against fresh output. Docker unavailable. RPCS3 test started at 18:07 passed with 62 pictures and all maps loaded. Compared two views per map with earlier pictures and blur off. The cliffs in Central Thanalan stand out most. Checked target selection, fight and Ul'dah map pictures. Local comparisons in `work/scratch/compare/views-1.png` and `views-2.png`.
- No console check. Check Limsa's fit, distant shimmer while walking and the skill bar timings there. The separate spear work continued after this build.


**Dec 30, Codex. Spear and bite timing.** Removed the 10% speed increase. The trail follows contact and keeps its colour through the hit. Sparks have short tails. The PPU compiler accepted normal, SELF_TEST and REAL_PS3 syntax with a signedness warning in Play::show. A Mac check with a stand-in spear passed for three plain blows and four skills before and after contact. Docker was unavailable. No picture, RPCS3, console or retail comparison. Check the thrust recovery and spark brightness at Cedarwood.

### December 30, 2026, evening: Limsa fits, checks for everybody (Claude)

- **What was wrong.** A program made with PSL1GHT gets 234 MB of video memory and not 249, because it says it is made for system 1.92. Limsa needed 239.5. Claude's check had the wrong limit, and its last line said `end 0` although a map was missing. Fred's run in RPCS3 found it, and his PS3 said the same.
- **What changed.** `Poses` has room for 7 of the finest bodies and 18 of the second (it was 11 and 22), and whoever stands nearest gets them. 3.8 MB stay free with Limsa. The log says how much video memory there is and what is left for a map. The self test on the console ends with what it found. `Test PS3 Viewer.command` says which part is missing.
- **New.** `AGENTS.md`, this log, `docs/working-together.md`, `ps3/desk/check.sh` with `docker.sh`, `.gitignore`, `Start Version History.command`.
- **Checked.** At the desk with 234 MB: the old numbers fail at Limsa, the new ones run all five maps and a fight. The order in which rooms are taken went through the kit's own code for it (`heap.c`), in both versions: it fits. Compiles with both versions of the kit. A picture of Limsa looks right.
- **Not checked.** On the PS3 and in RPCS3: not since the change. `check.sh` ran on an Apple chip with the packages the `Dockerfile` names, and `docker.sh` on a PC with an image made another way. The two together, as on the Mac with Docker, are new. If it stops there, the reason is likely in `ps3/desk/Dockerfile` or `docker.sh`.

### December 30, 2026, afternoon: Limsa Lominsa, La Noscea, dodos, deep shadows (Claude)

Two maps, a sky for La Noscea, fights by rules of our own, shadows in three steps, dark creases, glow and pointer off while somebody talks. See `docs/battle.md` and `docs/shadows.md`. What came before stands in the table of `README.md`.
