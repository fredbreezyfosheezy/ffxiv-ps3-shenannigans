#pragma once
#include <cmath>

// Keep the motors independent. A quick strike must not cut off a heavier blow.
struct Vibration {
    float small = 0, large = 0;
    unsigned power = 0;
    void pulse(float tap, unsigned strength, float seconds) {
        if (tap > small) small = tap;
        if (strength >= power) power = strength, large = seconds;
    }
    void advance(float seconds) {
        small = fmaxf(0, small - seconds);
        large = fmaxf(0, large - seconds);
        if (!large) power = 0;
    }
    void hit(bool skill, bool critical) { pulse(.055f, critical ? 155 : skill ? 115 : 55, critical || skill ? .14f : .065f); }
    void hurt(bool strong) { pulse(strong ? .1f : 0, strong ? 225 : 165, strong ? .26f : .16f); }
};

struct BeastMove {
    const char *name;
    float contact, reach;
    enum Kind { Plain, Flip, Tail, Spit, Wing } kind;
    static BeastMove choose(unsigned body, unsigned turn, unsigned variant = 0) {
        // A short hunt should give him a chance to see a special before the beast falls.
        if (turn % 3 == 2) {
            if (body == 4) return ((turn / 3 + variant) & 1) ? BeastMove{"Tail Chase", 17, 6, Tail} : BeastMove{"Backflip", 30, 1.9f, Flip};
            if (body == 5) return {"Corrosive Spit", 32, 5, Spit};
            if (body == 6) return {"Wing Cutter", 30, 3, Wing};
        }
        return {nullptr, 0, 1.9f, Plain};
    }
    bool lands(float gap, float angle) const {
        return gap <= reach && (kind == Plain || kind == Flip || kind == Tail || fabsf(angle) <= (kind == Spit ? .38f : .72f));
    }
};
