// Makes a pack ready for the PS3: far.cpp IN.zone OUT.zone
//
//   c++ -O2 -o far far.cpp meshoptimizer/*.cpp
//
// The console's RSX is slow with corners and triangles, so every model gets four simpler versions for the distance.
// They come after the full one in the list of meshes: a model's first spare number says where, its second how many. A
// version is as simple as it can be without being off by more than its share of the model's radius, which stands in the
// spare number of its meshes. Plants are many small cards, which cannot be made simpler: of those, some go and the
// others grow, so that they cover as much as before.
// Corners are 28 bytes then: place (s16 x4), normal and weight of the second layer (u8 x4), colour (u8 x4), two texture
// places (half x4), the way up the picture and on which side its width lies (u8 x4). Alike corners are one, and the order suits the RSX, which remembers the last two dozen.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <map>
#include <numeric>
#include <string>
#include <vector>
#include "meshoptimizer/meshoptimizer.h"

typedef std::vector<uint8_t> Bytes;
typedef std::vector<unsigned> Indices;
static uint32_t u32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static uint16_t u16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static float f32(const uint8_t *p) { uint32_t v = u32(p); float f; memcpy(&f, &v, 4); return f; }
static void put32(uint8_t *p, uint32_t v) { p[0] = v >> 24, p[1] = v >> 16, p[2] = v >> 8, p[3] = v; }
static void putf(uint8_t *p, float f) { uint32_t v; memcpy(&v, &f, 4); put32(p, v); }
static float half(const uint8_t *p) {
    const int v = u16(p), e = v >> 10 & 31, m = v & 1023;
    const float f = e == 0 ? ldexpf((float)m, -24) : e == 31 ? 0 : ldexpf((float)(m | 1024), e - 25);
    return v >> 15 ? -f : f;
}

enum { Blend = 1, Test = 2, Levels = 4, Size = 28 };
static const float Off[Levels] = {1 / 96.f, 1 / 40.f, 1 / 16.f, 1 / 6.f}; // Shares of the radius.
static const float Keep[Levels] = {.6f, .35f, .16f, .07f};                // Of the cards of plants.

struct Corner { uint8_t b[Size]; };
struct Shape { std::vector<Corner> corners; Indices indices; };

static int find(std::vector<int> &up, int i) { while (up[i] != i) i = up[i] = up[up[i]]; return i; }

// The cards of a mesh: triangles that share corners. Empty when it is no plant.
static std::vector<Indices> cards(const Shape &s) {
    std::vector<int> up(s.corners.size());
    std::iota(up.begin(), up.end(), 0);
    for (size_t i = 0; i < s.indices.size(); i += 3) for (int k = 1; k < 3; k++) up[find(up, s.indices[i + k])] = find(up, s.indices[i]);
    std::map<int, Indices> of;
    for (size_t i = 0; i < s.indices.size(); i += 3) for (int k = 0; k < 3; k++) of[find(up, s.indices[i])].push_back(s.indices[i + k]);
    std::vector<Indices> all;
    for (auto &c : of) all.push_back(c.second);
    if (all.size() < 12 || s.indices.size() / 3 > all.size() * 24) all.clear();
    return all;
}

static Shape thinner(const Shape &s, const std::vector<Indices> &all, float keep) {
    // Always the same ones, and those of a further version are among those of the nearer.
    std::vector<unsigned> order(all.size());
    std::iota(order.begin(), order.end(), 0);
    auto dice = [](unsigned x) { x = (x ^ 61) ^ x >> 16, x *= 9, x ^= x >> 4, x *= 0x27d4eb2du; return x ^ x >> 15; };
    std::sort(order.begin(), order.end(), [&](unsigned a, unsigned b) { return dice(a) != dice(b) ? dice(a) < dice(b) : a < b; });
    order.resize(std::max<size_t>(4, (size_t)ceilf(all.size() * keep)));
    const float grow = std::min(2.2f, sqrtf((float)all.size() / order.size()));
    Shape out;
    for (unsigned c : order) {
        std::map<unsigned, unsigned> now;
        float low[3] = {1e9f, 1e9f, 1e9f}, high[3] = {-1e9f, -1e9f, -1e9f};
        for (unsigned v : all[c]) for (int k = 0; k < 3; k++) {
            const float p = (int16_t)u16(s.corners[v].b + 2 * k);
            low[k] = std::min(low[k], p), high[k] = std::max(high[k], p);
        }
        for (unsigned v : all[c]) {
            if (!now.count(v)) {
                now[v] = out.corners.size();
                Corner q = s.corners[v];
                for (int k = 0; k < 3; k++) {
                    const float middle = k == 1 ? low[k] : (low[k] + high[k]) / 2; // Up from the ground.
                    const int p = (int)lrintf(std::max(-32767.f, std::min(32767.f, middle + ((int16_t)u16(q.b + 2 * k) - middle) * grow)));
                    q.b[2 * k] = (uint8_t)(p >> 8), q.b[2 * k + 1] = (uint8_t)p;
                }
                out.corners.push_back(q);
            }
            out.indices.push_back(now[v]);
        }
    }
    return out;
}

static void order(Shape &s) {
    if (s.indices.empty()) return;
    meshopt_optimizeVertexCacheFifo(s.indices.data(), s.indices.data(), s.indices.size(), s.corners.size(), 24);
    std::vector<Corner> c(s.corners.size());
    c.resize(meshopt_optimizeVertexFetch(c.data(), s.indices.data(), s.indices.size(), s.corners.data(), s.corners.size(), Size));
    s.corners.swap(c);
}

static Bytes corners, indices, meshes;
static uint32_t keepCorners(const std::vector<Corner> &c) {
    corners.resize((corners.size() + 31) & ~(size_t)31);
    const uint32_t at = corners.size();
    corners.insert(corners.end(), (const uint8_t *)c.data(), (const uint8_t *)(c.data() + c.size()));
    return at;
}
static uint32_t keepIndices(const Indices &x) {
    const uint32_t at = indices.size();
    for (unsigned v : x) indices.push_back(v >> 8), indices.push_back(v);
    return at;
}
struct Entry { uint32_t material, corners, cornersAt, indicesAt, count; float off; };
static void keep(const Entry &e) {
    const size_t at = meshes.size();
    meshes.resize(at + 24);
    const uint32_t v[5] = {e.material, e.corners, e.cornersAt, e.indicesAt, e.count};
    for (int i = 0; i < 5; i++) put32(&meshes[at + 4 * i], v[i]);
    putf(&meshes[at + 20], e.off);
}

int main(int argc, char **argv) {
    if (argc < 3) return fprintf(stderr, "far IN.zone OUT.zone\n"), 2;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return perror(argv[1]), 1;
    Bytes in;
    fseek(f, 0, SEEK_END), in.resize(ftell(f)), rewind(f);
    if (in.size() < 512 || fread(in.data(), in.size(), 1, f) != 1 || memcmp(in.data(), "XZN1", 4)) return fprintf(stderr, "%s is not a pack of pack.py\n", argv[1]), 1;
    fclose(f);
    uint32_t n[5], at[9];
    for (int i = 0; i < 5; i++) n[i] = u32(&in[4 + 4 * i]);
    for (int i = 0; i < 9; i++) at[i] = u32(&in[24 + 4 * i]);
    Bytes models(in.begin() + at[3], in.begin() + at[3] + 40 * n[3]);

    std::map<uint32_t, std::pair<uint32_t, uint32_t>> done; // Of the old first mesh, the new first and the first far one.
    size_t sum[Levels + 1] = {};
    for (uint32_t m = 0; m < n[3]; m++) {
        uint8_t *model = &models[40 * m];
        const uint32_t first = u32(model), count = u32(model + 4);
        if (!done.count(first)) {
            float size[3], radius = 0;
            for (int k = 0; k < 3; k++) size[k] = f32(model + 20 + 4 * k), radius += size[k] * size[k];
            radius = std::max(sqrtf(radius), 1e-6f);
            std::vector<Shape> shapes(count);
            std::vector<Entry> entries(count);
            const uint32_t now = meshes.size() / 24;
            for (uint32_t j = 0; j < count; j++) {
                const uint8_t *mesh = &in[at[2] + 24 * (first + j)];
                const uint32_t have = u32(mesh + 4), from = at[5] + u32(mesh + 8), list = at[6] + u32(mesh + 12);
                Shape &s = shapes[j];
                std::vector<Corner> c(have);
                for (uint32_t i = 0; i < have; i++) {
                    memcpy(c[i].b, &in[from + 32 * i], Size);
                    c[i].b[11] = in[from + 32 * i + 28]; // The weight goes beside the normal.
                }
                s.indices.resize(u32(mesh + 16));
                for (size_t i = 0; i < s.indices.size(); i++) s.indices[i] = u16(&in[list + 2 * i]);
                for (unsigned v : s.indices) if (v >= have) return fprintf(stderr, "mesh %u is damaged\n", first + j), 1;
                std::vector<unsigned> remap(have);
                const size_t left = meshopt_generateVertexRemap(remap.data(), s.indices.data(), s.indices.size(), c.data(), have, Size);
                s.corners.resize(left);
                meshopt_remapVertexBuffer(s.corners.data(), c.data(), have, Size, remap.data());
                meshopt_remapIndexBuffer(s.indices.data(), s.indices.data(), s.indices.size(), remap.data());
                order(s);
                entries[j] = {u32(mesh), (uint32_t)s.corners.size(), keepCorners(s.corners), keepIndices(s.indices), (uint32_t)s.indices.size(), 0};
                keep(entries[j]);
                sum[0] += s.indices.size() / 3;
            }
            done[first] = {now, now + count};
            for (int l = 0; l < Levels; l++) for (uint32_t j = 0; j < count; j++) {
                const Shape &s = shapes[j];
                Entry &e = entries[j]; // What the nearer version has stays, unless this one is worth it.
                const uint32_t flags = u16(&in[at[1] + 32 * e.material]);
                const std::vector<Indices> all = flags & Test ? cards(s) : std::vector<Indices>();
                if (all.size()) {
                    Shape t = thinner(s, all, Keep[l]);
                    if (t.indices.size() < e.count * .9) {
                        order(t);
                        e.corners = t.corners.size(), e.cornersAt = keepCorners(t.corners), e.indicesAt = keepIndices(t.indices), e.count = t.indices.size();
                    }
                } else if (e.count > 36) {
                    std::vector<float> places(3 * s.corners.size()), more(5 * s.corners.size());
                    for (size_t i = 0; i < s.corners.size(); i++) {
                        const uint8_t *b = s.corners[i].b;
                        for (int k = 0; k < 3; k++) places[3 * i + k] = (int16_t)u16(b + 2 * k) / 32767.f * size[k] / radius, more[5 * i + k] = b[8 + k] / 127.5f - 1;
                        for (int k = 0; k < 2; k++) more[5 * i + 3 + k] = half(b + 16 + 2 * k);
                    }
                    const float w[5] = {.02f, .02f, .02f, .02f, .02f};
                    Indices t(s.indices.size());
                    float off = 0;
                    const unsigned how = meshopt_SimplifyErrorAbsolute | meshopt_SimplifyPrune | (l >= 1 ? meshopt_SimplifyPermissive : 0);
                    t.resize(meshopt_simplifyWithAttributes(t.data(), s.indices.data(), s.indices.size(), places.data(), s.corners.size(), 12, more.data(), 20, w, 5,
                                                            nullptr, 0, Off[l], how, &off));
                    if (t.size() < e.count * .85) {
                        meshopt_optimizeVertexCacheFifo(t.data(), t.data(), t.size(), s.corners.size(), 24);
                        e.corners = s.corners.size(), e.indicesAt = keepIndices(t), e.count = t.size();
                    }
                }
                Entry x = e;
                x.off = Off[l];
                keep(x);
                sum[l + 1] += e.count / 3;
            }
        }
        put32(model, done[first].first), put32(model + 32, done[first].second), put32(model + 36, Levels);
    }

    const Bytes blocks[8] = {Bytes(&in[at[0]], &in[at[0]] + 16 * n[0]), Bytes(&in[at[1]], &in[at[1]] + 32 * n[1]), meshes, models,
                             Bytes(&in[at[4]], &in[at[4]] + 68 * n[4]), corners, indices, Bytes(in.begin() + at[7], in.end())};
    Bytes out(in.begin(), in.begin() + 512);
    memcpy(out.data(), "XZN3", 4);
    put32(&out[12], meshes.size() / 24);
    for (int i = 0; i < 8; i++) {
        out.resize((out.size() + 127) & ~(size_t)127);
        put32(&out[24 + 4 * i], out.size());
        out.insert(out.end(), blocks[i].begin(), blocks[i].end());
    }
    put32(&out[56], out.size());
    f = fopen(argv[2], "wb");
    if (!f || fwrite(out.data(), out.size(), 1, f) != 1 || fclose(f)) return perror(argv[2]), 1;
    printf("%s: %.1f MB before, %.1f MB now, thousand triangles", argv[2], in.size() / 1048576., out.size() / 1048576.);
    for (size_t s : sum) printf(" %zu", s / 1000);
    printf("\n");
    return 0;
}
