// c++ -std=c++17 ps3/desk/travel.cpp -o work/scratch/travel && work/scratch/travel
#include "../travel.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>

static void closeEnough(float actual, float expected) {
    assert(fabsf(actual - expected) < .0001f);
}

int main() {
    for (int hz : {30, 60, 120}) {
        const float dt = 1.f / hz;
        Orbit camera;
        float yaw = 0, speed = 0;
        Pace pace;
        Meant intent;
        for (int i = 0; i < hz; i++) {
            camera.turn(yaw, 1, 1, dt);
            speed = pace.advance(2, speed, 5, dt);
            if (i + 1 == hz / 2) closeEnough(speed, 5 * sqrtf(.5f));
        }
        closeEnough(yaw, -1.875f);
        closeEnough(camera.height, 5);
        closeEnough(speed, 5);
        for (float distance : {1.5f, 4.5f, 10.f}) {
            closeEnough(camera.range(distance) * cosf(camera.pitch(distance)), distance);
            closeEnough(-camera.range(distance) * sinf(camera.pitch(distance)), 5);
        }
        for (int i = 0; i < hz / 3; i++) speed = pace.advance(0, speed, 0, dt);
        closeEnough(speed, 0);
        camera.height = 8;
        for (int i = 0; i < hz / 30; i++) camera.turn(yaw, 0, 0, dt);
        closeEnough(camera.height, 7);
        for (int i = 0; i < hz / 10; i++) {
            intent.hear(0, .5f, .5f, dt);
            assert(!intent.how);
        }
        intent.hear(0, .5f, .5f, dt);
        assert(intent.how == 1);
        intent.hear(0, 1, 1, dt);
        assert(intent.how == 2);
        intent.hear(.6f, 0, .6f, dt);
        assert(intent.how == 2 && intent.x == .6f);
        intent.hear(0, 0, 0, dt);
        assert(!intent.how);
        // The view goes back behind him within half a second or so, without a jump and hardly past him, the short way round.
        for (float from : {3.f, -2.f, 9.f}) {
            Center center;
            const float behind = -3;
            float at = from, height = 4, over = 0;
            const float first = remainderf(at - behind, 6.2831853f);
            center.begin(behind);
            int steps = 0;
            for (; center.on && steps < 3 * hz; steps++) {
                const float was = at;
                center.live(at, height, dt);
                const float off = remainderf(at - behind, 6.2831853f);
                assert(fabsf(remainderf(at - was, 6.2831853f)) < fabsf(first) * 4.5f * dt + .003f);
                if (off * first < 0) over = fmaxf(over, fabsf(off));
            }
            assert(!center.on && steps < 1.2f * hz && over < .03f * fabsf(first) + .002f);
            closeEnough(height, .5f);
        }
        Autorun run;
        float x = 0, z = 0;
        run.press(true), run.press(true), run.hear(x, z);
        assert(run.on && z == 1);
        run.press(false), x = .3f, z = 0, run.hear(x, z);
        assert(run.on && x == 1);
        x = 0, z = -1, run.hear(x, z);
        assert(!run.on && z == -1);
        run.press(true), run.press(false), run.press(true);
        assert(!run.on);
        // Hold through sheathing, then through drawing again.
        Shoulder side;
        Autorun legs;
        auto hold = [&](bool down, bool guarding) { side.hear(down, guarding), legs.press(side.run()); };
        hold(true, true);
        assert(side.brace() && !legs.on);
        hold(true, false);
        assert(side.brace() && !legs.on);
        hold(false, false), hold(true, false);
        assert(!side.brace() && legs.on);
        hold(true, true);
        assert(!side.brace() && side.run());
        legs.on = false; // Drawing ends autorun in main.cpp.
        hold(true, false);
        assert(!legs.on);
        hold(false, true), hold(true, true);
        assert(side.brace() && !legs.on);
        float distance = 5;
        for (int i = 0; i < hz; i++) distance = zoomed(distance, -1, 1.5f, 10, dt);
        closeEnough(distance, 1.5f);
        printf("%d Hz passed\n", hz);
    }
}
