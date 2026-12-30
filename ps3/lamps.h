#pragma once
// The lamps: how much of their light comes to where, as tools/lamps.cpp has worked it out for the whole map, and the flames one sees.
// The RSX gets what lies around him as a picture: four squares next to each other, each 192 m wide and four points high, one in
// each colour. The topmost of one is the lowest of the next, so lamp.fcg needs only one look. When he has gone on, the picture is
// made anew in the other one of two places.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <vector>
#include <ppu-types.h>
#include <rsx/rsx.h>
#include "local.h"
#include "rsxutil.h"

struct Lamps {
    struct Head { char magic[4]; u32 bricks, flames; f32 cell, high, at[3], colour[3]; u32 always, spare[4]; } head;
    static_assert(sizeof(Head) == 64, "lamps.cpp says otherwise");
    struct Flame { f32 at[3], size; }; // A size below 0 burns by day as well.
    enum { Side = 8, Up = 3, Across = 16, Tiles = 4, Points = Across * Side, Brick = Side * Side * Up }; // Points of a brick, bricks of the picture
    std::vector<u32> keys;
    std::vector<u8> light, steady; // steady: only from those that burn by day, too, if only some do
    std::vector<Flame> flames;
    u32 at[2] = {}, shown = 0, made = 0;
    u8 *local[2] = {};
    s32 corner[3] = {}; // The first brick of the picture that is shown
    bool there = false, on = true;
    f32 much = 0;       // How bright they are now
    f32 mixed = 1, mix = 1; // How much of those that burn only at night is in the picture, and should be

    bool room() { // Once, before any map
        for (int i = 0; i < 2; i++) {
            local[i] = (u8 *)rsxMemalign(128, Points * Tiles * Points * 4);
            if (!local[i]) return false;
            rsxAddressToOffset(local[i], &at[i]);
        }
        return true;
    }
    bool open(const char *path) {
        keys.clear(), light.clear(), steady.clear(), flames.clear(), there = false, much = 0, mix = mixed = 1;
        FILE *f = fopen(path, "rb");
        if (!f || !local[1]) { if (f) fclose(f); return false; }
        bool good = fread(&head, sizeof head, 1, f) == 1 && !memcmp(head.magic, "XZL1", 4) && head.bricks < 1u << 17 && head.flames < 4096 && head.cell > 0 && head.high > 0;
        if (good) {
            keys.resize(head.bricks), light.resize(head.bricks * Brick), steady.resize(head.always == 2 ? light.size() : 0), flames.resize(head.flames);
            good = fread(keys.data(), 4, keys.size(), f) == keys.size() && fread(light.data(), 1, light.size(), f) == light.size() && fread(steady.data(), 1, steady.size(), f) == steady.size() && fread(flames.data(), sizeof(Flame), flames.size(), f) == flames.size();
        }
        fclose(f);
        if (!good) keys.clear(), light.clear(), steady.clear(), flames.clear();
        return good;
    }
    // From dusk to dawn, or always.
    static f32 lit(f32 hour) { auto soft = [](f32 t) { t = fmaxf(0, fminf(1, t)); return t * t * (3 - 2 * t); }; return fmaxf(soft((hour - 17.2f) / 1.3f), 1 - soft((hour - 5.4f) / 1.1f)); }
    void burn(f32 hour) { much = !on || keys.empty() ? 0 : head.always ? 1 : lit(hour), mix = head.always == 2 ? lit(hour) : 1; }
    f32 of(const Flame &f) const { return head.always != 2 || f.size < 0 ? much : much * mix; }
    // Before a picture is begun. True if there is light of lamps in it.
    bool live(const f32 *middle, f32 hour) {
        burn(hour);
        if (much < .004f) return false;
        const f32 wide = head.cell * Side, tall = head.high * Up, b[3] = {(middle[0] - head.at[0]) / wide, (middle[1] - head.at[1]) / tall, (middle[2] - head.at[2]) / wide};
        // It is made anew when he is two bricks away from its middle, or goes up or down a floor.
        const bool other = mix != mixed && (fabsf(mix - mixed) > .06f || mix <= 0 || mix >= 1); // Dusk and dawn come in steps.
        if (!there || other || fabsf(b[0] - corner[0] - Across / 2) > 2 || fabsf(b[2] - corner[2] - Across / 2) > 2 || b[1] - corner[1] < .6f || b[1] - corner[1] > 2.4f) {
            corner[0] = int(floorf(b[0] + .5f)) - Across / 2, corner[1] = int(floorf(b[1])) - 1, corner[2] = int(floorf(b[2] + .5f)) - Across / 2;
            mixed = mix, make(), there = true;
        }
        return any;
    }
    // What carries a place, given as right, up and ahead of the eye before they are divided, into the picture: see map.vcg.
    void row(int k, const f32 *eye, const f32 *right, const f32 *up, const f32 *forward, f32 across, f32 tall, f32 *to) const {
        const f32 one = 1 / (k == 1 ? head.high * Up : head.cell * Points), first = head.at[k] + corner[k] * (k == 1 ? head.high * Up : head.cell * Side);
        to[0] = right[k] / across * one, to[1] = up[k] / tall * one, to[2] = forward[k] * one, to[3] = (eye[k] - first) * one;
    }

private:
    bool any = false;
    const u8 *brick(s32 x, s32 y, s32 z) const {
        if (x < 0 || y < 0 || z < 0 || x > 4095 || y > 255 || z > 4095) return nullptr;
        const u32 key = u32(y) << 24 | u32(z) << 12 | u32(x);
        const auto i = std::lower_bound(keys.begin(), keys.end(), key);
        return i != keys.end() && *i == key ? &light[(i - keys.begin()) * Brick] : nullptr;
    }
    void make() {
        static u8 picture[Points][Points * Tiles][4] __attribute__((aligned(16)));
        const s32 part = s32(mixed * 256 + .5f);
        auto shows = [&](const u8 *p) -> u8 { if (part >= 256) return *p; const s32 own = steady[p - light.data()]; return own + ((s32(*p) - own) * part >> 8); };
        memset(picture, 0, sizeof picture), any = false;
        for (s32 t = 0; t < Tiles; t++) for (s32 bz = 0; bz < Across; bz++) for (s32 bx = 0; bx < Across; bx++) {
            const u8 *low = brick(corner[0] + bx, corner[1] + t, corner[2] + bz), *over = brick(corner[0] + bx, corner[1] + t + 1, corner[2] + bz);
            if (!low && !over) continue;
            any = true;
            for (u32 z = 0; z < Side; z++) for (u32 x = 0; x < Side; x++) {
                const u32 px = bx * Side + x, i = (z * Side + x) * Up;
                if (px == 0 || px == Points - 1) continue; // Its left and right rims stay dark, and beyond them it is dark as well.
                u8 *p = picture[bz * Side + z][t * Points + px]; // Alpha comes first, then red, green and blue: they are the 4th, 1st, 2nd and 3rd upwards.
                if (low) p[1] = shows(low + i), p[2] = shows(low + i + 1), p[3] = shows(low + i + 2);
                if (over) p[0] = shows(over + i);
            }
        }
        shown ^= 1, made++;
        toLocal(local[shown], picture, sizeof picture);
    }
};
