// Included inside Play. The screen of the alpha of 2010, measured on three pictures and a recording. Where a place differs between
// them by a few points, the picture of 1279 by 716 counts. Most of it is the game's own, see alpha() in tools/ui.py.
enum : Colour { Brass = 0xe6dcc0ffu, Spent = 0x6a5e64e8u, Warm = 0xffc8efffu };

// The recast under each plate uses the same four-row fill as its hand.
void alphaStrip(U::Sprite s, f32 x, f32 y, f32 width, f32 high, f32 share) {
    ui.put(s, x, y - high / 2, width, high, Spent);
    if (share > .002f) ui.put(s, x, y - high / 2, width * fminf(1, share), high, s == U::Amber ? Colour(Warm) : ~0u);
}
// The gauge with brass ends. lost: what was there a moment ago
void alphaGauge(f32 x, f32 y, f32 width, U::Sprite fill, f32 share, f32 lost = 0) {
    ui.framed(U::Rail, x - 1.5f, y - 8.5f, width + 3, 17, 12, 0, 12, 0);
    const f32 w = width - 16;
    // The same strips as in 1.23b, which were duller then
    if (share > 0) ui.put(fill, x + 8, y - 4.5f, w * share, 9, fill == U::Hp ? 0xe8bab0ffu : fill == U::Mp ? 0xe4ecc4ffu : ~0u);
    if (lost > share) ui.put(U::Amber, x + 8 + w * share, y - 4.5f, w * (lost - share), 9);
}
// The small names beside and under the gauges. Gives back where it ends.
f32 alphaLabel(f32 x, f32 base, const char *text, Colour c = Brass) {
    ui.grown = .8f;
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

const char *staminaCost(const Battle::Skill &s) const {
    return Stamina::shielded(s) ? "1 shield slice" : Stamina::cost(s) == 3 ? "3 shared slices" : Stamina::cost(s) == 2 ? "2 shared slices" : Stamina::cost(s) ? "1 shared slice" : "No stamina";
}

// A gauge beside the target, in the slim frame of the cast bar. The pictures have the orange and the blue one bare. Fred wanted them in it.
struct Tint { U::Sprite fill; Colour deep, deeper; }; // What is there, and behind it what is missing
void alphaCased(f32 x, f32 y, f32 w, f32 h, f32 share, const Tint &t, Colour frame = ~0u) {
    ui.framed(U::Slim, x, y, w, h, 9, 0, 9, 0, frame);
    ui.fill(x + 7, y + .3f * h, w - 14, .4f * h, t.deep, t.deeper);
    if (share <= 0) return;
    const f32 width = (w - 14) * fminf(1, share);
    if (t.fill == U::Tp) {
        // Spells have a pale, steady highlight. Only the top three rows of TP, above the blue band.
        const U::Place &p = ui.places[t.fill];
        ui.part(x + 7, y + .3f * h, width, .4f * h, p.x, p.y, p.w * fminf(1, share), 3, 0xffedffffu, 0xb6a5e6ffu);
    } else ui.put(t.fill, x + 7, y + .3f * h, width, .4f * h, t.fill == U::Amber ? Colour(Warm) : ~0u);
}
// What a hand has just done, so that one sees every slice come and go
struct Beat {
    int before = Stamina::Slices, from = 0, spent = 0, firstSpent = 0;
    unsigned taken = 0;
    f32 came = 9, gone = 9;
    void follow(const Stamina::Hand &hand, f32 seconds) {
        came += seconds, gone += seconds;
        if (hand.spent > taken) {
            spent = hand.spent - taken, firstSpent = hand.slices, gone = 0;
            // The last slice might have arrived and gone before the next picture.
            came = hand.slices + spent > before ? 0 : 9;
            from = hand.slices;
        } else if (hand.slices > before) came = 0, from = before;
        if (hand.spent < taken) gone = 9;
        before = hand.slices, taken = hand.spent;
    }
} mainBeat, shieldBeat;
// The slices climb round the ring from seven o'clock to twelve, and the last one goes first. A new one jumps into its place, a spent
// one lights up in place before it drifts off. A refill during the flash must not move it to a different slot.
void alphaSlices(f32 x, f32 y, f32 radius, int slices, U::Sprite s, const Beat &beat) {
    const auto lay = [&](int i, f32 off, f32 much, bool light = false) {
        const f32 angle = (254 + 43 * i) * 3.1415927f / 180;
        const Colour tint = light || s != U::WarmArc ? ~0u : Colour(Warm);
        ui.turned(s, x + sinf(angle) * (radius - 2 + off), y - cosf(angle) * (radius - 2 + off), angle, 1 + off / radius, faded(tint, much), 1, light);
    };
    // A slice is spendable the instant it arrives. Keep it visible as it settles, with just one wash of light.
    const f32 arrival = soft(beat.came / .16f);
    for (int i = 0; i < slices; ++i) {
        const f32 left = i >= beat.from ? 1 - arrival : 0;
        lay(i, 4 * left, 1 - .35f * left);
    }
    if (beat.came < .34f) {
        const f32 glow = .42f * soft(beat.came / .08f) * (1 - soft((beat.came - .08f) / .26f));
        for (int i = beat.from; i < slices; ++i) lay(i, 4 * (1 - arrival), glow, true);
    }
    if (beat.gone >= .35f) return;
    const int end = std::min(int(Stamina::Slices), beat.firstSpent + beat.spent);
    const f32 drift = fmaxf(0, (beat.gone - .07f) / .28f), off = 7 * drift;
    for (int i = beat.firstSpent; i < end; ++i) lay(i, off, 1 - drift);
    if (beat.gone < .2f) {
        // The same arc adds light along its curve. Two softer edges leave the adjacent slices alone.
        const f32 flash = 1 - soft((beat.gone - .04f) / .16f);
        for (int i = beat.firstSpent; i < end; ++i) {
            lay(i, off, flash, true);
            lay(i, off - 1.6f, .35f * flash, true);
            lay(i, off + 1.6f, .35f * flash, true);
        }
    }
}
// The gauge of one hand. It runs full, flashes, becomes a slice and begins again. Red: asked for much too early
void alphaStamina(f32 x, f32 y, f32 w, f32 h, const Stamina::Hand &hand, const Tint &t, const Beat &beat, f32 left = -1) {
    alphaCased(x, y, w, h, left < 0 ? hand.gauge : left, t, refused_ < .3f && refusedShield == (&hand == &battle.stamina.shield) && !hand.holds(refusedCost) ? 0xff6a50ffu : ~0u);
    if (beat.came < .18f) ui.fill(x + 7, y + .3f * h, w - 14, .4f * h, faded(~0u, .45f * (1 - beat.came / .18f)));
}
// Draw before Attack so its plate covers the right edge of the smaller ring.
void guardIndicator() {
    const Stamina &s = battle.stamina;
    const bool active = s.up;
    const float glow = battle.guardCue();
    const bool ready = battle.guards() && battle.canGuard(), cue = glow >= 1;
    const Colour tint = active || cue ? 0xffe293ffu : ready ? ~0u : 0xa49f9cddu;
    ui.disc(813.5f, 455, 19, 4, 0x0c0c0870u);
    ui.put(U::Band, 791.5f, 433, 44, 44, tint);
    ui.put(U::AegisSign, 801, 442, 25, 25, tint);
    if (glow > 0) {
        const float light = glow * glow * (3 - 2 * glow);
        ui.turned(U::Band, 813.5f, 455, 0, 44.f / ui.places[U::Band].w, cue ? 0xffdc8affu : faded(0x83caffffu, .35f * light), 1, true);
        if (!cue) ui.turned(U::AegisSign, 813.5f, 455, 0, 25.f / ui.places[U::AegisSign].w, faded(0x9bdfffffu, .55f * light), 1, true);
    }
    if (cue || active) ui.turned(U::AegisSign, 813.5f, 455, 0, 25.f / ui.places[U::AegisSign].w, faded(0xffedbaffu, cue ? 1 : fmaxf(.45f, fminf(1, s.guard / Stamina::GuardWindow))), 1, true);
    // The camera can hide the point of contact behind his back.
    for (const Hits::Strike &hit : battle.strikes) {
        if (hit.sets != Battle::GuardFlash || hit.frame < 0 || hit.frame >= 9) continue;
        const float t = hit.frame / 9;
        ui.turned(U::HitRing, 813.5f, 455, 0, (36 + 36 * soft(t)) / ui.places[U::HitRing].w, faded(0xffe2a3ffu, 1 - t), 1, true);
        ui.turned(U::Flare, 813.5f, 455, 0, 66.f / ui.places[U::Flare].w, faded(0xfff0c8ffu, .8f * (1 - t)), 1, true);
        break;
    }
    alphaLabel(757, 459, "L1", cue || active ? Gold : ready ? White : Grey);
}
// Beside the target with the alpha's screen, and by themselves with the other one
void staminaGauges() {
    static const Tint warm = {U::Amber, 0x3c180cf0u, 0x5c2c1af0u}, cool = {U::Azure, 0x0c1a3cf0u, 0x1a2e5cf0u}, pale = {U::Tp, 0x09082affu, 0x191542ffu};
    const Stamina &stamina = battle.stamina;
    const f32 cast = battle.casting();
    if (cast >= 0) alphaCased(844, 462, 135, 15, cast, pale);
    else if (!settings.stamina) alphaCased(844, 462, 135, 15, alphaReady(slot), warm);
    else {
        const float attack = battle.attackProgress();
        if (attack < 1 && stamina.main.slices == Stamina::Slices) alphaCased(844, 462, 135, 15, attack, warm);
        else {
            alphaStamina(844, 462, 135, 15, stamina.main, warm, mainBeat);
            // Keep the slower slice refill visible below the swing when both are running.
            if (attack < 1) alphaStrip(U::Amber, 851, 468, 121, 3, attack);
        }
    }
    if (battle.shieldOn && !settings.stamina) alphaCased(803, 474.5f, 109, 12.5f, battle.engaged >= 0 ? 1 - battle.swing / Battle::SwingInterval : 1, cool);
    if (!settings.stamina) return;
    if (!settings.alphaHud) guardIndicator();
    alphaStamina(803, 474.5f, 109, 12.5f, stamina.shield, cool, shieldBeat, stamina.up ? 1 - stamina.drain : -1); // Behind the guard it empties.
    if (stamina.held > .15f) {
        const int level = stamina.charge();
        ui.text(U::Small, 891, 405, level == 2 ? "Heavy strike" : level ? "Strong strike" : "Readying", Gold, Slant);
        const f32 progress = fminf(stamina.held / Stamina::Heavy, stamina.main.holds() ? 1 : .5f);
        alphaCased(888, 411, 116, 12, progress, warm);
        ui.put(U::Needle, 943, 413, 9, 8);
    }
    alphaSlices(861, 444, 35.5f, stamina.main.slices, U::WarmArc, mainBeat);
    alphaSlices(813.5f, 455, 26, stamina.shield.slices, U::CoolArc, shieldBeat);
}

void alphaVitals() {
    const f32 grow = soft(full);
    if (walking && !people.away && battle.ally.with && battle.friend_()) {
        const Battle::Ally &a = battle.ally;
        ui.text(U::Small, 982, 601, Battle::Ally::name(), a.fallen ? Red : White, Slant);
        alphaGauge(975, 612, 118, U::Hp, grow * a.hp / a.most);
        alphaGauge(1095, 612, 118, U::Mp, grow * a.mp / Battle::Ally::MaxMp);
        alphaLabel(981, 622, "HP"), alphaLabel(1102, 622, "MP");
        alphaNumber(1083, 627, a.hp), alphaNumber(1204, 627, a.mp);
    }
    ui.text(U::Small, 982, 653, self.name, White, Slant);
    alphaGauge(975, 664, 118, U::Hp, grow * self.hp / self.mostHp, grow * health.high);
    alphaGauge(1095, 664, 118, U::Mp, grow * self.mp / Battle::MaxMp);
    alphaLabel(981, 674, "HP"), alphaLabel(1102, 674, "MP");
    alphaNumber(1083, 679, self.hp), alphaNumber(1204, 679, self.mp);
}

f32 alphaReady(u32 pos) {
    if (!bar().cells[pos]) return 1;
    const u32 which = action(pos);
    const auto &s = battle.skill(which);
    const f32 duration = battle.stamina.remaining > 0 && Stamina::weapon(s) ? battle.stamina.duration : battle.stamina.recast(s);
    return duration > 0 ? fmaxf(0, 1 - battle.waitFor(which) / duration) : 1;
}

// An action lies free on a plate: a weapon or a shield on a round one, magic on steel, a stance on olive, any other skill on bronze.
struct Laid { U::Sprite sign; int plate; bool cool; };
Laid laid(u32 pos, bool plain) {
    if (plain) return {U::Sprite(U::LanceSign + battle.work), 0, false};
    const u32 id = bar().cells[pos];
    if (ActionBar::item(id)) return {icon(id), 2, false};
    const Battle::Skill &skill = battle.skill(action(pos));
    const U::Sprite sign = U::Sprite(U::TrueSign + Armoury::Skills * ActionBar::owner(id) + ActionBar::index(id));
    return {sign, sign == U::AegisSign ? 0 : skill.mp ? 1 : skill.rules & Armoury::Alone ? 3 : 2, Stamina::shielded(skill)};
}

// Keep both rails together when the action row closes. The class and count sit on the lower lip like the vitals.
void alphaPoints() {
    const f32 x = 416, width = 447, tp = 675.5f, exp = 693.5f, grow = soft(full);
    alphaGauge(x, tp, width, U::Tp, grow * self.tp / self.mostTp);
    // The early TP marks catch the light at the top. Turn the brass seam inside the left cap that way.
    const U::Place &rail = ui.places[U::Rail];
    for (int i = 1; i < 6; ++i) {
        const f32 at = x + 8 + floorf((width - 16) * i / 6);
        ui.part(at - 1, tp - 5.5f, 3, 11, rail.x + 5, rail.y + 14, 3, -11, ~0u, ~0u);
    }
    alphaLabel(394, tp + 4.5f, "TP");
    char text[40];
    snprintf(text, sizeof text, "%u", self.tp);
    ui.grown = 1.1f, ui.text(U::Middle, x + width + 4, tp + 7.5f, text, White, Slant, -1.4f), ui.grown = 1;

    const bool capped = self.level >= Battle::MaxLevel;
    alphaGauge(x, exp, width, U::Azure, grow * (capped ? 1 : f32(self.exp) / self.next));
    ui.put(badge(battle.work), 392, exp - 9.5f, 20, 20);
    snprintf(text, sizeof text, "%s Lv. %u", self.work, self.level);
    ui.text(U::Small, x + 9, exp + 9.5f, text, White, Slant);
    if (!capped) snprintf(text, sizeof text, "%u / %u", self.exp, self.next);
    const char *amount = capped ? "MAX" : text;
    const f32 start = x + width - 9 - ui.wide(U::Middle, amount, -1);
    alphaLabel(start - 36, exp + 9.5f, "EXP");
    ui.text(U::Middle, start, exp + 11.5f, amount, White, Slant, -1);
}

static constexpr f32 BarLift = 14;

// One soft pool of light and a brighter copy of the same icon. Both move with the raised slot.
void actionGlow(const ActionLight &light, U::Sprite icon, f32 x, f32 y, f32 scale, bool shield) {
    const f32 strength = light.brightness();
    if (strength <= 0) return;
    ui.turned(U::Flare, x, y, 0, scale, faded(shield ? 0x99dbffffu : 0xffda90ffu, .19f * strength), 1, true);
    ui.turned(icon, x, y, 0, scale, faded(~0u, .22f * strength), 1, true);
}

// Only while it is open. Once it stayed and just the chosen slot sank back, and nobody could tell that it had been closed.
void gaugeWay() {
    ui.way.much = fminf(1, beside * 1.5f), ui.way.zoom = gaugeSize;
    ui.way.x = 861, ui.way.y = 444;
}

void barWay(f32 lift) {
    ui.way.much = raised;
    ui.way.down = 128 * (1 - soft(raised)) - lift;
}

void alphaBar() {
    if (raised < .01f) return;
    barWay(BarLift);
    const f32 shift = settings.stamina ? 44 : 0;
    ui.put(battle.drawn ? U::Drawn : U::Sheathed, 320 - shift, 636);
    ui.put(U::Links, 348 - shift, 636);
    ui.put(U::Bag, 865, 636), ui.put(U::Speech, 893, 636), ui.put(U::Menu, 923, 636);
    const int chosen = place(), row = slot / 10;
    const char number[] = {char('1' + row), 0};
    alphaLabel(375 - shift, 642, "L2");
    ui.put(U::Chevron, 397 - shift, 614, 19, 19, Brass), ui.put(U::Chevron, 397 - shift, 664, 19, -19, Brass);
    ui.centred(U::Small, 406 - shift, 642, number, Brass, Slant);
    for (int pass = 0; pass < 2; ++pass) for (int i = settings.stamina ? -1 : 0; i < 10; ++i) {
        // The chosen one rises out of its plate and lies over its neighbours.
        if ((i == chosen) != (pass == 1)) continue;
        const bool plain = i < 0;
        const u32 pos = plain ? 0 : row * 10 + i;
        const bool has = plain || bar().cells[pos];
        const f32 x = 441 + 44 * i;
        if (has) {
            const Laid l = laid(pos, plain);
            const f32 up = i == chosen ? raised * fmaxf(0, 1 - fabsf(slide - i)) : 0, size = 1 + .22f * up, y = 643 - 4 * up;
            const Colour c = !plain && ready[pos].waiting ? 0x969696b0u : ~0u;
            const f32 w = 43 * size, h = 37 * size, s = 34 * size;
            ui.put(U::Sprite(U::OvalPlate + l.plate), x - w / 2, y - h / 2, w, h, c);
            ui.put(l.sign, x - 5 - s / 2, y - 11 - 3 * up - s / 2, s, s, c);
            if (plain) continue;
            actionGlow(ready[pos], l.sign, x - 5, y - 11 - 3 * up, s / ui.places[l.sign].w, l.cool);
            alphaStrip(l.cool ? U::Azure : U::Amber, x - 17, 664, 33, 5.5f, alphaReady(pos));
            if (ActionBar::item(bar().cells[pos])) {
                char count[8];
                snprintf(count, sizeof count, "x%u", battle.kit.left[ActionBar::place(bar().cells[pos])]);
                alphaLabel(x - 19, 658, count, Gold);
            }
        }
        const char digit[] = {char('0' + (i + 1) % 10), 0};
        alphaLabel(x + 12, 658, digit, has ? White : Grey);
    }
    ui.way = {};
}

// What he is about to do: the action in its ring, its name and the gauges
void alphaNext() {
    if (!basic && !bar().cells[slot]) {
        if (settings.stamina) guardIndicator(), staminaGauges();
        return;
    }
    const f32 x = 861, y = 444;
    if (settings.stamina) guardIndicator();
    else if (battle.shieldOn) {
        ui.disc(813.5f, 455, 19, 4, 0x0c0c0870u);
        ui.put(U::Band, 791.5f, 433, 44, 44);
        ui.put(U::AegisSign, 801, 442, 25, 25, battle.stamina.up ? ~0u : 0xe0e6eba0u);
    }
    if (wanted.left > 0) ui.disc(x, y, 31, 9, 0xffe8b0c0u); // It is as good as done.
    if (battle.stamina.charge()) ui.disc(x, y, 31, 9, battle.stamina.charge() == 2 ? 0xffba58e0u : 0xffe8b080u);
    ui.disc(x, y, 28, 4, 0x0c0c08b0u), ui.put(U::Band, x - 30, y - 30, 60, 60);
    const Laid l = laid(slot, basic);
    const U::Sprite face = U::Sprite(U::OvalFace + l.plate);
    const f32 w = l.plate ? 42 : 46;
    ui.put(face, x - w / 2, y - 23.5f, w, 47);
    ui.put(l.sign, x - 17, y - 17, 34, 34);
    const bool heals = !basic && (battle.skill(action(slot)).rules & Armoury::Heal), hers = heals && curesHer();
    ui.grown = .92f;
    const f32 end = ui.text(U::Small, 891, 448, basic ? "Attack" : battle.skill(action(slot)).name, White);
    ui.grown = 1;
    if (settings.stamina) {
        const int cost = basic ? Stamina::price(battle.stamina.charge()) : Stamina::cost(battle.skill(action(slot)));
        const Colour ink = l.cool ? 0x9ddaffffu : Colour(Gold);
        if (cost) alphaLabel(end + 6, 448, cost == 3 ? "x3" : cost == 2 ? "x2" : "x1", battle.stamina.ready(l.cool, cost) ? ink : Colour(Red));
    }
    if (heals) ui.text(U::Small, end + 8, 448, hers ? Battle::Ally::first() : "Self", hers && !battle.canCureAlly() ? Colour(Red) : friendly(marker()) ? Colour(Gold) : Colour(Brass), Slant); // Whom it is for
    staminaGauges();
}

void alphaActions() {
    if (battle.fallen) return;
    alphaBar(), alphaPoints();
    if (beside >= .01f) gaugeWay(), alphaNext(), ui.way = {};
    if (onBar() && !basic && bar().cells[slot]) { // What it does, for a while after another one was chosen
        const f32 much = fminf(1, fminf(tip / .1f, (3.2f - tip) / .4f));
        if (much > 0) {
            const Battle::Skill &s = battle.skill(action(slot));
            const std::vector<std::string> all = ui.lines(U::Small, s.what, 314);
            const f32 left = 448, h = 42 + 18 * all.size(), top = 602 - BarLift - h;
            char cost[64];
            if (s.rules & Armoury::Medicine) snprintf(cost, sizeof cost, "Self    Shared recast %.0f s", s.again);
            else if (s.mp) snprintf(cost, sizeof cost, "MP Cost %d   Cast Time %.0f s   Recast %.0f s", battle.mpCost(s), s.lands / 30, s.again);
            else if (s.tp) snprintf(cost, sizeof cost, "TP Cost %u   Recast %.0f s", battle.tpCost(action(slot)), battle.stamina.recast(s));
            else snprintf(cost, sizeof cost, "Recast %.0f s", s.again);
            barWay(0), ui.way.much *= much;
            panel(left, top, 338, h);
            ui.text(U::Small, left + 12, top + 18, s.name, White), ui.text(U::Small, left + 12, top + 35, cost, Brass, Slant);
            if (settings.stamina) ui.right(U::Small, left + 326, top + 18, staminaCost(s), Gold, Slant);
            for (size_t i = 0; i < all.size(); ++i) ui.text(U::Small, left + 12, top + 53 + 18 * i, all[i].c_str(), Pale);
        }
    }
    ui.way = {};
}

// Whoever is the target, and while he goes through his party the one that is marked. Those of his party show their HP as a beast does.
void alphaTarget() {
    const bool marked = targeting.member != Targeting::None;
    const s32 who = marked ? targeting.member : target;
    const bool foe = beast(who), mine = who == Targeting::Self, hers = !mine && part(who) == Crowd::Friend;
    const char *what = marked ? "Confirm" : targeting.tracking() ? "Locked" : "Target";
    const f32 end = 966, from = end - .8f * ui.wide(U::Small, what);
    if (foe) ui.put(U::Orb, 811, 488, 18, 18), ui.put(U::Ring, 813, 490, 14, 14);
    const char *name = mine ? self.name : called(who);
    const f32 start = foe ? 831 : 812;
    ui.grown = fminf(1, (974 - start) / fmaxf(1, ui.wide(U::Small, name)));
    ui.text(U::Small, start, 500, name, White, Slant);
    ui.grown = 1;
    alphaLine(798, 505, from - 2 - 798, Brass);
    ui.fill(end + 1, 509.5f, 7, 1.5f, 0xb0a888ffu);
    if (foe) {
        const Battle::Foe &f = battle.foes[Battle::of(who)];
        char detail[32];
        snprintf(detail, sizeof detail, "Lv.%u  %s", f.level, temper(f));
        alphaLabel(812, 541, detail, Battle::aggressive(f) ? Colour(Red) : Colour(Brass));
        alphaGauge(812, 520, 162, U::Hp, f32(f.hp) / f.most, enemy.high);
    } else if (mine || hers) alphaGauge(812, 520, 162, U::Hp, mine ? f32(self.hp) / self.mostHp : f32(battle.ally.hp) / battle.ally.most);
    alphaLabel(from, 513, what, marked ? Colour(Gold) : Colour(Brass));
    ui.way = {};
}

void alphaTab(f32 x, f32 w, const char *name, bool chosen) {
    ui.framed(chosen ? U::Tab : U::TabDim, x, 430, w, 19, 10, 0, 10, 0);
    ui.grown = .83f;
    ui.centred(U::Small, x + w / 2, 444, name, chosen ? White : Grey, Slant);
    ui.grown = 1;
}
void alphaLog() {
    ui.way.down = -BarLift - (gearOpen() ? 4 : 40); // The selected action rises above the row.
    alphaTab(5, 67, "General", true), alphaTab(74, 60, "Battle", false);
    ui.grown = .94f;
    const size_t first = log.size() > 10 ? log.size() - 10 : 0;
    for (size_t i = first; i < log.size(); ++i) {
        const Line &line = log[i];
        const Colour c = line.colour == Did || line.colour == Suffered ? 0xf0df93ffu : line.colour;
        ui.text(U::Small, 10 + line.in, 463 + 19 * (i - first), line.text.c_str(), faded(c, soft((clock - line.born) / .3f)));
    }
    ui.grown = 1, ui.way = {};
}

void alphaLeve(const Leve &l) {
    const f32 x = 146, y = 38, w = 324, h = 125;
    // Round at the corners, clear above and dark below
    const Colour top = 0x20282c50u, low = 0x0a0c0ee6u;
    ui.fill(x + 4, y, w - 8, 2, top), ui.fill(x + 1.5f, y + 2, w - 3, 3, top);
    ui.fill(x, y + 5, w, h - 10, top, low);
    ui.fill(x + 1.5f, y + h - 5, w - 3, 3, low), ui.fill(x + 4, y + h - 2, w - 8, 2, low);
    ui.framed(U::Sill, x - 2, y + h - 18, w + 4, 21, 13, 0, 13, 0, 0xdce0e4c0u);
    ui.across(x + 2, y + 1, w - 4, 20, 0x0c0e1090u, 0x0c0e1010u);
    ui.put(U::Plate, 62, 39, 80, 126);
    ui.put(U::Needle, x + 9, y + 5);
    ui.grown = .9f;
    ui.text(U::Small, x + 25, y + 16, l.is().title, White, Slant);
    ui.grown = 1;
    alphaLine(x, y + 18, w - 4, 0xc8d0d0e0u);
    ui.grown = fminf(1, 222 / fmaxf(1, ui.wide(U::Small, l.is().task)));
    ui.text(U::Small, x + 12, y + 44, l.is().task, White);
    ui.grown = 1;
    const u32 left = u32(ceilf(l.left));
    char value[32];
    snprintf(value, sizeof value, "%u:%02u", left / 60, left % 60);
    ui.put(U::Clock, 388, 66, 17, 17);
    ui.grown = .9f;
    ui.text(U::Small, 407, y + 44, value, left < 60 ? Red : White, Slant);
    ui.grown = 1;
    ui.across(x + 8, y + 49, w - 16, 1, 0xc0c8c8b0u, 0xc0c8c870u);
    ui.put(U::Objective, x + 12, y + 56, 16, 16);
    ui.grown = .88f;
    ui.text(U::Small, x + 30, y + 69, Battle::kind(l.is().kind).name, White);
    snprintf(value, sizeof value, "%u/%u", l.done, l.is().goal);
    ui.right(U::Small, 437, y + 69, value, White, Slant);
    ui.grown = 1;
    ui.way = {};
}
