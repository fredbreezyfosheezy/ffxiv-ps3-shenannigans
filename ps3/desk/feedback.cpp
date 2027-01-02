#include "../feedback.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main() {
    for (int hz = 30; hz <= 120; hz *= 2) {
        const float step = 1.f / hz;
        ActionLight light;
        light.follow(false, true, step);
        assert(!light.brightness());
        light.follow(true, true, step);
        light.follow(false, false, step); // Still out of reach when the last slice came back.
        light.follow(false, true, step);
        assert(!light.brightness());
        light.follow(true, true, step);
        light.follow(false, true, step);
        for (int i = 0; i < hz / 12; ++i) light.follow(false, true, step);
        assert(light.brightness() > .96f && light.brightness() <= 1.001f);
        for (int i = 0; i < hz / 3; ++i) light.follow(false, true, step);
        assert(!light.brightness());
        light.follow(true, true, step);
        light.follow(false, true, step);
        light.follow(false, true, step);
        assert(light.brightness() > 0);
        light.follow(true, true, step);
        assert(!light.brightness());

        LockArrows darts;
        for (int i = 0; i < hz / 4; ++i) darts.follow(true, step);
        assert(darts.amount == 1);
        for (int i = 0; i < hz / 10; ++i) darts.follow(false, step);
        assert(fabsf(darts.amount - .5f) < .001f);
        darts.follow(true, step);
        assert(darts.amount > .5f && darts.amount < .7f);
        for (int i = 0; i < hz / 4; ++i) darts.follow(false, step);
        assert(!darts.amount);
        Vibration v;
        v.guardCue(true);
        assert(v.small > 0 && v.power == 150);
        v.brace();
        assert(v.power == 70 && v.large < .1f);
        for (int i = 0; i < hz / 4; ++i) v.advance(step), v.guardCue(true);
        assert(!v.power);
        v.guardCue(false), v.guardCue(true);
        assert(v.power == 150);
        v.guard();
        v.guardCue(false), v.guardCue(true);
        assert(v.small > 0 && v.power == 210);
        for (int i = 0; i < hz / 6 + 1; ++i) v.advance(step);
        assert(!v.power && !v.small);
        v.hit(false, false);
        assert(v.power && v.small > 0);
        const unsigned plain = v.power;
        v.hit(true, false);
        assert(v.power > plain);
        v.hurt(true);
        const unsigned strong = v.power;
        v.hit(false, false);
        assert(v.power == strong);
        for (int i = 0; i < hz / 5; ++i) v.advance(1.f / hz);
        assert(v.power == strong && !v.small);
        for (int i = 0; i < hz / 5; ++i) v.advance(1.f / hz);
        assert(!v.power && !v.small);
    }
    for (unsigned body : {0, 1, 2, 4, 5, 6, 10, 11, 12, 13}) for (bool second : {false, true}) {
        const BeastBlow b = BeastBlow::of(body, second);
        assert(b.contact >= 15 && b.contact <= 30 && b.call <= b.strike && b.strike < b.contact);
    }
    assert(BeastBlow::of(0, false).contact == 20 && BeastBlow::of(12, false).contact == 30 && BeastBlow::of(10, true).contact == 15);
    using M = BeastMove;
    for (unsigned body = 0; body < 7; body++) {
        assert(!M::choose(body, 1).name && !M::choose(body, 3).name);
        assert(bool(M::choose(body, 2).name) == (body >= 4));
    }
    const M flip = M::choose(4, 2), tail = M::choose(4, 5);
    assert(flip.kind == M::Flip && !flip.lands(2, 0));
    assert(tail.kind == M::Tail && tail.lands(6, 3.14f) && !tail.lands(6.1f, 0));
    assert(M::choose(4, 2, 1).kind == M::Tail);
    assert(M::choose(5, 2).lands(4, .1f) && !M::choose(5, 2).lands(1, -.5f));
    assert(M::choose(6, 2).lands(2, .5f) && !M::choose(6, 2).lands(2, 1));
    puts("PASS action lights, lock arrows, vibration and beast moves");
}
