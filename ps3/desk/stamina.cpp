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
        const auto wait = [&](float seconds, bool drawn = true) { for (int i = 0; i < int(seconds * hz + .5f); ++i) s.advance(1.f / hz, drawn); };
        // Off: always ready, costs nothing, gathers nothing.
        wait(20);
        assert(s.ready(false) && s.spend(false) == 0 && s.main.full() && s.main.effect == 0);
        s.enabled = true;
        // An action empties its own hand only, and nothing works before that one is full again.
        assert(s.ready(false) && s.spend(false) == 0 && s.main.gauge == 0 && s.shield.full());
        wait(4.1f);
        assert(!s.ready(false) && s.ready(true) && s.main.effect == 0);
        wait(.2f);
        assert(s.ready(false));
        // One step every 2.4 seconds, three at most, and the action takes them all.
        for (int step = 0; step < 3; ++step) { assert(int(s.main.effect) == step); wait(2.45f); }
        wait(30);
        assert(s.main.effect == 3 && s.spend(false) == 3 && s.main.effect == 0);
        // The shield gathers by itself. Putting the weapon away loses the steps, but not the gauge.
        assert(s.spend(true) == 3);
        wait(7);
        assert(int(s.shield.effect) == 1);
        wait(.1f, false);
        assert(s.shield.effect == 0 && s.ready(true));
    }
    assert(Stamina::power(0) == 1 && Stamina::power(3) > Stamina::power(2) && Stamina::misses(0) == 0 && Stamina::misses(3) > .1f);
}
