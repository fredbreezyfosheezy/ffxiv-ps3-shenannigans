#include "../actions.h"
#include <cassert>

int main() {
    using A = Armoury;
    ActionBar b;
    for (unsigned w = 0; w < A::Works; ++w) {
        b.reset(w);
        assert(b.valid(w, 10) && b.extras(w) == 0);
        for (unsigned i = 0; i < 5; ++i) assert(ActionBar::index(b.cells[i]) == A::work(w).order[i]);
        for (unsigned level = 1; level <= 50; ++level) {
            const unsigned levels[] = {level, level, level, level};
            b.restore(w, levels);
            assert(b.valid(w, level));
            for (unsigned id = 1; id <= ActionBar::Count; ++id) {
                if (ActionBar::owner(id) == w) {
                    assert((b.find(id) < b.Size) == (ActionBar::skill(id).level <= level));
                    if (b.find(id) < b.Size) assert(!b.put(w, level, 0, b.find(id)));
                }
            }
            assert(A::learned(w, level, w, 0) == (level >= 8));
            assert(A::learned(w, level, w, 1) == (level >= 12));
            assert(!A::learned(w, level, (w + 1) % A::Works, 0));
        }
    }
    b.reset(0);
    assert(!b.put(0, 12, 8, 5) && !b.put(0, 12, 10, 5)); // Shield actions
    assert(b.put(0, 12, 9, 29) && b.put(0, 12, 12, 10));
    assert(b.put(0, 12, 14, 11) && b.put(0, 12, 0, 11));
    assert(b.next(0, false) == 29 && b.next(4, true) == 10);
    assert(b.put(0, 12, 14, 29) && b.put(0, 12, 12, 0));
    assert(b.cells[10] == 1 && b.cells[0] == 12);
    assert(b.put(0, 12, 0, 0) && b.extras(0) == 1);
    assert(!b.put(0, 12, 99, 0) && !b.put(0, 12, 1, 30));
    assert(b.put(0, 12, 11, 0) && b.put(0, 12, 13, 0) && b.put(0, 12, 6, 0));
    assert(!b.put(0, 12, 15, 0));
    // Repair a saved layout without moving an existing skill or keeping an unlearned spell.
    b.cells[2] = 0; b.cells[3] = 6; b.cells[4] = 99;
    const unsigned levels[] = {12, 10, 1, 10};
    b.restore(0, levels);
    assert(b.valid(0, 12) && b.find(1) == 10 && b.find(6) == 0 && b.find(14) == b.Size);
    b.reset(2);
    b.restore(2, levels);
    assert(b.put(2, 1, 4, 20) && b.put(2, 1, 9, 21));
    assert(!b.put(2, 1, 1, 20) && !b.put(2, 1, 6, 20));
    b.learn(2, 10);
    assert(b.valid(2, 10) && b.find(4) == 20);
    b.reset(0);
    b.supplies();
    assert(b.valid(0, 5) && b.extras(0) == 0 && b.page(4, true) == 14 && b.page(0, false) == 10);
    assert(b.across(4, true) == 0 && b.across(10, false) == 14);
    assert(b.put(0, 5, 21, 29) && b.page(14, true) == 29 && b.page(29, true) == 4);
    assert(b.put(0, 5, 0, 29) && b.page(0, true) == 11);
    b.cells[28] = 25;
    b.restore(0, levels);
    assert(b.cells[28] == 25 && b.cells[14] == 25 && b.extras(0) == 0);
    b.reset(2);
    b.restore(2, levels);
    for (unsigned j = 1; j < b.Size; ++j) assert(b.put(2, 1, 11, j, true));
    b.restore(2, levels);
    assert(b.count(11) == 30 && b.across(28, true) == 29 && b.page(29, true) == 9);
    b.learn(2, 5);
    assert(b.valid(2, 5) && b.count(11) == 26 && b.count(0) == 0);
    assert(b.put(2, 5, 0, 0) && !b.put(2, 5, 11, 29, true));
    for (unsigned id = 0; id <= ActionBar::Count; ++id) assert(ActionBar::saved(ActionBar::saved(id)) == id);
    assert(ActionBar::saved(16) == 21 && ActionBar::saved(20) == 25);
    assert(ActionBar::compatible(A::Thaumaturge, 12) && !ActionBar::compatible(A::Thaumaturge, 6));
    for (unsigned id = 21; id <= 25; ++id)
        assert(ActionBar::item(id) && ActionBar::skill(id).rules & A::Medicine);
}
