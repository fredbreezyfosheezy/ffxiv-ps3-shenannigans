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
        static_assert(Stamina::Fill == 1.65f);
        for (Stamina::Hand *hand : {&s.main, &s.shield}) {
            hand->take(3);
            for (int frame = 1; frame <= 5 * hz; ++frame) {
                hand->advance(1.f / hz);
                assert(hand->slices == frame * 100 / (165 * hz));
            }
            assert(hand->gauge == 1);
        }
        const auto wait = [&](float seconds) { for (int i = 0; i < int(seconds * hz + .5f); ++i) s.advance(1.f / hz); };
        // Off: always ready, costs nothing.
        wait(20);
        assert(s.ready(false) && s.spend(false) == 0 && s.main.slices == 3);
        s.enabled = true;
        // Only physical actions need a slice. The shield has its own even for Aegis Boon.
        for (int i = 0; i < A::Skills; ++i) assert(Stamina::cost(A::skill(A::Conjurer, i)) == 0);
        assert(Stamina::cost(A::skill(A::Lancer, 2)) == 1 && !Stamina::cost(A::skill(A::Lancer, 4)));
        assert(Stamina::cost(A::skill(A::Lancer, 3)) == 3 && Stamina::cost(A::skill(A::Lancer, 0)) == 1);
        assert(Stamina::cost(A::skill(A::Lancer, 1)) == 2 && Stamina::cost(A::skill(A::Gladiator, 1)) == 2);
        assert(s.recast(A::skill(A::Lancer, 3)) == 8 && s.recast(A::skill(A::Lancer, 1)) == 5 && s.recast(A::skill(A::Lancer, 0)) == 3);
        assert(Stamina::cost(A::skill(A::Gladiator, 4)) == 1 && Stamina::cost(A::skill(A::Gladiator, 3)) == 0);
        assert(s.spend(false, 2) == 2 && s.main.slices == 1 && !s.ready(false, 2));
        wait(.5f);
        assert(fabsf(s.main.until(2) - 1.15f) < .001f);
        assert(!s.spend(false, 2) && s.main.slices == 1 && s.main.gauge > .3f);
        s.held = 1.2f;
        assert(s.charge() == 2);
        wait(1.2f);
        assert(s.charge() == 2 && Stamina::price(s.charge()) == 1);
        assert(s.spend(false, 2) == 1 && !s.main.slices && s.main.gauge == 0);
        assert(s.ready(false, 0) && !s.spend(false, 0) && s.main.slices == 0);
        assert(s.charge() == 1 && Stamina::price(1) == 0 && Stamina::price(0) == 0);
        assert(s.brace() && s.charge() == 0 && !s.catchBlow(false));
        wait(.2f);
        assert(s.catchBlow(true) && !s.catchBlow(true) && s.main.slices == 1 && !s.brace());
        wait(1.4f);
        assert(s.brace());
        wait(.4f);
        assert(!s.catchBlow(true));
        s.refill();
        for (int left = 2; left >= 0; --left) assert(s.ready(false) && s.spend(false) == left && s.main.slices == left);
        assert(!s.ready(false) && s.main.gauge == 0 && s.shield.slices == 3 && s.shield.gauge == 1); // The other hand keeps its own.
        assert(s.spend(false) == 0 && s.main.slices == 0);
        // The gauge fills in 1.65 seconds, becomes a slice and begins again.
        assert(fabsf(s.main.until() - Stamina::Fill) < .01f);
        wait(1.6f);
        assert(!s.ready(false) && s.main.gauge > .9f);
        wait(.2f);
        assert(s.main.slices == 1 && s.main.gauge < .1f && s.main.until() == 0);
        // Free attacks leave the next slice alone. True Thrust restarts that hand's refill.
        s.refill();
        assert(s.spend(false) == 2);
        wait(1.6f);
        const float part = s.main.gauge;
        assert(part > .95f && s.main.slices == 2);
        s.spend(false, Stamina::price(0));
        s.spend(false, Stamina::price(1));
        s.spend(true);
        assert(s.main.gauge == part && s.main.spent == 1);
        const auto &thrust = A::skill(A::Lancer, 0);
        assert(s.spend(Stamina::shielded(thrust), Stamina::cost(thrust)) == 1);
        assert(s.main.slices == 1 && s.main.spent == 2 && s.main.gauge == 0 && s.main.until(2) == Stamina::Fill);
        wait(1.6f);
        assert(!s.ready(false, 2) && s.main.slices == 1);
        wait(.1f);
        assert(s.ready(false, 2) && s.main.slices == 2);
        assert(s.spend(false) == 1);
        assert(s.spend(false) == 0 && s.main.gauge == 0 && fabsf(s.main.until() - Stamina::Fill) < .01f);
        wait(1.6f);
        assert(!s.ready(false));
        // Three at most. Then the gauge rests, full.
        wait(4.5f);
        assert(s.main.slices == 3 && s.main.gauge == 1);
        wait(30);
        assert(s.main.slices == 3 && s.main.gauge == 1 && s.spend(false) == 2 && s.main.gauge == 0);
        // From full, as many actions in ten seconds as the gauge gives: three, and one every 1.65 seconds.
        s.refill();
        int done = 0;
        for (int i = 0; i < 10 * hz; ++i) { if (s.ready(false)) s.spend(false), ++done; s.advance(1.f / hz); }
        // At 30 Hz a refill from empty lands on frame 50. Spending it clears the half-frame surplus.
        assert(done == (hz == 30 ? 8 : 9));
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
        s.advance(2.5f * Stamina::Fill);
        assert(s.main.slices == 2 && fabsf(s.main.gauge - .5f) < .01f);
    }
    assert(Stamina::power(0) == 1 && Stamina::power(2) > Stamina::power(1) && Stamina::power(2) == 1.2f);
    assert(Stamina::strength(0) * 2 == Stamina::strength(1) && Stamina::strength(2) > Stamina::strength(1));
    assert(Stamina::tp(0) * 3 >= 1000 && Stamina::tp(1) * 2 == 1000 && Stamina::tp(2) + Stamina::tp(0) >= 1000);
}
