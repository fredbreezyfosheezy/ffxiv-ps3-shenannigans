#pragma once
#include <cmath>

// Only a change in resources or recast should light a slot. Walking into reach and finishing a swing must not light the whole row.
struct ActionLight {
    bool waiting = false;
    float age = 1;
    static constexpr float Lasts = .32f;
    bool needsCheck() const { return waiting || age < Lasts; }
    void follow(bool missing, bool allowed, float seconds) {
        if (missing || !allowed) age = Lasts;
        else if (waiting) age = 0;
        else age = fminf(Lasts, age + seconds);
        waiting = missing;
    }
    float brightness() const {
        const float t = age / Lasts;
        if (t >= 1) return 0;
        // Peak at a quarter of the way through, with the returning slice.
        return (256.f / 27) * t * (1 - t) * (1 - t) * (1 - t);
    }
};

// Reversing the trigger midway through the fade carries on from the same radius.
struct LockArrows {
    float amount = 0;
    void follow(bool locked, float seconds) {
        amount = locked ? fminf(1, amount + seconds / .22f) : fmaxf(0, amount - seconds / .20f);
    }
};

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
    bool gold = false;
    void guardCue(bool now) {
        if (now && !gold) pulse(.12f, 150, .2f);
        gold = now;
    }
    // The warning has done its work. Without this the blow would be lost in what is left of it.
    void brace() { small = large = 0, power = 0, pulse(.04f, 70, .06f); }
    void guard() { pulse(.1f, 210, .15f); }
    void hurt(bool strong) { pulse(strong ? .1f : 0, strong ? 225 : 165, strong ? .26f : .16f); }
};

// Ordinary attacks, in frames. Each species has two schedules for an attack in btl/base/0001. The second leaves the motion early, and that
// frame agrees with where the beast reaches furthest. Call and strike are the two sounds of the first. See docs/retail.md.
struct BeastBlow {
    float contact, call, strike;
    static BeastBlow of(unsigned body, bool second) { // By the place in THINGS of tools/fight.py
        switch (body) {
        case 4:  return second ? BeastBlow{19, 9, 17} : BeastBlow{18, 6, 15};   // Sea puk
        case 5:  return second ? BeastBlow{27, 14, 24} : BeastBlow{29, 19, 23}; // Yarzon
        case 6:  return second ? BeastBlow{24, 0, 3} : BeastBlow{20, 0, 7};     // Buzzard
        case 10: return second ? BeastBlow{15, 7, 7} : BeastBlow{21, 16, 16};   // Bomb
        case 11: return second ? BeastBlow{29, 24, 24} : BeastBlow{30, 26, 26}; // Aldgoat
        case 12: return second ? BeastBlow{29, 15, 27} : BeastBlow{30, 26, 27}; // Rock crab
        case 13: return {30, 13, 24};                                           // Jellyfish, with one attack for both
        default: return second ? BeastBlow{24, 15, 18} : BeastBlow{20, 17, 18}; // Dodo
        }
    }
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
