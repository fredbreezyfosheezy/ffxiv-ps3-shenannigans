// Included inside Play. The screen of the alpha of 2010, measured on three pictures and a recording. Where a place differs between
// them by a few points, the picture of 1279 by 716 counts. Most of it is the game's own, see alpha() in tools/ui.py.
enum : Colour { Brass = 0xe6dcc0ffu, Spent = 0x6a5e64e8u };

// A glowing strip. What is missing stays dim. y: its middle
void alphaStrip(U::Sprite s, f32 x, f32 y, f32 width, f32 high, f32 share) {
    const f32 rim = high / 3, tall = high * 12 / 7.2f; // The picture is 12 high, and 7.2 of it are the strip.
    const auto lay = [&](f32 w, Colour c) {
        const f32 end = fminf(8, w * .5f + rim);
        ui.framed(s, x - rim, y - tall / 2, w + 2 * rim, tall, end, 0, end, 0, c);
    };
    if (share < .999f) lay(width, Spent);
    if (share > .002f) lay(width * fminf(1, share), ~0u);
}
// The gauge with brass ends. lost: what was there a moment ago
void alphaGauge(f32 x, f32 y, f32 width, U::Sprite fill, f32 share, f32 lost = 0) {
    ui.framed(U::Rail, x - 1.5f, y - 8.5f, width + 3, 17, 12, 0, 12, 0);
    const f32 w = width - 16;
    // The same strips as in 1.23b, which were duller then
    if (share > 0) ui.put(fill, x + 8, y - 4.5f, w * share, 9, fill == U::Hp ? 0xf0d0c8ffu : fill == U::Mp ? 0xe4ecc4ffu : ~0u);
    if (lost > share) ui.put(U::Amber, x + 8 + w * share, y - 4.5f, w * (lost - share), 9);
}
// The small names beside and under the gauges. Gives back where it ends.
f32 alphaLabel(f32 x, f32 base, const char *text, Colour c = Brass) {
    ui.grown = .84f;
    const f32 end = ui.text(U::Small, x, base, text, c, Slant);
    ui.grown = 1;
    return end;
}
void alphaNumber(f32 right, f32 base, s32 value) {
    char text[16];
    snprintf(text, sizeof text, "%d", value);
    ui.grown = 1.1f, ui.right(U::Middle, right, base, text, White, Slant, -1.4f), ui.grown = 1;
}
// The line with a curl at its left end. Its picture thins out, so a piece from its middle is drawn out.
void alphaLine(f32 x, f32 y, f32 width, Colour c = ~0u) {
    const U::Place &p = ui.places[U::Line];
    const f32 curl = 46;
    ui.part(x, y, curl, p.h, p.x, p.y, curl, p.h, c, c);
    ui.part(x + curl, y, width - curl, p.h, p.x + curl, p.y, 8, p.h, c, c);
}

// A gauge beside the target, in the slim frame of the cast bar. The pictures have the orange and the blue one bare. Fred wanted them in it.
struct Tint { Colour upper, lower, deep, deeper; }; // What is there, and behind it what is missing
void alphaCased(f32 x, f32 y, f32 w, f32 h, f32 share, const Tint &t, Colour frame = ~0u) {
    ui.framed(U::Slim, x, y, w, h, 9, 0, 9, 0, frame);
    ui.fill(x + 7, y + .3f * h, w - 14, .4f * h, t.deep, t.deeper);
    if (share > 0) ui.fill(x + 7, y + .3f * h, (w - 14) * fminf(1, share), .4f * h, t.upper, t.lower);
}
// What a hand has just done, so that one sees every slice come and go
struct Beat {
    int before = Stamina::Slices, from = 0; // from: the first of those that came last
    f32 came = 9, gone = 9, gauge = 1;
    void follow(const Stamina::Hand &hand, f32 seconds) {
        came += seconds, gone += seconds;
        if (hand.slices > before) came = 0, gone = 9, from = before;
        else if (hand.slices < before) gone = 0, came = 9;
        // A press that was kept takes the new slice in the same picture. It has to be seen all the same, or he seems to strike with nothing.
        else if (hand.gauge < gauge) came = gone = 0, from = hand.slices;
        before = hand.slices, gauge = hand.gauge;
    }
} mainBeat, shieldBeat;
// The slices climb round the ring from seven o'clock to twelve, and the last one goes first. A new one jumps into its place, a spent
// one drifts off and fades.
void alphaSlices(f32 x, f32 y, f32 radius, int slices, U::Sprite s, const Beat &beat) {
    const auto lay = [&](int i, f32 off, f32 much) {
        const f32 angle = (254 + 46 * i) * 3.1415927f / 180;
        ui.turned(s, x + sinf(angle) * (radius - 2 + off), y - cosf(angle) * (radius - 2 + off), angle, 1 + off / radius, faded(~0u, much));
    };
    for (int i = 0; i < slices; ++i) {
        const f32 t = i >= beat.from ? fminf(1, beat.came / .2f) : 1;
        lay(i, 9 * (1 - t) * (1 - t), t);
    }
    if (beat.gone < .35f && slices < Stamina::Slices) lay(slices, 7 * beat.gone / .35f, 1 - beat.gone / .35f);
}
// The gauge of one hand. It runs full, flashes, becomes a slice and begins again. Red: asked for much too early
void alphaStamina(f32 x, f32 y, f32 w, f32 h, const Stamina::Hand &hand, const Tint &t, const Beat &beat) {
    alphaCased(x, y, w, h, hand.gauge, t, refused_ < .3f && !hand.slices ? 0xff6a50ffu : ~0u);
    if (beat.came < .25f) ui.fill(x + 7, y + .3f * h, w - 14, .4f * h, faded(~0u, .9f * (1 - beat.came / .25f)));
}
// Beside the target with the alpha's screen, and by themselves with the other one
void staminaGauges() {
    static const Tint warm = {0xffecd8ffu, 0xf09458ffu, 0x3c180cf0u, 0x5c2c1af0u}, cool = {0xe6f2ffffu, 0x5c98f0ffu, 0x0c1a3cf0u, 0x1a2e5cf0u}, pale = {0xf4f6ffffu, 0xa4b8e4ffu, 0x10163af0u, 0x1c2860f0u};
    const Stamina &stamina = battle.stamina;
    const f32 cast = battle.casting();
    // The cast takes the place of the gauge.
    if (cast >= 0 || !settings.stamina) alphaCased(844, 462, 135, 15, cast >= 0 ? cast : alphaReady(slot), cast >= 0 ? pale : warm);
    else alphaStamina(844, 462, 135, 15, stamina.main, warm, mainBeat);
    if (battle.shieldOn && !settings.stamina) alphaCased(803, 474.5f, 109, 12.5f, battle.engaged >= 0 ? 1 - battle.swing / Battle::SwingInterval : 1, cool);
    else if (battle.shieldOn) alphaStamina(803, 474.5f, 109, 12.5f, stamina.shield, cool, shieldBeat);
    if (!settings.stamina) return;
    alphaSlices(861, 444, 35.5f, stamina.main.slices, U::WarmArc, mainBeat);
    if (battle.shieldOn) alphaSlices(813.5f, 455, 26, stamina.shield.slices, U::CoolArc, shieldBeat);
}

void alphaVitals() {
    const f32 grow = soft(full);
    ui.text(U::Small, 982, 653, self.name, White, Slant);
    alphaGauge(975, 664, 118, U::Hp, grow * self.hp / self.mostHp, grow * health.high);
    alphaGauge(1095, 664, 118, U::Mp, grow * self.mp / Battle::MaxMp);
    alphaLabel(981, 674, "HP"), alphaLabel(1102, 674, "MP");
    alphaNumber(1083, 679, self.hp), alphaNumber(1204, 679, self.mp);
}

f32 alphaReady(u32 pos) {
    if (!bar().cells[pos]) return 1;
    const u32 which = action(pos);
    const f32 duration = battle.skill(which).again;
    return duration > 0 ? 1 - battle.again[which] / duration : 1;
}

// An action lies free on a plate: a weapon or a shield on a round one, magic on steel, a stance on olive, any other skill on bronze.
struct Laid { U::Sprite sign; int plate; bool cool; };
Laid laid(u32 pos, bool plain) {
    if (plain) return {U::Sprite(U::LanceSign + battle.work), 0, false};
    const u32 id = bar().cells[pos];
    const Battle::Skill &skill = battle.skill(action(pos));
    const U::Sprite sign = U::Sprite(U::TrueSign + Armoury::Skills * ActionBar::owner(id) + ActionBar::index(id));
    return {sign, sign == U::AegisSign ? 0 : skill.mp ? 1 : skill.rules & Armoury::Alone ? 3 : 2, Stamina::shielded(skill)};
}

void alphaPoints() {
    alphaGauge(416, 677.5f, 447, U::Tp, soft(full) * self.tp / self.mostTp);
    for (int i = 1; i < 6; ++i) ui.fill(423 + 72 * i, 672.5f, 2, 10, 0xe6e0ccc0u);
    alphaLabel(394, 682, "TP");
    char text[16];
    snprintf(text, sizeof text, "%u", self.tp);
    ui.grown = 1.1f, ui.text(U::Middle, 867, 685, text, White, Slant, -1.4f), ui.grown = 1;
}

// Only while it is open. Once it stayed and just the chosen slot sank back, and nobody could tell that it had been closed.
void alphaBar() {
    if (raised < .01f) return;
    ui.way.much = raised, ui.way.down = 16 * (1 - raised);
    ui.put(battle.drawn ? U::Drawn : U::Sheathed, 341, 636);
    ui.put(U::Links, 369, 636);
    ui.put(U::Bag, 865, 636), ui.put(U::Speech, 893, 636), ui.put(U::Menu, 923, 636);
    const u32 chosen = place(), row = chosen / 10;
    const char number[] = {char('1' + row), 0};
    ui.put(U::Chevron, 397, 614, 19, 19, Brass), ui.put(U::Chevron, 397, 664, 19, -19, Brass);
    ui.centred(U::Small, 406, 642, number, Brass, Slant);
    for (int pass = 0; pass < 2; ++pass) for (u32 i = 0; i < 10; ++i) {
        const u32 at = row * 10 + i;
        // The chosen one rises out of its plate and lies over its neighbours.
        if ((at == chosen) != (pass == 1)) continue;
        const bool plain = settings.stamina && !at;
        const u32 pos = settings.stamina ? at - 1 : at;
        const bool has = plain || (pos < ActionBar::Size && bar().cells[pos]);
        const f32 x = 441 + 44 * i;
        if (has) {
            const Laid l = laid(pos, plain);
            const f32 up = at == chosen ? raised * fmaxf(0, 1 - fabsf(slide - i)) : 0, size = 1 + .22f * up, y = 643 - 4 * up;
            const Colour c = !plain && battle.lacks(action(pos)) ? 0x8c8c8ca0u : ~0u;
            const f32 w = 43 * size, h = 37 * size, s = 34 * size;
            ui.put(U::Sprite(U::OvalPlate + l.plate), x - w / 2, y - h / 2, w, h, c);
            if (up > 0) ui.put(l.plate ? U::HexRim : U::OvalRim, x - w / 2, y - h / 2, w, h, faded(~0u, up));
            ui.put(l.sign, x - 5 - s / 2, y - 11 - 3 * up - s / 2, s, s, c);
            alphaStrip(l.cool ? U::CoolBar : U::WarmBar, x - 17, 664, 33, 5.5f, plain ? 1 : alphaReady(pos));
        }
        const char digit[] = {char('0' + (i + 1) % 10), 0};
        alphaLabel(x + 12, 658, digit, has ? White : Grey);
    }
    ui.way = {};
}

// What he is about to do: the action in its ring, its name and the gauges
void alphaNext() {
    if (!basic && !bar().cells[slot]) return;
    const f32 x = 861, y = 444;
    if (battle.shieldOn) ui.disc(813.5f, 455, 19, 4, 0x0c0c0870u), ui.put(U::Band, 791.5f, 433, 44, 44);
    if (wanted.left > 0) ui.disc(x, y, 31, 9, 0xffe8b0c0u); // It is as good as done.
    ui.disc(x, y, 28, 4, 0x0c0c08b0u), ui.put(U::Band, x - 32, y - 32);
    const Laid l = laid(slot, basic);
    const U::Sprite face = U::Sprite(U::OvalFace + l.plate);
    const f32 w = l.plate ? 42 : 46;
    ui.put(face, x - w / 2, y - 23.5f, w, 47);
    ui.put(l.sign, x - 17, y - 17, 34, 34);
    const bool heals = !basic && (battle.skill(action(slot)).rules & Armoury::Heal), hers = heals && curesHer();
    const f32 end = ui.text(U::Small, 889, 448, basic ? "Attack" : battle.skill(action(slot)).name, White);
    if (heals) ui.text(U::Small, end + 8, 448, hers ? Battle::Ally::first() : "Self", hers && !battle.canCureAlly() ? Colour(Red) : friendly(marker()) ? Colour(Gold) : Colour(Brass), Slant); // Whom it is for
    staminaGauges();
}

void alphaActions() {
    if (battle.fallen) return;
    alphaBar(), alphaPoints();
    if (beside >= .01f) ui.way.much = beside, alphaNext(), ui.way = {};
    if (onBar() && !basic && bar().cells[slot]) { // What it does, for a while after another one was chosen
        const f32 much = fminf(1, fminf(tip / .1f, (3.2f - tip) / .4f));
        if (much > 0) {
            const Battle::Skill &s = battle.skill(action(slot));
            const std::vector<std::string> all = ui.lines(U::Small, s.what, 314);
            const f32 h = 42 + 18 * all.size(), top = 602 - h;
            char cost[64];
            if (s.mp) snprintf(cost, sizeof cost, "MP Cost %u   Cast Time %.0f s   Recast %.0f s", s.mp, s.lands / 30, s.again);
            else if (s.tp) snprintf(cost, sizeof cost, "TP Cost %u   Recast %.0f s", s.tp, s.again);
            else snprintf(cost, sizeof cost, "Recast %.0f s", s.again);
            ui.way.much = much;
            panel(470, top, 338, h);
            ui.text(U::Small, 482, top + 18, s.name, White), ui.text(U::Small, 482, top + 35, cost, Brass, Slant);
            for (size_t i = 0; i < all.size(); ++i) ui.text(U::Small, 482, top + 53 + 18 * i, all[i].c_str(), Pale);
        }
    }
    ui.way = {};
}

// Whoever is the target, and while he goes through his party the one that is marked. Those of his party show their HP as a beast does.
void alphaTarget() {
    const bool marked = targeting.member != Targeting::None;
    const s32 who = marked ? targeting.member : target;
    const bool foe = beast(who), mine = who == Targeting::Self, hers = !mine && part(who) == Crowd::Friend;
    const char *what = marked ? "Confirm" : targeting.locked ? "Locked" : "Target";
    const f32 end = 966, from = end - .84f * ui.wide(U::Small, what);
    if (foe) ui.put(U::Orb, 811, 488, 18, 18), ui.disc(820, 497, 6, 5, 0xff7c70e0u);
    ui.text(U::Small, foe ? 831 : 812, 502, mine ? self.name : called(who), White, Slant);
    alphaLine(798, 505, from - 2 - 798, Brass);
    ui.fill(end + 1, 509.5f, 7, 1.5f, 0xb0a888ffu);
    if (foe) {
        const Battle::Foe &f = battle.foes[Battle::of(who)];
        alphaGauge(812, 520, 162, U::Hp, f32(f.hp) / f.most, enemy.high);
    } else if (mine || hers) alphaGauge(812, 520, 162, U::Hp, mine ? f32(self.hp) / self.mostHp : f32(battle.ally.hp) / battle.ally.most);
    alphaLabel(from, 513, what, marked ? Colour(Gold) : Colour(Brass));
    ui.way = {};
}

void alphaTab(f32 x, f32 w, const char *name, bool chosen) {
    ui.across(x, 433, w, 15, chosen ? 0x6a6a64d0u : 0x50504c90u, chosen ? 0x34343090u : 0x28282450u);
    ui.across(x, 433, w, 1, 0xc8c4b4a0u, 0xc8c4b420u);
    ui.text(U::Small, x + 5, 445, name, chosen ? White : Grey, Slant);
}
void alphaLog() {
    alphaTab(8, 62, "General", true), alphaTab(78, 56, "Battle", false);
    const size_t first = log.size() > 10 ? log.size() - 10 : 0;
    for (size_t i = first; i < log.size(); ++i) {
        const Line &line = log[i];
        ui.text(U::Small, 10 + line.in, 463 + 19 * (i - first), line.text.c_str(), faded(line.colour, soft((clock - line.born) / .3f)));
    }
}

void alphaLeve(const Leve &l) {
    const f32 x = 146, y = 38, w = 324, h = 125;
    // Round at the corners, clear above and dark below
    const Colour top = 0x20282c50u, low = 0x0a0c0ee6u;
    ui.fill(x + 4, y, w - 8, 2, top), ui.fill(x + 1.5f, y + 2, w - 3, 3, top);
    ui.fill(x, y + 5, w, h - 10, top, low);
    ui.fill(x + 1.5f, y + h - 5, w - 3, 3, low), ui.fill(x + 4, y + h - 2, w - 8, 2, low);
    ui.fill(x + 5, y + h - 3, w - 10, 1, 0x98a4a480u);
    ui.across(x + 2, y + 1, w - 4, 20, 0x0c0e1090u, 0x0c0e1010u);
    ui.put(U::Plate, 62, 39, 80, 126);
    ui.put(U::Needle, x + 9, y + 5);
    ui.text(U::Small, x + 25, y + 16, l.is().title, White, Slant);
    alphaLine(x, y + 18, w - 4, 0xc8d0d0e0u);
    ui.grown = fminf(1, 222 / fmaxf(1, ui.wide(U::Small, l.is().task)));
    ui.text(U::Small, x + 12, y + 44, l.is().task, White);
    ui.grown = 1;
    const u32 left = u32(ceilf(l.left));
    char value[32];
    snprintf(value, sizeof value, "%u:%02u", left / 60, left % 60);
    ui.put(U::Clock, 388, 66, 17, 17);
    ui.text(U::Small, 407, y + 44, value, left < 60 ? Red : White, Slant);
    ui.across(x + 8, y + 49, w - 16, 1, 0xc0c8c8b0u, 0xc0c8c870u);
    ui.put(U::Objective, x + 12, y + 56, 16, 16);
    ui.text(U::Small, x + 30, y + 69, Battle::kind(l.is().kind).name, White);
    snprintf(value, sizeof value, "%u/%u", l.done, l.is().goal);
    ui.right(U::Small, 437, y + 69, value, White, Slant);
    ui.way = {};
}
