#pragma once
#include <stdint.h>
#include <algorithm>
#include <vector>

// What shows of all he owns. Johnny's body in hero.chr carries every piece, two for most slots, see SECOND in tools/chara.py. Bending all
// of them in every picture would cost time, and room for poses four times over. So when he changes, only the meshes that show are kept and
// their corners move together. Draws nothing and knows nothing of the RSX, so that desk/wardrobe.cpp can try every mix on the Mac.
namespace Wardrobe {
    enum { Slots = 6, All = (1 << Slots) - 1 };
    // What stands above the part of a mesh in the file: whose second choice it belongs to, and whose first one.
    static inline uint32_t second(uint32_t part) { return part >> 4 & All; }
    static inline uint32_t first(uint32_t part) { return part >> 10 & All; }
    static inline bool chosen(uint32_t part, uint32_t choice) { return !(second(part) & ~choice) && !(first(part) & choice); }

    // Leaves in `meshes` what shows, and in the others what that needs, from the front. Behind it the indices stay as they were.
    // worn: one bit for each slot that has something on. choice: one for each that has the second thing. Returns how many corners there are, or -1.
    template <class Mesh, class Corner, class Look>
    int keep(std::vector<Mesh> &meshes, std::vector<Corner> &corners, std::vector<Look> &looks, std::vector<uint16_t> &index, uint32_t worn, uint32_t choice) {
        uint32_t many = 0, at = 0, n = 0;
        for (uint32_t i = 0; i < meshes.size(); i++) {
            Mesh m = meshes[i];
            if (!m.shows(worn) || !chosen(m.part, choice) || !m.indices) continue;
            if (m.first < at || m.first > index.size() || m.indices > index.size() - m.first) return -1;
            uint32_t low = ~0u, high = 0;
            for (uint32_t k = m.first; k < m.first + m.indices; k++) low = std::min<uint32_t>(low, index[k]), high = std::max<uint32_t>(high, index[k]);
            if (low < n || high >= corners.size() || high >= looks.size()) return -1; // Every mesh has corners of its own, in the order of the meshes.
            for (uint32_t k = low; k <= high; k++) corners[n + k - low] = corners[k], looks[n + k - low] = looks[k];
            for (uint32_t k = 0; k < m.indices; k++) index[at + k] = index[m.first + k] - low + n;
            m.first = at, m.part &= 15, at += m.indices, n += high - low + 1, meshes[many++] = m;
        }
        meshes.resize(many);
        return n;
    }
}
