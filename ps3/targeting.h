#pragma once

// Order by screen position, then by crowd index for overlapping names.
// Start from the middle and wrap once at the edge.
struct TargetOrder {
    static constexpr float range = 50;
    // The client compares horizontal distance and the dot with the player's forward vector.
    void confirm(int who, float distance, float facing) {
        if (distance > range || (distance > 2 && facing < .5f)) return;
        const float score = .75f * (range - distance) + .25f * 90 * (distance <= 2 ? 1 : facing);
        if (score > best) best = score, choice = who;
    }
    int direction, current;
    float origin;
    int choice = -1;
    float best = 0;
    bool wrapped = false;

    // For R2 distance wins inside the forward cone. Even at arm's length, never turn round for a nearer beast.
    static bool ahead(float x, float y, float z, float forward, float bestSquared) {
        const float flat = x*x + z*z, squared = flat + y*y;
        return forward > 0 && 4 * forward * forward >= flat && squared <= range * range && squared < bestSquared;
    }

    void consider(int who, float x) {
        if (who == current) return;
        const float distance = direction * (x - origin);
        const bool wrap = direction && (distance < 0 || (distance == 0 && current >= 0 && (who - current) * direction < 0));
        if (choice >= 0 && (wrap != wrapped ? wrap :
            distance != best ? distance > best : (who - choice) * direction >= 0)) return;
        choice = who, best = distance, wrapped = wrap;
    }
};

struct Targeting {
    static constexpr int Self = -2, None = -1;
    static int party(int current, int companion, bool down) {
        if (companion < 0 || current == companion) return Self;
        return current == Self || down ? companion : Self;
    }
    // Browsing the party leaves the main cursor and its camera alone.
    int member = None;
    void browse(int current, int companion, bool down) {
        member = party(member == None ? current : member, companion, down);
    }
    int decide() { const int choice = member; member = None; return choice; }
    // R3 stays set across a temporary R2 hold. Only R3 can be saved while choosing a party member.
    bool locked = false, gripping = false;
    bool tracking() const { return locked || gripping; }
    void toggle(int current) {
        if (member == None) locked = current >= 0 && !locked;
    }
    // Whether the action bar is open. Only then is it there to see, and left and right go along it.
    bool bar = false;
    // The enemy he had before he turned to his party, and whether the camera was locked on it
    int enemy = None;
    bool held = false;
    void leave(int foe) { // foe: the target, if it is one
        if (foe >= 0) enemy = foe, held = locked;
        locked = gripping = false;
    }
    void back(int foe) { // foe: whom he returns to
        locked = held && foe == enemy;
        enemy = None, held = false;
    }
};

// In battle, wait for the release before treating R2 as a tap.
// A lost target or a trip into the map must not turn a hold into a tap.
struct CameraTrigger {
    enum Mode { Up, Forward, Waiting, Seeking, Hold, Cancelled } mode = Up;
    float elapsed = 0, heading = 0;
    bool update(bool pressed, bool active, bool enemy, float facing, float seconds, bool canSeek = false) {
        if (!pressed) {
            const bool tap = active && ((mode == Waiting && enemy) || (mode == Seeking && canSeek));
            mode = Up;
            return tap;
        }
        if (!active) mode = Cancelled;
        if (mode == Up) mode = enemy ? Waiting : canSeek ? Seeking : Forward, elapsed = 0, heading = facing;
        else if (mode == Waiting || mode == Seeking || mode == Forward) elapsed += seconds;
        if (mode == Seeking && enemy) mode = Waiting;
        if (mode == Seeking && !canSeek) mode = Cancelled;
        if (!enemy && (mode == Waiting || mode == Hold)) mode = Cancelled;
        // A tap corrects the view once, even if he turns while the spring is moving.
        if (elapsed >= .15f - .00001f) {
            if (mode == Waiting || mode == Seeking) mode = Hold;
            else if (mode == Forward) heading = facing;
        }
        return mode == Forward;
    }
};
