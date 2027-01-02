#pragma once
#include "armoury.h"

// Saved by icon order, starting at one. Zero leaves a hole in the bar.
struct ActionBar {
    using A = Armoury;
    enum { Size = 30, Skills = A::Works * A::Skills, Medicines = 5, Count = Skills + Medicines };
    unsigned cells[Size] = {};
    struct Kit { unsigned left[Medicines] = {5, 2, 3, 2, 1}; };
    // Q through U already mean medicines on disk. Exchange those five with the new spells in both directions.
    static unsigned saved(unsigned id) { return id <= 15 ? id : id <= 20 ? id + 5 : id - 5; }
    static bool item(unsigned id) { return id > Skills && id <= Count; }
    static const A::Skill &medicine(unsigned n) {
        // The five bottles share one recast across classes. Power is the percentage restored.
        static const A::Skill all[Medicines] = {
            {"Potion", "Restores 30% of your maximum HP.", 1, 0, 20, 30, 0, A::Alone | A::Medicine, -1, 0, 0, 0},
            {"Hi-Potion", "Restores 60% of your maximum HP.", 1, 0, 20, 60, 0, A::Alone | A::Medicine, -1, 0, 0, 0},
            {"Ether", "Restores 30% of your maximum MP.", 1, 0, 20, 30, 0, A::Alone | A::Medicine, -1, 0, 0, 0},
            {"Hi-Ether", "Restores 60% of your maximum MP.", 1, 0, 20, 60, 0, A::Alone | A::Medicine, -1, 0, 0, 0},
            {"Elixir", "Restores half your maximum HP and MP.", 1, 0, 20, 50, 0, A::Alone | A::Medicine, -1, 0, 0, 0}};
        return all[n];
    }
    static unsigned owner(unsigned id) { return (id - 1) / A::Skills; }
    static unsigned place(unsigned id) { return (id - 1) % A::Skills; }
    static unsigned index(unsigned id) { return A::work(owner(id)).order[place(id)]; }
    static const A::Skill &skill(unsigned id) { return item(id) ? medicine(place(id)) : A::skill(owner(id), index(id)); }
    static bool compatible(unsigned work, unsigned id) {
        if (!id || id > Count || work >= A::Works) return false;
        if (item(id) || owner(id) == work) return true;
        const auto &a = skill(id);
        if (a.rules & (A::Parsimony | A::Necrogenesis | A::Cleric | A::Boon | A::AfterBlock)) return false;
        return work < A::Conjurer || a.mp || (a.rules & A::Alone);
    }
    unsigned count(unsigned id) const {
        unsigned n = 0;
        for (unsigned cell : cells) if (cell == id) ++n;
        return n;
    }
    unsigned find(unsigned id) const {
        for (unsigned i = 0; i < Size; ++i) if (cells[i] == id) return i;
        return Size;
    }
    unsigned extras(unsigned work) const {
        unsigned n = 0;
        for (unsigned id : cells) if (id && !item(id) && owner(id) != work) ++n;
        return n;
    }
    unsigned next(unsigned at, bool forward) const {
        for (unsigned i = 0; i < Size; ++i) {
            at = (at + (forward ? 1 : Size - 1)) % Size;
            if (cells[at]) break;
        }
        return at;
    }
    unsigned across(unsigned at, bool forward) const {
        const unsigned start = at / 10 * 10;
        for (unsigned i = 0; i < 10; ++i) {
            at = start + (at + (forward ? 1 : 9)) % 10;
            if (cells[at]) break;
        }
        return at;
    }
    unsigned page(unsigned at, bool down) const {
        for (unsigned step = 1; step < 3; ++step) {
            const unsigned start = (at / 10 + (down ? step : 3 - step)) % 3 * 10;
            unsigned best = Size, distance = 10;
            for (unsigned i = 0; i < 10; ++i) {
                const unsigned d = i < at % 10 ? at % 10 - i : i - at % 10;
                if (cells[start + i] && d < distance) best = start + i, distance = d;
            }
            if (best < Size) return best;
        }
        return at;
    }
    void supplies() {
        for (unsigned i = 0; i < 10; ++i) if (item(cells[i])) return;
        for (unsigned i = 10; i < Size; ++i) if (cells[i]) return;
        for (unsigned i = 0; i < Medicines; ++i) cells[10 + i] = Skills + 1 + i;
    }
    void reset(unsigned work) {
        for (unsigned i = 0; i < Size; ++i) cells[i] = i < A::Skills ? work * A::Skills + i + 1 : 0;
    }
    // Keep the player's positions, including on saves from before class actions were mandatory.
    void learn(unsigned work, unsigned level) {
        for (unsigned i = 0; i < A::Skills; ++i) {
            const unsigned id = work * A::Skills + i + 1;
            if (skill(id).level <= level && find(id) == Size) {
                unsigned empty = find(0);
                // A full bar must have a duplicate. Keep the first copy when a new skill is learned.
                if (empty == Size) for (unsigned j = Size; j--;) if (find(cells[j]) < j) {
                    empty = j;
                    break;
                }
                if (empty < Size) cells[empty] = id;
            }
        }
    }
    void restore(unsigned work, const unsigned levels[A::Works]) {
        for (unsigned &id : cells) if (id) {
            if (!compatible(work, id) || (!item(id) && skill(id).level > levels[owner(id)])) id = 0;
        }
        learn(work, levels[work]);
    }
    bool valid(unsigned work, unsigned level) const {
        unsigned seen = 0;
        for (unsigned id : cells) if (id) {
            if (!compatible(work, id)) return false;
            seen |= 1u << id;
        }
        for (unsigned i = 0; i < A::Skills; ++i) {
            const unsigned id = work * A::Skills + i + 1;
            if (bool(seen & (1u << id)) != (skill(id).level <= level)) return false;
        }
        return seen != 0;
    }
    bool put(unsigned work, unsigned level, unsigned id, unsigned at, bool duplicate = false) {
        if (at >= Size) return false;
        ActionBar copy = *this;
        unsigned old = find(id);
        if (!duplicate && id && old < Size) copy.cells[old] = cells[at];
        copy.cells[at] = id;
        if (!copy.valid(work, level)) return false;
        *this = copy;
        return true;
    }
};
