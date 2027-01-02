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
    static bool weapon(const Armoury::Skill &s) { return !shielded(s) && cost(s) > 0; }
    float remaining = 0, duration = 0;
    int returning = 0;
    int use(const Armoury::Skill &s) {
        const int force = spend(shielded(s), cost(s));
        if (enabled && weapon(s)) {
            remaining = duration = recast(s);
            returning = cost(s);
        }
        return force;
    }
    float wait(const Armoury::Skill &s, float own) const {
        return weapon(s) ? fmaxf(own, remaining) : own;
    }
    float until(bool off, int cost) const {
        if (off) return shield.until(cost);
        if (!remaining || main.holds(cost)) return main.until(cost);
        return remaining + fmaxf(0, cost - main.slices - returning) * Fill;
    }
    static float power(int force) { return 1 + .10f * force; }
    // Measured against one automatic blow. A strong hold roughly matches two taps.
    static float strength(int charge) { return charge == 2 ? 1.6f : charge == 1 ? 1 : .5f; }
    static unsigned tp(int charge) { return charge == 2 ? 667 : charge == 1 ? 500 : 334; }
    static int price(int charge) { return charge == 2 ? 1 : 0; }

    // Even when empty a long hold releases a strong strike.
    int preparing = -1;
    float held = 0, guard = 0; // guard: how long a blow still counts as caught in time
    bool up = false, holding = false; // Whether his guard is up, and whether the button is down
    float stays = 0;                  // A tap keeps it up this long
    float drain = 0;                  // How much of the next slice holding it has used up
    static constexpr float Drain = 1; // Seconds a slice lasts once the good moment is over
    static constexpr float Strong = .6f, Heavy = 1.2f;
    int charge() const { return held + .0001f >= Heavy && main.holds() ? 2 : held + .0001f >= Strong ? 1 : 0; }
    void cancel() { preparing = -1, held = 0; }
    void stop() { cancel(), guard = stays = 0, up = false; }
    void advance(float seconds) {
        // A skill returns its slices together. A heavy swing can still spend a spare one.
        if (remaining > 0) {
            remaining -= seconds;
            if (remaining < .0001f) {
                remaining = 0;
                main.gauge = main.slices == Slices ? 1 : 0;
                for (int i = 0; i < returning; ++i) main.give();
                returning = 0;
            } else if (main.slices < Slices) main.gauge = 1 - remaining / duration;
        } else if (enabled) main.advance(seconds);
        if (!enabled) return;
        if (!up) shield.advance(seconds); // Or he could stand behind it for ever.
        guard = fmaxf(0, guard - seconds), stays = fmaxf(0, stays - seconds);
        if (stays < .00001f && !holding) up = false;
        if (up && guard < .00001f) drain += seconds / Drain;
        if (up && drain > .9999f) {
            drain = 0;
            if (shield.holds()) shield.take(1);
            else up = false, stays = 0;
        }
    }
    static constexpr float GuardWindow = .45f; // To see the gold and press takes about .35 s with the pictures in flight.
    bool brace() {
        if (!enabled || up || !shield.holds()) return false;
        shield.take(1);
        cancel(), guard = stays = GuardWindow, drain = 0, up = true;
        return true;
    }
    bool catchBlow(bool front, float untilHit = 0) {
        if (!enabled || !front || guard <= 0 || untilHit > guard + .00001f) return false;
        guard = 0;
        return true;
    }
    // Behind a guard that has been up for longer. Each blow takes another slice, and without one it breaks the guard.
    bool holdBlow(bool front, float untilHit = 0) {
        if (!enabled || !front || !up || (!holding && untilHit > stays + .00001f)) return false;
        if (shield.holds()) shield.take(1);
        else up = false, stays = 0;
        return true;
    }
    bool ready(bool off, int cost = 1) const { return !enabled || (off ? shield : main).holds(cost); }
    int spend(bool off, int cost = 1) { return enabled ? (off ? shield : main).take(cost) : 0; }
    void spur() { if (enabled && main.slices + returning < Slices) main.give(); }
    void refill() { if (enabled) main = shield = {}, returning = 0; }
};
