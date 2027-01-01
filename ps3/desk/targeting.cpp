#include <initializer_list>
#include "../targeting.h"
#include "../lock.h"
#include <cassert>

int main() {
    TargetOrder nearest{0, -1, 640};
    nearest.confirm(0, 2.01f, .49f);
    nearest.confirm(1, 50.01f, 1);
    assert(nearest.choice == -1);
    nearest.confirm(1, 4, .5f);
    assert(nearest.choice == 1);
    nearest.confirm(2, 9, 1);
    assert(nearest.choice == 2);
    nearest.confirm(3, 2, -1);
    assert(nearest.choice == 3);
    nearest.confirm(2, 1, 0);
    assert(nearest.choice == 2);
    // R2 has no point-blank exception. In front, a nearer flanking beast beats one straight ahead.
    assert(!TargetOrder::ahead(0, 0, -1, -1, 100));
    assert(!TargetOrder::ahead(1, 0, 0, 0, 100));
    assert(!TargetOrder::ahead(2, 0, 1, 1, 100));
    assert(TargetOrder::ahead(3, 0, 2, 2, 16));
    assert(!TargetOrder::ahead(0, 0, 4, 4, 13));
    assert(!TargetOrder::ahead(0, 0, 4, 4, 16)); // Keep the first on a tie
    assert(TargetOrder::ahead(0, 0, 50, 50, 2501));
    assert(!TargetOrder::ahead(0, 1, 50, 50, 2600));
    const float x[] = {100, 400, 400, 900};
    for (int d : {-1, 1}) for (int from = -1; from < 4; ++from) {
        TargetOrder order{d, from, from < 0 ? 640 : x[from]};
        for (int i = 3; i >= 0; --i) order.consider(i, x[i]);
        assert(order.choice == (from < 0 ? (d > 0 ? 3 : 2) : (from + d + 4) % 4));
    }
    Targeting controls;
    assert(Targeting::Self != Targeting::None);
    assert(controls.party(-1, 7, false) == Targeting::Self);
    assert(controls.party(-1, 7, true) == 7);
    assert(controls.party(7, 7, true) == Targeting::Self);
    assert(controls.party(Targeting::Self, 7, false) == 7);
    assert(controls.party(3, -1, true) == Targeting::Self);
    controls.toggle(Targeting::Self);
    assert(!controls.locked);
    controls.toggle(3);
    assert(controls.locked);
    controls.toggle(3);
    assert(!controls.locked);
    controls.toggle(3);
    controls.browse(3, 7, true);
    assert(controls.member == 7 && controls.locked);
    controls.toggle(7);
    assert(controls.locked);
    controls.browse(3, 7, true);
    assert(controls.decide() == Targeting::Self && controls.member == Targeting::None && controls.locked);

    // He turns to his party and back to the enemy. The camera is free meanwhile and locks again on the same one only.
    for (bool lock : {false, true}) for (int next : {3, 4}) {
        Targeting t;
        t.locked = lock;
        t.leave(3);
        assert(!t.locked && t.enemy == 3);
        t.leave(Targeting::None); // From one of them to the other
        assert(t.enemy == 3);
        t.back(next);
        assert(t.locked == (lock && next == 3) && t.enemy == Targeting::None && !t.held && !t.bar);
    }

    for (int hz : {30, 60, 120}) {
        CameraTrigger trigger;
        Targeting t;
        const float dt = 1.f / hz;
        assert(trigger.update(true, true, false, 0, dt)); // Behind him immediately with no opponent
        assert(!trigger.update(false, true, false, 0, dt));
        assert(!trigger.update(true, true, true, 0, dt));
        assert(trigger.update(false, true, true, 0, dt)); // Tap in combat
        assert(!trigger.update(true, true, false, 1, dt, true));
        assert(trigger.mode == CameraTrigger::Seeking);
        assert(trigger.update(false, true, false, 2, dt, true) && trigger.heading == 1);
        for (int i = 0; i < hz / 2; ++i) {
            assert(!trigger.update(true, true, false, 0, dt, true));
            if (trigger.mode == CameraTrigger::Hold) {
                assert(i * dt >= .15f && (i - 1) * dt < .15f);
                break;
            }
        }
        assert(trigger.mode == CameraTrigger::Hold);
        // Losing a target during a hold must not start a second search or a tap.
        assert(!trigger.update(true, true, false, 0, dt, true) && trigger.mode == CameraTrigger::Cancelled);
        assert(!trigger.update(false, true, false, 0, dt, true));
        assert(!trigger.update(true, true, false, 0, dt, true));
        assert(!trigger.update(true, false, false, 0, dt, true));
        assert(!trigger.update(false, true, false, 0, dt, true));
        // He changes direction before release, then keeps running through the entire camera movement.
        for (bool enemy : {false, true}) {
            Center center;
            float yaw = -1, height = 2;
            for (int i = 0; i < hz * 2; ++i) {
                const bool forward = trigger.update(i < hz / 10, true, enemy, .4f + i * dt, dt);
                if (forward) center.begin(trigger.heading);
                center.live(yaw, height, dt);
                assert(trigger.mode != CameraTrigger::Hold);
            }
            assert(!center.on && fabsf(yaw - .4f) < .001f);
        }
        // A deliberate hold without a target still follows until released.
        for (int i = 0; i < hz; ++i) assert(trigger.update(true, true, false, i * dt, dt));
        assert(fabsf(trigger.heading - (1 - dt)) < .001f);
        assert(!trigger.update(false, true, false, 2, dt));
        for (int i = 0; i <= hz / 2; i++) {
            assert(!trigger.update(true, true, true, 0, dt));
            assert((trigger.mode == CameraTrigger::Hold) == (i * dt >= .15f));
        }
        t.gripping = true;
        assert(t.tracking() && !t.locked);
        t.leave(3), t.back(3);
        assert(!t.tracking());
        t.toggle(3), t.gripping = true;
        assert(!trigger.update(false, true, true, 0, dt));
        t.gripping = false;
        assert(t.tracking()); // A lock set with R3 survives release
        t.toggle(3);
        assert(!t.tracking());
        for (bool enemy : {false, true}) {
            for (int i = 0; i < hz / 2; i++) trigger.update(true, true, true, 0, dt);
            assert(!trigger.update(true, !enemy, enemy, 0, dt)); // Lost target or opened the map
            assert(!trigger.update(true, true, true, 0, dt) && trigger.mode == CameraTrigger::Cancelled);
            assert(!trigger.update(false, true, true, 0, dt));
        }

        CameraArc arc;
        using View = CameraArc::View;
        const View goal{3.14159f, 0, 6};
        View v = arc.swing(goal, true, {0, 0, 6}, 0, 0, dt);
        assert(v.yaw > 0 && v.yaw < .2f && v.range == 6);
        for (int i = 1; i < hz * 2; ++i) {
            v = arc.swing(goal, false, {}, 0, 0, dt);
            assert(v.range == 6);
            if (i + 1 == hz / 2) assert(fabsf(v.yaw - goal.yaw) < .06f);
        }
        assert(!arc.left && v.yaw == goal.yaw);
        // Cross the angle seam by the short route, then turn back mid-swing at a wall.
        const View other{-3.10f, .3f, 6};
        v = arc.swing(other, true, {.04f, 0, -1}, 3.08f, -.1f, dt);
        assert(fabsf(CameraArc::turn(v.yaw - 3.10f)) < .01f && v.range < 1.3f);
        const LockedCamera::Point forward{sinf(v.yaw), 0, cosf(v.yaw)};
        const View look = arc.aim(other, v, forward, {0, 0, -7});
        assert(fabsf(CameraArc::turn(look.yaw - 3.08f)) < .02f && fabsf(look.pitch + .1f) < .03f);
        const View release = arc.swing(look, true, forward, look.yaw, look.pitch, dt);
        assert(fabsf(CameraArc::turn(release.yaw - v.yaw)) < .01f);
    }

    const float start[] = {0, 2, -6};
    const LockedCamera::Point player{0, 1.5f, 0}, foe{0, 1.5f, 10};
    for (int fps : {30, 60}) {
        LockedCamera camera;
        const float dt = 1.f / fps;
        camera.update(1, player, foe, 0, 6, 0, 0, dt, start);
        assert(fabsf(camera.focus.z - 7) < .001f && fabsf(camera.eye.y - 2) < .001f);
        camera.update(1, player, {2, 1.5f, 10}, 0, 6, 0, 0, dt, start);
        assert(fabsf(camera.focus.x - 1.4f * 15 / fps) < .001f);
        for (int i = 0; i < fps; ++i) camera.update(1, player, foe, 0, 6, 1, 0, dt, start);
        assert(fabsf(camera.angle - 1.2f) < .001f && camera.eye.x > 0);
        for (int i = 0; i < fps; ++i) camera.update(1, player, foe, 0, 6, 1, 1, dt, start);
        assert(fabsf(camera.angle - 1.9198622f) < .001f && camera.eye.y <= 3);
        for (int i = 0; i < 5 * fps; ++i) camera.update(1, player, foe, 0, 6, 0, -1, dt, start);
        assert(camera.angle < .001f && camera.eye.y >= 0);
        camera.update(2, player, player, 0, 1.5f, 0, 0, dt, start);
        assert(camera.angle == 0 && isfinite(camera.eye.length()));
    }
}
