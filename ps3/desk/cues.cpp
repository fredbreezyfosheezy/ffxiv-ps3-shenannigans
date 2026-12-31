#include "../cues.h"
#include <cassert>
#include <cstring>

int main(int argc, char **argv) {
    Cues cues;
    assert(!cues.step(true, 0, 0, 0, .03f));
    assert(!cues.step(true, 0, 0, 1, .03f));
    assert(cues.step(true, .3f, 0, 0, .03f));
    assert(!cues.step(true, .6f, 0, 1, .03f));
    assert(cues.step(true, .9f, 0, 1, .15f));
    assert(!cues.step(true, 100, 0, 0, .2f));
    assert(!cues.step(false, 101, 0, 1, .2f));
    for (int fps : {30, 60, 120}) {
        Cues walk;
        const float dt = 1.f / fps;
        int steps = 0;
        for (int i = 0; i < fps * 4; i++) {
            const bool planted = i % (fps / 2) >= 3;
            if (walk.step(true, i * dt * 2, 0, (i / (fps / 2)) % 2, dt, planted ? .9f : 0.f)) {
                assert(planted);
                steps++;
            }
        }
        assert(steps == 7);
    }
    cues.prepare();
    float ring[2 * Cues::Blocks * Cues::Block] = {};
    for (int i = 0; i < Cues::Count; i++) {
        memset(ring, 0, sizeof ring);
        cues.mix(ring, 29, Cues::Sound(i));
        float peak = 0;
        for (unsigned j = 0; j < sizeof ring / sizeof *ring; j += 2) {
            assert(isfinite(ring[j]) && ring[j] == ring[j + 1]);
            if (j >= 2 * 21 * Cues::Block && j < 2 * 31 * Cues::Block) assert(!ring[j]);
            peak = fmaxf(peak, fabsf(ring[j]));
        }
        assert(peak > .02f && peak < .16f);
        assert(!cues.waves[i][0] && !cues.waves[i][Cues::Samples - 1]);
    }
    assert(Cues::closing(0) == Cues::Close && Cues::closing(2) == Cues::Accept);
    for (int i = Cues::Effects; i < Cues::Total; i++) {
        memset(ring, 0, sizeof ring);
        cues.mix(ring, 29, Cues::Sound(i));
        float peak = 0;
        for (float v : ring) peak = fmaxf(peak, fabsf(v));
        assert(peak > .02f && peak < .16f);
    }
    for (int i = 0; i < 20; i++) cues.mix(ring, 0, Cues::Accept);
    for (float v : ring) assert(fabsf(v) <= .65f);
    memset(ring, 0, sizeof ring);
    cues.enabled = false;
    cues.mix(ring, 0, Cues::Accept);
    for (float v : ring) assert(!v);
    if (argc > 1) {
        FILE *file = fopen(argv[1], "rb");
        assert(file && cues.load(file));
        fclose(file);
        cues.enabled = true;
        for (auto &voice : cues.voices) {
            for (unsigned stride : {2u, 4u, 7u, 18u}) {
                unsigned reading = 29, played = 0;
                voice.offset = 0, voice.next = 31;
                memset(ring, 0, sizeof ring);
                for (int tick = 0; played < voice.pcm.size(); tick++) {
                    assert(tick < 300);
                    cues.feed(ring, reading, voice);
                    for (unsigned j = 0; j < stride; j++) {
                        for (unsigned k = 0; k < Cues::Block; k++) {
                            const unsigned i = 2 * (reading * Cues::Block + k);
                            const float expected = (tick || j >= 2) && played < voice.pcm.size() ? voice.pcm[played++] * (.18f / 32768) : 0;
                            assert(ring[i] == expected && ring[i + 1] == expected);
                            ring[i] = ring[i + 1] = 0;
                        }
                        reading = (reading + 1) % Cues::Blocks;
                    }
                }
            }
        }
    }
    for (int hz = 30; hz <= 120; hz *= 2) {
        DamageGauge gauge;
        gauge.update(1, 0);
        gauge.update(.4f, 0);
        for (int i = 0; i < hz; i++) {
            gauge.update(.4f, 1.f / hz);
            if (i < hz / 10) assert(gauge.high == 1);
        }
        assert(gauge.high >= .4f && gauge.high < .401f);
        gauge.update(.8f, 0);
        assert(gauge.high == .8f);
    }
}
