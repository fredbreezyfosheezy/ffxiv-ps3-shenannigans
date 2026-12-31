// Works out where a character can walk, from what the map looks like: ground.cpp IN.zone OUT.ground [CELL]
//
//   c++ -O2 -o ground ground.cpp
//
// It was a stand-in for the game's own collision, which walls.cpp reads now. seen.cpp still wants it, see maps.py. IN is a pack of pack.py. From its first place to stand it
// spreads out over floors that face up, over steps of less than half a metre, and stops at walls. Plants do not count.
// OUT, big-endian: 'XZG1', cells in x and in z (u16 each), size of a cell, x and z of the first one, lowest height, height of a step,
// where to stand (x, y, z, degrees), 24 bytes spare; then for every cell its height in steps (u16), or 65535.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <queue>
#include <vector>

static uint32_t u32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static uint16_t u16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static float f32(const uint8_t *p) { uint32_t v = u32(p); float f; memcpy(&f, &v, 4); return f; }
static void put32(uint8_t *p, uint32_t v) { p[0] = v >> 24, p[1] = v >> 16, p[2] = v >> 8, p[3] = v; }
static void putf(uint8_t *p, float f) { uint32_t v; memcpy(&v, &f, 4); put32(p, v); }

struct Piece { int cell; float low, high; bool floor; };
static bool before(const Piece &a, const Piece &b) { return a.cell != b.cell ? a.cell < b.cell : a.low < b.low; }

int main(int argc, char **argv) {
    if (argc < 3) return fprintf(stderr, "ground IN.zone OUT.ground [CELL]\n"), 2;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return perror(argv[1]), 1;
    std::vector<uint8_t> d;
    fseek(f, 0, SEEK_END), d.resize(ftell(f)), rewind(f);
    if (fread(d.data(), d.size(), 1, f) != 1 || memcmp(d.data(), "XZN1", 4)) return fprintf(stderr, "not a pack of pack.py\n"), 1;
    fclose(f);
    const int N = 2048;
    const float cell = argc > 3 ? atof(argv[3]) : .5f, Step = .5f, Knee = .55f, Head = 1.6f;
    uint32_t a[9], n[5];
    for (int i = 0; i < 5; i++) n[i] = u32(&d[4 + 4 * i]);
    for (int i = 0; i < 9; i++) a[i] = u32(&d[24 + 4 * i]);
    if (!u32(&d[124])) return fprintf(stderr, "no place to stand\n"), 1;
    const float spot[4] = {f32(&d[128]), f32(&d[132]), f32(&d[136]), f32(&d[140])};
    const float x0 = spot[0] - N / 2 * cell, z0 = spot[2] - N / 2 * cell;

    std::vector<Piece> all;
    for (uint32_t p = 0; p < n[4]; p++) {
        const uint8_t *place = &d[a[4] + 68 * p], *model = &d[a[3] + 40 * u32(place)];
        const float bx = f32(place + 4), bz = f32(place + 12), r = f32(place + 16);
        if (bx + r < x0 || bx - r > x0 + N * cell || bz + r < z0 || bz - r > z0 + N * cell) continue;
        float m[12];
        for (int i = 0; i < 12; i++) m[i] = f32(place + 20 + 4 * i);
        for (uint32_t k = u32(model); k < u32(model) + u32(model + 4); k++) {
            const uint8_t *mesh = &d[a[2] + 24 * k], *material = &d[a[1] + 32 * u32(mesh)];
            const int flags = u16(material);
            if (flags & 3 && !(flags & 1 && !(flags & 2))) continue; // Leaves and grass.
            if (flags & 1) continue;                                 // Layers over a ground that is there anyway, and water.
            const uint8_t *v = &d[a[5] + u32(mesh + 8)], *ix = &d[a[6] + u32(mesh + 12)];
            for (uint32_t i = 0; i + 2 < u32(mesh + 16); i += 3) {
                float c[3][3];
                for (int j = 0; j < 3; j++) {
                    const uint8_t *q = v + 32 * u16(ix + 2 * (i + j));
                    float l[3];
                    for (int t = 0; t < 3; t++) l[t] = (int16_t)u16(q + 2 * t) / 32767.f * f32(model + 20 + 4 * t) + f32(model + 8 + 4 * t);
                    for (int t = 0; t < 3; t++) c[j][t] = m[4 * t] * l[0] + m[4 * t + 1] * l[1] + m[4 * t + 2] * l[2] + m[4 * t + 3];
                }
                float u[3], w[3];
                for (int t = 0; t < 3; t++) u[t] = c[1][t] - c[0][t], w[t] = c[2][t] - c[0][t];
                float ny = u[2] * w[0] - u[0] * w[2], nx = u[1] * w[2] - u[2] * w[1], nz = u[0] * w[1] - u[1] * w[0];
                const float size = sqrtf(nx * nx + ny * ny + nz * nz);
                if (size < 1e-7f) continue;
                const bool floor = fabsf(ny) > .62f * size;
                // Every cell that the triangle reaches: cut to the cell's square and see how high it stands there.
                int cx0 = (int)floorf((std::min({c[0][0], c[1][0], c[2][0]}) - x0) / cell), cx1 = (int)floorf((std::max({c[0][0], c[1][0], c[2][0]}) - x0) / cell);
                int cz0 = (int)floorf((std::min({c[0][2], c[1][2], c[2][2]}) - z0) / cell), cz1 = (int)floorf((std::max({c[0][2], c[1][2], c[2][2]}) - z0) / cell);
                cx0 = std::max(cx0, 0), cz0 = std::max(cz0, 0), cx1 = std::min(cx1, N - 1), cz1 = std::min(cz1, N - 1);
                for (int z = cz0; z <= cz1; z++) for (int x = cx0; x <= cx1; x++) {
                    float g[10][3], h[10][3];
                    int many = 3;
                    memcpy(g, c, sizeof c);
                    const float edge[4] = {x0 + x * cell, x0 + (x + 1) * cell, z0 + z * cell, z0 + (z + 1) * cell};
                    for (int e = 0; e < 4 && many; e++) {
                        const int t = e < 2 ? 0 : 2;
                        const float s = e & 1 ? -1 : 1;
                        int left = 0;
                        for (int j = 0; j < many; j++) {
                            const float *p = g[j], *q = g[(j + 1) % many], dp = s * (p[t] - edge[e]), dq = s * (q[t] - edge[e]);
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
                    all.push_back({z * N + x, low, high, floor});
                }
            }
        }
    }
    std::sort(all.begin(), all.end(), before);
    std::vector<uint32_t> first(N * N + 1);
    for (const Piece &p : all) first[p.cell + 1]++;
    for (int i = 0; i < N * N; i++) first[i + 1] += first[i];

    const float None = 1e9f;
    std::vector<float> height(N * N, None);
    // The floor of a cell that one reaches from a height, or None: the highest within a step, with nothing in the way.
    auto reach = [&](int c, float from, float step) {
        float best = -None;
        for (uint32_t i = first[c]; i < first[c + 1]; i++) if (all[i].floor && fabsf(all[i].low - from) <= step) best = std::max(best, all[i].low);
        if (best == -None) return None;
        for (uint32_t i = first[c]; i < first[c + 1]; i++) if (all[i].high > best + Knee && all[i].low < best + Head) return None;
        return best;
    };
    std::queue<int> open;
    const int begin = N / 2 * N + N / 2;
    for (int r = 0; r < 12 && open.empty(); r++) for (int z = -r; z <= r && open.empty(); z++) for (int x = -r; x <= r; x++) {
        const float y = reach(begin + z * N + x, spot[1] - 1.6f, 1.2f);
        if (y != None) { height[begin + z * N + x] = y, open.push(begin + z * N + x); break; }
    }
    if (open.empty()) return fprintf(stderr, "no floor at the first place\n"), 1;
    const int start = open.front();
    size_t cells = 1;
    float lowest = height[start], highest = lowest;
    while (!open.empty()) {
        const int c = open.front(), x = c % N, z = c / N;
        open.pop();
        for (int k = 0; k < 4; k++) {
            const int nx = x + (k == 0) - (k == 1), nz = z + (k == 2) - (k == 3), o = nz * N + nx;
            if (nx < 0 || nz < 0 || nx >= N || nz >= N || height[o] != None) continue;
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
    std::vector<uint8_t> out(64 + 2 * W * H);
    memcpy(out.data(), "XZG1", 4), put32(&out[4], W << 16 | H), putf(&out[8], cell), putf(&out[12], x0 + from[0] * cell), putf(&out[16], z0 + from[1] * cell), putf(&out[20], lowest), putf(&out[24], unit);
    putf(&out[28], x0 + (start % N + .5f) * cell), putf(&out[32], height[start]), putf(&out[36], z0 + (start / N + .5f) * cell), putf(&out[40], spot[3]);
    for (int i = 0; i < W * H; i++) {
        const float y = height[(from[1] + i / W) * N + from[0] + i % W];
        const int v = y == None ? 65535 : (int)lrintf((y - lowest) / unit);
        out[64 + 2 * i] = v >> 8, out[65 + 2 * i] = v;
    }
    f = fopen(argv[2], "wb");
    if (!f || fwrite(out.data(), out.size(), 1, f) != 1 || fclose(f)) return perror(argv[2]), 1;
    printf("%s: %d x %d cells of %.2f m, %zu to walk on, %.1f to %.1f m high, %.1f MB\n", argv[2], W, H, cell, cells, lowest, highest, out.size() / 1048576.);
    return 0;
}
