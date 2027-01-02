#pragma once
// The light of a hit, as the game puts it together: one strength, one kind of attack and one result, all at once. tools/particles.py
// takes them out of data/15/D9/00/00.DAT. Nothing here draws or knows of the PS3: it hands over corners in the world.
// What was read and what was judged by eye stands in docs/battle.md.
#include <math.h>
#include <stdint.h>

namespace Hits {
    enum Set { Large = 5, Critical, Normal, Kill, Thrust, Blunt, Evade, Cut, Spell, Thaumaturge = Spell + 5, Sets = Thaumaturge + 5 }; // Five lancer actions, shared hits, then both magic classes in particles.py
    enum Where { Self, Facing, Standing }; // On him; on the one hit, turned to the eye; on the one hit, as it stands in the world
    struct Layer { uint32_t set, sprite, first, count; float start, where, turn[3]; };
    struct Sample { float rgba[4], width, height, shift[3], angle; uint32_t sprite; };
    // Lines that fly apart. Steps are what the game counts in, and there are Steps of them in a frame.
    struct Spray { uint32_t set, count, up; float start, life, speed, vary, fall, drag, trail, wide[2], from[4], to[3]; };
    static_assert(sizeof(Layer) == 36 && sizeof(Sample) == 44 && sizeof(Spray) == 76, "particles.py says otherwise");

    struct Strike { float at[3], yaw, frame; uint32_t sets, seed; float round = 0, grown = 1; }; // yaw: where the blow came from. frame: 30 a second, below 0 while it waits. round, grown: of the body, for spellfit.h
    static const float Last = 30;
    static const float Steps = 2; // 60 a second, as the client counts
    // By eye, after 348.1 to 348.4 s of the recording: how many steps of their way the lines have done in one of their age, and how
    // wide a ray and a spark of width 1 are.
    static const float Rush = 3, Ray = .035f, Spark = .011f;

    inline float chance(uint32_t &s) { s ^= s << 13, s ^= s >> 17, s ^= s << 5; return (s >> 8) / 16777216.f; }

    // picture(corners, sprite, red, green, blue) and line(corners, colours of the two ends): light that is added.
    template <class Picture> void pictures(const Strike &hit, const Layer *layers, uint32_t count, const Sample *samples, const float *right, const float *up, Picture picture) {
        for (uint32_t i = 0; i < count; i++) {
            const Layer &l = layers[i];
            if (l.set < Large || l.set >= Spell || !(hit.sets >> l.set & 1)) continue;
            const float frame = (hit.frame - l.start) * 2;
            if (frame < 0 || frame >= l.count - 1) continue;
            const Sample &a = samples[l.first + uint32_t(frame)], &b = samples[l.first + uint32_t(frame) + 1];
            const float blend = frame - floorf(frame);
            auto between = [blend](float x, float y) { return x + (y - x) * blend; };
            const float solid = fmaxf(0, between(a.rgba[3], b.rgba[3]));
            // The rings are three metres across at a scale of one, everything else is one.
            const float size = l.where == Standing && l.set != Thrust ? 1.5f : .5f;
            float x[3], y[3];
            if (l.where == Standing) {
                const float cx = cosf(l.turn[0]), sx = sinf(l.turn[0]), cy = cosf(l.turn[1]), sy = sinf(l.turn[1]), cz = cosf(l.turn[2]), sz = sinf(l.turn[2]);
                const float u[3] = {cy * cz, sx * sy * cz + cx * sz, sx * sz - cx * sy * cz}, v[3] = {-cy * sz, cx * cz - sx * sy * sz, cx * sy * sz + sx * cz};
                const float c = cosf(hit.yaw), s = sinf(hit.yaw);
                x[0] = c * u[0] + s * u[2], x[1] = u[1], x[2] = c * u[2] - s * u[0];
                y[0] = c * v[0] + s * v[2], y[1] = v[1], y[2] = c * v[2] - s * v[0];
            } else for (int k = 0; k < 3; k++) x[k] = right[k], y[k] = up[k];
            const float w = size * fabsf(between(a.width, b.width)), h = size * fabsf(between(a.height, b.height));
            float at[4][3];
            for (int k = 0; k < 4; k++) for (int c = 0; c < 3; c++) at[k][c] = hit.at[c] + (k & 1 ? w : -w) * x[c] + (k & 2 ? -h : h) * y[c];
            picture(at, l.sprite, solid * between(a.rgba[0], b.rgba[0]), solid * between(a.rgba[1], b.rgba[1]), solid * between(a.rgba[2], b.rgba[2]));
        }
    }
    template <class Line> void lines(const Strike &hit, const Spray *sprays, uint32_t count, const float *eye, Line line) {
        for (uint32_t i = 0; i < count; i++) {
            const Spray &p = sprays[i];
            const float step = (hit.frame - p.start) * Steps;
            if (!(hit.sets >> p.set & 1) || step <= 0 || step >= p.life) continue;
            uint32_t seed = (hit.seed + 1) * 2654435761u ^ (i + 1) * 40503u;
            if (!seed) seed = 1;
            // A ray keeps its first colour longer than a spark, as the recording shows it.
            const bool ray = p.wide[1] > 1;
            const float past = step / p.life, age = ray ? past * past * past : past, left = 1 - past, solid = ray ? .7f * p.from[3] * left * left : fminf(1, p.from[3] * left);
            float colour[3], one[3];
            for (int c = 0; c < 3; c++) colour[c] = solid * (p.from[c] + (p.to[c] - p.from[c]) * age);
            for (uint32_t n = 0; n < p.count; n++) {
                float high = 2 * chance(seed) - 1;
                if (p.up) high = fabsf(high);
                const float turn = 6.2831853f * chance(seed), flat = sqrtf(fmaxf(0, 1 - high * high)), way[3] = {flat * cosf(turn), high, flat * sinf(turn)};
                const float far = (p.speed + p.vary * (2 * chance(seed) - 1)) / (1 - p.drag);
                auto place = [&](float t, float *to) {
                    const float gone = far * (1 - powf(p.drag, t * Rush));
                    for (int c = 0; c < 3; c++) to[c] = hit.at[c] + way[c] * gone;
                    to[1] += .5f * p.fall * t * t;
                };
                float tail[3], head[3], look[3], side[3];
                place(fmaxf(0, step - p.trail), tail), place(step, head);
                for (int c = 0; c < 3; c++) look[c] = eye[c] - head[c];
                for (int c = 0; c < 3; c++) side[c] = (head[(c + 1) % 3] - tail[(c + 1) % 3]) * look[(c + 2) % 3] - (head[(c + 2) % 3] - tail[(c + 2) % 3]) * look[(c + 1) % 3];
                const float long_ = sqrtf(side[0] * side[0] + side[1] * side[1] + side[2] * side[2]);
                if (long_ < .0001f) continue;
                // Few rays stand out there, though the file asks for 24.
                const float strong = ray ? chance(seed) : 1;
                for (int c = 0; c < 3; c++) one[c] = colour[c] * strong * strong;
                float along = 0; // A line stays a line when it is hardly longer than it is wide.
                for (int c = 0; c < 3; c++) along += (head[c] - tail[c]) * (head[c] - tail[c]);
                const float thick = fminf(ray ? Ray : Spark, .2f * sqrtf(along) / p.wide[1]);
                float a[3], b[3];
                for (int c = 0; c < 3; c++) a[c] = side[c] / long_ * p.wide[0] * thick * .5f, b[c] = side[c] / long_ * p.wide[1] * thick * .5f;
                line(tail, head, a, b, one, ray);
            }
        }
    }
}
