#pragma once
// Characters of FINAL FANTASY XIV 1.23b that walk on the ground of a map. tools/chara.py makes hero.chr, tools/ground.cpp
// the .ground of a map. The motions in it are the game's own files, read here as the console will have to read hundreds.
// The main processor bends the bodies, because the RSX has more than enough to do with the scenery. The Cast is everybody
// in hero.chr. A Body is there once for all who look like that, a Person is one of them, Poses is the room for the bent
// bodies, and a Crowd is people with a will of their own. Beasts and weapons are bodies like all others, out of fight.chr.
#include "travel.h"
#include "acts.h"
#include "equipment.h"
#include <malloc.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <vector>
#include <rsx/rsx.h>
#include "local.h"
#include "pack.h"
#include "walls.h"
#include "wardrobe.h"

typedef float V4 __attribute__((vector_size(16)));
typedef int V4i __attribute__((vector_size(16)));
static inline V4 all(V4 v, const int i) { return i == 0 ? __builtin_shuffle(v, (V4i){0, 0, 0, 0}) : i == 1 ? __builtin_shuffle(v, (V4i){1, 1, 1, 1}) : i == 2 ? __builtin_shuffle(v, (V4i){2, 2, 2, 2}) : __builtin_shuffle(v, (V4i){3, 3, 3, 3}); }

struct Ground {
    struct Head { char magic[4]; u16 wide, deep; f32 cell, x, z, lowest, unit, stand[4]; u32 spare[5]; } head;
    std::vector<u16> cells;
    mutable Walls walls; // The same in full, for him. Without them he keeps to the cells, as the others do.
    static_assert(sizeof(Head) == 64, "ground.cpp says otherwise");
    bool open(const char *path) {
        cells.clear();
        FILE *f = fopen(path, "rb");
        if (!f) return false;
        if (fread(&head, sizeof head, 1, f) == 1 && !memcmp(head.magic, "XZG1", 4) && head.wide > 1 && head.deep > 1 && head.cell > 0) {
            cells.resize(u32(head.wide) * head.deep);
            if (fread(cells.data(), 2, cells.size(), f) != cells.size()) cells.clear();
        }
        fclose(f);
        return !cells.empty();
    }
    bool cell(int x, int z, float &y) const {
        if (x < 0 || z < 0 || x >= head.wide || z >= head.deep) return false;
        const u16 v = cells[u32(z) * head.wide + x];
        y = head.lowest + v * head.unit;
        return v != 65535;
    }
    // How high the ground is, even between the middles of four cells. False where one cannot stand.
    bool at(float px, float pz, float &y) const {
        if (cells.empty()) return false;
        const float x = (px - head.x) / head.cell, z = (pz - head.z) / head.cell;
        float own;
        if (!cell(int(floorf(x)), int(floorf(z)), own)) return false;
        const int cx = int(floorf(x - .5f)), cz = int(floorf(z - .5f));
        const float fx = x - .5f - cx, fz = z - .5f - cz;
        y = 0;
        for (int i = 0; i < 4; i++) {
            float h;
            if (!cell(cx + (i & 1), cz + (i >> 1), h) || fabsf(h - own) > .7f) h = own;
            y += h * (i & 1 ? fx : 1 - fx) * (i >> 1 ? fz : 1 - fz);
        }
        return true;
    }
    // How high it is next to a place that is not for walking, for what is over there: the nearest cell within 2 m.
    bool about(float px, float pz, float &y) const {
        if (at(px, pz, y)) return true;
        if (cells.empty()) return false;
        const int x = int(floorf((px - head.x) / head.cell)), z = int(floorf((pz - head.z) / head.cell)), far = int(ceilf(2 / head.cell));
        for (int r = 1; r <= far; r++) for (int i = -r; i <= r; i++) if (cell(x + i, z - r, y) || cell(x + i, z + r, y) || cell(x - r, z + i, y) || cell(x + r, z + i, y)) return true;
        return false;
    }
    // The same for one floor of several, the one next to a height.
    bool under(float px, float pz, float from, float &y) const { return walls ? walls.floor(px, pz, from, Walls::Up, Walls::Down, y) : at(px, pz, y); }
};

static inline u32 le32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | u32(p[3]) << 24; }
static inline u32 be32(const u8 *p) { return u32(p[0]) << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static inline u16 be16(const u8 *p) { return u16(p[0] << 8 | p[1]); }
static inline float bef(const u8 *p) { const u32 v = be32(p); float f; memcpy(&f, &v, 4); return f; }
static inline float lef(const u8 *p) { const u32 v = le32(p); float f; memcpy(&f, &v, 4); return f; }

enum { Joints = 160 };
struct Pose { float turn[Joints][4], moved[Joints][3], scale[Joints][3]; };

struct Clip {
    struct Turn { float frame, q[4]; };
    struct Step { float frame, value; };
    struct Channel { u16 joint, lane; u32 first, end; }; // lane: 0 to 2 moved, 3 to 5 scale
    std::vector<Turn> turns;
    std::vector<Step> steps;
    std::vector<Channel> turning, moving;
    float length = 0;

    // 48 bits: the frame within its 32, signs, and three angles worth of numbers.
    static void key(const u8 *p, u32 group, Turn &t) {
        const unsigned long long v = (unsigned long long)be16(p) << 32 | be32(p + 2);
        const double a = (v & 0x1ffff) / 131071., w = 1 - a * a, s = sqrt(fmax(0, 1 - w * w));
        const u32 m = v >> 17 & 0x3fffff;
        u32 i = u32(sqrt(double(m)));
        while (i * i > m) i--;
        while ((i + 1) * (i + 1) <= m) i++;
        const double b = (1 - i / 2047.) * M_PI / 2, c = i ? M_PI / 2 * (m - i * i) / (2. * i) : 0;
        double q[4] = {cos(c) * cos(b) * s, sin(b) * s, sin(c) * cos(b) * s, w};
        for (int k = 0; k < 3; k++) if (v >> (41 - k) & 1) q[k] = -q[k];
        t.frame = group * 32 + (v >> 43 & 31);
        for (int k = 0; k < 4; k++) t.q[k] = v >> 42 & 1 ? -q[k] : q[k];
    }

    // A SEDBmtb file. Its tables are little-endian, the channels in SpuBinary big-endian.
    bool open(const u8 *d, u32 size, u32 joints) {
        if (size < 128 || memcmp(d, "SEDBmtb", 8)) return false;
        const u32 tables = d[14] | d[15] << 8, count = le32(d + tables);
        const u8 *names = d + tables + 4 + 4 * count, *header = nullptr, *blob = nullptr;
        for (u32 i = 0; i < count; i++) {
            const u32 section = le32(d + tables + 4 + 4 * i), name = le32(d + section);
            if (section + 48 > size || name >= le32(names)) return false;
            const char *text = (const char *)d + le32(names + 4 + 4 * name);
            if (!strcmp(text, "Header")) header = d + section + 16;
            if (!strcmp(text, "SpuBinary")) blob = d + section + 32;
        }
        if (!header || !blob) return false;
        length = lef(header + 4);
        for (u32 pair = 0; pair < blob[0]; pair++) {
            const u32 where = be32(blob + 16 + 8 * pair), many = be32(blob + 20 + 8 * pair);
            for (u32 k = 0; k < many; k++) {
                const u8 *track = blob + where + 8 * k, *c = blob + be32(track);
                for (u32 left = track[6] + 1; left; left--) {
                    if (c < d || c + 16 > d + size) return false;
                    const u32 joint = be16(c), kind = c[3], n = be16(c + 4);
                    Channel channel = {u16(joint), 0, 0, 0};
                    if (kind < 2) {
                        const u32 groups = n & 0xff7f;
                        const u8 *q = c + 8 + ((groups + 3) & ~3u);
                        if (!(n & 0x80)) return false;
                        channel.first = turns.size();
                        for (u32 g = 0; g < groups; g++) for (u32 i = c[8 + g]; i; i--, q += 6) {
                            if (q + 6 > d + size) return false;
                            Turn t;
                            key(q, g, t);
                            turns.push_back(t);
                        }
                        channel.end = turns.size();
                        if (channel.end > channel.first && joint < joints) turning.push_back(channel);
                        c = q;
                        continue;
                    }
                    channel.first = steps.size();
                    if (kind >= 4 && kind <= 9) {
                        const float base = bef(c + 8), reach = bef(c + 12);
                        const u32 segments = n & 0x7fff, wide = n >> 15;
                        const u8 *q = c + 16 + segments;
                        for (u32 g = 0; g < segments; g++) {
                            const u32 have = c[16 + g];
                            if (q + 3 * have > d + size) return false;
                            for (u32 i = 0; i < have; i++) {
                                const u32 v = wide ? be16(q + have + 2 * i) : q[have + i];
                                const float share = wide ? (v & 0x7fff) / 32767.f : (v & 0x7f) / 127.f;
                                steps.push_back({float(255 * g + q[i]), base + reach * (v >> (wide ? 15 : 7) ? -share : share)});
                            }
                            q += have * (wide ? 3 : 2);
                        }
                        channel.lane = kind - 4;
                        c = blob + ((q - blob + 3) & ~3);
                    } else if (kind >= 11 && kind <= 16) {
                        steps.push_back({0, bef(c + 8)});
                        channel.lane = kind - 11;
                        c += 12;
                    } else return false;
                    channel.end = steps.size();
                    if (channel.end > channel.first && joint < joints) moving.push_back(channel);
                }
            }
        }
        return length > 0 && !turning.empty();
    }

    template <class T> static float around(const std::vector<T> &keys, const Channel &c, float frame, const T *&a, const T *&b) {
        const T *first = &keys[c.first], *end = &keys[0] + c.end;
        b = std::upper_bound(first, end, frame, [](float f, const T &k) { return f < k.frame; });
        if (b == first) return a = b, 0;
        a = b - 1;
        if (b == end) return b = a, 0;
        return (frame - a->frame) / (b->frame - a->frame);
    }
    // Only these channels, which are those of the joints that matter.
    void apply(float frame, Pose &p, const std::vector<Channel> &turning, const std::vector<Channel> &moving) const {
        for (const Channel &c : turning) {
            const Turn *a, *b;
            const float t = around(turns, c, frame, a, b);
            float d = 0, u = 1 - t, v = t;
            for (int k = 0; k < 4; k++) d += a->q[k] * b->q[k];
            const float side = d < 0 ? -1 : 1;
            d *= side;
            if (d < .999f) { const float h = acosf(d), s = 1 / sinf(h); u = sinf(u * h) * s, v = sinf(v * h) * s; }
            for (int k = 0; k < 4; k++) p.turn[c.joint][k] = side * u * a->q[k] + v * b->q[k];
        }
        for (const Channel &c : moving) {
            const Step *a, *b;
            const float t = around(steps, c, frame, a, b);
            (c.lane < 3 ? p.moved : p.scale)[c.joint][c.lane % 3] = a->value + (b->value - a->value) * t;
        }
    }
};

struct Person;
static inline void turned(float (&rows)[3][3], const float *axis, float angle) { // Three rows, round an axis of length 1
    const float c = cosf(angle), s = sinf(angle);
    for (auto &r : rows) {
        const float along = (r[0] * axis[0] + r[1] * axis[1] + r[2] * axis[2]) * (1 - c), x = r[0], y = r[1], z = r[2];
        r[0] = x * c + (axis[1] * z - axis[2] * y) * s + axis[0] * along, r[1] = y * c + (axis[2] * x - axis[0] * z) * s + axis[1] * along, r[2] = z * c + (axis[0] * y - axis[1] * x) * s + axis[2] * along;
    }
}
// What one can put on and take off. The same order as SLOTS in tools/chara.py.
enum Slot { Cap, Coat, Gloves, Trousers, Boots, Belt, Slots, Dressed = (1 << Slots) - 1 };
struct Body {
    struct Head { char magic[4]; u32 joints, textures, meshes, corners, indices, motions, levels, at[10], size; u32 spare[13]; } head;
    struct Joint { s32 parent; f32 moved[3], turn[4], scale[3]; u32 role; };
    struct Mesh { // Bumps and shine follow the texture, if the level has them.
        u16 flags, limit, texture, part; u32 first, indices; // In the file there is more above the part, see wardrobe.h
        u32 with() const { return flags >> 4 & Dressed; }     // Only there while all of these are worn,
        u32 without() const { return flags >> 10 & Dressed; } // and while none of those is.
        bool shows(u32 worn) const { return !(with() & ~worn) && !(without() & worn); }
    };
    struct Corner { f32 at[3]; s8 normal[4]; u8 joint[4], weight[4]; s8 up[4]; }; // up: up the picture, and the side of its width
    struct Motion { char name[24]; u32 at, size; };
    struct Level { u32 mesh, meshes, corner, corners; f32 off; u32 bumps, spare[2]; }; // The full body, and simpler ones for the distance
    static_assert(sizeof(Head) == 128 && sizeof(Joint) == 48 && sizeof(Mesh) == 16 && sizeof(Corner) == 28 && sizeof(Motion) == 32 && sizeof(Level) == 32, "chara.py says otherwise");
    // The first six go on and on, the others are played once.
    // Everybody can do these, and who carries a weapon has a second set of them, for when it is in the hand.
    enum { Peace, Battle, Manners };
    enum { Stand, Walk, Run, StrafeL, StrafeR, Retreat, Loops, WalkStart = Loops, RunStart, WalkStopL, WalkStopR, RunStopL, RunStopR, TurnL, TurnR, TurnBackL, TurnBackR, Clips, Levels = 4, Look = 12, Parts = 6 };
    // What a joint is for, as in ROLES of chara.py. Those up to Cloth swing by themselves.
    // What is done once, over whatever the legs do. The second half of an act, if it has one, stands behind all the first ones.
    enum Act { Draw, Sheathe, Hit1, Hit2, Hit3, Slash, Thrust, Able, Hurt, HurtBack, HurtLeft, HurtRight, Fall, Cheer, Boon, Guard, ShortCast, LongCast, Parry, Acts };
    static const char *actName(int a) { static const char *const all[Acts] = {"draw", "sheathe", "hit1", "hit2", "hit3", "slash", "thrust", "able", "hurt", "back", "left", "right", "fall", "cheer", "boon", "guard", "shortcast", "longcast", "parry"}; return all[a]; }
    enum Role { Plain, Hair, Tail, Ornament, Ear, Pouch, Cloth, Root, Chest, Neck, Head, FootL, FootR, Roles };
    // How it swings, each sixtieth of a second: how much it is drawn back to where the motion has it, how much of its speed is left,
    // how much of its weight it feels, and how far it gets at most (the cosine). The game has springs of its own for all of this, one
    // file for every hair, hat and skeleton (SEDBPHB). They name the same joints. The numbers here are ours.
    struct Spring { float back, keep, weight, most; };
    static const Spring &spring(u32 role) {
        static const Spring all[] = {{1, 0, 0, 1}, {.085f, .90f, .30f, .84f}, {.040f, .925f, .10f, .80f}, {.050f, .93f, .35f, .76f}, {.22f, .82f, 0, .96f}, {.11f, .88f, .30f, .94f}, {.13f, .86f, .25f, .955f}};
        return all[role <= Cloth ? role : 0];
    }
    struct Swing { float tip[3], length; u32 role; }; // Where it ends, as the joint sees it
    std::vector<Swing> swings;
    std::vector<s16> swingOf; // Of a joint, or -1
    // Where his toes are, seen from him, for every frame of a motion: what stands on the ground stays there, and so they say how fast he
    // is. Of standing there is only the first frame, and of turning round none.
    struct Soles { float x[2], y[2], z[2], heel[2]; }; // heel: how high the ankle is
    struct Move { Clip clip; std::vector<Clip::Channel> turning[Levels], moving[Levels]; explicit operator bool() const { return clip.length > 0; } }; // And which of its channels a level needs
    struct Manner {
    Move moves[Clips];
    std::vector<Soles> soles[Clips];
    std::vector<float> pace[Clips]; // How fast he is by them, metres a second, in a motion that is played once. While he is in the air it goes from what was to what comes.
    float rest = 0, raised = 0, way[Loops] = {0, 2, 5, 2, 2, 2}; // How high both are when he stands, and metres a second in the motions that go on and on
    float length(int c) const { return moves[c].clip.length; }
    Soles soled(int c, float frame) const {
        const std::vector<Soles> &all = soles[c].empty() ? soles[Stand] : soles[c];
        if (all.empty()) return {}; // Sea puks and yarzons change stance on the first hit without any foot samples.
        const u32 n = all.size(), f = std::min(u32(fmaxf(0, frame)), n - 1), g = c < Loops ? (f + 1) % n : std::min(f + 1, n - 1);
        const float t = fmaxf(0, fminf(1, frame - f));
        Soles s = all[f];
        for (int i = 0; i < 2; i++) s.x[i] += (all[g].x[i] - s.x[i]) * t, s.y[i] += (all[g].y[i] - s.y[i]) * t, s.z[i] += (all[g].z[i] - s.z[i]) * t, s.heel[i] += (all[g].heel[i] - s.heel[i]) * t;
        return s;
    }
    // How firmly a foot stands from one moment to the next: the whole of it, or only the toes, or not at all, which is so too if it swings forward.
    float firm(const Soles &a, const Soles &b, int i, float seconds) const {
        auto low = [](float y, float by) { return fmaxf(0, fminf(1, 1 - y / by)); };
        return low(fmaxf(a.y[i], b.y[i]) - rest - .006f, .02f) * (.15f + .85f * low(fmaxf(a.heel[i], b.heel[i]) - raised - .006f, .03f)) * fmaxf(0, fminf(1, 1.2f + 4 * (a.z[i] - b.z[i]) / fmaxf(seconds, .001f)));
    }
    } manners[Manners];
    Move acts[2 * Acts];
    s32 hand = -1, support = -1, back_ = -1;      // The joints of the hand behind, of the one that carries the weapon, and of the back. None without a second manner.
    s32 hip = -1;                   // Where a sword hangs, if he has learned to use one
    u32 wields = 0;                 // Which of the sets in fight.chr he has learned
    Grip gripFrames[Equipment::Slots];
    float hung[4][3] = {}, slung[4][3] = {}, long_ = 1; // How it hangs on the back and at the hip, as rows, and how large it is for these people
    std::vector<u8> arms;           // Of a joint: whether it belongs to the arms, the chest or the head

    bool ready = false;
    std::vector<Joint> joints;
    std::vector<Mesh> meshes;
    std::vector<PackTexture> textures;
    std::vector<Level> levels;
    struct Made { V4 at, normal, up; } *made = nullptr; // Where the corners were made, x y z spread by all().
    std::vector<u32> joint, weight;                     // Four bytes each, as in the file.
    struct Kept { std::vector<u8> joints; std::vector<bool> used; } kept[Levels]; // What a level needs of the skeleton
    V4 (*back)[4] = nullptr;
    u32 lookAt[Levels] = {}, indexAt = 0, pixelsAt = 0;
    float tall = 1.76f, wide = .65f; // Metres
    float round = .4f; // How far it reaches from its middle, any way. A goat is long, so wide does not say.
    u32 wardrobe = 0;                // What he can take off, one bit a slot. Most people in hero.chr are made in one piece.
    u32 owns = 0;                    // For which slots he has a second thing. Then the finest body is only what shows of him now:
    u32 worn = Dressed, second = 0;  // what he has on, and where it is the second. Everybody else with his body has to do with the simpler ones.
    Level whole = {};                // The finest body as it is in the file
    u8 *looksTo = nullptr, *indexTo = nullptr;
    // To work with, the same for all: the joints as they are now, and the bent corners on their way to the RSX.
    struct Bench { V4 bend[Joints][4], share[256], *stage; u32 room; unsigned long long spent[4]; }; // spent: ticks for motions, joints, corners and sending, 79.8 million a second
    static Bench bench;

    // Of a bent corner, in bytes: place and normal, and the way up the picture where there are bumps.
    u32 stride(u32 l) const { return levels[l].bumps ? 48 : 32; }
    u32 room(u32 l) const { return stride(l) * (levels[l].corners + 4); } // Four more for the shadow.
    u32 rooms(u32 l) const { return l || !owns ? room(l) : stride(l) * (head.spare[0] + 4); } // Whatever he puts on

    u32 begins = 0; // Where it does in the file
    bool read(FILE *f, u32 i, void *to, u32 bytes) { return !bytes || (head.at[i] + bytes <= head.size && !fseek(f, begins + head.at[i], SEEK_SET) && fread(to, bytes, 1, f) == 1); }
    const char *load(FILE *f, u32 at, u32 pixels, u32 pixelBytes) {
        begins = at, pixelsAt = pixels;
        if (fseek(f, at, SEEK_SET) || fread(&head, sizeof head, 1, f) != 1 || memcmp(head.magic, "XCH4", 4)) return "is not a character for this viewer (tools/maps.py makes it anew)";
        if (head.joints > Joints || !head.corners || head.corners > 65000 || head.indices > 1 << 20 || head.textures > 96 || head.meshes > 256 || !head.levels || head.levels > Levels || head.size > 64u << 20) return "is damaged";
        joints.resize(head.joints), textures.resize(head.textures), meshes.resize(head.meshes), levels.resize(head.levels);
        std::vector<Corner> corners(head.corners);
        std::vector<f32> columns(12 * head.joints);
        std::vector<Motion> motions(head.motions + 1);
        if (!read(f, 0, joints.data(), 48 * head.joints) || !read(f, 1, columns.data(), 48 * head.joints) || !read(f, 2, textures.data(), 16 * head.textures) ||
            !read(f, 3, meshes.data(), 16 * head.meshes) || !read(f, 4, corners.data(), 28 * head.corners) || !read(f, 7, motions.data(), 32 * head.motions) ||
            !read(f, 9, levels.data(), 32 * head.levels)) return "ends too early";
        for (u32 i = 0; i < head.joints; i++) if (joints[i].parent >= s32(i)) return "is damaged";
        for (const PackTexture &t : textures) if (t.at > pixelBytes || t.size > pixelBytes - t.at || (t.at & 127)) return "is damaged";
        u32 most = 0;
        for (const Level &l : levels) {
            if (l.mesh > head.meshes || l.meshes > head.meshes - l.mesh || l.corner > head.corners || l.corners > head.corners - l.corner) return "is damaged";
            for (u32 i = l.mesh; i < l.mesh + l.meshes; i++) if (meshes[i].texture + (l.bumps ? 2u : 0u) >= head.textures || meshes[i].first > head.indices || meshes[i].indices > head.indices - meshes[i].first || (meshes[i].part & 15) >= Parts) return "is damaged";
            most = std::max(most, l.corners);
        }
        for (Mesh &m : meshes) wardrobe |= m.with() | m.without(), owns |= Wardrobe::second(m.part), m.part &= 15;
        whole = levels[0];
        if (owns && (whole.mesh || whole.corner || !head.spare[0] || head.spare[0] > whole.corners)) return "is damaged";
        std::vector<u8> clip(head.at[9] - head.at[8]);
        if (!read(f, 8, clip.data(), clip.size())) return "ends too early";
        {
            std::vector<f32> far(head.corners);
            for (u32 i = 0; i < head.corners; i++) far[i] = hypotf(corners[i].at[0], corners[i].at[2]);
            const auto most = far.begin() + 97 * (head.corners - 1) / 100; // Without the last tip of a horn
            std::nth_element(far.begin(), most, far.end()), round = *most;
        }
        made = (Made *)memalign(16, sizeof(Made) * head.corners);
        back = (V4 (*)[4])memalign(16, 64 * Joints);
        if (48 * (most + 4) > bench.room) free(bench.stage), bench.room = 48 * (most + 4), bench.stage = (V4 *)memalign(16, bench.room);
        if (!made || !back || !bench.stage) return "does not fit into memory";
        joint.resize(head.corners), weight.resize(head.corners);
        for (u32 i = 0; i < head.corners; i++) {
            for (int k = 0; k < 4; k++) if (corners[i].joint[k] >= head.joints) return "is damaged";
            make(i, corners[i]);
        }
        for (u32 l = 0; l < head.levels; l++) { // The joints that hold corners, and those they hang on.
            bool used[Joints] = {};
            for (u32 i = levels[l].corner; i < levels[l].corner + levels[l].corners; i++) for (int k = 0; k < 4; k++) if (corners[i].weight[k]) used[corners[i].joint[k]] = true;
            for (u32 j = head.joints; j--;) if (used[j] && joints[j].parent >= 0) used[joints[j].parent] = true;
            for (u32 j = 0; j < head.joints; j++) if (used[j]) kept[l].joints.push_back(j);
            kept[l].used.assign(used, used + head.joints);
        }
        if (!learn(motions.data(), head.motions, clip.data(), clip.size(), head.levels)) return "has a motion that cannot be read";
        if (head.motions) for (int c = 0; c <= Run; c++) if (!manners[Peace].moves[c]) return "has a motion that cannot be read";
        for (u32 j = 0; j < head.joints; j++) for (int r = 0; r < 4; r++) back[j][r] = (V4){columns[12 * j + r], columns[12 * j + 4 + r], columns[12 * j + 8 + r], r == 3 ? 1.f : 0.f};
        for (int i = 0; i < 256; i++) { const float w = i / 255.f; bench.share[i] = (V4){w, w, w, w}; }
        swinging(corners);
        for (Manner &m : manners) feet(m);

        // For the RSX, once: how the corners look, and the indices.
        const u32 list = 2 * (head.indices + 6 * head.levels);
        auto up = [](u32 v) { return (v + 127) & ~127u; };
        u32 looks = 0;
        for (const Level &l : levels) looks += up(Look * (l.corners + 4));
        u8 *local = (u8 *)rsxMemalign(128, looks + up(list));
        if (!local) return "does not fit into video memory";
        u32 begin;
        rsxAddressToOffset(local, &begin);
        std::vector<u8> part;
        u32 to = 0;
        looksTo = local, indexTo = local + looks;
        auto keep = [&](u32 &where) { toLocal(local + to, part.data(), part.size()), where = begin + to, to += up(part.size()); };
        std::vector<u8> look(Look * head.corners);
        if (!read(f, 5, look.data(), look.size())) return "ends too early";
        for (u32 l = 0; l < head.levels; l++) {
            const u32 n = levels[l].corners;
            part.assign(Look * (n + 4), 0);
            memcpy(part.data(), &look[Look * levels[l].corner], Look * n);
            shaded(&part[Look * n]);
            keep(lookAt[l]);
        }
        part.resize(list);
        if (!read(f, 6, part.data(), 2 * head.indices)) return "ends too early";
        u16 *index = (u16 *)part.data();
        for (const Level &l : levels) for (u32 m = l.mesh; m < l.mesh + l.meshes; m++) for (u32 i = meshes[m].first; i < meshes[m].first + meshes[m].indices; i++) if (index[i] >= l.corners) return "is damaged";
        squares(index + head.indices);
        keep(indexAt);
        if (owns) if (const char *wrong = dress(f)) return wrong;
        ready = true;
        return nullptr;
    }
    void make(u32 i, const Corner &c) {
        made[i].at = (V4){c.at[0], c.at[1], c.at[2], 1};
        made[i].normal = (V4){c.normal[0] / 254.f, c.normal[1] / 254.f, c.normal[2] / 254.f, 0}; // Half as long, for the shader.
        made[i].up = (V4){c.up[0] / 254.f, c.up[1] / 254.f, c.up[2] / 254.f, c.up[3] < 0 ? 0.f : 1.f};
        memcpy(&joint[i], c.joint, 4), memcpy(&weight[i], c.weight, 4);
    }
    void shaded(u8 *four) const { // The shadow: black, thinning out to the edge.
        for (u32 i = 0; i < 4; i++) {
            const u16 one = 0x3c00, uv[4] = {u16(i & 1 ? one : 0), u16(i & 2 ? one : 0), 0, 0};
            const u8 black[4] = {0, 0, 0, 255};
            memcpy(four + Look * i, black, 4), memcpy(four + Look * i + 4, uv, 8);
        }
    }
    void squares(u16 *to) const { // Its two triangles for every level
        static const u8 square[6] = {0, 2, 1, 1, 2, 3};
        for (u32 l = 0; l < head.levels; l++) for (int i = 0; i < 6; i++) to[6 * l + i] = levels[l].corners + square[i];
    }
    // Puts on what `worn` and `second` say. It goes where the last clothes were, so the chip must be done with those, and nothing changes before all of it is read.
    const char *dress(FILE *f) {
        struct Looked { u8 is[Look]; };
        std::vector<Mesh> some(whole.meshes);
        std::vector<Corner> corners(whole.corners);
        std::vector<Looked> looks(whole.corners + 4);
        if (!read(f, 3, some.data(), 16 * whole.meshes) || !read(f, 4, corners.data(), 28 * whole.corners) || !read(f, 5, looks.data(), Look * whole.corners)) return "ends too early";
        u32 list = 0;
        for (const Mesh &m : some) list = std::max(list, m.first + m.indices);
        // Up to a whole number of words: what comes behind his belongs to the next level and is written as it was.
        list = std::min((list + 3) & ~3u, head.indices);
        const u32 from = head.indices & ~3u; // The same for the squares at the end
        std::vector<u16> index(list), tail(head.indices - from + 6 * head.levels);
        if (!read(f, 6, index.data(), 2 * list) || (head.indices > from && (fseek(f, begins + head.at[6] + 2 * from, SEEK_SET) || fread(tail.data(), 2 * (head.indices - from), 1, f) != 1))) return "ends too early";
        const int n = Wardrobe::keep(some, corners, looks, index, worn, second);
        if (n <= 0 || u32(n) > head.spare[0]) return "is damaged";
        for (int i = 0; i < n; i++) make(i, corners[i]);
        meshes.erase(meshes.begin(), meshes.begin() + levels[0].meshes), meshes.insert(meshes.begin(), some.begin(), some.end());
        for (u32 l = 1; l < head.levels; l++) levels[l].mesh += some.size() - levels[0].meshes;
        levels[0].meshes = some.size(), levels[0].corners = n;
        shaded(looks[n].is), squares(tail.data() + head.indices - from);
        toLocal(looksTo, looks.data(), Look * (n + 4)), toLocal(indexTo, index.data(), 2 * list), toLocal(indexTo + 2 * from, tail.data(), 2 * tail.size());
        swings.clear(), swinging(corners);
        return nullptr;
    }

    // Motions by their names: as the game calls them for peace, with '=' before that for battle, and with '!' for an act.
    static const char *motionName(int c) {
        static const char *const names[Clips] = {"cbnm_id0", "cbnm_01f_lp0", "cbnm_02f_lp0", "cbbm_03l_lp0", "cbbm_03r_lp0", "cbbm_03b_lp0", "cbnm_01f_f_ls", "cbnm_02f_f_ls", "cbnm_01f_stp_ls", "cbnm_01f_stp_rs", "cbnm_02f_stp_ls", "cbnm_02f_stp_rs",
                                                 "cbnm_trn_l", "cbnm_trn_r", "cbnm_trn_bl", "cbnm_trn_br"};
        return names[c];
    }
    bool learn(const Motion *all, u32 count, const u8 *data, u32 size, u32 upTo) { // upTo: for how many levels
        for (const Motion *m = all; m < all + count; m++) {
            Move *to = nullptr;
            char name[25] = {};
            memcpy(name, m->name, 24);
            const size_t n = strlen(name);
            if (*name == '!') { for (int a = 0; a < Acts; a++) for (int more = 0; more < 2; more++) if (n == strlen(actName(a)) + 1 + more && !strncmp(name + 1, actName(a), n - 1 - more) && (!more || name[n - 1] == '+')) to = &acts[a + more * Acts]; }
            else for (int c = 0; c < Clips; c++) if (!strcmp(name + (*name == '='), motionName(c))) to = &manners[*name == '=' ? Battle : Peace].moves[c];
            if (!to) continue;
            if (m->at > size || m->size > size - m->at || !to->clip.open(data + m->at, m->size, head.joints)) return false;
            for (u32 l = 0; l < upTo; l++) {
                for (const Clip::Channel &x : to->clip.turning) if (kept[l].used[x.joint]) to->turning[l].push_back(x);
                for (const Clip::Channel &x : to->clip.moving) if (kept[l].used[x.joint]) to->moving[l].push_back(x);
            }
        }
        return true;
    }
    // What he has to know to carry a weapon and to fight with it, out of fight.chr. For the full body alone, as only he has that.
    struct Arms { u32 at, size, motions, hand, back, arm; f32 large; u32 support; f32 hung[3][4]; u32 spare[12]; };
    struct Hold { u32 hip; f32 slung[3][4]; u8 draw[2], sheathe[2]; u32 spare[2]; }; // For a set with something at the hip
    bool arm(FILE *f, const Arms &a, const Hold &at) {
        static_assert(sizeof(Arms) == 128 && sizeof(Hold) == 64, "fight.py says otherwise");
        if (at.hip >= head.joints || a.support >= head.joints || a.hand >= head.joints || a.back >= head.joints || a.arm >= head.joints || a.motions > 256 || a.size > 4u << 20 || a.size < 32 * a.motions) return false;
        std::vector<u8> all(a.size);
        if (fseek(f, a.at, SEEK_SET) || fread(all.data(), a.size, 1, f) != 1) return false;
        for (s32 j : {s32(a.hand), s32(a.back), s32(a.support), s32(at.hip)}) for (; j >= 0; j = joints[j].parent) kept[0].used[j] = true;
        kept[0].joints.clear();
        for (u32 j = 0; j < head.joints; j++) if (kept[0].used[j]) kept[0].joints.push_back(j);
        arms.assign(head.joints, 0);
        for (u32 j = 0; j < head.joints; j++) arms[j] = j == a.arm || (joints[j].parent >= 0 && arms[joints[j].parent]);
        for (int r = 0; r < 4; r++) for (int c = 0; c < 3; c++) hung[r][c] = a.hung[c][r], slung[r][c] = at.slung[c][r];
        std::vector<Motion> table(a.motions);
        memcpy((void *)table.data(), all.data(), 32 * a.motions);
        if (!learn(table.data(), a.motions, all.data(), a.size, 1)) return disarm(), false;
        hand = a.hand, support = a.support, back_ = a.back, long_ = a.large, hip = at.hip ? s32(at.hip) : -1;
        feet(manners[Battle]);
        return true;
    }
    void disarm() { hand = support = back_ = hip = -1, wields = 0, manners[Battle] = Manner(); for (Move &m : acts) m = Move(); }

    void posed(const Kept &k, Pose &p) const {
        for (u32 j : k.joints) memcpy(p.moved[j], joints[j].moved, 12), memcpy(p.turn[j], joints[j].turn, 16), memcpy(p.scale[j], joints[j].scale, 12);
    }
    // Finds out what swings, and how long it is: to the next joint, or else about as far as its corners reach.
    void swinging(const std::vector<Corner> &corners) {
        swingOf.assign(head.joints, -1);
        std::vector<float> sum(4 * head.joints);
        for (u32 i = levels[0].corner; i < levels[0].corner + levels[0].corners; i++) for (int k = 0; k < 4; k++) {
            const u32 j = corners[i].joint[k];
            if (corners[i].weight[k] < 100 || !joints[j].role || joints[j].role > Cloth) continue;
            const V4 a = made[i].at, b = all(a, 0) * back[j][0] + all(a, 1) * back[j][1] + all(a, 2) * back[j][2] + back[j][3];
            for (int n = 0; n < 3; n++) sum[4 * j + n] += b[n];
            sum[4 * j + 3]++;
        }
        for (u32 j = 0; j < head.joints; j++) {
            const u32 role = joints[j].role;
            if (!role || role > Cloth) continue;
            Swing s = {{}, 0, role};
            const float n = sum[4 * j + 3];
            if (n > 0) for (int i = 0; i < 3; i++) s.tip[i] = sum[4 * j + i] / n * 1.7f;
            for (const Joint &c : joints) if (c.parent == s32(j) && c.moved[0] * c.moved[0] + c.moved[1] * c.moved[1] + c.moved[2] * c.moved[2] > .0009f) { memcpy(s.tip, c.moved, 12); break; }
            s.length = sqrtf(s.tip[0] * s.tip[0] + s.tip[1] * s.tip[1] + s.tip[2] * s.tip[2]);
            if (s.length < .02f) continue;
            swingOf[j] = swings.size(), swings.push_back(s);
        }
    }
    // Watches the feet.
    void feet(Manner &m) {
        s32 foot[2] = {-1, -1};
        for (u32 j = 0; j < head.joints; j++) if (joints[j].role == FootL || joints[j].role == FootR) foot[joints[j].role - FootL] = j;
        if (foot[0] < 0 || foot[1] < 0 || !m.moves[Stand]) return;
        const s32 ankle[2] = {foot[0], foot[1]};
        for (s32 &f : foot) for (u32 j = 0; j < head.joints; j++) if (joints[j].parent == f) { f = j; break; } // The toes go last from the ground.
        Kept leg;
        std::vector<bool> used(head.joints);
        for (s32 j : foot) for (; j >= 0; j = joints[j].parent) used[j] = true;
        for (u32 j = 0; j < head.joints; j++) if (used[j]) leg.joints.push_back(j);
        static Pose p;
        static V4 now[Joints][4];
        for (int c = Stand; c < TurnL; c++) {
            const Clip &clip = m.moves[c].clip;
            std::vector<Clip::Channel> turning, moving;
            for (const Clip::Channel &x : clip.turning) if (used[x.joint]) turning.push_back(x);
            for (const Clip::Channel &x : clip.moving) if (used[x.joint]) moving.push_back(x);
            std::vector<Soles> &soles = m.soles[c];
            soles.resize(c == Stand ? 1 : std::max(1u, u32(clip.length)));
            for (u32 f = 0; f < soles.size(); f++) {
                posed(leg, p), clip.apply(f, p, turning, moving), joined(leg, p, now, nullptr);
                for (int i = 0; i < 2; i++) soles[f].x[i] = now[foot[i]][3][0], soles[f].y[i] = now[foot[i]][3][1], soles[f].z[i] = now[foot[i]][3][2], soles[f].heel[i] = now[ankle[i]][3][1];
            }
            if (c == Stand) m.rest = (soles[0].y[0] + soles[0].y[1]) / 2, m.raised = (soles[0].heel[0] + soles[0].heel[1]) / 2;
            else if (c < Loops) {
                float sum = 0, gone = 0;
                for (u32 f = 0; f < soles.size(); f++) {
                    Soles a = soles[f], b = soles[(f + 1) % soles.size()];
                    // Project the planted toe onto the direction of this stride.
                    for (Soles *footprint : {&a, &b}) for (int i = 0; i < 2; i++) {
                        if (c == StrafeL || c == StrafeR) footprint->z[i] = footprint->x[i] * (c == StrafeL ? 1 : -1);
                        if (c == Retreat) footprint->z[i] *= -1;
                    }
                    for (int i = 0; i < 2; i++) { const float w = m.firm(a, b, i, 1 / 30.f); sum += w, gone += w * (a.z[i] - b.z[i]); }
                }
                if (sum > 1 && gone > .01f * sum) m.way[c] = 30 * gone / sum;
            } else {
                std::vector<float> &pace = m.pace[c];
                pace.assign(soles.size(), 0);
                s32 last = -1;
                for (u32 f = 0; f + 1 < soles.size(); f++) {
                    const Soles &a = soles[f], &b = soles[f + 1];
                    float sum = 0, gone = 0;
                    for (int i = 0; i < 2; i++) { const float w = m.firm(a, b, i, 1 / 30.f); sum += w, gone += w * (a.z[i] - b.z[i]); }
                    if (sum < .3f) continue;
                    pace[f] = fmaxf(0, 30 * gone / sum);
                    for (u32 k = last + 1; k < f; k++) pace[k] = last < 0 ? pace[f] : pace[last] + (pace[f] - pace[last]) * (k - last) / (f - last);
                    last = f;
                }
            }
        }
    }
    static void swing(const Swing &s, struct Strand &t, const Person &who, const V4 &from, float (&rows)[3][3], int steps, bool fresh);
    // Every joint after its parent. A joint's scale is handed on, but does not lengthen the way to its children. With somebody, he looks
    // where he looks and leans into his turns, and what hangs on him swings.
    void joined(const Kept &k, const Pose &p, V4 (*out)[4], Person *who) const;

    template <bool Bumps> void bent(const Level &l) {
        const V4 middle = {.5f, .5f, .5f, 0};
        const V4i side = {0, 0, 0, -1};
        const V4 (*const bend)[4] = bench.bend, *const share = bench.share;
        V4 *to = bench.stage;
        for (u32 i = l.corner; i < l.corner + l.corners; i++) {
            // Written out, and by bytes: the console's main processor is slow at shifts by a number that is not fixed.
            const u8 *js = (const u8 *)&joint[i], *ws = (const u8 *)&weight[i];
            const V4 *b = bend[js[0]], w = share[ws[0]];
            V4 m0 = b[0] * w, m1 = b[1] * w, m2 = b[2] * w, m3 = b[3] * w;
            auto more = [&](int k) { const V4 *c = bend[js[k]], v = share[ws[k]]; m0 += c[0] * v, m1 += c[1] * v, m2 += c[2] * v, m3 += c[3] * v; };
            if (ws[1]) { more(1); if (ws[2]) { more(2); if (ws[3]) more(3); } }
            const V4 a = made[i].at, n = made[i].normal;
            *to++ = all(a, 0) * m0 + all(a, 1) * m1 + all(a, 2) * m2 + m3;
            *to++ = all(n, 0) * m0 + all(n, 1) * m1 + all(n, 2) * m2 + middle;
            if (!Bumps) continue;
            const V4 u = made[i].up;
            *to++ = all(u, 0) * m0 + all(u, 1) * m1 + all(u, 2) * m2 + (V4)((V4i)u & side) + middle;
        }
    }
    void shape(Person &who, u32 level, u8 *to); // The body as this one holds it now.
};

Body::Bench Body::bench;

// Everybody there is, out of one file. Their pictures lie together, as several may wear the same.
struct Cast {
    std::vector<Equipment> sets{Equipment()}; // What one can fight with, in the order of SETS in fight.py. Only in fight.chr
    u32 holds = 0;               // Where that begins in the file, or 0 in an older one
    struct Head { char magic[4]; u32 count, at, size, spare[28]; } head;
    struct Entry { u32 at, size; f32 tall, wide; };
    std::vector<Body *> bodies;
    std::string path; // For what is read of it later
    u32 shadowAt = 0;
    const char *open(const char *path, bool fight = false) {
        FILE *f = fopen(path, "rb");
        if (!f) return "is missing";
        const char *wrong = load(f, fight);
        fclose(f), this->path = path;
        if (wrong) bodies.clear();
        return wrong;
    }
    const char *load(FILE *f, bool fight) {
        static_assert(sizeof(Head) == 128 && sizeof(Entry) == 16, "chara.py says otherwise");
        if (fread(&head, sizeof head, 1, f) != 1 || memcmp(head.magic, "XCHP", 4)) return "is not a file of characters for this viewer (tools/maps.py makes it anew)";
        if (!head.count || head.count > 64 || head.size > 100u << 20) return "is damaged";
        std::vector<Entry> entries(head.count);
        if (fread(entries.data(), 16 * head.count, 1, f) != 1) return "ends too early";
        const u32 pixels = (head.size + 127) & ~127u, piece = 1 << 20;
        u8 *local = (u8 *)rsxMemalign(128, pixels + 4096);
        if (!local) return "does not fit into video memory";
        u32 begin;
        rsxAddressToOffset(local, &begin);
        std::vector<u8> part(piece);
        if (fseek(f, head.at, SEEK_SET)) return "ends too early";
        for (u32 done = 0; done < head.size;) {
            const u32 n = std::min(piece, head.size - done);
            if (fread(part.data(), n, 1, f) != 1) return "ends too early";
            toLocal(local + done, part.data(), n), done += n;
        }
        for (int i = 0; i < 32 * 32; i++) {
            const float x = (i % 32 - 15.5f) / 15.5f, y = (i / 32 - 15.5f) / 15.5f, r = fminf(1, sqrtf(x * x + y * y)), dark = 1 - r * r * (3 - 2 * r);
            ((u32 *)part.data())[i] = u32(dark * 140) << 24;
        }
        toLocal(local + pixels, part.data(), 4096), shadowAt = begin + pixels;
        for (const Entry &e : entries) {
            Body *b = new Body;
            if (const char *wrong = b->load(f, e.at, begin, head.size)) return wrong;
            b->tall = fmaxf(.3f, fminf(4, e.tall)), b->wide = fmaxf(.2f, fminf(3, e.wide));
            bodies.push_back(b);
        }
        return fight ? wield(f) : nullptr;
    }
    // Somebody in hero.chr changes his clothes: to what his body says he has on.
    const char *dress(Body &b) const {
        FILE *f = fopen(path.c_str(), "rb");
        if (!f) return "is missing";
        const char *wrong = b.dress(f);
        fclose(f);
        return wrong;
    }
    enum { Peoples = 9, Set = 128 + Peoples * sizeof(Body::Hold) };
    const char *wield(FILE *f) {
        static const char *const wrong = "has invalid equipment";
        sets.assign(1, Equipment()), holds = 0;
        if (memcmp(head.spare + 3, "EQP2", 4)) return sets[0].read(head.spare + 3, head.count) ? nullptr : wrong;
        const u32 many = head.spare[4], first = head.spare[5];
        if (!many || many > 32 || head.spare[6] != Peoples) return wrong;
        sets.resize(many);
        for (u32 i = 0; i < many; i++) {
            char bytes[128];
            if (fseek(f, first + i * Set, SEEK_SET) || fread(bytes, sizeof bytes, 1, f) != 1) return "ends too early";
            if (!sets[i].read(bytes, head.count, true)) return wrong;
            memcpy(sets[i].other, bytes + 100, sizeof sets[i].other - 1);
        }
        holds = first;
        return nullptr;
    }
    // Somebody learns to fight, out of this file. who: which one of the cast in hero.chr he is. with: which of the sets
    bool teach(Body &b, u32 who, u32 with = 0) const {
        if (with >= sets.size()) return false;
        const Equipment &equipment = sets[with];
        FILE *f = fopen(path.c_str(), "rb");
        if (!f) return false;
        u8 people = 0;
        Body::Arms arms;
        Body::Hold at = {};
        const u32 whom = head.spare[0], cast = head.spare[1], count = head.spare[2];
        const bool can = who < count && !fseek(f, cast + who, SEEK_SET) && fread(&people, 1, 1, f) == 1 && people < Peoples && !fseek(f, whom + 128 * (with * Peoples + people), SEEK_SET) && fread(&arms, sizeof arms, 1, f) == 1 &&
                         (!holds || (!fseek(f, holds + with * Set + 128 + sizeof at * people, SEEK_SET) && fread(&at, sizeof at, 1, f) == 1)) &&
                         equipment.fits(arms.hand, arms.support);
        // What he knew before goes first, as learning adds to it.
        if (can) b.disarm();
        const bool did = can && b.arm(f, arms, at);
        if (did) b.wields = with;
        for (int i = 0; i < Equipment::Slots && did; i++)
            b.gripFrames[i] = at.draw[i] ? Grip{at.draw[i], at.sheathe[i]} : equipment.custom ? Grip{int(equipment.draw), int(equipment.sheathe)} : Grip::forBody(people);
        fclose(f);
        return did;
    }
};

// Some of the corners of a body: how it is bent now, and where they were in the world one picture ago. For the blur, see smear.h.
struct Trail {
    enum { Points = 48 };
    float bent[Points][3], world[Points][3];
    s32 level = -1;    // Whose corners they are,
    u32 picture = 0;   // and in which picture `world` was right
    void take(const V4 *corners, u32 parts, u32 count, s32 of) {
        if (of != level) level = of, picture = 0;
        for (u32 i = 0; i < Points; i++) { const V4 &c = corners[parts * ((i * 2 + 1) * count / (2 * Points))]; for (int k = 0; k < 3; k++) bent[i][k] = c[k]; }
    }
};
struct Strand { float at[3], was[3]; }; // Where the end of something that swings is in the world, and where it was
struct Person {
    enum { Clips = Body::Clips };
    Body *body = nullptr;
    float at[3] = {}, yaw = 0, size = 1, ground[4] = {}; // ground: how high it is under the corners of the shadow
    float time[Clips] = {}, part[Clips] = {1, 0, 0};
    float speed = 0, tint[Body::Parts][3];
    s32 once = -1;                      // The motion that is played once now: how he begins, how he stops, or how he turns round.
    int gait = 0;                       // 0, 1 or 2 for standing, walking and running, as he means to
    float from = 0, by = 0;             // From where and how far he turns
    Body::Soles soles = {};             // Where his toes are now, seen from him, and how far they came with the last frame
    float went[2] = {}, late = 0;       // late: for how long he should have begun to stop
    bool facing = false;
    float face = 0;                     // Which way he will turn as soon as he stands
    bool gazing = false;
    float gaze[3] = {}, look[2] = {};   // What he looks at, and how far his head has turned to it: to the left, and up
    float lean = 0;                     // To the left
    std::vector<Strand> strands;        // One for everything that swings on his body
    bool swings = false;                // Whether he is near enough for that
    float waited = 0;                   // Seconds since he was last bent
    Footwork feet;
    bool player = false;
    Pace pace;
    bool firm = false;                  // Whether he walks on the triangles of the game, see walls.h
    float crowded = 0;                  // For how long others have been in his way. After a while they let him through.
    int manner = Body::Peace;
    Act act;
    float legs = 1;                     // Whether they take part in what he does. Not while he runs.
    std::vector<Pose> last, held;       // How he was a moment ago, for who can do more than walk, and how he was when something else began
    float fading = 0, fade = 1;         // For how long there will still be something of that
    float grip[Equipment::Mounts][4][3] = {}; // One transform for each visible mount.
    const Person *holder = nullptr;     // Whose weapon this is, and
    unsigned holds = Equipment::Back;  // which mount it follows
    float lift = 0; // Height of a floating body above its feet. The shadow stays on the floor.
    float shown = 1;                    // Below 1 one sees through him.
    float girth = 0;                    // Half of how wide a beast is
    bool showHeadgear = true;
    u32 visibleGear() const { return showHeadgear ? worn : worn & ~(1u << Cap); }
    u32 worn = Dressed;                 // One bit for each Slot. Only the finest body can go without something.
    u32 second = 0;                     // And one for each where he has chosen the second thing he owns
    bool ghost = false;                 // Whether one walks through him, as he lies there
    Trail trail;
    s32 level = -1; // Of the pose that is there, see Poses. None yet.
    u32 slot = 0, bentAt = 0;
    Person(Body *b = nullptr) : body(b) { for (auto &t : tint) t[0] = t[1] = t[2] = 1; }
    float reach() const { return body->wide * .77f; } // Of the shadow
    // Where his body is in the world, as three rows. A weapon is where the hand or the back of its holder has it.
    void frame(float (&w)[3][4]) const {
        const Person &who = holder ? *holder : *this;
        const float c = cosf(who.yaw), s = sinf(who.yaw), z = who.size, own[3][4] = {{c * z, 0, s * z, who.at[0]}, {0, z, 0, who.at[1]}, {-s * z, 0, c * z, who.at[2]}};
        if (!holder) { memcpy(w, own, sizeof w); return; }
        const float (&g)[4][3] = who.grip[holds];
        for (int a = 0; a < 3; a++) for (int k = 0; k < 4; k++) w[a][k] = (own[a][0] * g[k][0] + own[a][1] * g[k][1] + own[a][2] * g[k][2]) * (k < 3 ? size : 1) + (k == 3 ? own[a][3] : 0);
    }
    const Body::Manner &how() const { return body->manners[manner]; }
    void soften(float seconds) { if (!last.empty()) held = last, fading = fade = seconds; } // From how he is now to what comes
    // To another manner, or from one body into another. His legs go on as they were.
    void become(int m) {
        if (m == manner || !body->manners[m].moves[Body::Stand]) return;
        const Body::Manner &a = how(), &b = body->manners[m];
        const float phase = a.length(Body::Walk) > 0 ? time[Body::Walk] / a.length(Body::Walk) : 0;
        soften(.16f), manner = m, once = -1;
        time[Body::Stand] = 0, time[Body::Walk] = phase * b.length(Body::Walk), time[Body::Run] = phase * b.length(Body::Run);
        feet = {};
        for (int c = Body::StrafeL; c < Clips; c++) part[c] = 0;
        soles = soled();
    }
    bool perform(int which, bool stays = false) {
        if (!body->acts[which]) return false;
        if (act.which >= 0) soften(.12f);
        act = {which, 0, act.which >= 0 ? 1.f : 0.f, false, stays};
        return true;
    }
    // The guard is two clips: it goes up, and a blow drives it back. He holds it up until one lands. The first frames hardly move, and a
    // guard raised late has no time for them.
    bool raise(int which) {
        const float from = act.which == which && act.falls ? act.time : 0; // On its way down it turns round where it is.
        if (!perform(which)) return false;
        act.time = fminf(fmaxf(3, from), body->acts[which].clip.length - 1), act.waits = true;
        return true;
    }
    void recoil() {
        if ((act.which != Body::Guard && act.which != Body::Parry) || !body->acts[act.which + Body::Acts]) return;
        soften(.06f), act.time = 0, act.much = 1, act.more = true, act.waits = false;
    }
    // Still behind it after the recoil, whose end is close to the raised pose
    void hold(int which) {
        if (act.which == which && (act.waits || !act.more || act.time < 26)) return;
        const bool was = act.which >= 0;
        if (!raise(which)) return;
        if (was) soften(.2f), act.time = body->acts[which].clip.length - 1;
    }
    // Down again, the way it came up. A recoil first runs to where it is close to the raised pose.
    void lower() {
        if ((act.which != Body::Guard && act.which != Body::Parry) || act.falls || (act.more && act.time < 26)) return;
        if (act.more) soften(.2f), act.time = body->acts[act.which].clip.length - 1, act.more = false;
        act.waits = false, act.falls = true;
    }
    // Driven back by a blow. He does not walk through that, or only his arms would show it.
    bool reeling() const { return (act.which == Body::Guard || act.which == Body::Parry) && act.more && act.time < 9; }
    bool busy(int which) const { return act.which == which; }
    const Body::Move *doing() const { return act.which < 0 ? nullptr : &body->acts[act.which + (act.more ? Body::Acts : 0)]; }
    // Which of his weapons are in his hands now, one bit each. They change hands in different frames.
    u32 holding(bool drawn, u32 was) const {
        u32 now = 0;
        for (u32 i = 0; i < Equipment::Slots; i++) now |= u32(body->gripFrames[i].holds(drawn, drawn && busy(Body::Draw), !drawn && busy(Body::Sheathe), into(), was >> i & 1)) << i;
        return now;
    }
    float into() const { return act.which < 0 ? 1e9f : act.time + (act.more ? body->acts[act.which].clip.length : 0); } // How many frames he is in it
    void stop() { if (act.which >= 0) soften(.2f), act.which = -1; }
    void goOn(float seconds) {
        fading = fmaxf(0, fading - seconds);
        const float want = speed > .4f && !body->arms.empty() ? 0 : 1;
        legs += fmaxf(-seconds / .12f, fminf(seconds / .12f, want - legs));
        if (act.which < 0) return;
        act.advance(seconds, body->acts[act.which].clip.length, body->acts[act.which + Body::Acts].clip.length);
    }
    float tracking() const {
        // Ignore-look-at commands in the battle MCBs. Dodo bites and spear skills have a recovery clip.
        if (act.which < Body::Hit1 || (act.which > Body::Fall && act.which != Body::ShortCast && act.which != Body::LongCast)) return 1;
        float until = doing()->clip.length;
        if (act.which == Body::Fall || (!act.more && body->acts[act.which + Body::Acts])) return 1 - act.much;
        if (act.more) until = 15;
        else if (act.which >= Body::Hurt && act.which <= Body::HurtRight) until = girth > 0 ? 35 : 15;
        else if (act.which <= Body::Hit3 && !girth) until -= 10;
        return act.tracking(until);
    }
    float room() const { return girth > 0 ? girth * size : fmaxf(.17f, fminf(.32f, body->wide * .3f)) * size; } // Half of how wide he is where one bumps into him

    bool put(const Ground &g, float x, float z) {
        float y;
        if (!g.at(x, z, y)) return false;
        at[0] = x, at[1] = y, at[2] = z, crowded = 0;
        if (g.walls && g.walls.floor(x, z, y, .6f, .6f, y)) at[1] = y;
        return true;
    }
    static constexpr float buffer = .8f; // Free space between a beast and a person, outside both circles.
    bool apart(const Person &o, float *to, float soft = 1) const {
        if (&o == this || o.ghost || fabsf(o.at[1] - to[1]) > 1.5f) return false;
        const float x = to[0] - o.at[0], z = to[2] - o.at[2], d = x * x + z * z;
        const float space = (girth > 0) != (o.girth > 0) ? buffer : girth > 0 ? .05f : 0;
        const float r = (room() + o.room() + space) * (space ? 1 : soft);
        if (d >= r * r) return false;
        if (d < 1e-6f) to[0] = o.at[0] + r, to[2] = o.at[2];
        else {
            const float k = r / sqrtf(d) - 1;
            to[0] += x * k, to[2] += z * k;
        }
        return true;
    }
    bool apart(const std::vector<Person> &others, float *to) const {
        const float soft = fmaxf(0, fminf(1, 1.6f - crowded)); // Townsfolk give way if he is stuck.
        bool met = false;
        for (const Person &o : others) met |= apart(o, to, soft);
        return met;
    }
    // One step on the triangles: out of people and walls, and along the edge of what he cannot go down.
    void walk(const Ground &g, float dx, float dz, const std::vector<Person> *others, float seconds) {
        const float tall = body->tall * size, r = room(), length = sqrtf(dx * dx + dz * dz);
        g.walls.gather(at);
        // As far as he can go in this direction. False if he cannot stand there.
        auto go = [&](float x, float z, float (&to)[3]) {
            memcpy(to, at, sizeof to);
            to[0] += x, to[2] += z;
            if (others) apart(*others, to);
            return g.walls.push(to, r, tall) && g.walls.stand(to[0], to[2], at[1], to[1]);
        };
        static const float turns[] = {0, .5f, -.5f, 1, -1, 1.35f, -1.35f};
        float to[3];
        bool went = false;
        for (float a : turns) { // Straight on, or else a little to a side
            const float c = cosf(a), s = sinf(a), k = a ? c : 1;
            if ((went = go((dx * c + dz * s) * k, (dz * c - dx * s) * k, to))) break;
        }
        const float x = went ? to[0] - at[0] : 0, z = went ? to[2] - at[2] : 0, far = sqrtf(x * x + z * z);
        bool people = false;
        if (others) { float ahead[3] = {at[0] + dx, at[1], at[2] + dz}; people = apart(*others, ahead); }
        crowded = people && far < .4f * length ? crowded + seconds : fmaxf(0, crowded - (people ? 0 : 1) * seconds);
        if (!went) return;
        const float most = fmaxf(1.5f * length, 2.5f * seconds), k = far > most ? most / far : 1; // Whoever stands in something comes out of it softly.
        at[0] += x * k, at[2] += z * k;
        at[1] += (to[1] - at[1]) * fminf(1, 18 * seconds);
    }
    static float wrap(float a) { return a - 6.2831853f * floorf(a / 6.2831853f + .5f); }
    void turnTo(float way) { facing = true, face = way; }
    void play(int c, float at) { once = c, time[c] = at; }
    float top(int fast) const {
        // The client starts with the same speeds for every build. Stride below adjusts the cadence.
        if (player && manner == Body::Peace) return fast == 2 ? 5.f : 2.f;
        if (manner == Body::Battle && !body->arms.empty()) return fast == 2 ? fmaxf(4, fminf(5, 1.15f * how().way[Body::Run] * size)) : 2.6f;
        return fast == 2 ? body->arms.empty() ? fminf(5, 1.15f * how().way[Body::Run] * size) : 5.f : fminf(2, 1.15f * how().way[Body::Walk] * size);
    }
    Body::Soles soled() const { // As all that he does now has them together
        Body::Soles s = {};
        for (int c = 0; c < Clips; c++) {
            if (part[c] <= .001f) continue;
            const Body::Soles o = how().soled(c, time[c]);
            for (int i = 0; i < 2; i++) s.x[i] += part[c] * o.x[i], s.y[i] += part[c] * o.y[i], s.z[i] += part[c] * o.z[i], s.heel[i] += part[c] * o.heel[i];
        }
        return s;
    }
    // The frame of a motion, up to this one, in which the feet are and go most as they do now. And how much is wrong with it.
    float alike(int c, u32 most, float &wrong) const {
        const std::vector<Body::Soles> &all = how().soles[c];
        const u32 n = all.size();
        float at = 0;
        wrong = 1e9f;
        for (u32 f = 0; f < n && f <= most; f++) {
            const Body::Soles &s = all[f], &t = all[c < Body::Loops ? (f + 1) % n : std::min(f + 1, n - 1)];
            float d = 0;
            for (int i = 0; i < 2; i++) { const float y = s.y[i] - soles.y[i], z = s.z[i] - soles.z[i], v = t.z[i] - s.z[i] - went[i]; const float x = manner == Body::Battle ? s.x[i] - soles.x[i] : 0; d += x * x + y * y + z * z + 4 * v * v; }
            if (d < wrong) wrong = d, at = f;
        }
        return at;
    }
    void fall(int of) { // Into step, with walking or running
        float wrong;
        const float now = alike(of, ~0u, wrong) / how().length(of);
        time[Body::Walk] = now * how().length(Body::Walk), time[Body::Run] = now * how().length(Body::Run);
    }
    // The game's own motions for how he gets going and how he comes to a stand. That is the weight of 1.0. When what he shall do changes,
    // what he does goes on in the motion, and there at the frame, that fits his feet.
    void gather(int how, float seconds) {
        const Body::Manner &b = this->how();
        auto has = [&](int c) { return b.length(c) > 4 && b.soles[c].size() > 4; };
        const int start = how == 2 ? Body::RunStart : Body::WalkStart, loop = how == 2 ? Body::Run : Body::Walk;
        if (how && (!gait || once >= Body::WalkStopL)) { // Off he goes
            if (speed < 1.2f && has(start)) play(start, how == 2 ? 0 : 7); // The first moments of walking only shift his weight, and a button should be felt at once.
            else { once = -1; if (has(loop)) fall(loop); }
        } else if (how == 2 && once == Body::WalkStart && speed < 1.2f && has(start)) play(start, 0); // The stick was still on its way.
        else if (how && once >= Body::Loops && once < Body::WalkStopL && how != gait) { once = -1; if (has(loop)) fall(loop); } // Walking becomes running, or the other way round
        if (!how && gait) {
            const int c = speed > 3 ? Body::RunStopL : Body::WalkStopL;
            const bool can = speed > .7f && has(c) && has(c + 1);
            float wrong[2], at[2];
            if (can) for (int k = 0; k < 2; k++) at[k] = alike(c + k, c == Body::RunStopL ? 3 : 12, wrong[k]);
            const int k = can && wrong[1] < wrong[0];
            const float legs = body->tall / 1.76f; // Short ones are never far from anything.
            if (can && wrong[k] > (c == Body::RunStopL ? .15f : .05f) * legs * legs && late < (c == Body::RunStopL && manner == Body::Peace ? .07f : .2f)) { // A moment later his feet are better for it.
                late += seconds;
                return;
            }
            once = -1;
            if (can) play(c + k, at[k]);
        }
        gait = how, late = 0;
        if ((player && manner == Body::Peace) || (once >= Body::Loops && once < Body::TurnL)) return; // Player travel and foot-driven clips set speed in step().
        speed += fmaxf(-20 * seconds, fminf(20 * seconds, (how ? top(how) : 0) - speed));
    }
    // Where he wants to go, as a direction and 0, 1 or 2 for how fast. Walls let him slide along.
    void step(const Ground &g, float x, float z, int how, float seconds, const std::vector<Person> *others = nullptr, const Person *opponent = nullptr) {
        const Body::Manner &b = this->how();
        const float before = yaw;
        const bool travelling = player && manner == Body::Peace;
        waited += seconds, goOn(seconds);
        const bool shod = !b.soles[Body::Stand].empty();
        const bool locked = opponent && player && manner == Body::Battle && b.moves[Body::Retreat] && b.moves[Body::StrafeL] && b.moves[Body::StrafeR];
        const float aim = locked ? atan2f(opponent->at[0] - at[0], opponent->at[2] - at[2]) : yaw;
        if (player && how && act.recovered() && (busy(Body::Slash) || busy(Body::Thrust))) stop();
        const Footwork::Direction previous = feet.direction;
        if (!locked) feet = {};
        else if (how) feet.choose(atan2f(x, z), aim);
        else if (speed < .1f) feet.direction = Footwork::Forward;
        const int sideways = feet.direction == Footwork::Left ? Body::StrafeL : feet.direction == Footwork::Right ? Body::StrafeR : feet.direction == Footwork::Back ? Body::Retreat : -1;
        if (sideways >= 0) {
            // The forward takeoff and braking clips would push him towards the enemy.
            if (previous != feet.direction || !gait) {
                float wrong;
                if (how && shod) time[sideways] = alike(sideways, ~0u, wrong);
            }
            once = -1, gait = how, late = 0;
            const float want = how ? fminf(top(how), b.way[sideways] * size * (how == 2 ? 1.15f : .7f)) : 0;
            speed += fmaxf(-20 * seconds, fminf(20 * seconds, want - speed));
        } else {
            if (locked && previous != Footwork::Forward && how && shod) fall(Body::Run);
            gather(how, seconds);
        }
        if (how) {
            facing = false;
            const float turn = wrap(atan2f(x, z) - yaw);
            if (locked) {
                const float limit = 7 * seconds;
                yaw += fmaxf(-limit, fminf(limit, wrap(aim - yaw)));
            } else if (travelling) {
                // The movement vector changes before the body has finished turning.
                pace.direction = yaw + turn;
                yaw += turn * (1 - powf(once >= 0 ? .7f : .6f, 30 * seconds));
            } else yaw += turn * fminf(1, (once >= 0 ? 9 : 12) * seconds);
        } else if (facing && once < Body::TurnL && speed < .1f) { // Round he goes: with steps if it is far enough
            facing = false, from = yaw, by = wrap(face - yaw);
            const int c = fabsf(by) > 2 ? (by > 0 ? Body::TurnBackL : Body::TurnBackR) : by > 0 ? Body::TurnL : Body::TurnR;
            if (fabsf(by) > .6f && b.length(c) > 4) play(c, 0);
            else if (fabsf(by) > .02f) { const float most = (manner == Body::Battle ? 7 : 2.6f) * seconds; yaw += fmaxf(-most, fminf(most, by)), facing = true; }
        }
        if (once >= Body::TurnL) { const float t = fmaxf(0, fminf(1, (time[once] / b.length(once) - .02f) / .5f)); yaw = from + by * t * t * (3 - 2 * t); }
        yaw = wrap(yaw);
        if (travelling) speed = pace.advance(how, speed, how ? top(how) : 0, seconds);
        else pace.gait = -1;
        const float ofWalk = fmaxf(1, b.length(Body::Walk)), ofRun = fmaxf(1, b.length(Body::Run)), ofStand = fmaxf(1, b.length(Body::Stand));
        const bool footed = shod && once >= Body::Loops && once < Body::TurnL;
        const int played = once;
        for (int c = Body::Loops; c < Clips; c++) if (c == once || part[c] > 0) time[c] = fmaxf(0, fminf(time[c] + 30 * seconds, b.length(c) - 1));
        if (once >= 0 && time[once] >= b.length(once) - (once < Body::WalkStopL ? 7 : 1)) { // Played. What follows goes on from there, and the end of how he begins fades into it.
            if (once >= Body::WalkStopL) time[Body::Stand] = 0;
            else if (shod) fall(once == Body::RunStart ? Body::Run : Body::Walk);
            once = -1;
        }
        const int now = once >= 0 ? once : sideways >= 0 && speed > .3f ? sideways : speed > 3.5f ? Body::Run : speed > .3f ? Body::Walk : Body::Stand;
        float sum = 0;
        for (int c = 0; c < Clips; c++) part[c] = fmaxf(0, fminf(1, part[c] + (c == now ? 1 : -1) * seconds / (once >= 0 ? .13f : .2f))), sum += part[c];
        for (int c = 0; c < Clips; c++) part[c] = sum > 0 ? part[c] / sum : c == now;
        // Walking and running keep step with each other, and with how fast he is.
        const float stride = (part[Body::Run] > part[Body::Walk] ? speed / b.way[Body::Run] / ofRun : fmaxf(speed, .25f * b.way[Body::Walk]) / b.way[Body::Walk] / ofWalk) / size * 30 * seconds;
        time[Body::Stand] = fmodf(time[Body::Stand] + 30 * seconds, ofStand);
        time[Body::Walk] = fmodf(time[Body::Walk] / ofWalk + stride, 1) * ofWalk;
        time[Body::Run] = time[Body::Walk] / ofWalk * ofRun;
        for (int c = Body::StrafeL; c <= Body::Retreat; c++) if (part[c] > 0 && b.length(c) > 0)
            time[c] = fmodf(time[c] + 30 * seconds * speed / (b.way[c] * size), b.length(c));
        if (shod) { // The toes that stand stay where they are, and he goes on over them.
            const Body::Soles to = soled();
            float sure = 0, gone = 0;
            for (int i = 0; i < 2; i++) {
                const float w = b.firm(soles, to, i, seconds), d = soles.z[i] - to.z[i];
                sure += w, gone += w * d, went[i] = -d / fmaxf(30 * seconds, .03f);
            }
            if (footed && !travelling) {
                const std::vector<float> &pace = b.pace[played];
                const float held = fminf(1, 2 * sure), air = pace[std::min(u32(time[played]), u32(pace.size() - 1))] * size;
                const float want = sure > 0 ? fmaxf(0, fminf(1.2f * top(2), gone / sure * size / fmaxf(seconds, .001f))) : 0;
                speed += held * fmaxf(-90 * seconds, fminf(60 * seconds, want - speed)) + (1 - held) * fmaxf(-25 * seconds, fminf(25 * seconds, air - speed));
            }
            soles = to;
        }
        // He leans into a turn, the more the faster he is.
        const float tilt = fmaxf(-.17f, fminf(.17f, .017f * speed * wrap(yaw - before) / fmaxf(seconds, .001f) * (once < Body::TurnL ? 1 : 0)));
        lean += (tilt - lean) * fminf(1, 7 * seconds);
        // And his head turns to what he looks at, unless that is behind him.
        float to[2] = {};
        if (gazing) {
            const float d[3] = {gaze[0] - at[0], gaze[1] - at[1] - body->tall * size * .9f, gaze[2] - at[2]}, side = wrap(atan2f(d[0], d[2]) - yaw);
            if (fabsf(side) < 1.9f) to[0] = fmaxf(-1.2f, fminf(1.2f, side)), to[1] = fmaxf(-.6f, fminf(.6f, atan2f(d[1], sqrtf(d[0] * d[0] + d[2] * d[2]))));
        }
        for (int i = 0; i < 2; i++) look[i] += (to[i] - look[i]) * fminf(1, 5 * seconds);
        const float heading = travelling ? pace.direction : locked && (how || sideways >= 0) ? feet.heading : yaw;
        if (firm && g.walls) {
            const int many = std::max(1, int(ceilf(speed * seconds / .1f))); // Never so far at once that he would be through a wall
            if (speed > .01f || others) for (int i = 0; i < many; i++) walk(g, sinf(heading) * speed * seconds / many, cosf(heading) * speed * seconds / many, others, seconds / many);
        } else if (speed > .01f) {
            float dx = sinf(heading) * speed * seconds, dz = cosf(heading) * speed * seconds, y;
            auto free = [&](float px, float pz) {
                float h;
                for (int i = 0; i < 8; i++) if (!g.at(px + .22f * sinf(i * .7853982f), pz + .22f * cosf(i * .7853982f), h)) return false;
                return g.at(px, pz, h) && fabsf(h - at[1]) < .8f;
            };
            if (!free(at[0] + dx, at[2] + dz)) { if (free(at[0] + dx, at[2])) dz = 0; else if (free(at[0], at[2] + dz)) dx = 0; else dx = dz = 0; }
            if (others) {
                float to[3] = {at[0] + dx, at[1], at[2] + dz};
                if (apart(*others, to)) {
                    if (free(to[0], to[2])) dx = to[0] - at[0], dz = to[2] - at[2];
                    else dx = dz = 0;
                }
            }
            at[0] += dx, at[2] += dz;
            if (g.at(at[0], at[2], y)) at[1] += (y - at[1]) * fminf(1, 18 * seconds);
        }
        for (int i = 0; i < 4; i++) { // The shadow lies on the ground.
            const float out = reach() * size, sx = i & 1 ? out : -out, sz = i & 2 ? out : -out, c = cosf(yaw), s = sinf(yaw);
            float y;
            const float px = at[0] + c * sx + s * sz, pz = at[2] - s * sx + c * sz;
            ground[i] = ((firm ? g.under(px, pz, at[1], y) : g.at(px, pz, y)) ? fmaxf(-.35f, fminf(.35f, y - at[1])) : 0) + .015f;
        }
    }
};

// One end of something that swings, for so many sixtieths of a second: it goes on as it went, is drawn back to where the motion has
// it, and stays as far from the joint as it is long. The joint follows it.
inline void Body::swing(const Swing &s, Strand &t, const Person &who, const V4 &from, float (&rows)[3][3], int steps, bool fresh) {
    const Spring &k = spring(s.role);
    const float c = cosf(who.yaw), n = sinf(who.yaw), z = who.size, length = s.length * z;
    float local[3] = {}, root[3], rest[3];
    for (int i = 0; i < 3; i++) for (int a = 0; a < 3; a++) local[i] += s.tip[a] * rows[a][i];
    auto world = [&](const float *v, float *to) { to[0] = (c * v[0] + n * v[2]) * z, to[1] = v[1] * z, to[2] = (c * v[2] - n * v[0]) * z; };
    const float o[3] = {from[0], from[1], from[2]};
    world(o, root), world(local, rest);
    for (int i = 0; i < 3; i++) root[i] += who.at[i];
    if (fresh) { for (int i = 0; i < 3; i++) t.at[i] = t.was[i] = root[i] + rest[i]; return; }
    const float aim[3] = {rest[0] / length, rest[1] / length, rest[2] / length};
    float d[3] = {aim[0], aim[1], aim[2]};
    for (int q = 0; q < steps; q++) {
        float square = 0, along = 0;
        for (int i = 0; i < 3; i++) {
            const float next = t.at[i] + (t.at[i] - t.was[i]) * k.keep + (root[i] + rest[i] - t.at[i]) * k.back - (i == 1 ? 9.81f / 3600 * k.weight : 0);
            t.was[i] = t.at[i], d[i] = next - root[i], square += d[i] * d[i];
        }
        const float one = 1 / fmaxf(sqrtf(square), 1e-5f);
        for (int i = 0; i < 3; i++) d[i] *= one, along += d[i] * aim[i];
        if (along < k.most) { // Too far: back to the edge of the cone round where it should be.
            float side[3], wide = 0;
            for (int i = 0; i < 3; i++) side[i] = d[i] - aim[i] * along, wide += side[i] * side[i];
            const float out = sqrtf(1 - k.most * k.most) / fmaxf(sqrtf(wide), 1e-5f);
            for (int i = 0; i < 3; i++) d[i] = aim[i] * k.most + side[i] * out;
        }
        for (int i = 0; i < 3; i++) t.at[i] = root[i] + d[i] * length;
    }
    // The shortest way from where the motion has it to where it is, as he sees both.
    const float a[3] = {c * aim[0] - n * aim[2], aim[1], n * aim[0] + c * aim[2]}, b[3] = {c * d[0] - n * d[2], d[1], n * d[0] + c * d[2]};
    const float w[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}, cosine = a[0] * b[0] + a[1] * b[1] + a[2] * b[2], f = 1 / (1 + fmaxf(-.9f, cosine));
    for (auto &r : rows) {
        const float x = r[0], y = r[1], v = r[2], along = (w[0] * x + w[1] * y + w[2] * v) * f;
        r[0] = x * cosine + w[1] * v - w[2] * y + w[0] * along, r[1] = y * cosine + w[2] * x - w[0] * v + w[1] * along, r[2] = v * cosine + w[0] * y - w[1] * x + w[2] * along;
    }
}

inline void Body::joined(const Kept &k, const Pose &p, V4 (*out)[4], Person *who) const {
    static float turn[Joints][3][3], size[Joints][3];
    const bool swings = who && who->swings && !this->swings.empty();
    const bool fresh = swings && (who->strands.size() != this->swings.size() || who->waited > .2f);
    const int steps = swings ? std::max(1, std::min(4, int(who->waited * 60 + .5f))) : 0;
    if (swings && fresh) who->strands.resize(this->swings.size());
    if (who && !swings) who->strands.clear();
    for (u32 j : k.joints) {
        const float *q = p.turn[j], n = 2 / (q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
        const float x = q[0], y = q[1], z = q[2], w = q[3];
        const float r[3][3] = {{1 - n * (y * y + z * z), n * (x * y + z * w), n * (x * z - y * w)},
                               {n * (x * y - z * w), 1 - n * (x * x + z * z), n * (y * z + x * w)},
                               {n * (x * z + y * w), n * (y * z - x * w), 1 - n * (x * x + y * y)}};
        const s32 up = joints[j].parent;
        float place[3];
        if (up < 0) memcpy(turn[j], r, sizeof r), memcpy(size[j], p.scale[j], 12), memcpy(place, p.moved[j], 12);
        else for (int k = 0; k < 3; k++) {
            for (int i = 0; i < 3; i++) turn[j][i][k] = r[i][0] * turn[up][0][k] + r[i][1] * turn[up][1][k] + r[i][2] * turn[up][2][k];
            size[j][k] = p.scale[j][k] * size[up][k];
            place[k] = p.moved[j][0] * out[up][0][k] + p.moved[j][1] * out[up][1][k] + p.moved[j][2] * out[up][2][k] + out[up][3][k];
        }
        out[j][3] = (V4){place[0], place[1], place[2], 1};
        const u32 role = joints[j].role;
        if (role && who) {
            static const float up3[3] = {0, 1, 0}, ahead[3] = {0, 0, 1};
            if (role == Root) turned(turn[j], ahead, -who->lean);
            else if (role >= Chest && role <= Head && fabsf(who->look[0]) + fabsf(who->look[1]) > .004f) { // The head does half of it.
                const float much = who->tracking() * (role == Chest ? .16f : role == Neck ? .34f : .5f), way = who->look[0], across[3] = {-cosf(way), 0, sinf(way)};
                turned(turn[j], up3, way * much), turned(turn[j], across, who->look[1] * much);
            } else if (role <= Cloth && swings && swingOf[j] >= 0) swing(this->swings[swingOf[j]], who->strands[swingOf[j]], *who, out[j][3], turn[j], steps, fresh);
        }
        for (int i = 0; i < 3; i++) out[j][i] = (V4){size[j][i] * turn[j][i][0], size[j][i] * turn[j][i][1], size[j][i] * turn[j][i][2], 0};
    }
}

inline void Body::shape(Person &who, u32 level, u8 *to) {
    static Pose p, q;
    static V4 now[Joints][4];
    const Kept &k = kept[level];
    const Level &l = levels[level];
    unsigned long long since = __builtin_ppc_get_timebase();
    auto lap = [&](int i) { const unsigned long long t = __builtin_ppc_get_timebase(); bench.spent[i] += t - since, since = t; };
    posed(k, p);
    auto mix = [](u32 j, const Pose &q, float t) { // So much of q
        float d = 0;
        for (int i = 0; i < 4; i++) d += p.turn[j][i] * q.turn[j][i];
        for (int i = 0; i < 4; i++) p.turn[j][i] += ((d < 0 ? -q.turn[j][i] : q.turn[j][i]) - p.turn[j][i]) * t;
        for (int i = 0; i < 3; i++) p.moved[j][i] += (q.moved[j][i] - p.moved[j][i]) * t, p.scale[j][i] += (q.scale[j][i] - p.scale[j][i]) * t;
    };
    float sum = 0;
    for (int c = 0; c < Clips; c++) {
        const Move &m = manners[who.manner].moves[c];
        if (who.part[c] <= .001f || !m) continue;
        sum += who.part[c];
        if (sum == who.part[c]) { m.clip.apply(who.time[c], p, m.turning[level], m.moving[level]); continue; }
        posed(k, q), m.clip.apply(who.time[c], q, m.turning[level], m.moving[level]);
        for (u32 j : k.joints) mix(j, q, who.part[c] / sum);
    }
    if (const Move *m = who.doing()) { // What he does over that: all of him, or only from the waist up while he runs
        posed(k, q), m->clip.apply(who.act.time, q, m->turning[level], m->moving[level]);
        for (u32 j : k.joints) { const float t = who.act.much * who.act.most * (arms.empty() || arms[j] ? 1 : who.legs); if (t > .001f) mix(j, q, t); }
    }
    if (acts[Fall]) { // Whoever can do more than walk goes softly from one thing to the next.
        if (who.last.empty()) who.last.resize(1), who.fading = 0;
        if (who.fading > 0 && !who.held.empty() && who.level == s32(level)) { const float t = who.fading / who.fade; for (u32 j : k.joints) mix(j, who.held[0], t * t * (3 - 2 * t)); }
        for (u32 j : k.joints) memcpy(who.last[0].turn[j], p.turn[j], 16), memcpy(who.last[0].moved[j], p.moved[j], 12), memcpy(who.last[0].scale[j], p.scale[j], 12);
    }
    lap(0);
    joined(k, p, now, &who);
    who.waited = 0;
    // The motions carry the spear on the joint of the left hand: at first it lies on the back, and drawing brings it into the hand. The
    // joint of the right hand never moves, and that hand lies on the shaft behind the other by itself. See docs/battle.md.
    const int holding = support > 0 ? support : hand;
    if (hand >= 0) for (int r = 0; r < 4; r++) for (int i = 0; i < 3; i++) {
        const V4 (&b)[4] = now[back_];
        who.grip[Equipment::Left][r][i] = now[holding][r][i];
        who.grip[Equipment::Right][r][i] = now[hand][r][i];
        who.grip[Equipment::Back][r][i] = hung[r][0] * b[0][i] + hung[r][1] * b[1][i] + hung[r][2] * b[2][i] + (r == 3 ? b[3][i] : 0);
        if (hip < 0) continue;
        const V4 (&h)[4] = now[hip];
        who.grip[Equipment::Hip][r][i] = slung[r][0] * h[0][i] + slung[r][1] * h[1][i] + slung[r][2] * h[2][i] + (r == 3 ? h[3][i] : 0);
    }
    const V4 lift = {0, who.lift / who.size, 0, 0};
    for (u32 j : k.joints) for (int r = 0; r < 4; r++) {
        const V4 b = back[j][r];
        bench.bend[j][r] = all(b, 0) * now[j][0] + all(b, 1) * now[j][1] + all(b, 2) * now[j][2];
        if (r == 3) bench.bend[j][r] += now[j][3] + lift;
    }
    lap(1);
    if (l.bumps) bent<true>(l); else bent<false>(l);
    const u32 parts = stride(level) / 16;
    for (int i = 0; i < 4; i++) {
        V4 *s = bench.stage + parts * (l.corners + i);
        const float out = who.reach();
        s[0] = (V4){i & 1 ? out : -out, who.ground[i], i & 2 ? out : -out, 1}, s[1] = (V4){.5f, 1, .5f, 0};
        if (parts > 2) s[2] = (V4){.5f, .5f, 1, 1};
    }
    who.trail.take(bench.stage, parts, l.corners, level);
    lap(2);
    toLocal(to, bench.stage, room(level));
    lap(3);
}

// Room in video memory for bent bodies. A pose may be shown in many pictures. When a new one takes its place, the RSX may
// still be busy with the last two pictures, so its room is free again three pictures later: four for everybody are enough. The
// finest bodies are large, and only who stands close has one, so there is room for no more than `Close` of the first level and
// `Around` of the second. Limsa Lominsa needs 102 MB for itself, and there are 234 MB in all, see left() in main.cpp.

struct Poses {
    enum { Close = 7, Around = 18 };
    static u32 most(u32 level, u32 people) { return level == 0 ? std::min(u32(Close), people) : level == 1 ? std::min(u32(Around), people) : people; }
    struct Slot { u8 *at; u32 offset, since; bool taken; };
    std::vector<Slot> of[Body::Levels];
    u32 picture = 8, made = 0, look[Body::Levels] = {}; // made: new poses in this picture
    bool open(std::initializer_list<const Cast *> casts, u32 people) {
        for (u32 l = 0; l < Body::Levels; l++) {
            u32 room = 0;
            for (const Cast *cast : casts) for (const Body *b : cast->bodies) if (l < b->levels.size()) room = std::max(room, (b->rooms(l) + 127) & ~127u);
            if (!room) continue;
            const u32 slots = 4 * most(l, people);
            u8 *local = (u8 *)rsxMemalign(128, room * slots);
            u32 begin;
            if (!local) return false;
            rsxAddressToOffset(local, &begin);
            for (u32 i = 0; i < slots; i++) of[l].push_back({local + i * room, begin + i * room, 0, false});
        }
        return true;
    }
    void drop(Person &p) {
        if (p.level >= 0) of[p.level][p.slot].taken = false, of[p.level][p.slot].since = picture;
        p.level = -1;
    }
    void renew(Person &p, u32 level) {
        std::vector<Slot> &s = of[level];
        for (u32 i = 0; i < s.size(); i++) {
            u32 &n = look[level];
            n = (n + 1) % s.size();
            if (s[n].taken || picture - s[n].since < 3) continue;
            drop(p);
            p.body->shape(p, level, s[n].at);
            s[n].taken = true, p.level = level, p.slot = n, p.bentAt = s[n].offset, made++;
            return;
        }
    }
};

// People who stand and talk or walk about, somewhere they can reach from the place where a map begins.
struct Crowd {
    enum { Folk, Friend, Clerk }; // Most go where they like. His companion is led by battle.h, and whoever has the guildleves stays where she is.
    // Where to, for how many seconds, and since when without getting on. Those of a group stand and talk. And which way to turn, if so.
    struct Mind { float to[2], left, stuck; int how; u32 group, many; float face; bool turns; float glance; s32 at; s32 foe = -1; int part = Folk; }; // glance: for how long they look at somebody, at: him (-1), one of the crowd, or nobody (-2). foe: which one of the beasts it is, see battle.h
    std::vector<Person> people;
    std::vector<Mind> minds;
    std::vector<u32> cells; // That can be reached, not every one of them.
    u32 dice = 1;
    float centre[2] = {};
    s32 busy = -1; // Who is being talked to and stays where he is.
    float chance() { dice ^= dice << 13, dice ^= dice >> 17, dice ^= dice << 5; return (dice >> 8) / 16777216.f; }
    void visitors(bool visible) {
        for (u32 i = 0; i < people.size(); ++i) if (minds[i].foe < 0 && minds[i].part != Friend)
            people[i].shown = visible ? 1 : 0, people[i].ghost = !visible;
    }
    void middle(const Ground &g, u32 cell, float &x, float &z) const { x = g.head.x + (cell % g.head.wide + .5f) * g.head.cell, z = g.head.z + (cell / g.head.wide + .5f) * g.head.cell; }

    void reach(const Ground &g, float x, float z, float radius) {
        cells.clear();
        centre[0] = x, centre[1] = z;
        const int wide = g.head.wide, deep = g.head.deep, cx = int((x - g.head.x) / g.head.cell), cz = int((z - g.head.z) / g.head.cell), r = int(radius / g.head.cell), side = 2 * r + 1;
        if (cx < 0 || cz < 0 || cx >= wide || cz >= deep) return;
        std::vector<u8> seen(side * side);
        std::vector<u32> next(1, u32(cz) * wide + cx);
        seen[r * side + r] = 1;
        for (u32 i = 0; i < next.size(); i++) {
            const int px = next[i] % wide, pz = next[i] / wide;
            float h, n;
            if (!g.cell(px, pz, h)) continue;
            bool open = true;
            for (int k = 0; k < 4; k++) {
                static const int to[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
                const int nx = px + to[k][0], nz = pz + to[k][1], sx = nx - cx + r, sz = nz - cz + r;
                if (!g.cell(nx, nz, n) || fabsf(n - h) > .35f) { open = false; continue; }
                if (sx < 0 || sz < 0 || sx >= side || sz >= side || (sx - r) * (sx - r) + (sz - r) * (sz - r) > r * r || seen[sz * side + sx]) continue;
                seen[sz * side + sx] = 1, next.push_back(u32(nz) * wide + nx);
            }
            if (open && i % 3 == 0) cells.push_back(next[i]);
        }
    }
    bool alone(float x, float z, float room, const Person *but = nullptr) const {
        for (const Person &p : people) if (!p.ghost && &p != but && (p.at[0] - x) * (p.at[0] - x) + (p.at[2] - z) * (p.at[2] - z) < room * room) return false;
        return true;
    }
    // How someone looks: a size, and shares of the colours that are in the pictures.
    void dress(Person &p) {
        static const float hair[][3] = {{.75f, .85f, .95f}, {.3f, .38f, .52f}, {1.5f, 1.85f, 2}, {1.25f, 1.8f, 2.7f}, {.5f, .55f, .62f}, {.6f, .55f, .52f}, {.95f, .68f, .6f}};
        static const float skin[][3] = {{1, 1, 1}, {1, 1, 1}, {.94f, .9f, .86f}, {.7f, .61f, .54f}, {.85f, .77f, .7f}};
        static const float outfit[][3][3] = {{{1, 1, 1}, {1, 1, 1}, {1, 1, 1}}, // Upper part, trousers, leather. Their own colours are in the pictures.
            {{1.12f, .98f, .88f}, {.85f, .82f, .8f}, {.85f, .8f, .76f}}, {{.82f, .9f, 1.08f}, {.8f, .8f, .86f}, {.8f, .76f, .72f}},
            {{.68f, .67f, .68f}, {.72f, .7f, .7f}, {.7f, .66f, .62f}}, {{1.25f, 1.22f, 1.15f}, {1.12f, 1.1f, 1.05f}, {1.05f, 1, .95f}},
            {{.9f, 1.02f, .84f}, {.9f, .9f, .82f}, {.86f, .82f, .74f}}};
        const float (*worn)[3] = outfit[int(chance() * 6)];
        const float *of[Body::Parts] = {skin[int(chance() * 5)], hair[int(chance() * 7)], worn[0], worn[1], worn[2], worn[2]};
        for (int i = 0; i < Body::Parts; i++) memcpy(p.tint[i], of[i], 12);
        p.size = .96f + .07f * chance();
    }
    void leave(Poses &poses) {
        for (Person &p : people) poses.drop(p);
        people.clear(), minds.clear(), busy = -1;
    }
    // Somewhere for a group, or for one who walks about, so far from the middle and where it may be.
    template <class May> bool settle(const Ground &g, u32 first, float least, float most, May may) {
        if (cells.empty()) return false;
        const u32 many = minds[first].many;
        float px, pz, h;
        middle(g, cells[int(chance() * cells.size())], px, pz);
        const float away = sqrtf((px - centre[0]) * (px - centre[0]) + (pz - centre[1]) * (pz - centre[1])), turned = chance() * 6.28f;
        float out = 0;
        if (many > 1) for (u32 i = 0; i < many; i++) out = fmaxf(out, .3f + people[first + i].body->wide / 2);
        if (away < least || away > most || !alone(px, pz, many > 1 ? 3 : 1.6f) || !g.at(px, pz, h) || !may(px, h, pz)) return false;
        for (u32 i = 0; i < many; i++) if (!g.at(px + out * sinf(turned + i * 6.2831853f / many), pz + out * cosf(turned + i * 6.2831853f / many), h)) return false;
        for (u32 i = 0; i < many; i++) {
            Person &p = people[first + i];
            const float a = turned + i * 6.2831853f / many;
            p.put(g, px + out * sinf(a), pz + out * cosf(a));
            p.yaw = many > 1 ? a + 3.1415927f + (chance() - .5f) * .5f : a, p.speed = 0;
            p.time[Body::Stand] = chance() * p.how().length(Body::Stand), p.time[Body::Walk] = chance() * p.how().length(Body::Walk);
            Mind &m = minds[first + i];
            m.to[0] = p.at[0], m.to[1] = p.at[2], m.left = chance() * 4, m.stuck = 0, m.how = 0;
        }
        return true;
    }
    // Everybody from the cast comes up once before anybody comes up again. The first one is him.
    void fill(const Cast &cast, const Ground &g, u32 count, float x, float z) {
        reach(g, x, z, 55);
        dice = 20120919;
        const u32 others = cast.bodies.size() - 1;
        while (people.size() < count) {
            const u32 first = people.size(), many = first >= count * 2 / 5 ? 1 : std::min(count - first, chance() < .5f ? 2u : 3u);
            for (u32 i = 0; i < many; i++) {
                Person p(cast.bodies[others ? 1 + people.size() % others : 0]);
                dress(p);
                p.at[0] = p.at[2] = 1e6f; // Nowhere yet.
                people.push_back(p), minds.push_back({{}, 0, 0, 0, first, many, 0, false, 0, -2});
            }
            bool there = false;
            for (int tries = 0; !there && tries < 200; tries++) there = settle(g, first, 3.5f, first % 4 == 0 ? 14 : first % 4 == 1 ? 28 : 55, [](float, float, float) { return true; });
            if (!there) { people.resize(first), minds.resize(first); break; }
        }
    }
    // He has gone on: whom he left behind and does not see any more turns up again further on, where he does not see it.
    template <class May> void along(const Ground &g, const Person &him, May unseen) {
        const float x = him.at[0] - centre[0], z = him.at[2] - centre[1];
        if (x * x + z * z > 400) reach(g, him.at[0], him.at[2], 55);
        for (u32 i = 0; i < people.size(); i += minds[i].many) {
            bool gone = !people[i].ghost && minds[i].foe < 0 && minds[i].part == Folk;
            for (u32 k = i; k < i + minds[i].many; k++) {
                const float dx = people[k].at[0] - him.at[0], dz = people[k].at[2] - him.at[2];
                gone = gone && people[k].level < 0 && dx * dx + dz * dz > 62 * 62;
            }
            if (gone && settle(g, i, 18, 55, unseen)) return; // One group a picture is enough.
        }
    }
    // Heads turn: those who stand together look at each other, and at him when he comes near.
    void notice(u32 i, const Person *him, float seconds) {
        Person &p = people[i];
        Mind &m = minds[i];
        float near = 1e9f;
        if (him) { const float dx = him->at[0] - p.at[0], dz = him->at[2] - p.at[2]; near = sqrtf(dx * dx + dz * dz); }
        m.glance -= seconds;
        if (s32(i) == busy) m.at = -1, m.glance = 1.5f;
        else if (m.at == -1 && near > 6) m.at = -2;
        else if (m.glance < 0) {
            const float c = chance();
            if (near < 4.5f && c < .55f) m.at = -1, m.glance = 1.5f + 3 * chance();
            else if (m.many > 1 && c < .85f) m.at = m.group + (i - m.group + 1 + int(chance() * (m.many - 1))) % m.many, m.glance = 1 + 4 * chance();
            else m.at = -2, m.glance = 1 + 3 * chance();
        }
        const Person *who = m.at == -1 ? him : m.at >= 0 ? &people[m.at] : nullptr;
        p.gazing = who && who != &p;
        if (p.gazing) p.gaze[0] = who->at[0], p.gaze[1] = who->at[1] + who->body->tall * who->size * .9f, p.gaze[2] = who->at[2];
    }
    void live(const Ground &g, const Person *him, float seconds) {
        for (u32 i = 0; i < people.size(); i++) {
            Person &p = people[i];
            Mind &m = minds[i];
            if (p.ghost || m.foe >= 0 || m.part == Friend) continue;
            if (m.turns) m.turns = false, p.turnTo(m.face);
            notice(i, him, seconds);
            if (s32(i) == busy) { p.step(g, 0, 0, 0, seconds); continue; }
            float x = m.to[0] - p.at[0], z = m.to[1] - p.at[2];
            const float left = sqrtf(x * x + z * z);
            m.left -= seconds;
            if (m.how) {
                if (left < .5f || m.stuck > .6f || m.left < 0) m.how = 0, m.stuck = 0, m.left = 1 + 6 * chance() * chance();
            } else if (m.left < 0 && m.many == 1 && m.part == Folk && !cells.empty()) for (int k = 0; k < 8; k++) {
                middle(g, cells[int(chance() * cells.size())], x, z);
                const float far = sqrtf((x - p.at[0]) * (x - p.at[0]) + (z - p.at[2]) * (z - p.at[2]));
                if (far < 5 || far > 26) continue;
                m.to[0] = x, m.to[1] = z, m.how = chance() < .12f ? 2 : 1, m.left = 30, x -= p.at[0], z -= p.at[2];
                break;
            }
            if (m.how) { // Round whoever is in the way.
                const float n = 1 / fmaxf(left, .01f), ahead = m.how == 2 ? 1.6f : 1.1f;
                x *= n, z *= n;
                auto avoid = [&](const Person &o) {
                    const float dx = o.at[0] - p.at[0], dz = o.at[2] - p.at[2], d = dx * dx + dz * dz;
                    if (&o == &p || d > ahead * ahead || dx * x + dz * z < 0) return;
                    const float side = dx * z - dz * x > 0 ? -1 : 1, push = 1.3f * (1 - sqrtf(d) / ahead);
                    const float sx = z * side * push, sz = -x * side * push;
                    x += sx, z += sz;
                };
                for (const Person &o : people) avoid(o);
                if (him) avoid(*him);
            }
            const float before[2] = {p.at[0], p.at[2]};
            p.step(g, x, z, m.how, seconds);
            if (m.how) {
                float to[3] = {p.at[0], p.at[1], p.at[2]}, y;
                bool met = p.apart(people, to);
                if (him) { const float dx = to[0] - him->at[0], dz = to[2] - him->at[2], r = p.room() + him->room(), d = sqrtf(dx * dx + dz * dz); if (d < r && d > 1e-3f) to[0] += dx / d * (r - d), to[2] += dz / d * (r - d), met = true; }
                if (met && g.at(to[0], to[2], y) && fabsf(y - p.at[1]) < .8f) p.at[0] = to[0], p.at[2] = to[2];
                const float dx = p.at[0] - before[0], dz = p.at[2] - before[1], want = p.speed * seconds * .3f;
                m.stuck = dx * dx + dz * dz < want * want ? m.stuck + seconds : fmaxf(0, m.stuck - seconds);
            }
        }
    }
};
