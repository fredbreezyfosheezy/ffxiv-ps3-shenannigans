#pragma once
#include <cstring>

// How a weapon is held: 100 bytes for each of SETS in fight.py. In older fight packs there is one of them, at the end of the head. All numbers here are single bytes.
struct Equipment {
    enum Mount { Left, Back, Right, Hidden, Hip, Mounts };
    enum { Slots = 2 };
    struct Item {
        unsigned model, drawn, stowed, percent;
        unsigned mount(bool out) const { return out ? drawn : stowed; }
    };
    struct Blow { unsigned voice, swing, hit; };
    Item items[Slots] = {{3, Left, Back, 100}, {}};
    Blow blows[3] = {{8,11,13}, {6,10,13}, {5,9,11}};
    unsigned count = 1, draw = 0, sheathe = 0;
    bool custom = false;
    char name[25] = "Bone Harpoon", other[25] = {}; // other: what is in the other hand

    bool fits(unsigned right, unsigned left) const {
        if (!custom || (left && left != right)) return true;
        for (unsigned i = 0; i < count; ++i)
            if (items[i].drawn == Left || items[i].stowed == Left) return false;
        return true;
    }

    bool read(const void *bytes, unsigned models, bool hips = false) { // hips: whether the pack says how something hangs there
        const auto *p = static_cast<const unsigned char *>(bytes);
        Equipment set;
        if (models <= 3) return false;
        if (!p[0] && !p[1] && !p[2] && !p[3]) { *this = set; return true; }
        if (std::memcmp(p, "EQP1", 4) || !p[4] || p[4] > Slots) return false;
        set.custom = true, set.count = p[4], set.draw = p[5], set.sheathe = p[6];
        for (unsigned i = 0; i < set.count; ++i) {
            const auto *a = p + 8 + 4*i;
            Item &item = set.items[i];
            item = {a[0], a[1], a[2], a[3]};
            // Entries 0–2 and 4–6 are reserved for beasts, even on older maps.
            if (item.model >= models || (item.model != 3 && item.model < 7) || !item.percent ||
                (item.drawn != Left && item.drawn != Right) || item.stowed > (hips ? Hip : Hidden)) return false;
        }
        if (set.count == 2) {
            const Item &a = set.items[0], &b = set.items[1];
            if (a.drawn == b.drawn || (a.stowed == b.stowed && a.stowed != Hidden)) return false;
        }
        for (unsigned i = 0; i < 3; ++i) {
            const auto *a = p + 16 + 3*i;
            if (!a[2] || a[0] > a[2] || a[1] > a[2]) return false;
            set.blows[i] = {a[0], a[1], a[2]};
        }
        if (!p[25]) return false;
        std::memset(set.name, 0, sizeof set.name);
        for (unsigned i = 0; i < 24 && p[25+i]; ++i) {
            if (p[25+i] < 32 || p[25+i] > 126) return false;
            set.name[i] = char(p[25+i]);
        }
        *this = set;
        return true;
    }
};
