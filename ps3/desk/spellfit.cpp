// Does the light of an attack spell come out of whoever it hits? The numbers of the bodies in fight.chr, without a PS3.
//   c++ -std=c++17 -Wall -Wextra ps3/desk/spellfit.cpp -o work/scratch/spellfit-check && work/scratch/spellfit-check
#include "../spellfit.h"
#include <cstdio>

int main() {
    struct { const char *name; float tall, wide, round; } all[] = { // Metres, at the size they have in battle.h
        {"dodo", 1.46f, .80f, .78f}, {"Old Stumpfoot", 2.56f, 1.40f, 1.37f}, {"bomb", .42f, .44f, .22f}, {"aldgoat", 2.62f, .85f, 1.67f}, {"rock crab", 1.74f, 3.74f, 1.97f}};
    for (const auto &b : all) {
        const float grown = SpellFit::grow(b.tall, b.wide);
        const float blow = SpellFit::blow(grown);
        if (blow < 1 || blow > grown) return printf("FAIL a blow on %s grows by %.2f\n", b.name, blow), 1;
        if (grown < 1 || grown > 1.8f) return printf("FAIL %s grows by %.2f\n", b.name, grown), 1;
        for (float deep = 2; deep < 30; deep += .5f) {
            const float open = SpellFit::pull(b.round, deep, deep + 1); // Nobody in front
            if (open < b.round) return printf("FAIL inside %s at %.1f m\n", b.name, deep), 1;
            for (float him = .5f; him < deep; him += .25f) {
                const float pull = SpellFit::pull(b.round, deep, him);
                if (pull < .85f || pull > open) return printf("FAIL %s, %.2f m nearer\n", b.name, pull), 1;
                if (pull > .85f && deep - pull < him) return printf("FAIL %s, over the player\n", b.name), 1;
            }
            const float unit = SpellFit::unit(859 / deep, grown);
            if (unit > 420.1f || unit < fminf(300, 1.8f * 859 / deep) - .1f) return printf("FAIL %s, %.0f pixels\n", b.name, unit), 1;
        }
    }
    for (float deep = 2; deep < 30; deep += .5f) if (SpellFit::pull(0, deep, deep - 1) != .85f) return puts("FAIL what hits him has moved"), 1;
    if (SpellFit::grow(1.46f, .8f) != 1) return puts("FAIL the dodo has changed"), 1;
    puts("PASS light in front of five bodies, never over the player, never smaller than before");
}
