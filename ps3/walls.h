#pragma once
// What one bumps into: the game's own collision, as tools/walls.cpp writes it. He walks on these triangles, floors that lie over
// each other included, and slides along them, and the eye behind him does not go through what one can see.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <vector>
#include <ppu-types.h>

struct Walls {
    struct Head { char magic[4]; u32 corners, triangles, wide, deep, entries; f32 square, x, z; u32 spare[7]; } head;
    static_assert(sizeof(Head) == 64, "walls.cpp says otherwise");
    static constexpr f32 Steep = .62f, Up = .55f, Down = .7f, Knee = .5f; // How much of a floor faces up; how high a step he takes up and down; what is lower than his knee is a step
    std::vector<f32> corners;
    std::vector<u32> index, begins, entries;
    explicit operator bool() const { return !entries.empty(); }
    void close() { corners.clear(), index.clear(), begins.clear(), entries.clear(), kept.clear(); }

    bool open(const char *path) {
        close();
        FILE *f = fopen(path, "rb");
        if (!f) return false;
        bool good = fread(&head, sizeof head, 1, f) == 1 && !memcmp(head.magic, "XZW1", 4) && head.corners < 1u << 22 && head.triangles < 1u << 22 && head.wide < 4096 && head.deep < 4096 && head.entries < 1u << 23 && head.square > 0;
        if (good) {
            corners.resize(head.corners * 3), index.resize(head.triangles * 3), begins.resize(head.wide * head.deep + 1), entries.resize(head.entries);
            good = fread(corners.data(), 4, corners.size(), f) == corners.size() && fread(index.data(), 4, index.size(), f) == index.size() && fread(begins.data(), 4, begins.size(), f) == begins.size() && fread(entries.data(), 4, entries.size(), f) == entries.size();
        }
        fclose(f);
        for (size_t i = 0; good && i < index.size(); i++) good = (index[i] & ~Curtain) < head.corners;
        for (size_t i = 0; good && i < entries.size(); i++) good = entries[i] < head.triangles;
        for (size_t i = 0; good && i + 1 < begins.size(); i++) good = begins[i] <= begins[i + 1] && begins[i + 1] <= head.entries;
        if (!good) close();
        return good;
    }

    // Those in the squares that a part of the ground reaches. Some may come more than once.
    template <class Do> void each(f32 x0, f32 z0, f32 x1, f32 z1, Do what) const {
        if (entries.empty()) return;
        const int ax = std::max(0, int(floorf((x0 - head.x) / head.square))), bx = std::min(int(head.wide) - 1, int(floorf((x1 - head.x) / head.square)));
        const int az = std::max(0, int(floorf((z0 - head.z) / head.square))), bz = std::min(int(head.deep) - 1, int(floorf((z1 - head.z) / head.square)));
        for (int z = az; z <= bz; z++) for (int x = ax; x <= bx; x++) for (u32 i = begins[z * head.wide + x], end = begins[z * head.wide + x + 1]; i < end; i++) {
            const u32 *t = &index[3 * entries[i]];
            what(&corners[3 * t[0]], &corners[3 * t[1]], &corners[3 * (t[2] & ~Curtain)], (t[2] & Curtain) != 0);
        }
    }
    // The highest floor at a place that lies no more than `up` over and `down` under a height.
    bool floor(f32 x, f32 z, f32 from, f32 up, f32 down, f32 &y) const {
        f32 best = -1e9f;
        each(x, z, x, z, [&](const f32 *a, const f32 *b, const f32 *c, bool) {
            const f32 ux = b[0] - a[0], uz = b[2] - a[2], vx = c[0] - a[0], vz = c[2] - a[2], flat = ux * vz - uz * vx, px = x - a[0], pz = z - a[2];
            const f32 s = px * vz - pz * vx, t = ux * pz - uz * px, sign = flat < 0 ? -1 : 1, most = flat * sign, rim = most * 1e-3f; // The rim closes the seams between triangles.
            if (most < 1e-7f || s * sign < -rim || t * sign < -rim || (s + t) * sign > most + rim) return;
            const f32 uy = b[1] - a[1], vy = c[1] - a[1], h = a[1] + (s * uy + t * vy) / flat;
            if (h <= best || h > from + up || h < from - down) return;
            const f32 nx = uy * vz - uz * vy, nz = ux * vy - uy * vx;
            if (most * most > Steep * Steep * (nx * nx + flat * flat + nz * nz)) best = h;
        });
        y = best;
        return best > -1e8f;
    }
    // The same for somebody's feet: where there is a crack between two floors, what lies next to it counts.
    bool stand(f32 x, f32 z, f32 from, f32 &y) const {
        if (floor(x, z, from, Up, Down, y)) return true;
        for (int i = 0; i < 4; i++) if (floor(x + (i == 0) * .09f - (i == 1) * .09f, z + (i == 2) * .09f - (i == 3) * .09f, from, Up, Down, y)) return true;
        return false;
    }

    // Around him there are always the same few triangles, so they are kept at hand.
    struct Face { f32 a[3], u[3], v[3], low[3], high[3]; };
    std::vector<Face> kept;
    f32 middle[3] = {1e9f, 0, 0};
    void gather(const f32 *at) {
        static constexpr f32 Around = 2, Over = 3; // Metres, and he may go one of them before it is done again.
        if (fabsf(at[0] - middle[0]) < 1 && fabsf(at[1] - middle[1]) < 1 && fabsf(at[2] - middle[2]) < 1 && !kept.empty()) return;
        memcpy(middle, at, sizeof middle), kept.clear();
        each(at[0] - Around, at[2] - Around, at[0] + Around, at[2] + Around, [&](const f32 *a, const f32 *b, const f32 *c, bool) {
            Face f;
            for (int k = 0; k < 3; k++) {
                f.a[k] = a[k], f.u[k] = b[k] - a[k], f.v[k] = c[k] - a[k], f.low[k] = fminf(a[k], fminf(b[k], c[k])), f.high[k] = fmaxf(a[k], fmaxf(b[k], c[k]));
                const f32 room = k == 1 ? Over : Around;
                if (f.low[k] > at[k] + room || f.high[k] < at[k] - room) return;
            }
            kept.push_back(f);
        });
    }
    // The point of a triangle that is nearest to p.
    static void nearest(const Face &f, const f32 *p, f32 *to) {
        const f32 d[3] = {p[0] - f.a[0], p[1] - f.a[1], p[2] - f.a[2]};
        auto dot = [](const f32 *a, const f32 *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
        const f32 uu = dot(f.u, f.u), uv = dot(f.u, f.v), vv = dot(f.v, f.v), du = dot(d, f.u), dv = dot(d, f.v), det = uu * vv - uv * uv;
        f32 s = du * vv - dv * uv, t = dv * uu - du * uv;
        if (det > 1e-12f && s >= 0 && t >= 0 && s + t <= det) s /= det, t /= det;
        else { // On one of its edges
            auto held = [](f32 v) { return fmaxf(0, fminf(1, v)); };
            const f32 w[3] = {f.v[0] - f.u[0], f.v[1] - f.u[1], f.v[2] - f.u[2]}, e[3] = {d[0] - f.u[0], d[1] - f.u[1], d[2] - f.u[2]};
            const f32 a = held(du / fmaxf(uu, 1e-12f)), b = held(dv / fmaxf(vv, 1e-12f)), c = held(dot(e, w) / fmaxf(dot(w, w), 1e-12f));
            const f32 at[3][2] = {{a, 0}, {0, b}, {1 - c, c}};
            f32 best = 1e30f;
            for (const auto &k : at) {
                f32 far = 0;
                for (int i = 0; i < 3; i++) { const f32 v = d[i] - f.u[i] * k[0] - f.v[i] * k[1]; far += v * v; }
                if (far < best) best = far, s = k[0], t = k[1];
            }
        }
        for (int i = 0; i < 3; i++) to[i] = f.a[i] + f.u[i] * s + f.v[i] * t;
    }
    // Pushes somebody, who is so wide and stands so high over his feet, out of what he is in, to the side only. Call gather() before.
    // False if there is no room for him.
    bool push(f32 *at, f32 r, f32 tall) const {
        f32 heights[4];
        int many = 0;
        const f32 low = Knee + r, high = fmaxf(low, tall - r);
        for (f32 h = low; many < 3 && h < high - .01f; h += fmaxf(2 * r, (high - low) / 3)) heights[many++] = h;
        heights[many++] = high;
        for (int turn = 0; turn < 4; turn++) {
            f32 worst = 0;
            for (const Face &f : kept) {
                if (f.low[0] > at[0] + r || f.high[0] < at[0] - r || f.low[2] > at[2] + r || f.high[2] < at[2] - r || f.low[1] > at[1] + tall || f.high[1] < at[1] + Knee) continue;
                for (int i = 0; i < many; i++) {
                    const f32 c[3] = {at[0], at[1] + heights[i], at[2]};
                    f32 q[3];
                    nearest(f, c, q);
                    const f32 d[3] = {c[0] - q[0], c[1] - q[1], c[2] - q[2]}, side = d[0] * d[0] + d[2] * d[2], room = r * r - d[1] * d[1];
                    if (room <= 0 || side >= room) continue;
                    f32 x = d[0], z = d[2], n = sqrtf(side);
                    if (n < 1e-4f) { // Right in it: out along the way it faces.
                        x = f.u[1] * f.v[2] - f.u[2] * f.v[1], z = f.u[0] * f.v[1] - f.u[1] * f.v[0], n = sqrtf(x * x + z * z);
                        const f32 lies = fabsf(f.u[2] * f.v[0] - f.u[0] * f.v[2]);
                        if (n < 1e-6f || lies > 3 * n) continue; // A ceiling or a floor does not push to the side.
                    }
                    const f32 much = sqrtf(room) - sqrtf(side);
                    at[0] += x / n * much, at[2] += z / n * much, worst = fmaxf(worst, much);
                }
            }
            if (worst < .004f) return true;
            if (turn == 3) return worst < .05f;
        }
        return true;
    }
    // How far one sees from a place along a way of length 1, up to `far`.
    f32 see(const f32 *from, const f32 *way, f32 far) const {
        const f32 x = from[0] + way[0] * far, z = from[2] + way[2] * far;
        each(fminf(from[0], x), fminf(from[2], z), fmaxf(from[0], x), fmaxf(from[2], z), [&](const f32 *a, const f32 *b, const f32 *c, bool curtain) {
            if (curtain) return;
            const f32 u[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, v[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
            const f32 p[3] = {way[1] * v[2] - way[2] * v[1], way[2] * v[0] - way[0] * v[2], way[0] * v[1] - way[1] * v[0]}, det = u[0] * p[0] + u[1] * p[1] + u[2] * p[2];
            if (fabsf(det) < 1e-9f) return;
            const f32 s[3] = {from[0] - a[0], from[1] - a[1], from[2] - a[2]}, one = 1 / det, k = (s[0] * p[0] + s[1] * p[1] + s[2] * p[2]) * one;
            if (k < 0 || k > 1) return;
            const f32 q[3] = {s[1] * u[2] - s[2] * u[1], s[2] * u[0] - s[0] * u[2], s[0] * u[1] - s[1] * u[0]}, l = (way[0] * q[0] + way[1] * q[1] + way[2] * q[2]) * one;
            if (l < 0 || k + l > 1) return;
            const f32 t = (v[0] * q[0] + v[1] * q[1] + v[2] * q[2]) * one;
            if (t > 0 && t < far) far = t;
        });
        return far;
    }
    enum : u32 { Curtain = 1u << 31 };
};
