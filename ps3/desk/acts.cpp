#include "../acts.h"
#include <cassert>
#include <initializer_list>

int main() {
    for (int steps = 1; steps <= 4; steps *= 2) {
        Act a{1};
        for (int i = 1; i <= 110 * steps; ++i) {
            a.advance(1.f / (30 * steps), 65, 45);
            assert(a.more == (i >= 65 * steps));
            assert(a.time + (a.more ? 65 : 0) == float(i) / steps);
            assert((a.which < 0) == (i == 110 * steps));
        }
    }
    for (float yaw : {-3.f, 0.f, 3.f}) {
        assert(hitSide(yaw - yaw) == HitSide::Front);
        assert(hitSide(yaw + 1.57f - yaw) == HitSide::Left);
        assert(hitSide(yaw - 1.57f - yaw) == HitSide::Right);
        assert(hitSide(yaw + 3.14f - yaw) == HitSide::Back);
    }
    assert(hitSide(-6.2f) == HitSide::Front);
    assert(hitSide(4.71f) == HitSide::Right);
    Footwork step;
    for (float facing : {-3.f, 0.f, 3.f}) {
        step.choose(facing, facing);
        assert(step.direction == Footwork::Forward);
        step.choose(facing + .8f, facing);
        assert(step.direction == Footwork::Forward);
        step.choose(facing + 1.57f, facing);
        assert(step.direction == Footwork::Left);
        step.choose(facing + .78f, facing);
        assert(step.direction == Footwork::Left);
        step.choose(facing - 1.57f, facing);
        assert(step.direction == Footwork::Right);
        step.choose(facing + 3.14f, facing);
        assert(step.direction == Footwork::Back);
    }
    Act skill{1};
    for (int i = 1; i <= 160; ++i) {
        skill.advance(1.f / 60, 65, 45);
        assert(skill.recovered() == (i >= 160));
    }
    Act bite{1};
    bite.advance(20.5f / 30, 20, 40);
    assert(bite.more && fabsf(bite.time - .5f) < .001f);
    assert(bite.tracking(15) == 0);
    bite.time = 13;
    assert(bite.tracking(15) == .5f);
    bite.time = 15;
    assert(bite.tracking(15) == 1);
    Act fall{1};
    fall.stays = true;
    fall.advance(5, 60, 0);
    assert(fall.which == 1 && fall.time == 59);
    assert(Grip::forBody(1).draw == 8 && Grip::forBody(8).sheathe == 23);
}
