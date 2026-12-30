#pragma once
// What can be seen from where one walks, worked out beforehand by tools/seen.cpp: for every square of ground and three heights
// of the eye over it a list of the places of the map that are not all behind others.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <vector>
#include "hero.h"

struct Hidden {
    struct Head { char magic[4]; u32 places, wide, deep; f32 size, x, z; u32 layers; f32 tops[3]; u32 bytes, spare[4]; } head;
    static_assert(sizeof(Head) == 64, "seen.cpp says otherwise");
    std::vector<u8> data;  // The whole file
    std::vector<u8> shown; // One for every place of the map, for the room the eye is in
    s32 room = -1;
    u32 many = 0;

    bool open(const char *path, u32 places) {
        data.clear(), room = -1;
        FILE *f = fopen(path, "rb");
        if (!f) return false;
        if (fread(&head, sizeof head, 1, f) == 1 && !memcmp(head.magic, "XZV1", 4) && head.places == places && head.layers == 3 && head.size > 0 && head.wide <= 4096 && head.deep <= 4096 &&
            head.bytes < 64u << 20 && head.bytes >= sizeof head + 12 * head.wide * head.deep) {
            data.resize(head.bytes);
            memcpy(data.data(), &head, sizeof head);
            const u32 rest = head.bytes - sizeof head;
            if (fread(&data[sizeof head], 1, rest, f) != rest) data.clear();
        }
        fclose(f);
        shown.assign(places, 1);
        return !data.empty();
    }
    // Whether something is known about where the eye is. Then `shown` says what to draw.
    bool look(const Ground &ground, const float *eye) {
        if (data.empty()) return false;
        const float x = (eye[0] - head.x) / head.size, z = (eye[2] - head.z) / head.size;
        float y;
        if (x < 0 || z < 0 || x >= head.wide || z >= head.deep || !ground.about(eye[0], eye[2], y)) return false;
        const float high = eye[1] - y;
        if (high < 0 || high > head.tops[2]) return false;
        const s32 now = (u32(z) * head.wide + u32(x)) * 3 + (high < head.tops[0] ? 0 : high < head.tops[1] ? 1 : 2);
        const u32 at = be32(&data[sizeof head + 4 * now]);
        if (!at || at + 2 > data.size()) return false;
        if (now == room) return true;
        room = now, many = 0;
        const u32 n = be16(&data[at]);
        if (at + 2 + n > data.size()) return false;
        std::fill(shown.begin(), shown.end(), 0);
        u32 place = 0;
        for (const u8 *p = &data[at + 2], *end = p + n; p < end; p++) {
            if (!*p) { if (++p < end) place += 8 * (u32(*p) + 1); continue; }
            for (int k = 0; k < 8; k++, place++) if (*p >> k & 1 && place < shown.size()) shown[place] = 1, many++;
        }
        return true;
    }
};
