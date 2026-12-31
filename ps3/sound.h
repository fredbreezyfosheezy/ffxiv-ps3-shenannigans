// Only the sound thread touches the decoder, files and audio port.
#include <atomic>
#include <audio/audio.h>
#include <lv2/thread.h>
#include <sys/thread.h>
#include <sys/systime.h>
#include <sysmodule/sysmodule.h>
#include <vorbis/vorbisfile.h>

struct Sound {
    std::atomic<int> wanted{0};
    // Movement, a menu press and a hit can arrive in the same audio block.
    enum { Cursor, Accept, Back, Cast, Hit = Cast + Battle::Skills, Walk = Hit + 4, Run = Walk + 10, Count = Run + 10 };
    static_assert(Count == 32, "effects.pcm and the pending bits must agree");
    std::atomic<u32> pending{0};
    void cue(unsigned index) { pending.fetch_or(1u << index); }

    Body::Soles previousSoles{};
    float lastX = 0, lastZ = 0;
    bool planted[2] = {};
    float quiet = 0;
    unsigned step = 0;
    void feet(const Person &person, float seconds) {
        const auto &motion = person.how();
        const float x = person.at[0] - lastX, z = person.at[2] - lastZ;
        lastX = person.at[0], lastZ = person.at[2];
        quiet -= seconds;
        if (motion.soles[Body::Stand].empty()) return;
        for (int foot = 0; foot < 2; foot++) {
            const auto &sole = person.soles;
            float contact = motion.firm(previousSoles, sole, foot, seconds);
            if (contact < .08f) planted[foot] = false;
            if (contact < .32f || planted[foot]) continue;
            planted[foot] = true;
            if (person.speed < .4f || quiet > 0 || x*x + z*z < .04f*seconds*seconds || x*x + z*z > 1) continue;
            step = (step + 7) % 10;
            cue((person.speed > 3.5f ? Run : Walk) + step);
            quiet = person.speed > 3.5f ? .16f : .25f;
        }
        previousSoles = person.soles;
    }
    float frame[Battle::Skills] = {};
    bool landed[Battle::Skills] = {};
    void actions(const Battle &fight) {
        for (int i = 0; i < Battle::Skills; i++) {
            const auto &light = fight.light[i];
            // True Thrust starts its sound 28 frames into the caster schedule.
            if (i == Battle::TrueThrust) {
                if (frame[i] < 28 && light.frame >= 28 && light.frame < 100 && fight.blow == i) cue(Cast+i);
            } else if (light.frame < frame[i] && light.frame < 5) cue(Cast+i);
            if (i < Battle::BloodForBlood && light.landed && !landed[i]) cue(Hit+i);
            landed[i] = light.landed;
            frame[i] = light.frame;
        }
    }
    sys_ppu_thread_t thread;
    bool started = false;
    struct Clip {
        std::vector<s16> samples;
        u32 rate = 0, channels = 0;
        bool load(FILE *file) {
            u32 count;
            if (!fread(&rate, 4, 1, file) || !fread(&channels, 4, 1, file) || !fread(&count, 4, 1, file) ||
                rate < 8000 || rate > 96000 || (channels != 1 && channels != 2) || !count || count > 262144 || count % channels) return false;
            samples.resize(count);
            return fread(samples.data(), 2, count, file) == count;
        }
    } clips[Count];
    void load() {
        FILE *file = fopen(ASSETS "effects.pcm", "rb");
        if (!file) { printf("VIEW missing effects.pcm\n"); return; }
        char magic[4];
        bool good = fread(magic, 1, 4, file) == 4 && !memcmp(magic, "SFX1", 4);
        for (auto &clip : clips) if (!good || !clip.load(file)) { good = false; break; }
        fclose(file);
        if (!good) {
            for (auto &clip : clips) clip.samples.clear();
            printf("VIEW damaged effects.pcm\n");
        } else printf("VIEW %d sound effects ready\n", Count);
    }
    struct Voice { Clip *clip = nullptr; u32 position = 0; float gain = 0; } voices[8];
    unsigned next = 0;
    OggVorbis_File stream{};
    bool playing = false;
    int song = 0, first = 0, end = 0, position = 0, phase = 0, left = 0, offset = 0;
    float **samples = nullptr, level = 0, previous[2]{};

    void stop() {
        if (playing) ov_clear(&stream);
        playing = false;
    }
    void change(int id) {
        stop();
        song = id;
        if (!id) return;
        char path[128];
        snprintf(path, sizeof(path), ASSETS "music%d.ogg", id);
        if (ov_fopen(path, &stream)) { printf("VIEW missing music %d\n", id); return; }
        playing = true;
        auto *info = ov_info(&stream, -1);
        auto *tags = ov_comment(&stream, -1);
        char a[] = "LoopStart", b[] = "LoopEnd";
        const char *start = vorbis_comment_query(tags, a, 0), *last = vorbis_comment_query(tags, b, 0);
        first = start ? atoi(start) : -1;
        end = last ? atoi(last) + 1 : 0;
        if (info->channels != 2 || info->rate != 44100 || first < 0 || end <= first || end > ov_pcm_total(&stream, -1)) {
            printf("VIEW bad music %d\n", id);
            return stop();
        }
        position = phase = left = 0;
        previous[0] = previous[1] = 0;
        level = id == 21 || id == 25 ? 1 : 0;
        printf("VIEW music %d loop %d to %d\n", id, first, end);
    }
    void block(float *out) {
        int id = wanted.load();
        if (id != song && id >= 0) change(id);
        for (u32 bits = pending.exchange(0); bits; bits &= bits-1) {
            unsigned effect = __builtin_ctz(bits);
            float gain = effect >= Walk ? .34f : effect >= Cast ? .5f : .65f;
            voices[next++ % 8] = {&clips[effect], 0, gain/32768};
        }
        for (int i = 0; i < 256; i++) {
            float l = 0, r = 0;
            if (playing && !left) {
                if (position == end) {
                    if (ov_pcm_seek(&stream, first)) stop();
                    position = first;
                }
                offset = 0;
                if (playing && (left = ov_read_float(&stream, &samples, std::min(1024, end-position), nullptr)) <= 0) {
                    printf("VIEW music %d ended early\n", song);
                    stop();
                }
            }
            if (playing) {
                level = std::min(1.f, level + 1.f/48000);
                const float mix = phase / 480.f;
                l = (previous[0]*(1-mix) + samples[0][offset]*mix)*level*.55f;
                r = (previous[1]*(1-mix) + samples[1][offset]*mix)*level*.55f;
                phase += 441;
                if (phase >= 480) {
                    previous[0] = samples[0][offset], previous[1] = samples[1][offset];
                    phase -= 480, offset++, position++, left--;
                }
            }
            for (Voice &voice : voices) if (voice.clip) {
                const Clip &clip = *voice.clip;
                unsigned index = (voice.position >> 12)*clip.channels;
                if (index >= clip.samples.size()) { voice.clip = nullptr; continue; }
                l += clip.samples[index] * voice.gain;
                r += clip.samples[index + clip.channels-1] * voice.gain;
                voice.position += clip.rate*4096/48000;
            }
            *out++ = std::clamp(l, -1.f, 1.f);
            *out++ = std::clamp(r, -1.f, 1.f);
        }
    }
    void run() {
        load();
        audioPortParam param{2, 16, 0, 1};
        audioPortConfig config{};
        u32 port;
        if (audioInit()) { printf("VIEW audio init failed\n"); return; }
        if (!audioPortOpen(&param, &port)) {
            if (!audioGetPortConfig(port, &config) && !audioPortStart(port)) {
                auto *read = (volatile u64 *)(uintptr_t)config.readIndex;
                auto *data = (float *)(uintptr_t)config.audioDataStart;
                unsigned write = (*read + 2) % 16;
                printf("VIEW audio started\n");
                while (wanted.load() >= 0) {
                    unsigned ahead = (write + 16 - *read) % 16;
                    if (!ahead) write = (write+2)%16;
                    else if (ahead >= 8) sysUsleep(1000);
                    else {
                        alignas(128) float buffer[512];
                        block(buffer);
                        if (write != *read) memcpy(data + write*512, buffer, sizeof(buffer));
                        write = (write+1)%16;
                    }
                }
                audioPortStop(port);
                stop();
            } else printf("VIEW audio start failed\n");
            audioPortClose(port);
        } else printf("VIEW audio open failed\n");
        audioQuit();
    }
    void begin() {
        sysModuleLoad(SYSMODULE_AUDIO);
        static char name[] = "sound";
        started = !sysThreadCreate(&thread, [](void *p) { static_cast<Sound *>(p)->run(); sysThreadExit(0); }, this, 1000, 512*1024, THREAD_JOINABLE, name);
        if (!started) printf("VIEW sound thread failed\n");
    }
    void close() {
        wanted = -1;
        u64 result;
        if (started) sysThreadJoin(thread, &result);
    }
    void zone(const std::string &name, bool fighting) {
        wanted = name == "uldah" ? 66 : name == "limsa" ? 59 : name == "central-thanalan" ? (fighting ? 25 : 62) :
                 name == "lower-la-noscea" ? (fighting ? 21 : 53) : 0;
    }
};
static Sound sound;
