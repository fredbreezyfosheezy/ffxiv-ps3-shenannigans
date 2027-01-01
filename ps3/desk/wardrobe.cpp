// What shows of all he owns, without a PS3. An argument, the hero.chr of this machine, tries every mix of its clothes as well.
#include "../wardrobe.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>

struct Mesh {
    uint16_t flags, limit, texture, part; uint32_t first, indices;
    bool shows(uint32_t worn) const { return !(flags >> 4 & 63 & ~worn) && !(flags >> 10 & 63 & worn); } // As in hero.h
};
struct Corner { unsigned char is[28]; };
struct Look { unsigned char is[12]; };
template <class T> using Many = std::vector<T>;

static uint32_t word(const unsigned char *p) { return p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static uint16_t half(const unsigned char *p) { return p[0] << 8 | p[1]; }

static void pack(const char *path) {
    FILE *f = fopen(path, "rb");
    assert(f);
    Many<unsigned char> all;
    for (unsigned char part[65536]; size_t n = fread(part, 1, sizeof part, f);) all.insert(all.end(), part, part + n);
    fclose(f);
    unsigned can = 0;
    for (uint32_t i = 0; i < word(&all[4]); i++) {
        const unsigned char *b = &all[word(&all[128 + 16 * i])];
        auto at = [&](int n) { return b + word(b + 32 + 4 * n); };
        const unsigned char *level = at(9);
        assert(!word(level) && !word(level + 8));
        Many<Mesh> meshes(word(level + 4));
        Many<Corner> corners(word(level + 12));
        Many<Look> looks(corners.size());
        uint32_t owns = 0, list = 0;
        for (uint32_t k = 0; k < meshes.size(); k++) {
            const unsigned char *m = at(3) + 16 * k;
            meshes[k] = {half(m), half(m + 2), half(m + 4), half(m + 6), word(m + 8), word(m + 12)};
            owns |= Wardrobe::second(meshes[k].part), list = std::max(list, meshes[k].first + meshes[k].indices);
        }
        const uint32_t most = word(b + 76);
        assert(!owns == !most);
        if (!owns) continue;
        can++;
        Many<uint16_t> index(list);
        memcpy(corners.data(), at(4), 28 * corners.size()), memcpy(looks.data(), at(5), 12 * looks.size());
        for (uint32_t k = 0; k < list; k++) index[k] = half(at(6) + 2 * k);
        int largest = 0;
        for (uint32_t worn = 0; worn < 64; worn++) for (uint32_t choice = 0; choice < 64; choice++) {
            auto m = meshes; auto c = corners; auto l = looks; auto x = index;
            const int n = Wardrobe::keep(m, c, l, x, worn, choice);
            assert(n > 0 && uint32_t(n) <= most);
            largest = std::max(largest, n);
            // The same triangles of the same meshes as in the file, and for every slot what is worn there or else his skin, never both things.
            uint32_t k = 0, wears[2] = {};
            for (const Mesh &old : meshes) {
                if (!old.shows(worn) || !Wardrobe::chosen(old.part, choice)) continue;
                const Mesh &now = m[k++];
                assert(now.indices == old.indices && now.texture == old.texture && now.part == (old.part & 15) && now.flags == old.flags);
                for (uint32_t t = 0; t < now.indices; t++) {
                    const uint32_t a = x[now.first + t], z = index[old.first + t];
                    assert(a < uint32_t(n) && !memcmp(&c[a], &corners[z], 28) && !memcmp(&l[a], &looks[z], 12));
                }
                wears[0] |= Wardrobe::first(old.part), wears[1] |= Wardrobe::second(old.part);
            }
            assert(k == m.size());
            assert(wears[1] == (owns & worn & choice) && wears[0] == (owns & worn & ~choice));
        }
        assert(uint32_t(largest) == most);
        printf("%u: second things for slots %02x, %u corners in the file, at most %u show\n", i, owns, unsigned(corners.size()), most);
    }
    assert(can == 1);
}

int main(int argc, char **argv) {
    // Skin that shows while slot 1 is empty, its first and its second thing, and a head that is always there.
    const Many<Mesh> meshes = {{0, 0, 0, 0, 0, 3}, {2 << 10, 0, 3, 0, 3, 3}, {2 << 4, 0, 6, 2 | 2 << 10, 6, 6}, {2 << 4 | 1, 0, 9, 2 | 2 << 4, 12, 3}};
    const Many<uint16_t> index = {0, 1, 2, 3, 4, 5, 6, 7, 8, 8, 7, 9, 10, 11, 12};
    Many<Corner> corners(13); Many<Look> looks(13);
    for (int i = 0; i < 13; i++) corners[i].is[0] = looks[i].is[0] = i;
    auto wear = [&](uint32_t worn, uint32_t choice, Many<uint16_t> shown) {
        auto m = meshes; auto c = corners; auto l = looks; auto x = index;
        const int n = Wardrobe::keep(m, c, l, x, worn, choice);
        Many<uint16_t> got;
        for (const Mesh &v : m) for (uint32_t k = v.first; k < v.first + v.indices; k++) { assert(x[k] < n && c[x[k]].is[0] == l[x[k]].is[0]); got.push_back(c[x[k]].is[0]); }
        for (const Mesh &v : m) assert(v.part < 16);
        return got == shown;
    };
    assert(wear(0, 0, {0, 1, 2, 3, 4, 5}) && wear(0, 2, {0, 1, 2, 3, 4, 5}));
    assert(wear(2, 0, {0, 1, 2, 6, 7, 8, 8, 7, 9}) && wear(2, 2, {0, 1, 2, 10, 11, 12}));
    assert(wear(63, 61, {0, 1, 2, 6, 7, 8, 8, 7, 9}));
    auto broken = [&](Many<Mesh> m, Many<uint16_t> x) { auto c = corners; auto l = looks; return Wardrobe::keep(m, c, l, x, 2, 0) < 0; };
    auto m = meshes; m[2].indices = 99; assert(broken(m, index));
    m = meshes, m[2].first = 1; assert(broken(m, index));
    auto x = index; x[7] = 13; assert(broken(meshes, x));
    x = index, x[6] = 1; assert(broken(meshes, x)); // A corner of somebody else
    if (argc > 1) pack(argv[1]);
}
