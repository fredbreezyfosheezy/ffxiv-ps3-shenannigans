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
        printf("%d Hz passed\n", hz);
    }
}
