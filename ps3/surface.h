#pragma once
#include <cmath>
#include <cstdint>
#include <vector>

// Indexed spell meshes. The second texture lookup is folded into the UVs by effects.py.
struct Surface {
    struct Vertex { float at[3], tint[4]; };
    struct Face { uint32_t index[3]; };
    struct Point { float at[3], uv[2], tint[4]; };
    static_assert(sizeof(Vertex) == 28 && sizeof(Face) == 12, "effects.py says otherwise");
    std::vector<Vertex> vertices;
    std::vector<Face> faces;
    std::vector<float> poses;
    std::vector<Point> points;
    bool facing = false;

    template<class Read, class Layers>
    static bool load(Read read, const Layers &layers, std::vector<Surface> &out) {
        uint32_t count;
        if (!read(&count, 4) || count > 32) return false;
        out.clear();
        out.resize(layers.size());
        uint32_t left = 512 * 1024; // Float words for all poses together.
        while (count--) {
            uint32_t h[4];
            if (!read(h, sizeof h) || h[0] >= layers.size() || !h[1] || h[1] > 512 || !h[2] || h[2] > 512 || h[3] > 1) return false;
            Surface &s = out[h[0]];
            const uint32_t words = (3 + 2 * h[1]) * layers[h[0]].count;
            if (words > left || !s.vertices.empty()) return false;
            left -= words;
            s.facing = h[3];
            s.vertices.resize(h[1]), s.points.resize(h[1]), s.faces.resize(h[2]), s.poses.resize(words);
            if (!read(s.vertices.data(), h[1] * sizeof(Vertex)) || !read(s.faces.data(), h[2] * sizeof(Face)) ||
                !read(s.poses.data(), words * sizeof(float))) return false;
            for (const Face &f : s.faces) for (auto i : f.index) if (i >= h[1]) return false;
            for (float v : s.poses) if (!std::isfinite(v)) return false;
            for (const Vertex &v : s.vertices) {
                for (float x : v.at) if (!(fabsf(x) <= 1.01f)) return false;
                for (float x : v.tint) if (!(x >= 0 && x <= 1)) return false;
            }
        }
        return true;
    }

    template<class Project, class Triangle>
    void draw(float frame, float width, float height, float roll, Project project, Triangle triangle) {
        const unsigned stride = 3 + 2 * vertices.size();
        const float *a = &poses[unsigned(frame) * stride];
        auto value = [&](unsigned i) { return a[i] + (frame - unsigned(frame)) * (a[i + stride] - a[i]); };
        const float cx = cosf(value(1)), sx = sinf(value(1)), cy = cosf(value(2)), sy = sinf(value(2)), cz = cosf(roll), sz = sinf(roll);
        for (unsigned i = 0; i < vertices.size(); ++i) {
            const Vertex &v = vertices[i];
            Point &p = points[i];
            const float x = v.at[0] * width, y = v.at[1] * height, z = v.at[2] * value(0);
            const float u = cx * y - sx * z, w = sx * y + cx * z, r = cy * x + sy * w;
            if (!project(cz * r - sz * u, sz * r + cz * u, cy * w - sy * x, p.at)) p.at[2] = -2;
            for (unsigned k = 0; k < 2; k++) p.uv[k] = value(3 + 2 * i + k);
            for (unsigned k = 0; k < 4; k++) p.tint[k] = v.tint[k];
        }
        for (const Face &f : faces) {
            Point p[3] = {points[f.index[0]], points[f.index[1]], points[f.index[2]]};
            if (p[0].at[2] < -1 || p[1].at[2] < -1 || p[2].at[2] < -1) continue;
            // Translate the whole triangle together so interpolation carries across a texture seam.
            for (int k = 0; k < 2; k++) {
                const float base = floorf(fminf(p[0].uv[k], fminf(p[1].uv[k], p[2].uv[k])));
                for (Point &v : p) v.uv[k] = fminf(1, fmaxf(0, (v.uv[k] - base) * .5f));
            }
            triangle(p);
        }
    }
};
