// Works out how much light of the lamps comes to every place around them, with what stands in its way:
//
//   c++ -std=c++11 -O2 -pthread -o lamps lamps.cpp
//   lamps IN.walls OUT.lamps RED GREEN BLUE ALWAYS < LIST
//
// LIST, written by lamps.py, has a line `L x y z reach strength` for a light and `F x y z size` for a flame that one sees. With 2 for
// ALWAYS, `l` and `f` are those that burn by day, too, because they are indoors.
// IN.walls is what walls.cpp made. The space is cut into points, 1.5 m apart along the ground and 2 m upwards, and into bricks of
// 8 x 8 x 3 of them. Bricks without light are left out.
//
// OUT, big-endian: 'XZL1', bricks, flames (u32), how far points are from each other along the ground and upwards, x, y and z of the
// first brick (f32), colour (f32 x3), 1 if they are lit by day or 2 if some are (u32), 16 bytes spare; then for every brick its number along y, z
// and x (8, 12 and 12 bits of a u32), in order; then its light, a byte each, 128 being a full one: 3 upwards for every one of 8 along
// x for every one of 8 along z; if only some are lit by day, the same again with the light of those alone; then the flames (x, y, z,
// size, f32, which is less than 0 for those that burn by day if only some do).
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <map>
#include <mutex>
#include <thread>
#include <vector>

typedef std::vector<uint8_t> Bytes;
static uint32_t u32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static float f32(const uint8_t *p) { uint32_t v = u32(p); float f; memcpy(&f, &v, 4); return f; }
static void add32(Bytes &o, uint32_t v) { for (int i = 24; i >= 0; i -= 8) o.push_back(v >> i); }
static void addf(Bytes &o, float f) { uint32_t v; memcpy(&v, &f, 4); add32(o, v); }

struct Light { float at[3], reach, much; bool steady; };
struct Flame { float v[4]; };
struct Triangle { float a[3], u[3], v[3]; };
static std::vector<Triangle> triangles;
static std::vector<uint32_t> begins, entries;
static int wide, deep;
static float square, left, front;

// Whether nothing stands between two places.
static bool clear(const float *from, const float *to) {
    float d[3], length = 0;
    for (int k = 0; k < 3; k++) d[k] = to[k] - from[k], length += d[k] * d[k];
    length = sqrtf(length);
    if (length < .6f) return true;
    const float skip = std::min(.95f, length * .55f) / length; // A flame stands in its lantern, which must not hide it.
    const int x0 = (int)floorf((std::min(from[0], to[0]) - left) / square), x1 = (int)floorf((std::max(from[0], to[0]) - left) / square), z0 = (int)floorf((std::min(from[2], to[2]) - front) / square), z1 = (int)floorf((std::max(from[2], to[2]) - front) / square);
    for (int z = std::max(z0, 0); z <= std::min(z1, deep - 1); z++) for (int x = std::max(x0, 0); x <= std::min(x1, wide - 1); x++) {
        // Is the square near the line at all?
        const float mx = left + (x + .5f) * square - from[0], mz = front + (z + .5f) * square - from[2], off = fabsf(mx * d[2] - mz * d[0]), flat = sqrtf(d[0] * d[0] + d[2] * d[2]);
        if (off > square * .72f * flat && flat > 1e-3f) continue;
        for (uint32_t i = begins[z * wide + x]; i < begins[z * wide + x + 1]; i++) {
            const Triangle &t = triangles[entries[i]];
            const float p[3] = {d[1] * t.v[2] - d[2] * t.v[1], d[2] * t.v[0] - d[0] * t.v[2], d[0] * t.v[1] - d[1] * t.v[0]}, det = t.u[0] * p[0] + t.u[1] * p[1] + t.u[2] * p[2];
            if (fabsf(det) < 1e-9f) continue;
            const float s[3] = {from[0] - t.a[0], from[1] - t.a[1], from[2] - t.a[2]}, one = 1 / det, k = (s[0] * p[0] + s[1] * p[1] + s[2] * p[2]) * one;
            if (k < 0 || k > 1) continue;
            const float q[3] = {s[1] * t.u[2] - s[2] * t.u[1], s[2] * t.u[0] - s[0] * t.u[2], s[0] * t.u[1] - s[1] * t.u[0]}, l = (d[0] * q[0] + d[1] * q[1] + d[2] * q[2]) * one;
            if (l < 0 || k + l > 1) continue;
            const float w = (t.v[0] * q[0] + t.v[1] * q[1] + t.v[2] * q[2]) * one;
            if (w > skip && w < .999f) return false;
        }
    }
    return true;
}

int main(int argc, char **argv) {
    if (argc < 7) return fprintf(stderr, "lamps IN.walls OUT.lamps RED GREEN BLUE ALWAYS < LIST\n"), 2;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return perror(argv[1]), 1;
    Bytes d;
    fseek(f, 0, SEEK_END), d.resize(ftell(f)), rewind(f);
    if (fread(d.data(), d.size(), 1, f) != 1 || memcmp(d.data(), "XZW1", 4)) return fprintf(stderr, "not a file of walls.cpp\n"), 1;
    fclose(f);
    const uint32_t corners = u32(&d[4]), many = u32(&d[8]), count = u32(&d[20]);
    wide = u32(&d[12]), deep = u32(&d[16]), square = f32(&d[24]), left = f32(&d[28]), front = f32(&d[32]);
    const uint8_t *c = &d[64], *n = c + 12 * corners, *b = n + 12 * many, *e = b + 4 * (wide * deep + 1);
    triangles.resize(many), begins.resize(wide * deep + 1), entries.resize(count);
    std::vector<bool> curtain(many);
    for (uint32_t i = 0; i < many; i++) {
        float p[3][3];
        for (int j = 0; j < 3; j++) for (int k = 0; k < 3; k++) p[j][k] = f32(c + 12 * (u32(n + 12 * i + 4 * j) & 0x7fffffff) + 4 * k);
        curtain[i] = u32(n + 12 * i + 8) >> 31;
        for (int k = 0; k < 3; k++) triangles[i].a[k] = p[0][k], triangles[i].u[k] = curtain[i] ? 0 : p[1][k] - p[0][k], triangles[i].v[k] = curtain[i] ? 0 : p[2][k] - p[0][k]; // Light goes through what nobody sees.
    }
    for (size_t i = 0; i < begins.size(); i++) begins[i] = u32(b + 4 * i);
    for (size_t i = 0; i < entries.size(); i++) entries[i] = u32(e + 4 * i);

    std::vector<Light> lights;
    std::vector<Flame> flames;
    char line[256];
    while (fgets(line, sizeof line, stdin)) {
        Light l;
        Flame h;
        if (sscanf(line, "%*1[Ll] %f %f %f %f %f", &l.at[0], &l.at[1], &l.at[2], &l.reach, &l.much) == 5) l.steady = *line == 'l', lights.push_back(l);
        else if (sscanf(line, "%*1[Ff] %f %f %f %f", &h.v[0], &h.v[1], &h.v[2], &h.v[3]) == 4) { if (*line == 'f') h.v[3] = -h.v[3]; flames.push_back(h); }
    }
    const float Cell = 1.5f, High = 2;
    enum { Side = 8, Up = 3 };
    float low[3] = {1e9f, 1e9f, 1e9f};
    for (const Light &l : lights) for (int k = 0; k < 3; k++) low[k] = std::min(low[k], l.at[k] - l.reach);
    const float size[3] = {Cell * Side, High * Up, Cell * Side};
    for (int k = 0; k < 3; k++) low[k] = floorf(low[k] / size[k] - 1) * size[k];
    // The light of each lamp, put into one large and mostly empty space.
    struct Point { float light; };
    std::map<uint32_t, std::vector<float> > bricks; // By number, the points of each in the order of the file
    std::mutex one;
    auto work = [&](size_t part, size_t parts) {
        for (size_t i = part; i < lights.size(); i += parts) {
            const Light &l = lights[i];
            const float step[3] = {Cell, High, Cell};
            int from[3], to[3];
            for (int k = 0; k < 3; k++) from[k] = std::max(0, (int)ceilf((l.at[k] - l.reach - low[k]) / step[k] - (k == 1 ? 0 : .5f))), to[k] = (int)floorf((l.at[k] + l.reach - low[k]) / step[k] - (k == 1 ? 0 : .5f));
            const int nx = to[0] - from[0] + 1, ny = to[1] - from[1] + 1, nz = to[2] - from[2] + 1;
            std::vector<float> own(std::max(0, nx * ny * nz));
            for (int y = 0; y < ny; y++) for (int z = 0; z < nz; z++) for (int x = 0; x < nx; x++) {
                const float p[3] = {low[0] + (from[0] + x + .5f) * Cell, low[1] + (from[1] + y) * High, low[2] + (from[2] + z + .5f) * Cell};
                float far = 0;
                for (int k = 0; k < 3; k++) far += (p[k] - l.at[k]) * (p[k] - l.at[k]);
                far = sqrtf(far);
                if (far >= l.reach) continue;
                const float t = far / l.reach, fall = (1 - t * t) * (1 - t * t) / (1 + 5 * t * t) * 1.25f;
                static const float around[7][3] = {{0, 0, 0}, {.6f, .1f, 0}, {-.6f, .1f, 0}, {0, .1f, .6f}, {0, .1f, -.6f}, {0, .8f, 0}, {0, -.6f, 0}};
                int seen = 0;
                for (const auto &a : around) { const float q[3] = {p[0] + a[0], p[1] + a[1], p[2] + a[2]}; seen += clear(l.at, q); }
                own[(y * nz + z) * nx + x] = l.much * fall * (.06f + .94f * std::min(1.f, seen / 4.f));
            }
            // A point that lies in a wall is dark, but it counts for the wall's face as well. So light goes one point further.
            std::vector<float> more = own;
            for (int y = 0; y < ny; y++) for (int z = 0; z < nz; z++) for (int x = 0; x < nx; x++) {
                float &v = more[(y * nz + z) * nx + x];
                if (x) v = std::max(v, .6f * own[(y * nz + z) * nx + x - 1]);
                if (x + 1 < nx) v = std::max(v, .6f * own[(y * nz + z) * nx + x + 1]);
                if (z) v = std::max(v, .6f * own[(y * nz + z - 1) * nx + x]);
                if (z + 1 < nz) v = std::max(v, .6f * own[(y * nz + z + 1) * nx + x]);
                if (y + 1 < ny) v = std::max(v, .8f * own[((y + 1) * nz + z) * nx + x]); // The floor
            }
            std::lock_guard<std::mutex> lock(one);
            for (int y = 0; y < ny; y++) for (int z = 0; z < nz; z++) for (int x = 0; x < nx; x++) {
                const float v = more[(y * nz + z) * nx + x];
                if (v < .004f) continue;
                const int gx = from[0] + x, gy = from[1] + y, gz = from[2] + z;
                auto &p = bricks[(uint32_t)(gy / Up) << 24 | (uint32_t)(gz / Side) << 12 | (uint32_t)(gx / Side)];
                if (p.empty()) p.assign(2 * Side * Side * Up, 0);
                const int at = ((gz % Side) * Side + gx % Side) * Up + gy % Up;
                p[at] += v;
                if (l.steady) p[Side * Side * Up + at] += v;
            }
        }
    };
    std::vector<std::thread> all;
    const size_t parts = std::max(1u, std::thread::hardware_concurrency());
    for (size_t i = 0; i < parts; i++) all.emplace_back(work, i, parts);
    for (std::thread &t : all) t.join();

    Bytes keys, light, steady;
    const bool some = atoi(argv[6]) == 2;
    size_t kept = 0;
    float most = 0;
    for (const auto &p : bricks) {
        float top = 0;
        for (float v : p.second) top = std::max(top, v);
        most = std::max(most, top);
        if (top < .012f) continue;
        add32(keys, p.first), kept++;
        for (size_t i = 0; i < p.second.size(); i++) (i < p.second.size() / 2 ? light : steady).push_back((uint8_t)std::min(255l, lrintf(128 * 1.99f * (1 - expf(-p.second[i] / 1.99f))))); // Many together do not blind.
    }
    Bytes o;
    for (char k : {'X', 'Z', 'L', '1'}) o.push_back(k);
    add32(o, kept), add32(o, flames.size()), addf(o, Cell), addf(o, High);
    for (float v : low) addf(o, v);
    for (int i = 3; i < 6; i++) addf(o, atof(argv[i]));
    add32(o, atoi(argv[6])), o.resize(64);
    o.insert(o.end(), keys.begin(), keys.end()), o.insert(o.end(), light.begin(), light.end());
    if (some) o.insert(o.end(), steady.begin(), steady.end());
    for (const Flame &h : flames) for (float v : h.v) addf(o, v);
    f = fopen(argv[2], "wb");
    if (!f || fwrite(o.data(), o.size(), 1, f) != 1 || fclose(f)) return perror(argv[2]), 1;
    printf("%s: %zu lights, %zu flames, %zu bricks, the brightest place %.2f, %.2f MB\n", argv[2], lights.size(), flames.size(), kept, most, o.size() / 1048576.);
    return 0;
}
