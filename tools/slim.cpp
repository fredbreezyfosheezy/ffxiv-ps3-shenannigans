// Makes a surface simpler, for chara.py: slim < IN > OUT, numbers as this computer keeps them.
//
//   c++ -O2 -o slim slim.cpp meshoptimizer/*.cpp
//
//   in    corners, indices (u32), how far it may be off in metres (f32); then
//         8 f32 for every corner: place, normal, texture place; then the indices (u32)
//   out   how many indices are left (u32), how far it is off (f32), the indices
#include <stdint.h>
#include <stdio.h>
#include <vector>
#include "meshoptimizer/meshoptimizer.h"

int main() {
    uint32_t head[3];
    if (fread(head, 12, 1, stdin) != 1 || !head[0] || head[0] > 65535 || head[1] % 3 || head[1] > 1 << 20) return 1;
    float may;
    __builtin_memcpy(&may, &head[2], 4);
    std::vector<float> c(8 * head[0]);
    std::vector<unsigned> in(head[1]), out(head[1]);
    if (fread(c.data(), 32, head[0], stdin) != head[0] || fread(in.data(), 4, head[1], stdin) != head[1]) return 1;
    for (unsigned v : in) if (v >= head[0]) return 1;
    // What a wrong normal or texture place counts, in metres for a whole turn of 1.
    const float w[5] = {.012f, .012f, .012f, .03f, .03f};
    float off = 0;
    out.resize(meshopt_simplifyWithAttributes(out.data(), in.data(), in.size(), c.data(), head[0], 32, c.data() + 3, 32, w, 5, nullptr, 0, may,
                                              meshopt_SimplifyErrorAbsolute | meshopt_SimplifyPrune | meshopt_SimplifyPermissive, &off));
    if (!out.empty()) meshopt_optimizeVertexCacheFifo(out.data(), out.data(), out.size(), head[0], 24);
    const uint32_t n = out.size();
    fwrite(&n, 4, 1, stdout), fwrite(&off, 4, 1, stdout), fwrite(out.data(), 4, n, stdout);
    return ferror(stdout) ? 1 : 0;
}
