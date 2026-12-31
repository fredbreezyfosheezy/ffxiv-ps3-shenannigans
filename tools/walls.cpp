// Works out where one can walk and what one bumps into, from the game's own collision files:
//
//   c++ -std=c++11 -O2 -o walls walls.cpp meshoptimizer/*.cpp
//   walls IN.tri IN.zone OUT.ground OUT.walls [CELL [PLACES]]
//
// IN.tri are all of the map's triangles as they stand in the world, written by maps.py: 9 floats and a byte that says what each is
// made of, little-endian. Of IN.zone, a pack of pack.py, only the first place to stand is used, or the first PLACES of them. From there it spreads out
// over floors that face up, over steps of less than half a metre, and stops at walls. For a town in which streets lead over streets it says
// which places cannot be walked to from the first.
//
// OUT.ground, big-endian, is for the people of the town, one height a cell: 'XZG1', cells in x and in z (u16 each), size of a cell, x and
// z of the first one, lowest height, height of a step, where to stand (x, y, z, degrees), 20 bytes spare; then for every cell its
// height in steps (u16), or 65535.
// OUT.walls, big-endian, is for him: the triangles themselves around wherever one can get to, over and under each other as they are, a
// little simpler (2.5 cm). 'XZW1', corners, triangles, squares in x and in z, entries (u32 each), size of a square, x and z of the
// first one (f32), 28 bytes spare; then the corners (3 f32), the triangles (3 u32, the highest bit of the last one says that nobody
// sees it, so the eye goes through), where the list of each square begins (u32, one more than there are squares), and the lists (u32).
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <queue>
#include <unordered_map>
#include <vector>
#include "meshoptimizer/meshoptimizer.h"

typedef std::vector<uint8_t> Bytes;
static uint32_t u32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static float f32(const uint8_t *p) { uint32_t v = u32(p); float f; memcpy(&f, &v, 4); return f; }
static void put32(uint8_t *p, uint32_t v) { p[0] = v >> 24, p[1] = v >> 16, p[2] = v >> 8, p[3] = v; }
static void putf(uint8_t *p, float f) { uint32_t v; memcpy(&v, &f, 4); put32(p, v); }
static void add32(Bytes &o, uint32_t v) { o.resize(o.size() + 4), put32(&o[o.size() - 4], v); }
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
static void save(const char *path, const Bytes &d) {
    FILE *f = fopen(path, "wb");
    if (!f || fwrite(d.data(), d.size(), 1, f) != 1 || fclose(f)) { perror(path); exit(1); }
}

struct Triangle { float c[3][3], up; bool curtain; }; // curtain: upright, and nobody sees it. It only keeps people from the edge of something.
struct Piece { int cell; float low, high; bool floor; };
static bool before(const Piece &a, const Piece &b) { return a.cell != b.cell ? a.cell < b.cell : a.low < b.low; }

int main(int argc, char **argv) {
    if (argc < 5) return fprintf(stderr, "walls IN.tri IN.zone OUT.ground OUT.walls [CELL]\n"), 2;
    const Bytes raw = load(argv[1]), zone = load(argv[2]);
    if (memcmp(zone.data(), "XZN1", 4) && memcmp(zone.data(), "XZN3", 4)) return fprintf(stderr, "not a pack\n"), 1;
    const int N = 2048;
    const float cell = argc > 5 ? atof(argv[5]) : .5f, Step = .5f, Knee = .55f, Head = 1.6f, Steep = .62f;
    if (!u32(&zone[124])) return fprintf(stderr, "no place to stand\n"), 1;
    const float spot[4] = {f32(&zone[128]), f32(&zone[132]), f32(&zone[136]), f32(&zone[140])};
    const int places = std::max(1, std::min(argc > 6 ? atoi(argv[6]) : 1, (int)u32(&zone[124])));
    float from_[2] = {spot[0], spot[2]}, to_[2] = {spot[0], spot[2]}; // The middle of all places is the middle of what is looked at.
    for (int i = 1; i < places; i++) for (int k = 0; k < 2; k++) { const float v = f32(&zone[128 + 16 * i + 8 * k]); from_[k] = std::min(from_[k], v), to_[k] = std::max(to_[k], v); }
    const float x0 = (from_[0] + to_[0]) / 2 - N / 2 * cell, z0 = (from_[1] + to_[1]) / 2 - N / 2 * cell;

    std::vector<Triangle> all(raw.size() / 37);
    for (size_t i = 0; i < all.size(); i++) {
        Triangle &t = all[i];
        memcpy(t.c, &raw[37 * i], 36);
        float u[3], w[3];
        for (int k = 0; k < 3; k++) u[k] = t.c[1][k] - t.c[0][k], w[k] = t.c[2][k] - t.c[0][k];
        const float nx = u[1] * w[2] - u[2] * w[1], ny = u[2] * w[0] - u[0] * w[2], nz = u[0] * w[1] - u[1] * w[0];
        t.up = fabsf(ny) / std::max(1e-9f, sqrtf(nx * nx + ny * ny + nz * nz));
        t.curtain = (raw[37 * i + 36] == 1 || raw[37 * i + 36] == 5) && t.up < .05f;
    }
    std::vector<Piece> pieces;
    for (const Triangle &t : all) {
        const float (*c)[3] = t.c;
        const bool floor = t.up > Steep;
        // Every cell that the triangle reaches: cut to the cell's square and see how high it stands there.
        int cx0 = (int)floorf((std::min(std::min(c[0][0], c[1][0]), c[2][0]) - x0) / cell), cx1 = (int)floorf((std::max(std::max(c[0][0], c[1][0]), c[2][0]) - x0) / cell);
        int cz0 = (int)floorf((std::min(std::min(c[0][2], c[1][2]), c[2][2]) - z0) / cell), cz1 = (int)floorf((std::max(std::max(c[0][2], c[1][2]), c[2][2]) - z0) / cell);
        cx0 = std::max(cx0, 0), cz0 = std::max(cz0, 0), cx1 = std::min(cx1, N - 1), cz1 = std::min(cz1, N - 1);
        const float u[3] = {c[1][0] - c[0][0], c[1][1] - c[0][1], c[1][2] - c[0][2]}, w[3] = {c[2][0] - c[0][0], c[2][1] - c[0][1], c[2][2] - c[0][2]};
        const float nx = u[1] * w[2] - u[2] * w[1], ny = u[2] * w[0] - u[0] * w[2], nz = u[0] * w[1] - u[1] * w[0];
        for (int z = cz0; z <= cz1; z++) for (int x = cx0; x <= cx1; x++) {
            float g[10][3], h[10][3];
            int many = 3;
            memcpy(g, c, 36);
            const float edge[4] = {x0 + x * cell, x0 + (x + 1) * cell, z0 + z * cell, z0 + (z + 1) * cell};
            for (int e = 0; e < 4 && many; e++) {
                const int k = e < 2 ? 0 : 2;
                const float s = e & 1 ? -1 : 1;
                int left = 0;
                for (int j = 0; j < many; j++) {
                    const float *p = g[j], *q = g[(j + 1) % many], dp = s * (p[k] - edge[e]), dq = s * (q[k] - edge[e]);
                    if (dp >= 0) memcpy(h[left++], p, 12);
                    if ((dp >= 0) != (dq >= 0)) { for (int b = 0; b < 3; b++) h[left][b] = p[b] + (q[b] - p[b]) * dp / (dp - dq); left++; }
                }
                memcpy(g, h, sizeof g), many = left;
            }
            if (!many) continue;
            float low = 1e9f, high = -1e9f;
            for (int j = 0; j < many; j++) low = std::min(low, g[j][1]), high = std::max(high, g[j][1]);
            if (floor) { // Its height in the middle of the cell, or the nearest that it has there.
                const float y = c[0][1] - (nx * (x0 + (x + .5f) * cell - c[0][0]) + nz * (z0 + (z + .5f) * cell - c[0][2])) / ny;
                low = high = std::max(low, std::min(high, y));
            }
            pieces.push_back({z * N + x, low, high, floor});
        }
    }
    std::sort(pieces.begin(), pieces.end(), before);
    std::vector<uint32_t> first(N * N + 1);
    for (const Piece &p : pieces) first[p.cell + 1]++;
    for (int i = 0; i < N * N; i++) first[i + 1] += first[i];

    const float None = 1e9f;
    auto free = [&](int c, float y) { // Whether nothing is in the way of somebody who stands there
        for (uint32_t i = first[c]; i < first[c + 1]; i++) if (pieces[i].high > y + Knee && pieces[i].low < y + Head) return false;
        return true;
    };
    // The floor of a cell that one reaches from a height, or None: the highest within a step, with nothing in the way.
    auto reach = [&](int c, float from, float step) {
        float best = -None;
        for (uint32_t i = first[c]; i < first[c + 1]; i++) if (pieces[i].floor && fabsf(pieces[i].low - from) <= step) best = std::max(best, pieces[i].low);
        return best == -None || !free(c, best) ? None : best;
    };
    std::vector<float> height(N * N, None);
    std::queue<int> open;
    std::vector<std::pair<int, float> > starts; // The cell nearest to each place where one can stand, and how high
    for (int i = 0; i < places; i++) {
        const uint8_t *p = &zone[128 + 16 * i];
        const int begin = (int)floorf((f32(p + 8) - z0) / cell) * N + (int)floorf((f32(p) - x0) / cell);
        const size_t have = starts.size();
        for (int r = 0; r < 12 && starts.size() == have; r++) for (int z = -r; z <= r && starts.size() == have; z++) for (int x = -r; x <= r; x++) {
            const float y = reach(begin + z * N + x, f32(p + 4) - 1.6f, 1.2f);
            if (y != None) { starts.push_back({begin + z * N + x, y}); break; }
        }
        if (starts.size() == have) {
            if (!i) return fprintf(stderr, "no floor at the first place\n"), 1;
            printf("no floor at place %d\n", i);
        }
    }
    const int start = starts[0].first;
    size_t cells = 0;
    float lowest = starts[0].second, highest = lowest;
    for (const auto &s : starts) if (height[s.first] == None) height[s.first] = s.second, open.push(s.first), cells++, lowest = std::min(lowest, s.second), highest = std::max(highest, s.second);
    auto around = [&](int c, int k) { const int x = c % N + (k == 0) - (k == 1), z = c / N + (k == 2) - (k == 3); return x < 0 || z < 0 || x >= N || z >= N ? -1 : z * N + x; };
    while (!open.empty()) {
        const int c = open.front();
        open.pop();
        for (int k = 0; k < 4; k++) {
            const int o = around(c, k);
            if (o < 0 || height[o] != None) continue;
            const float y = reach(o, height[c], Step);
            if (y == None) continue;
            height[o] = y, cells++, open.push(o), lowest = std::min(lowest, y), highest = std::max(highest, y);
        }
    }
    const float unit = std::max((highest - lowest) / 65000, 1e-4f);
    int from[2] = {N, N}, to[2] = {0, 0}; // What of the square was reached.
    for (int i = 0; i < N * N; i++) if (height[i] != None) {
        const int c[2] = {i % N, i / N};
        for (int k = 0; k < 2; k++) from[k] = std::min(from[k], c[k]), to[k] = std::max(to[k], c[k] + 1);
    }
    const int W = to[0] - from[0], H = to[1] - from[1];
    Bytes out(64 + 2 * W * H);
    memcpy(out.data(), "XZG1", 4), put32(&out[4], W << 16 | H), putf(&out[8], cell), putf(&out[12], x0 + from[0] * cell), putf(&out[16], z0 + from[1] * cell), putf(&out[20], lowest), putf(&out[24], unit);
    putf(&out[28], x0 + (start % N + .5f) * cell), putf(&out[32], height[start]), putf(&out[36], z0 + (start / N + .5f) * cell), putf(&out[40], spot[3]);
    for (int i = 0; i < W * H; i++) {
        const float y = height[(from[1] + i / W) * N + from[0] + i % W];
        const int v = y == None ? 65535 : (int)lrintf((y - lowest) / unit);
        out[64 + 2 * i] = v >> 8, out[65 + 2 * i] = v;
    }
    save(argv[3], out);
    printf("%s: %d x %d cells of %.2f m, %zu to walk on, %.1f to %.1f m high, %.1f MB\n", argv[3], W, H, cell, cells, lowest, highest, out.size() / 1048576.);

    // The same again with floors that lie over each other, to know which triangles he can ever come near.
    std::vector<std::vector<float> > floors(N * N);
    std::queue<std::pair<int, float> > next;
    size_t reached = 0;
    for (size_t i = 0; i < starts.size(); i++) {
    bool there = false;
    for (float f : floors[starts[i].first]) there = there || fabsf(f - starts[i].second) < .25f;
    if (there) continue;
    if (i) printf("place at %.0f %.0f %.0f is not reached from those before it\n", x0 + (starts[i].first % N + .5f) * cell, starts[i].second, z0 + (starts[i].first / N + .5f) * cell);
    next.push(starts[i]), floors[starts[i].first].push_back(starts[i].second), reached++;
    while (!next.empty()) {
        const std::pair<int, float> p = next.front();
        next.pop();
        for (int k = 0; k < 4; k++) {
            const int o = around(p.first, k);
            if (o < 0) continue;
            for (uint32_t i = first[o]; i < first[o + 1]; i++) {
                const float y = pieces[i].low;
                if (!pieces[i].floor || fabsf(y - p.second) > Step) continue;
                bool known = false;
                for (float f : floors[o]) known = known || fabsf(f - y) < .25f;
                if (known || !free(o, y)) continue;
                floors[o].push_back(y), next.push({o, y}), reached++;
            }
        }
    }
    if (places > 1) printf("%zu floors after place %zu\n", reached, i);
    }
    const float Square = 2, Away = 5, Under = 2, Over = 6; // The eye behind him bumps into things, too.
    const int wide = (int)ceilf(N * cell / Square), out_ = (int)ceilf(Away / Square);
    std::vector<float> low(wide * wide, None), high(wide * wide, -None);
    for (int i = 0; i < N * N; i++) for (float y : floors[i]) {
        const int sx = (int)((i % N + .5f) * cell / Square), sz = (int)((i / N + .5f) * cell / Square);
        for (int z = std::max(0, sz - out_); z <= std::min(wide - 1, sz + out_); z++) for (int x = std::max(0, sx - out_); x <= std::min(wide - 1, sx + out_); x++)
            low[z * wide + x] = std::min(low[z * wide + x], y - Under), high[z * wide + x] = std::max(high[z * wide + x], y + Over);
    }
    auto squares = [&](const float (*c)[3], int *r) {
        for (int a = 0; a < 2; a++) {
            const int k = a ? 2 : 0;
            const float o = a ? z0 : x0;
            r[2 * a] = std::max(0, (int)floorf((std::min(std::min(c[0][k], c[1][k]), c[2][k]) - o) / Square)), r[2 * a + 1] = std::min(wide - 1, (int)floorf((std::max(std::max(c[0][k], c[1][k]), c[2][k]) - o) / Square));
        }
    };
    struct Hash { size_t operator()(const std::pair<uint64_t, uint64_t> &k) const { return k.first * 0x9e3779b97f4a7c15ull ^ (k.second + 0x7f4a7c15) * 0xff51afd7ed558ccdull; } };
    std::unordered_map<std::pair<uint64_t, uint64_t>, uint32_t, Hash> known;
    std::vector<float> corners;
    std::vector<uint32_t> index[2]; // What one sees, and the curtains
    for (const Triangle &t : all) {
        int r[4];
        squares(t.c, r);
        const float l = std::min(std::min(t.c[0][1], t.c[1][1]), t.c[2][1]), h = std::max(std::max(t.c[0][1], t.c[1][1]), t.c[2][1]);
        bool near = false;
        for (int z = r[2]; z <= r[3] && !near; z++) for (int x = r[0]; x <= r[1]; x++) if (l < high[z * wide + x] && h > low[z * wide + x]) { near = true; break; }
        if (!near) continue;
        uint32_t n[3];
        for (int j = 0; j < 3; j++) { // Corners that are the same up to 2 mm are one.
            const int64_t q[3] = {llrintf(t.c[j][0] * 500), llrintf(t.c[j][1] * 500), llrintf(t.c[j][2] * 500)};
            const auto in = known.insert({{(uint64_t)(q[0] + (1ll << 31)) << 32 | (uint32_t)(q[1] + (1 << 30)), (uint64_t)(q[2] + (1ll << 31))}, (uint32_t)(corners.size() / 3)});
            if (in.second) for (int k = 0; k < 3; k++) corners.push_back(t.c[j][k]);
            n[j] = in.first->second;
        }
        if (n[0] != n[1] && n[1] != n[2] && n[2] != n[0]) for (uint32_t i : n) index[t.curtain].push_back(i);
    }
    const size_t was = (index[0].size() + index[1].size()) / 3;
    std::vector<uint32_t> simple;
    size_t seen = 0;
    for (const auto &l : index) {
        std::vector<uint32_t> less(l.size());
        float off = 0;
        if (!l.empty()) less.resize(meshopt_simplify(less.data(), l.data(), l.size(), corners.data(), corners.size() / 3, 12, 0, .025f, meshopt_SimplifyErrorAbsolute | meshopt_SimplifySparse, &off));
        simple.insert(simple.end(), less.begin(), less.end());
        if (&l == index) seen = less.size() / 3;
    }
    std::vector<uint32_t> number(corners.size() / 3, ~0u);
    std::vector<float> kept;
    for (uint32_t &i : simple) { if (number[i] == ~0u) { number[i] = kept.size() / 3; for (int k = 0; k < 3; k++) kept.push_back(corners[3 * i + k]); } i = number[i]; }
    // Into the squares, by what of a triangle really reaches in there.
    int span[4] = {wide, 0, wide, 0};
    const size_t triangles = simple.size() / 3;
    std::vector<std::vector<uint32_t> > lists(wide * wide);
    for (size_t i = 0; i < triangles; i++) {
        float c[3][3];
        for (int j = 0; j < 3; j++) memcpy(c[j], &kept[3 * simple[3 * i + j]], 12);
        int r[4];
        squares(c, r);
        for (int z = r[2]; z <= r[3]; z++) for (int x = r[0]; x <= r[1]; x++) {
            const float mx = x0 + (x + .5f) * Square, mz = z0 + (z + .5f) * Square, half = Square / 2 + .01f;
            bool apart = false;
            for (int j = 0; j < 3 && !apart; j++) { // An edge with all of the square on its other side
                const float *p = c[j], *q = c[(j + 1) % 3], *o = c[(j + 2) % 3], nx = q[2] - p[2], nz = p[0] - q[0], side = (o[0] - p[0]) * nx + (o[2] - p[2]) * nz, s = side < 0 ? -1 : 1;
                const float most = s * ((mx - p[0]) * nx + (mz - p[2]) * nz) + half * (fabsf(nx) + fabsf(nz)), least = s * ((mx - p[0]) * nx + (mz - p[2]) * nz) - half * (fabsf(nx) + fabsf(nz));
                apart = most < 0 || least > fabsf(side);
            }
            if (apart) continue;
            lists[z * wide + x].push_back(i);
            span[0] = std::min(span[0], x), span[1] = std::max(span[1], x + 1), span[2] = std::min(span[2], z), span[3] = std::max(span[3], z + 1);
        }
    }
    const int sw = span[1] - span[0], sd = span[3] - span[2];
    std::vector<uint32_t> begins(1, 0), entries;
    size_t most = 0;
    for (int z = span[2]; z < span[3]; z++) for (int x = span[0]; x < span[1]; x++) {
        const auto &l = lists[z * wide + x];
        entries.insert(entries.end(), l.begin(), l.end()), begins.push_back(entries.size()), most = std::max(most, l.size());
    }
    for (size_t i = seen; i < triangles; i++) simple[3 * i + 2] |= 1u << 31;
    Bytes o;
    for (char c : {'X', 'Z', 'W', '1'}) o.push_back(c);
    for (size_t v : {kept.size() / 3, triangles, size_t(sw), size_t(sd), entries.size()}) add32(o, v);
    addf(o, Square), addf(o, x0 + span[0] * Square), addf(o, z0 + span[2] * Square), o.resize(64);
    for (float v : kept) addf(o, v);
    for (const auto *l : {&simple, &begins, &entries}) for (uint32_t v : *l) add32(o, v);
    save(argv[4], o);
    printf("%s: %zu floors, %zu of %zu triangles near them, %zu after making them simpler, %d x %d squares, %zu entries, at most %zu, %.1f MB\n", argv[4], reached, was, all.size(), triangles, sw, sd, entries.size(), most, o.size() / 1048576.);
    return 0;
}
