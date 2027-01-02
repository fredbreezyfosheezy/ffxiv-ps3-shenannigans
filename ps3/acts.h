#pragma once
#include <math.h>

// WeaponAutoConst in bid/base/0000, in the order of fight.py PEOPLES.
struct Grip {
    int draw = 7, sheathe = 25;
    static Grip forBody(unsigned index) {
        static constexpr Grip frames[] = {{7,25}, {8,24}, {7,25}, {8,24}, {7,26}, {7,26}, {7,25}, {8,24}, {8,23}};
        return index < sizeof frames / sizeof *frames ? frames[index] : Grip{};
    }
    // Whether the hand has it now. was: whether it had it a moment ago
    bool holds(bool drawn, bool drawing, bool sheathing, float frame, bool was) const {
        if (drawing) return was || frame >= draw;
        if (sheathing) return was && frame < sheathe;
        return drawn;
    }
};

// The two clips have separate clocks. Their command blocks count the entire first clip.
struct Act {
    int which = -1;
    float time = 0, much = 0;
    bool more = false, stays = false;
    float most = 1;
    bool waits = false; // Stays at the end of the first clip until something calls for the second
    bool falls = false; // Goes back through the first clip, to where it began

    bool recovered() const { return which >= 0 && more && time >= 15; }

    void advance(float seconds, float first, float second) {
        if (which < 0) return;
        time += (falls ? -24 : 30) * seconds; // Down a little slower than up
        much = fminf(1, much + seconds / .09f);
        if (falls) {
            much = fminf(much, time / 4);
            if (time <= 0) which = -1;
            return;
        }
        if (waits && !more) { time = fminf(time, first - 1); return; }
        if (!more && second > 0) {
            if (time < first) return;
            time -= first;
            more = true;
        }
        const float length = more ? second : first;
        if (stays) time = fminf(time, length - 1);
        else if (time >= length) which = -1;
        else much = fminf(much, (length - time) / 6);
    }

    // Ease the extra head and chest turn back in as the command ends.
    float tracking(float until) const {
        return 1 - much * fminf(1, fmaxf(0, (until - time) * .25f));
    }
};

// The movement stick stays camera-relative. Only the choice of clip is relative to the enemy.
struct Footwork {
    enum Direction { Forward, Left, Right, Back };
    Direction direction = Forward;
    float heading = 0;
    void choose(float travel, float facing) {
        heading = travel;
        const float side = sinf(travel - facing), front = cosf(travel - facing);
        const float score[] = {front, side, -side, -front};
        // Leave a little room on diagonals so a moving target cannot restart the blend every tick.
        for (int i = Forward; i <= Back; i++)
            if (score[i] > score[direction] + .1f) direction = Direction(i);
    }
};

// Battle damage selector at 0x7bbdd0. Positive local X points to the character's left.
enum class HitSide { Front = 1, Right = 2, Back = 4, Left = 8 };
inline HitSide hitSide(float bearing) {
    const float x = sinf(bearing), z = cosf(bearing);
    if (fabsf(x) > fabsf(z)) return x > 0 ? HitSide::Left : HitSide::Right;
    return z > 0 ? HitSide::Front : HitSide::Back;
}
