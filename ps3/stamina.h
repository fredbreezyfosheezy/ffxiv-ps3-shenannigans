#pragma once
#include "armoury.h"
#include <cmath>

// Each hand shares its slices across actions. Only spending from that hand restarts its strip.
struct Stamina {
    enum { Slices = 3 };
    static constexpr float Fill = 1.65f;
    struct Hand {
        int slices = Slices;
        float gauge = 1;
        unsigned spent = 0; // A refill and a blow can fall in the same picture.
        void advance(float seconds) {
            if (slices < Slices) gauge += seconds / Fill;
            while (slices < Slices && gauge > .9999f) ++slices, gauge = slices < Slices ? fmaxf(0, gauge - 1) : 1;
        }
        bool holds(int cost = 1) const { return slices >= cost; }
        float until(int cost = 1) const { return holds(cost) ? 0 : (cost - slices - gauge) * Fill; }
        void give() { if (slices < Slices && ++slices == Slices) gauge = 1; }
        int take(int cost) {
            if (!cost || !holds(cost)) return 0;
            const int before = slices;
            // Carrying a nearly full strip through a second blow made the slice come straight back.
            slices -= cost, spent += cost, gauge = 0;
            return before - 1; // Strength depends on how rested he was when he chose to strike.
        }
    } main, shield;
    bool enabled = false;

    static bool shielded(const Armoury::Skill &s) { return s.rules & (Armoury::Boon | Armoury::AfterBlock); }
    static int cost(const Armoury::Skill &s) {
        if (shielded(s)) return 1;
        if (s.mp || (s.rules & Armoury::Alone)) return 0;
        return s.rules & Armoury::Daze ? 3 : s.after >= 0 ? 2 : 1;
    }
    float recast(const Armoury::Skill &s) const {
        if (!enabled || shielded(s) || !cost(s)) return s.again;
        return cost(s) == 3 ? 8 : cost(s) == 2 ? 5 : 3;
    }
    static float power(int force) { return 1 + .10f * force; }
    // Measured against one automatic blow. A strong hold roughly matches two taps.
    static float strength(int charge) { return charge == 2 ? 1.6f : charge == 1 ? 1 : .5f; }
    static unsigned tp(int charge) { return charge == 2 ? 667 : charge == 1 ? 500 : 334; }
    static int price(int charge) { return charge == 2 ? 1 : 0; }

    // Even when empty a long hold releases a strong strike.
    int preparing = -1;
    float held = 0, guard = 0, again = 0;
    static constexpr float Strong = .6f, Heavy = 1.2f;
    int charge() const { return held + .0001f >= Heavy && main.holds() ? 2 : held + .0001f >= Strong ? 1 : 0; }
    void cancel() { preparing = -1, held = 0; }
    void stop() { cancel(), guard = 0; }
    void advance(float seconds) {
        if (!enabled) return;
        main.advance(seconds), shield.advance(seconds);
        guard = fmaxf(0, guard - seconds), again = fmaxf(0, again - seconds);
    }
    static constexpr float GuardWindow = .32f;
    bool brace() {
        if (!enabled || again > 0) return false;
        cancel(), guard = GuardWindow, again = 1.5f;
        return true;
    }
    bool catchBlow(bool front) {
        if (!enabled || !front || guard <= 0) return false;
        guard = 0, main.give();
        return true;
    }
    bool ready(bool off, int cost = 1) const { return !enabled || (off ? shield : main).holds(cost); }
    int spend(bool off, int cost = 1) { return enabled ? (off ? shield : main).take(cost) : 0; }
    void spur() { if (enabled) main.give(); }
    void refill() { if (enabled) main = shield = {}; }
};
