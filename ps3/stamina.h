#pragma once
#include "armoury.h"
#include <cmath>

// Each hand shares its slices across actions. Only spending from that hand restarts its strip.
struct Stamina {
    enum { Slices = 3 };
    static constexpr float Fill = 1.65f, Light = 2.f / 3;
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
        if (s.mp || (s.rules & (Armoury::Alone | Armoury::AfterMiss))) return 0;
        return s.rules & Armoury::Daze ? 2 : 1;
    }
    static float power(int force) { return 1 + .10f * force; }
    static float strength(int charge) { return charge == 2 ? 2.2f : charge == 1 ? 1.5f : 1; }
    static int price(int charge) { return charge == 2 ? 2 : 1; }

    // Hold only the plain blow. A hand with one slice can still release a strong strike.
    int preparing = -1;
    float held = 0, guard = 0, again = 0;
    static constexpr float Strong = .6f, Heavy = 1.2f;
    int charge() const { return held + .0001f >= Heavy && main.holds(2) ? 2 : held + .0001f >= Strong ? 1 : 0; }
    void cancel() { preparing = -1, held = 0; }
    void stop() { cancel(), guard = 0; }
    void advance(float seconds) {
        if (!enabled) return;
        main.advance(seconds), shield.advance(seconds);
        guard = fmaxf(0, guard - seconds), again = fmaxf(0, again - seconds);
    }
    bool brace() {
        if (!enabled || again > 0) return false;
        cancel(), guard = .32f, again = 1.5f;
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
