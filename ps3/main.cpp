// Flies through the maps of FINAL FANTASY XIV 1.23b on a PS3, offline. Reads .zone packs made by tools/maps.py, which
// lie beside the program together with maps.txt, one name a line. Nothing here talks to a server.
//
// With hero.chr there is a character to walk around with. Square goes from walking to flying and back, and lands him
// under the eye if there is ground. And there are people, more or fewer of them as tools/maps.py says. Those further
// away have a simpler body and a new pose only every second or fourth picture, as in A Realm Reborn on the PS3. On a console
// that makes them cost a fifth: 5.6 instead of 30.6 ms for 27 of them. Circle sends them away and brings them back.
//
// With sky.sky there is a sky over the maps outside, and a day of 70 minutes as in Eorzea, with the light it brings. There the
// houses and the hills throw shadows, which people walk through. Their own shadow is a spot on the ground, as it has always been
// and as it was in FINAL FANTASY XII: that was Fred's idea. So nothing that throws a shadow ever moves, but for the sun, and
// the pictures the shadows come from can be made bit by bit over many pictures. What is far away is out of focus.
//
// With a .seen file next to a map nothing is drawn that stands behind something else, as long as one walks. With a .walls file he
// walks on the game's own collision, and with a .lamps file its lamps burn at night, or always where there is no day.
//
// Over all that lie names, gauges, a log, a round map and menus, which ui.h and play.h make.
//
//   walking       left stick walks, or runs when pushed all the way   right stick looks around him   L2 + stick zooms   R2 centres or holds battle lock
//                 L1 runs on by himself. With Stamina on and the weapon out it guards
//                 cross     aims at whoever he stands next to, and once more talks to him     circle   lets go of him
//                 left/right cycle targets or actions, up/down choose party, R3 toggles lock
//   flying        left stick flies    right stick looks    R2, L2 up, down    R1 faster    cross   next spot
//   start         the menu: arrows, cross and circle. It also holds the ways to other places, the time of day, the weather and
//                 who one is, under Support Desk, and what of all this is drawn, under Configuration
//   triangle      large map        square   walk or fly        select   everything that lies over the picture, on and off
//
// Built with -DSELF_TEST it first draws two spots of every map, says how long each takes and saves what it sees as
// pictures. Then it ends, or with -DTHEN_FLY as well, hands over the controls.
#include <malloc.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <vector>

#include <io/pad.h>
#include <lv2/systime.h>
#include <sys/process.h>
#include <sysutil/sysutil.h>
#ifdef REAL_PS3
#include <sysmodule/sysmodule.h>
#endif

#include "hero.h"
#include "hidden.h"
#include "lamps.h"
#include "pack.h"
#include "rsxutil.h"
#include "sky.h"
#include "ui.h"

#ifndef ASSETS
#ifdef REAL_PS3
#define ASSETS "/dev_hdd0/game/XIVV00001/USRDIR/"
#else
#define ASSETS "/app_home/"
#endif
#endif

SYS_PROCESS_PARAM(1001, 0x100000);

#ifndef PICTURES
#define PICTURES 60 // That the self test draws of every spot.
#endif
#ifndef TIMED
#define TIMED 8 // And then one at a time, with a clock.
#endif
#ifndef TELL
#define TELL 5000000 // Millionths of a second between two lines in the log.
#endif
#ifndef WAYS
#define WAYS 12 // In how many ways, see below.
#endif

extern "C" u8 mapVertexShader[], nearVertexShader[], mapFragmentShader[], plainFragmentShader[], edgedFragmentShader[], nearFragmentShader[], portraitFragmentShader[], nearedgedFragmentShader[], nearlayeredFragmentShader[], domeVertexShader[], domeFragmentShader[], cloudVertexShader[], cloudFragmentShader[],
    mapShadeVertexShader[], nearShadeVertexShader[], mapShadeFragmentShader[], plainShadeFragmentShader[], edgedShadeFragmentShader[], nearShadeFragmentShader[], portraitShadeFragmentShader[], nearedgedShadeFragmentShader[], nearlayeredShadeFragmentShader[],
    mapLampVertexShader[], nearLampVertexShader[], mapLampFragmentShader[], plainLampFragmentShader[], edgedLampFragmentShader[], nearLampFragmentShader[], portraitLampFragmentShader[], nearedgedLampFragmentShader[], nearlayeredLampFragmentShader[],
    mapBothVertexShader[], nearBothVertexShader[], mapBothFragmentShader[], plainBothFragmentShader[], edgedBothFragmentShader[], nearBothFragmentShader[], portraitBothFragmentShader[], nearedgedBothFragmentShader[], nearlayeredBothFragmentShader[],
    plainThinFragmentShader[], edgedThinFragmentShader[], mapThinFragmentShader[], plainBoththinFragmentShader[], edgedBoththinFragmentShader[], mapBoththinFragmentShader[],
    castVertexShader[], castFragmentShader[], postVertexShader[], smallFragmentShader[], softFragmentShader[], lensFragmentShader[], moveVertexShader[], moveFragmentShader[], uiVertexShader[], uiFragmentShader[], glowVertexShader[], glowFragmentShader[], plainRichFragmentShader[], edgedRichFragmentShader[], mapRichFragmentShader[], plainRichthinFragmentShader[], edgedRichthinFragmentShader[], mapRichthinFragmentShader[], nearRichFragmentShader[], portraitRichFragmentShader[], nearedgedRichFragmentShader[], nearlayeredRichFragmentShader[],
    plainWholeFragmentShader[], edgedWholeFragmentShader[], mapWholeFragmentShader[], plainWholethinFragmentShader[], edgedWholethinFragmentShader[], mapWholethinFragmentShader[], nearWholeFragmentShader[], portraitWholeFragmentShader[], nearedgedWholeFragmentShader[], nearlayeredWholeFragmentShader[], creaseFragmentShader[], layFragmentShader[];
static const u8 S16N = 1, F16 = 3; // Kinds of numbers in a corner that the SDK has no names for.
static bool running = true;
static void event(u64 what, u64, void *) { if (what == SYSUTIL_EXIT_GAME) running = false; }
static float dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

struct Programs {
    // Two for the corners of a map: Far is plain, Near hands on what bumps need. For the points three of each, which read only
    // the pictures they need: Plain one, Edged one and a mask, Layered two and a mask. The sky has two of its own. FarShade and
    // NearShade are the first two again, with the shadows of the world, and stand in for them while `shaded` is set, and so do the
    // next two with the light of the lamps while `lit` is, and the two after them with both. The last four are those with shadows once
    // more, for the finer ones, while `rich` is set. Caster makes the pictures the shadows
    // come from, and Post works on a finished picture: it makes a small one, a soft one, and all of them one. Move does the last
    // step when the view turns. Over is for what lies over it, and Shimmer for the one he aims at.
    enum { Far, Near, Dome, Clouds, FarShade, NearShade, FarLamp, NearLamp, FarBoth, NearBoth, FarRich, NearRich, FarWhole, NearWhole, Caster, Post, Move, Over, Shimmer, Places };
    enum { Plain, Edged, Layered, Thin, Portrait = Thin, Kinds = 2 * Thin, Small = 0, Soft, Lens, Crease, Lay }; // Thin and the first three: with fewer looks at the shadows, for what is far away
    enum Number { R0, R1, R2, R3, Sun, Up, Kind, Tint, Sky, Glow, Sunlight, Below, Rise, Eye, Size, Haze, West, East, Drift, Cut, L0, L1, L2, Step, G0, G1, G2, Lamp, Numbers };
    enum { Turns = 4 };
    enum Picture { Base, Second, Mask, Bump, Bump2, Shine, Cast, Bright, Folk, Pictures };
    struct Vertex { rsxVertexProgram *vp; void *code; rsxProgramConst *number[Numbers]; } vertices[Places] = {};
    struct Fragment { rsxFragmentProgram *fp; u32 at; s32 unit[Pictures]; std::vector<u32> code; u8 *there; u32 room; } fragments[Places][Kinds] = {};
    bool shaded = false, lit = false, rich = false;
    gcmTexture shadows = {}, folk = {}; // Where the shaded ones look the shadows up. folk: those of people and beasts
    u32 lampsAt = 0;         // Where the light of the lamps lies
    f32 lamp[4] = {}, among[3][4] = {}; // Their colour, and what carries a point of the screen to its place among them
    const Fragment *now = nullptr;
    int place = Far;
    bool load() {
        static const char *const numbers[Numbers] = {"r0", "r1", "r2", "r3", "sun", "up", "kind", "tint", "sky", "glow", "sunlight", "below", "rise", "eye", "size", "haze", "west", "east", "drift", "cut", "l0", "l1", "l2", "step", "g0", "g1", "g2", "lamp"};
        static const char *const pictures[Pictures] = {"base", "second", "mask", "bump", "bump2", "shine", "cast", "bright", "folk"};
        static u8 *const corners[Places] = {mapVertexShader, nearVertexShader, domeVertexShader, cloudVertexShader, mapShadeVertexShader, nearShadeVertexShader, mapLampVertexShader, nearLampVertexShader, mapBothVertexShader, nearBothVertexShader, mapShadeVertexShader, nearShadeVertexShader, mapBothVertexShader, nearBothVertexShader, castVertexShader, postVertexShader, moveVertexShader, uiVertexShader, glowVertexShader};
        static u8 *const points[Places][Kinds] = {{plainFragmentShader, edgedFragmentShader, mapFragmentShader}, {nearFragmentShader, nearedgedFragmentShader, nearlayeredFragmentShader, portraitFragmentShader}, {domeFragmentShader}, {cloudFragmentShader},
                                                  {plainShadeFragmentShader, edgedShadeFragmentShader, mapShadeFragmentShader, plainThinFragmentShader, edgedThinFragmentShader, mapThinFragmentShader},
                                                  {nearShadeFragmentShader, nearedgedShadeFragmentShader, nearlayeredShadeFragmentShader, portraitShadeFragmentShader},
                                                  {plainLampFragmentShader, edgedLampFragmentShader, mapLampFragmentShader}, {nearLampFragmentShader, nearedgedLampFragmentShader, nearlayeredLampFragmentShader, portraitLampFragmentShader},
                                                  {plainBothFragmentShader, edgedBothFragmentShader, mapBothFragmentShader, plainBoththinFragmentShader, edgedBoththinFragmentShader, mapBoththinFragmentShader},
                                                  {nearBothFragmentShader, nearedgedBothFragmentShader, nearlayeredBothFragmentShader, portraitBothFragmentShader},
                                                  {plainRichFragmentShader, edgedRichFragmentShader, mapRichFragmentShader, plainRichthinFragmentShader, edgedRichthinFragmentShader, mapRichthinFragmentShader},
                                                  {nearRichFragmentShader, nearedgedRichFragmentShader, nearlayeredRichFragmentShader, portraitRichFragmentShader},
                                                  {plainWholeFragmentShader, edgedWholeFragmentShader, mapWholeFragmentShader, plainWholethinFragmentShader, edgedWholethinFragmentShader, mapWholethinFragmentShader},
                                                  {nearWholeFragmentShader, nearedgedWholeFragmentShader, nearlayeredWholeFragmentShader, portraitWholeFragmentShader},
                                                  {castFragmentShader}, {smallFragmentShader, softFragmentShader, lensFragmentShader, creaseFragmentShader, layFragmentShader}, {moveFragmentShader}, {uiFragmentShader}, {glowFragmentShader}};
        // One bit for every picture above.
        static const u8 distant[Thin] = {1, 5, 7}, close[Thin] = {1 | 8 | 32, 1 | 4 | 8, 1 | 2 | 4 | 8 | 16}, others[Places][Kinds] = {{}, {}, {0}, {1 | 8}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {1}, {1, 1, 7, 1, 1}, {7}, {1}, {1}};
        const u32 rows = 15 | 1 << Sun, both = rows | 1 << Up | 1 << Kind | 1 << Tint | 1 << Sky | 1 << Haze | 1 << Cut, sunlit = 1 << L0 | 1 << L1 | 1 << L2, hung = 1 << G0 | 1 << G1 | 1 << G2;
        const u32 far = both | 1 << Glow | 1 << Sunlight | 1 << Below | 1 << Rise | 1 << West | 1 << East, near = both | 1 << Eye | 1 << Size;
        const u32 needs[Places] = {far, near, rows | 1 << Glow, rows | 1 << Drift | 1 << Tint | 1 << Glow, far | sunlit, near | sunlit, far | hung | 1 << Lamp, near | hung, far | sunlit | hung | 1 << Lamp, near | sunlit | hung, far | sunlit, near | sunlit, far | sunlit | hung | 1 << Lamp, near | sunlit | hung,
                                   sunlit, 1 << Step, 1 << Step, 0, 15 | 1 << Eye | 1 << Glow | 1 << Kind}; // And for every number.
        for (int p = 0; p < Places; p++) {
            u32 n = 0;
            Vertex &v = vertices[p];
            v.vp = (rsxVertexProgram *)corners[p];
            const bool world = p <= Near || (p >= FarShade && p <= NearWhole), nearby = world && p % 2 == Near, shade = p == FarShade || p == NearShade || p >= FarBoth, lamps = p >= FarLamp && p != FarRich && p != NearRich, finer = p >= FarRich;
            const int turns = nearby ? Turns : 1;
            rsxVertexProgramGetUCode(v.vp, &v.code, &n);
            for (int i = 0; i < Numbers; i++) {
                v.number[i] = needs[p] >> i & 1 ? rsxVertexProgramGetConst(v.vp, numbers[i]) : nullptr;
                if (needs[p] >> i & 1 && !v.number[i]) return false;
            }
            for (int k = 0; k < Kinds; k++) {
                Fragment &f = fragments[p][k];
                f.fp = (rsxFragmentProgram *)points[p][k];
                if (!f.fp) continue;
                void *pixels = nullptr;
                rsxFragmentProgramGetUCode(f.fp, &pixels, &n);
                // A near one has its light written into it, so there are four of it, and the light goes into one the RSX is done with.
                f.code.assign((const u32 *)pixels, (const u32 *)pixels + n / 4), f.room = (n + 63) & ~63u;
                f.there = (u8 *)rsxMemalign(64, f.room * turns);
                if (!f.there) return false;
                for (int i = 0; i < turns; i++) toLocal(f.there + f.room * i, f.code.data(), n);
                rsxAddressToOffset(f.there, &f.at);
                const u32 wants = world ? (nearby ? close : distant)[k % Thin] | (shade ? 1 << Cast : 0) | (lamps ? 1 << Bright : 0) | (finer && (nearby || k < Thin) ? 1 << Folk : 0) : others[p][k];
                for (int i = 0; i < Pictures; i++) {
                    f.unit[i] = wants >> i & 1 ? rsxFragmentProgramGetAttribIndex(f.fp, pictures[i]) : -1;
                    if (wants >> i & 1 && f.unit[i] < 0) return false;
                    if (world && !nearby && k >= Thin && i != Folk && f.unit[i] != fragments[p][k - Thin].unit[i]) thin = false; // They take each other's place while the pictures stay where they are.
                }
            }
        }
        return true;
    }
    // The light. The near programs hold it in themselves: each of its numbers stands in the steps that use it, with its two
    // halves the other way round. A day moves slowly, so they are written anew only when one would see it, and until then the
    // far ones stay with the same light, too.
    Light day = {};
    f32 hangs[3] = {}; // The light of the lamps that stands in them
    int turn = 0;
    bool thin = true;
    void light(const Light &l) {
        const f32 *a = l.sunlight, *b = day.sunlight; // And below and rise
        f32 most = 0;
        for (int i = 0; i < 12; i++) most = fmaxf(most, fabsf(a[i] - b[i]));
        if (lit) for (int i = 0; i < 3; i++) most = fmaxf(most, fabsf(lamp[i] - hangs[i]));
        if (most < .004f) {
            Light keep = l;
            memcpy(keep.sunlight, day.sunlight, sizeof(f32) * 12), day = keep;
            return;
        }
        day = l, turn = (turn + 1) % Turns, now = nullptr, memcpy(hangs, lamp, sizeof hangs);
        for (int p : {Near, NearShade, NearLamp, NearBoth, NearRich, NearWhole}) for (Fragment &f : fragments[p]) {
            if (!f.fp) continue;
            const struct { const char *name; const f32 *v; } all[4] = {{"sunlight", day.sunlight}, {"below", day.below}, {"rise", day.rise}, {"glowing", hangs}};
            for (auto &a : all) {
                if (a.v == hangs && f.unit[Bright] < 0) continue;
                u32 count = 0;
                rsxProgramConst *c = rsxFragmentProgramGetConst(f.fp, a.name);
                const u32 *where = c ? rsxFragmentProgramGetConstOffsets(f.fp, c, &count) : nullptr;
                for (u32 i = 0; i < count; i++) for (int k = 0; k < 3; k++) {
                    u32 v;
                    memcpy(&v, &a.v[k], 4);
                    if (where[i] / 4 + k < f.code.size()) f.code[where[i] / 4 + k] = v >> 16 | v << 16;
                }
            }
            u8 *to = f.there + f.room * turn;
            toLocal(to, f.code.data(), f.code.size() * 4);
            rsxAddressToOffset(to, &f.at);
        }
    }
    void begin(int which) { // The numbers of one program mean nothing to the other.
        place = which > Near || !(shaded || lit) ? which : which + (!lit ? rich ? FarRich : FarShade : shaded ? rich ? FarWhole : FarBoth : FarLamp), now = nullptr;
        rsxLoadVertexProgram(context, vertices[place].vp, vertices[place].code);
        if (which > Near) return;
        set(Sky, day.haze), set(Haze, day.shape);
        if (lit) for (int i = 0; i < 3; i++) set(Number(G0 + i), among[i]);
        if (lit && which == Far) set(Lamp, lamp);
        if (which == Far) set(Sunlight, day.sunlight), set(Below, day.below), set(Rise, day.rise), set(West, day.west), set(East, day.east);
    }
    const Fragment &use(int kind) {
        const Fragment &f = fragments[place][kind];
        if (now == &f) return f;
        rsxLoadFragmentProgramLocation(context, f.fp, f.at, GCM_LOCATION_RSX), now = &f;
        for (int i : {Cast, Folk}) {
            if (f.unit[i] < 0) continue;
            const u8 unit = f.unit[i];
            rsxLoadTexture(context, unit, i == Cast ? &shadows : &folk);
            rsxTextureControl(context, unit, GCM_TRUE, 0, 0, GCM_TEXTURE_MAX_ANISO_1);
            rsxTextureFilter(context, unit, 0, GCM_TEXTURE_LINEAR, GCM_TEXTURE_LINEAR, GCM_TEXTURE_CONVOLUTION_QUINCUNX); // Four neighbours are compared, and then mixed.
            // 1 where what the sun sees first is no nearer to it than the point. The name is meant the other way round than in OpenGL.
            rsxTextureWrapMode(context, unit, GCM_TEXTURE_CLAMP_TO_EDGE, GCM_TEXTURE_CLAMP_TO_EDGE, GCM_TEXTURE_CLAMP_TO_EDGE, 0, GCM_TEXTURE_ZFUNC_GEQUAL, 0);
        }
        if (f.unit[Bright] >= 0) hang(f.unit[Bright]);
        return f;
    }
    void hang(u8 unit) const; // The light of the lamps as a picture
    void set(Number n, const float *v) const { rsxSetVertexProgramParameter(context, vertices[place].vp, vertices[place].number[n], v); }
};
static Programs programs;
static u32 whiteAt = 0, blackAt = 0;
static const float Bumps = 30, TerrainBumps = 90; // The two layers of ground fade over three times the distance in near.vcg.

struct Map {
    PackHead head;
    bool lowerLaNoscea = false;
    std::vector<u8> tables;            // Everything before the corners, in main memory.
    std::vector<u32> begin;            // The first place of every model, places being in the order of models.
    std::vector<u8> plant;             // Models of nothing but cards with holes.
    u8 *local = nullptr;               // Corners, indices and textures, in the memory of the RSX.
    u32 localAt = 0;
    const PackTexture *textures = nullptr;
    const PackMaterial *materials = nullptr;
    const PackMesh *meshes = nullptr;
    const PackModel *models = nullptr;
    const PackPlace *places = nullptr;

    void close() {
        if (local) { waitRsx(); rsxFree(local); }
        local = nullptr;
        tables.clear(), begin.clear(), plant.clear();
    }

    const char *open(const char *path) {
        close();
        FILE *f = fopen(path, "rb");
        if (!f) return "is missing";
        const char *wrong = read(f);
        fclose(f);
        if (wrong) close();
        return wrong;
    }

    const char *read(FILE *f) {
        static_assert(sizeof(head) <= 512, "");
        if (fread(&head, sizeof head, 1, f) != 1 || memcmp(head.magic, "XZN3", 4)) return "is not a pack for this viewer (tools/maps.py makes it anew)";
        const u32 first = head.at[5];
        if (first < 512 || first > head.size || head.size - first > 200u << 20 || head.spots > 16) return "is damaged";
        tables.resize(first);
        if (fseek(f, 0, SEEK_SET) || fread(tables.data(), first, 1, f) != 1) return "ends too early";
        const u32 sizes[5] = {sizeof(PackTexture), sizeof(PackMaterial), sizeof(PackMesh), sizeof(PackModel), sizeof(PackPlace)};
        const u32 counts[5] = {head.textures, head.materials, head.meshes, head.models, head.places};
        for (int i = 0; i < 5; i++) if (head.at[i] > first || counts[i] > (first - head.at[i]) / sizes[i]) return "is damaged";
        textures = (const PackTexture *)&tables[head.at[0]], materials = (const PackMaterial *)&tables[head.at[1]];
        meshes = (const PackMesh *)&tables[head.at[2]], models = (const PackModel *)&tables[head.at[3]], places = (const PackPlace *)&tables[head.at[4]];
        begin.assign(head.models + 1, 0), plant.assign(head.models, 0);
        for (u32 i = 0; i < head.places; i++) {
            if (places[i].model >= head.models) return "is damaged";
            begin[places[i].model + 1]++;
        }
        for (u32 i = 0; i < head.models; i++) {
            const PackModel &m = models[i];
            if (m.first > head.meshes || m.count > head.meshes - m.first) return "is damaged";
            if (m.levels > 8 || (m.levels && (m.far > head.meshes || m.count * m.levels > head.meshes - m.far))) return "is damaged";
            begin[i + 1] += begin[i];
            plant[i] = m.count > 0;
            for (u32 k = m.first; k < m.first + m.count; k++) {
                if (meshes[k].material >= head.materials) return "is damaged";
                if (!(materials[meshes[k].material].flags & Test)) plant[i] = 0;
            }
        }
        // The rest goes to the RSX in pieces. The console takes only whole words there, which toLocal sees to.
        const u32 bytes = head.size - first, piece = 1 << 20;
        local = (u8 *)rsxMemalign(128, (bytes + 127) & ~127u);
        if (!local) return "does not fit into video memory";
        rsxAddressToOffset(local, &localAt);
        std::vector<u8> part(piece);
        for (u32 done = 0; done < bytes;) {
            const u32 n = bytes - done < piece ? bytes - done : piece;
            if (fread(part.data(), n, 1, f) != 1) return "ends too early";
            turnColours(part.data(), done, n);
            toLocal(local + done, part.data(), n);
            done += n;
        }
        rsxInvalidateVertexCache(context);
        rsxInvalidateTextureCache(context, GCM_INVALIDATE_TEXTURE);
        return nullptr;
    }

    // Plain colours are little-endian words in the game. DXT blocks are read the same everywhere.
    void turnColours(u8 *data, u32 from, u32 n) const {
        const u32 base = head.at[7] - head.at[5];
        for (u32 i = 0; i < head.textures; i++) {
            if (textures[i].format != 8) continue;
            const u32 a = base + textures[i].at, b = a + textures[i].size;
            for (u32 at = a > from ? a : from; at + 4 <= b && at + 4 <= from + n; at += 4) {
                u8 *p = data + (at - from), x = p[0], y = p[1];
                p[0] = p[3], p[1] = p[2], p[2] = y, p[3] = x;
            }
        }
    }

    u32 vertices(const PackMesh &m) const { return localAt + m.vertexAt; }
    u32 indices(const PackMesh &m) const { return localAt + head.at[6] - head.at[5] + m.indexAt; }
    u32 pixels(const PackTexture &t) const { return localAt + head.at[7] - head.at[5] + t.at; }
};
static Map map;
static Hidden hidden;
static Sky sky;
static Lamps lamps;
static f32 passed = 1 / 60.f; // Seconds since the picture before this one
static bool skyOver = true; // The test turns it off to see what it costs.

static Cast cast;
static Person hero;
static Ground ground;
static Poses poses;
static Crowd crowd;
static bool walking = false;
enum { Most = 42 }; // People, with him.
static struct { bool away = false; } people; // Whether the others are not here.
static bool swinging = true; // Hair, tails and clothes.
static struct { const Person *who = nullptr; float all = 0, edge = 0, halo = 0; } shine; // The one who shines, and how much
struct Seen { Person *p; float away; };
static std::vector<Seen> seen;
static Cast gear;    // Beasts and weapons, out of fight.chr
struct Held {
    Person item[Equipment::Slots];
    void load(u32 set) { // Which of the sets in fight.chr
        for (u32 i = 0; i < gear.sets[set].count; ++i) item[i] = Person(gear.bodies[gear.sets[set].items[i].model]);
    }
    void drop() { for (Person &p : item) poses.drop(p); }
};
static Held weapons;
#include "cues.h"
static Cues cues;
#include "battle.h"
static Battle battle;

static u32 sceneryQuality = 0;

static void setPicture(u8 unit, const PackTexture *p, u32 at, u32 rows = 0, u32 quality = 0) { // rows: how far one is from the next, where that is not its width
    gcmTexture t;
    memset(&t, 0, sizeof t);
    t.dimension = GCM_TEXTURE_DIMS_2D, t.cubemap = GCM_FALSE, t.depth = 1, t.location = GCM_LOCATION_RSX;
    t.remap = GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_B_SHIFT | GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_G_SHIFT |
              GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_R_SHIFT | GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_A_SHIFT |
              GCM_TEXTURE_REMAP_COLOR_B << GCM_TEXTURE_REMAP_COLOR_B_SHIFT | GCM_TEXTURE_REMAP_COLOR_G << GCM_TEXTURE_REMAP_COLOR_G_SHIFT |
              GCM_TEXTURE_REMAP_COLOR_R << GCM_TEXTURE_REMAP_COLOR_R_SHIFT | GCM_TEXTURE_REMAP_COLOR_A << GCM_TEXTURE_REMAP_COLOR_A_SHIFT;
    if (p && p->swap) t.remap ^= (GCM_TEXTURE_REMAP_COLOR_G ^ GCM_TEXTURE_REMAP_COLOR_A) << GCM_TEXTURE_REMAP_COLOR_G_SHIFT; // Some bumps keep the way up in alpha.
    t.width = t.height = 8, t.pitch = 32, t.mipmap = 1, t.offset = at ? at : whiteAt;
    t.format = GCM_TEXTURE_FORMAT_A8R8G8B8 | GCM_TEXTURE_FORMAT_LIN;
    if (p) {
        t.width = p->width, t.height = p->height, t.offset = at, t.pitch = rows ? rows : p->width * 4;
        if (p->format != 8) { // The sizes of the game are all powers of two, and its small pictures follow the large one.
            t.format = p->format == 1 ? GCM_TEXTURE_FORMAT_DXT1 : p->format == 3 ? GCM_TEXTURE_FORMAT_DXT23 : GCM_TEXTURE_FORMAT_DXT45;
            t.pitch = 0, t.mipmap = p->mips;
        }
    }
    rsxLoadTexture(context, unit, &t);
    // Signed bias in 256ths of a mip level. Keep the finer picture half a level longer, or a whole level.
    const u16 bias = t.mipmap > 1 ? u16(-128 * int(quality)) : 0;
    const u8 samples = quality == 2 ? GCM_TEXTURE_MAX_ANISO_16 : quality ? GCM_TEXTURE_MAX_ANISO_8 : GCM_TEXTURE_MAX_ANISO_4;
    rsxTextureControl(context, unit, GCM_TRUE, 0, (t.mipmap - 1) << 8, t.mipmap > 1 ? samples : GCM_TEXTURE_MAX_ANISO_1);
    rsxTextureFilter(context, unit, bias, t.mipmap > 1 ? GCM_TEXTURE_LINEAR_MIPMAP_LINEAR : GCM_TEXTURE_LINEAR, GCM_TEXTURE_LINEAR, GCM_TEXTURE_CONVOLUTION_QUINCUNX);
    rsxTextureWrapMode(context, unit, GCM_TEXTURE_REPEAT, GCM_TEXTURE_REPEAT, GCM_TEXTURE_REPEAT, 0, GCM_TEXTURE_ZFUNC_LESS, 0);
}

void Programs::hang(u8 unit) const {
    static const PackTexture p = {8, 1, Lamps::Points * Lamps::Tiles, Lamps::Points, 0, 0, 0};
    setPicture(unit, &p, lampsAt);
    rsxTextureWrapMode(context, unit, GCM_TEXTURE_CLAMP_TO_EDGE, GCM_TEXTURE_CLAMP_TO_EDGE, GCM_TEXTURE_CLAMP_TO_EDGE, 0, GCM_TEXTURE_ZFUNC_LESS, 0);
}

static void setPicture(u8 unit, s32 number, u32 quality = 0) {
    if (number < 0) setPicture(unit, nullptr, 0);
    else setPicture(unit, &map.textures[number], map.pixels(map.textures[number]), 0, quality);
}

#include "lock.h"

struct Camera {
    float eye[3] = {}, yaw = 0, pitch = 0;
    float forward[3], right[3], up[3], row[4][4], across, tall;
    void stand(const float *spot) {
        for (int i = 0; i < 3; i++) eye[i] = spot[i];
        yaw = spot[3] * .0174533f, pitch = -.05f;
    }
    // Behind him, as far as nothing stands in between. It comes closer at once, and goes back softly when there is room again.
    float free = 0;
    void follow(const float *who, float far, float high = 1.35f, float seconds = 0) {
        const float c = cosf(pitch), d[3] = {sinf(yaw) * c, sinf(pitch), cosf(yaw) * c}, from[3] = {who[0], who[1] + high, who[2]};
        if (ground.walls) {
            const float side[3] = {-cosf(yaw), 0, sinf(yaw)}, over[3] = {-d[1] * sinf(yaw), c, -d[1] * cosf(yaw)}, back[3] = {-d[0], -d[1], -d[2]};
            float room = far + .3f;
            for (int i = 0; i < 5; i++) { // The eye is as wide as what it sees right before it.
                const float a = i == 1 ? .2f : i == 2 ? -.2f : 0, b = i == 3 ? .16f : i == 4 ? -.16f : 0, at[3] = {from[0] + side[0] * a + over[0] * b, from[1] + over[1] * b, from[2] + side[2] * a + over[2] * b};
                room = fminf(room, ground.walls.see(at, back, far + .3f));
            }
            room = fmaxf(.45f, room - .3f);
            free = seconds > 0 && free > 0 && room > free ? fminf(room, free + fmaxf(1.2f, (room - free) * 6) * seconds) : room;
            for (int i = 0; i < 3; i++) eye[i] = from[i] - d[i] * free;
            return;
        }
        float free = .5f;
        for (float t = .5f; t <= far; t += .15f) {
            float y;
            const float x = from[0] - d[0] * (t + .3f), z = from[2] - d[2] * (t + .3f);
            if (!ground.at(x, z, y) || y + .25f > from[1] - d[1] * t) break;
            free = t;
        }
        for (int i = 0; i < 3; i++) eye[i] = from[i] - d[i] * free;
    }
    void aim() {
        const float c = cosf(pitch), n = .1f, f = 6000;
        forward[0] = sinf(yaw) * c, forward[1] = sinf(pitch), forward[2] = cosf(yaw) * c;
        right[0] = -cosf(yaw), right[1] = 0, right[2] = sinf(yaw);
        up[0] = right[1] * forward[2] - right[2] * forward[1], up[1] = right[2] * forward[0] - right[0] * forward[2], up[2] = right[0] * forward[1] - right[1] * forward[0];
        // Widest third-person lens from the 1.23b camera. Keep the wider view for scouting in flight.
        tall = walking ? 2.f * 18.f / 15.0876f : 1.7320508f;
        across = tall / aspect_ratio;
        const float z = (f + n) / (f - n), w = -2 * f * n / (f - n);
        for (int i = 0; i < 3; i++) row[0][i] = across * right[i], row[1][i] = tall * up[i], row[2][i] = z * forward[i], row[3][i] = forward[i];
        row[0][3] = -across * dot(right, eye), row[1][3] = -tall * dot(up, eye), row[2][3] = w - z * dot(forward, eye), row[3][3] = -dot(forward, eye);
    }
    bool sees(const float *ball, float reach) const {
        const float d[3] = {ball[0] - eye[0], ball[1] - eye[1], ball[2] - eye[2]}, r = ball[3], along = dot(d, forward), ahead = along > 0 ? along : 0;
        if (along < -r || along > reach + r) return false;
        return fabsf(dot(d, right)) <= ahead / across + r * sqrtf(1 + 1 / (across * across)) && fabsf(dot(d, up)) <= ahead / tall + r * sqrtf(1 + 1 / (tall * tall));
    }
};
static Camera camera;

struct Placed { float r[4][4], l[3][4], sun[4], up[4], away; const PackPlace *place; };
static std::vector<Placed> placed;
struct Group { u32 model, level, first, end, near, terrain, beyond; float away; }; // Places of a model that show the same version of it, near ones first, up to near with bumps (terrain for layered ground), and from beyond on without shadows and lamps.
static std::vector<Group> groups;
struct Counts { u32 places, draws, triangles; };
// The light for the next picture: of the day where the sky is open, or else what tools/maps.py says. And that of the lamps.
static bool deepShade(); // Whether the shadows are deep, see Shadows.
static void environment();
// Tilt the sky light away from the sun so the shaded side still shows the direction of a bump.
// Both near and distant surfaces use this same direction, in their own coordinates.
static float skyLight[3];
static void ambientLight(Light &l) {
    const float tilt = deepShade() ? .45f : 0;
    skyLight[0] = -tilt * l.toSun[0], skyLight[2] = -tilt * l.toSun[2];
    skyLight[1] = sqrtf(fmaxf(0, 1 - skyLight[0] * skyLight[0] - skyLight[2] * skyLight[2]));
    if (deepShade()) for (int k = 0; k < 3; k++) {
        // Keep a level surface at its old brightness. Give the sky a little of the ground's light.
        const float take = .18f * l.below[k];
        l.below[k] -= take;
        l.rise[k] = (l.rise[k] + take) * (2 / (1 + skyLight[1]));
    }
    programs.light(l);
}
static void lightUp() {
    static constexpr f32 Strong = 2.4f; // Twice what stands in their picture, and a little more
    if ((programs.lit = lamps.live(walking ? hero.at : camera.eye, sky ? sky.hour : 12))) {
        for (int k = 0; k < 3; k++) programs.lamp[k] = lamps.head.colour[k] * lamps.much * Strong, lamps.row(k, camera.eye, camera.right, camera.up, camera.forward, camera.across, camera.tall, programs.among[k]);
        programs.lamp[3] = 3.9f, programs.lampsAt = lamps.at[lamps.shown]; // They fade out from 58 to 78 m.
    }
    if (sky && map.head.open) {
        Light l;
        const float ahead[3] = {sinf(camera.yaw), 0, cosf(camera.yaw)};
        sky.light(l, ahead, camera.right, camera.across);
        if (deepShade()) { // Darker in the shade, and a sun one can feel
            static const f32 sun[3] = {1.24f, 1.15f, 1.02f}, shade[3] = {.89f, .91f, .95f};
            // In the field leave less sky light under the trees, without darkening the towns or the night.
            const f32 day = map.lowerLaNoscea ? fminf(1, fmaxf(0, sky.sun[1] * 2)) : 0;
            for (int k = 0; k < 3; k++) {
                const f32 ambient = shade[k] * (1 - day * (k == 2 ? .07f : .14f));
                l.sunlight[k] *= sun[k] * (1 + .06f * day), l.below[k] *= ambient, l.rise[k] *= ambient;
            }
        }
        return ambientLight(l);
    }
    Light l = {};
    for (int k = 0; k < 3; k++) l.toSun[k] = map.head.toSun[k], l.sunlight[k] = map.head.sunlight[k], l.below[k] = map.head.below[k], l.rise[k] = map.head.rise[k], l.haze[k] = l.west[k] = l.east[k] = map.head.sky[k] / 255.f;
    if (programs.lit) for (f32 *v : {l.sunlight, l.below, l.rise}) for (int k = 0; k < 3; k++) v[k] *= .42f; // Without them it had to be brighter.
    l.shape[1] = 1 / 1600.f, l.shape[2] = 2, l.shape[3] = .85f;
    ambientLight(l);
}
// For the clock, one thing at a time turned off or done another way: what is known to be hidden drawn too, no bumps and shine, and a picture of eight points, which leaves only the corners' work.
static struct { bool all, flat, corners, thick, whole; } ways; // thick: four looks at the shadows everywhere. whole: the RSX gets nothing before all of a picture is there.

static struct { f32 small = 4, plants = 2, coarse = .7f; } cuts; // How much less of what is out of focus is drawn, at its worst: see draw()

static u32 idle = 0; // How often the RSX had nothing to do when a picture was begun

// The RSX begins with what is there while the rest of the picture is still being put together.
static void handOver() { if (!ways.whole) rsxFlushBuffer(context); }

// What is drawn into a picture has to have arrived there before the picture is looked at.
static void settle() {
    static u32 turn = 0;
    rsxSetWriteBackendLabel(context, 253, ++turn), rsxSetWaitLabel(context, 253, turn);
    rsxInvalidateTextureCache(context, GCM_INVALIDATE_TEXTURE);
}
static void window(u32 x, u32 y, u32 w, u32 h, bool upright) { // Where a picture goes, all of it. Not upright: its first row is at -1.
    const f32 scale[4] = {w * .5f, h * (upright ? -.5f : .5f), .5f, 0}, offset[4] = {x + w * .5f, y + h * .5f, .5f, 0};
    rsxSetViewport(context, x, y, w, h, 0, 1, scale, offset);
    rsxSetScissor(context, x, y, w, h);
    for (int i = 0; i < 8; i++) rsxSetViewportClip(context, i, x + w, y + h);
}
// The four numbers that turn a place in a model's box into one along a row of the world: x, y, z and one more.
static void along(const f32 *row, const PackPlace &p, const PackModel &model, f32 *to) {
    f32 t[4] = {0, 0, 0, row[3]};
    for (int k = 0; k < 4; k++) t[k] += row[0] * p.row[0][k] + row[1] * p.row[1][k] + row[2] * p.row[2][k];
    for (int k = 0; k < 3; k++) to[k] = t[k] * model.half[k];
    to[3] = t[3] + t[0] * model.middle[0] + t[1] * model.middle[1] + t[2] * model.middle[2];
}

// The shadows of the world, from the sun or the moon. Two pictures of how deep the world is, seen from there, lie next to each
// other: what is within Near metres of the middle, and what is within Wide. shade.fcg looks both up. There are two such pairs.
// One is in use while the other is being made, a part of it with every picture on the screen, as neither the houses nor the light
// move much in that time.
//
// That is how it is when they are light. When they are deep there is a third part between the two, which reaches 60 m, and the far one goes on
// to 180. And whoever is near throws a shadow of his own shape: their bodies go into a picture of their own, for every picture on the
// screen, as they do move. Then the shade is darker and the sun a little warmer, too, see lightUp.
struct Shadows {
    enum { Side = 1024, Parts = 16, Rings = 3 };
    static constexpr f32 Near = 20, Wide = 160, Deep = 400, Middle = 60, Widest = 180, Folk = 10; // Folk: for people. Middle and Widest: when they are deep.
    // Deep: as far up and down along the light. The same numbers stand in shade.fcg.
    struct Pair { u32 at; f32 row[3][4]; f32 sun[3]; } pairs[2];
    struct Item { u32 place; u16 level; u8 ring; };
    std::vector<Item> items;
    u32 done = 0, share = 1, triangles = 0, draws = 0, all = 0; // triangles and draws: for the last picture on the screen. all: of a whole pair
    s32 shown = -1, making = -1;
    u32 folkAt = 0, bodies = 0;
    bool on = true, deep = true, room = false;
    u32 rings() const { return deep ? 3 : 2; }
    f32 half(u32 ring) const { return !ring ? Near : !deep ? Wide : ring == 1 ? Middle : Widest; }

    bool open() {
        for (Pair &p : pairs) {
            void *local = rsxMemalign(128, Side * Rings * Side * 2);
            if (!local) return false;
            rsxAddressToOffset(local, &p.at);
        }
        void *local = rsxMemalign(128, Side * Side * 2);
        if (!local) return false;
        rsxAddressToOffset(local, &folkAt);
        return room = true;
    }
    void forget() { shown = making = -1; } // Another map
    bool wanted() const { return on && room && sky && map.head.open; }

    void start(const f32 *middle) {
        making = shown == 0 ? 1 : 0, done = 0, items.clear(), all = 0;
        Pair &p = pairs[making];
        const f32 *sun = programs.day.toSun, flat = fmaxf(1e-3f, sqrtf(sun[0] * sun[0] + sun[2] * sun[2]));
        memcpy(p.sun, sun, sizeof p.sun);
        const f32 x[3] = {sun[2] / flat, 0, -sun[0] / flat}, y[3] = {sun[1] * x[2] - sun[2] * x[1], sun[2] * x[0] - sun[0] * x[2], sun[0] * x[1] - sun[1] * x[0]};
        // The middle moves by whole points of the wide one, or the edges would tremble.
        const f32 step = 2 * half(rings() - 1) / Side, cx = floorf(dot(x, middle) / step + .5f) * step, cy = floorf(dot(y, middle) / step + .5f) * step, cz = dot(sun, middle);
        for (int k = 0; k < 3; k++) p.row[0][k] = x[k] * .25f / Near, p.row[1][k] = y[k] * .5f / Near, p.row[2][k] = -sun[k] * .5f / Deep;
        p.row[0][3] = .25f - cx * .25f / Near, p.row[1][3] = .5f - cy * .5f / Near, p.row[2][3] = .5f + cz * .5f / Deep;
        for (u32 ring = 0; ring < rings(); ring++) {
            const f32 half = this->half(ring), point = 2 * half / Side;
            for (u32 m = 0; m < map.head.models; m++) {
                const PackModel &model = map.models[m];
                for (u32 i = map.begin[m]; i < map.begin[m + 1]; i++) {
                    const f32 *ball = map.places[i].ball;
                    if (fabsf(dot(x, ball) - cx) > half + ball[3] || fabsf(dot(y, ball) - cy) > half + ball[3] || fabsf(dot(sun, ball) - cz) > Deep - ball[3] || ball[3] < point * (ring ? 2.5f : 1.5f)) continue;
                    u32 level = 0; // Wrong by half a point at most.
                    while (level < model.levels && map.meshes[model.far + level * model.count].off * ball[3] < point * .5f) level++;
                    items.push_back({i, u16(level), u8(ring)});
                    const u32 first = level ? model.far + (level - 1) * model.count : model.first;
                    for (u32 k = first; k < first + model.count; k++) if (!(map.materials[map.meshes[k].material].flags & Blend)) all += map.meshes[k].indices / 3;
                }
            }
        }
        share = all / (deep ? Parts * 3 / 2 : Parts) + 1; // Three rings take 24 pictures, so that each of them has no more to do than with two.
    }
    void draw() { // The next part of the pair that is being made, or all of it if there is none to show yet.
        const Pair &p = pairs[making];
        const bool rest = shown < 0;
        setDepthTarget(p.at, Side * rings() * 2, Side * rings(), Side);
        rsxSetColorMask(context, 0), rsxSetColorMaskMrt(context, 0);
        rsxSetZCullEnable(context, GCM_FALSE, GCM_FALSE);
        rsxSetDepthTestEnable(context, GCM_TRUE), rsxSetDepthFunc(context, GCM_LEQUAL), rsxSetDepthWriteEnable(context, GCM_TRUE);
        rsxSetCullFaceEnable(context, GCM_FALSE), rsxSetBlendEnable(context, GCM_FALSE), rsxSetAlphaTestEnable(context, GCM_FALSE);
        if (!done) {
            window(0, 0, Side * rings(), Side, false);
            rsxSetClearDepthStencil(context, 0xffffffff);
            rsxClearSurface(context, GCM_CLEAR_Z);
        }
        rsxSetPolygonOffsetFillEnable(context, GCM_TRUE);
        rsxInvalidateVertexCache(context);
        programs.begin(Programs::Caster);
        const Programs::Fragment &f = programs.use(Programs::Plain);
        s32 last = -2, side = -1;
        u32 test = ~0u;
        for (; done < items.size() && (rest || triangles < share); done++) {
            const Item &item = items[done];
            if (side != item.ring) {
                side = item.ring;
                const u32 left = side * Side;
                window(left, 0, Side, Side, false);
                // Nothing should lie in its own shadow: a little deeper, by how steep it is and by 4 cm, or 20 where a point is 31 cm large.
                rsxSetPolygonOffset(context, 2.5f, !side ? 3 : deep && side == 1 ? 7 : 16);
                if (side) rsxSetScissor(context, left + 2, 2, Side - 4, Side - 4); // Its rim stays empty: what lies outside is lit.
            }
            const PackPlace &place = map.places[item.place];
            const PackModel &model = map.models[place.model];
            const f32 k = Near / half(side);
            for (int a = 0; a < 3; a++) { // From where shade.fcg looks to the corners of the picture, -1 to 1.
                const f32 *r = p.row[a], much = a == 0 ? 4 * k : a == 1 ? 2 * k : 2, less = a == 2 ? 1 : k;
                const f32 row[4] = {r[0] * much, r[1] * much, r[2] * much, r[3] * much - less};
                f32 to[4];
                along(row, place, model, to);
                programs.set(Programs::Number(Programs::L0 + a), to);
            }
            const u32 first = item.level ? model.far + (item.level - 1) * model.count : model.first;
            for (u32 m = first; m < first + model.count; m++) {
                const PackMesh &mesh = map.meshes[m];
                const PackMaterial &a = map.materials[mesh.material];
                if (!mesh.indices || a.flags & Blend) continue;
                const s32 picture = a.flags & Test ? a.base : -1;
                if (picture != last) setPicture(f.unit[Programs::Base], last = picture);
                const u32 limit = a.flags & Test ? a.limit : ~0u;
                if (limit != test) {
                    if (~limit) rsxSetAlphaFunc(context, GCM_GREATER, limit);
                    rsxSetAlphaTestEnable(context, ~limit ? GCM_TRUE : GCM_FALSE), test = limit;
                }
                const u32 at = map.vertices(mesh);
                rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0, at, 28, 4, S16N, GCM_LOCATION_RSX);
                rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_TEX0, 0, at + 16, 28, 4, F16, GCM_LOCATION_RSX);
                rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES, map.indices(mesh), mesh.indices, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
                draws++, triangles += mesh.indices / 3;
            }
        }
        if (done < items.size()) return;
        settle();
        shown = making, making = -1;
    }
    // Before a picture is begun, when its light is known. Afterwards the programs know whether there are shadows and where.
    void live(const f32 *middle) {
        triangles = draws = 0;
        programs.shaded = programs.rich = false;
        if (!wanted()) return forget();
        const f32 *sun = programs.day.toSun;
        if (shown >= 0 && dot(pairs[shown].sun, sun) < .97f) forget(); // The moon has taken over, or somebody turns the clock fast.
        if (making < 0) start(middle);
        draw();
        rsxSetAlphaTestEnable(context, GCM_FALSE);
        programs.shaded = true;
        gcmTexture &t = programs.shadows;
        memset(&t, 0, sizeof t);
        t.format = GCM_TEXTURE_FORMAT_DEPTH16 | GCM_TEXTURE_FORMAT_LIN, t.mipmap = 1, t.dimension = GCM_TEXTURE_DIMS_2D, t.cubemap = GCM_FALSE, t.location = GCM_LOCATION_RSX;
        t.remap = GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_B_SHIFT | GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_G_SHIFT | GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_R_SHIFT |
                  GCM_TEXTURE_REMAP_TYPE_REMAP << GCM_TEXTURE_REMAP_TYPE_A_SHIFT | GCM_TEXTURE_REMAP_COLOR_B << GCM_TEXTURE_REMAP_COLOR_B_SHIFT | GCM_TEXTURE_REMAP_COLOR_G << GCM_TEXTURE_REMAP_COLOR_G_SHIFT |
                  GCM_TEXTURE_REMAP_COLOR_R << GCM_TEXTURE_REMAP_COLOR_R_SHIFT | GCM_TEXTURE_REMAP_COLOR_A << GCM_TEXTURE_REMAP_COLOR_A_SHIFT;
        t.width = Side * rings(), t.height = Side, t.depth = 1, t.pitch = Side * rings() * 2, t.offset = pairs[shown].at;
        programs.rich = deep;
        if (!deep) return;
        programs.folk = t, programs.folk.width = Side, programs.folk.pitch = Side * 2, programs.folk.offset = folkAt;
        folk();
    }
    // People, beasts and what they carry, as the sun sees them now
    void folk() {
        const Pair &p = pairs[shown];
        bodies = 0;
        setDepthTarget(folkAt, Side * 2, Side, Side);
        rsxSetColorMask(context, 0), rsxSetColorMaskMrt(context, 0), rsxSetZCullEnable(context, GCM_FALSE, GCM_FALSE);
        rsxSetDepthTestEnable(context, GCM_TRUE), rsxSetDepthFunc(context, GCM_LEQUAL), rsxSetDepthWriteEnable(context, GCM_TRUE);
        rsxSetCullFaceEnable(context, GCM_FALSE), rsxSetBlendEnable(context, GCM_FALSE);
        window(0, 0, Side, Side, false);
        rsxSetClearDepthStencil(context, 0xffffffff), rsxClearSurface(context, GCM_CLEAR_Z);
        rsxSetScissor(context, 2, 2, Side - 4, Side - 4);
        rsxSetPolygonOffsetFillEnable(context, GCM_TRUE), rsxSetPolygonOffset(context, 2, 3);
        rsxInvalidateVertexCache(context);
        programs.begin(Programs::Caster);
        const Programs::Fragment &f = programs.use(Programs::Plain);
        for (const Seen &v : seen) {
            const Person &who = *v.p;
            const Body &body = *who.body;
            f32 w[3][4], middle[3];
            who.frame(w);
            for (int a = 0; a < 3; a++) middle[a] = p.row[a][0] * w[0][3] + p.row[a][1] * w[1][3] + p.row[a][2] * w[2][3] + p.row[a][3];
            if (who.shown < .5f || fabsf(middle[0] - .25f) > .15f || fabsf(middle[1] - .5f) > .3f) continue;
            for (int a = 0; a < 3; a++) { // Folk metres fill the picture.
                const f32 *r = p.row[a], much = a == 0 ? 4 * Near / Folk : a == 1 ? 2 * Near / Folk : 2, less = a == 0 ? .25f : a == 1 ? .5f : .5f;
                f32 to[4] = {0, 0, 0, (r[3] - less) * much};
                for (int k = 0; k < 4; k++) to[k] += (r[0] * w[0][k] + r[1] * w[1][k] + r[2] * w[2][k]) * much;
                programs.set(Programs::Number(Programs::L0 + a), to);
            }
            const Body::Level &l = body.levels[who.level];
            rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0, who.bentAt, body.stride(who.level), 3, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
            rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_TEX0, 0, body.lookAt[who.level] + 4, Body::Look, 4, F16, GCM_LOCATION_RSX);
            for (u32 i = l.mesh; i < l.mesh + l.meshes; i++) {
                const Body::Mesh &m = body.meshes[i];
                if (!m.shows(who.visibleGear())) continue;
                const bool holes = m.flags & (Test | Blend);
                rsxSetAlphaTestEnable(context, holes ? GCM_TRUE : GCM_FALSE);
                if (holes) setPicture(f.unit[Programs::Base], &body.textures[m.texture], body.pixelsAt + body.textures[m.texture].at), rsxSetAlphaFunc(context, GCM_GREATER, 100);
                rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES, body.indexAt + 2 * m.first, m.indices, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
                draws++, triangles += m.indices / 3;
            }
            bodies++;
        }
        settle();
    }
    bool folkly(const Person &p) const { // Whether he throws a shadow of his own, and then the round one under him is only a hint.
        if (!programs.rich || shown < 0) return false;
        const f32 *a = pairs[shown].row[0], *b = pairs[shown].row[1];
        return fabsf(dot(a, p.at) + a[3] - .25f) < .11f && fabsf(dot(b, p.at) + b[3] - .5f) < .22f;
    }
    const f32 *row(int a) const { return pairs[shown].row[a]; }
};
static Shadows shadows;
static bool deepShade() { return shadows.wanted() && shadows.deep; }

// What is far away is out of focus. How much stands in the alpha of the picture before it is finished: every point writes it
// next to its colour, so nobody has to look at the depth again. Then a small picture is made of it and blurred, and the last
// step mixes both. None of the game's maps says anything about this, so the distances are ours.
//
// The last step also draws out what goes by while the view turns, as long as the shutter of a camera would. How far something has
// gone is worked out for the corners of 32 x 18 squares, as if everything stood on the ground he stands on, or 40 m away where
// there is none. He himself does not go by. What he and others do with their arms and legs is added by smear.h.
#include "smear.h"
struct Focus {
    static constexpr f32 Begin = 25, Full = 195, Most = .45f; // Metres: where it begins and where it is at its worst, as the client has them before a
    // map says otherwise. And how bad that is, measured on the ridges of the recording. See docs/shadows.md.
    enum { Shrink = 4, Wide = 32, High = 18, Corners = (Wide + 1) * (High + 1), Turns = 3 };
    u32 at[2] = {}, wide = 0, high = 0, cornersAt = 0, indexAt = 0;
    bool on = true, moves = true, room = false;
    // For what goes by: where each corner is, and how far it has gone in shares of the screen.
    struct Going { f32 x, y, u, v; } going[Corners];
    Camera before;
    Smears smears;
    bool known = false; // Whether `before` is where the eye was one picture ago
    f32 most = 0;       // How far anything has gone
    u32 goingAt[Turns] = {}, squaresAt = 0, turn = 0;
    u8 *goingLocal[Turns] = {};

    bool open() {
        wide = display_width / Shrink, high = display_height / Shrink;
        for (u32 &a : at) {
            void *local = rsxMemalign(128, pitch() * high);
            if (!local) return false;
            rsxAddressToOffset(local, &a);
        }
        const f32 corners[12] = {-1, 1, 0, -1, -1, 0, 1, -1, 0, 1, 1, 0};
        const u16 order[8] = {0, 1, 2, 0, 2, 3, 0, 0};
        u8 *local = (u8 *)rsxMemalign(128, 128);
        if (!local) return false;
        toLocal(local, corners, sizeof corners), toLocal(local + 64, order, sizeof order);
        rsxAddressToOffset(local, &cornersAt), indexAt = cornersAt + 64;
        std::vector<u16> squares;
        for (u32 y = 0; y < High; y++) for (u32 x = 0; x < Wide; x++) for (u32 k : {0u, u32(Wide) + 1, u32(Wide) + 2, 0u, u32(Wide) + 2, 1u}) squares.push_back(y * (Wide + 1) + x + k);
        const u32 bytes = (sizeof going + 127) & ~127u;
        if (!(local = (u8 *)rsxMemalign(128, bytes * Turns + squares.size() * 2))) return false;
        rsxAddressToOffset(local, &goingAt[0]);
        for (int i = 0; i < Turns; i++) goingLocal[i] = local + bytes * i, goingAt[i] = goingAt[0] + bytes * i;
        toLocal(local + bytes * Turns, squares.data(), squares.size() * 2), squaresAt = goingAt[0] + bytes * Turns;
        return room = smears.open();
    }
    u32 pitch() const { return (wide * 4 + 63) & ~63u; }
    bool wanted() const { return (on || moves) && room; }
    // How far out of focus something is, along its distance: times that, and plus that.
    f32 grows() const { return on && room ? 1 / (Full - Begin) : 0; }
    f32 first() const { return on && room ? -Begin / (Full - Begin) : wanted() ? 0 : 1; }

    // Compares the eye with where it was. him: his chest and how large he is, or nobody.
    void watch(const Camera &now, f32 floor, const f32 *him, f32 size) {
        static constexpr f32 Far = 40, Longest = .045f;
        const f32 step[3] = {now.eye[0] - before.eye[0], now.eye[1] - before.eye[1], now.eye[2] - before.eye[2]};
        const bool jump = !known || dot(step, step) > 4 || dot(now.forward, before.forward) < .7f;
        const f32 share = fmaxf(.32f, fminf(.6f, .009f / fmaxf(passed, .001f))); // How much of the time between two pictures the shutter is open: 1/110 of a second, or a third of it
        const Camera was = before;
        before = now, known = true, most = 0;
        smears.many = smears.count = 0;
        if (!moves) { smears.picture++; return; }
        f32 middle[3] = {9, 9, 1}; // Him on the screen, and how large
        if (him) {
            const f32 d[3] = {him[0] - now.eye[0], him[1] - now.eye[1], him[2] - now.eye[2]}, w = dot(d, now.forward);
            if (w > .2f) middle[0] = now.across * dot(d, now.right) / w, middle[1] = now.tall * dot(d, now.up) / w, middle[2] = w / (now.tall * size);
        }
        // How far what stands still has gone at a place of the screen. Gives back the length of that.
        auto scenery = [&](f32 x, f32 y, f32 &goesU, f32 &goesV) {
            const f32 a = x / now.across, b = y / now.tall;
            f32 way[3], q[3];
            for (int k = 0; k < 3; k++) way[k] = now.forward[k] + now.right[k] * a + now.up[k] * b;
            const f32 down = floor - now.eye[1], w = way[1] < -1e-3f && down < 0 ? fminf(Far, down / way[1]) : Far;
            for (int k = 0; k < 3; k++) q[k] = now.eye[k] + way[k] * w - was.eye[k];
            const f32 deep = fmaxf(.1f, dot(q, was.forward));
            f32 u = (x - was.across * dot(q, was.right) / deep) * .5f * share, v = (was.tall * dot(q, was.up) / deep - y) * .5f * share;
            const f32 dx = (x - middle[0]) * now.tall / now.across, dy = y - middle[1], off = sqrtf(dx * dx + dy * dy) * middle[2], soft = fmaxf(0, fminf(1, (off - .8f) / .9f)), long_ = sqrtf(u * u + v * v), k = soft * soft * (3 - 2 * soft) * (long_ > Longest ? Longest / long_ : 1);
            goesU = u * k, goesV = v * k;
            return long_ * k;
        };
        Going *g = going;
        if (!jump) for (int j = 0; j <= High; j++) for (int i = 0; i <= Wide; i++, g++) g->x = 2.f * i / Wide - 1, g->y = 1 - 2.f * j / High, most = fmaxf(most, scenery(g->x, g->y, g->u, g->v));
        smears.gather(seen, now, was, share, Longest, !jump, scenery);
    }

    static void look(s32 unit, u32 offset, u32 w, u32 h, u32 rows, bool mix) {
        PackTexture p = {8, 1, u16(w), u16(h), 0, 0, 0};
        setPicture(unit, &p, offset, rows);
        rsxTextureFilter(context, unit, 0, mix ? GCM_TEXTURE_LINEAR : GCM_TEXTURE_NEAREST, mix ? GCM_TEXTURE_LINEAR : GCM_TEXTURE_NEAREST, GCM_TEXTURE_CONVOLUTION_QUINCUNX);
        rsxTextureWrapMode(context, unit, GCM_TEXTURE_CLAMP_TO_EDGE, GCM_TEXTURE_CLAMP_TO_EDGE, GCM_TEXTURE_CLAMP_TO_EDGE, 0, GCM_TEXTURE_ZFUNC_LESS, 0);
    }
    void finish(u32 index) { // From the scene to the screen.
        const f32 w = 1.f / display_width, h = 1.f / display_height;
        const bool goes = most > 1.2f / display_width; // Less than that nobody sees.
        auto pass = [&](int kind, u32 to, f32 x, f32 y) {
            settle();
            if (kind == Programs::Lens) setRenderTarget(index), window(0, 0, display_width, display_height, true);
            else setPictureTarget(to, pitch(), wide, high), window(0, 0, wide, high, true);
            if (kind == Programs::Lens && goes) programs.begin(Programs::Move), kind = Programs::Plain;
            const Programs::Fragment &f = programs.use(kind);
            const f32 step[4] = {x, y, on ? Most : 0, 0};
            programs.set(Programs::Step, step);
            return &f;
        };
        auto fill = [&]() { rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES, indexAt, 6, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX); };
        rsxSetZCullEnable(context, GCM_FALSE, GCM_FALSE), rsxSetDepthTestEnable(context, GCM_FALSE), rsxSetDepthWriteEnable(context, GCM_FALSE);
        rsxSetBlendEnable(context, GCM_FALSE), rsxSetAlphaTestEnable(context, GCM_FALSE), rsxSetCullFaceEnable(context, GCM_FALSE), rsxSetPolygonOffsetFillEnable(context, GCM_FALSE);
        rsxInvalidateVertexCache(context);
        programs.begin(Programs::Post);
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0, cornersAt, 12, 3, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
        const Programs::Fragment *f;
        if (on) {
            f = pass(Programs::Small, at[0], w, h);
            look(f->unit[Programs::Base], scene_offset, display_width, display_height, color_pitch, true), fill();
            f = pass(Programs::Soft, at[1], 1.f / wide, 0);
            look(f->unit[Programs::Base], at[0], wide, high, pitch(), true), fill();
            f = pass(Programs::Soft, at[0], 0, 1.f / high);
            look(f->unit[Programs::Base], at[1], wide, high, pitch(), true), fill();
        }
        f = pass(Programs::Lens, 0, w, h);
        look(f->unit[Programs::Base], scene_offset, display_width, display_height, color_pitch, false);
        look(f->unit[Programs::Second], scene_offset, display_width, display_height, color_pitch, true);
        look(f->unit[Programs::Mask], at[0], wide, high, pitch(), true);
        auto bodies = [&]() { // Over that, whoever moves by himself
            if (!smears.count) return;
            if (!goes) {
                programs.begin(Programs::Move);
                const Programs::Fragment &m = programs.use(Programs::Plain);
                const f32 step[4] = {w, h, on ? Most : 0, 0};
                programs.set(Programs::Step, step);
                look(m.unit[Programs::Base], scene_offset, display_width, display_height, color_pitch, false);
                look(m.unit[Programs::Second], scene_offset, display_width, display_height, color_pitch, true);
                look(m.unit[Programs::Mask], at[0], wide, high, pitch(), true);
            }
            smears.lay();
        };
        if (!goes) { fill(); return bodies(); }
        turn = (turn + 1) % Turns;
        toLocal(goingLocal[turn], going, sizeof going);
        rsxInvalidateVertexCache(context);
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0, goingAt[turn], sizeof(Going), 2, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_TEX0, 0, goingAt[turn] + 8, sizeof(Going), 2, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
        rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES, squaresAt, Wide * High * 6, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
        bodies();
    }
};
static Focus focus;

// Dark creases: where things meet, less of the sky's light arrives. crease.fcg finds the hollows in the depth of what is solid, at half
// the size, and the picture is made darker there. The depth has to lie in memory as it is for that, so the RSX may not press it together,
// see setTiles.
struct Creases {
    u32 at = 0, wide = 0, high = 0;
    bool on = false, room = false;
    static constexpr f32 Far = 42; // Metres
    u32 pitch() const { return (wide * 4 + 63) & ~63u; }
    bool open() {
        wide = display_width / 2, high = display_height / 2;
        void *local = rsxMemalign(128, pitch() * high);
        if (!local) return false;
        rsxAddressToOffset(local, &at);
        return room = true;
    }
    void turn(bool to) { if (to != on && room) on = to, waitRsx(), setTiles(false), setTiles(true, !on); }
    void lay() {
        if (!on || !room || !focus.room) return;
        settle();
        setPictureTarget(at, pitch(), wide, high), window(0, 0, wide, high, true);
        rsxSetZCullEnable(context, GCM_FALSE, GCM_FALSE), rsxSetDepthTestEnable(context, GCM_FALSE), rsxSetDepthWriteEnable(context, GCM_FALSE);
        rsxSetBlendEnable(context, GCM_FALSE), rsxSetAlphaTestEnable(context, GCM_FALSE), rsxSetCullFaceEnable(context, GCM_FALSE), rsxSetPolygonOffsetFillEnable(context, GCM_FALSE);
        rsxInvalidateVertexCache(context);
        programs.begin(Programs::Post);
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0, focus.cornersAt, 12, 3, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
        const f32 step[4] = {camera.across * .5f, camera.tall * .5f, 1, 1 / Far};
        const Programs::Fragment *f = &programs.use(Programs::Crease);
        programs.set(Programs::Step, step);
        Focus::look(f->unit[Programs::Base], depth_offset, display_width, display_height, depth_pitch, false);
        rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES, focus.indexAt, 6, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
        settle();
        if (focus.wanted()) setSceneTarget(); else setRenderTarget(curr_fb);
        window(0, 0, display_width, display_height, true);
        rsxSetColorMask(context, GCM_COLOR_MASK_R | GCM_COLOR_MASK_G | GCM_COLOR_MASK_B);
        rsxSetBlendEnable(context, GCM_TRUE), rsxSetBlendFunc(context, GCM_ZERO, GCM_SRC_COLOR, GCM_ZERO, GCM_ONE);
        f = &programs.use(Programs::Lay);
        const f32 spread[4] = {.65f / wide, .65f / high, 0, 0};
        programs.set(Programs::Step, spread);
        Focus::look(f->unit[Programs::Base], at, wide, high, pitch(), true);
        rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES, focus.indexAt, 6, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
        environment();
    }
};
static Creases creases;

static void environment() {
    rsxSetColorMask(context, GCM_COLOR_MASK_R | GCM_COLOR_MASK_G | GCM_COLOR_MASK_B | GCM_COLOR_MASK_A);
    rsxSetColorMaskMrt(context, 0);
    window(0, 0, display_width, display_height, true);
    if (ways.corners) rsxSetScissor(context, 0, 0, 8, 1);
    rsxSetZCullControl(context, GCM_ZCULL_LESS, GCM_ZCULL_LONES);
    rsxSetZCullEnable(context, GCM_TRUE, GCM_FALSE);
    rsxSetDepthTestEnable(context, GCM_TRUE);
    rsxSetDepthFunc(context, GCM_LEQUAL);
    rsxSetDepthWriteEnable(context, GCM_TRUE);
    rsxSetShadeModel(context, GCM_SHADE_MODEL_SMOOTH);
    rsxSetFrontFace(context, GCM_FRONTFACE_CCW);
    rsxSetCullFace(context, GCM_CULL_BACK);
    rsxSetBlendEnable(context, GCM_FALSE);
    rsxSetBlendEquation(context, GCM_FUNC_ADD, GCM_FUNC_ADD);
    rsxSetAlphaTestEnable(context, GCM_FALSE);
    rsxSetPolygonOffsetFillEnable(context, GCM_FALSE);
}

// Where a point of the world is as a model placed there sees it.
static void inside(const PackPlace &p, const float *world, float *out) {
    const float (*m)[4] = p.row, d[3] = {world[0] - m[0][3], world[1] - m[1][3], world[2] - m[2][3]};
    const float c[3][3] = {{m[1][1] * m[2][2] - m[1][2] * m[2][1], m[0][2] * m[2][1] - m[0][1] * m[2][2], m[0][1] * m[1][2] - m[0][2] * m[1][1]},
                           {m[1][2] * m[2][0] - m[1][0] * m[2][2], m[0][0] * m[2][2] - m[0][2] * m[2][0], m[0][2] * m[1][0] - m[0][0] * m[1][2]},
                           {m[1][0] * m[2][1] - m[1][1] * m[2][0], m[0][1] * m[2][0] - m[0][0] * m[2][1], m[0][0] * m[1][1] - m[0][1] * m[1][0]}};
    const float size = m[0][0] * c[0][0] + m[0][1] * c[1][0] + m[0][2] * c[2][0], s = fabsf(size) > 1e-12f ? 1 / size : 0;
    for (int k = 0; k < 3; k++) out[k] = dot(c[k], d) * s;
    out[3] = 0;
}

// What goes into alpha, see map.vcg. What is solid writes how far out of focus it is, and so does what has holes, but only where
// there is something: `limit` of 255 is as much as it takes. What one can see through has its alpha for itself.
static void solid(u32 flags, u32 limit) {
    const f32 through[4] = {1, 0, 0, 1}, whole[4] = {0, 1, focus.grows(), focus.first()}, holes[4] = {64, limit * (-64 / 255.f), whole[2], whole[3]};
    programs.set(Programs::Cut, flags & Blend ? through : flags & Test ? holes : whole);
}

// Who is in view, from near to far, and a new pose for everybody whose turn it is. Who is further away than some 12 m has a
// turn every second picture and beyond 28 m every fourth, and not all in the same one. Where they are changes with every
// picture. After the camera is where it belongs, and before the drawing.
static bool dressing();
static float gearAngle;
static bool gearInWorld;
// He has changed his clothes, or whom he is. His body keeps only what shows, see wardrobe.h.
static void clothe() {
    if (!hero.body || !hero.body->owns || (hero.body->worn == hero.visibleGear() && hero.body->second == hero.second)) return;
    waitRsx();
    poses.drop(hero), hero.strands.clear(), hero.trail.level = -1;
    hero.body->worn = hero.visibleGear(), hero.body->second = hero.second;
    if (const char *wrong = cast.dress(*hero.body)) printf("VIEW he cannot change his clothes: " ASSETS "hero.chr %s\n", wrong);
}
static void pose() {
    clothe();
    camera.aim();
    seen.clear();
    poses.picture++, poses.made = 0;
    const float points = camera.tall * display_height * .5f;
    u32 many[Body::Levels] = {};
    auto look = [&](Person &p, u32 turn, bool him) {
        if (p.shown < .01f) return poses.drop(p);
        const float ball[4] = {p.at[0], p.at[1] + p.lift + p.body->tall * .5f, p.at[2], .35f + p.body->tall * .6f}, d[3] = {ball[0] - camera.eye[0], ball[1] - camera.eye[1], ball[2] - camera.eye[2]}, away = sqrtf(dot(d, d));
        if (!camera.sees(ball, 400)) return poses.drop(p); // Its pose is an old one when it is seen again.
        const float room = p.room() + .35f; // Nobody is seen from inside of him, as when a wall pushes the eye up to him.
        if (d[0] * d[0] + d[2] * d[2] < room * room && camera.eye[1] < p.at[1] + p.lift + p.body->tall * p.size + .2f) return poses.drop(p);
        u32 level = !him && p.body->owns ? 1 : 0, every = 1; // The finest one wears what he has chosen.
        const std::vector<Body::Level> &levels = p.body->levels;
        if (!him) while (level + 1 < levels.size() && (levels[level + 1].off * points < .8f * away || many[level] >= Poses::most(level, Most) - 1)) level++;
        many[level]++;
        if (!him) every = away < 12 ? 1 : away < 28 ? 2 : 4;
        p.swings = every == 1 && level < 2 && swinging;
        if (p.level != s32(level) || (poses.picture + turn) % every == 0) poses.renew(p, level);
        if (p.level >= 0) seen.push_back({&p, away});
    };
    auto carry = [&](Held &set, Person &who, u32 inHand, bool has) {
        if (!has || who.level < 0) return set.drop();
        const float away = &who == &hero ? 0 : seen.back().away;
        const Equipment &equipment = gear.sets[who.body->wields];
        for (u32 i = 0; i < equipment.count; ++i) {
            Person &item = set.item[i];
            if (!item.body) continue;
            if (i == 1 && &who == &hero && !battle.shieldOn) { poses.drop(item); continue; }
            const Equipment::Item &part = equipment.items[i];
            item.holds = part.mount(inHand >> i & 1);
            if (item.holds == Equipment::Hidden) { poses.drop(item); continue; }
            item.holder = &who, item.size = who.body->long_ * (part.percent / 100.f), item.shown = who.shown;
            memcpy(item.at, who.at, sizeof item.at);
            if (item.level < 0) poses.renew(item, 0);
            if (item.level >= 0) seen.push_back({&item, away});
        }
    };
    if (dressing()) {
        // A wall can hide him from the world camera even while his gear is on screen.
        poses.renew(hero, 0);
        if (hero.level >= 0) seen.push_back({&hero, 0});
        carry(weapons, hero, battle.inHand, battle.can());
        return;
    }
    if (walking) look(hero, 0, true);
    carry(weapons, hero, battle.inHand, walking && battle.can());
    // His companion always has the finest body. Only that one knows how to fight.
    Person *const friend_ = people.away ? nullptr : battle.friend_();
    if (friend_) look(*friend_, 1, true), carry(battle.ally.weapons, *friend_, battle.ally.inHand, friend_->body->hand >= 0);
    else battle.ally.weapons.drop();
    static std::vector<std::pair<f32, u32>> near; // The nearest first, as the finest bodies go to whoever comes first.
    near.clear();
    if (!people.away) for (u32 i = 0; i < crowd.people.size(); i++) if (&crowd.people[i] != friend_) { const f32 *at = crowd.people[i].at, x = at[0] - camera.eye[0], z = at[2] - camera.eye[2]; near.push_back({x * x + z * z, i}); }
    std::sort(near.begin(), near.end());
    for (const auto &n : near) look(crowd.people[n.second], n.second, false);
    std::sort(seen.begin(), seen.end(), [](const Seen &a, const Seen &b) { return a.away < b.away; });
}

// The one he aims at shines, as in the game: light is laid over the body, most of it at the edges, and a rim of it stands out all around.
static void drawShine(Counts &count) {
    if (!shine.who || shine.who->level < 0 || shine.all + shine.edge + shine.halo < .01f) return;
    const Person &p = *shine.who;
    const Body &body = *p.body;
    const Body::Level &l = body.levels[p.level];
    programs.begin(Programs::Shimmer);
    const Programs::Fragment &f = programs.use(Programs::Plain);
    const float c = cosf(p.yaw), s = sinf(p.yaw), w[3][4] = {{c * p.size, 0, s * p.size, p.at[0]}, {0, p.size, 0, p.at[1]}, {-s * p.size, 0, c * p.size, p.at[2]}};
    for (int a = 0; a < 4; a++) {
        const float *v = camera.row[a];
        float row[4];
        for (int k = 0; k < 4; k++) row[k] = v[0] * w[0][k] + v[1] * w[1][k] + v[2] * w[2][k];
        row[3] += v[3];
        programs.set(Programs::Number(Programs::R0 + a), row);
    }
    const float n = 1 / p.size, d[3] = {(camera.eye[0] - p.at[0]) * n, (camera.eye[1] - p.at[1]) * n, (camera.eye[2] - p.at[2]) * n}, eye[4] = {d[0] * c - d[2] * s, d[1], d[0] * s + d[2] * c, 0};
    programs.set(Programs::Eye, eye);
    const u32 wide = body.stride(p.level), look = body.lookAt[p.level];
    rsxInvalidateVertexCache(context);
    rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0, p.bentAt, wide, 3, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
    rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_NORMAL, 0, p.bentAt + 16, wide, 4, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
    rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_TEX0, 0, look + 4, Body::Look, 4, F16, GCM_LOCATION_RSX);
    rsxSetDepthWriteEnable(context, GCM_FALSE), rsxSetBlendEnable(context, GCM_TRUE), rsxSetBlendFunc(context, GCM_SRC_ALPHA, GCM_ONE, GCM_ZERO, GCM_ONE);
    rsxSetAlphaTestEnable(context, GCM_TRUE), rsxSetAlphaFunc(context, GCM_GREATER, 100), rsxSetCullFaceEnable(context, GCM_TRUE);
    rsxSetPolygonOffsetFillEnable(context, GCM_TRUE), rsxSetPolygonOffset(context, -1, -2);
    for (const bool halo : {true, false}) {
        const bool beast = p.girth > 0;
        const float glow[4] = {beast ? 1.f : .52f, beast ? .91f : .86f, beast ? .18f : 1.f, halo ? .016f : 0};
        const float kind[4] = {halo ? shine.halo : shine.all, halo ? 0 : shine.edge, 0, 0};
        programs.set(Programs::Glow, glow), programs.set(Programs::Kind, kind);
        rsxSetCullFace(context, halo ? GCM_CULL_FRONT : GCM_CULL_BACK);
        for (u32 i = l.mesh; i < l.mesh + l.meshes; i++) {
            const Body::Mesh &m = body.meshes[i];
            // Up close the breast and wings are separate translucent meshes. Light them without a second rim.
            const bool feathers = beast && m.part == 1 && (m.flags & Blend);
            if (((m.flags & Blend) && (!feathers || halo)) || !m.shows(p.visibleGear())) continue;
            if (feathers) rsxSetAlphaFunc(context, GCM_GREATER, m.limit);
            setPicture(f.unit[Programs::Base], &body.textures[m.texture], body.pixelsAt + body.textures[m.texture].at);
            rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES, body.indexAt + 2 * m.first, m.indices, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
            if (feathers) rsxSetAlphaFunc(context, GCM_GREATER, 100);
            count.draws++, count.triangles += m.indices / 3;
        }
    }
    rsxSetCullFace(context, GCM_CULL_BACK);
}

// Everybody and their shadows. After what is solid in the map and before what one can see through.
static void drawPeople(Counts &count) {
    if (seen.empty()) return;
    const float kind[4] = {0, 0, 1 / 1600.f, 0}, one[4] = {1, 1, 1, 1}, hint[4] = {1, 1, 1, .5f}, none[4] = {}, him = map.head.him * (deepShade() ? 1.16f : 1); // Nobody should get lost in the shade.
    rsxInvalidateVertexCache(context);
    auto begin = [&](int place) {
        programs.begin(place);
        programs.set(Programs::Kind, kind), programs.set(Programs::Tint, one);
        if (place == Programs::Near) programs.set(Programs::Size, one);
        else programs.set(Programs::Glow, none);
        return &programs.use(place == Programs::Near ? Programs::Portrait : Programs::Plain);
    };
    auto stand = [&](const Person &p, bool near) { // Everything as this one sees it.
        float w[3][4];
        p.frame(w);
        const float n = 1 / fmaxf(1e-3f, sqrtf(w[0][0] * w[0][0] + w[1][0] * w[1][0] + w[2][0] * w[2][0])); // 1 over how large it is
        for (int a = 0; a < 4; a++) {
            const float *v = camera.row[a];
            float row[4];
            for (int k = 0; k < 4; k++) row[k] = v[0] * w[0][k] + v[1] * w[1][k] + v[2] * w[2][k];
            row[3] += v[3];
            programs.set(Programs::Number(Programs::R0 + a), row);
        }
        const float *light = programs.day.toSun;
        float sun[4] = {};
        for (int k = 0; k < 3; k++) sun[k] = (light[0] * w[0][k] + light[1] * w[1][k] + light[2] * w[2][k]) * n;
        float up[4] = {};
        for (int k = 0; k < 3; k++) up[k] = (skyLight[0] * w[0][k] + skyLight[1] * w[1][k] + skyLight[2] * w[2][k]) * n;
        programs.set(Programs::Up, up), programs.set(Programs::Sun, sun);
        if (programs.shaded) for (int a = 0; a < 3; a++) {
            const float *v = shadows.row(a);
            float row[4];
            for (int k = 0; k < 4; k++) row[k] = v[0] * w[0][k] + v[1] * w[1][k] + v[2] * w[2][k];
            row[3] += v[3];
            programs.set(Programs::Number(Programs::L0 + a), row);
        }
        const u32 l = p.level, wide = p.body->stride(l), look = p.body->lookAt[l];
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0, p.bentAt, wide, 3, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_NORMAL, 0, p.bentAt + 16, wide, 4, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_COLOR0, 0, look, Body::Look, 4, GCM_VERTEX_DATA_TYPE_U8, GCM_LOCATION_RSX);
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_TEX0, 0, look + 4, Body::Look, 4, F16, GCM_LOCATION_RSX);
        if (!near) return;
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_TEX1, 0, p.bentAt + 32, wide, 4, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
        const float d[3] = {camera.eye[0] - w[0][3], camera.eye[1] - w[1][3], camera.eye[2] - w[2][3]};
        float eye[4] = {};
        for (int k = 0; k < 3; k++) eye[k] = (d[0] * w[0][k] + d[1] * w[1][k] + d[2] * w[2][k]) * n * n;
        programs.set(Programs::Eye, eye);
    };
    auto part = [&](const Body &body, u32 flags, u32 limit, u32 first, u32 indices, bool sharp) {
        // Hair that is not out of focus must not be so where the sky is behind it either.
        if (flags & Blend) rsxSetBlendFunc(context, GCM_SRC_ALPHA, GCM_ONE_MINUS_SRC_ALPHA, GCM_ZERO, sharp ? GCM_ONE_MINUS_SRC_ALPHA : GCM_ONE);
        solid(flags, limit);
        rsxSetBlendEnable(context, flags & Blend ? GCM_TRUE : GCM_FALSE);
        rsxSetCullFaceEnable(context, flags & TwoSided ? GCM_FALSE : GCM_TRUE);
        rsxSetAlphaTestEnable(context, flags & (Test | Blend) ? GCM_TRUE : GCM_FALSE);
        rsxSetAlphaFunc(context, GCM_GREATER, flags & Blend ? limit : 2);
        rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES, body.indexAt + 2 * first, indices, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
        count.draws++, count.triangles += indices / 3;
    };
    for (int place : {Programs::Near, Programs::Far}) { // Bodies with bumps, then those without, which have one picture.
        const bool near = place == Programs::Near;
        const Programs::Fragment *f = nullptr;
        u64 last = ~0ull;
        float lastMaterial = 0;
        for (const Seen &v : seen) {
            const Person &p = *v.p;
            const Body &body = *p.body;
            const Body::Level &l = body.levels[p.level];
            if (near != bool(l.bumps)) continue;
            if (!f) f = begin(place);
            stand(p, near);
            for (u32 i = l.mesh; i < l.mesh + l.meshes; i++) {
                const Body::Mesh &m = body.meshes[i];
                if (!m.shows(p.visibleGear())) continue;
                const PackTexture *t = &body.textures[m.texture];
                const u64 which = u64(t[0].at) << 32 | (near ? t[1].at : ~0u);
                if (which != last) {
                    last = which;
                    setPicture(f->unit[Programs::Base], t, body.pixelsAt + t[0].at);
                    if (near) setPicture(f->unit[Programs::Bump], t + 1, body.pixelsAt + t[1].at), setPicture(f->unit[Programs::Shine], t + 2, body.pixelsAt + t[2].at);
                }
                // Only the people in hero.chr use parts 0 and 1 for skin and hair. Plain surfaces have no mask.
                if (near) {
                    const float material = !cast.bodies.empty() && body.pixelsAt == cast.bodies.front()->pixelsAt && m.part < 2 ? -1.f - m.part : 0.f;
                    if (material != lastMaterial) {
                        const float surface[4] = {0, material, kind[2], 0};
                        programs.set(Programs::Kind, surface);
                        lastMaterial = material;
                    }
                }
                // The extra light for people burns out the white breast. Keep the feather material's own cutout.
                const bool feathers = p.girth > 0 && m.part == 1;
                const float gain = p.girth > 0 ? him * .62f : him;
                const float *own = p.tint[m.part], tint[4] = {own[0] * gain, own[1] * gain, own[2] * gain, p.shown};
                programs.set(Programs::Tint, tint);
                const u32 limit = (m.flags & Blend) && !feathers ? 60 : m.limit;
                part(body, p.shown < 1 ? m.flags | Blend : m.flags, p.shown < 1 ? 4 : limit, m.first, m.indices, v.away < Focus::Begin * 1.5f);
            }
        }
    }
    if (dressing()) return;
    static const PackTexture shadow = {8, 1, 32, 32, 0, 0, 0};
    const Programs::Fragment *f = begin(Programs::Far);
    rsxSetDepthWriteEnable(context, GCM_FALSE);
    rsxSetPolygonOffsetFillEnable(context, GCM_TRUE), rsxSetPolygonOffset(context, -1, -2);
    setPicture(f->unit[Programs::Base], &shadow, cast.shadowAt);
    for (const Seen &v : seen) if (!v.p->holder && v.p->shown > .5f) stand(*v.p, false), programs.set(Programs::Tint, shadows.folkly(*v.p) ? hint : one), part(*v.p->body, Blend | TwoSided, 0, v.p->body->head.indices + 6 * v.p->level, 6, false);
    drawShine(count);
}

// Everything in the sky, at the end of what the depth can hold, from what is behind to what is before it. After what is solid
// in the map, so that only what is seen of it is drawn.
static void drawSky(Counts &count) {
    if (!sky || !map.head.open || !skyOver) return;
    const bool shaded = programs.shaded, lit = programs.lit;
    programs.shaded = programs.lit = false; // Nothing up there lies in a shadow, or hangs by a lamp.
    const SkyRow &row = sky.row;
    // Where a thing in the sky stands: its own x, y and z, and how far away it is along the last one.
    auto place = [&](const float (&own)[3][3], const float *half, const float *middle, const float *at) {
        for (int a = 0; a < 4; a++) {
            const float *v = camera.row[a == 2 ? 3 : a], s = a == 2 ? .99999f : 1; // As far away as can be.
            float r[4] = {0, 0, 0, 0};
            for (int k = 0; k < 3; k++) {
                const float d = v[0] * own[k][0] + v[1] * own[k][1] + v[2] * own[k][2];
                r[k] = d * half[k] * s, r[3] += d * middle[k] * s;
            }
            r[3] += dot(v, at) * s;
            programs.set(Programs::Number(Programs::R0 + a), r);
        }
    };
    static const float one[4] = {1, 1, 1, 1}, none[4] = {}, plain[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    rsxSetDepthWriteEnable(context, GCM_FALSE), rsxSetAlphaTestEnable(context, GCM_FALSE), rsxSetCullFaceEnable(context, GCM_FALSE), rsxSetBlendEnable(context, GCM_FALSE);
    rsxInvalidateVertexCache(context);
    // The dome with the glow round the sun.
    programs.begin(Programs::Dome);
    programs.use(Programs::Plain);
    place(plain, one, none, none);
    const float toSun[4] = {sky.sun[0], sky.sun[1], sky.sun[2], 0};
    programs.set(Programs::Sun, toSun), programs.set(Programs::Glow, sky.halo);
    rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0, sky.domeAt[sky.slot], sizeof(Sky::Corner), 3, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
    rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_COLOR0, 0, sky.domeAt[sky.slot] + 12, sizeof(Sky::Corner), 3, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
    rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES, sky.domeIndexAt, Sky::Indices, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
    count.draws++, count.triangles += Sky::Indices / 3;

    rsxSetBlendEnable(context, GCM_TRUE);
    int now = -1;
    const PackTexture *last = nullptr;
    auto corners = [&](const SkyMesh &m, bool second) {
        const u32 at = sky.vertexAt + m.vertexAt;
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0, at, 28, 4, S16N, GCM_LOCATION_RSX);
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_NORMAL, 0, at + 8, 28, 4, GCM_VERTEX_DATA_TYPE_U8, GCM_LOCATION_RSX);
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_COLOR0, 0, at + 12, 28, 4, GCM_VERTEX_DATA_TYPE_U8, GCM_LOCATION_RSX);
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_TEX0, 0, at + 16, 28, 4, F16, GCM_LOCATION_RSX);
        if (second) rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_TEX1, 0, at + 24, 28, 4, GCM_VERTEX_DATA_TYPE_U8, GCM_LOCATION_RSX);
        rsxSetBlendFunc(context, GCM_SRC_ALPHA, m.flags & Add ? GCM_ONE : GCM_ONE_MINUS_SRC_ALPHA, GCM_ZERO, GCM_ONE);
        rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES, sky.indexAt + m.indexAt, m.indices, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
        count.draws++, count.triangles += m.indices / 3;
    };
    auto begin = [&](int which) -> const Programs::Fragment & {
        if (now != which) {
            programs.begin(now = which), last = nullptr;
            if (which == Programs::Far) { // As it is, without light and haze.
                programs.set(Programs::Below, one), programs.set(Programs::Rise, none), programs.set(Programs::Sunlight, none), programs.set(Programs::Glow, none);
                programs.set(Programs::Kind, none), programs.set(Programs::Up, none), programs.set(Programs::Sun, none);
                const float clear[4] = {0, 1, 1, 0};
                programs.set(Programs::Haze, clear), solid(Blend, 0);
            } else programs.set(Programs::Sun, toSun);
        }
        return programs.use(Programs::Plain);
    };
    auto picture = [&](s32 unit, s32 n) {
        if (n < 0) setPicture(unit, nullptr, 0);
        else setPicture(unit, &sky.textures[n], sky.pixelsAt + sky.textures[n].at);
    };
    // What hangs there turns its face to the eye.
    auto facing = [](const float *way, float (&own)[3][3]) {
        const float l = 1 / sqrtf(dot(way, way)), n[3] = {-way[0] * l, -way[1] * l, -way[2] * l}, flat = sqrtf(n[0] * n[0] + n[2] * n[2]);
        const float x[3] = {flat > 1e-4f ? n[2] / flat : 1, 0, flat > 1e-4f ? -n[0] / flat : 0}, y[3] = {n[1] * x[2] - n[2] * x[1], n[2] * x[0] - n[0] * x[2], n[0] * x[1] - n[1] * x[0]};
        for (int k = 0; k < 3; k++) own[0][k] = x[k], own[1][k] = y[k], own[2][k] = n[k];
    };
    for (u32 i = 0; i < sky.head.meshes; i++) {
        const SkyMesh &m = sky.meshes[i];
        float tint[4] = {m.tint[0], m.tint[1], m.tint[2], m.tint[3]}, own[3][3], at[3] = {};
        memcpy(own, plain, sizeof own);
        if (m.what == Sky::Cloud) {
            const float much = sky.cover(m.weather);
            if (much <= 0) continue;
            const Programs::Fragment &f = begin(Programs::Clouds);
            rsxSetCullFaceEnable(context, GCM_FALSE);
            place(plain, m.half, m.middle, none);
            float light[4], shade[4];
            for (int k = 0; k < 3; k++) shade[k] = Sky::shown(row.cloudShade[k]) * .8f, light[k] = Sky::shown(row.cloudShade[k] + row.cloudLight[k]) * .88f - shade[k];
            light[3] = much, shade[3] = m.tint[3];
            const float go = sky.clock, drift[4] = {fmodf(go * m.drift[0], 1), fmodf(go * m.drift[1], 1), fmodf(go * m.drift[0] * 1.6f, 1), fmodf(go * m.drift[1] * 1.6f, 1)};
            const float *way = programs.day.toSun;
            programs.set(Programs::Sun, way), programs.set(Programs::Tint, light), programs.set(Programs::Glow, shade), programs.set(Programs::Drift, drift);
            picture(f.unit[Programs::Base], m.base), picture(f.unit[Programs::Bump], m.bump);
            corners(m, true);
            continue;
        }
        float much = 1;
        if (m.what == Sky::Stars) {
            much = row.stars;
            // They go round the pole, which stands as high in the north as the sun does in the south.
            const float a = (12 - sky.hour) * .2617994f, c = cosf(a), s = sinf(a);
            static const float pole[3] = {0, .70710678f, -.70710678f};
            for (int k = 0; k < 3; k++) {
                const float *v = plain[k], along = dot(v, pole), side[3] = {pole[1] * v[2] - pole[2] * v[1], pole[2] * v[0] - pole[0] * v[2], pole[0] * v[1] - pole[1] * v[0]};
                for (int j = 0; j < 3; j++) own[k][j] = v[j] * c + side[j] * s + pole[j] * along * (1 - c);
            }
        } else {
            static const float dalamud[3] = {1286, 1435, 2598}; // From the game's layout. It hangs there day and night.
            const float far = m.what == Sky::Sun ? 3720 : 3880, sign = m.what == Sky::Sun ? 1 : -1;
            for (int k = 0; k < 3; k++) at[k] = m.what == Sky::Dalamud ? dalamud[k] : sky.sun[k] * far * sign;
            facing(at, own);
            if (m.what == Sky::Moon) for (int k = 0; k < 3; k++) own[0][k] = -own[0][k], own[2][k] = -own[2][k]; // Its bright side lies behind. It is always full, as it stands opposite the sun.
            if (m.what == Sky::Dalamud) much = 1 - .85f * sky.cover(Sky::Fog); // Hardly seen in it.
            else much = m.what == Sky::Sun ? row.sun : row.moon;
            if (m.what == Sky::Sun) { // White, and red where it is low.
                float most = 1e-3f;
                for (float v : row.sunGlow) most = fmaxf(most, v);
                for (int k = 0; k < 3; k++) tint[k] *= .35f + .65f * Sky::shown(row.sunGlow[k] / most);
            }
        }
        if (much <= .004f) continue;
        const Programs::Fragment &f = begin(Programs::Far);
        rsxSetCullFaceEnable(context, m.what == Sky::Moon ? GCM_TRUE : GCM_FALSE);
        place(own, m.half, m.middle, at);
        tint[3] *= much;
        programs.set(Programs::Tint, tint);
        const PackTexture *t = m.base < 0 ? nullptr : &sky.textures[m.base];
        if (t != last || !t) picture(f.unit[Programs::Base], m.base), last = t;
        corners(m, false);
    }
    rsxSetBlendEnable(context, GCM_FALSE), rsxSetDepthWriteEnable(context, GCM_TRUE);
    programs.shaded = shaded, programs.lit = lit;
}

static void drawOver();
static Counts draw() {
    Counts count = {};
    if (dressing()) {
        const Camera world = camera;
        const float height = hero.body->tall * hero.size;
        camera.yaw = hero.yaw + gearAngle, camera.pitch = 0;
        camera.aim();
        // Fit a standing body in 264 of the 720 interface lines, whatever his height.
        for (int k = 0; k < 3; ++k) camera.eye[k] = hero.at[k] - camera.forward[k] * (height * camera.tall * 360 / 264);
        camera.eye[1] += height * .68f;
        camera.aim();
        const bool shaded = programs.shaded, lit = programs.lit;
        programs.shaded = programs.lit = false;
        Light light = {};
        for (int k = 0; k < 3; ++k) {
            light.toSun[k] = -.8f * camera.forward[k] - .36f * camera.right[k] + .48f * camera.up[k];
            light.sunlight[k] = .64f, light.below[k] = .38f, light.rise[k] = .32f;
        }
        light.shape[1] = 1 / 1600.f, light.shape[2] = 2, light.shape[3] = .85f;
        ambientLight(light);
        handOver(), setRenderTarget(curr_fb), environment();
        rsxSetClearColor(context, 0xff152335);
        rsxSetClearDepthStencil(context, 0xffffff00);
        rsxClearSurface(context, GCM_CLEAR_R | GCM_CLEAR_G | GCM_CLEAR_B | GCM_CLEAR_A | GCM_CLEAR_S | GCM_CLEAR_Z);
        drawPeople(count), drawOver();
        camera = world, programs.shaded = shaded, programs.lit = lit;
        return count;
    }
    const float reach = 1600;
    camera.aim();
    lightUp();
    shadows.live(walking ? hero.at : camera.eye);
    programs.rich = programs.rich && programs.shaded;
    if (rsxIdle()) idle++;
    handOver();
    if (focus.wanted()) setSceneTarget();
    else setRenderTarget(curr_fb);
    environment();
    rsxSetClearColor(context, 0xff000000u | map.head.sky[0] << 16 | map.head.sky[1] << 8 | map.head.sky[2]);
    rsxSetClearDepthStencil(context, 0xffffff00);
    rsxClearSurface(context, GCM_CLEAR_R | GCM_CLEAR_G | GCM_CLEAR_B | GCM_CLEAR_A | GCM_CLEAR_S | GCM_CLEAR_Z);

    // What is in view, once for all rounds, and how simple it may be: wrong by about a point of the picture at most.
    // What would be hardly a point itself is left out.
    placed.clear(), groups.clear();
    const float *light = programs.day.toSun;
    static std::vector<Placed> of[9];
    struct Near { float away; u32 i; };
    static std::vector<Near> nearest[9];
    const float points = camera.tall * display_height * .5f; // Of something one metre large and one metre away.
    const bool known = hidden.look(ground, camera.eye) && !ways.all;
    // How far the shadows and the lamps reach. What is further away is drawn without either, which is quicker.
    f32 beyond = 1e9f, end = 1e9f; // From beyond on nothing reaches into the finer one of the two pictures for the shadows.
    if (programs.shaded || programs.lit) {
        const f32 *o = walking ? hero.at : camera.eye, d[3] = {o[0] - camera.eye[0], o[1] - camera.eye[1], o[2] - camera.eye[2]}, off = sqrtf(dot(d, d));
        end = 1.4f * shadows.half(shadows.rings() - 1) + off;
        if (programs.shaded && programs.thin && !ways.thick) beyond = Shadows::Near + off;
    }
    for (u32 m = 0; m < map.head.models; m++) {
        const PackModel &model = map.models[m];
        const float big = sqrtf(dot(model.half, model.half)), rise = big > 0 ? model.half[1] / big : 1;
        for (u32 i = map.begin[m]; i < map.begin[m + 1]; i++) {
            const PackPlace &p = map.places[i];
            if ((known && !hidden.shown[i]) || !camera.sees(p.ball, reach)) continue;
            u32 level = 0;
            float away = 0;
            {
                const float d[3] = {p.ball[0] - camera.eye[0], p.ball[1] - camera.eye[1], p.ball[2] - camera.eye[2]};
                away = sqrtf(dot(d, d));
                // What is out of focus may be wrong by more, and small things are not missed there.
                const float size = p.ball[3] * points, near = away - p.ball[3], soft = focus.on ? fmaxf(0, fminf(1, (near - Focus::Begin) * (1 / 130.f))) : 0;
                if (size < (1.5f + cuts.small * soft) * away || (map.plant[m] && size * rise < (.6f + cuts.plants * soft) * away)) continue;
                while (level < model.levels && map.meshes[model.far + level * model.count].off * size < near * (1 + cuts.coarse * soft)) level++;
            }
            Placed q;
            for (int a = 0; a < 4; a++) along(camera.row[a], p, model, q.r[a]);
            if (programs.shaded) for (int a = 0; a < 3; a++) along(shadows.row(a), p, model, q.l[a]);
            for (int k = 0; k < 3; k++) q.sun[k] = light[0] * p.row[0][k] + light[1] * p.row[1][k] + light[2] * p.row[2][k], q.up[k] = skyLight[0] * p.row[0][k] + skyLight[1] * p.row[1][k] + skyLight[2] * p.row[2][k];
            const float s = 1 / fmaxf(sqrtf(dot(q.sun, q.sun)), 1e-6f), u = 1 / fmaxf(sqrtf(dot(q.up, q.up)), 1e-6f);
            for (int k = 0; k < 3; k++) q.sun[k] *= s, q.up[k] *= u;
            q.sun[3] = q.up[3] = 0, q.place = &p, q.away = away - p.ball[3];
            nearest[level].push_back({away - p.ball[3], (u32)of[level].size()});
            of[level].push_back(q);
        }
        for (u32 l = 0; l <= model.levels; l++) {
            if (of[l].empty()) continue;
            const u32 first = placed.size();
            auto &n = nearest[l];
            std::sort(n.begin(), n.end(), [](const Near &a, const Near &b) { return a.away < b.away; });
            for (const Near &k : n) placed.push_back(of[l][k.i]);
            u32 near = first, terrain = first, beyond = first;
            for (const Near &k : n) near += k.away < Bumps, terrain += k.away < TerrainBumps, beyond += k.away < end;
            groups.push_back({m, l, first, (u32)placed.size(), ways.flat ? first : near, ways.flat ? first : terrain, beyond, n[0].away});
            of[l].clear(), n.clear();
        }
    }
    std::sort(groups.begin(), groups.end(), [](const Group &a, const Group &b) { return a.away < b.away; });
    count.places = placed.size();

    // What is solid, near with bumps and then far, then what has holes, then the sky where nothing stands before it, then the
    // people, then what one can see through, and that from far to near.
    enum { Solid, Holes, Through };
    u32 given = 0;
    static const struct { int what, place; bool beyond; } rounds[] = {{Solid, Programs::Near, false}, {Solid, Programs::Far, false}, {Solid, Programs::Far, true}, {Holes, Programs::Far, false}, {Holes, Programs::Far, true},
                                                                      {Through, Programs::Far, true}, {Through, Programs::Far, false}, {Through, Programs::Near, false}};
    const bool shaded = programs.shaded, lit = programs.lit;
    for (const auto &round : rounds) {
        const bool near = round.place == Programs::Near;
        programs.shaded = shaded && !round.beyond, programs.lit = lit && !round.beyond;
        if (round.what == Through && round.beyond) {
            programs.shaded = shaded, programs.lit = lit;
            drawSky(count);
            // Creases belong to the scenery. A moving body in the depth samples leaves copies of its outline.
            creases.lay();
            drawPeople(count);
            programs.shaded = programs.lit = false;
            rsxSetBlendEnable(context, GCM_TRUE), rsxSetDepthWriteEnable(context, GCM_FALSE);
            rsxSetPolygonOffsetFillEnable(context, GCM_TRUE), rsxSetPolygonOffset(context, -1, -2);
        }
        programs.begin(round.place);
        const PackMaterial *last = nullptr;
        int which = Programs::Plain;
        for (u32 turn = 0; turn < groups.size(); turn++) {
            const Group &g = groups[round.what == Through ? groups.size() - 1 - turn : turn];
            if (near ? g.terrain == g.first : round.beyond ? g.beyond == g.end : g.beyond == g.first) continue;
            const PackModel &model = map.models[g.model];
            const u32 first = g.level ? model.far + (g.level - 1) * model.count : model.first;
            for (u32 k = first; k < first + model.count; k++) {
                const PackMesh &mesh = map.meshes[k];
                if (!mesh.indices) continue;
                const PackMaterial &a = map.materials[mesh.material];
                if ((a.flags & Blend ? Through : a.flags & Test ? Holes : Solid) != round.what) continue;
                const bool bumps = a.bump >= 0 && a.base >= 0 && !(a.flags & (Test | ShadeOnly | Water)) && !(a.flags >> 8);
                // A model may hold both layered ground and plain scenery.
                const u32 split = !bumps ? g.first : a.second >= 0 ? g.terrain : g.near;
                const u32 from = round.beyond ? std::max(g.beyond, split) : near ? g.first : split, to = near ? split : round.beyond ? g.end : g.beyond;
                if (from >= to) continue;
                if (&a != last) {
                    last = &a;
                    which = a.second >= 0 ? Programs::Layered : a.mask >= 0 ? Programs::Edged : Programs::Plain;
                    const Programs::Fragment &f = programs.fragments[programs.place][which]; // Loaded when its first piece is drawn, as that may want the thin one.
                    const s16 pictures[Programs::Cast] = {a.base, a.second, a.mask, a.bump, a.bump2 >= 0 ? a.bump2 : a.bump, a.shine};
                    for (int i = 0; i < Programs::Cast; i++) { // The shadows are there already.
                        if (f.unit[i] < 0) continue;
                        if (i == Programs::Shine && a.shine < 0) setPicture(f.unit[i], nullptr, blackAt);
                        else setPicture(f.unit[i], pictures[i], (i == Programs::Base || i == Programs::Second) ? sceneryQuality : 0);
                    }
                    const float kind[4] = {a.second >= 0 ? 1.f : 0.f, a.mask >= 0 ? 1.f : 0.f, 1 / reach, 0};
                    float tint[4] = {a.tint[0], a.tint[1], a.tint[2], a.tint[3]};
                    if (a.flags & ShadeOnly) tint[0] = tint[1] = tint[2] = 0;
                    if (a.flags & Water) tint[0] = .12f, tint[1] = .22f, tint[2] = .25f, tint[3] = .75f;
                    programs.set(Programs::Kind, kind), programs.set(Programs::Tint, tint), solid(a.flags, a.limit);
                    if (!near) {
                        const float glow[4] = {(a.flags >> 13) / 7.f * 1.6f, (a.flags >> 10 & 7) / 7.f * 1.6f, (a.flags >> 8 & 3) / 3.f * 1.6f, 0};
                        programs.set(Programs::Glow, glow);
                    }
                    rsxSetCullFaceEnable(context, a.flags & TwoSided ? GCM_FALSE : GCM_TRUE);
                    rsxSetAlphaTestEnable(context, a.flags & Test ? GCM_TRUE : GCM_FALSE);
                    if (a.flags & Test) rsxSetAlphaFunc(context, GCM_GREATER, a.flags & Blend ? a.limit : 2);
                    if (round.what == Through) rsxSetBlendFunc(context, GCM_SRC_ALPHA, a.flags & Add ? GCM_ONE : GCM_ONE_MINUS_SRC_ALPHA, GCM_ZERO, GCM_ONE);
                }
                const u32 at = map.vertices(mesh);
                rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0, at, 28, 4, S16N, GCM_LOCATION_RSX);
                rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_NORMAL, 0, at + 8, 28, 4, GCM_VERTEX_DATA_TYPE_U8, GCM_LOCATION_RSX);
                rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_COLOR0, 0, at + 12, 28, 4, GCM_VERTEX_DATA_TYPE_U8, GCM_LOCATION_RSX);
                rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_TEX0, 0, at + 16, 28, 4, F16, GCM_LOCATION_RSX);
                if (near) {
                    rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_TEX1, 0, at + 24, 28, 4, GCM_VERTEX_DATA_TYPE_U8, GCM_LOCATION_RSX);
                    const float size[4] = {model.half[0], model.half[1], model.half[2], 0};
                    programs.set(Programs::Size, size);
                }
                for (u32 i = from; i < to; i++) {
                    const Placed &p = placed[i];
                    programs.use(!near && programs.shaded && p.away > beyond ? which + Programs::Thin : which);
                    if (round.what == Through && !(a.flags & Add) && focus.wanted()) { // A leaf that is all near is in focus, whatever stands behind it.
                        const float *b = p.place->ball, d[3] = {b[0] - camera.eye[0], b[1] - camera.eye[1], b[2] - camera.eye[2]}, room = Focus::Begin * 1.5f - b[3];
                        rsxSetBlendFunc(context, GCM_SRC_ALPHA, GCM_ONE_MINUS_SRC_ALPHA, GCM_ZERO, room > 0 && dot(d, d) < room * room ? GCM_ONE_MINUS_SRC_ALPHA : GCM_ONE);
                    }
                    for (int j = 0; j < 4; j++) programs.set(Programs::Number(Programs::R0 + j), p.r[j]);
                    if (programs.shaded) for (int j = 0; j < 3; j++) programs.set(Programs::Number(Programs::L0 + j), p.l[j]);
                    programs.set(Programs::Sun, p.sun), programs.set(Programs::Up, p.up);
                    if (near) {
                        float eye[4];
                        inside(*p.place, camera.eye, eye);
                        for (int j = 0; j < 3; j++) eye[j] -= model.middle[j];
                        programs.set(Programs::Eye, eye);
                    }
                    rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES, map.indices(mesh), mesh.indices, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
                    count.draws++, count.triangles += mesh.indices / 3;
                    if (count.draws - given > 200) given = count.draws, handOver();
                }
            }
        }
    }
    programs.shaded = shaded, programs.lit = lit;
    if (focus.wanted()) {
        f32 chest[3] = {hero.at[0], hero.at[1] + (walking ? hero.body->tall * hero.size * .5f : 0), hero.at[2]}, floor = camera.eye[1] - 40;
        if (walking) floor = hero.at[1];
        focus.watch(camera, floor, walking ? chest : nullptr, walking ? hero.body->tall * hero.size * .5f : 1), handOver(), focus.finish(curr_fb);
    }
    drawOver();
    return count;
}

#ifdef SELF_TEST
// The picture on the way to the screen. False when it is one plain colour or cannot be written.
// RPCS3 gives back what the RSX drew only with "Write Color Buffers", so the test starts it with rpcs3.yml.
static bool save(const std::string &name, u32 every = 2) { // Every second point and row, as a rule
    waitRsx();
    std::string path = ASSETS + name;
    FILE *f = fopen(path.c_str(), "wb");
    if (!f) f = fopen((path = "/dev_hdd0/tmp/" + name).c_str(), "wb");
    if (!f) { printf("VIEW cannot write %s\n", path.c_str()); return false; }
    const u32 w = display_width / every, h = display_height / every;
    fprintf(f, "P6\n%u %u\n255\n", w, h);
    std::vector<u8> line(w * 3);
    u32 first = 0, other = 0;
    for (u32 y = 0; y < h; y++) {
        const volatile u32 *p = (const volatile u32 *)((const u8 *)color_buffer[curr_fb] + y * every * color_pitch);
        for (u32 x = 0; x < w; x++) {
            const u32 c = p[x * every] & 0xffffff;
            if (!x && !y) first = c;
            other += c != first;
            line[3 * x] = c >> 16, line[3 * x + 1] = c >> 8, line[3 * x + 2] = c;
        }
        fwrite(line.data(), line.size(), 1, f);
    }
    fclose(f);
    printf("VIEW %s %s\n", other ? "saved" : "BLANK", path.c_str());
    return other;
}
#endif

static std::vector<std::string> names;
#include "play.h"
#ifdef VIEW_AUDIO
#include "sound.h"
#endif
static Play play;
static bool dressing() { return hero.body && play.gearOpen() && !gearInWorld; }

// What play.h has put together, on the screen. The depth of the world is still there, so a name can be behind a house.
static void drawOver() {
    const Ui &ui = play.ui;
    if (!ui || ui.corners.empty()) return;
    const u32 at = play.ui.send();
    environment();
    rsxSetZCullEnable(context, GCM_FALSE, GCM_FALSE), rsxSetDepthWriteEnable(context, GCM_FALSE), rsxSetCullFaceEnable(context, GCM_FALSE);
    rsxSetBlendEnable(context, GCM_TRUE), rsxSetBlendFunc(context, GCM_SRC_ALPHA, GCM_ONE_MINUS_SRC_ALPHA, GCM_ZERO, GCM_ONE);
    rsxInvalidateVertexCache(context);
    programs.begin(Programs::Over);
    const Programs::Fragment &f = programs.use(Programs::Plain);
    rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0, at, sizeof(Ui::Corner), 3, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
    rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_COLOR0, 0, at + 12, sizeof(Ui::Corner), 4, GCM_VERTEX_DATA_TYPE_U8, GCM_LOCATION_RSX);
    rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_TEX0, 0, at + 16, sizeof(Ui::Corner), 2, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
    const PackTexture sheet = {8, 1, u16(ui.head.width), u16(ui.head.height), 0, 0, 0}, chart = {1, 1, u16(ui.chart.side), u16(ui.chart.side), 0, 0, 0};
    s32 shown = -1;
    bool adding = false;
    for (size_t i = 0; i < ui.runs.size(); i++) {
        const Ui::Run &r = ui.runs[i];
        const u32 many = (i + 1 < ui.runs.size() ? ui.runs[i + 1].first : ui.squares()) - r.first;
        if (!many || (r.chart && !ui.chart.at)) continue;
        if (shown != r.chart) {
            shown = r.chart;
            setPicture(f.unit[Programs::Base], r.chart ? &chart : &sheet, r.chart ? ui.chart.at : ui.pointsAt);
            rsxTextureWrapMode(context, f.unit[Programs::Base], GCM_TEXTURE_CLAMP_TO_EDGE, GCM_TEXTURE_CLAMP_TO_EDGE, GCM_TEXTURE_CLAMP_TO_EDGE, 0, GCM_TEXTURE_ZFUNC_LESS, 0);
        }
        if (adding != r.add) {
            adding = r.add;
            rsxSetBlendFunc(context, GCM_SRC_ALPHA, adding ? GCM_ONE : GCM_ONE_MINUS_SRC_ALPHA, GCM_ZERO, GCM_ONE);
        }
        rsxSetDepthTestEnable(context, r.deep ? GCM_TRUE : GCM_FALSE);
        rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES, ui.indexAt + r.first * 12, many * 6, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
    }
    rsxSetBlendEnable(context, GCM_FALSE), rsxSetDepthTestEnable(context, GCM_TRUE), rsxSetDepthWriteEnable(context, GCM_TRUE);
}

// Everybody who is around him: people, and what lives there
static void gathered() {
    const u32 beasts = gear.bodies.empty() ? 0 : battle.most();
    crowd.fill(cast, ground, std::min(map.head.people, u32(Most - 2) - beasts), hero.at[0], hero.at[2]);
    battle.enter();
    crowd.visitors(play.settings.visitors);
}
// What is left of the video memory, in one piece. How much there is at all goes by the system the program says it was made for:
// PSL1GHT says 1.92 in SYS_PROCESS_PARAM, and that makes 234 MB. The 249 MB one reads about are for 2.20 and later.
static f32 left() {
    u32 fits = 0;
    for (u32 step = 128u << 20; step >= 1u << 16; step /= 2) if (void *p = rsxMemalign(128, fits + step)) rsxFree(p), fits += step;
    return fits / 1048576.f;
}
static bool open(u32 n) {
    const std::string path = std::string(ASSETS) + names[n] + ".zone";
    const s64 before = sysGetSystemTime();
    if (const char *wrong = map.open(path.c_str())) { printf("VIEW %s %s\n", path.c_str(), wrong); return false; }
    printf("VIEW %s: %u textures, %u materials, %u meshes, %u models, %u places, %.1f MB of video memory, %.1f s\n", map.head.name, map.head.textures,
           map.head.materials, map.head.meshes, map.head.models, map.head.places, (map.head.size - map.head.at[5]) / 1048576., (sysGetSystemTime() - before) * 1e-6);
    map.lowerLaNoscea = names[n] == "lower-la-noscea";
    if (map.head.spots) camera.stand(map.head.spot[0]);
    if (map.head.open) sky.over(map.head.open - 1);
    walking = false;
    battle.ally.weapons.drop(), crowd.leave(poses), seen.clear(), shadows.forget(), focus.known = false;
    if (hidden.open((std::string(ASSETS) + names[n] + ".seen").c_str(), map.head.places)) printf("VIEW what can be seen from where: %.1f MB\n", hidden.data.size() / 1048576.);
    ground.cells.clear(), ground.walls.close(), camera.free = 0;
    if (hero.body && ground.open((std::string(ASSETS) + names[n] + ".ground").c_str())) {
        printf("VIEW ground: %u x %u cells of %.2f m\n", ground.head.wide, ground.head.deep, ground.head.cell);
        const s64 since = sysGetSystemTime();
        if (ground.walls.open((std::string(ASSETS) + names[n] + ".walls").c_str())) printf("VIEW collision: %u triangles, %.1f MB, %.1f s\n", ground.walls.head.triangles, (ground.walls.corners.size() + ground.walls.index.size() + ground.walls.begins.size() + ground.walls.entries.size()) * 4 / 1048576., (sysGetSystemTime() - since) * 1e-6);
        else printf("VIEW %s.walls is missing or damaged: he keeps to the cells\n", names[n].c_str());
        walking = hero.put(ground, ground.head.stand[0], ground.head.stand[2]);
        hero.yaw = ground.head.stand[3] * .0174533f, hero.speed = 0;
        const s64 a = sysGetSystemTime();
        battle.here = names[n];
        if (walking) gathered();
        printf("VIEW people: %u in %.0f ms\n", u32(crowd.people.size()), (sysGetSystemTime() - a) / 1000.);
    }
    if (lamps.open((std::string(ASSETS) + names[n] + ".lamps").c_str())) printf("VIEW lamps: %u flames, %.1f MB\n", lamps.head.flames, lamps.head.bricks * (Lamps::Brick + 4) / 1048576.);
    else printf("VIEW %s.lamps is missing or damaged\n", names[n].c_str());
    if (const char *wrong = play.ui.openChart((std::string(ASSETS) + names[n] + ".map").c_str())) printf("VIEW %s.map %s\n", names[n].c_str(), wrong);
    rsxInvalidateTextureCache(context, GCM_INVALIDATE_TEXTURE);
    play.arrive(names[n], true);
    return true;
}
// To a place of this map, or to where one comes in if there is none of that number. Those who were around him are around him there.
static void __attribute__((unused)) go(u32 spot) {
    const bool back = spot >= map.head.spots;
    if (!walking) return camera.stand(map.head.spot[back ? 0 : spot]);
    const float *s = map.head.spot[spot], *home = ground.head.stand;
    if (!hero.put(ground, back ? home[0] : s[0], back ? home[2] : s[2])) return;
    hero.yaw = camera.yaw = (back ? home[3] : s[3]) * .0174533f, hero.speed = 0;
    battle.ally.weapons.drop(), crowd.leave(poses), gathered();
    play.arrive(play.key, false);
}
static void __attribute__((unused)) wear(u32 who) { // Turns him into another one of the cast.
    if (!hero.body) return;
    hero.body->disarm();
    poses.drop(hero), hero.body = cast.bodies[play.settings.me = who % cast.bodies.size()];
    hero.act.which = -1, hero.manner = Body::Peace, hero.last.clear(), hero.held.clear(), hero.strands.clear(), hero.once = -1;
    for (int c = 0; c < Body::Clips; c++) hero.time[c] = fmodf(hero.time[c], fmaxf(1, hero.how().length(c)));
    cues.chant(false);
    battle.drawn = false, battle.inHand = 0, battle.engaged = battle.blow = -1;
    if (gear.bodies.size() > 3 && !gear.teach(*hero.body, play.settings.me, battle.work)) printf("VIEW he cannot learn to fight\n");
    if (gear.bodies.size() > 3) battle.learn();
}
// While a map is being read there is nothing else to see. Every one of the buffers for the screen gets this picture.
static void __attribute__((unused)) curtain(u32 n, const char *says = "One moment...") {
    if (!play.ui) return;
    for (int i = 0; i < FRAME_BUFFER_COUNT; i++) {
        play.loading(Play::placeName(names[n]).c_str(), says);
        setRenderTarget(curr_fb);
        drawOver();
        flip();
    }
    play.ui.begin();
}
// Third-person distance before wall collision. See docs/retail.md.
static constexpr float usualDistance = 5.9f, nearestDistance = 1.5f, furthestDistance = 10.f;
static float far = usualDistance;

// Only the interactive loop drives port zero. A missed stop is retried on the next picture.
static void motors(bool enabled) {
    static padActParam sent = {};
    padActParam next = {};
    if (enabled) next.small_motor = battle.vibration.small > 0, next.large_motor = battle.vibration.power;
    else battle.vibration = {};
    if ((sent.small_motor != next.small_motor || sent.large_motor != next.large_motor) && !ioPadSetActDirect(0, &next)) sent = next;
}

static int finish(int code) {
    motors(false);
    waitRsx();
    ioPadEnd();
    sysUtilUnregisterCallback(0);
    printf("VIEW end %d\n", code);
    fflush(stdout);
    return code;
}

#ifdef SELF_TEST
// START skips the timed views in a combined test and play build.
static bool skipped = false;
static void polled() {
    sysUtilCheckCallback();
#if defined THEN_FLY && defined REAL_PS3
    padData now = {};
    if (ioPadGetData(0, &now) == 0 && now.len && now.BTN_START) running = false, skipped = true;
#endif
}

#endif

int main() {
#ifdef REAL_PS3
    for (auto id : {SYSMODULE_FS, SYSMODULE_IO}) sysModuleLoad(id);
    if (freopen(ASSETS "view.log", "w", stdout)) setvbuf(stdout, nullptr, _IOLBF, 1024);
#endif
    init_screen(memalign(HOST_ADDR_ALIGNMENT, HOSTBUFFER_SIZE), HOSTBUFFER_SIZE);
    sysUtilRegisterCallback(0, event, nullptr);
    ioPadInit(1);
    setRenderTarget(curr_fb);
    printf("VIEW screen %u x %u\n", display_width, display_height);
    u32 *white = (u32 *)rsxMemalign(128, 256), plain[64];
    memset(plain, 255, sizeof plain);
    if (!white || !programs.load()) { printf("VIEW the programs do not load\n"); return finish(1); }
    toLocal(white, plain, sizeof plain);
    rsxAddressToOffset(white, &whiteAt);
    u32 *black = (u32 *)rsxMemalign(128, 256);
    memset(plain, 0, sizeof plain);
    if (!black) return finish(1);
    toLocal(black, plain, sizeof plain);
    rsxAddressToOffset(black, &blackAt);

    if (FILE *f = fopen(ASSETS "maps.txt", "r")) {
        char line[64];
        while (fgets(line, sizeof line, f)) {
            line[strcspn(line, " \r\n")] = 0;
            if (*line) names.push_back(line);
        }
        fclose(f);
    }
    if (names.empty()) { printf("VIEW no maps.txt\n"); return finish(2); }
    if (!shadows.open() || !focus.open()) printf("VIEW no room for shadows or for what is out of focus\n");
    if (!creases.open()) printf("VIEW no room for creases\n");
    if (!lamps.room()) printf("VIEW no room for the light of lamps\n");

    if (const char *wrong = sky.open(ASSETS "sky.sky")) printf("VIEW " ASSETS "sky.sky %s\n", wrong);
    else printf("VIEW sky: %u weathers, %u meshes, %.1f MB\n", sky.head.weathers, sky.head.meshes, sky.head.size / 1048576.);
    if (const char *wrong = sky ? sky.open(ASSETS "sea.sky") : nullptr) printf("VIEW " ASSETS "sea.sky %s\n", wrong);
    if (const char *wrong = play.ui.open(ASSETS "ui.ui")) printf("VIEW " ASSETS "ui.ui %s\n", wrong);
    else {
        static_assert(sizeof battle.arrival == sizeof play.ui.schedule.hit, "skill count");
        memcpy(battle.arrival, play.ui.schedule.hit, sizeof battle.arrival);
        printf("VIEW interface: %u x %u points, %u effect layers\n", play.ui.head.width, play.ui.head.height, play.ui.schedule.layers);
    }
    play.settingsPath = ASSETS "settings.txt";
    seen.reserve(Most + 2 * Equipment::Slots);
    const s64 begun = sysGetSystemTime();
    if (const char *wrong = cast.open(ASSETS "hero.chr")) printf("VIEW " ASSETS "hero.chr %s\n", wrong);
    else if (const char *wrong = gear.open(ASSETS "fight.chr", true)) { printf("VIEW " ASSETS "fight.chr %s\n", wrong); if (!poses.open({&cast}, Most)) printf("VIEW no room for poses\n"); }
    else if (!poses.open({&cast, &gear}, Most)) printf("VIEW no room for poses\n");
    if (!cast.bodies.empty() && !poses.of[0].empty()) {
        if (gear.bodies.size() > 3) weapons.load(0), printf("VIEW for fights: %u bodies, %.1f MB of pictures\n", u32(gear.bodies.size()), gear.head.size / 1048576.);
        hero = Person(cast.bodies[0]), hero.firm = true, hero.player = true;
        if (gear.bodies.size() > 3 && !gear.teach(*hero.body, 0)) printf("VIEW he cannot learn to fight\n");
        u32 corners[Body::Levels] = {}, rooms = 0;
        for (const Body *b : cast.bodies) for (u32 l = 0; l < b->levels.size(); l++) corners[l] += b->levels[l].corners;
        for (auto &s : poses.of) if (s.size() > 1) rooms += (s[1].offset - s[0].offset) * s.size();
        printf("VIEW characters: %u, on average of %u, %u, %u and %u corners, %.1f MB of pictures, %.1f MB of room for poses, %.1f s\n", u32(cast.bodies.size()), u32(corners[0] / cast.bodies.size()), u32(corners[1] / cast.bodies.size()),
               u32(corners[2] / cast.bodies.size()), u32(corners[3] / cast.bodies.size()), cast.head.size / 1048576., rooms / 1048576., (sysGetSystemTime() - begun) * 1e-6);
    }
    gcmConfiguration given;
    gcmGetConfiguration(&given);
    printf("VIEW video memory: %.1f MB, of which %.1f are left for a map\n", given.localSize / 1048576., left());

#ifdef SELF_TEST
    int failed = 0;
    // What he owns, in some mixes: all of the first things, all of the second, by turns, each slot empty, and nothing at all.
    for (Body *b : cast.bodies) if (b->owns) {
        const s64 a = sysGetSystemTime();
        u32 ways = 0, most = 0;
        auto wears = [&](u32 worn, u32 second) {
            b->worn = worn, b->second = second, ways++;
            if (const char *wrong = cast.dress(*b)) printf("VIEW clothes %u of %u: " ASSETS "hero.chr %s\n", second, worn, wrong), failed = 4;
            most = std::max(most, b->levels[0].corners);
        };
        waitRsx();
        for (u32 second : {u32(Dressed), 21u, 42u, 0u}) for (u32 bare = 0; bare <= Slots; bare++) wears(Dressed & ~(bare < Slots ? 1u << bare : 0), second);
        wears(0, 0), wears(Dressed, 0);
        printf("VIEW clothes: %u mixes, at most %u corners of %u in the file, %.1f ms each\n", ways, most, b->whole.corners, (sysGetSystemTime() - a) / 1000. / ways);
    }
    for (u32 n = 0; n < names.size() && running; n++) {
        curtain(n, "This is the test. START goes straight to the game.");
        if (!open(n)) { failed = 3; continue; }
        const bool can = walking;
        walking = false, people.away = true;
        if (sky) sky.hour = 10, sky.live(0, false);
        pose();
        for (u32 s = 0; s < 2 && s < map.head.spots; s++) {
            camera.stand(map.head.spot[s]);
            Counts c = {};
            double shown[3] = {};
            for (int way = 0; way < 3; way++) { // First as it is, and then how it was up to now: handed over in one piece, and with four looks at the shadows everywhere, too.
                ways.whole = way > 0, ways.thick = way > 1;
                s64 before = 0;
                for (int i = 0; i < PICTURES && running; i++) {
                    polled();
                    if (i == 2) before = sysGetSystemTime();
                    c = draw();
                    flip();
                }
                shown[way] = (sysGetSystemTime() - before) / 1000. / (PICTURES - 2);
            }
            // The screen only ever waits for whole sixtieths, so a few more, each to its end before the next: what the
            // main processor needs, and what it takes until the RSX is done as well. Then the same for the other ways.
            static const char *const names6[] = {"as it is", "what is hidden drawn too", "no shadows", "all in focus", "no shadows and all in focus", "four looks at the shadows everywhere", "without bumps and shine", "only corners", "light shadows", "dark creases", "scenery High", "scenery Very High"};
            for (int way = 0; way < WAYS && running; way++) {
                sceneryQuality = way == 10 ? 1 : way == 11 ? 2 : 0;
                ways.all = way == 1, shadows.on = way != 2 && way != 4, focus.on = focus.moves = way != 3 && way != 4, ways.whole = true, ways.thick = way == 5, ways.flat = way == 6, ways.corners = way == 7;
                if (shadows.deep != (way != 8)) shadows.deep = way != 8, shadows.forget();
                creases.turn(way == 9);
                waitRsx(), draw(), flip(); // The first shadows are made all at once.
                s64 processor = 0, both = 0;
                for (int i = 0; i < TIMED && running; i++) {
                    polled();
                    waitRsx();
                    const s64 a = sysGetSystemTime();
                    c = draw();
                    const s64 b = sysGetSystemTime();
                    waitRsx();
                    both += sysGetSystemTime() - a, processor += b - a;
                    if (!way && i == TIMED - 1 && !save("test-" + names[n] + "-" + char('1' + s) + ".ppm")) failed = 4;
#ifndef REAL_PS3
                    if (way == 9 && i == TIMED - 1 && !save("test-" + names[n] + "-creases-" + char('1' + s) + ".ppm")) failed = 4;
                    if (sceneryQuality && i == TIMED - 1 && !save("test-" + names[n] + (sceneryQuality == 1 ? "-high-" : "-very-high-") + char('1' + s) + ".ppm")) failed = 4;
                    if (way == 3 && i == TIMED - 1 && !save("test-" + names[n] + "-sharp-" + char('1' + s) + ".ppm")) failed = 4;
#endif
                    flip();
                }
                if (!way) printf("VIEW %s spot %u: %.1f ms a picture, %.1f when it is handed over in one piece, %.1f with four looks at the shadows as well\n", names[n].c_str(), s + 1, shown[0], shown[1], shown[2]);
                printf("VIEW   %s: %u places, %u draws, %u triangles, processor %.1f ms, until the RSX is done %.1f ms\n", names6[way], c.places, c.draws, c.triangles,
                       processor / 1000. / TIMED, both / 1000. / TIMED);
                if (!way && programs.shaded) printf("VIEW   its shadows: %u draws, %u triangles in one picture, %u in all, %u bodies\n", shadows.draws, shadows.triangles, shadows.all, shadows.bodies);
            }
            sceneryQuality = play.settings.scenery;
            ways = {}, shadows.on = focus.on = focus.moves = true, creases.turn(false);
            if (!shadows.deep) shadows.deep = true, shadows.forget();
        }
        if (!can || !running) continue;
        // And him, running straight on for a while and seen from behind and from the side.
        walking = true;
        s64 bending = 0;
        Counts c = {};
        for (int i = 0; i < PICTURES && running; i++) {
            polled();
            hero.step(ground, sinf(hero.yaw), cosf(hero.yaw), i < PICTURES / 3 ? 0 : i < PICTURES / 2 ? 1 : 2, 1 / 30.f);
            camera.yaw = hero.yaw + .7f, camera.pitch = -.12f, camera.follow(hero.at, far);
            const s64 a = sysGetSystemTime();
            pose();
            bending += sysGetSystemTime() - a;
            c = draw();
            if (i == PICTURES - 1 && !save("test-" + names[n] + "-him.ppm")) failed = 4;
            flip();
        }
        printf("VIEW %s with him: %u draws, %u triangles, bending %.2f ms, he ran to %.1f %.1f %.1f\n", names[n].c_str(), c.draws, c.triangles, bending / 1000. / PICTURES, hero.at[0], hero.at[1], hero.at[2]);
        // And the people, as many as there are, seen from above him: in motion for a while, then with a clock.
        people = {};
        if (crowd.people.empty()) continue;
        hero.put(ground, ground.head.stand[0], ground.head.stand[2]), hero.speed = 0;
        u32 most = 0;
        float where = 0;
        for (int i = 0; i < 24; i++) { // Where most of them are in view.
            u32 n = 0;
            camera.yaw = i * .2617994f, camera.pitch = -.1f, camera.follow(hero.at, 5), camera.eye[1] += .8f, camera.aim();
            for (const Person &p : crowd.people) { const float ball[4] = {p.at[0], p.at[1] + 1, p.at[2], 0}; n += camera.sees(ball, 60); }
            if (n > most) most = n, where = camera.yaw;
        }
        auto turn = [&]() {
            polled();
            hero.step(ground, 0, 0, 0, 1 / 60.f), crowd.live(ground, &hero, 1 / 60.f);
            camera.yaw = where, camera.pitch = -.1f, camera.follow(hero.at, 5), camera.eye[1] += .8f;
        };
        s64 before = 0;
        for (int i = 0; i < PICTURES && running; i++) {
            if (i == 2) before = sysGetSystemTime();
            turn(), pose(), c = draw(), flip();
        }
        const double shown = (sysGetSystemTime() - before) / 1000. / (PICTURES - 2);
        printf("VIEW %s with people: %u, %u of them in view, %.1f ms a picture\n", names[n].c_str(), u32(crowd.people.size()), u32(seen.size()) - 1, shown);
        static const struct { const char *name; bool away, still; } shows[] = {{"all of them", false, false}, {"nothing swings", false, true}, {"nobody", true, false}};
        for (const auto &show : shows) {
            people.away = show.away, swinging = !show.still;
            s64 bent = 0, processor = 0, both = 0;
            u32 made = 0;
            for (int i = -4; i < TIMED && running; i++) { // Four first, until everybody has the body that belongs here.
                if (!i) memset(Body::bench.spent, 0, sizeof Body::bench.spent);
                turn(), waitRsx();
                const s64 a = sysGetSystemTime();
                pose();
                const s64 b = sysGetSystemTime();
                c = draw();
                const s64 d = sysGetSystemTime();
                waitRsx();
                if (i >= 0) both += sysGetSystemTime() - b, processor += d - b, bent += b - a, made += poses.made;
                if (&show == shows && i == TIMED - 1 && !save("test-" + names[n] + "-people.ppm")) failed = 4;
                flip();
            }
            const double ms = 79800. * TIMED;
            printf("VIEW   %s: %.1f poses a picture, bending %.2f ms (motions %.2f, joints %.2f, corners %.2f, sending %.2f), %u draws, %u triangles, processor %.1f ms, until the RSX is done %.1f ms\n", show.name, made / double(TIMED), bent / 1000. / TIMED, Body::bench.spent[0] / ms, Body::bench.spent[1] / ms, Body::bench.spent[2] / ms, Body::bench.spent[3] / ms, c.draws,
                   c.triangles, processor / 1000. / TIMED, both / 1000. / TIMED);
        }
        people = {}, swinging = true;
        // What lies over the picture: how it looks and what it costs.
        if (play.ui && (names[n] == "uldah" || names.size() == 1)) {
            static const char *const looks[] = {"walk", "menu", "desk", "map", "aim", "talk", "configuration"};
            auto press = [](std::initializer_list<u32> keys) { for (u32 k : keys) play.press(k, .02f), play.press(0, .02f); };
            hero.put(ground, ground.head.stand[0], ground.head.stand[2]);
            for (int look = 0; look < 7 && running; look++) {
                if (look == 0) play.say("Welcome to " + std::string(Play::title()) + ".", Play::Hello), turn(), pose(), play.show(.02f);
                if (look == 1) press({Play::Menu, Play::Down, Play::Down});
                if (look == 2) press({Play::No, Play::Menu, Play::Up, Play::Up, Play::Up, Play::Yes, Play::Down, Play::Down});
                if (look == 3) press({Play::Menu, Play::Chart});
                if (look == 4) { // He goes up to whoever is nearest and aims at him.
                    press({Play::Chart});
                    s32 who = 0;
                    for (u32 i = 1; i < crowd.people.size(); i++) if (play.away(i) < play.away(who)) who = i;
                    const Person &p = crowd.people[who];
                    for (int i = 0; i < 16; i++) if (hero.put(ground, p.at[0] + 1.5f * sinf(p.yaw + i * .3926991f), p.at[2] + 1.5f * cosf(p.yaw + i * .3926991f))) break;
                    hero.yaw = where = atan2f(p.at[0] - hero.at[0], p.at[2] - hero.at[2]);
                    turn(), pose(), press({Play::Yes});
                }
                if (look == 5) press({Play::Yes});
                if (look == 6) play.end(), play.opened.clear(), play.open(Play::Config, 1);
                s64 showing = 0, with = 0, without = 0;
                for (int i = 0; i < 2 * TIMED && running; i++) { // By turns with it and without it
                    const bool now = i & 1;
                    turn(), pose();
                    const s64 a = sysGetSystemTime();
                    if (now) play.show(look == 5 ? 1.f : .1f);
                    else play.ui.begin();
                    const s64 b = sysGetSystemTime();
                    waitRsx();
                    const s64 d = sysGetSystemTime();
                    c = draw(), waitRsx();
                    (now ? with : without) += sysGetSystemTime() - d;
                    if (now) showing += b - a;
                    if (i == 2 * TIMED - 1 && !save("test-" + names[n] + "-over-" + looks[look] + ".ppm", 1)) failed = 4;
                    flip();
                }
                printf("VIEW   over the picture, %s: %u squares, putting them together %.2f ms, until the RSX is done %.1f ms, without them %.1f ms\n", looks[look], play.ui.most, showing / 1000. / TIMED, with / 1000. / TIMED, without / 1000. / TIMED);
                play.ui.most = 0;
            }
            play.end(), play.opened.clear(), play.closed.clear(), play.letGo(), play.log.clear(), play.rolled = 0, play.ui.begin(), shine.who = nullptr;
        }
        // Among lamps at night: what their light costs, then what it costs when the view turns.
        static const struct { const char *name; float x, z, yaw; } lanterns[] = {{"uldah", -27.3f, -82.8f, 2.2f}, {"central-thanalan", 41.2f, -458.1f, 1.76f}, {"mine", -93.5f, -167.2f, 1}, {"limsa", 5, 3, 1.57f}};
        for (const auto &l : lanterns) {
            if (names[n] != l.name || !lamps.head.bricks || !hero.put(ground, l.x, l.z)) continue;
            if (sky) sky.hour = 21.5f, sky.weather = sky.before = 0, sky.live(0, false);
            hero.yaw = l.yaw, battle.ally.weapons.drop(), crowd.leave(poses), gathered();
            static const char *const how[] = {"with the lamps", "without them", "while the view turns", "the same without blur"};
            for (int way = 0; way < 4 && running; way++) {
                lamps.on = way != 1, focus.moves = way != 3;
                s64 processor = 0, both = 0;
                for (int i = -3; i < TIMED && running; i++) {
                    polled();
                    hero.step(ground, 0, 0, 0, 1 / 60.f), crowd.live(ground, &hero, 1 / 60.f);
                    camera.yaw = way > 1 ? l.yaw + .04f * (i + 3) : l.yaw, camera.pitch = -.05f, camera.follow(hero.at, far, hero.body->tall * hero.size * .96f), passed = 1 / 30.f;
                    pose(), play.ui.begin(), play.flames(), waitRsx();
                    const s64 a = sysGetSystemTime();
                    c = draw();
                    const s64 b = sysGetSystemTime();
                    waitRsx();
                    if (i >= 0) both += sysGetSystemTime() - a, processor += b - a;
                    if (i == TIMED - 1 && way % 2 == 0 && !save("test-" + names[n] + (way ? "-turning.ppm" : "-night.ppm"), way ? 1 : 2)) failed = 4;
                    flip();
                }
                printf("VIEW   %s, %s: %u draws, %u triangles, processor %.1f ms, until the RSX is done %.1f ms\n", l.name, how[way], c.draws, c.triangles, processor / 1000. / TIMED, both / 1000. / TIMED);
            }
            lamps.on = focus.moves = true, play.ui.begin();
        }
        // What it takes him to walk along walls and round people.
        if (ground.walls && hero.put(ground, ground.head.stand[0], ground.head.stand[2])) {
            const s64 a = sysGetSystemTime();
            for (int i = 0; i < 300; i++) hero.step(ground, sinf(i * .02f), cosf(i * .02f), 2, 1 / 60.f, &crowd.people);
            const s64 b = sysGetSystemTime();
            for (int i = 0; i < 300; i++) camera.yaw = i * .1f, camera.follow(hero.at, far, 1);
            printf("VIEW   collision: %.3f ms a step, %.3f ms for the eye, %u triangles around him\n", (b - a) / 300000., (sysGetSystemTime() - b) / 300000., u32(ground.walls.kept.size()));
            hero.put(ground, ground.head.stand[0], ground.head.stand[2]);
        }
        // A fight, from the first blow to the last: whether somebody wins, and what it costs to think about it.
        if (!battle.foes.empty() && battle.can()) {
            const Person &p = battle.body(battle.foes[0]);
            for (int i = 0; i < 16; i++) if (hero.put(ground, p.at[0] + 2 * sinf(i * .3926991f), p.at[2] + 2 * cosf(i * .3926991f))) break;
            hero.yaw = atan2f(p.at[0] - hero.at[0], p.at[2] - hero.at[2]);
            // Catch the turning marker before it changes to three points in the fight.
            play.aimAt(battle.foes[0].who);
            camera.yaw = hero.yaw + .8f, camera.pitch = -.15f, camera.follow(hero.at, far, hero.body->tall * hero.size * .96f);
            pose(), play.show(.25f), draw(), waitRsx();
            if (!save("test-" + names[n] + "-selected.ppm", 1)) failed = 4;
            flip();
            battle.engage(0), battle.grow(11, 4859), battle.self.hp = battle.self.mostHp;
            s64 thinking = 0, all = 0;
            int i = 0;
            for (; i < 1800 && battle.foes[0].state != Battle::Dead && !battle.fallen && running; i++) {
                const s64 a = sysGetSystemTime();
                crowd.live(ground, &hero, 1 / 30.f), battle.live(1 / 30.f), hero.step(ground, 0, 0, 0, 1 / 30.f, &crowd.people);
                for (u32 k = 0; k < Battle::Skills; k++) if (battle.drawn && !battle.wrong(k)) battle.use(k);
                thinking += sysGetSystemTime() - a;
                const bool contact = battle.impact.age == 0;
                const bool peak = battle.impact.skill < Battle::Skills && fabsf(battle.impact.age - .1f) < .001f;
                if (!contact && !peak && i % 30 != 29 && i > 90) continue; // Pictures of the beginning, and later one a second
                polled(), camera.yaw = hero.yaw + .8f, camera.pitch = -.15f, camera.follow(hero.at, far, hero.body->tall * hero.size * .96f);
                const s64 b = sysGetSystemTime();
                pose(), play.show(1 / 30.f), draw(), waitRsx();
                all += sysGetSystemTime() - b;
                if (contact && !save("test-" + names[n] + "-skill-" + std::to_string(battle.impact.skill) + ".ppm", 1)) failed = 4;
                if (peak && !save("test-" + names[n] + "-light-" + std::to_string(battle.impact.skill) + ".ppm", 1)) failed = 4;
                if (i == 80 && !save("test-" + names[n] + "-fight.ppm", 1)) failed = 4;
                flip();
            }
            printf("VIEW   a fight: %.1f seconds, %s, he has %d of %d HP and %u experience, %.3f ms a step for all %u beasts\n", i / 30., battle.fallen ? "he fell" : battle.foes[0].state == Battle::Dead ? "he won" : "nobody won", battle.self.hp, battle.self.mostHp, battle.self.exp, thinking / 1000. / std::max(1, i), u32(battle.foes.size()));
            if (i >= 1800) failed = 5;
            // To where he can begin it: where one comes in if that is near enough, or else the middle of its area.
            auto near = [](u32 w) {
                const Leve::Plate &p = Leve::plate(w);
                const f32 *s = ground.head.stand, x = s[0] - p.x, z = s[2] - p.z;
                if (x * x + z * z < p.near * p.near) hero.put(ground, s[0], s[2]);
                else hero.put(ground, p.x, p.z);
            };
            // Every guildleve of this map as a whole, with his companion, without pictures, and then one that nobody finishes. The first is won, the second is not.
            for (u32 w = 0; w < Leve::Plates && running; w++) {
                if (names[n] != Leve::plate(w).map) continue;
                battle.fallen = false, battle.grow(11, 4859), battle.self.hp = battle.self.mostHp, battle.ally.with = true, battle.leve = {};
                near(w);
                const bool begun = battle.leve.take(w) && battle.begin(1);
                const s64 a = sysGetSystemTime();
                int steps = 0;
                for (; begun && steps < 20 * 60 * 30 && battle.leve.state == Leve::Running && !battle.fallen && running; steps++) {
                    if (steps % 300 == 0) polled();
                    if (battle.engaged < 0) for (u32 k = 0; k < battle.foes.size(); k++) { // On to the next one
                        const Battle::Foe &f = battle.foes[k];
                        if (!Battle::marked(f) || f.state == Battle::Dead) continue;
                        const Person &p = battle.body(f);
                        for (int j = 0; j < 16; j++) if (hero.put(ground, p.at[0] + 2 * sinf(j * .3926991f), p.at[2] + 2 * cosf(j * .3926991f))) break;
                        battle.engage(k);
                        break;
                    }
                    crowd.live(ground, &hero, 1 / 30.f), battle.live(1 / 30.f), hero.step(ground, 0, 0, 0, 1 / 30.f, &crowd.people);
                    const Battle::Foe *f = battle.foe();
                    if (f && battle.gap(*f) > 3) battle.engaged = -1; // It has gone where he does not follow here.
                    for (u32 k = 0; k < Battle::Skills; k++) if (battle.drawn && !battle.wrong(k)) battle.use(k);
                }
                const bool won = battle.leve.state == Leve::Won;
                printf("VIEW   a guildleve: %s, %s after %.0f seconds, %u of %u, %u gil, he has %d HP and his companion %d, %.3f ms a step\n", Leve::plate(w).title, won ? "won" : battle.fallen ? "he fell" : "NOT WON", steps / 30., battle.leve.done, Leve::plate(w).goal, battle.paid, battle.self.hp, battle.ally.hp, (sysGetSystemTime() - a) / 1000. / std::max(1, steps));
                battle.leve = {}, battle.fallen = false, battle.ally.weapons.drop(), crowd.leave(poses), gathered(), near(w);
                battle.leve.take(w);
                const bool again = battle.begin(0);
                battle.leve.left = .1f;
                for (int j = 0; j < 10; j++) crowd.live(ground, &hero, 1 / 30.f), battle.live(1 / 30.f);
                if (running && (!won || !again || battle.leve.state != Leve::Lost)) printf("VIEW   the guildleve does not do what it should\n"), failed = 5;
                battle.leve = {}, battle.paid = 0, battle.ally.weapons.drop(), crowd.leave(poses), gathered();
            }
            // The first beast once more, as everything else he can be. He has to win, and with a shield he has to block.
            for (u32 w = 1; w < Armoury::Works && w < gear.sets.size() && running; w++) {
                battle.fallen = false, battle.enter();
                if (!battle.become(w, 11, 0) || battle.foes.empty()) { printf("VIEW he cannot learn to fight as a %s\n", Armoury::work(w).plain), failed = 5; continue; }
                battle.self.hp = battle.self.mostHp, battle.ally.with = false;
                Battle::Foe &f = battle.foes[0];
                const Person &p = battle.body(f);
                f.hp = f.most = 2000;
                for (int j = 0; j < 16; j++) if (hero.put(ground, p.at[0] + 2 * sinf(j * .3926991f), p.at[2] + 2 * cosf(j * .3926991f))) break;
                battle.engage(0);
                int steps = 0, blocks = 0, used[Battle::Skills] = {};
                bool shielded = false;
                for (; steps < 6000 && f.state != Battle::Dead && running; steps++) {
                    if (steps % 300 == 0) polled();
                    battle.self.hp = battle.self.mostHp;
                    if (w >= Armoury::Conjurer) battle.self.mp = Battle::MaxMp;
                    crowd.live(ground, &hero, 1 / 30.f), battle.live(1 / 30.f), hero.step(ground, 0, 0, 0, 1 / 30.f, &crowd.people);
                    if (hero.busy(Body::Guard) && !shielded) blocks++;
                    shielded = hero.busy(Body::Guard);
                    for (u32 k = Battle::Skills; k--;) if (battle.drawn && !battle.wrong(k)) used[k] += battle.use(k); // The dear ones first, or they never get their turn.
                }
                bool all = f.state == Battle::Dead && (blocks || !Armoury::work(w).shield);
                if (w >= Armoury::Conjurer) for (int count : used) if (!count) all = false;
                printf("VIEW   a fight as a %s: %s after %.0f seconds, %d blocks, skills %d %d %d %d %d\n", Armoury::work(w).plain, all ? "won" : "NOT WON", steps / 30., blocks, used[0], used[1], used[2], used[3], used[4]);
                if (running && !all) failed = 5;
            }
            battle.become(Armoury::Lancer, 11, 4859), battle.ally.with = true, battle.enter();
            battle.words.clear(), battle.fresh = false, battle.grow(11, 4859), battle.rise(), battle.ally.weapons.drop(), crowd.leave(poses), gathered(), play.log.clear(), play.rolled = 0, play.letGo(), play.ui.begin(), shine.who = nullptr;
        }
        // The sky at four hours of a day, and what it costs.
        if (!sky || !map.head.open) continue;
        static const struct { float hour, yaw, pitch; u32 weather; const char *name; } looks[] = {{6.3f, .95f, .25f, Sky::Fair, "06"}, {12, 2.6f, .15f, Sky::Fair, "12"}, {17.7f, -1.3f, .2f, Sky::Fair, "18"}, {0, .3f, .42f, Sky::Clear, "00"}};
        const u32 stand = names[n] == "uldah" && map.head.spots > 1; // In the town the roofs, where one sees some of it.
        walking = false;
        for (const auto &look : looks) {
            sky.hour = look.hour, sky.weather = sky.before = look.weather, sky.change = 1, sky.live(0, false);
            s64 all = 0, without = 0, processor = 0;
            for (int i = -2; i < 2 * TIMED && running; i++) {
                turn(), camera.stand(map.head.spot[stand]), camera.yaw = look.yaw, camera.pitch = look.pitch;
                pose(), waitRsx();
                skyOver = i < TIMED;
                const s64 a = sysGetSystemTime();
                c = draw();
                const s64 b = sysGetSystemTime();
                waitRsx();
                if (i >= 0) (i < TIMED ? all : without) += sysGetSystemTime() - a;
                if (i >= 0 && i < TIMED) processor += b - a;
                if (i == TIMED - 1 && !save("test-" + names[n] + "-sky-" + look.name + ".ppm")) failed = 4;
                flip();
            }
            skyOver = true;
            printf("VIEW   sky at %s o'clock, %s: %u draws, processor %.1f ms, until the RSX is done %.1f ms, without the sky %.1f ms\n", look.name, sky.head.names[look.weather], c.draws, processor / 1000. / TIMED, all / 1000. / TIMED, without / 1000. / TIMED);
        }
        sky.weather = sky.before = 0, walking = true;
    }
    // Whoever owns two things for a slot dresses in Gear with the buttons. Last of all, as the menu also puts the shield away and sets how things
    // are drawn. Nothing of it is kept.
    if (sky) sky.hour = 10, sky.live(0, false);
    if (play.ui && map.local && hero.body && !ground.cells.empty()) for (u32 who = 0; who < cast.bodies.size() && running; who++) {
        if (!cast.bodies[who]->owns) continue;
        const Settings was = play.settings;
        const u32 before = std::find(cast.bodies.begin(), cast.bodies.end(), hero.body) - cast.bodies.begin();
        auto press = [](std::initializer_list<u32> keys) { for (u32 k : keys) play.press(k, .02f), play.press(0, .02f); };
        auto photo = [&](const char *name) {
            for (int i = 0; i < 4; i++) play.show(.25f);
            pose(), play.show(.25f), draw();
            if (!save(std::string("test-clothes-") + name + ".ppm", 1)) failed = 4;
            flip();
        };
        auto world = [&](const char *name) { play.ui.begin(), pose(), draw(), save(std::string("test-clothes-") + name + ".ppm", 1) || (failed = 4), flip(); };
        hero.put(ground, ground.head.stand[0], ground.head.stand[2]), wear(who), play.apply();
        camera.yaw = hero.yaw + 2.75f, camera.pitch = -.08f, camera.follow(hero.at, 2.1f, hero.body->tall * hero.size * .62f), world("first");
        gearAngle = 2.75f, play.open(Play::Gear), photo("gear");
        for (int i = 2; i < Play::Pieces; i++) { // The second row is the second thing, or for the cap to take it off.
            play.opened.back().at = i, press({Play::Yes, Play::Down});
            if (i == 3) photo("choice");
            press({Play::Yes});
        }
        play.opened.back().at = 3, photo("gear-second");
        if (hero.worn != (Dressed & ~(1u << Cap)) || hero.second != hero.body->owns || play.opened.size() != 1) printf("VIEW clothes: Gear has put on %u of %u instead\n", hero.second, hero.worn), failed = 4;
        play.opened.clear(), play.closed.clear(), play.open(Play::Inventory, 6), photo("inventory");
        play.opened.clear(), play.closed.clear(), world("second");
        printf("VIEW clothes: dressed in Gear, %u corners show\n", hero.body->levels[0].corners);
        wear(before), play.settings = was, play.apply(), play.log.clear(), play.rolled = 0, play.ui.begin();
        gearAngle = 0;
    }
    walking = false, people = {}, sky.hour = 10, play.ui.begin(), play.wish = {};
    printf("VIEW test %s %d\n", skipped ? "left early" : "done", failed);
    if (skipped) running = true, skipped = false;
#endif
#if defined SELF_TEST && !defined THEN_FLY
    map.close();
    return finish(failed);
#else
    play.settings.load(play.settingsPath.c_str()), battle.kit = play.settings.kit, play.apply(), wear(play.settings.me);
    play.classed(), battle.self.hp = battle.self.mostHp;
    battle.leve = {}, play.keeps = true;
    if (play.settings.leve) battle.leve.take(play.settings.leve - 1);
    u32 at = 0, tried = 0;
    for (u32 i = 0; i < names.size(); i++) {
        if (names[i] == "lower-la-noscea") { at = i; break; }
        if (names[i] == "limsa") at = i;
    }
    for (; tried < names.size(); tried++) {
        curtain(at);
        if (open(at)) break;
        at = (at + 1) % names.size();
    }
    if (tried == names.size()) return finish(3);
#ifdef VIEW_AUDIO
    cues.pending[0] = cues.pending[1] = 0;
    sound.begin();
#endif
    battle.vibration = {}; // Discard the self test's hits.
    play.say("Welcome to Eorzea!", Play::Hello);
    padData now = {};
    Meant meant;
    Orbit orbit;
    LockedCamera lock;
    CameraArc arc;
    CameraTrigger trigger;
    Center center;
    Autorun autorun;
    Shoulder shoulder;
    u32 pictures = 0, beside = 0;
    s64 bending = 0, making = 0, slowest = 0, over = 0;
    u32 made = 0, inView = 0;
    if (walking) camera.yaw = hero.yaw, orbit = {}, camera.pitch = orbit.pitch(far);
    s64 before = sysGetSystemTime(), told = before, counted = before;
    while (running) {
        sysUtilCheckCallback();
        padData fresh = {};
        if (ioPadGetData(0, &fresh) == 0 && fresh.len) now = fresh;
        const s64 time = sysGetSystemTime();
        const float seconds = fminf(.1f, (time - before) * 1e-6f);
        battle.vibration.advance(seconds);
        if (pictures) slowest = std::max(slowest, time - before);
        before = time;
        if (++beside, time - counted > 500000) play.rate = beside * 1e6f / (time - counted), beside = 0, counted = time;
        float lockAcross = 0, lockVertical = 0;
        if (now.len) {
            shoulder.hear(walking && now.BTN_L1, battle.guards());
            const struct { u32 is, key; } keys[] = {{now.BTN_UP, Play::Up}, {now.BTN_DOWN, Play::Down}, {now.BTN_LEFT, Play::Left}, {now.BTN_RIGHT, Play::Right}, {now.BTN_CROSS, Play::Yes}, {now.BTN_CIRCLE, Play::No},
                                                    {now.BTN_START, Play::Menu}, {now.BTN_SELECT, Play::Hide}, {now.BTN_TRIANGLE, Play::Chart}, {now.BTN_SQUARE, Play::Fly}, {walking ? now.BTN_L2 : 0u, Play::Rows}, {walking ? now.BTN_R1 : 0u, Play::Arm}, {walking ? now.BTN_R3 : 0u, Play::Lock}, {shoulder.brace(), Play::Brace}};
            battle.stamina.holding = shoulder.brace() && play.opened.empty() && !play.talking();
            u32 down = 0;
            for (const auto &k : keys) if (k.is) down |= k.key;
            play.press(down, seconds);
            auto stick = [](u32 v) { const float s = (int(v) - 128) / 127.f; return fabsf(s) < .2f ? 0 : fmaxf(-1, s); };
            float x = stick(now.ANA_L_H), z = -stick(now.ANA_L_V);
            const float y = int(now.BTN_R2) - int(now.BTN_L2);
            const bool active = walking && !battle.fallen && !play.still() && play.opened.empty();
            const bool forward = play.cameraButton(trigger, now.BTN_R2, active, seconds);
            if (play.gearOpen()) gearAngle = Person::wrap(gearAngle + stick(now.ANA_R_H) * seconds * 2.4f);
            else if (play.charting()) play.look(x, z, y, seconds);
            else {
                if (walking) {
                    const float across = stick(now.ANA_R_H), up = stick(now.ANA_R_V);
                    if (now.BTN_L2) far = zoomed(far, up, nearestDistance, furthestDistance, seconds); // As in A Realm Reborn: held, the right stick goes nearer and further.
                    if (play.targeting.tracking() && play.there(play.target)) {
                        center.on = false;
                        lockAcross = across, lockVertical = now.BTN_L2 ? 0 : up;
                    } else {
                        if (across || (up && !now.BTN_L2)) center.on = false;
                        else if (forward) center.begin(trigger.heading);
                        orbit.turn(camera.yaw, across, now.BTN_L2 ? 0 : up, seconds);
                        center.live(camera.yaw, orbit.height, seconds);
                        camera.pitch = orbit.pitch(far);
                    }
                } else {
                    camera.yaw -= stick(now.ANA_R_H) * 2.2f * seconds;
                    camera.pitch = fmaxf(-1.4f, fminf(1.4f, camera.pitch - stick(now.ANA_R_V) * 1.6f * seconds));
                }
            }
            camera.aim();
            autorun.press(shoulder.run());
            if (battle.guards() || shoulder.brace() || !walking || play.talking() || battle.fallen || people.away) autorun.on = false;
            if (walking) {
                if (!play.still()) autorun.hear(x, z);
                const float push = play.still() || battle.rooted() ? 0 : sqrtf(x * x + z * z), s = sinf(camera.yaw), c = cosf(camera.yaw);
                meant.hear(s * z - c * x, c * z + s * x, battle.stamina.held > .15f || battle.stamina.up ? fminf(push, .4f) : push, seconds);
                if (push > 0 && battle.stamina.enabled && (hero.busy(Body::Slash) || hero.busy(Body::Thrust))) hero.stop(); // It has landed, and he need not stand there until the motion ends.
                const Person *opponent = play.targeting.tracking() && play.there(play.target) ? &crowd.people[play.target] : nullptr;
                hero.step(ground, meant.x, meant.z, meant.how, seconds, people.away ? nullptr : &crowd.people, opponent);
            } else if (!play.still()) {
                const float speed = (now.BTN_R1 ? 45 : 11) * seconds;
                for (int i = 0; i < 3; i++) camera.eye[i] += (camera.forward[i] * z + camera.right[i] * x) * speed;
                camera.eye[1] += y * speed;
            }
        } else if (walking) hero.step(ground, 0, 0, 0, seconds, people.away ? nullptr : &crowd.people);
        const Play::Wish wish = play.wish;
        play.wish = {};
        if (wish.what) motors(false), autorun.on = center.on = false, arc = {}, lock.who = -1;
        switch (wish.what) {
        case Play::Wish::End: running = false; break;
        case Play::Wish::Go: go(wish.n); break;
        case Play::Wish::Back: go(~0u); break;
        case Play::Wish::Body: wear(wish.n); break;
        case Play::Wish::Land: // From walking to flying and back
            if (!hero.body || ground.cells.empty()) break;
            play.end(), play.letGo();
            if (walking) walking = false, battle.put();
            else if (hero.put(ground, camera.eye[0], camera.eye[2])) walking = true, hero.yaw = camera.yaw, orbit = {}, camera.pitch = orbit.pitch(far);
            else play.say("There is no ground to land on.", Play::Told);
            break;
        case Play::Wish::Travel: {
            u32 tries = 0;
            at = wish.n;
            curtain(at);
            while (!open(at) && ++tries < names.size()) at = (at + 1) % names.size();
            if (!map.local) running = false;
            if (walking) camera.yaw = hero.yaw, orbit = {}, camera.pitch = orbit.pitch(far);
            before = sysGetSystemTime();
            break;
        }
        default: break;
        }
        if (!running) break;
        // He looks at the one he aims at, or talks to.
        hero.gazing = walking && play.there(play.target);
        if (hero.gazing) { const Person &p = crowd.people[play.target]; hero.gaze[0] = p.at[0], hero.gaze[1] = p.at[1] + p.lift + p.body->tall * p.size * .9f, hero.gaze[2] = p.at[2]; }
        const s64 a = sysGetSystemTime();
        if (!people.away) crowd.live(ground, walking ? &hero : nullptr, seconds);
        if (!people.away) battle.live(seconds);
        motors(play.settings.vibration && walking && !people.away);
        if (!people.away && walking) crowd.along(ground, hero, [](float x, float y, float z) { const float ball[4] = {x, y + 1, z, 2}; return !camera.sees(ball, 400); });
        if (!people.away && walking) battle.range(seconds, play.target);
        if (walking) {
            const float high = hero.body->tall * hero.size * .96f;
            using Point = LockedCamera::Point;
            const Point player{hero.at[0], hero.at[1] + high, hero.at[2]};
            const auto forward = [&]() { return player - Point{camera.eye[0], camera.eye[1], camera.eye[2]}; };
            const bool tracking = play.targeting.tracking() && play.there(play.target) && !battle.fallen;
            const int next = tracking ? play.target : -1;
            const bool change = next != lock.who;
            CameraArc::View goal{camera.yaw, camera.pitch, orbit.range(far)};
            if (tracking) {
                const Person &p = crowd.people[next];
                const Point other{p.at[0], p.at[1] + p.lift + p.body->tall * p.size * .56f, p.at[2]};
                lock.update(next, player, other, hero.at[1], far, lockAcross, lockVertical, seconds, camera.eye);
                goal = CameraArc::View::along(player - lock.eye, camera.yaw);
            } else lock.who = -1;
            // Check walls along the actual arc. On release, keep the view direction while the eye recentres.
            const auto current = arc.swing(goal, change, forward(), camera.yaw, camera.pitch, seconds);
            camera.yaw = current.yaw, camera.pitch = current.pitch;
            camera.follow(hero.at, current.range, high, seconds);
            const auto view = tracking ? arc.aim(goal, current, forward(), lock.focus - player) : goal;
            camera.yaw = view.yaw, camera.pitch = view.pitch;
            if (tracking) orbit.height = fmaxf(-5, fminf(8, -far * tanf(camera.pitch)));
        }
        const Camera travelCamera = camera;
        gearInWorld = walking && hero.body && play.gearOpen();
        if (gearInWorld) {
            // Keep the field behind the slots. Fall back to the separate view in tight corners.
            const float height = hero.body->tall * hero.size;
            camera.yaw = hero.yaw + gearAngle, camera.pitch = -.10f;
            const float distance = height * camera.tall * 360 / 264;
            camera.follow(hero.at, distance, height * .68f);
            const float dx = camera.eye[0] - hero.at[0], dz = camera.eye[2] - hero.at[2];
            if (dx * dx + dz * dz < .81f * distance * distance) camera = travelCamera, gearInWorld = false;
        }
        if (sky) sky.live(seconds, true);
        pose();
        const s64 b = sysGetSystemTime();
        bending += b - a, made += poses.made, inView += seen.size();
#ifdef VIEW_AUDIO
        sound.zone(names[at], battle.fighting());
        if (walking && hero.body) {
            sound.player.feet(hero, seconds);
            if (!people.away && battle.helped() && Battle::gap(hero, *battle.friend_()) < 8)
                sound.companion.feet(*battle.friend_(), seconds);
        }
        if (!people.away) sound.actions(battle);
#endif
        play.show(seconds), passed = seconds;
        const s64 d = sysGetSystemTime();
        over += d - b;
        const Counts c = draw();
        if (gearInWorld) camera = travelCamera, gearInWorld = false;
        making += sysGetSystemTime() - d;
        flip();
        pictures++;
        if (time - told > TELL) {
            printf("VIEW %.1f pictures a second, eye at %.1f %.1f %.1f, %u places, %u draws, %u triangles, %s, %02d:%02d %s, shadows %s, %s, %s, %.1f in view, %.1f poses a picture in %.2f ms, %u squares over it in %.2f ms, processor %.1f ms, waiting for the RSX %.1f ms, which waited itself in %.0f of 100, slowest picture %.1f ms\n", pictures * 1e6 / (time - told), camera.eye[0], camera.eye[1], camera.eye[2],
                   c.places, c.draws, c.triangles, walking ? "walking" : "flying", int(sky.hour), int(sky.hour * 60) % 60, sky ? sky.head.names[sky.weather] : "no sky", !programs.shaded ? "off" : shadows.deep ? creases.on ? "deep with creases" : "deep" : creases.on ? "light with creases" : "light", focus.wanted() ? "far things out of focus" : "all in focus", people.away ? "nobody" : "people", inView / double(pictures), made / double(pictures), bending / 1000. / pictures, play.ui.most, over / 1000. / pictures, making / 1000. / pictures, waited / 1000. / pictures, 100. * idle / pictures, slowest / 1000.);
            waited = idle = pictures = 0, told = time, bending = making = slowest = over = 0, play.ui.most = 0, made = inView = 0;
        }
    }
#ifdef VIEW_AUDIO
    sound.close();
#endif
    map.close();
#ifdef SELF_TEST
    return finish(failed); // What the test before the flight found
#else
    return finish(0);
#endif
#endif
}
