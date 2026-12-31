#include "../feedback.h"
#include <cassert>
#include <cstdio>

int main() {
    for (int hz = 30; hz <= 60; hz *= 2) {
        Vibration v;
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
    puts("PASS vibration and beast moves");
}
