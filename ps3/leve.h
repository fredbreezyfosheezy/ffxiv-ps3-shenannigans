#pragma once
// The guildleves, from taking the plate to the reward. Only their rules: it draws nothing, places nobody and knows nothing of the PS3,
// so ps3/desk/leve.cpp can play them through on the Mac. battle.h brings the beasts, play.h shows it. How to make one: docs/making-guildleves.md.
//
// How it goes follows the recording: a levemete, the plate, how hard it shall be, thirty minutes, a count, the reward. What they are
// about and what they pay is ours. Differently from the game there are no allowances: he may take one again as often as he likes.
#include <math.h>

struct Leve {
    enum State { None, Taken, Running, Won, Lost };
    enum { Hardest = 2 };
    // What is written on a plate. A new one goes at the end: settings.txt keeps the number.
    struct Plate {
        const char *title, *client, *about; // Its name, who asks for it, and why
        const char *task, *beasts;          // What to do, in one line on the left above, and what the beasts are called, more than one of them
        const char *map, *place;            // Where: as in work/maps.txt, and what the place is called
        float x, z, around, near;           // Where its beasts are, how far around that, and how near he has to be to begin. Metres
        float time, quick;                  // Seconds. Whoever is done before quick is paid the bonus
        unsigned kind, goal;                // Which beast, a row of Battle::kind, and how many
        unsigned level, gil, exp;           // For the easiest of the three
        unsigned levelMore, gilMore, expMore, bonus; // How much more for each step
    };
    enum { Plates = 1 };
    static const Plate &plate(unsigned i) {
        static const Plate all[] = {
            {"Eggs for Cedarwood", "The egg wives of Cedarwood",
             "Dodos with a taste for their neighbours' eggs have come down from the rocks. Not a nest is left whole. Fell six of them before they find the last ones.",
             "Fell the dodos that eat the eggs.", "dodos",
             "lower-la-noscea", "Cedarwood",
             575, -40, 30, 58,
             30 * 60, 5 * 60,
             4, 6,
             10, 240, 900,
             2, 120, 450, 100},
        };
        static_assert(sizeof all / sizeof *all == Plates, "Plates says how many there are");
        return all[i < Plates ? i : 0];
    }

    unsigned which = 0; // The plate he carries, or carried last
    const Plate &is() const { return plate(which); }
    State state = None;
    float left = 0, since = 99; // Seconds he still has, and since the state last changed
    unsigned done = 0, stars = 0;

    void be(State s) { state = s, since = 0; }
    bool take(unsigned i) {
        if (state != None || i >= Plates) return false;
        which = i, be(Taken);
        return true;
    }
    bool begin(unsigned hard) {
        if (state != Taken) return false;
        be(Running), left = is().time, done = 0, stars = hard > Hardest ? unsigned(Hardest) : hard;
        return true;
    }
    bool felled() { // One of its beasts. True if that was the last one.
        if (state != Running || ++done < is().goal) return false;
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

    float took() const { return is().time - left; }
    unsigned level() const { return is().level + is().levelMore * stars; }
    unsigned gil() const { return is().gil + is().gilMore * stars; }
    unsigned exp() const { return is().exp + is().expMore * stars; }
    unsigned bonus() const { return took() < is().quick ? is().bonus : 0; }
};
