#pragma once
// One guildleve, from taking the plate to the reward. Only its rules: it draws nothing, places nobody and knows nothing of the PS3,
// so ps3/desk/leve.cpp can play it through on the Mac. battle.h brings its beasts, play.h shows it.
//
// How it goes follows the recording: a levemete, the plate, how hard it shall be, thirty minutes, a count, the reward. What it is
// about and what it pays is ours. Differently from the game there are no allowances: he may take it again as often as he likes.
#include <math.h>

struct Leve {
    enum State { None, Taken, Running, Won, Lost };
    enum { Goal = 6, Hardest = 2 };
    static constexpr float Time = 30 * 60, Quick = 5 * 60;           // Seconds. Whoever is done before Quick is paid more.
    static constexpr float X = 575, Z = -40, Around = 30, Near = 58; // Where its beasts are, on the map of Lower La Noscea, and how near he has to be to begin
    static const char *map() { return "lower-la-noscea"; }
    static const char *title() { return "Eggs for Cedarwood"; }
    static const char *client() { return "The egg wives of Cedarwood"; }
    static const char *about() { return "Dodos with a taste for their neighbours' eggs have come down from the rocks. Not a nest is left whole. Fell six of them before they find the last ones."; }

    State state = None;
    float left = 0, since = 99; // Seconds he still has, and since the state last changed
    unsigned done = 0, stars = 0;

    void be(State s) { state = s, since = 0; }
    bool take() { return state == None && (be(Taken), true); }
    bool begin(unsigned hard) {
        if (state != Taken) return false;
        be(Running), left = Time, done = 0, stars = hard > Hardest ? unsigned(Hardest) : hard;
        return true;
    }
    bool felled() { // One of its beasts. True if that was the last one.
        if (state != Running || ++done < Goal) return false;
        be(Won);
        return true;
    }
    void live(float seconds) {
        since += seconds;
        if (state != Running) return;
        left = fmaxf(0, left - seconds);
        if (left <= 0) be(Lost);
    }
    void fail() { if (state == Running) be(Lost); }
    void drop() { if (state == Taken || state == Running) be(None); }
    void again() { if (state == Lost) be(Taken); } // The plate stays whole, and he can begin anew.
    void paid() { if (state == Won) be(None); }

    float took() const { return Time - left; }
    static unsigned level(unsigned hard) { return 10 + 2 * hard; }
    unsigned gil() const { return 240 + 120 * stars; }
    unsigned bonus() const { return took() < Quick ? 100 : 0; }
    unsigned exp() const { return 900 + 450 * stars; }
};
