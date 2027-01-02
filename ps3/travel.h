#pragma once
#include <math.h>

// Ordinary travel on foot. The original client measures time in thirtieths of a second.
struct Orbit {
    float height = .5f;
    float pitch(float distance) const { return -atan2f(height, distance); }
    float range(float distance) const { return sqrtf(distance * distance + height * height); }
    void turn(float &yaw, float horizontal, float vertical, float seconds) {
        const float ticks = seconds * 30;
        yaw -= horizontal * .0625f * ticks;
        height = fmaxf(-5, fminf(8, height + vertical * .15f * ticks));
        if (!vertical && height > 6) height = 6 + (height - 6) * powf(.5f, ticks);
    }
};

struct Pace {
    float start = 0, elapsed = 0, direction = 0;
    int gait = -1;
    float advance(int next, float current, float target, float seconds) {
        if (gait != next) gait = next, start = current, elapsed = 0;
        elapsed = fminf(1, elapsed + seconds * (next ? 1 : 3));
        const float share = next ? sqrtf(elapsed) : elapsed;
        return start + (target - start) * share;
    }
};

// Ignore brief excursions through walk on the way to a run or a stop.
struct Meant {
    int how = 0;
    float x = 0, z = 1, ticks = 0;
    void hear(float to_x, float to_z, float push, float seconds) {
        if (push <= .01f) how = 0, ticks = 0;
        else {
            if (push >= .99f) how = 2, ticks = 0;
            else if (ticks >= 3) how = 1;
            else ticks = fminf(3, ticks + seconds * 30);
            x = to_x, z = to_z;
        }
    }
};

// Back behind him, as if on a rubber band: fast at first, a hair too far, and there. Whoever moves the right stick has the view again.
struct Center {
    bool on = false;
    float turning = 0, rising = 0; // How fast it goes now
    float behind = 0;
    void begin(float heading) {
        if (!on) on = true, turning = rising = 0;
        behind = heading;
    }
    static void spring(float &off, float &speed, float seconds) {
        static constexpr float Pull = 9, Damp = .8f;
        for (float left = seconds; left > 0; left -= 1 / 120.f) {
            const float t = fminf(left, 1 / 120.f);
            speed -= (Pull * Pull * off + 2 * Damp * Pull * speed) * t;
            off += speed * t;
        }
    }
    void live(float &yaw, float &height, float seconds) {
        if (!on) return;
        static constexpr float Usual = .5f; // The height of an Orbit that nobody has moved
        float off = remainderf(yaw - behind, 6.2831853f), high = height - Usual;
        spring(off, turning, seconds), spring(high, rising, seconds);
        if (fabsf(off) < .002f && fabsf(high) < .005f && fabsf(turning) < .02f && fabsf(rising) < .05f) on = false, off = high = 0;
        yaw = behind + off, height = Usual + high;
    }
};

// He runs on by himself to where the view looks, so the right stick steers. The left one steers too, and pulled back it ends it.
struct Autorun {
    bool on = false, was = false;
    void press(bool down) { if (down && !was) on = !on; was = down; }
    void hear(float &x, float &z) {
        if (!on) return;
        if (z < -.7f) on = false;
        else if (x == 0 && z <= 0) x = 0, z = 1;
        else { const float n = sqrtf(x * x + z * z); x /= n, z /= n; }
    }
};

// L1 guards in a fight and runs on by himself otherwise. What a press means is settled when it begins: a guard still held as the last
// enemy falls must not send him running, and a press to run must not become a guard.
struct Shoulder {
    bool down = false, guards = false;
    void hear(bool now, bool fighting) { if (now && !down) guards = fighting; down = now; }
    bool brace() const { return down && guards; }
    bool run() const { return down && !guards; }
};

// Nearer with the stick up, further with it down, by the same share everywhere.
static inline float zoomed(float distance, float stick, float nearest, float furthest, float seconds) { return fmaxf(nearest, fminf(furthest, distance * expf(stick * 1.8f * seconds))); }
