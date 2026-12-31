#include "../equipment.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

// Optional arguments: legacy fight pack, two-item test pack made by tools/equipment.py.
static void check(const char *path, bool custom) {
    FILE *f = fopen(path, "rb");
    unsigned char header[128];
    assert(f && fread(header, sizeof header, 1, f) == 1);
    fclose(f);
    assert(!memcmp(header, "XCHP", 4) && !header[4] && !header[5] && !header[6]);
    Equipment set;
    assert(set.read(header + 28, header[7]) && set.custom == custom);
    assert(set.count == (custom ? 2u : 1u));
    if (custom) {
        assert(set.items[0].mount(true) == Equipment::Right && set.items[1].mount(true) == Equipment::Left);
        assert(set.items[1].model == 7 && set.blows[0].hit == 12 && set.draw == 6);
    }
}

int main(int argc, char **argv) {
    Equipment set;
    unsigned char old[100] = {};
    assert(!set.read(old, 3) && set.read(old, 4));
    assert(set.count == 1 && set.items[0].model == 3 && set.items[0].mount(true) == Equipment::Left);
    assert(set.items[0].mount(false) == Equipment::Back && set.items[0].percent == 100);
    assert(set.blows[0].voice == 8 && set.blows[1].swing == 10 && set.blows[2].hit == 11);
    unsigned char pair[100] = {'E','Q','P','1',2,6,17,0,3,2,1,100,7,0,0,90,5,8,12,4,7,10,4,7,10,'P','a','i','r'};
    assert(set.read(pair, 8) && set.count == 2 && !strcmp(set.name, "Pair"));
    assert(set.items[1].mount(false) == Equipment::Left && set.items[1].percent == 90);
    assert(!set.fits(5, 5) && !set.fits(5, 0) && set.fits(5, 6));
    assert(!set.read(pair, 7));
    for (auto bad : {3,4,8,9,10,11,12,13,14,15,18,25}) {
        const unsigned char before = pair[bad];
        pair[bad] = bad == 13 ? 2 : bad == 14 ? 1 : bad == 9 || bad == 10 ? 4 : 0;
        assert(!set.read(pair, 8) && set.count == 2);
        pair[bad] = before;
    }
    pair[10] = pair[14] = Equipment::Hidden;
    assert(set.read(pair, 8) && set.items[0].mount(false) == Equipment::Hidden);
    assert(set.read(old, 7) && !set.custom && set.count == 1);
    if (argc > 1) check(argv[1], false);
    if (argc > 2) check(argv[2], true);
    puts("PASS equipment");
}
