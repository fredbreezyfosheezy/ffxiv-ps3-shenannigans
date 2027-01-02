# Sound

Run `python3 tools/sound.py "$HOME/Games/FINAL FANTASY XIV"` from the project folder. It writes six Ogg files and effects.pcm beside the maps in `work/`. WAV previews are in `work/scratch/`. Everything stays on this Mac or Fred's console.

Open **Fly in PS3 Viewer.command**. The mine has no song assigned. Under Support Desk go to Ul'dah. Try Start, Down and Circle. In Lower La Noscea, start a fight and listen as the last dodo gives up or falls. The desk and the automatic map tests are silent.

## Fred’s menu sounds

The effects builder reads `work/sounds/tab.wav` for Move and `work/sounds/ffxiv-alpha-confirm-chime-rebuilt.wav` for Accept. Each missing file falls back to the installed sound. Use short 16-bit PCM WAVs. Rebuild with `python3 tools/sound.py "$HOME/Games/FINAL FANTASY XIV" --effects-only`. Keep the WAVs and pack local.

An accepted action chimes when it starts, including a queued action or a released attack. Refusal keeps its own cue. Menu navigation, bar movement and row changes use Move. Back, camera lock and the menu close setting are unchanged.

## Timed guard

A successful guard or passive shield block with Stamina off uses clip 81 in effects.pcm. Its mixer gain is 0.78, up from 0.50. It replaces the hurt voice even without a shield. The sound comes from the Bronze Hoplon table. Its assignment here is our choice. See retail.md. Earlier packs without that entry leave the sound silent.

## Files

The SEDBSSCF files used here are little-endian. At 0x34 is the stream count, at 0x3c a pointer to the table of stream offsets. At the first offset are seven 32-bit words for byte count, channels, sample rate, codec, two loop fields and the size of the extra header. Data follows 32 bytes plus that size.

* 12 has a Microsoft ADPCM format block with its own coefficient pairs. Each block begins with predictor indices, steps and two samples per channel. Decode high nibble first. effects.pcm starts with SFX4. Each of 98 clips, in the order of `Cues::Sound`, has a big-endian rate, channel count and sample count in 32-bit words followed by signed big-endian 16-bit samples.
* 6 can hold plain Ogg Vorbis. Only the six listed streams are used. All six end one sample beyond LoopEnd. LoopStart and LoopEnd in the Vorbis comments are sample positions. The outer fields are unsuitable for seeking by sample.

Use `--effects-only` to rebuild just the effects. Clips 49 through 60, counting from zero, are a call, a strike, pain and a fall for each of the sea puk, yarzon and buzzard. The two attacks share their sounds. The old SFX3 pack needs rebuilding.

## When they play

| Place | Day and night | In a fight |
| --- | --- | --- |
| Ul'dah | 66 | |
| Limsa Lominsa | 59 | |
| Central Thanalan | 62 | 25 |
| Lower La Noscea | 53 | 21 |

The numbers come from Bahamut's zones table. Read them as decimal numbers under 07/FE/00. Track names in the server notes are provisional. Battle starts immediately once a foe is angry. When none are angry the field track starts over with a fade. One second, the mix levels and restarting from the beginning are our choices pending comparison. There is no crossfade. The sound thread streams from disk, mixes up to twelve effects and feeds a 48 kHz stereo port.

The menu bank is 03/5B/00: 03 moves, 04 accepts, 01 backs out, 06 targets, 0B opens the menu. How they were matched stands in [retail](retail.md). The alpha comparison identifies 03 and 01. The other assignments come from the later client or are choices for this viewer. Closing the main menu uses 01 until somebody hears the real one. The three tones this project had made up for skills and the chime for closing are gone. What has not been found stays silent.

Fred chose 06 for camera lock and 01 for unlock, each at 42% of its usual gain. These are two extra requests for the same clips in the 81-sound pack. R2 and R3 together make one lock. Tapping R2 to centre, switching between locks and losing the target make no extra sound. A dedicated pair remains unconfirmed.

The cursor runs at 43,743 Hz and cancel at 44,172 Hz. Each effect keeps its rate with an integer phase at 48 kHz. The mixer interpolates between adjacent frames in each channel, holding the final frame to the end. Previously it repeated whole samples. The change applies to all effects. Gains and music playback stay the same.

`cues.h` names and mixes the effects and knows nothing of the PS3. `sound.h` has the thread, the port, the music, the steps and the skill schedules. Check the pack with `c++ -std=gnu++17 ps3/desk/cues.cpp -o work/scratch/cues && work/scratch/cues work/effects.pcm`.

## Steps and actions

The ten streams of 08/07/02/80 and ten of 08/07/00/BD match slower and faster steps in the recording. Examples are the first bank’s stream 3 at 381.95 s and the second bank’s stream 5 at 337.95 s, counting from zero. The two banks are our choice for walking and running across all maps. Each toe and heel must come down before the next contact counts. Suppress steps when blocked, standing or flying. Vary the sample independently of the fight’s random numbers.

The RaptureSoundClip entries in the five skill schedules have a resource number at offset 40. Ticks count 10,000 to a frame. The ActionClip names distinguish the caster and the target. The caster sound uses the skill clock. The target sound follows the first landed hit. A miss has no target sound.

| Skill | Schedule | Caster sound and frame | Target sound |
| --- | --- | --- | --- |
| True Thrust | wsc/1030 | 33FE003F at 28 | 33FE0041 |
| Vorpal Thrust | wsc/1032 | 33FE008F at 0 | 33FE0091 |
| Feint | wsc/0039 | 33FE003D at 0 | 33FE005F |
| Heavy Thrust | wsc/1031 | 33FE00D4 at 0 | 33FE00D5 |
| Blood for Blood | abl/0689 | 33FC0019 at 0 on self | |

Plain attacks play the voice and the swing where the attack file has them: 8 and 11, 6 and 10, 5 and 9. The skill schedules hold neither, so skills have only their own sounds. The hit is slot 3 of the spear's bank, once a plain blow lands.

Still to identify are the ground under his feet, positional ambience, which voice belongs to whom, and the retail cue for a refused skill. Check memory, audio dropouts during map loads and the loop joins on hardware.

## Combat feedback, December 31

K'rhesa uses the other voice bank for attacks and pain. Her own footsteps sound within 8 m. Her strong thrust uses the Vorpal cast and impact. Drawing and putting away are silent. Both fighters use the same swing frames, including frame 10 on the second attack. A beast can cry out when she hits it. Specials use the beast’s call and strike.

The extra SFX4 clips at 61 and 62 use UI bank 03/5B/00 slots 08 and 05 for refusal and leve payout. These assignments are provisional. Older 61-clip packs use Back and Accept instead. Two 64-bit masks hold pending sounds.

Johnny now starts with voice 1 and K’rhesa with 2. An older saved voice choice reverses once. Saving writes voicePair 1 so it stays put on later loads. Check attacks and pain for both.

The Bone Harpoon still uses the existing swing and impact clips. The pack builder selects 6, 5 and 3. The earlier notes in retail.md refer to 4, 5 and possibly 0 on e003. The correct recordings for the equipped model still need checking.

### Cedarwood wildlife

Clips 82 through 97 add a call, strike, pain and fall for bomb, aldgoat, rock crab and jellyfish in that order. They use slots 32, 99, 35 and 31 of each model's top_snd table, look 1 for the crab and 0 for the others. Older packs ending after Guard still load.

### Magic

The shared hand schedule in data/15/D9/00/00.DAT gives 615e0001. Keep three seconds of the 9.27 second cue, enough for the longest spell. Begin at frame 10 and stop at release or interruption, including borrowed spells. Fire waits one more frame after release for the target sound. The other target clips start at release. Release sounds stay separate. Attack spells request the target clip only after the hit checks and omit the enemy pain call. Thunder, Parsimony, Blizzard, Necrogenesis and Fire use mgc/0503, abl/0568, mgc/0502, abl/0695 and mgc/0501. Scepter swing and impact come from w281/e001 look 0010. SFX4 now holds 106 clips.
