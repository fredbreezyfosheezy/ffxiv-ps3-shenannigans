#include "../leve.h"
#include <cassert>

int main() {
    Leve l;
    assert(l.take(0) && !l.notices(1, 0, 1));
    assert(l.begin(0) && !l.notices(1, 0, 1));
    l.live(3);
    assert(l.notices(49, -3, 1) && !l.notices(50, 0, 1));
    assert(!l.notices(4, 4, 1) && !l.notices(4, 0, .5f));
    l.drop();
    assert(!l.notices(1, 0, 1));
}
