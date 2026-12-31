// The rules of a guildleve without a PS3: plays them through and says what is wrong.
//   c++ -std=gnu++17 -O2 ps3/desk/leve.cpp -o work/scratch/leve-check && work/scratch/leve-check
#include "../leve.h"
#include <cstdio>

static int wrong = 0;
static void is(bool so, const char *what) { if (!so) wrong++, printf("WRONG %s\n", what); }

int main() {
    for (unsigned hard = 0; hard <= Leve::Hardest + 1u; hard++) {
        Leve l;
        is(!l.begin(hard) && !l.felled(), "nothing begins without a plate");
        is(l.take() && !l.take(), "one plate at a time");
        is(l.begin(hard) && !l.begin(hard), "it begins once");
        is(l.stars <= Leve::Hardest, "no harder than the hardest");
        for (int i = 1; i < Leve::Goal; i++) l.live(10), is(!l.felled(), "not done before the last one");
        is(l.felled() && l.state == Leve::Won && !l.felled(), "the last one ends it, once");
        is(l.bonus() == 100, "quick is paid more");
        const float took = l.took();
        l.live(100), l.fail(), l.drop();
        is(l.state == Leve::Won && l.took() == took, "what is won stays won, and its clock stands");
        l.paid();
        is(l.state == Leve::None, "after the reward it is gone");
    }
    Leve l;
    l.take(), l.begin(0), l.felled();
    for (int i = 0; i < 30 * int(Leve::Time) + 60; i++) l.live(1 / 30.f);
    is(l.state == Leve::Lost && l.left == 0 && !l.felled(), "time runs out");
    l.again();
    is(l.state == Leve::Taken && l.begin(1) && l.done == 0 && l.left == Leve::Time, "and it begins anew");
    l.live(Leve::Quick + 1);
    is(l.bonus() == 0, "slow is not paid more");
    l.drop();
    is(l.state == Leve::None && l.take(), "given up, and taken again");
    printf(wrong ? "FAIL %d\n" : "PASS the rules of a guildleve\n", wrong);
    return wrong != 0;
}
