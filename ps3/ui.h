#pragma once
// What lies over the picture: windows, gauges, letters and maps, out of the pictures tools/ui.py makes. A picture is put together
// anew every time, as squares in main memory, and goes to the RSX in one piece. Nothing here draws. main.cpp does, in drawOver.
//
// Places are points of a screen of 1280 x 720, whatever the real one has.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include <ppu-types.h>
#include <rsx/rsx.h>
#include "hits.h"
#include "surface.h"
#include "local.h"

typedef u32 Colour; // Red, green, blue and how solid, two digits each
static inline Colour faded(Colour c, f32 much) { return (c & ~255u) | u32((c & 255) * fmaxf(0, fminf(1, much)) + .5f); }

struct Ui {
    // In the order of tools/ui.py.
    enum Sprite { Blue, Ornate, Weave, Row, Button, Pressed, Star, Line, Strip, Soft, Edge, Swoosh, Gauge, Point0, Point1, Point2, Point3, Hp, Mp, Tp, HpFlow, MpFlow, TpFlow, More, Checked, Unchecked,
                  Horn, Dart, Select, Weapon, Hostile, Ready, Distant, White, Dot, Me, Cross, Circle, Triangle, Square, Sun, Moon, Close, Flare, Lance, True, Vorpal, Feint, Blood, Heavy, Pierce, Spiral, VorpalHit, Fire, FeintHit, HeavyHit, BloodAura, TrueGlow, VorpalGlow, FeintGlow, FeintCore, HeavyGlow, HitGlow, HitCore, HitRing, CriticalRing,
                  Rock, Dust, RockHit, RockGlow, CureGlow, CureVeil, Wind, WindCore, WindFlash, WindRing, Ward, WardRing, StanceGlow, StanceAura, StanceRing, Bolt, BoltRing, ParsimonyAura, ParsimonyFlash, Frost, FrostGlow, DrainAura, DrainRing, Flame, FlameHit,
                  WindDust, Afterglow, IceDust, IceSpark, FlameGlow, SpellFrames,
                  StoneChip = SpellFrames + 40, StoneFlake, Plate, Plaque, Area, Clock, Gil, Leve, Hat, Coat, Belt, Legs, Limbs, Shield, Sword, FastBlade, SavageBlade, Phalanx, Rampart, Aegis, Cane, Stone, Cure, Aero, Protect, Cleric, Scepter, Thunder, Parsimony, Blizzard, Necrogenesis, FireSpell, Mark, Ring, Harpoon, Gladius, Weathered, Hoplon, PotHelm, Survival,
                  Sheathed, Drawn, Links, Bag, Speech, Menu, Objective, Amber, Azure, WeatheredRod,
                  OvalPlate, SteelPlate, BronzePlate, OlivePlate, OvalFace, SteelFace, BronzeFace, OliveFace, LanceSign, SwordSign, CaneSign, ScepterSign, TrueSign, VorpalSign, FeintSign, HeavySign, BloodSign, FastSign, SavageSign, PhalanxSign, RampartSign, AegisSign, StoneSign, CureSign, AeroSign, ProtectSign, ClericSign, ThunderSign, ParsimonySign, BlizzardSign, NecroSign, FireSign,
                  Rail, Slim, Chevron, Needle, Orb, Tab, TabDim, WarmArc, CoolArc, Band, Sill, Potion, HiPotion, Ether, HiEther, Elixir, Tabard, Vambraces, PlateBelt, Thighboots, Sprites };
    enum Size { Large, Middle, Small, Sizes };
    enum { Room = 4096, Turns = 4, First = 32, Letters = 224 }; // Room: squares in one picture
    struct Head { char magic[4]; u32 width, height, sprites, sizes, first, letters, spriteAt, sizeAt, pointsAt; } head;
    // tools/particles.py writes this after the sheet. Only the sheet goes to local memory.
    struct Schedule { char magic[4]; u32 layers, samples, sprays; f32 hit[5]; } schedule;
    std::vector<Hits::Layer> layers;
    std::vector<Hits::Sample> samples;
    std::vector<Hits::Spray> sprays;
    std::vector<Surface> surfaces;
    struct Place { char name[12]; u16 x, y, w, h; };
    struct Letter { u16 x, y, w, h; f32 left, top, step; };
    struct Font { f32 line, base; Letter letters[Letters]; };
    static_assert(sizeof(Head) == 40 && sizeof(Place) == 20 && sizeof(Letter) == 20 && sizeof(Font) == 8 + 20 * Letters, "ui.py says otherwise");
    struct Corner { f32 at[3]; Colour colour; f32 uv[2]; };
    struct Run { u32 first; bool chart, deep, add; }; // Squares that follow each other with the same picture. chart: the map's. deep: behind what is nearer
    struct Chart { u32 at, side; f32 metres, x, z; } chart = {}; // The map of a place, north up. Nothing if at is 0.

    Place places[Sprites];
    Font fonts[Sizes];
    std::vector<Corner> corners;
    std::vector<Run> runs;
    u32 pointsAt = 0, indexAt = 0, at[Turns] = {}, turn = 0, most = 0;
    u8 *local[Turns] = {}, *chartLocal = nullptr;
    f32 deepness = 0, grown = 1; // grown: how large letters are drawn
    // For what opens, closes and slides: everything is moved, made larger or smaller round a point, and faded.
    struct Way { f32 much = 1, zoom = 1, x = 0, y = 0, right = 0, down = 0; } way;
    explicit operator bool() const { return pointsAt; }

    const char *open(const char *path) {
        FILE *f = fopen(path, "rb");
        if (!f) return "is missing (tools/maps.py makes it)";
        const char *wrong = read(f);
        fclose(f);
        if (wrong) pointsAt = 0;
        return wrong;
    }
    const char *read(FILE *f) {
        if (fread(&head, sizeof head, 1, f) != 1 || memcmp(head.magic, "XUI1", 4) || head.sprites != Sprites || head.sizes != Sizes || head.first != First || head.letters != Letters) return "is not for this viewer (tools/maps.py makes it anew)";
        if (head.width > 4096 || head.height > 4096 || (head.width & 15)) return "is damaged";
        if (fseek(f, head.spriteAt, SEEK_SET) || fread(places, sizeof places, 1, f) != 1 || fseek(f, head.sizeAt, SEEK_SET) || fread(fonts, sizeof fonts, 1, f) != 1) return "ends too early";
        const u32 bytes = head.width * head.height * 4, own = (Room * 4 * sizeof(Corner) + 127) & ~127u;
        std::vector<u8> part(bytes);
        if (fseek(f, head.pointsAt, SEEK_SET) || fread(part.data(), bytes, 1, f) != 1) return "ends too early";
        static_assert(sizeof(Schedule) == 36, "particles.py says otherwise");
        if (fread(&schedule, sizeof schedule, 1, f) != 1 || memcmp(schedule.magic, "VFX4", 4) ||
            schedule.layers > 128 || schedule.samples > 16384 || schedule.sprays > 16) return "has no valid effect schedule";
        layers.resize(schedule.layers), samples.resize(schedule.samples), sprays.resize(schedule.sprays);
        if (fread(layers.data(), sizeof(Hits::Layer), layers.size(), f) != layers.size() ||
            fread(samples.data(), sizeof(Hits::Sample), samples.size(), f) != samples.size() ||
            fread(sprays.data(), sizeof(Hits::Spray), sprays.size(), f) != sprays.size()) return "has incomplete effects";
        for (const Hits::Spray &s : sprays)
            if (s.set < Hits::Large || s.set >= Hits::Spell || s.count > 64 || !(s.life > 0 && s.drag > 0 && s.drag < 1)) return "has a damaged spray";
        for (const Hits::Layer &l : layers)
            if (l.set >= Hits::Sets || l.sprite < Pierce || l.sprite >= Plate || l.count < 2 || l.count > samples.size() ||
                l.first > samples.size() - l.count || !(l.start >= 0 && l.start <= 300)) return "has a damaged effect";
        for (const Hits::Sample &s : samples)
            if (s.sprite < Pierce || s.sprite >= Plate || !isfinite(s.angle) ||
                !isfinite(s.shift[0]) || !isfinite(s.shift[1]) || !isfinite(s.shift[2])) return "has a damaged animation";
        for (int i = 0; i < 4; i++) if (!(schedule.hit[i] > 0 && schedule.hit[i] < 65)) return "has a damaged hit time";
        if (!Surface::load([&](void *to, size_t bytes) { return fread(to, 1, bytes, f) == bytes; }, layers, surfaces))
            return "has a damaged spell mesh";
        u8 *all = (u8 *)rsxMemalign(128, bytes + own * Turns + Room * 12);
        if (!all) return "does not fit into video memory";
        u32 begin;
        rsxAddressToOffset(all, &begin);
        toLocal(all, part.data(), bytes);
        for (int i = 0; i < Turns; i++) local[i] = all + bytes + own * i, at[i] = begin + bytes + own * i;
        std::vector<u16> index;
        for (u32 i = 0; i < Room; i++) for (u32 k : {0, 1, 2, 2, 1, 3}) index.push_back(4 * i + k);
        toLocal(all + bytes + own * Turns, index.data(), index.size() * 2);
        indexAt = begin + bytes + own * Turns, pointsAt = begin;
        // Room for the largest map there is, so that none has to be made while others come and go.
        chartLocal = (u8 *)rsxMemalign(128, 1024 * 1024 / 2);
        corners.reserve(Room * 4);
        return nullptr;
    }
    const char *openChart(const char *path) { // Call waitRsx() before.
        chart = {};
        if (!chartLocal) return "has no room";
        FILE *f = fopen(path, "rb");
        if (!f) return "is missing";
        struct { char magic[4]; u32 side; f32 metres, x, z; u32 spare[3]; } h;
        std::vector<u8> part;
        const char *wrong = nullptr;
        if (fread(&h, sizeof h, 1, f) != 1 || memcmp(h.magic, "XMP1", 4) || h.side != 1024) wrong = "is not a map for this viewer";
        else if (part.resize(h.side * h.side / 2), fread(part.data(), part.size(), 1, f) != 1) wrong = "ends too early";
        fclose(f);
        if (wrong) return wrong;
        toLocal(chartLocal, part.data(), part.size());
        rsxAddressToOffset(chartLocal, &chart.at), chart.side = h.side, chart.metres = h.metres, chart.x = h.x, chart.z = h.z;
        return nullptr;
    }

    void begin() { corners.clear(), runs.clear(), deepness = 0, grown = 1, way = {}; }
    u32 squares() const { return corners.size() / 4; }
    void run(bool chart, bool deep, bool add = false) { if (runs.empty() || runs.back().chart != chart || runs.back().deep != deep || runs.back().add != add) runs.push_back({squares(), chart, deep, add}); }

    // Four corners: the upper left, the upper right, the lower left and the lower right one, in points of the screen, and where in the picture.
    void square(const f32 (&p)[4][2], const f32 (&uv)[4][2], const Colour (&c)[4]) {
        if (squares() >= Room) return;
        for (int i = 0; i < 4; i++) {
            const f32 x = way.x + (p[i][0] - way.x) * way.zoom + way.right, y = way.y + (p[i][1] - way.y) * way.zoom + way.down;
            corners.push_back({{x / 640 - 1, 1 - y / 360, deepness}, way.much < 1 ? faded(c[i], way.much) : c[i], {uv[i][0], uv[i][1]}});
        }
    }
    void hung(const f32 (&p)[4][3], const Colour (&c)[4], bool add = false) { // In the world: a place on the screen and how deep it is, for each corner
        run(false, true, add);
        if (squares() >= Room) return;
        const f32 u = (places[White].x + 2.f) / head.width, v = (places[White].y + 2.f) / head.height;
        for (int i = 0; i < 4; i++) corners.push_back({{p[i][0] / 640 - 1, 1 - p[i][1] / 360, p[i][2]}, c[i], {u, v}});
    }
    void hung(const f32 (&p)[4][3], Colour c, Sprite sprite) { // A picture in the world, of light alone. Upper left, upper right, lower left, lower right
        run(false, true, true);
        if (squares() >= Room) return;
        const Place &s = places[sprite];
        for (int i = 0; i < 4; i++) corners.push_back({{p[i][0] / 640 - 1, 1 - p[i][1] / 360, p[i][2]}, c, {(s.x + (i & 1 ? s.w : 0.f)) / head.width, (s.y + (i & 2 ? s.h : 0.f)) / head.height}});
    }
    void triangle(const Surface::Point (&p)[3], const float (&light)[3], Sprite sprite) {
        const Place &s = places[sprite];
        run(false, true, true);
        // Repeat the last corner. The second triangle of the usual square then has no area.
        // One pass per face. Two wards alone could otherwise exhaust the room for the HUD.
        if (squares() >= Room) return;
        Colour colours[3] = {};
        bool visible = false;
        for (int i = 0; i < 3; i++) {
            for (int k = 0; k < 3; k++)
                colours[i] = (colours[i] << 8) | u32(.5f + 255 * fminf(1, fmaxf(0, light[k] * p[i].tint[k] * p[i].tint[3])));
            visible |= colours[i] != 0;
            colours[i] = (colours[i] << 8) | 255;
        }
        if (!visible) return;
        for (int i : {0, 1, 2, 2}) {
            const auto &v = p[i];
            corners.push_back({{v.at[0] / 640 - 1, 1 - v.at[1] / 360, v.at[2]}, colours[i],
                               {(s.x + .5f + v.uv[0] * (s.w - 1)) / head.width, (s.y + .5f + v.uv[1] * (s.h - 1)) / head.height}});
        }
    }
    void lit(const f32 (&p)[4][3], const Colour (&c)[4]) { hung(p, c, true); } // The same without a picture
    void glowing(f32 x, f32 y, f32 z, f32 half, Colour c, Sprite sprite = Flare, f32 high = -1) { // A soft light in the world. z: how deep it is
        run(false, true, sprite != Flare);
        if (squares() >= Room) return;
        const Place &p = places[sprite];
        if (high < 0) high = half;
        for (int i = 0; i < 4; i++) corners.push_back({{(x + (i & 1 ? half : -half)) / 640 - 1, 1 - (y + (i & 2 ? high : -high)) / 360, z}, c, {(p.x + (i & 1 ? p.w : 0.f)) / head.width, (p.y + (i & 2 ? p.h : 0.f)) / head.height}});
    }
    void bent(const f32 (&p)[4][2], const Colour (&c)[4]) { // Any four corners, of light alone
        run(false, false);
        const f32 u = (places[White].x + 2.f) / head.width, v = (places[White].y + 2.f) / head.height;
        square(p, {{u, v}, {u, v}, {u, v}, {u, v}}, c);
    }
    void flowing(Sprite s, f32 x, f32 y, f32 w, f32 h, f32 along, Colour c) { // A strip that goes round and round. along: from 0 to 1
        const Place &p = places[s];
        for (f32 done = 0, from = (along - floorf(along)) * p.w; done < w; from = 0) { const f32 n = fminf(p.w - from, w - done); if (n > .01f) part(x + done, y, n, h, p.x + from, p.y, n, p.h, c, c); done += fmaxf(n, .01f); }
    }
    void part(f32 x, f32 y, f32 w, f32 h, f32 u, f32 v, f32 uw, f32 vh, Colour upper, Colour lower, f32 lean = 0, f32 leanDown = 0) { // u to vh in points of the picture
        run(false, deepness != 0);
        const f32 s = 1.f / head.width, t = 1.f / head.height;
        square({{x + lean, y}, {x + w + lean, y}, {x + leanDown, y + h}, {x + w + leanDown, y + h}}, {{u * s, v * t}, {(u + uw) * s, v * t}, {u * s, (v + vh) * t}, {(u + uw) * s, (v + vh) * t}}, {upper, upper, lower, lower});
    }
    void fill(f32 x, f32 y, f32 w, f32 h, Colour upper, Colour lower) { part(x, y, w, h, places[White].x + 1, places[White].y + 1, 2, 2, upper, lower); }
    void fill(f32 x, f32 y, f32 w, f32 h, Colour c) { fill(x, y, w, h, c, c); }
    void across(f32 x, f32 y, f32 w, f32 h, Colour left, Colour right) { // From one colour to another
        run(false, deepness != 0);
        const f32 u = (places[White].x + 2.f) / head.width, v = (places[White].y + 2.f) / head.height;
        square({{x, y}, {x + w, y}, {x, y + h}, {x + w, y + h}}, {{u, v}, {u, v}, {u, v}, {u, v}}, {left, right, left, right});
    }
    void put(Sprite s, f32 x, f32 y, Colour c = ~0u) { const Place &p = places[s]; part(x, y, p.w, p.h, p.x, p.y, p.w, p.h, c, c); }
    void put(Sprite s, f32 x, f32 y, f32 w, f32 h, Colour c = ~0u) { const Place &p = places[s]; part(x, y, w, h, p.x, p.y, p.w, p.h, c, c); }
    void middle(Sprite s, f32 x, f32 y, Colour c = ~0u) { const Place &p = places[s]; put(s, floorf(x - p.w * .5f + .5f), floorf(y - p.h * .5f + .5f), c); }
    // Its corners as they are, and what lies between them as long as need be. l, t, r, b: how wide the rims are.
    void framed(Sprite s, f32 x, f32 y, f32 w, f32 h, f32 l, f32 t, f32 r, f32 b, Colour c = ~0u) {
        const Place &p = places[s];
        const f32 px[4] = {0, l, w - r, w}, py[4] = {0, t, h - b, h}, qx[4] = {0, l, p.w - r, f32(p.w)}, qy[4] = {0, t, p.h - b, f32(p.h)};
        for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) if (px[i + 1] > px[i] && py[j + 1] > py[j])
            part(x + px[i], y + py[j], px[i + 1] - px[i], py[j + 1] - py[j], p.x + qx[i], p.y + qy[j], qx[i + 1] - qx[i], qy[j + 1] - qy[j], c, c);
    }
    void tiled(Sprite s, f32 x, f32 y, f32 w, f32 h, Colour c = ~0u) {
        const Place &p = places[s];
        for (f32 b = 0; b < h; b += p.h) for (f32 a = 0; a < w; a += p.w) { const f32 pw = fminf(p.w, w - a), ph = fminf(p.h, h - b); part(x + a, y + b, pw, ph, p.x, p.y, pw, ph, c, c); }
    }

    const Letter &letter(Size s, char c) const { const u32 n = u8(c); return fonts[s].letters[n < First ? 0 : n - First]; }
    f32 wide(Size s, const char *t, f32 gap = 0) const { f32 w = 0; for (; *t; t++) w += (letter(s, *t).step + gap) * grown; return w; }
    // y is the line the letters stand on. lean: how slanted they are, .2 being that of the game. Gives back where it ends.
    f32 text(Size s, f32 x, f32 y, const char *t, Colour c, f32 lean = 0, f32 gap = 0) {
        const f32 base = floorf(fonts[s].base + .5f);
        const bool sharp = grown == 1; // On whole points then
        if (sharp) y = floorf(y + .5f);
        for (; *t; t++) {
            const Letter &l = letter(s, *t);
            if (l.w > 1) {
                const f32 up = (base - l.top) * grown, h = l.h * grown, left = sharp ? floorf(x + .5f) + floorf(l.left + .5f) : x + l.left * grown;
                part(left, y - up, l.w * grown, h, l.x, l.y, l.w, l.h, c, c, lean * up, lean * (up - h));
            }
            x += (l.step + gap) * grown;
        }
        return x;
    }
    void right(Size s, f32 x, f32 y, const char *t, Colour c, f32 lean = 0, f32 gap = 0) { text(s, x - wide(s, t, gap), y, t, c, lean, gap); }
    void centred(Size s, f32 x, f32 y, const char *t, Colour c, f32 lean = 0, f32 gap = 0) { text(s, x - wide(s, t, gap) * .5f, y, t, c, lean, gap); }
    std::vector<std::string> lines(Size s, const std::string &t, f32 w, f32 later = 0) const { // later: by how much less room there is from the second line on
        std::vector<std::string> out;
        std::string line;
        for (size_t i = 0; i <= t.size();) {
            const size_t e = std::min(t.find(' ', i), std::min(t.find('\n', i), t.size()));
            const std::string more = line.empty() ? t.substr(i, e - i) : line + " " + t.substr(i, e - i);
            if (!line.empty() && wide(s, more.c_str()) > w - (out.empty() ? 0 : later)) out.push_back(line), line = t.substr(i, e - i);
            else line = more;
            if (e >= t.size()) break;
            if (t[e] == '\n') out.push_back(line), line.clear();
            i = e + 1;
        }
        out.push_back(line);
        return out;
    }

    // Round, all of one colour. Its rim, which is `soft` wide, fades out.
    void disc(f32 x, f32 y, f32 r, f32 soft, Colour c) { round(x, y, r, soft, c, false, 0, 0, 0); }
    // The map around a place of the world, north up. scale: metres of a point on the screen
    void round(f32 x, f32 y, f32 r, f32 soft, Colour c, bool map, f32 wx, f32 wz, f32 scale) {
        enum { Parts = 40 };
        struct CirclePoints {
            f32 x[Parts + 1], y[Parts + 1];
            CirclePoints() {
                for (int i = 0; i <= Parts; i++) {
                    const f32 a = i * 6.2831853f / Parts;
                    x[i] = sinf(a), y[i] = -cosf(a);
                }
            }
        };
        static const CirclePoints circle;
        const f32 in = r - soft, k = map ? scale / (chart.metres * chart.side) : 0, u = map ? (wx - chart.x) / (chart.metres * chart.side) : (places[White].x + 2.f) / head.width, v = map ? (wz - chart.z) / (chart.metres * chart.side) : (places[White].y + 2.f) / head.height;
        run(map, false);
        for (int i = 0; i < Parts; i++) {
            f32 p[4][2], q[4][2];
            for (int j = 0; j < 4; j++) {
                const int n = i + (j & 1);
                const f32 d = j & 2 ? r : in, dx = circle.x[n] * d, dy = circle.y[n] * d;
                p[j][0] = x + dx, p[j][1] = y + dy, q[j][0] = u + dx * k, q[j][1] = v + dy * k;
            }
            square({{x, y}, {p[0][0], p[0][1]}, {p[1][0], p[1][1]}, {p[1][0], p[1][1]}}, {{u, v}, {q[0][0], q[0][1]}, {q[1][0], q[1][1]}, {q[1][0], q[1][1]}}, {c, c, c, c});
            square(p, q, {c, c, faded(c, 0), faded(c, 0)});
        }
    }
    void whole(f32 x, f32 y, f32 w, f32 h, f32 u, f32 v, f32 uw, f32 vh, Colour c) { // A part of the map, in shares of it
        run(true, false);
        square({{x, y}, {x + w, y}, {x, y + h}, {x + w, y + h}}, {{u, v}, {u + uw, v}, {u, v + vh}, {u + uw, v + vh}}, {c, c, c, c});
    }
    // A picture turned round its middle, 0 being as it is and then as a clock goes.
    void turned(Sprite s, f32 x, f32 y, f32 angle, f32 size = 1, Colour c = ~0u, f32 thin = 1, bool add = false) { // thin: how much is left of its width
        const Place &q = places[s];
        const f32 a = cosf(angle), b = sinf(angle), w = q.w * .5f * size * thin, h = q.h * .5f * size, u = f32(q.x) / head.width, v = f32(q.y) / head.height, uw = f32(q.w) / head.width, vh = f32(q.h) / head.height;
        f32 p[4][2];
        for (int j = 0; j < 4; j++) { const f32 dx = j & 1 ? w : -w, dy = j & 2 ? h : -h; p[j][0] = x + dx * a - dy * b, p[j][1] = y + dx * b + dy * a; }
        run(false, false, add);
        square(p, {{u, v}, {u + uw, v}, {u, v + vh}, {u + uw, v + vh}}, {c, c, c, c});
    }
    // What one sees from there, a light that fades out.
    void view(f32 x, f32 y, f32 angle, f32 half, f32 r, Colour c) {
        enum { Parts = 6 };
        const f32 u = (places[White].x + 2.f) / head.width, v = (places[White].y + 2.f) / head.height;
        run(false, false);
        for (int i = 0; i < Parts; i++) {
            const f32 a = angle - half + 2 * half * i / Parts, b = a + 2 * half / Parts, p[2][2] = {{x + sinf(a) * r, y - cosf(a) * r}, {x + sinf(b) * r, y - cosf(b) * r}};
            square({{x, y}, {p[0][0], p[0][1]}, {p[1][0], p[1][1]}, {p[1][0], p[1][1]}}, {{u, v}, {u, v}, {u, v}, {u, v}}, {c, faded(c, 0), faded(c, 0), faded(c, 0)});
        }
    }

    // Sends it all to the RSX. Gives back where the corners are. The buffers go round, so none is changed that is still being read.
    u32 send() {
        turn = (turn + 1) % Turns;
        most = std::max(most, squares());
        toLocal(local[turn], corners.data(), corners.size() * sizeof(Corner));
        return at[turn];
    }
};
