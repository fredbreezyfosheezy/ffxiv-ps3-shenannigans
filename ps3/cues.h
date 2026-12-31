#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <vector>
#ifdef VIEWER_AUDIO
#include <sysmodule/sysmodule.h>
#include <audio/audio.h>
#endif

// Read local effects once. Only interface cues have a synthesized fallback.
struct Cues {
    enum Sound { Move, Accept, Back, Target, Menu, Count,
                 Stone = Count, StoneOther, Grass, GrassOther, Swing, Reverse, Impact,
                 Cry, Call, Bite, Peck, Pain, Fall, Attack, AttackOther, Hurt, Attack2, AttackOther2, Hurt2, Effects, Close = Effects, Use, Blocked, Ready, Total };
    enum { Block = 256, Blocks = 32, Samples = Block * 22 };
    float waves[Count + Total - Effects][Samples] = {};
    bool enabled = true;
    static Sound closing(unsigned choice) {
        const Sound options[] = {Close, Back, Accept, Menu};
        return options[choice % 4];
    }
    bool second = false;
    void character(int offset) { play(Sound((second ? Attack2 : Attack) + offset)); }

    float lastX = 0, lastZ = 0, distance = 0, delay = 0;
    int foot = -1;
    bool moving = false, alternate = false;
    bool step(bool active, float x, float z, int lower, float dt, float weight = 1) {
        const float travel = hypotf(x - lastX, z - lastZ);
        lastX = x, lastZ = z;
        if (!active || !moving || travel > 1.5f) {
            moving = active, distance = delay = 0, foot = lower;
            return false;
        }
        distance += travel;
        delay -= dt;
        if (travel < .001f) {
            distance = 0, foot = lower;
            return false;
        }
        if (delay > 0 || distance < .12f || ((lower == foot || weight < .18f) && distance < 1.65f)) return false;
        distance = 0, foot = lower, delay = .16f, alternate = !alternate;
        return true;
    }
    struct Voice {
        std::vector<int16_t> pcm;
        float gain = 1;
        unsigned offset = 0, next = 0;
    } voices[Effects];
    bool load(FILE *file) {
        unsigned char tail[4 + Effects * 4];
        if (fseek(file, -long(sizeof tail), SEEK_END) || fread(tail, 1, sizeof tail, file) != sizeof tail ||
            tail[0] != 'S' || tail[1] != 'F' || tail[2] != 'X' || tail[3] != '2') return false;
        unsigned sizes[Effects], bytes = sizeof tail;
        for (unsigned i = 0; i < Effects; i++) {
            const unsigned char *p = tail + 4 + 4 * i;
            sizes[i] = (unsigned(p[0]) << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
            if (!sizes[i] || sizes[i] > 144000) return false;
            bytes += sizes[i] * 2;
        }
        if (fseek(file, -long(bytes), SEEK_END)) return false;
        for (unsigned i = 0; i < Effects; i++) {
            Voice &v = voices[i];
            v.pcm.resize(sizes[i]);
            if (fread(v.pcm.data(), 2, sizes[i], file) != sizes[i]) {
                for (Voice &other : voices) other.pcm.clear();
                return false;
            }
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            for (int16_t &sample : v.pcm) sample = int16_t(__builtin_bswap16(uint16_t(sample)));
#endif
            v.offset = sizes[i];
        }
        return true;
    }
    // Queue only the unwritten tail of each voice, keeping two blocks clear of the reader.
    void feed(float *ring, unsigned reading, Voice &v) {
        if (!enabled) v.offset = v.pcm.size();
        while (v.offset < v.pcm.size()) {
            const unsigned ahead = (v.next + Blocks - reading) % Blocks;
            if (ahead >= 24) break;
            if (ahead < 2) { v.next = (reading + 2) % Blocks; continue; }
            for (unsigned i = 0; i < Block && v.offset < v.pcm.size(); i++) {
                const float value = v.pcm[v.offset++] * (.18f / 32768) * v.gain;
                float *out = ring + 2 * (v.next * Block + i);
                out[0] = out[1] = fmaxf(-.65f, fminf(.65f, out[0] + value));
            }
            v.next = (v.next + 1) % Blocks;
        }
    }
    void prepare() {
        struct Shape { float hz, sweep, decay, gain; };
        const Shape sounds[] = {{1420,-520,190,.085f}, {870,520,43,.115f}, {720,-510,59,.105f},
                                {1160,190,62,.09f}, {960,400,50,.1f},
                                {1080,-780,31,.09f}, {580,840,48,.09f}, {250,-90,50,.10f}, {1630,-60,38,.065f}};
        for (int k = 0; k < Count + Total - Effects; k++) {
            const Shape s = sounds[k];
            for (int i = 0; i < Samples; i++) {
                const float t = i / 48000.f, phase = 6.2831853f * t * (s.hz + 4 * s.sweep * t);
                const float envelope = s.gain * fminf(1, i / 70.f) * fminf(1, (Samples - 1 - i) / 600.f) * expf(-s.decay * t);
                waves[k][i] = envelope * (sinf(phase) + .28f * sinf(2.39f * phase));
            }
        }
    }
    // Leave two blocks for the reader. A port consumes and clears its blocks.
    void mix(float *ring, unsigned reading, Sound sound) const {
        if (!enabled || (sound >= Count && sound < Effects)) return;
        const int shape = sound < Count ? int(sound) : Count + sound - Effects;
        for (int i = 0; i < Samples; i++) {
            const unsigned at = ((reading + 2) * Block + i) % (Blocks * Block);
            for (int c = 0; c < 2; c++) {
                float &v = ring[2 * at + c];
                v = fmaxf(-.65f, fminf(.65f, v + waves[shape][i]));
            }
        }
    }
#ifdef VIEWER_AUDIO
    audioPortConfig config = {};
    u32 port = 0;
    bool loaded = false, initialized = false, opened = false, running = false;
    void close() {
        if (running) audioPortStop(port);
        if (opened) audioPortClose(port);
        if (initialized) audioQuit();
        if (loaded) sysModuleUnload(SYSMODULE_AUDIO);
        running = opened = initialized = loaded = false;
    }
    void open(const char *path) {
        FILE *file = fopen(path, "rb");
        const bool local = file && load(file);
        if (file) fclose(file);
        printf("VIEW interface effects %s\n", local ? "local" : "fallback");
        prepare();
        audioPortParam params = {};
        params.numChannels = AUDIO_PORT_2CH, params.numBlocks = Blocks, params.level = 1;
        loaded = sysModuleLoad(SYSMODULE_AUDIO) == 0;
        initialized = loaded && audioInit() == 0;
        opened = initialized && audioPortOpen(&params, &port) == 0;
        running = opened && audioGetPortConfig(port, &config) == 0 && config.readIndex && config.audioDataStart &&
                  config.channelCount == 2 && config.numBlocks == Blocks && config.portSize >= 2 * Blocks * Block * sizeof(float) && audioPortStart(port) == 0;
        if (!running) close();
        printf("VIEW interface audio %s\n", running ? "stereo" : "unavailable");
    }
    void play(Sound sound, float gain = 1) {
        if (!running || !enabled) return;
        const u64 index = *(volatile u64 *)(u64)config.readIndex;
        if (index >= Blocks) return;
        float *ring = (float *)(u64)config.audioDataStart;
        if (sound < Effects && !voices[sound].pcm.empty()) {
            Voice &v = voices[sound];
            v.gain = gain;
            v.next = (index + 2) % Blocks, v.offset = 0;
            feed(ring, index, v);
        } else mix(ring, index, sound);
    }
    void update() {
        if (!running) return;
        const u64 index = *(volatile u64 *)(u64)config.readIndex;
        if (index < Blocks) for (Voice &v : voices) feed((float *)(u64)config.audioDataStart, index, v);
    }
#else
    void open(const char *) {}
    void update() {}
    void close() {}
    void play(Sound, float = 1) {}
#endif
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
