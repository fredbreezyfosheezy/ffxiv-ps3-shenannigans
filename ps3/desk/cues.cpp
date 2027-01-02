#include "../cues.h"
#include <cassert>
#include <cstring>

// cues [effects.pcm]
int main(int argc, char **argv) {
    static Cues cues;
    assert(Cues::closing(1) == Cues::Back && Cues::closing(2) == Cues::Accept && Cues::closing(3) == Cues::Menu);
    float l = 0, r = 0;
    cues.play(Cues::Accept), cues.take(), cues.add(l, r); // Without the file it stays silent.
    assert(!l && !r);
    for (int request : {Cues::LockOn, Cues::LockOff}) {
        const auto sound = request == Cues::LockOn ? Cues::Target : Cues::Back;
        cues.clips[sound] = {{16384}, Cues::Rate, 1};
        for (int which : {request, int(sound)}) {
            cues.play(which), cues.play(which);
            const unsigned before = cues.next;
            cues.take();
            assert(cues.next == before + 1 && cues.voices[before].clip == &cues.clips[sound]);
            l = r = 0, cues.add(l, r);
            assert(l == r && fabsf(l - .5f * Cues::gain(sound) * (which == request ? .42f : 1.f)) < 1e-6f);
        }
    }
    // Stereo at half rate. Interpolate between frames and hold the last one until the end.
    cues.clips[Cues::Hurt2] = {{8192, -8192, 16384, -16384}, 24000, 2};
    cues.second = true, cues.character(2), cues.take();
    for (int i = 0; i < 6; i++) {
        l = r = 0, cues.add(l, r);
        const float want = i < 4 ? fminf(.5f, .25f + i * .125f) * Cues::gain(Cues::Hurt2) : 0;
        assert(fabsf(l - want) < 1e-6f && fabsf(r + want) < 1e-6f);
    }
    cues.clips[Cues::Move] = {{0, 16384, -16384}, 43743, 1};
    cues.play(Cues::Move), cues.take();
    l = r = 0, cues.add(l, r);
    assert(l == 0 && r == 0);
    cues.add(l, r);
    assert(l == r && fabsf(l - .5f * Cues::gain(Cues::Move) * 43743 / Cues::Rate) < 1e-6f);
    cues.enabled = false, cues.play(Cues::Hurt2), cues.play(Cues::LockOn), cues.play(Cues::LockOff);
    assert(!cues.pending[0] && !cues.pending[1]);
    cues.enabled = true;
    for (bool second : {false, true}) {
        cues.second = second;
        cues.companion(0), cues.companion(1), cues.companion(2);
        assert(cues.pending[0].exchange(0) == uint64_t(7) << (second ? Cues::Attack : Cues::Attack2));
    }
    cues.beast(0, Cues::Cry), cues.beast(2, Cues::Peck);
    assert(cues.pending[0].exchange(0) == (uint64_t(1) << Cues::Cry | uint64_t(1) << Cues::Peck));
    for (unsigned body = 4; body <= 6; body++) {
        for (int sound = Cues::Cry; sound <= Cues::Fall; sound++) cues.beast(body, Cues::Sound(sound));
        assert(cues.pending[0].exchange(0) == uint64_t(15) << (Cues::Puk + 4 * (body - 4)));
    }
    for (int i = 0; i < Cues::Total; i++) cues.play(i);
    assert(cues.pending[0] == ~uint64_t(0) && cues.pending[1] == (uint64_t(1) << (Cues::Total - 64)) - 1);
    cues.take();
    if (argc > 1) {
        FILE *file = fopen(argv[1], "rb");
        assert(file && cues.load(file) && fgetc(file) == EOF);
        fclose(file);
        for (int i = 0; i < Cues::Total; i++) {
            for (Cues::Voice &v : cues.voices) v = {};
            if (i == Cues::Chant) {
                cues.chant(true), cues.take();
                auto &voice = cues.voices[(cues.next - 1) % Cues::Voices];
                assert(voice.clip == &cues.clips[i]);
                cues.chant(false), cues.take();
                assert(!voice.clip);
                cues.chant(true);
            } else cues.play(i);
            cues.take();
            float peak = 0;
            size_t n = 0;
            for (; cues.voices[(cues.next - 1) % Cues::Voices].clip; n++) l = r = 0, cues.add(l, r), peak = fmaxf(peak, fmaxf(fabsf(l), fabsf(r)));
            const Cues::Clip &c = cues.clips[i];
            assert(n == 1 + (uint64_t(c.samples.size() / c.channels) * Cues::Rate + c.rate - 1) / c.rate);
            const float seconds = float(c.samples.size() / c.channels) / c.rate;
            printf("%2d %6.2f s peak %.3f\n", i, seconds, peak);
            assert(peak > .01f && fabsf(n / 48000.f - seconds) < .02f * seconds + .001f);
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
