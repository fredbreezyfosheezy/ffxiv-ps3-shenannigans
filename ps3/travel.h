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
