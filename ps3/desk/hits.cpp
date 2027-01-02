// The light of hits without a PS3: checks what tools/particles.py wrote and draws it with the viewer's own hits.h.
//   c++ -std=gnu++17 -O2 ps3/desk/hits.cpp -o work/scratch/hits-check && work/scratch/hits-check work/ui.ui
// Two more words, a picture (1280 x 720, P6) and a folder, and it draws a hit over that picture: SETS AT_X AT_Y METRES frame...
// SETS is the sum of 1 << Set. METRES: how far away the hit is. Keep pictures of the game in work/.
#include "../hits.h"
#include "../surface.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static std::vector<unsigned char> all;
static uint32_t word(size_t at) { if (at + 4 > all.size()) puts("FAIL ends too early"), exit(1); return all[at] << 24 | all[at + 1] << 16 | all[at + 2] << 8 | all[at + 3]; }
template <class T> static std::vector<T> take(size_t &at, uint32_t n) {
    std::vector<uint32_t> w(n * sizeof(T) / 4);
    for (uint32_t &v : w) v = word(at), at += 4;
    std::vector<T> to(n);
    memcpy(to.data(), w.data(), w.size() * 4);
    return to;
}
static std::vector<float> screen(1280 * 720 * 3);
static void dot(int x, int y, const float *c, float much) { if (x >= 0 && y >= 0 && x < 1280 && y < 720) for (int k = 0; k < 3; k++) { float &v = screen[(y * 1280 + x) * 3 + k]; v = fminf(1, v + c[k] * much); } }
// A square as two triangles, as the chip draws it
template <class Pixel> static void square(const float (&p)[4][2], Pixel pixel) {
    const int t[2][3] = {{0, 1, 2}, {2, 1, 3}};
    for (auto &i : t) {
        const float *a = p[i[0]], *b = p[i[1]], *c = p[i[2]], area = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
        if (fabsf(area) < .01f) continue;
        for (int y = fmaxf(0, fminf(a[1], fminf(b[1], c[1]))); y <= fminf(719, fmaxf(a[1], fmaxf(b[1], c[1]))); y++)
            for (int x = fmaxf(0, fminf(a[0], fminf(b[0], c[0]))); x <= fminf(1279, fmaxf(a[0], fmaxf(b[0], c[0]))); x++) {
                const float px = x + .5f, py = y + .5f, v = ((px - a[0]) * (c[1] - a[1]) - (py - a[1]) * (c[0] - a[0])) / area, w = ((b[0] - a[0]) * (py - a[1]) - (b[1] - a[1]) * (px - a[0])) / area;
                if (v < 0 || w < 0 || v + w >= 1) continue;
                float much[4] = {};
                much[i[0]] = 1 - v - w, much[i[1]] = v, much[i[2]] = w;
                pixel(x, y, much);
            }
    }
}
int main(int argc, char **argv) {
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : nullptr;
    if (!f) return puts("FAIL no ui.ui"), 1;
    for (int c; (c = fgetc(f)) != EOF;) all.push_back(c);
    fclose(f);
    const uint32_t wide = word(4), high = word(8), sprites = word(12), points = word(36);
    size_t at = points + size_t(wide) * high * 4;
    if (memcmp(&all[at], "VFX4", 4)) return puts("FAIL no effects in it"), 1;
    const uint32_t n = word(at + 4), m = word(at + 8), s = word(at + 12);
    at += 36;
    const auto layers = take<Hits::Layer>(at, n);
    const auto samples = take<Hits::Sample>(at, m);
    const auto sprays = take<Hits::Spray>(at, s);
    std::vector<Surface> surfaces;
    auto read = [&](void *to, size_t bytes) {
        if (at + bytes > all.size()) return false;
        for (size_t i = 0; i < bytes; i += 4, at += 4) {
            uint32_t v = word(at);
            memcpy((char *)to + i, &v, 4);
        }
        return true;
    };
    if (!Surface::load(read, layers, surfaces)) return puts("FAIL damaged surfaces"), 1;
    if (at != all.size()) return puts("FAIL more or less than it says"), 1;
    int seen[Hits::Sets] = {}, most = 0;
    for (const auto &l : layers) if (l.set >= Hits::Sets || l.sprite >= sprites || l.first + l.count > m) return puts("FAIL a damaged layer"), 1; else seen[l.set]++;
    for (int i = 0; i < Hits::Sets; i++) if (!seen[i]) return printf("FAIL nothing for %d\n", i), 1;
    for (const auto &sample : samples)
        if (sample.sprite >= sprites || !std::isfinite(sample.angle) || !std::isfinite(sample.shift[0] + sample.shift[1] + sample.shift[2]))
            return puts("FAIL damaged animation"), 1;
    for (int spell : {int(Hits::Spell), int(Hits::Spell) + 1, int(Hits::Spell) + 2, int(Hits::Spell) + 3, int(Hits::Thaumaturge), int(Hits::Thaumaturge) + 2, int(Hits::Thaumaturge) + 4}) {
        bool moves = false;
        for (const auto &l : layers) if (l.set == unsigned(spell)) {
            const Surface &mesh = surfaces[&l - layers.data()];
            const size_t stride = 3 + 2 * mesh.vertices.size();
            for (size_t j = stride; j < mesh.poses.size(); j += stride)
                if (memcmp(mesh.poses.data(), mesh.poses.data() + j, stride * sizeof(float))) moves = true;
            const auto &first = samples[l.first];
            for (unsigned j = 1; j < l.count; ++j) {
                const auto &v = samples[l.first + j];
                if (first.sprite != v.sprite || v.angle != first.angle || memcmp(first.shift, v.shift, sizeof v.shift)) moves = true;
            }
        }
        if (!moves) return printf("FAIL static spell %d\n", spell), 1;
    }
    unsigned drawn[Hits::Sets] = {};
    for (unsigned i = 0; i < n; ++i) if (!surfaces[i].vertices.empty()) {
        const auto &l = layers[i];
        bool valid = true;
        for (float t = 0; t < l.count - 1; t += .5f) {
            const auto &v = samples[l.first + unsigned(t)];
            surfaces[i].draw(t, v.width, v.height, v.angle,
                [](float x, float y, float z, float *at) { at[0] = x, at[1] = y, at[2] = z * .01f; return true; },
                [&](const Surface::Point (&p)[3]) {
                    drawn[l.set]++;
                    for (auto &q : p) {
                        for (float a : q.at) valid &= std::isfinite(a);
                        for (float u : q.uv) valid &= u >= 0 && u <= 1;
                    }
                });
        }
        if (!valid) return puts("FAIL invalid projected surface"), 1;
    }
    for (int i : {Hits::Spell + 1, Hits::Spell + 3, int(Hits::Thaumaturge), Hits::Thaumaturge + 4})
        if (!drawn[i]) return puts("FAIL missing spell mesh"), 1;
    const float right[3] = {1, 0, 0}, up[3] = {0, 1, 0};
    for (uint32_t sets : {1u << Hits::Large | 1u << Hits::Normal | 1u << Hits::Thrust, 1u << Hits::Critical | 1u << Hits::Kill | 1u << Hits::Thrust, 1u << Hits::Large | 1u << Hits::Kill | 1u << Hits::Blunt, 1u << Hits::Evade}) {
        bool after = false;
        for (float frame = -6; frame <= Hits::Last; frame += .25f) {
            int squares = 0;
            bool good = true;
            const float eye[3] = {0, 0, 5};
            const Hits::Strike hit = {{0, 0, 0}, .7f, frame, sets, 5};
            Hits::pictures(hit, layers.data(), n, samples.data(), right, up, [&](const float (&p)[4][3], uint32_t, float r, float g, float b) { for (auto &c : p) for (float v : c) good = good && fabsf(v) < 8; good = good && std::isfinite(r + g + b); squares++; });
            Hits::lines(hit, sprays.data(), s, eye, [&](const float *a, const float *b, const float *, const float *, const float *, bool) { for (int k = 0; k < 3; k++) good = good && fabsf(a[k]) < 8 && fabsf(b[k]) < 8; squares += 2; });
            if (!good) return printf("FAIL out of bounds at %.2f\n", frame), 1;
            if (frame < 0 && squares) return puts("FAIL light before the hit"), 1;
            if (squares > most) most = squares;
            after = squares;
        }
        if (after) return puts("FAIL light that stays"), 1;
    }
    printf("PASS %u layers, %u samples, %u sprays, at most %d squares for a hit\n", n, m, s, most);
    if (argc < 8) return 0;
    f = fopen(argv[2], "rb");
    std::vector<unsigned char> back(1280 * 720 * 3);
    if (!f || fscanf(f, "P6 1280 720 255") || fgetc(f) == EOF || fread(back.data(), back.size(), 1, f) != 1) return puts("FAIL no such picture"), 1;
    fclose(f);
    const float cx = atof(argv[5]), cy = atof(argv[6]), away = atof(argv[7]), focal = 360 / tanf(.39686f);
    for (int i = 8; i < argc; i++) {
        for (size_t k = 0; k < back.size(); k++) screen[k] = back[k] / 255.f;
        const float eye[3] = {0, .6f, away};
        auto see = [&](const float *p, float *to) { const float z = fmaxf(.4f, away - p[2]); to[0] = cx + p[0] * focal / z, to[1] = cy - p[1] * focal / z; };
        const Hits::Strike hit = {{0, 0, 0}, .5f, float(atof(argv[i])), uint32_t(atoi(argv[4])), 5};
        Hits::pictures(hit, layers.data(), n, samples.data(), right, up, [&](const float (&p)[4][3], uint32_t sprite, float r, float g, float b) {
            float q[4][2]; const float c[3] = {fminf(2, r), fminf(2, g), fminf(2, b)};
            for (int k = 0; k < 4; k++) see(p[k], q[k]);
            const size_t e = word(28) + 20 * sprite + 12;
            const int u = word(e) >> 16, v = word(e) & 65535, w = word(e + 4) >> 16, h = word(e + 4) & 65535;
            square(q, [&](int x, int y, const float *k) {
                const float px = u + (k[1] + k[3]) * w - .5f, py = v + (k[2] + k[3]) * h - .5f;
                const int left = floorf(px), top = floorf(py);
                float t[4] = {}; // Solid, red, green, blue
                for (int i = 0; i < 4; i++) {
                    const int tx = std::min(std::max(left + (i & 1), 0), int(wide) - 1), ty = std::min(std::max(top + (i >> 1), 0), int(high) - 1);
                    const float much = (i & 1 ? px - left : 1 - px + left) * (i >> 1 ? py - top : 1 - py + top);
                    for (int c = 0; c < 4; c++) t[c] += much * all[points + (size_t(ty) * wide + tx) * 4 + c] / 255;
                }
                const float lit[3] = {c[0] * t[1], c[1] * t[2], c[2] * t[3]};
                dot(x, y, lit, t[0]);
            });
        });
        Hits::lines(hit, sprays.data(), s, eye, [&](const float *tail, const float *head, const float *a, const float *b, const float *c, bool ray) {
            for (int side = -1; side < 2; side += 2) {
                float p[4][3], q[4][2];
                for (int k = 0; k < 3; k++) p[0][k] = tail[k] + side * a[k], p[1][k] = tail[k], p[2][k] = head[k] + side * b[k], p[3][k] = head[k];
                for (int k = 0; k < 4; k++) see(p[k], q[k]);
                square(q, [&](int x, int y, const float *k) { dot(x, y, c, k[1] * (ray ? 1 : .15f) + k[3] * (ray ? .1f : 1)); });
            }
        });
        f = fopen((std::string(argv[3]) + "/hit-" + argv[i] + ".ppm").c_str(), "wb");
        if (!f) return puts("FAIL no such folder"), 1;
        fprintf(f, "P6 1280 720 255\n");
        for (float v : screen) fputc(int(v * 255 + .5f), f);
        fclose(f);
    }
}
