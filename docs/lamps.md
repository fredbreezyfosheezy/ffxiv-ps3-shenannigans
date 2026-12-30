# The lamps

What Ul'dah, the camps of Thanalan and the mine look like when the sun does not light them.

## What the game has

- `BaseObjects/Light/LightBaseObject`: a light without a picture, with a colour and how far it reaches. Ul'dah has 138, Central Thanalan 32, the mine 152.
- `BaseObjects/VFX/VFXBaseObject` with names like `vfx_lamp02a`, `vfx_torch_l` or `vfx_takibi1`: the flame one sees. It belongs to a group with the lantern's model. The place of the flame is where the lantern stands on or hangs from, so `FLAMES` in `tools/lamps.py` says how high the fire itself is.
- In the mine and at the camps a light and its flame are in one place. In Ul'dah a few wide lights stand for many lanterns, so each of the 292 lanterns gets a small light of its own as well.
- Timelines called `time_vfx_lampa_yoru` and so on switch the lanterns of Ul'dah. *Yoru* is Japanese for night. Here they come on between 17:12 and 18:30 and go out between 5:24 and 6:30. In the mine they always burn.
- How the game mixes these lights is not known, so how bright they are is ours, set by eye.

## How it is done here

- `tools/lamps.cpp` cuts the space round the lamps into points, 1.5 m apart along the ground and 2 m upwards, and works out how much light comes to each. It looks from the flame to seven places around every point, through the game's own collision, so a wall throws a shadow and a street corner is dark. What is not lit is not kept: under 1 MB for a map.
- `ps3/lamps.h` puts what lies around him, 192 m wide and 24 m high, into one picture of 512 x 128 points. Four squares lie next to each other, and each holds four heights in its four colours. The topmost of one is the lowest of the next, so the chip needs a single look for a point (`lamp.fcg`): it mixes along the ground by itself, and the two heights are mixed by hand. When he has gone 24 m, the picture is made anew in the other one of two places.
- Every point of the screen asks for the light a little nearer to the eye than it is, 0.7 m. So a wall gets the light that falls before it, not the darkness inside of it.
- The programs with lamps are further versions of those without, chosen only where there is light of a lamp near by. By day nothing of it is paid for. It takes 10 steps more for a point, where the shadows of the world take 21.
- The glow round a flame is a soft disc (`Play::flames`), hidden by what stands before it. It wavers a little.

## Limsa Lominsa

The city and its insides share one map, so some lamps burn from dusk to dawn and others always. The squares hold both kinds apart (`always` is 2), and `lamps.h` mixes them into the picture anew, in small steps, while it gets dark or light. A flame whose size is negative belongs to those that always burn. Which flames there are, and how high their light sits, stands in `lamps.py`.
