// The rules of a guildleve without a PS3: plays them through and says what is wrong.
//   c++ -std=gnu++17 -O2 ps3/desk/leve.cpp -o work/scratch/leve-check && work/scratch/leve-check
#include "../leve.h"
#include <cstdio>
#include <cstring>
#include <initializer_list>

static int wrong = 0;
static void is(bool so, const char *what) { if (!so) wrong++, printf("WRONG %s\n", what); }

int main() {
    for (unsigned w = 0; w < Leve::Plates; w++) {
    const Leve::Plate &p = Leve::plate(w);
    printf("%u \"%s\", %s\n", w, p.title, p.map);
    for (const char *s : {p.title, p.client, p.about, p.task, p.beasts, p.map, p.place}) is(s && *s, "every text is there");
    for (unsigned o = 0; o < w; o++) is(strcmp(p.title, Leve::plate(o).title), "every title is its own");
    is(strlen(p.title) <= 28 && strlen(p.task) <= 42 && strlen(p.about) <= 160 && strlen(p.place) <= 28, "the texts fit their windows");
    is(p.goal >= 1 && p.goal <= 8 && p.level >= 1 && p.gil && p.exp, "goal from 1 to 8, a level and a pay");
    is(p.time > p.quick && p.quick > 0, "quick is quicker than the time there is");
    is(p.near > p.around && p.near - p.around <= 45, "one begins outside of the area, but near enough for its beasts to find a place");
    for (unsigned hard = 0; hard <= Leve::Hardest + 1u; hard++) {
        Leve l;
        is(!l.begin(hard) && !l.felled(), "nothing begins without a plate");
        is(l.take(w) && !l.take(w) && l.which == w, "one plate at a time");
        is(l.begin(hard) && !l.begin(hard), "it begins once");
        is(l.stars <= Leve::Hardest, "no harder than the hardest");
        for (int i = 1; i < int(p.goal); i++) l.live(1), is(!l.felled(), "not done before the last one");
        is(l.felled() && l.state == Leve::Won && !l.felled(), "the last one ends it, once");
        is(l.bonus() == p.bonus, "quick is paid more");
        const float took = l.took();
        l.live(100), l.fail(), l.drop();
        is(l.state == Leve::Won && l.took() == took, "what is won stays won, and its clock stands");
        l.paid();
        is(l.state == Leve::None, "after the reward it is gone");
    }
    Leve l;
    l.take(w), l.begin(0);
    if (p.goal > 1) l.felled();
    for (int i = 0; i < 30 * int(p.time) + 60; i++) l.live(1 / 30.f);
    is(l.state == Leve::Lost && l.left == 0 && !l.felled(), "time runs out");
    l.again();
    is(l.state == Leve::Taken && l.begin(1) && l.done == 0 && l.left == p.time, "and it begins anew");
    l.live(p.quick + 1);
    is(l.bonus() == 0, "slow is not paid more");
    l.drop();
    is(l.state == Leve::None && l.take(w), "given up, and taken again");
    }
    Leve none;
    is(!none.take(Leve::Plates) && !none.take(~0u) && none.state == Leve::None, "there is no plate behind the last one");
    printf(wrong ? "FAIL %d\n" : "PASS the rules of a guildleve\n", wrong);
    return wrong != 0;
}
