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
    assert(controls.member == 7 && controls.mainTarget(3) == 3);
    controls.toggle(7);
    assert(controls.locked);
    controls.browse(3, 7, true);
    assert(controls.decide() == Targeting::Self && controls.member == Targeting::None);
    controls.preview(3);
    controls.toggle(2);
    assert(controls.mainTarget(2) == 3 && controls.finish() == 3);
    assert(controls.focus == Targeting::Bar && controls.locked);
    controls.preview(Targeting::Self);
    assert(controls.finish() == Targeting::Self);
    controls.preview(-1);
    assert(controls.finish() == -1);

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
