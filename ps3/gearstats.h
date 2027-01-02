#pragma once
#include <cstring>

// Guards and the Gear page look up the packed name. A custom pack may put another weapon in the same set.
namespace GearStats {
struct Item {
    const char *name;
    int level, damage, tenths;
};
inline const Item *find(const char *name) {
    static const Item known[] = {
        {"Bone Harpoon", 5, 13, 33}, {"Bronze Gladius", 7, 10, 25},
        {"Weathered Scepter", 1, 3, 30}, {"Weathered Cane", 1, 4, 40}, {"Bronze Hoplon", 8, 0, 0}
    };
    for (const Item &i : known) if (!std::strcmp(i.name, name)) return &i;
    return nullptr;
}
inline int defense(int total, int guard, bool worn, bool wear) {
    return total + (int(wear) - int(worn)) * guard;
}
}
