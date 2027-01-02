#pragma once
// How an attack spell or a blow sits on whoever it hits. Its light is flat and hangs in the middle of the body, so it has to come forward by
// as much as the body is thick, and grow with it. Measured in docs/battle.md, tried by desk/spellfit.cpp. Draws nothing itself.
#include <math.h>

namespace SpellFit {
    static const float Dodo = 1.46f; // Metres. The sizes were judged on a dodo, so it keeps them.
    inline float grow(float tall, float wide) { return fmaxf(1, fminf(1.8f, fmaxf(tall, wide) / Dodo)); }
    // A blow is smaller than a spell and was right on a dodo, so it grows less.
    inline float blow(float grown) { return sqrtf(grown); }
    // Pixels for one metre of the effect. The limit is for an eye right in front of it.
    inline float unit(float projected, float grown) { return fminf(300 * fminf(1.4f, grown), 1.8f * grown * projected); }
    // Metres towards the eye. round: how far the body reaches from its middle. deep and him: how far away the light and the player are.
    // It stays behind the player when he stands in front, but never comes less than it always did.
    inline float pull(float round, float deep, float him) {
        const float near = fmaxf(.85f, round + .15f);
        return him < deep ? fmaxf(.85f, fminf(near, deep - him - .1f)) : near;
    }
}
