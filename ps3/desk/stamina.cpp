// c++ -std=c++17 ps3/desk/stamina.cpp -o work/scratch/stamina-check
#include "../stamina.h"
#include <cassert>
#include <initializer_list>

int main() {
    for (int gap = -20; gap <= 20; ++gap) {
        const int bonus = gap < -5 ? -5 : gap > 5 ? 5 : gap;
        assert(Armoury::through(true, false, true, gap) == (60 - bonus) / 100.f);
        assert(Armoury::through(false, true, true, gap) == (80 - bonus) / 100.f);
        assert(Armoury::through(true, false, false, gap) == (75 - bonus) / 100.f);
        assert(Armoury::through(false, true, false, gap) == (90 - bonus) / 100.f);
        assert(Armoury::through(false, false, true, gap) == .4f);
        assert(Armoury::through(false, false, false, gap) == 1);
    }
    using A = Armoury;
    assert(Stamina::shielded(A::skill(A::Gladiator, 4)) && Stamina::shielded(A::skill(A::Gladiator, 2)));
    assert(!Stamina::shielded(A::skill(A::Lancer, 0)) && !Stamina::shielded(A::skill(A::Conjurer, 1)));
    for (int hz : {30, 60, 120}) {
        for (int i : {0, 1, 3}) {
            Stamina clock;
            clock.enabled = true;
            const auto &skill = A::skill(A::Lancer, i);
            const int frames = int(clock.recast(skill) * hz);
            clock.use(skill);
            clock.spend(true);
            for (int frame = 0; frame < frames; ++frame) {
                assert(clock.main.slices == 3 - clock.cost(skill) + frame * 4 / (17 * hz));
                assert(clock.wait(skill, 0) > 0 && clock.wait(A::skill(A::Gladiator, 0), 0) > 0);
                assert(clock.wait(A::skill(A::Gladiator, 2), 0) == 0);
                assert(fabsf(clock.until(false, 3) - (4.25f * clock.cost(skill) - float(frame) / hz)) < .001f);
                clock.advance(1.f / hz);
            }
            assert(clock.wait(skill, 0) == 0 && clock.main.slices == (i == 3 ? 1 : 2));
            clock.advance(clock.until(false, 3));
            assert(clock.main.slices == 3);
            assert(clock.shield.slices == 3);
            clock.use(skill);
            clock.spur();
            assert(clock.main.slices == 4 - clock.cost(skill) && clock.remaining > 0);
            clock.refill();
            assert(clock.shield.fill == 1.65f && clock.main.fill == 4.25f);
            assert(clock.wait(skill, 0) > 0);
            clock.advance(clock.duration);
            assert(clock.main.gauge == 1 && clock.main.slices == 3);
        }
        Stamina s;
        // Three quick thrusts spend the whole hand. The fourth waits beyond the recast.
        Stamina burst;
        burst.enabled = true;
        const auto &quick = A::skill(A::Lancer, 0);
        for (int left = 3; left; --left) {
            assert(burst.main.slices == left && !burst.wait(quick, 0));
            burst.use(quick);
            for (int frame = 0; frame < 3 * hz; ++frame) burst.advance(1.f / hz);
        }
        assert(!burst.wait(quick, 0) && !burst.ready(false));
        assert(fabsf(burst.until(false, 1) - 1.25f) < .001f);
        static_assert(Stamina::Fill == 4.25f && Stamina::ShieldFill == 1.65f);
        for (Stamina::Hand *hand : {&s.main, &s.shield}) {
            hand->take(3);
            for (int frame = 1; frame <= 13 * hz; ++frame) {
                hand->advance(1.f / hz);
                const int count = frame * 100 / ((hand == &s.main ? 425 : 165) * hz);
                assert(hand->slices == (count > 3 ? 3 : count));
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
        assert(fabsf(s.main.until(2) - 3.75f) < .001f);
        assert(!s.spend(false, 2) && s.main.slices == 1 && s.main.gauge > .11f);
        s.held = 1.2f;
        assert(s.charge() == 2);
        wait(3.8f);
        assert(s.charge() == 2 && Stamina::price(s.charge()) == 1);
        assert(s.spend(false, 2) == 1 && !s.main.slices && s.main.gauge == 0);
        assert(s.ready(false, 0) && !s.spend(false, 0) && s.main.slices == 0);
        assert(s.charge() == 1 && Stamina::price(1) == 0 && Stamina::price(0) == 0);
        // Even with the attack hand empty, a guard can spend the last shield slice.
        assert(s.spend(true, 2) == 2);
        const unsigned spent = s.shield.spent;
        assert(s.brace() && s.charge() == 0 && !s.catchBlow(false));
        assert(s.shield.spent == spent + 1 && !s.shield.slices && !s.main.slices);
        assert(!s.ready(true) && !s.ready(false));
        wait(.2f);
        assert(s.catchBlow(true) && !s.catchBlow(true) && !s.shield.slices);
        wait(.55f);
        assert(!s.brace());
        wait(1.25f); // It does not refill behind the guard.
        s.main.give();
        assert(!s.brace() && s.shield.gauge > .9f && s.main.holds());
        wait(.15f);
        const float progress = s.main.gauge;
        assert(s.brace() && !s.shield.slices && s.shield.gauge == 0);
        assert(s.main.slices == 1 && s.main.gauge == progress);
        s.shield.give();
        assert(!s.brace() && s.shield.slices == 1);
        wait(.47f);
        assert(!s.catchBlow(true) && s.shield.slices == 1 && s.shield.spent == spent + 2);
        wait(.06f);
        assert(s.brace() && !s.shield.slices);
        assert(!s.catchBlow(true, .46f) && s.catchBlow(true, .45f));
        // Held, it stays up after the good moment, takes a slice for each blow and breaks on the first without one.
        s.stop(), s.refill(), s.holding = true;
        assert(s.brace());
        wait(1);
        assert(s.up && s.shield.slices == 2 && !s.catchBlow(true) && !s.holdBlow(false));
        assert(s.holdBlow(true) && s.holdBlow(true) && s.up && !s.shield.slices);
        assert(s.holdBlow(true) && !s.up && !s.holdBlow(true));
        // Only holding it costs a slice a second, and then it drops.
        s.stop(), s.refill();
        assert(s.brace());
        wait(1.5f);
        assert(s.up && s.shield.slices == 1);
        wait(1);
        assert(s.up && !s.shield.slices);
        wait(.9f);
        assert(s.up);
        wait(.2f);
        assert(!s.up && s.holding);
        s.holding = false;
        s.refill();
        for (int left = 2; left >= 0; --left) assert(s.ready(false) && s.spend(false) == left && s.main.slices == left);
        assert(!s.ready(false) && s.main.gauge == 0 && s.shield.slices == 3 && s.shield.gauge == 1); // The other hand keeps its own.
        assert(s.spend(false) == 0 && s.main.slices == 0);
        // The gauge fills in 4.25 seconds, becomes a slice and begins again.
        assert(fabsf(s.main.until() - Stamina::Fill) < .01f);
        wait(4.2f);
        assert(!s.ready(false) && s.main.gauge > .9f);
        wait(.2f);
        assert(s.main.slices == 1 && s.main.gauge < .1f && s.main.until() == 0);
        // Free attacks leave the next slice alone. A heavy swing restarts that hand's refill.
        s.refill();
        assert(s.spend(false) == 2);
        wait(4.2f);
        const float part = s.main.gauge;
        assert(part > .95f && s.main.slices == 2);
        s.spend(false, Stamina::price(0));
        s.spend(false, Stamina::price(1));
        s.spend(true);
        assert(s.main.gauge == part && s.main.spent == 1);
        assert(s.spend(false, Stamina::price(2)) == 1);
        assert(s.main.slices == 1 && s.main.spent == 2 && s.main.gauge == 0 && s.main.until(2) == Stamina::Fill);
        wait(4.2f);
        assert(!s.ready(false, 2) && s.main.slices == 1);
        wait(.1f);
        assert(s.ready(false, 2) && s.main.slices == 2);
        assert(s.spend(false) == 1);
        assert(s.spend(false) == 0 && s.main.gauge == 0 && fabsf(s.main.until() - Stamina::Fill) < .01f);
        wait(4.2f);
        assert(!s.ready(false));
        // Three at most. Then the gauge rests, full.
        wait(8.6f);
        assert(s.main.slices == 3 && s.main.gauge == 1);
        wait(30);
        assert(s.main.slices == 3 && s.main.gauge == 1 && s.spend(false) == 2 && s.main.gauge == 0);
        // From full, as many actions in ten seconds as the gauge gives: three, and one every 4.25 seconds.
        s.refill();
        int done = 0;
        for (int i = 0; i < 10 * hz; ++i) { if (s.ready(false)) s.spend(false), ++done; s.advance(1.f / hz); }
        assert(done == 5);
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
