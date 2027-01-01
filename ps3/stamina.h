#pragma once
#include "armoury.h"
#include <cmath>

// A gauge and three slices for each hand. The gauge fills by itself, and every time it is full it becomes a slice. An action takes one
// slice off. So he can strike three times in a row, or keep something back: an action is stronger by every slice that stays behind it,
// and misses more often.
// The alpha had both of them, but there an action took the whole gauge, 4.25 seconds of it, and the slices only made it stronger. That
// was slow to play. Then the gauge held three actions and the slices were still something else, and nobody could read that. What the
// slices do here, and what they are worth, is ours. See docs/battle.md.
struct Stamina {
    enum { Slices = 3 };
    static constexpr float Fill = 1.5f; // Seconds for one slice
    static constexpr float Light = 2.f / 3; // A plain blow comes more than twice as often as by itself, so it does less and brings fewer TP.
    struct Hand {
        int slices = Slices;
        float gauge = 1; // On its way to the next slice, from 0 to 1. With all three there it stays full.
        void advance(float seconds) {
            if (slices < Slices) gauge += seconds / Fill;
            while (slices < Slices && gauge > .9999f) ++slices, gauge = slices < Slices ? fmaxf(0, gauge - 1) : 1;
        }
        bool holds(int actions = 1) const { return slices >= actions; }
        float until(int actions = 1) const { return holds(actions) ? 0 : (actions - slices - gauge) * Fill; } // Seconds until there are so many
        void give() { if (slices < Slices && ++slices == Slices) gauge = 1; }
        void take() { if (slices == Slices) gauge = 0; if (slices) --slices; } // What is on its way to the next one stays.
    } main, shield;
    bool enabled = false;

    // What he does with the shield takes from the shield's own.
    static bool shielded(const Armoury::Skill &s) { return s.rules & (Armoury::Boon | Armoury::AfterBlock); }
    static float power(int behind) { return 1 + .15f * behind; }
    static float misses(int behind) { return .04f * behind; } // On top of the usual
    void advance(float seconds) { if (enabled) main.advance(seconds), shield.advance(seconds); }
    bool ready(bool off) const { return !enabled || (off ? shield : main).holds(); }
    int spend(bool off) { // Gives back how many slices stay behind the action.
        if (!enabled) return 0;
        Hand &hand = off ? shield : main;
        hand.take();
        return hand.slices;
    }
    // What a good fight gives back: a slice for a critical hit, and all of them for a beast that he has felled
    void spur() { if (enabled) main.give(); }
    void refill() { if (enabled) main = shield = {}; }
};
