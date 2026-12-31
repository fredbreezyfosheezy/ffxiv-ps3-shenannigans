#pragma once
// The sky and the light of a day, from sky.sky and sea.sky as tools/sky.py makes them: one over Thanalan, one over La Noscea. Every number in it is big-endian, as here.
// A row says for one weather and one of 240 steps of a day what the game's own tables say. This works out from it what the
// programs need. Colours in the tables are shares of light. On the screen they are shown by the power of .6, see shown().
// main.cpp draws it.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <vector>
#include "local.h"
#include "pack.h"
#include "rsxutil.h"

struct SkyHead { char magic[4]; u32 size, weathers, steps, row, meshes, textures, at[6]; char names[4][16]; }; // at: rows, meshes, textures, corners, indices, pictures
struct SkyMesh { u32 what, weather, flags, corners; s32 base, bump; u32 vertexAt, indexAt, indices; f32 middle[3], half[3], tint[4], drift[2]; }; // Corners as in pack.h
struct SkyRow {
    f32 high[3], low[3], lowShape[3];                      // The colour high up, and what is added towards the horizon.
    f32 band[3], bandShape[3], bandSide[3];                // A band along the horizon on the side of the sun,
    f32 band2[3], band2Shape[3], band2Side[3];             // and one on the other.
    f32 sunGlow[3], sunWide[3], sunNarrow[3], moonGlow[3], moonWide[3], moonNarrow[3];
    f32 light[3], up[3], down[3];                          // What the sun or the moon gives, and what comes from the sky and from the ground.
    f32 haze[3], hazeShape[4];                             // Its colour. Where it begins, 1 over how far it reaches, how it grows, how much at most.
    f32 stars, sun, moon, cloudLight[3], cloudShade[3];
};
static_assert(sizeof(SkyHead) == 52 + 64 && sizeof(SkyMesh) == 84 && sizeof(SkyRow) == 70 * 4, "sky.py says otherwise");

// The light where one is, as the programs take it.
struct Light { f32 toSun[4], sunlight[4], below[4], rise[4], haze[4], shape[4], west[4], east[4]; };

struct Sky {
    enum { Stars, Moon, Sun, Dalamud, Cloud };
    enum { Fair, Clear, Overcast, Fog };
    // The dome: rows from the horizon up, and one below it.
    enum { Around = 36, Rows = 14, Corners = (Around + 1) * Rows, Indices = Around * (Rows - 1) * 6, Slots = 4 };
    struct Corner { f32 at[3], colour[3]; };
    SkyHead head = {};
    std::vector<u8> tables;
    const SkyMesh *meshes = nullptr;
    const PackTexture *textures = nullptr;
    u32 vertexAt = 0, indexAt = 0, pixelsAt = 0, domeAt[Slots] = {}, domeIndexAt = 0, slot = 0;
    u8 *dome = nullptr;
    // An hour is as long as in Eorzea: 70 minutes are a day. Turned by hand, weather changes in a few seconds.
    f32 hour = 10, clock = 0, change = 1;
    u32 weather = 0, before = 0;
    SkyRow row = {};
    f32 sun[3] = {0, 1, 0}, halo[4] = {}, drawnHour = -1, drawnChange = -1;
    u32 drawnWeather = ~0u;
    struct Region { SkyHead head = {}; std::vector<u8> tables; const SkyMesh *meshes = nullptr; const PackTexture *textures = nullptr; u32 vertexAt = 0, indexAt = 0, pixelsAt = 0; };
    std::vector<Region> others; // All but the one that is over him now
    u32 region = 0;

    explicit operator bool() const { return dome; }
    static f32 shown(f32 light) { return light > 0 ? powf(light, .6f) : 0; }
    static f32 only(f32 v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

    const char *open(const char *path) {
        FILE *f = fopen(path, "rb");
        if (!f) return "is missing";
        const bool more = dome;
        if (more) others.push_back({}), change_(others.back()); // What is there makes room. If the new one is no good, it comes back.
        const char *wrong = read(f);
        fclose(f);
        if (more) { change_(others.back()); if (wrong) others.pop_back(); }
        return wrong;
    }
    void change_(Region &r) { std::swap(head, r.head), tables.swap(r.tables), std::swap(meshes, r.meshes), std::swap(textures, r.textures), std::swap(vertexAt, r.vertexAt), std::swap(indexAt, r.indexAt), std::swap(pixelsAt, r.pixelsAt); }
    // Under which one he is, in the order in which they were opened.
    void over(u32 which) {
        if (which == region || which > others.size()) return;
        if (region) change_(others[region - 1]);
        if (which) change_(others[which - 1]);
        region = which, drawnHour = -1;
    }
    const char *read(FILE *f) {
        if (fread(&head, sizeof head, 1, f) != 1 || memcmp(head.magic, "XSKY", 4)) return "is not a sky for this viewer (tools/sky.py makes it)";
        const u32 first = head.at[3];
        if (head.weathers != 4 || head.steps != 240 || head.row * 4 != sizeof(SkyRow) || first > head.size || head.size - first > 16u << 20 || head.at[4] < first || head.at[5] < head.at[4] || head.at[5] > head.size) return "is damaged";
        const u32 counts[3] = {head.weathers * head.steps, head.meshes, head.textures}, sizes[3] = {sizeof(SkyRow), sizeof(SkyMesh), sizeof(PackTexture)};
        for (int i = 0; i < 3; i++) if (head.at[i] > first || counts[i] > (first - head.at[i]) / sizes[i]) return "is damaged";
        tables.resize(first);
        if (fseek(f, 0, SEEK_SET) || fread(tables.data(), first, 1, f) != 1) return "ends too early";
        meshes = (const SkyMesh *)&tables[head.at[1]], textures = (const PackTexture *)&tables[head.at[2]];
        for (u32 i = 0; i < head.meshes; i++) if (meshes[i].base >= s32(head.textures) || meshes[i].bump >= s32(head.textures) || meshes[i].what > Cloud) return "is damaged";
        const u32 bytes = head.size - first, room = (bytes + 127) & ~127u, own = (Corners * sizeof(Corner) + 127) & ~127u;
        u8 *local = (u8 *)rsxMemalign(128, room + (dome ? 0 : own * Slots + Indices * 2));
        if (!local) return "does not fit into video memory";
        std::vector<u8> all((bytes + 3) & ~3u);
        if (fread(all.data(), bytes, 1, f) != 1) return "ends too early";
        toLocal(local, all.data(), all.size());
        u32 at;
        rsxAddressToOffset(local, &at);
        vertexAt = at, indexAt = at + head.at[4] - first, pixelsAt = at + head.at[5] - first;
        if (dome) return nullptr; // The dome is the same for all.
        dome = local + room;
        for (int i = 0; i < Slots; i++) domeAt[i] = at + room + own * i;
        domeIndexAt = at + room + own * Slots;
        std::vector<u16> index;
        for (int r = 0; r + 1 < Rows; r++) for (int a = 0; a < Around; a++) {
            const int p = r * (Around + 1) + a, q = p + Around + 1;
            for (int k : {p, p + 1, q, p + 1, q + 1, q}) index.push_back(k);
        }
        toLocal(dome + own * Slots, index.data(), index.size() * 2);
        return nullptr;
    }
    const SkyRow &table(u32 weather, u32 step) const { return ((const SkyRow *)&tables[head.at[0]])[weather * head.steps + step % head.steps]; }

    void turn(f32 hours) { hour = fmodf(hour + hours + 24, 24); }
    void next(int by) { // Another weather. When one is still coming, that one is there at once.
        before = weather, weather = (weather + head.weathers + by) % head.weathers, change = 0;
    }
    f32 cover(u32 which) const { return which == weather ? change : which == before ? 1 - change : 0; } // How much of the clouds of a weather is there.

    // What to call before a picture. Seconds go by, and the light follows. camera: the way one looks along the ground and to the right.
    void live(f32 seconds, bool runs) {
        if (runs) turn(seconds * 24 / 4200);
        clock += seconds;
        change = only(change + seconds / 5);
        if (change >= 1) before = weather;
        const f32 t = hour * 10;
        const u32 step = u32(t);
        const f32 part = t - step;
        mix(table(weather, step), table(weather, step + 1), part, row);
        if (change < 1) {
            SkyRow old;
            mix(table(before, step), table(before, step + 1), part, old);
            const f32 k = change * change * (3 - 2 * change);
            mix(old, SkyRow(row), k, row);
        }
        // The sun rises in the east at six, stands half way up in the south at noon and goes round like that. The moon is where it is not.
        const f32 a = (hour - 12) * .2617994f;
        sun[0] = -sinf(a), sun[1] = sun[2] = cosf(a) * .70710678f;
        if (fabsf(drawnHour - hour) > .004f || drawnChange != change || drawnWeather != weather) paint(), drawnHour = hour, drawnChange = change, drawnWeather = weather; // Every second or so.
    }
    static void mix(const SkyRow &a, const SkyRow &b, f32 part, SkyRow &to) {
        const f32 *x = a.high, *y = b.high;
        f32 *z = to.high;
        for (u32 i = 0; i < sizeof(SkyRow) / 4; i++) z[i] = x[i] + (y[i] - x[i]) * part;
    }

    // The colour of the sky there, without the narrow glow round the sun, as a share of light. Its shape is what fits the
    // names in the game's tables and the pictures of the surroundings that come with them, see docs/sky.md.
    void colour(const f32 *way, f32 *to) const {
        const SkyRow &r = row;
        auto shape = [](const f32 *s, f32 v) { const f32 x = only(s[0] * v + s[1]); return x <= 0 ? 0 : x >= 1 ? 1 : powf(x, s[2]); };
        const f32 y = way[1] > 0 ? way[1] : 0, along = way[0] * sun[0] + way[1] * sun[1] + way[2] * sun[2];
        const f32 flat = sqrtf((way[0] * way[0] + way[2] * way[2]) * (sun[0] * sun[0] + sun[2] * sun[2])), side = flat > 1e-4f ? (way[0] * sun[0] + way[2] * sun[2]) / flat : 0;
        const f32 low = shape(r.lowShape, -y), band = shape(r.bandShape, -y) * shape(r.bandSide, -side), band2 = shape(r.band2Shape, -y) * shape(r.band2Side, side);
        const f32 day = shape(r.sunWide, along), night = shape(r.moonWide, -along) + shape(r.moonNarrow, -along) * .5f;
        for (int k = 0; k < 3; k++) {
            f32 c = r.high[k] + r.low[k] * low;
            c += (r.band[k] - c) * band;
            c += (r.band2[k] - c) * band2;
            to[k] = c + r.sunGlow[k] * day + r.moonGlow[k] * night;
        }
    }
    void paint() {
        static const f32 heights[Rows] = {-90, -12, 0, 1.2f, 2.6f, 4.5f, 7, 10.5f, 15, 22, 32, 46, 65, 90};
        std::vector<Corner> corners(Corners);
        const f32 from = atan2f(sun[0], sun[2]);
        for (int r = 0; r < Rows; r++) {
            const f32 h = heights[r] * .0174533f, c = cosf(h), s = sinf(h);
            for (int a = 0; a <= Around; a++) {
                Corner &q = corners[r * (Around + 1) + a];
                const f32 w = from + a * (6.2831853f / Around);
                q.at[0] = sinf(w) * c, q.at[1] = s, q.at[2] = cosf(w) * c;
                if (r < 2) { // Below the horizon there is only haze, and less light the deeper one looks.
                    const f32 flat[3] = {sinf(w), 0, cosf(w)};
                    colour(flat, q.colour);
                    for (int k = 0; k < 3; k++) q.colour[k] = shown(q.colour[k]) * (r ? .3f : 0) + shown(row.haze[k]) * (r ? .5f : .6f);
                    continue;
                }
                colour(q.at, q.colour);
                for (f32 &v : q.colour) v = fminf(1, shown(v));
            }
        }
        slot = (slot + 1) % Slots;
        toLocal(dome + ((sizeof(Corner) * Corners + 127) & ~127u) * slot, corners.data(), sizeof(Corner) * Corners);
        // The narrow glow comes on top of what is on the screen already, so it is as much as it makes there.
        f32 c[3];
        colour(sun, c);
        for (int k = 0; k < 3; k++) halo[k] = fmaxf(0, shown(fminf(1.2f, c[k] + row.sunGlow[k])) - shown(fminf(1.2f, c[k])));
        halo[3] = fmaxf(2, row.sunNarrow[2] * .6f);
    }

    // The light for the programs. The textures of the game are dark by themselves, so all is somewhat brighter than its
    // figures say, and by night a little more, as the game does it too.
    void light(Light &to, const f32 *forward, const f32 *right, f32 across) const {
        const f32 which = hour > 5.8f && hour < 18.2f ? 1 : -1, bright = 1.1f + .65f * only((fabsf(hour - 12) - 5.5f) / 1.5f);
        for (int k = 0; k < 3; k++) {
            const f32 side = (row.up[k] + row.down[k]) * .5f, up = shown(row.up[k]) * bright, down = shown(row.down[k]) * bright;
            to.toSun[k] = sun[k] * which, to.sunlight[k] = (shown(side + row.light[k]) - shown(side)) * bright;
            to.below[k] = down, to.rise[k] = up - down, to.haze[k] = shown(row.haze[k]);
        }
        for (int k = 0; k < 4; k++) to.shape[k] = row.hazeShape[k];
        to.toSun[3] = to.sunlight[3] = to.below[3] = to.rise[3] = to.haze[3] = to.west[3] = to.east[3] = 0;
        for (f32 *edge : {to.west, to.east}) {
            const f32 s = edge == to.west ? -1 / across : 1 / across;
            f32 way[3] = {forward[0] + right[0] * s, 0, forward[2] + right[2] * s};
            const f32 l = 1 / sqrtf(way[0] * way[0] + way[2] * way[2]);
            way[0] *= l, way[2] *= l, way[1] = .03f;
            colour(way, edge);
            for (int k = 0; k < 3; k++) edge[k] = fminf(1, shown(edge[k]));
        }
    }
};
