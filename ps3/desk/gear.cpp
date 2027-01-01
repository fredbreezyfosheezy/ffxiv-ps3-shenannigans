#include "../gearstats.h"
#include <initializer_list>
#include <cassert>

int main() {
    using namespace GearStats;
    const Item &spear = *find("Bone Harpoon"), &sword = *find("Bronze Gladius");
    assert(sword.damage - spear.damage == -3 && sword.tenths - spear.tenths == -8);
    assert(find("Weathered Cane")->tenths == 40 && find("Bronze Hoplon")->level == 8);
    assert(!find("") && !find("Custom"));
    for (int guard : {8, 18, 7, 12, 9, 3}) {
        assert(defense(57, guard, true, false) == 57 - guard);
        assert(defense(57 - guard, guard, false, true) == 57);
        assert(defense(57, guard, true, true) == 57);
        assert(defense(0, guard, false, false) == 0);
    }
}
