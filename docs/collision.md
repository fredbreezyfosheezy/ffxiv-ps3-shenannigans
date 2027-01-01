# What one bumps into

## The game's own files

Kind `bhp`, one for a model or for several, with its own number in the list of a map's resources and often the same name as the model. `BaseObjects/Attribute/AttributeBaseObject` places them, the name at 0x24. All 578 of Ul'dah, Central Thanalan and the mine read without an error, and every corner lies in the box its file gives.

| At | What |
| --- | --- |
| 0x00 | `SEDBPHB`, a header like that of other files |
| somewhere behind it, 0xC0 in all of them | `PHB.GBD`, all below counts from here, little-endian |
| 0x38, 0x3C | Where the corners begin, and how many: 3 floats each |
| 0x40, 0x50 | The box around them, lowest and highest corner |
| 0x60, 0x64 | Where the triangles begin, and how many: three numbers of corners and one that says what kind it is, 16 bits each |

The rest is a tree to find triangles fast, which we do not use. `xiv1.walls` reads a file, and `Layout.placements(walls=True)` says where each one stands.

**Kinds.** 0 is most of it. Upright triangles of kind 1 in the open country and 5 everywhere are curtains that nobody sees: they keep people from the edge of a cliff or from behind a stall. The others look like what one walks on (2, 4, 6 and 7) and are not looked into yet.

**Gates.** `col_cube` is a box that is made larger where it is needed. Seven in Ul'dah are more than 10 m high and close off streets, three of them around the street where one arrives. There is one more in Central Thanalan. They look like gates that are only shut during a story, the first one of a new adventurer most likely. They are left open, and `maps.py` prints where they stand. For the arrival in the city they will be worth having.

**Central Thanalan.** The widest view in the December 31 rebuild landed at x −186.8, z −380.1 on an isolated patch. The ground file was only 5 by 5 cells. At the intended x 4.1, z −780.2 the collision triangles put the floor at 232.11 m. Giving that position to `maps.py` directly reached 1,186,798 walkable cells at 0.75 m spacing. The starting view faces +z.

## How he walks on them

- `tools/walls.cpp` keeps the triangles within 5 m of wherever one can get to, over and under each other as they are, makes them a little simpler (2.5 cm) and sorts them into squares of 2 m. It also makes the `.ground` for the people, one height for a cell, which used to be guessed from the scenery.
- `ps3/walls.h`: his feet stand on the highest floor up to 0.55 m over and 0.7 m under where they are. Up to four balls over his knee are pushed out of what they touch, to the side only. Where he cannot go straight on he tries a little to the left and to the right, so he slides along walls and edges. He never takes more than 10 cm at once.
- Whoever stands in the way is a circle. One slides round people, too. If one is kept in for more than a second they give way.
- The eye behind him looks back along five lines and stays 30 cm before whatever is there. It comes closer at once and goes back softly. It passes through curtains.
- Tried out without a picture: ten minutes of running about in each of the three maps, 7.4 km. There was a floor under him at every step.

## Doors, and holes where they stand

In Limsa Lominsa the doors of the houses are boxes half a metre thick (`col_cube`, kind 5), which the game opens when somebody comes near. They are left out here. Thicker ones are fences and stay. At the gates of the city the game puts objects that bring a piece of floor with them, and without these there are holes of 4 to 10 m in both the picture and the collision. Twelve slabs lie in them (`HOLES` in `maps.py`), as high as the floors on both sides, with the stone of the floor next to them.

`walls.cpp` begins from every place a map names, not only from the first one, and says which of them nobody can walk to. In Limsa that is the airship deck.
