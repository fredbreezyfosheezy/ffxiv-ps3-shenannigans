// Works out what can be seen from where one can walk, so that the PS3 need not draw what stands behind a wall:
//
//   c++ -std=c++11 -O3 -pthread -o seen seen.cpp
//   seen IN.zone IN.ground OUT.seen [SIZE [SAMPLES]]
//   seen IN.zone IN.ground OUT.seen check EYES      looks from other places than before and says what is missing in OUT
//
// The ground is cut into squares of SIZE metres (6), and the air over it into three layers, as high as the eye goes behind a
// character. In each of the lowest rooms SAMPLES eyes (24) look around, in the higher ones fewer, and near a seam for the neighbour, too.
// What none of them sees is left out later. IN.zone is a pack of far.cpp with its simpler models, which stand here as well
// where the viewer would show them.
//
// OUT, big-endian: 'XZV1', places, squares in x and in z, size of one (f32), x and z of the first one, layers, their upper ends
// over the ground (f32 x3), size of the file. Then for every square and layer where its list begins (u32), 0 for a room nobody can
// be in, then the lists: a length in bytes (u16), and a bit for every place in turn, the first in the lowest bit, packed as runs:
// 0 and n stand for n + 1 empty bytes, any other byte for itself.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <atomic>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

typedef std::vector<uint8_t> Bytes;
static uint32_t u32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static uint16_t u16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static float f32(const uint8_t *p) { uint32_t v = u32(p); float f; memcpy(&f, &v, 4); return f; }
static void add32(Bytes &o, uint32_t v) { for (int i = 24; i >= 0; i -= 8) o.push_back(v >> i); }
static void addf(Bytes &o, float f) { uint32_t v; memcpy(&v, &f, 4); add32(o, v); }
static Bytes load(const char *path) {
    Bytes d;
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); exit(1); }
    fseek(f, 0, SEEK_END), d.resize(ftell(f)), rewind(f);
    if (fread(d.data(), d.size(), 1, f) != 1) exit(1);
    fclose(f);
    return d;
}
struct V3 { float x, y, z; };
static V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

enum { Blend = 1, Test = 2, TwoSided = 4 };
struct Mesh { uint32_t first, count; int flags; };                 // Of the corners in indices
struct Level { std::vector<V3> corners; std::vector<uint32_t> index; std::vector<Mesh> meshes; float off; }; // In the world
struct Place { float ball[4], rise; bool plant; std::vector<Level> levels; };
static std::vector<Place> places;
enum { N = 320, T = 8, Tiles = N / T };                             // Points of a side of the six pictures around an eye, and of a tile
static const float Points = 1.7320508f * 360;                       // As the viewer has them for a thing one metre large and one away

struct Eye { // What one eye sees.
    std::vector<float> deep;                                        // 1 over the distance along the axis, larger is nearer
    float tile[Tiles * Tiles];                                      // The furthest point of each
    V3 at, ax[3];
    std::vector<uint8_t> &out;
    float coarse = 3;                                               // A point here is as large as four of the viewer's, so the models may be simpler
    long points = 0; bool count = false;                            // For the check: how many points of a place are to be seen
    explicit Eye(std::vector<uint8_t> &o) : deep(N * N), out(o) {}

    struct C { float x, y, w; };
    // One triangle: writes, or says whether any point of it can be seen.
    bool fill(C a, C b, C c, bool write) {
        const float x0 = std::min(a.x, std::min(b.x, c.x)), x1 = std::max(a.x, std::max(b.x, c.x)), y0 = std::min(a.y, std::min(b.y, c.y)), y1 = std::max(a.y, std::max(b.y, c.y));
        int ix0 = std::max(0, (int)ceilf(x0 - .5f)), ix1 = std::min(N - 1, (int)floorf(x1 - .5f)), iy0 = std::max(0, (int)ceilf(y0 - .5f)), iy1 = std::min(N - 1, (int)floorf(y1 - .5f));
        const float area = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
        if (!write && (ix0 > ix1 || iy0 > iy1 || fabsf(area) < 1)) { // Too thin for a point of its own, but there.
            const int x = (int)((a.x + b.x + c.x) / 3), y = (int)((a.y + b.y + c.y) / 3);
            return !count && x >= 0 && y >= 0 && x < N && y < N && std::max(a.w, std::max(b.w, c.w)) * 1.01f >= deep[y * N + x];
        }
        if (ix0 > ix1 || iy0 > iy1 || area == 0) return false;
        const float s = 1 / area, wx = ((b.w - a.w) * (c.y - a.y) - (c.w - a.w) * (b.y - a.y)) * s, wy = ((c.w - a.w) * (b.x - a.x) - (b.w - a.w) * (c.x - a.x)) * s;
        const float ex[3] = {-(b.y - a.y) * s, -(c.y - b.y) * s, -(a.y - c.y) * s}, ey[3] = {(b.x - a.x) * s, (c.x - b.x) * s, (a.x - c.x) * s};
        const C from[3] = {a, b, c};
        for (int y = iy0; y <= iy1; y++) {
            const float py = y + .5f;
            float lo = (float)ix0, hi = (float)ix1;
            bool none = false;
            for (int k = 0; k < 3; k++) { // Where the row lies inside of each edge.
                const float v = (py - from[k].y) * ey[k] + (.5f - from[k].x) * ex[k];
                if (ex[k] > 0) lo = std::max(lo, ceilf(-v / ex[k]));
                else if (ex[k] < 0) hi = std::min(hi, floorf(-v / ex[k]));
                else if (v < 0) none = true;
            }
            if (none || lo > hi) continue;
            float w = a.w + (lo + .5f - a.x) * wx + (py - a.y) * wy, *d = &deep[y * N];
            if (write) for (int x = (int)lo; x <= (int)hi; x++, w += wx) d[x] = std::max(d[x], w);
            else for (int x = (int)lo; x <= (int)hi; x++, w += wx) if (w * 1.01f >= d[x]) { if (!count) return true; points += w * 1.001f >= d[x]; }
        }
        return false;
    }
    // All of a level on one side. write: what is solid, and otherwise whether anything of it can be seen.
    bool show(const Level &l, bool write, std::vector<V3> &seen) {
        seen.resize(l.corners.size());
        for (size_t i = 0; i < seen.size(); i++) { const V3 d = l.corners[i] - at; seen[i] = {dot(d, ax[0]), dot(d, ax[1]), dot(d, ax[2])}; }
        const float Close = .1f;
        for (const Mesh &m : l.meshes) {
            if (write && m.flags & (Blend | Test)) continue;
            for (uint32_t i = m.first; i < m.first + m.count; i += 3) {
                const V3 &a = seen[l.index[i]], &b = seen[l.index[i + 1]], &c = seen[l.index[i + 2]];
                if (a.z < Close && b.z < Close && c.z < Close) continue;
                if ((a.x > a.z && b.x > b.z && c.x > c.z) || (a.x < -a.z && b.x < -b.z && c.x < -c.z) || (a.y > a.z && b.y > b.z && c.y > c.z) || (a.y < -a.z && b.y < -b.z && c.y < -c.z)) continue;
                if (!(m.flags & TwoSided)) { // Which way it faces, with the eye at 0. ax are right, up and forward, which is a left-handed three.
                    const V3 e = b - a, f = c - a, n = {e.y * f.z - e.z * f.y, e.z * f.x - e.x * f.z, e.x * f.y - e.y * f.x};
                    if (dot(n, a) < 0) continue;
                }
                V3 p[4];
                int n = 0;
                const V3 *t[3] = {&a, &b, &c};
                for (int j = 0; j < 3; j++) {
                    const V3 &u = *t[j], &v = *t[(j + 1) % 3];
                    if (u.z >= Close) p[n++] = u;
                    if ((u.z >= Close) != (v.z >= Close)) { const float k = (Close - u.z) / (v.z - u.z); p[n++] = {u.x + (v.x - u.x) * k, u.y + (v.y - u.y) * k, Close}; }
                }
                C q[4];
                for (int j = 0; j < n; j++) { const float w = 1 / p[j].z; q[j] = {(p[j].x * w + 1) * (N / 2), (p[j].y * w + 1) * (N / 2), w}; }
                for (int j = 2; j < n; j++) if (fill(q[0], q[j - 1], q[j], write)) return true;
            }
        }
        return false;
    }
    void tiles() {
        for (int y = 0; y < Tiles; y++) for (int x = 0; x < Tiles; x++) {
            float far = 1e9f;
            for (int j = 0; j < T; j++) for (int i = 0; i < T; i++) far = std::min(far, deep[(y * T + j) * N + x * T + i]);
            tile[y * Tiles + x] = far;
        }
    }
    // Whether a ball stands behind what is there already.
    bool behind(V3 d, float r) const {
        const float near = d.z - r;
        if (near < .2f) return false;
        const float w = 1 / near, a = std::min(std::min((d.x - r) * w, (d.x - r) / (d.z + r)), 1.f), b = std::max(std::max((d.x + r) * w, (d.x + r) / (d.z + r)), -1.f), c = std::min(std::min((d.y - r) * w, (d.y - r) / (d.z + r)), 1.f), e = std::max(std::max((d.y + r) * w, (d.y + r) / (d.z + r)), -1.f);
        const int x0 = std::max(0, (int)((a + 1) * (Tiles / 2))), x1 = std::min(Tiles - 1, (int)((b + 1) * (Tiles / 2))), y0 = std::max(0, (int)((c + 1) * (Tiles / 2))), y1 = std::min(Tiles - 1, (int)((e + 1) * (Tiles / 2)));
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (tile[y * Tiles + x] < w) return false;
        return true;
    }
    std::vector<long> *all_points = nullptr;
    size_t look(V3 eye) { // Adds to `out` what is not there yet. How many would be shown without this.
        at = eye;
        struct Item { uint32_t place, level; float away; };
        std::vector<Item> all;
        std::vector<V3> scratch;
        for (uint32_t i = 0; i < places.size(); i++) {
            const Place &p = places[i];
            const V3 d = V3{p.ball[0], p.ball[1], p.ball[2]} - eye;
            const float away = sqrtf(dot(d, d)), size = p.ball[3] * Points, near = away - p.ball[3];
            if (near > 1600 || size < 1.5f * away || (p.plant && size * p.rise < .6f * away)) continue;
            uint32_t level = 0;
            while (level + 1 < p.levels.size() && p.levels[level + 1].off * size < near * coarse) level++;
            all.push_back({i, level, near});
        }
        std::sort(all.begin(), all.end(), [](const Item &a, const Item &b) { return a.away < b.away; });
        static const V3 sides[6][3] = {{{-1, 0, 0}, {0, 1, 0}, {0, 0, 1}}, {{1, 0, 0}, {0, 1, 0}, {0, 0, -1}}, {{0, 0, 1}, {0, 1, 0}, {1, 0, 0}}, {{0, 0, -1}, {0, 1, 0}, {-1, 0, 0}}, {{1, 0, 0}, {0, 0, 1}, {0, 1, 0}}, {{1, 0, 0}, {0, 0, -1}, {0, -1, 0}}};
        for (const auto &side : sides) {
            for (int k = 0; k < 3; k++) ax[k] = side[k];
            std::fill(deep.begin(), deep.end(), 0.f), std::fill(tile, tile + Tiles * Tiles, 0.f);
            std::vector<std::pair<const Item *, V3>> here;
            for (const Item &i : all) {
                const Place &p = places[i.place];
                const V3 d = V3{p.ball[0], p.ball[1], p.ball[2]} - at, s = {dot(d, ax[0]), dot(d, ax[1]), dot(d, ax[2])};
                const float r = p.ball[3], wide = std::max(0.f, s.z) + r * 1.4142136f;
                if (s.z > -r && fabsf(s.x) <= wide && fabsf(s.y) <= wide) here.push_back({&i, s});
            }
            size_t drawn = 0;
            for (const auto &h : here) {
                const float r = places[h.first->place].ball[3];
                if (r * (N / 2) < 2 * h.first->away || behind(h.second, r)) continue; // What is small hides nothing.
                show(places[h.first->place].levels[h.first->level], true, scratch);
                if (++drawn % 48 == 0) tiles();
            }
            tiles();
            for (const auto &h : here) {
                uint8_t &o = out[h.first->place];
                if (all_points) {
                    points = 0, count = true;
                    show(places[h.first->place].levels[h.first->level], false, scratch);
                    (*all_points)[h.first->place] += points;
                    continue;
                }
                if (o || behind(h.second, places[h.first->place].ball[3])) continue;
                if (show(places[h.first->place].levels[h.first->level], false, scratch)) o = 1;
            }
        }
        return all.size();
    }
};

struct Random { uint32_t s; float operator()() { s ^= s << 13, s ^= s >> 17, s ^= s << 5; return (s >> 8) / 16777216.f; } };

int main(int argc, char **argv) {
    if (argc < 4) return fprintf(stderr, "seen IN.zone IN.ground OUT.seen [SIZE [SAMPLES]]\n"), 2;
    const Bytes d = load(argv[1]), g = load(argv[2]);
    if (memcmp(d.data(), "XZN3", 4) || memcmp(g.data(), "XZG1", 4)) return fprintf(stderr, "not a pack of far.cpp, or not a ground\n"), 1;
    const float size = argc > 4 && atof(argv[4]) > 0 ? atof(argv[4]) : 6;
    const int samples = argc > 5 ? atoi(argv[5]) : 24;
    uint32_t a[8], n[5];
    for (int i = 0; i < 5; i++) n[i] = u32(&d[4 + 4 * i]);
    for (int i = 0; i < 8; i++) a[i] = u32(&d[24 + 4 * i]);
    places.resize(n[4]);
    size_t triangles = 0;
    for (uint32_t i = 0; i < n[4]; i++) {
        Place &p = places[i];
        const uint8_t *at = &d[a[4] + 68 * i], *model = &d[a[3] + 40 * u32(at)];
        float m[12], middle[3], half[3];
        for (int k = 0; k < 4; k++) p.ball[k] = f32(at + 4 + 4 * k);
        for (int k = 0; k < 12; k++) m[k] = f32(at + 20 + 4 * k);
        for (int k = 0; k < 3; k++) middle[k] = f32(model + 8 + 4 * k), half[k] = f32(model + 20 + 4 * k);
        const uint32_t first = u32(model), count = u32(model + 4), far = u32(model + 32), levels = u32(model + 36);
        const float big = sqrtf(half[0] * half[0] + half[1] * half[1] + half[2] * half[2]);
        p.rise = big > 0 ? half[1] / big : 1, p.plant = count > 0;
        for (uint32_t l = 0; l <= levels; l++) {
            p.levels.push_back({});
            Level &v = p.levels.back();
            const uint32_t from = l ? far + (l - 1) * count : first;
            v.off = l ? f32(&d[a[2] + 24 * from + 20]) : 0;
            for (uint32_t k = from; k < from + count; k++) {
                const uint8_t *mesh = &d[a[2] + 24 * k];
                const int flags = u16(&d[a[1] + 32 * u32(mesh)]);
                const uint32_t corners = u32(mesh + 4), indices = u32(mesh + 16), base = v.corners.size();
                if (!(flags & Test)) p.plant = false;
                v.meshes.push_back({(uint32_t)v.index.size(), indices, flags});
                for (uint32_t c = 0; c < corners; c++) {
                    const uint8_t *q = &d[a[5] + u32(mesh + 8) + 28 * c];
                    float o[3];
                    for (int x = 0; x < 3; x++) o[x] = middle[x] + half[x] * (int16_t)u16(q + 2 * x) / 32767.f;
                    v.corners.push_back({m[0] * o[0] + m[1] * o[1] + m[2] * o[2] + m[3], m[4] * o[0] + m[5] * o[1] + m[6] * o[2] + m[7], m[8] * o[0] + m[9] * o[1] + m[10] * o[2] + m[11]});
                }
                for (uint32_t c = 0; c < indices; c++) v.index.push_back(base + u16(&d[a[6] + u32(mesh + 12) + 2 * c]));
                triangles += l ? 0 : indices / 3;
            }
        }
    }
    const int wide = u16(&g[4]), depth = u16(&g[6]);
    const float cell = f32(&g[8]), x0 = f32(&g[12]), z0 = f32(&g[16]), lowest = f32(&g[20]), unit = f32(&g[24]);
    static const float tops[3] = {2.3f, 5, 11}, floors[3] = {.2f, 2.3f, 5};
    const int Layers = 3, sx = (int)ceilf(wide * cell / size), sz = (int)ceilf(depth * cell / size);
    std::vector<std::vector<uint32_t>> ground(sx * sz); // The cells of every square one can stand in.
    size_t squares = 0;
    for (int z = 0; z < depth; z++) for (int x = 0; x < wide; x++) if (u16(&g[64 + 2 * (z * (size_t)wide + x)]) != 65535) ground[(int)((z + .5f) * cell / size) * sx + (int)((x + .5f) * cell / size)].push_back(z * (uint32_t)wide + x);
    for (auto &v : ground) squares += !v.empty();
    printf("%zu places, %zu thousand triangles, %d x %d squares, %zu of them to walk in\n", places.size(), triangles / 1000, sx, sz, squares);
    if (argc > 5 && !strcmp(argv[4], "check")) {
        const Bytes v = load(argv[3]);
        const float side = f32(&v[16]);
        const int vx = u32(&v[8]), eyes = atoi(argv[5]);
        std::vector<uint32_t> cells;
        for (int i = 0; i < wide * depth; i++) if (u16(&g[64 + 2 * (size_t)i]) != 65535) cells.push_back(i);
        Random r = {4711};
        std::vector<uint8_t> out(places.size());
        std::vector<long> points(places.size());
        Eye eye(out);
        eye.all_points = &points, eye.coarse = 1;
        std::vector<long> worst;
        long missing = 0;
        for (int e = 0; e < eyes; e++) {
            const uint32_t c = cells[(size_t)(r() * cells.size())];
            const float gx = (c % wide + r()) * cell, gz = (c / wide + r()) * cell, high = r() < .7f ? 1 + 1.6f * r() : .3f + 10 * r();
            const int l = high < tops[0] ? 0 : high < tops[1] ? 1 : 2;
            const uint32_t at = u32(&v[64 + 4 * (((int)(gz / side) * vx + (int)(gx / side)) * 3 + l)]);
            std::vector<uint8_t> list(places.size() + 2048);
            size_t place = 0;
            for (size_t i = at + 2, end = i + u16(&v[at]); i < end; i++) {
                if (!v[i]) { place += 8 * (v[++i] + 1); continue; }
                for (int k = 0; k < 8; k++) list[place++] = v[i] >> k & 1;
            }
            std::fill(points.begin(), points.end(), 0);
            eye.look({x0 + gx, lowest + u16(&g[64 + 2 * (size_t)c]) * unit + high, z0 + gz});
            long most = 0;
            for (size_t i = 0; i < places.size(); i++) if (!list[i] && points[i]) most = std::max(most, points[i]), missing++;
            worst.push_back(most);
            if (most > 60 && getenv("SEEN_TELL")) for (size_t i = 0; i < places.size(); i++) if (!list[i] && points[i] == most) printf("  %.2f %.2f %.2f, %.2f over the ground: place %zu, a ball of %.1f m at %.1f %.1f %.1f, %ld points\n", x0 + gx, lowest + u16(&g[64 + 2 * (size_t)c]) * unit + high, z0 + gz, high, i, places[i].ball[3], places[i].ball[0], places[i].ball[1], places[i].ball[2], most);
        }
        std::sort(worst.begin(), worst.end());
        printf("%d eyes, %.2f places missing each. The largest missing one, in points of 1/160 of its distance: half of the eyes %ld at most, 90%% %ld, 99%% %ld, all %ld\n", eyes, missing / (double)eyes, worst[eyes / 2], worst[eyes * 9 / 10], worst[eyes * 99 / 100], worst.back());
        return 0;
    }
    const char *only = getenv("SEEN_ONLY"); // How much it is worth, tried in so many rooms
    // An eye near the seam of two rooms counts for both, so that nothing is missing in the first step into the next one.
    const float seam = size * .3f, rung = .6f;
    std::vector<std::vector<uint8_t>> rooms(sx * sz * Layers);
    for (int i = 0; i < sx * sz; i++) if (!ground[i].empty()) for (int l = 0; l < Layers; l++) rooms[i * Layers + l].assign(places.size(), 0);
    std::vector<int> work;
    for (size_t i = 0; i < rooms.size(); i++) if (!rooms[i].empty()) work.push_back(i);
    if (only) { Random r = {77}; std::vector<int> few; for (int i = 0; i < atoi(only); i++) few.push_back(work[(size_t)(r() * work.size())]); work = few; }
    // A long one in pieces: SEEN_PART=2/5 does the third fifth and keeps it in OUT.2, SEEN_PART=5/5 puts them together.
    int part = 0, parts = 1;
    if (const char *p = getenv("SEEN_PART")) sscanf(p, "%d/%d", &part, &parts);
    const std::vector<int> every = work;
    if (parts > 1) { work.clear(); for (size_t i = part; part < parts && i < every.size(); i += parts) work.push_back(every[i]); }
    std::atomic<size_t> next(0), shown(0), eyes(0);
    std::vector<std::mutex> adding(sx * sz);
    std::vector<std::thread> threads;
    for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); t++) threads.emplace_back([&]() {
        std::vector<uint8_t> out(places.size());
        Eye eye(out);
        for (size_t w; (w = next++) < work.size();) {
            const int square = work[w] / Layers, l = work[w] % Layers;
            Random r = {(uint32_t)work[w] * 2654435761u | 1};
            const std::vector<uint32_t> &in = ground[square];
            const int many = l == 0 ? samples : l == 1 ? samples / 2 : samples / 3; // The eye is seldom up there.
            for (int s = 0; s < many; s++) {
                // Spread evenly over the square, one height after the other, and there the next cell one can stand in.
                const float ax = (square % sx + fmodf(s * .7548777f + r() * .1f, 1)) * size, az = (square / sx + fmodf(s * .5698403f + r() * .1f, 1)) * size;
                uint32_t c = in[0];
                float best = 1e9f;
                for (uint32_t i : in) { const float dx = (i % wide + .5f) * cell - ax, dz = (i / wide + .5f) * cell - az, d = dx * dx + dz * dz; if (d < best) best = d, c = i; }
                const float gx = (c % wide + r()) * cell, gz = (c / wide + r()) * cell, high = floors[l] + (tops[l] - floors[l]) * fmodf(s * .6180340f + r() * .1f, 1);
                std::vector<int> mine; // The rooms this eye counts for
                for (int z = std::max(0, (int)((gz - seam) / size)); z <= std::min(sz - 1, (int)((gz + seam) / size)); z++)
                    for (int x = std::max(0, (int)((gx - seam) / size)); x <= std::min(sx - 1, (int)((gx + seam) / size)); x++)
                        for (int k = 0; k < Layers; k++) if (!rooms[(z * sx + x) * Layers + k].empty() && high >= floors[k] - rung && high <= tops[k] + rung) mine.push_back((z * sx + x) * Layers + k);
                std::fill(out.begin(), out.end(), 1); // What all of them know need not be looked for.
                for (int m : mine) { std::lock_guard<std::mutex> lock(adding[m / Layers]); for (size_t i = 0; i < out.size(); i++) out[i] &= rooms[m][i]; }
                shown += eye.look({x0 + gx, lowest + u16(&g[64 + 2 * (size_t)c]) * unit + high, z0 + gz}), eyes++;
                for (int m : mine) { std::lock_guard<std::mutex> lock(adding[m / Layers]); for (size_t i = 0; i < out.size(); i++) rooms[m][i] |= out[i]; }
            }
            if (w % 200 == 199) fprintf(stderr, "%zu of %zu\r", w + 1, work.size());
        }
    });
    for (auto &t : threads) t.join();
    if (parts > 1 && part < parts) {
        FILE *f = fopen((argv[3] + ("." + std::to_string(part))).c_str(), "wb");
        for (int i : every) if (!f || fwrite(rooms[i].data(), places.size(), 1, f) != 1) return perror(argv[3]), 1;
        return fclose(f);
    }
    for (int p = 0; parts > 1 && p < parts; p++) {
        const Bytes d = load((argv[3] + ("." + std::to_string(p))).c_str());
        if (d.size() != every.size() * places.size()) return fprintf(stderr, "a part of another size\n"), 1;
        for (size_t i = 0; i < every.size(); i++) for (size_t k = 0; k < places.size(); k++) rooms[every[i]][k] |= d[i * places.size() + k];
    }
    if (parts > 1) work = every, eyes = 1;
    size_t needed = 0;
    for (int w : work) for (uint8_t o : rooms[w]) needed += o;
    printf("in a room %.0f places large enough to show, %.0f of them can be seen\n", shown / (double)eyes, needed / (double)work.size());
    if (only) return 0;

    Bytes o;
    for (char c : {'X', 'Z', 'V', '1'}) o.push_back(c);
    add32(o, places.size()), add32(o, sx), add32(o, sz), addf(o, size), addf(o, x0), addf(o, z0), add32(o, Layers);
    for (float t : tops) addf(o, t);
    const size_t length = o.size();
    add32(o, 0), o.resize(64);
    const size_t begins = o.size();
    o.resize(begins + 4 * rooms.size());
    std::map<Bytes, uint32_t> known;
    for (size_t i = 0; i < rooms.size(); i++) {
        if (rooms[i].empty()) continue;
        Bytes bits((places.size() + 7) / 8), run;
        for (size_t k = 0; k < places.size(); k++) if (rooms[i][k]) bits[k / 8] |= 1 << k % 8;
        while (!bits.empty() && !bits.back()) bits.pop_back();
        for (size_t k = 0; k < bits.size();) {
            if (bits[k]) { run.push_back(bits[k++]); continue; }
            size_t n = 1;
            while (n < 256 && !bits[k + n]) n++; // The last one is never empty.
            run.push_back(0), run.push_back(n - 1), k += n;
        }
        auto had = known.find(run);
        if (had == known.end()) {
            had = known.insert({run, (uint32_t)o.size()}).first;
            o.push_back(run.size() >> 8), o.push_back(run.size()), o.insert(o.end(), run.begin(), run.end());
        }
        for (int k = 0; k < 4; k++) o[begins + 4 * i + k] = had->second >> (24 - 8 * k);
    }
    for (int k = 0; k < 4; k++) o[length + k] = o.size() >> (24 - 8 * k);
    FILE *f = fopen(argv[3], "wb");
    if (!f || fwrite(o.data(), o.size(), 1, f) != 1 || fclose(f)) return perror(argv[3]), 1;
    printf("%s: %zu lists for %zu rooms, %.2f MB\n", argv[3], known.size(), work.size(), o.size() / 1048576.);
    return 0;
}
