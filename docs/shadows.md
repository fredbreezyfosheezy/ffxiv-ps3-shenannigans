# Shadows, what is out of focus, and what is hidden

All of this is our own. The game's maps have a `ScreenEnvObjects/Shadow/ShadowObject` with a direction, a colour and distances between 4 and 35 m, which looks like shadows close by. We do more for the world and less for people.

## Shadows of the world

- Two pictures of 1024 x 1024 points say how deep the world is, seen from the sun or the moon: one 40 m wide around the walker, one 320 m wide. They lie side by side in one picture of 2048 x 1024 with 16 bits a point (4 MB). There are two such pairs, one in use and one being made.
- Making a pair takes 16 pictures, a share of the triangles in each (50,000 of 790,000 in Ul'dah). The sun moves a tenth of a degree a second, so nobody sees the step to the next pair. Turning the clock fast, or the change from the sun to the moon, makes a whole pair at once.
- The middle moves in steps of whole points of the wide picture, or the edges would tremble while one walks.
- Models may be simpler there: wrong by half a point at most, 2 cm in the fine picture, 16 in the wide one. What is smaller than a point or two is left out. Both sides of every triangle count.
- Nothing should lie in its own shadow, so everything is pushed a little away from the light: by 2.5 times how steep it is, and by 4 or 20 cm.
- `shade.fcg` looks it up. The chip compares four neighbours by itself, and four such looks make the edge soft. It takes 21 steps for every point of the screen. The programs without shadows are still there, so with the shadows off none of it is paid for.
- From where the fine picture does not reach any more, and that is most of the screen in the open, two looks at the wide one are enough (`-DTHIN`): 11 steps instead of 21. Beyond 230 m nothing looks at all.
- People are not in these pictures. They get a spot on the ground, and they get darker in the shade of a house.

## Deep shadows

Fred's wish, after a picture of the PC version: trees and people with real shadows, and darker shade. **Configuration** has three steps for it, Off, Light (as above) and Deep, and the log says what each costs.

- **Three rings instead of two**: 20, 60 and 180 m around, 1024 x 1024 points each, side by side in one picture of 3072 x 1024. A point is 4, 12 and 35 cm large, where from 20 m on it was 31. They are made bit by bit as before, over 24 pictures instead of 16, so that one picture has no more to do than with two rings.
- **People, beasts and the spear throw shadows of their own shape** within 10 m. They move, so they have a picture of their own (1024 x 1024, 2 cm a point), made anew for every picture on the screen from the bodies as they were just bent, which costs the main processor nothing. The spot under them stays, half as dark, as what the sky's light leaves out. They also throw shadows on themselves and each other.
- **A stronger, warmer sun**: 24 % more in its red, 2 % in its blue, and what comes from all around is 5 to 11 % weaker. Much darker shade was tried first and made whole streets of Ul'dah gloomy. People are a sixth brighter, so that nobody gets lost in it.
- `shade.fcg` with `-DRICH`: 43 steps for a plain point of the screen instead of 29, and 65 instead of 53 for one with bumps. Far away (`THIN`) 23 as before.
- Video memory: 12 MB instead of 8 for the rings, and 2 for the bodies.

In Lower La Noscea only, Deep reduces the light from the sky and ground by up to 14% in red and green and 7% in blue. The direct light gains up to 6%. This fades out as the sun sets. The shadow pictures and their sizes stay the same.

## Light in the shade

With Deep, the bright side of the sky leans away from the sun. Its horizontal component is −0.45 times the horizontal part of the sun direction. This gives the normal maps a direction to catch even when a wall blocks the sun. Take 18% of the light from below and adjust the sky contribution so a flat upward surface keeps its brightness. The same direction goes into the local frame of each body and each piece of the map. No extra texture read.

## Dark creases

A switch of its own. Where things meet, under plants and at the foot of walls, less of the sky's light arrives.

- `crease.fcg` looks at the depth of the scenery at half the size, before people, beasts and their weapons. The old order left copies of outlines near the feet and the beak. Four pairs reach up to 36 cm, capped at 32 screen pixels per axis. Both sides fade together when either side is more than about a third of a metre away in depth. At two thirds the pair contributes nothing. One over the distance grows evenly along everything that is flat, so on a flat place the middle of two such looks is what the point itself has, however it leans. If it is more, the place is hollow. So it needs to know nothing about which way a surface faces. 80 steps with 9 looks for 640 x 360 points.
- `lay.fcg` softens the screen-space ambient occlusion as it enlarges it. Four bilinear reads at ±0.65 of a crease texel on each axis average the shading alone. That is 1.3 screen pixels in each direction at 720p. No extra picture or drawing pass. From 42 m on there is none.
- The RSX keeps the depth in a shorter form that only it can read. That is turned off while the creases are on (`setTiles`), which makes everything a little slower. That is why this is the expensive part. The earlier console timings predate the shorter reach. Compare the numbered RPCS3 views with `-creases-1` and `-creases-2`. Check again on hardware while moving.

## Out of focus

Distance blur follows the client's own shader and tops out at 0.45 on all maps, measured on the recording. Before December 31 it was 0.18, which left the ridges nearly sharp.

**It is off unless chosen** (Start → Configuration → Blur in the distance). Fred saw that the inside of a ridge went soft while the outline stayed sharp. At full distance the lens uses about 79% of the small blur and 21% of the wide one. The sky used to get none of the wide one. Now both sides of a distant ridge get it. Stars may look softer too.

- Every point writes next to its colour how far out of focus it is: 0 up to 25 m, 1 from 195 m on. So the depth need not be read back, which nobody has tried on this console.
- `small.fcg` makes a picture of a quarter of the size, in which only what is out of focus counts, or people would have a rim of their own colour around them. `soft.fcg` blurs it across and down. `lens.fcg` mixes: sharp, a little soft, and blurred.
- The mix, read in the client's last blur shader (0x10f3b60): from 0 to 0.3 it goes from sharp to a little soft (the point and four looks around it, a fifth each), and from 0.3 to 1 on to the blurred picture. In RPCS3 compare each numbered view with `-sharp-1` or `-sharp-2`. The latter also keep more small shapes.
- The dome writes 1 for distance. Clouds and stars keep it. The wide blur can now cross the skyline while the person in front still gets none. How the client treats the sky in play is uncertain.
- **When the view turns**, `move.fcg` takes the place of `lens.fcg`. It draws the picture out along the way things go, with six looks. How far they go is worked out for the corners of 32 x 18 squares, from where the eye is now and where it was one picture ago (`Focus::watch`), as if everything stood on the ground he stands on, or 40 m away where there is none. So nobody has to look at the depth here either. The shutter is open for 1/110 of a second, but for no less than a third and no more than 60 % of the time between two pictures, and nothing is drawn out by more than 4.5 % of the screen. Around him it fades, so he stays sharp. Standing still it is `lens.fcg` again and costs nothing.
- What is out of focus may be simpler, too: from 25 to 155 m on, models may be wrong by up to 1.7 points instead of 1, and what is smaller than some 5 points is left out. In the heaviest view of Central Thanalan that makes 276,000 triangles of 479,000 and 2,880 pieces of 3,950.
- The client's numbers, set where its blur begins its life (0xc4e0ee): `FocusDistance` 20, `FocusRangeNear` and `FocusRangeFar` 5, `NearRange` 8, `FarRange` 170, `NearLimit` and `FarLimit` 1. So the distance begins to blur at 25 m and is at its worst at 195. A map can bring its own numbers (blended at 0x7e2f00), and the place for them is empty in the four looked at (Ul'dah, Central Thanalan, the mine, the sky of Thanalan). But something does change them: with these limits he would be blurred at 5 m, and the far ridges three times as wide as they are. What does it was not found. So 25 and 195 m are the client's, and unconfirmed in play.
- **How the 0.45 was measured.** How wide the edge between ridge and sky is, from 20 to 80 % of the step in brightness, in points of 720 lines. Six ridges at 355, 360 and 365 s: 2.1 to 3.4, 2.8 in the middle. Three near rocks: 1.7 to 2.1. The client's mix worked out on a made-up ridge, with the video's own softness, gives that for 0.4 to 0.5. The same sum gives ours 1.0 to 1.5 at 0.18 and 2.2 at 0.45 with the old half-weight sky. Only one place, one time of day and one video were looked at. The desk's copy of the soft step looked twice as far as the shader. That is put right.

**Skyline check, December 31.** Ran the old and new compiled dome, small, soft and lens shaders with the desk interpreter on a horizontal black ridge against white. Measured the 20–80% rise at four alignments with the small picture and took the median. At 195 m the raw width went from 1.78 to 2.63 pixels. The largest single step fell from 47% to 33% of the contrast. At 25 m every foreground pixel stayed black.

To approximate the recording, a Gaussian with a standard deviation of 1.08 pixels gives an unblurred edge a width of 1.96 pixels, within the near-rock range. With that same filter on both runs, at 110, 144 and 195 m the old widths were 2.45, 2.55 and 2.66 pixels and the new ones 2.65, 2.89 and 3.36. The recording gave 2.1–3.4 with a median of 2.8. These are test distances. We do not know the distances to the recorded ridges. This is a new model of the recording, separate from the earlier 2.2 estimate. Check a real skyline and stars on the console before tuning the strength.

## Motion of bodies

Until December 31 the blur followed only the camera, and bodies stayed sharp. Now `ps3/smear.h` remembers 48 corners of each of the six nearest bodies from one picture to the next, spears too. Where they went on the screen is laid in squares of a net of 12 x 16 over each body, and `move.fcg` draws the picture out along that. The movement of the camera itself is in it, so whoever walks along with the camera stays sharp in the trunk while arms and legs do not.

- The squares are tested for depth, so a wall before a body stays sharp.
- Worked out on the Mac for 1280 x 720: nothing while standing, up to 17 points while running, up to 57 in a thrust, of which a body's own share is held at 23. More than that and the six looks show as six spears. Drawn at the desk. What it costs on the console is not known.
- The row in Configuration is now called Motion blur. Its key is still `motion`.

## What is hidden

- `tools/seen.cpp KEY.zone KEY.ground KEY.seen SIZE EYES` puts eyes all over the ground one can walk on, at three heights up to 11 m, draws what each sees all around with 320 points a side, and writes down which places were seen from each square. `seen ... check 1000` looks from 1000 other places and says what would be missing.
- A long run can be cut: `SEEN_PART=0/4`, `1/4`, `2/4`, `3/4`, and `4/4` puts it together.

## Highlights on nearby surfaces, December 31

In `near.fcg` the bump normal used for diffuse light can be short. Its length used to enter the highlight raised to power 16. At squared lateral length 0.5 the strongest highlight was only 0.75 to power 8, about 10% of the material's setting. Normalize for shine alone. Flat surfaces, diffuse light, layered and edged materials keep their old treatment. This is our experiment, with no measured retail match yet.

With the project compiler, steps before and after in `desk/shaders.py` were 30→30 plain, 50→53 Light, 46→48 lamps, 69→70 both, 64→65 Deep and 82→82 Deep with lamps. Same texture reads. No new textures or passes. Check for sparkling or wet-looking stone while turning and a change at 30 m. Compare the same console views at the same hour and shadow setting before judging cost.
