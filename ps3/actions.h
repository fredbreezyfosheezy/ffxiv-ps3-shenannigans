#pragma once
#include "armoury.h"

// Saved by icon order, starting at one. Zero leaves a hole in the bar.
struct ActionBar {
    using A = Armoury;
    enum { Size = 30, Count = A::Works * A::Skills };
    unsigned cells[Size] = {};
    static unsigned owner(unsigned id) { return (id - 1) / A::Skills; }
    static unsigned place(unsigned id) { return (id - 1) % A::Skills; }
    static unsigned index(unsigned id) { return A::work(owner(id)).order[place(id)]; }
    static const A::Skill &skill(unsigned id) { return A::skill(owner(id), index(id)); }
    static bool compatible(unsigned work, unsigned id) {
        if (!id || id > Count || work >= A::Works) return false;
        if (owner(id) == work) return true;
        const auto &a = skill(id);
        if (a.rules & (A::Cleric | A::Boon | A::AfterBlock)) return false;
        return work != A::Conjurer || (a.rules & A::Alone);
    }
    static unsigned limit(unsigned level) { return level < 10 ? 1 : level >= 50 ? 10 : level / 5; }
    unsigned find(unsigned id) const {
        for (unsigned i = 0; i < Size; ++i) if (cells[i] == id) return i;
        return Size;
    }
    unsigned extras(unsigned work) const {
        unsigned n = 0;
        for (unsigned id : cells) if (id && owner(id) != work) ++n;
        return n;
    }
    unsigned next(unsigned at, bool forward) const {
        for (unsigned i = 0; i < Size; ++i) {
            at = (at + (forward ? 1 : Size - 1)) % Size;
            if (cells[at]) break;
        }
        return at;
    }
    void reset(unsigned work) {
        for (unsigned i = 0; i < Size; ++i) cells[i] = i < A::Skills ? work * A::Skills + i + 1 : 0;
    }
    // Keep the player's positions, including on saves from before class actions were mandatory.
    void learn(unsigned work, unsigned level) {
        for (unsigned i = 0; i < A::Skills; ++i) {
            const unsigned id = work * A::Skills + i + 1;
            if (skill(id).level <= level && find(id) == Size) {
                const unsigned empty = find(0);
                if (empty < Size) cells[empty] = id;
            }
        }
    }
    void restore(unsigned work, const unsigned levels[A::Works]) {
        unsigned seen = 0, extra = 0;
        for (unsigned &id : cells) if (id) {
            if (!compatible(work, id) || (seen & (1u << id)) || skill(id).level > levels[owner(id)] ||
                (owner(id) != work && ++extra > limit(levels[work]))) id = 0;
            else seen |= 1u << id;
        }
        learn(work, levels[work]);
    }
    bool valid(unsigned work, unsigned level) const {
        unsigned seen = 0;
        for (unsigned id : cells) if (id) {
            if (!compatible(work, id) || (seen & (1u << id))) return false;
            seen |= 1u << id;
        }
        for (unsigned i = 0; i < A::Skills; ++i) {
            const unsigned id = work * A::Skills + i + 1;
            if (bool(seen & (1u << id)) != (skill(id).level <= level)) return false;
        }
        return seen && extras(work) <= limit(level);
    }
    bool put(unsigned work, unsigned level, unsigned id, unsigned at) {
        if (at >= Size) return false;
        ActionBar copy = *this;
        unsigned old = find(id);
        if (id && old < Size) copy.cells[old] = cells[at];
        copy.cells[at] = id;
        if (!copy.valid(work, level)) return false;
        *this = copy;
        return true;
    }
};
