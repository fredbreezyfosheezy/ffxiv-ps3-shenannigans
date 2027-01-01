// c++ -std=c++17 ps3/desk/stamina.cpp -o work/scratch/stamina-check
#include "../stamina.h"
#include <cassert>
#include <initializer_list>

int main() {
    using A = Armoury;
    assert(Stamina::shielded(A::skill(A::Gladiator, 4)) && Stamina::shielded(A::skill(A::Gladiator, 2)));
    assert(!Stamina::shielded(A::skill(A::Lancer, 0)) && !Stamina::shielded(A::skill(A::Conjurer, 1)));
    for (int hz : {30, 60, 120}) {
        Stamina s;
        const auto wait = [&](float seconds) { for (int i = 0; i < int(seconds * hz + .5f); ++i) s.advance(1.f / hz); };
        // Off: always ready, costs nothing.
        wait(20);
        assert(s.ready(false) && s.spend(false) == 0 && s.main.slices == 3);
        s.enabled = true;
        // Every action takes one slice off, and is as strong as what stays behind.
        for (int left = 2; left >= 0; --left) assert(s.ready(false) && s.spend(false) == left && s.main.slices == left);
        assert(!s.ready(false) && s.main.gauge == 0 && s.shield.slices == 3 && s.shield.gauge == 1); // The other hand keeps its own.
        assert(s.spend(false) == 0 && s.main.slices == 0);
        // The gauge fills in 1.5 seconds, becomes a slice and begins again.
        assert(fabsf(s.main.until() - 1.5f) < .01f);
        wait(1.4f);
        assert(!s.ready(false) && s.main.gauge > .9f);
        wait(.2f);
        assert(s.main.slices == 1 && s.main.gauge < .1f && s.main.until() == 0 && s.main.after() == 1.5f);
        // An action does not touch what is on its way to the next one, but the last slice takes it along: from there it is a whole gauge again.
        wait(1.4f + .7f);
        const float part = s.main.gauge;
        assert(part > .3f && s.main.slices == 2 && s.main.after() == 0 && s.spend(false) == 1 && s.main.gauge == part);
        assert(s.spend(false) == 0 && s.main.gauge == 0 && fabsf(s.main.until() - 1.5f) < .01f);
        wait(1.4f);
        assert(!s.ready(false));
        // Three at most. Then the gauge rests, full.
        wait(4.5f);
        assert(s.main.slices == 3 && s.main.gauge == 1);
        wait(30);
        assert(s.main.slices == 3 && s.main.gauge == 1 && s.spend(false) == 2 && s.main.gauge == 0);
        // From full, as many actions in ten seconds as the gauge gives: three, and one every 1.5 seconds.
        s.refill();
        int done = 0;
        for (int i = 0; i < 10 * hz; ++i) { if (s.ready(false)) s.spend(false), ++done; s.advance(1.f / hz); }
        assert(done == 9);
        // A critical hit gives a slice and leaves the gauge alone, a felled beast gives all of them.
        const int had = s.main.slices;
        const float on = s.main.gauge;
        s.spur();
        assert(s.main.slices == had + 1 && s.main.gauge == on);
        for (int i = 0; i < 9; ++i) s.spur();
        assert(s.main.slices == 3 && s.main.gauge == 1);
        // The shield fills by itself.
        assert(s.spend(true) == 2 && s.shield.gauge == 0 && s.main.slices == 3);
        s.spend(false), s.refill();
        assert(s.main.slices == 3 && s.shield.slices == 3 && s.shield.gauge == 1);
        // One long picture counts as much as many short ones.
        for (int i = 0; i < 3; ++i) s.spend(false);
        s.advance(3.75f);
        assert(s.main.slices == 2 && fabsf(s.main.gauge - .5f) < .01f);
    }
    assert(Stamina::power(0) == 1 && Stamina::power(2) > Stamina::power(1) && Stamina::misses(0) == 0 && Stamina::misses(2) > .05f);
}
