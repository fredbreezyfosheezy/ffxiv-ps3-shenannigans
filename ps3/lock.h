#pragma once
#include <math.h>
#include "travel.h"

// Windows CameraActorContextTPS_Lock. The two points move independently.
// Feed the proposed eye through the viewer's wall clearance before looking at focus.
struct LockedCamera {
    struct Point {
        float x, y, z;
        Point operator+(Point p) const { return {x+p.x, y+p.y, z+p.z}; }
        Point operator-(Point p) const { return {x-p.x, y-p.y, z-p.z}; }
        Point operator*(float k) const { return {x*k, y*k, z*k}; }
        float flat() const { return sqrtf(x*x + z*z); }
        float length() const { return sqrtf(x*x + y*y + z*z); }
    };
    Point eye = {}, focus = {}, wanted = {};
    float angle = 0, height = .5f;
    int who = -1;

    void step(Point player, Point target, float floor, float zoom, float across, float vertical, float ticks) {
        const float share = .3f + .6f * fabsf(angle) / 2.0943951f;
        const Point look = target + (player - target) * share;
        Point back = wanted - look;
        const float distance = back.length();
        height = fmaxf(-5, fminf(8, height + vertical * .15f * ticks));
        const float ease = fminf(1, .5f * ticks);
        if (!vertical && height > 6) height += (6 - height) * ease;
        if (across) {
            // Move sideways as well as turning the preferred view about the player.
            const float slide = across * 1.5f * ticks / (1 + .5f * distance);
            if (back.flat() > .0001f) back = back + Point{-back.z, 0, back.x} * (slide / back.flat());
            angle = fmaxf(-1.9198622f, fminf(1.9198622f, angle + across * .04f * ticks));
        } else angle -= copysignf(fminf(.03f, fabsf(angle) * .1f) * ticks, angle);

        const Point axis = player - target;
        const float span = axis.length();
        Point along = span > .0001f ? axis * (1 / span) : Point{0, 0, -1};
        const float flat = along.flat();
        const Point side = flat > .0001f ? Point{-along.z / flat, 0, along.x / flat} : Point{1, 0, 0};
        const Point ideal = player + (along * cosf(angle) + side * sinf(angle)) * zoom + Point{0, .5f, 0};
        const float radius = (ideal - (target + axis * (.3f + .6f * fabsf(angle) / 2.0943951f))).length();
        const float near = fminf(4, zoom - .3f);
        const float limit = near + (1.5f - near) * fminf(1, radius / 15);
        const float magnitude = back.length();
        wanted = magnitude > .0001f ? look + back * (radius / magnitude) : ideal;
        const Point delta = wanted - ideal;
        if (delta.flat() > limit) wanted = ideal + delta * (limit / delta.flat());
        const float ceiling = floor + fminf(3, zoom - .3f);
        wanted.y = fmaxf(floor, fminf(ceiling, look.y + height));
        if (wanted.y == ceiling) height = ceiling - look.y;
        eye = eye + (wanted - eye) * ease;
        focus = focus + (look - focus) * ease;
    }
    void update(int id, Point player, Point target, float floor, float zoom, float across, float vertical, float seconds, const float *previous) {
        if (id != who) {
            who = id;
            angle = 0, height = .5f;
            eye = wanted = {previous[0], previous[1], previous[2]};
            focus = target + (player - target) * .3f;
            for (int i = 0; i < 30; ++i) step(player, target, floor, zoom, 0, 0, 1);
        }
        step(player, target, floor, zoom, across, vertical, seconds * 30);
    }
};

// The lock solver gives the destination. Swing round the player to get there, even for a foe directly behind him.
struct CameraArc {
    using Point = LockedCamera::Point;
    struct View {
        float yaw, pitch, range;
        static View along(Point d, float fallback) {
            const float flat = d.flat();
            return {flat > .001f ? atan2f(d.x, d.z) : fallback, atan2f(d.y, fmaxf(.001f, flat)), fmaxf(.45f, d.length())};
        }
    };
    View offset = {};
    float left = 0, speed = 0, side = 0, rise = 0;
    static float turn(float angle) { return remainderf(angle, 6.2831853f); }
    View swing(View goal, bool change, Point previous, float yaw, float pitch, float seconds) {
        if (change) {
            const View start = View::along(previous, yaw);
            offset = {turn(start.yaw - goal.yaw), start.pitch - goal.pitch, start.range - goal.range};
            side = turn(yaw - start.yaw), rise = pitch - start.pitch;
            left = 1, speed = 0;
        }
        if (!left) return goal;
        Center::spring(left, speed, seconds);
        if (fabsf(left) < .0005f && fabsf(speed) < .005f) left = 0;
        return {goal.yaw + offset.yaw * left, goal.pitch + offset.pitch * left, fmaxf(.45f, goal.range + offset.range * left)};
    }
    // Apply the same turn to the line of sight. Aiming straight at the enemy mid-turn could look back through the player.
    View aim(View goal, View current, Point forward, Point focus) const {
        if (!left) return View::along(focus + forward, goal.yaw);
        const float distance = forward.length(), flat = distance * cosf(goal.pitch);
        const Point end{flat * sinf(goal.yaw), distance * sinf(goal.pitch), flat * cosf(goal.yaw)};
        const View look = View::along(focus + end, goal.yaw);
        return {current.yaw + side * left + turn(look.yaw - goal.yaw) * (1 - left),
                current.pitch + rise * left + (look.pitch - goal.pitch) * (1 - left), distance};
    }
};
