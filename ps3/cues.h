#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <atomic>
#include <vector>

// Every sound effect by name, and what mixes them. The game asks with play() from its own thread, sound.h feeds the speaker.
// Move and Accept may come from Fred’s local WAVs. The rest come from the install.
struct Cues {
    // In the order of tools/sound.py.
    enum Sound { Move, Accept, Back, Target, Menu,
                 Cast, Hit = Cast + 5, Walk = Hit + 4, Run = Walk + 10, // Cast and Hit: in the order of the skills in battle.h
                 Swing = Run + 10, Reverse, Impact, Cry, Call, Bite, Peck, Pain, Fall,
                 Attack, AttackOther, Hurt, Attack2, AttackOther2, Hurt2, Puk, Yarzon = Puk + 4, Buzzard = Yarzon + 4, Refused = Buzzard + 4, Reward,
                 SwordCast, SwordHit = SwordCast + 5, SwordSwing = SwordHit + 3, SwordReverse, SwordImpact,
                 Spell, CaneSwing = Spell + 5, CaneImpact, Guard, Bomb, Chant = Bomb + 16, Thunder, ScepterSwing = Thunder + 5, ScepterImpact, Total };
    // Two extra request bits let the mixer play existing clips quietly without changing the pack or the usual menu volume.
    enum { LockOn = Total, LockOff };
    static_assert(Total == 106 && LockOff < 128, "sound.py says otherwise");
    enum { Voices = 12, Rate = 48000 };
    bool enabled = true, second = false;
    std::atomic<uint64_t> pending[2] = {}; // One bit each. Movement, a menu press and a hit can arrive in the same block.
    void play(int sound) { if (enabled) pending[sound >> 6].fetch_or(uint64_t(1) << (sound & 63)); }
    std::atomic<bool> chanting{false};
    void chant(bool on) {
        chanting.store(on && enabled);
        if (on) play(Chant);
    }
    void beast(unsigned body, Sound sound) {
        if (body < 3) return play(sound);
        if ((body < 4 || body > 6) && (body < 10 || body > 13)) return;
        // Each new beast shares a call and a strike between its two ordinary attacks.
        const int offset = sound <= Call ? 0 : sound <= Peck ? 1 : sound == Pain ? 2 : 3;
        play((body >= 10 ? Bomb + 4 * (body - 10) : Puk + 4 * (body - 4)) + offset);
    }
    void companion(int offset) { play((second ? Attack : Attack2) + offset); }
    void character(int offset) { play((second ? Attack2 : Attack) + offset); }
    static Sound closing(unsigned choice) { return choice == 2 ? Accept : choice == 3 ? Menu : Back; }
    static float gain(int sound) { return sound == Guard ? .78f : sound >= Walk && sound < Swing ? .34f : sound >= Cast ? .5f : .65f; }

    struct Clip { std::vector<int16_t> samples; uint32_t rate = 0, channels = 0; } clips[Total];
    static bool word(FILE *f, uint32_t &to) {
        unsigned char b[4];
        if (fread(b, 1, 4, f) != 4) return false;
        to = uint32_t(b[0]) << 24 | b[1] << 16 | b[2] << 8 | b[3];
        return true;
    }
    bool load(FILE *f) { // effects.pcm. All of it or nothing.
        char magic[4];
        bool good = fread(magic, 1, 4, f) == 4 && !memcmp(magic, "SFX4", 4);
        for (Clip &c : clips) {
            // Earlier SFX4 packs end after the buzzard. Keep their battle sounds.
            if (good && &c == &clips[Refused]) {
                const int byte = fgetc(f);
                if (byte == EOF && feof(f)) {
                    clips[Refused] = clips[Back], clips[Reward] = clips[Accept];
                    for (int i = 0; i < 3; i++) clips[SwordSwing + i] = clips[Swing + i];
                    return true;
                }
                if (byte != EOF) ungetc(byte, f);
            }
            // And those from before the gladiator end here. He gets by with the sounds of a spear, and his skills are silent.
            if (good && &c == &clips[SwordCast]) {
                const int byte = fgetc(f);
                if (byte == EOF && feof(f)) {
                    for (int i = 0; i < 3; i++) clips[SwordSwing + i] = clips[Swing + i];
                    return true;
                }
                if (byte != EOF) ungetc(byte, f);
            }
            if (good && (&c == &clips[Spell] || &c == &clips[Guard] || &c == &clips[Bomb] || &c == &clips[Chant])) {
                const int byte = fgetc(f);
                if (byte == EOF && feof(f)) return true;
                if (byte != EOF) ungetc(byte, f);
            }
            uint32_t count;
            good = good && word(f, c.rate) && word(f, c.channels) && word(f, count) && c.rate >= 8000 && c.rate <= 96000 && (c.channels == 1 || c.channels == 2) && count && count <= 262144 && count % c.channels == 0;
            if (!good) break;
            c.samples.resize(count);
            good = fread(c.samples.data(), 2, count, f) == count;
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            for (int16_t &s : c.samples) s = int16_t(__builtin_bswap16(uint16_t(s)));
#endif
        }
        if (!good) for (Clip &c : clips) c.samples.clear();
        return good;
    }
    // The rest belongs to the thread that mixes.
    struct Voice { const Clip *clip = nullptr; uint32_t position = 0; float gain = 0; uint32_t phase = 0; } voices[Voices];
    unsigned next = 0;
    void take() { // Starts what was asked for since the last block
        for (int part = 0; part < 2; part++) for (uint64_t bits = pending[part].exchange(0); bits; bits &= bits - 1) {
            const int request = 64 * part + __builtin_ctzll(bits);
            const int i = request == LockOn ? Target : request == LockOff ? Back : request;
            if (i < Total && !clips[i].samples.empty()) {
                const float level = gain(i) * (request == i ? 1.f : .42f);
                voices[next++ % Voices] = {&clips[i], 0, level / 32768};
            }
        }
        if (!chanting.load()) for (Voice &v : voices) if (v.clip == &clips[Chant]) v.clip = nullptr;
    }
    void add(float &l, float &r) { // One moment at 48 kHz
        for (Voice &v : voices) if (v.clip) {
            const Clip &c = *v.clip;
            const size_t i = v.position;
            if (i >= c.samples.size()) { v.clip = nullptr; continue; }
            // Even the cursor and cancel clicks have different rates. Repeating whole samples adds a buzz.
            const size_t j = i + c.channels < c.samples.size() ? i + c.channels : i;
            const float mix = v.phase * (1.f / Rate);
            auto sample = [&](unsigned channel) {
                const float first = c.samples[i + channel];
                return (first + (c.samples[j + channel] - first) * mix) * v.gain;
            };
            const float left = sample(0);
            l += left, r += c.channels == 1 ? left : sample(1);
            v.phase += c.rate;
            while (v.phase >= Rate) v.phase -= Rate, v.position += c.channels;
        }
    }
};

struct DamageGauge {
    float high = 0, hold = 0, last = -1;
    void update(float value, float dt, bool reset = false) {
        if (reset || last < 0 || value > last) high = value, hold = 0;
        else if (value < last) hold = .12f;
        else if (hold > 0) hold -= dt;
        else high = value + (high - value) * expf(-10 * dt);
        last = value;
    }
};
