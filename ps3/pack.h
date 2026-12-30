#pragma once
// A .zone pack as tools/pack.py makes it and tools/far.cpp readies it for the console. Every number in it is big-endian,
// as here. A corner is 28 bytes: place (s16 x4), normal and weight of the second layer (u8 x4), colour (u8 x4), two
// texture places (half x4), the way up the picture and on which side its width lies (u8 x4).
#include <ppu-types.h>
enum { Blend = 1, Test = 2, TwoSided = 4, Add = 8, ShadeOnly = 16, Water = 32 };
struct PackHead {
    char magic[4];
    u32 textures, materials, meshes, models, places;
    u32 at[8]; // textures, materials, meshes, models, places, vertices, indices, pixels
    u32 size;
    char name[60];
    u8 spare, sky[3];
    u32 spots;
    f32 spot[16][4];
    f32 toSun[3], sunlight[3], below[3], rise[3], him; // The light, and how bright he is in it, see LIGHT in pack.py.
    u32 people, open; // How many walk around here, and which sky is above it, from 1 on, or 0 for none: sky.h makes the light then
};
struct PackTexture { u8 format, mips; u16 width, height, swap; u32 at, size; }; // swap: its green is in alpha
struct PackMaterial { u16 flags, limit; s16 base, second, mask, bump; f32 tint[4]; s16 bump2, shine; }; // The high byte of the flags glows: 3 bits red, 3 green, 2 blue
struct PackMesh { u32 material, vertices, vertexAt, indexAt, indices; f32 off; }; // off: by which share of the radius it is wrong
struct PackModel { u32 first, count; f32 middle[3], half[3]; u32 far, levels; }; // far: the first mesh of the first simpler version
struct PackPlace { u32 model; f32 ball[4], row[3][4]; };
static_assert(sizeof(PackHead) <= 512 && sizeof(PackTexture) == 16 && sizeof(PackMaterial) == 32 && sizeof(PackMesh) == 24 && sizeof(PackModel) == 40 && sizeof(PackPlace) == 68, "pack.py and far.cpp say otherwise");
