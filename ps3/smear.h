#pragma once
// What moves by itself is drawn out along its way too: legs that run, an arm with a spear, a dodo that leaps. A part of main.cpp.
//
// Focus lays 32 x 18 squares over the picture that know how far the scenery goes by. Here everybody who is near gets some smaller
// squares of his own on top of them. 48 corners of his body, and 48 of each item he carries, are compared with where they were on
// the screen one picture before, and what lies next to them goes the same way. Only squares where that says something else than
// the scenery are drawn. They stand a little before the body in the depth, so a wall in front of somebody stays as it is.
struct Smears {
    enum { Bodies = 6, Wide = 12, High = 16, Turns = 3, Most = Bodies * (Wide + 1) * (High + 1), Room = Bodies * Wide * High * 6 };
    static constexpr f32 Reach = 14, Least = .7f / 1280; // Metres, and how far it has to differ from the scenery, in shares of the screen
    struct Corner { f32 x, y, z, u, v; } corners[Most];
    u16 index[Room];
    u32 many = 0, count = 0, at[Turns] = {}, indexAt[Turns] = {}, turn = 0, picture = 1;
    u8 *local[Turns] = {};
    static constexpr u32 Bytes = (sizeof(Corner) * Most + 127) & ~127u;

    bool open() {
        const u32 each = Bytes + ((sizeof index + 127) & ~127u);
        u8 *all = (u8 *)rsxMemalign(128, each * Turns);
        if (!all) return false;
        rsxAddressToOffset(all, &at[0]);
        for (int i = 0; i < Turns; i++) local[i] = all + each * i, at[i] = at[0] + each * i, indexAt[i] = at[i] + Bytes;
        return true;
    }
    struct Point { f32 x, y, u, v; }; // Where on the screen, from -1 to 1, and how far it has gone
    // Adds the corners of one body. Every time, so that the next picture knows where they were.
    static void follow(Person &p, u32 picture, const Camera &now, const Camera &was, f32 share, bool draws, Point *to, u32 &n, f32 &nearest) {
        Trail &t = p.trail;
        if (t.level < 0) return;
        const bool known = t.picture && t.picture + 1 == picture;
        f32 w[3][4];
        p.frame(w);
        for (int i = 0; i < Trail::Points; i++) {
            const f32 *b = t.bent[i];
            f32 here[3], d[3], q[3];
            for (int k = 0; k < 3; k++) here[k] = w[k][0] * b[0] + w[k][1] * b[1] + w[k][2] * b[2] + w[k][3], d[k] = here[k] - now.eye[k], q[k] = t.world[i][k] - was.eye[k];
            const f32 mx = here[0] - t.world[i][0], my = here[1] - t.world[i][1], mz = here[2] - t.world[i][2], deep = dot(d, now.forward), before = dot(q, was.forward);
            memcpy(t.world[i], here, sizeof here);
            if (!draws || !known || deep < .25f || before < .25f || mx * mx + my * my + mz * mz > 1) continue; // Nobody goes a metre from one picture to the next. He has been put there.
            Point &o = to[n++];
            o.x = now.across * dot(d, now.right) / deep, o.y = now.tall * dot(d, now.up) / deep;
            o.u = (o.x - was.across * dot(q, was.right) / before) * .5f * share, o.v = (was.tall * dot(q, was.up) / before - o.y) * .5f * share;
            nearest = fminf(nearest, deep);
        }
        t.picture = picture;
    }
    // scenery: how far what stands still has gone at a place of the screen
    template <class Scenery> void gather(std::vector<Seen> &seen, const Camera &now, const Camera &was, f32 share, f32 longest, bool draws, Scenery scenery) {
        many = count = 0, picture++;
        u32 bodies = 0;
        Point points[(1 + Equipment::Slots) * Trail::Points];
        // From near to far they are chosen, and from far to near they are drawn: the squares of the nearest come last.
        Person *chosen[Bodies];
        for (const Seen &s : seen) if (!s.p->holder && s.p->level >= 0 && s.p->level < 2 && s.away < Reach && bodies < Bodies) chosen[bodies++] = s.p;
        while (bodies--) {
            Person &p = *chosen[bodies];
            u32 n = 0;
            f32 nearest = 1e9f;
            follow(p, picture, now, was, share, draws, points, n, nearest);
            for (const Seen &s : seen) if (s.p->holder == &p && s.p->level >= 0) follow(*s.p, picture, now, was, share, draws, points, n, nearest);
            if (n < 8) continue;
            f32 fast = 0, l = 9, r = -9, b = 9, t = -9;
            for (u32 i = 0; i < n; i++) fast = fmaxf(fast, fabsf(points[i].u) + fabsf(points[i].v)), l = fminf(l, points[i].x), r = fmaxf(r, points[i].x), b = fminf(b, points[i].y), t = fmaxf(t, points[i].y);
            f32 u0, v0;
            scenery((l + r) * .5f, (b + t) * .5f, u0, v0);
            if (fast < Least && fabsf(u0) + fabsf(v0) < Least) continue;
            const f32 wide = now.tall / now.across; // So many heights of the screen is its width
            const f32 near = fmaxf(.05f, fminf(.5f, .11f * p.body->tall * p.size * now.tall / fmaxf(.5f, nearest))), k = 1 / (near * near); // How far a corner speaks for what is next to it, in half heights
            l = fmaxf(-1, l - near / wide), r = fminf(1, r + near / wide), b = fmaxf(-1, b - near), t = fminf(1, t + near);
            if (l >= r || b >= t) continue;
            const f32 d = fmaxf(.15f, nearest - .12f), f = 6000, z = (f + .1f) / (f - .1f) - 2 * f * .1f / (f - .1f) / d;
            const u32 first = many;
            bool says[(Wide + 1) * (High + 1)];
            for (int j = 0; j <= High; j++) for (int i = 0; i <= Wide; i++) {
                const f32 x = l + (r - l) * i / Wide, y = t + (b - t) * j / High;
                f32 u = 0, v = 0, sum = 0;
                for (u32 a = 0; a < n; a++) {
                    const Point &o = points[a];
                    const f32 dx = (o.x - x) * wide, dy = o.y - y, s = 1 - (dx * dx + dy * dy) * k;
                    if (s <= 0) continue;
                    const f32 w = s * s;
                    sum += w, u += w * o.u, v += w * o.v;
                }
                scenery(x, y, u0, v0);
                const f32 much = fminf(1, sum * 2.2f);
                if (sum > 0) u /= sum, v /= sum;
                u = (u - u0) * much, v = (v - v0) * much;
                const f32 own = sqrtf(u * u + v * v), held = own > longest * .4f ? longest * .4f / own : 1; // Six looks over more than that, and a spear is six spears.
                u *= held, v *= held;
                says[many - first] = fabsf(u) + fabsf(v) > Least;
                u += u0, v += v0;
                const f32 long_ = sqrtf(u * u + v * v), most = long_ > longest ? longest / long_ : 1;
                corners[many++] = {x, y, z, u * most, v * most};
            }
            for (u32 j = 0; j < High; j++) for (u32 i = 0; i < Wide; i++) {
                const u32 a = j * (Wide + 1) + i, c = a + Wide + 1;
                if (says[a] || says[a + 1] || says[c] || says[c + 1]) for (u32 v : {a, c, c + 1, a, c + 1, a + 1}) index[count++] = first + v;
            }
        }
    }
    // Into the picture on the screen, with the same shader and the same pictures as the squares of the scenery.
    void lay() {
        if (!count || !local[0]) return;
        turn = (turn + 1) % Turns;
        toLocal(local[turn], corners, many * sizeof(Corner)), toLocal(local[turn] + Bytes, index, (count * 2 + 7) & ~7u);
        rsxInvalidateVertexCache(context);
        rsxSetDepthTestEnable(context, GCM_TRUE), rsxSetDepthFunc(context, GCM_LEQUAL);
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_POS, 0, at[turn], sizeof(Corner), 3, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
        rsxBindVertexArrayAttrib(context, GCM_VERTEX_ATTRIB_TEX0, 0, at[turn] + 12, sizeof(Corner), 2, GCM_VERTEX_DATA_TYPE_F32, GCM_LOCATION_RSX);
        rsxDrawIndexArray(context, GCM_TYPE_TRIANGLES, indexAt[turn], count, GCM_INDEX_TYPE_16B, GCM_LOCATION_RSX);
        rsxSetDepthTestEnable(context, GCM_FALSE);
    }
};
