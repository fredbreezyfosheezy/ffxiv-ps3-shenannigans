#pragma once
#include "armoury.h"
#include <cmath>

// The alpha's two gauges for each hand. The action gauge has to be full for an action and is then empty. While it stays full the
// effect gauge climbs, up to three steps, and the next action is so much stronger and misses so much more often.
// The times were read from a recording of the alpha, see docs/battle.md. Nobody wrote down what a step is worth. That is ours.
struct Stamina {
    enum { Steps = 3 };
    static constexpr float Fill = 4.25f, Step = 2.4f; // Seconds
    struct Hand {
        float gauge = 1, effect = 0; // Full at 1. Steps, with the one that is on its way
        void advance(float seconds, bool gathers) {
            const float over = fmaxf(0, seconds - (1 - gauge) * Fill);
            gauge = fminf(1, gauge + seconds / Fill);
            effect = gathers ? fminf(Steps, effect + over / Step) : 0;
        }
        bool full() const { return gauge > .9999f; }
    } main, shield;
    bool enabled = false;

    static bool shielded(const Armoury::Skill &s) { return s.rules & (Armoury::Boon | Armoury::AfterBlock); }
    static float power(int step) { return 1 + .15f * step; }
    static float misses(int step) { return .04f * step; }

    // gathers: whether his weapon is drawn. With it put away there is nothing to gather for.
    void advance(float seconds, bool gathers) { main.advance(seconds, gathers && enabled), shield.advance(seconds, gathers && enabled); }
    bool ready(bool off) const { return !enabled || (off ? shield : main).full(); }
    int spend(bool off) { // Gives back how many steps go into the action.
        if (!enabled) return 0;
        Hand &hand = off ? shield : main;
        const int step = int(hand.effect + .0001f);
        hand = {0, 0};
        return step;
    }
};
