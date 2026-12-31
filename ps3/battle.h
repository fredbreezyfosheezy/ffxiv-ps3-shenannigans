#pragma once
// Fighting: what he can do with a spear, what a dodo does about it, and who wins. It is a part of main.cpp and uses what stands
// there. It draws nothing and says nothing by itself: words, numbers and sparks lie here until play.h takes them.
//
// The rules never were in the game's files, as the server knew them, so these are ours. What is known was kept: which skills a
// lancer of level 11 has, what they cost and how soon they can be used again, that TP grow by a third of a thousand with every
// hit, that he strikes every 3.5 seconds and a dodo every 4.2, and where in La Noscea they live.

struct Battle {
    struct Skill { const char *name, *what; u32 level, tp; f32 again; u32 power; int act; }; // again: seconds. power: 100 is as much as nothing special.
    enum { TrueThrust, VorpalThrust, Feint, HeavyThrust, BloodForBlood, Skills };
    static const Skill &skill(u32 i) {
        static const Skill all[Skills] = {
            {"True Thrust", "A quick thrust. From the front it never misses.", 1, 1000, 10, 105, Body::Thrust},
            {"Vorpal Thrust", "A strong thrust. From behind it is often critical, and right after True Thrust it is stronger.", 2, 1500, 20, 130, Body::Thrust},
            {"Feint", "Never misses, but can only be used right after a miss.", 4, 250, 10, 89, Body::Thrust},
            {"Heavy Thrust", "Three times out of four the enemy stands dazed for 4 seconds.", 10, 1500, 20, 116, Body::Slash},
            {"Blood for Blood", "Costs a tenth of your HP. Your next skill hits half as hard again.", 6, 0, 60, 0, Body::Able}};
        return all[i];
    }
    // One cue for damage, the hit reaction and the part of the swing that leaves a trail.
    static float contact(int act) {
        return act == Body::Slash ? 29 : act == Body::Thrust ? 30 : act == Body::Hit3 ? 11 : 13;
    }
    struct Kind { const char *name, *plain; u32 body, level, hp, hits, exp; f32 size; };
    static const Kind &kind(u32 i) {
        static const Kind all[] = {{"Lesser Dodo", "lesser dodo", 0, 9, 170, 15, 130, .84f}, {"Dodo", "dodo", 1, 11, 230, 19, 190, 1}, {"Fat Dodo", "fat dodo", 2, 12, 310, 23, 260, 1.14f}, {"Old Stumpfoot", "Old Stumpfoot", 2, 14, 640, 29, 1200, 1.75f}};
        return all[i];
    }
    struct Home { const char *map; u32 kind; f32 x, z; };
    static const Home *homes(u32 &count) {
        static const Home all[] = {{"lower-la-noscea", 1, 640.6f, -87}, {"lower-la-noscea", 0, 626.7f, -83.5f}, {"lower-la-noscea", 2, 657, -69.2f}, {"lower-la-noscea", 1, 594.7f, -69.9f}, {"lower-la-noscea", 2, 560.8f, -66}, {"lower-la-noscea", 1, 552.1f, -26.3f},
                                   {"lower-la-noscea", 0, 554.6f, 22.1f}, {"lower-la-noscea", 0, 607, -33}, {"lower-la-noscea", 0, 619, -52}, {"lower-la-noscea", 3, 688, -96}};
        count = sizeof all / sizeof *all;
        return all;
    }
    static u32 needs(u32 level) { static const u32 all[] = {5000, 5900, 6800, 7700, 8700, 9700, 11000, 12000, 13000, 15000, 16000, 20000, 22000, 23000, 25000, 27000}; return all[level < 10 ? 0 : level > 25 ? 15 : level - 10]; }

    // He as he will come from the server one day. Until then he begins as in Fred's recording and grows here.
    struct Self { const char *name = "Johnny Carbuncle", *work = "Lancer"; u32 level = 11; s32 hp = 342, mostHp = 342, mp = 157; u32 tp = 0, mostTp = 3000, exp = 4859, next = 5900; } self;
    void grow(u32 level, u32 exp) { self.level = std::max(1u, std::min(50u, level)), self.next = needs(self.level), self.exp = std::min(exp, self.next - 1), self.mostHp = 342 + 26 * (s32(self.level) - 11), self.hp = std::min(self.hp, self.mostHp); }

    enum State { Calm, Angry, Back, Dead };
    struct Foe { u32 who, kind; s32 hp, most; f32 home[3]; State state; f32 wait, next, dazed, dead, flash; u32 bites; f32 to[2]; int how, bite; bool hit; };
    std::vector<Foe> foes;
    s32 engaged = -1;             // Which one he fights
    bool drawn = false, inHand = false, fallen = false, fresh = false; // fresh: that he has more experience than is written down
    f32 swing = 0, idle = 0, missed = 0, truly = 0, blood = 0, since = 9, down = 0; // Until the next blow, since the last fight, how long a miss, True Thrust and blood still count, since he was hurt, since he fell
    f32 again[Skills] = {};       // Until each can be used again
    f32 heal = 0, tire = 0;
    u32 turn = 0, dice = 88172645;
    s32 blow = -1, victim = -1;   // What he is about to hit with (a skill, or Skills for a plain blow), and whom
    enum Tone { Mine, Theirs, Good, Plain, Grown };
    struct Word { std::string text; Tone tone; };
    std::vector<Word> words;
    enum Look { White, Strong, Red, Miss, Exp };
    struct Number { f32 at[3]; char text[24]; Look look; f32 age; bool large; };
    std::vector<Number> numbers;
    // Separate clocks let the aura finish while the next attack starts.
    struct Light { f32 frame = 1000; bool landed = false; f32 at[3] = {}; } light[Skills];
    f32 arrival[Skills] = {};     // When the schedule of a skill calls its target
    struct Impact { f32 at[3], age; u32 skill; } impact = {{}, 1, Skills};
    struct Spark { f32 at[3], way[3], age, last, size; bool red; };
    std::vector<Spark> sparks;
    struct Edge { f32 in[3], out[3], age; bool skill; };
    bool skillTrail = false, voiced = false, swung = false;
    static constexpr float trailLife = .16f;
    void swingAt(int act, int which) {
        trail.clear(), voiced = swung = false, skillTrail = which < Skills;
        blow = which, victim = engaged;
        hero.perform(act);
    }
    std::vector<Edge> trail;      // Where the blade has just been
    f32 grown = 9;                // Since he reached another level

    f32 chance() { dice ^= dice << 13, dice ^= dice >> 17, dice ^= dice << 5; return (dice >> 8) / 16777216.f; }
    __attribute__((format(printf, 3, 4))) void tell(Tone tone, const char *how, ...) {
        char s[256];
        va_list a;
        va_start(a, how), vsnprintf(s, sizeof s, how, a), va_end(a);
        words.push_back({s, tone});
    }
    Person &body(const Foe &f) const { return crowd.people[f.who]; }
    // Between the two of them, from side to side
    f32 gap(const Foe &f) const { const Person &p = body(f); const f32 x = p.at[0] - hero.at[0], z = p.at[2] - hero.at[2]; return sqrtf(x * x + z * z) - p.room() - hero.room(); }
    static constexpr f32 Reach = 2;
    bool can() const { return hero.body && hero.body->hand >= 0; } // Whether he has a spear and knows how to use it
    Foe *foe() { return engaged >= 0 && engaged < s32(foes.size()) ? &foes[engaged] : nullptr; }
    static s32 of(s32 i) { return i >= 0 && i < s32(crowd.minds.size()) ? crowd.minds[i].foe : -1; } // Which one of them somebody of the crowd is
    bool rooted() const { return fallen || ((hero.busy(Body::Thrust) || hero.busy(Body::Slash)) && !hero.act.more); } // While he uses a skill he does not walk.
    bool fighting() const { for (const Foe &f : foes) if (f.state == Angry) return true; return false; }
    u32 most() const { u32 n = 0, count; const Home *h = homes(count); for (u32 i = 0; i < count; i++) n += !strcmp(h[i].map, here.c_str()); return n; }

    // ---- Coming and going ----

    std::string here;
    // The beasts of a map take their places behind the people. After the crowd was filled, every time.
    void enter() {
        impact.age = 1;
        for (Light &l : light) l = {};
        foes.clear(), numbers.clear(), sparks.clear(), trail.clear(), engaged = -1, blow = -1, fallen = false;
        sparks.reserve(96), trail.reserve(32);
        if (hero.body) hero.stop();
        put();
        u32 count;
        const Home *h = homes(count);
        for (u32 i = 0; i < count && gear.bodies.size() > 3; i++) {
            f32 y;
            if (here != h[i].map || !ground.at(h[i].x, h[i].z, y)) continue;
            const Kind &k = kind(h[i].kind);
            Person p(gear.bodies[k.body]);
            p.size = k.size, p.girth = .4f, p.put(ground, h[i].x, h[i].z), p.yaw = chance() * 6.28f, p.time[Body::Stand] = chance() * p.how().length(Body::Stand);
            foes.push_back({u32(crowd.people.size()), h[i].kind, s32(k.hp), s32(k.hp), {h[i].x, y, h[i].z}, Calm, 2 + 6 * chance(), 0, 0, 0, 9, 0, {}, 0, -1, false});
            crowd.people.push_back(p), crowd.minds.push_back({{}, 0, 0, 0, u32(crowd.minds.size()), 1, 0, false, 0, -2, s32(foes.size()) - 1});
        }
    }
    void put() { drawn = inHand = false, hero.become(Body::Peace); } // The spear is on his back again, at once.
    void draw(bool on) {
        if (!can() || on == drawn || fallen) return;
        drawn = on, idle = 0;
        hero.perform(on ? Body::Draw : Body::Sheathe), hero.become(on ? Body::Battle : Body::Peace);
        if (!on) engaged = -1;
    }
    void engage(s32 i) {
        if (!can() || fallen || i < 0 || foes[i].state == Dead) return;
        if (!drawn) draw(true), swing = 1.1f;
        else if (engaged != i) swing = fmaxf(swing, .4f);
        engaged = i; // He walks up to it himself.
    }

    // ---- What he does ----

    // Why a skill cannot be used now, or nothing
    const char *wrong(u32 i) {
        const Skill &s = skill(i);
        const Foe *f = foe();
        if (s.level > self.level) return "You have not learned that yet.";
        if (again[i] > 0) return "That is not ready yet.";
        if (self.tp < s.tp) return "You have not enough TP.";
        if (i == Feint && missed <= 0) return "Only right after a miss.";
        if (i != BloodForBlood && (!f || f->state == Dead)) return "You have no target.";
        if (i != BloodForBlood && gap(*f) > Reach + .6f) return "The target is too far away.";
        if (i == BloodForBlood && blood > 0) return "Your blood is up already.";
        return ((hero.busy(Body::Thrust) || hero.busy(Body::Slash)) && !hero.act.recovered()) || hero.busy(Body::Able) || hero.busy(Body::Draw) || blow >= 0 ? "" : nullptr;
    }
    bool use(u32 i) {
        if (fallen || !drawn) return false;
        if (const char *w = wrong(i)) {
            if (*w) tell(Plain, "%s", w);
            return false;
        }
        const Skill &s = skill(i);
        light[i] = {0, false, {}};
        self.tp -= s.tp, again[i] = s.again, idle = 0;
        if (i == BloodForBlood) {
            const s32 cost = self.mostHp / 10;
            self.hp = std::max(1, self.hp - cost), blood = 30;
            hero.perform(s.act), tell(Good, "You use %s.", s.name);
            return true;
        }
        swing = fmaxf(swing, 2.2f);
        face(*foe()), swingAt(s.act, i), tell(Plain, "You use %s.", s.name);
        return true;
    }
    static void face(const Foe &f) { const Person &p = crowd.people[f.who]; hero.turnTo(atan2f(p.at[0] - hero.at[0], p.at[2] - hero.at[2])); }
    static f32 aside(const Person &a, const Person &b) { return fabsf(Person::wrap(atan2f(b.at[0] - a.at[0], b.at[2] - a.at[2]) - a.yaw)); } // How far b is from where a looks

    void number(const Person &p, Look look, const char *text, bool large = false) {
        Number n = {{p.at[0] + (chance() - .5f) * .3f, p.at[1] + p.body->tall * p.size * .62f, p.at[2] + (chance() - .5f) * .3f}, {}, look, 0, large};
        snprintf(n.text, sizeof n.text, "%s", text), numbers.push_back(n);
        if (numbers.size() > 24) numbers.erase(numbers.begin());
    }
    static int reaction(const Person &p, const Person &from) {
        const HitSide side = hitSide(atan2f(from.at[0] - p.at[0], from.at[2] - p.at[2]) - p.yaw);
        const int clip = side == HitSide::Left ? Body::HurtLeft : side == HitSide::Right ? Body::HurtRight : side == HitSide::Back ? Body::HurtBack : Body::Hurt;
        return p.body->acts[clip] ? clip : Body::Hurt;
    }
    void burst(const Person &p, const Person &from, bool red, u32 action = Skills) { // Where a blow lands
        const f32 x = from.at[0] - p.at[0], z = from.at[2] - p.at[2], n = 1 / fmaxf(.01f, sqrtf(x * x + z * z)), facing = cosf(atan2f(x, z) - p.yaw), side = p.body->wide * .54f, ahead = p.girth > 0 ? p.body->tall * .66f : side * .6f; // A dodo is longer than it is wide.
        // Aim for the breast, not the end of the beak. At close range the beak reaches behind his hands.
        const f32 out = fminf(sqrtf(side * side * (1 - facing * facing) + ahead * ahead * facing * facing), red ? side : .28f) * p.size;
        const f32 height = p.at[1] + p.body->tall * p.size * (red ? .52f : .64f);
        if (!red) impact = {{p.at[0] + x * n * out, height, p.at[2] + z * n * out}, 0, action};
        if (action < Skills) {
            Light &l = light[action];
            l.landed = true, l.frame = hero.into();
            memcpy(l.at, impact.at, sizeof l.at);
            return; // The skill has its own sequence.
        }
        for (int i = 0; i < 8; i++) {
            // Keep visual variation independent of combat rolls.
            const f32 a = i * 2.39996f + (dice & 255) * .02454f, v = 2.1f * (.45f + .2f * (i % 5)), up = 1.2f + .5f * (i * 3 % 5);
            sparks.push_back({{p.at[0] + x * n * out, height, p.at[2] + z * n * out}, {cosf(a) * v + x * n, up, sinf(a) * v + z * n}, 0, .2f + .06f * (i % 5), .05f, red});
        }
    }
    void strike() { // His blow arrives.
        const u32 with = blow;
        blow = -1;
        if (victim < 0 || victim >= s32(foes.size())) return;
        Foe &f = foes[victim];
        const Kind &k = kind(f.kind);
        Person &p = body(f);
        if (f.state == Dead || gap(f) > Reach + 1.4f) return;
        const f32 side = aside(p, hero);
        const bool front = side < .8f, behind = side > 2.3f, plain = with == Skills;
        if (f.state != Angry) p.perform(Body::Draw), f.next = 1.6f + chance();
        f.state = Angry, f.how = 0, idle = 0;
        const bool sure = with == Feint || (with == TrueThrust && front);
        if (!sure && chance() < .09f) {
            missed = 8, number(p, Miss, "Miss");
            return tell(Plain, plain ? "Your attack misses the %s." : "Your skill misses the %s.", k.plain);
        }
        const bool critical = chance() < (with == VorpalThrust && behind ? .5f : .07f);
        f32 much = (13 + self.level) * (.88f + .24f * chance()) * (1 + .04f * (s32(self.level) - s32(k.level)));
        if (!plain) much *= 2.9f * skill(with).power / 100 * (with == VorpalThrust && truly > 0 ? 1.4f : 1) * (blood > 0 ? 1.5f : 1), blood = 0;
        else self.tp = std::min(self.mostTp, self.tp + 333);
        if (critical) much *= 1.5f;
        truly = with == TrueThrust ? 8 : 0;
        const s32 n = std::max(1, s32(much));
        f.hp = std::max(0, f.hp - n), f.flash = 0;
        char text[24];
        snprintf(text, sizeof text, critical ? "%d!" : "%d", n);
        number(p, plain && !critical ? White : Strong, text, !plain || critical), burst(p, hero, false, with);
        tell(Mine, "%s%s hits the %s%s for %d points of damage.", critical ? "Critical! " : "", plain ? "Your attack" : skill(with).name, k.plain, front ? "" : behind ? " from behind" : " from the side", n);
        if (plain) cues.play(Cues::Impact); // A skill brings its own.
        if (!f.hp) return kill(f);
        if (f.bite < 0) cues.play(Cues::Pain);
        if (with == HeavyThrust && chance() < .75f) f.dazed = 4, tell(Good, "The %s is dazed.", k.plain);
        if (!plain || critical) f.bite = -1, p.perform(reaction(p, hero));
        else if (p.act.which < 0 || p.busy(Body::Draw)) p.perform(reaction(p, hero)), p.act.most = .5f;
    }
    void kill(Foe &f) {
        const Kind &k = kind(f.kind);
        f.state = Dead, f.dead = 0, f.bite = -1, f.how = 0;
        body(f).perform(Body::Fall, true), body(f).ghost = true;
        if (engaged >= 0 && &foes[engaged] == &f) engaged = -1;
        tell(Plain, "You defeat the %s.", k.plain);
        const u32 n = u32(k.exp * fmaxf(.2f, 1 + .12f * (s32(k.level) - s32(self.level))) * (.95f + .1f * chance()));
        char text[24];
        snprintf(text, sizeof text, "%u EXP", n), number(hero, Exp, text), tell(Plain, "You gain %u experience points.", n);
        self.exp += n, fresh = true;
        while (self.exp >= self.next && self.level < 50) {
            const u32 left = self.exp - self.next;
            grow(self.level + 1, left), self.hp = self.mostHp, grown = 0;
            tell(Grown, "You are now a lancer of level %u!", self.level);
        }
        if (!grown && !fighting()) hero.perform(Body::Cheer);
        // Somebody else may be at him already.
        f32 best = 9;
        for (u32 i = 0; i < foes.size() && engaged < 0; i++) if (foes[i].state == Angry && gap(foes[i]) < best) best = gap(foes[i]), engaged = i;
    }
    void hurt(Foe &f) { // Its bite arrives.
        const Kind &k = kind(f.kind);
        const bool strong = f.bite == Body::Slash || f.bite == Body::Thrust;
        if (fallen || gap(f) > 1.9f) return;
        since = 0, idle = 0;
        if (!strong && chance() < .12f) return number(hero, Miss, "Evade"), tell(Plain, "You evade the %s's attack.", k.plain);
        cues.character(2);
        const s32 n = std::max(1, s32(k.hits * (strong ? 1.9f : 1) * (.85f + .3f * chance()) * (1 + .05f * (s32(k.level) - s32(self.level)))));
        char text[24];
        snprintf(text, sizeof text, "%d", n);
        self.hp = std::max(0, self.hp - n), self.tp = std::min(self.mostTp, self.tp + 26);
        number(hero, Red, text, strong), burst(hero, body(f), true);
        tell(Theirs, "The %s's %s you for %d points of damage.", k.plain, strong ? f.bite == Body::Slash ? "headbutt hits" : "leap hits" : "attack hits", n);
        if (hero.act.which < 0) {
            hero.perform(reaction(hero, body(f))), hero.act.most = strong ? .9f : .45f;
        }
        if (engaged < 0 && drawn) engaged = s32(&f - foes.data());
        if (self.hp) return;
        fallen = true, down = 0, blow = -1, engaged = -1, self.tp = 0;
        hero.perform(Body::Fall, true);
        tell(Theirs, "You fall to the %s.", k.plain);
        for (Foe &o : foes) if (o.state == Angry) o.state = Back, o.bite = -1;
    }
    void rise() { fallen = false, self.hp = self.mostHp, self.tp = 0, hero.act.which = -1, hero.last.clear(), put(); }

    // ---- As time goes by ----

    void roam(Foe &f, f32 seconds) {
        Person &p = body(f);
        const f32 x = f.to[0] - p.at[0], z = f.to[1] - p.at[2];
        f.wait -= seconds;
        if (f.how && (x * x + z * z < .3f || f.wait < 0)) f.how = 0, f.wait = 3 + 9 * chance();
        else if (!f.how && f.wait < 0) {
            f.wait = 1;
            for (int i = 0; i < 6 && !f.how; i++) {
                const f32 a = chance() * 6.28f, d = 2 + 6 * chance();
                f32 y;
                f.to[0] = f.home[0] + sinf(a) * d, f.to[1] = f.home[2] + cosf(a) * d;
                if (ground.at(f.to[0], f.to[1], y) && fabsf(y - p.at[1]) < 2.5f) f.how = 1, f.wait = 12;
            }
        }
        go(f, x, z, f.how, seconds);
    }
    void go(Foe &f, f32 x, f32 z, int how, f32 seconds) {
        Person &p = body(f);
        const f32 n = 1 / fmaxf(.01f, sqrtf(x * x + z * z));
        p.step(ground, x * n, z * n, how, seconds);
        f32 to[3] = {p.at[0], p.at[1], p.at[2]}, y;
        bool met = p.apart(crowd.people, to);
        met |= p.apart(hero, to);
        if (met && ground.at(to[0], to[2], y) && fabsf(y - p.at[1]) < .8f) p.at[0] = to[0], p.at[2] = to[2];
    }
    void live(Foe &f, f32 seconds) {
        const Kind &k = kind(f.kind);
        Person &p = body(f);
        const f32 x = hero.at[0] - p.at[0], z = hero.at[2] - p.at[2], hx = f.home[0] - p.at[0], hz = f.home[2] - p.at[2], home = sqrtf(hx * hx + hz * hz);
        f.flash += seconds, f.dazed = fmaxf(0, f.dazed - seconds);
        const f32 want = f.state == Dead && f.dead > 6 ? 0 : 1;
        p.shown += fmaxf(-seconds / 1.4f, fminf(seconds / 1.4f, want - p.shown));
        p.become(f.state == Angry ? Body::Battle : Body::Peace);
        p.gazing = f.state == Angry || (f.state == Calm && !f.how && x * x + z * z < 36);
        if (p.gazing) p.gaze[0] = hero.at[0], p.gaze[1] = hero.at[1] + hero.body->tall * .8f, p.gaze[2] = hero.at[2];
        switch (f.state) {
        case Calm: return roam(f, seconds);
        case Back:
            f.hp = std::min(f.most, f.hp + std::max(1, s32(f.most * seconds * .3f)));
            if (home < 1.5f) f.state = Calm, f.hp = f.most, f.how = 0, f.wait = 4;
            return go(f, hx, hz, 2, seconds);
        case Dead:
            if (f.dead < 10.f / 30 && f.dead + seconds >= 10.f / 30) cues.play(Cues::Fall);
            f.dead += seconds, p.step(ground, 0, 0, 0, seconds);
            if (f.dead < 45 || x * x + z * z < 36) return;
            p.act.which = -1, p.last.clear(), p.ghost = false, p.shown = 0, p.manner = Body::Peace, p.put(ground, f.home[0], f.home[2]), poses.drop(p);
            f.state = Calm, f.hp = f.most, f.how = 0, f.wait = 3, f.dazed = 0;
            return;
        default: break;
        }
        if (home > 45 || fallen || people.away || !walking) { f.state = Back, f.bite = -1; if (engaged == s32(&f - foes.data())) engaged = -1; tell(Plain, "The %s loses interest in you.", k.plain); return; }
        if (f.bite >= 0) { // In the middle of a bite
            const float before = p.into();
            p.step(ground, 0, 0, 0, seconds);
            const bool first = f.bite == Body::Hit1;
            const float call = first ? 17 : 15;
            if (p.busy(f.bite)) {
                if (before < call && p.into() >= call) cues.play(first ? Cues::Cry : Cues::Call);
                if (before < 18 && p.into() >= 18) cues.play(first ? Cues::Bite : Cues::Peck);
            }
            const f32 frame = f.bite == Body::Hit1 ? 19 : 27;
            if (!f.hit && p.busy(f.bite) && p.into() >= frame) f.hit = true, hurt(f);
            if (!p.busy(f.bite)) f.bite = -1;
            return;
        }
        f.next -= seconds * (f.dazed > 0 ? 0 : 1);
        const f32 between = gap(f);
        if (f.dazed > 0) return p.step(ground, 0, 0, 0, seconds);
        f.how = between > (f.how ? Person::buffer + .2f : 1.25f) ? between > 2.5f ? 2 : 1 : 0;
        if (!f.how) {
            const f32 way = atan2f(x, z);
            if (fabsf(Person::wrap(way - p.yaw)) > .25f) p.turnTo(way);
            if (f.next < 0 && aside(p, hero) < .6f && !p.busy(Body::Draw)) {
                f.next = 4.2f, f.hit = false, f.bites++;
                f.bite = f.bites % 4 == 0 ? f.bites % 8 ? Body::Slash : Body::Thrust : f.bites % 3 == 0 ? Body::Hit2 : Body::Hit1;
                p.perform(f.bite);
            }
        }
        go(f, x, z, f.how, seconds);
    }
    void live(f32 seconds) {
        impact.age += seconds;
        for (Light &l : light) if (l.frame < 300) l.frame += 30 * seconds;
        for (f32 &a : again) a = fmaxf(0, a - seconds);
        missed = fmaxf(0, missed - seconds), truly = fmaxf(0, truly - seconds), blood = fmaxf(0, blood - seconds), since += seconds, grown += seconds, idle += seconds, down += fallen ? seconds : 0;
        for (Number &n : numbers) n.age += seconds;
        numbers.erase(std::remove_if(numbers.begin(), numbers.end(), [](const Number &n) { return n.age > 1.3f; }), numbers.end());
        for (Spark &s : sparks) { s.age += seconds; s.way[1] -= 9 * seconds; for (int i = 0; i < 3; i++) s.at[i] += s.way[i] * seconds; }
        sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark &s) { return s.age > s.last; }), sparks.end());
        for (Edge &e : trail) e.age += seconds;
        trail.erase(std::remove_if(trail.begin(), trail.end(), [](const Edge &e) { return e.age > trailLife; }), trail.end());
        if (!hero.body) return;
        for (Foe &f : foes) live(f, seconds);
        if (drawn ? hero.busy(Body::Draw) && hero.into() >= hero.body->gripFrames.draw : hero.busy(Body::Sheathe) && hero.into() >= hero.body->gripFrames.sheathe) inHand = drawn;
        if (hero.act.which != Body::Draw && hero.act.which != Body::Sheathe) inHand = drawn;
        if (fallen) return;
        const bool busy = fighting();
        if (!busy && idle > 4) { // He gets his breath back.
            heal += self.mostHp * .04f * seconds;
            if (heal >= 1) self.hp = std::min(self.mostHp, self.hp + s32(heal)), heal -= floorf(heal);
            if (!drawn) { tire += 90 * seconds; if (tire >= 1) self.tp -= std::min(self.tp, u32(tire)), tire -= floorf(tire); }
        }
        if (!drawn) return;
        if (!busy && engaged < 0 && idle > 9 && hero.act.which < 0) return draw(false); // Nobody is left.
        if (hero.busy(Body::Cheer) && hero.speed > .5f) hero.stop();
        if (blow >= 0) {
            const int act = blow < Skills ? skill(blow).act : Body::Hit1 + int((turn + 2) % 3);
            if (!hero.busy(act)) blow = -1;
            else {
                // The target schedule can begin later than the spear reaches full extension.
                const float frame = hero.into(), lands = blow < Skills && arrival[blow] > 0 ? arrival[blow] : contact(act);
                const int start = act == Body::Hit1 ? 8 : act == Body::Hit2 ? 6 : 5;
                if (blow == Skills && !voiced && frame >= start) voiced = true, cues.character(act == Body::Hit1 ? 0 : 1);
                if (blow == Skills && !swung && frame >= (act == Body::Hit1 ? 11 : act == Body::Hit2 ? 10 : 9))
                    swung = true, cues.play(act == Body::Hit1 ? Cues::Swing : Cues::Reverse);
                if (frame >= lands) strike();
            }
        }
        Foe *f = foe();
        if (!f) return;
        if (gap(*f) > 32) { engaged = -1; return; }
        swing -= seconds;
        if (gap(*f) > Reach) { swing = fmaxf(swing, .25f); return; }
        if (hero.speed < .3f && !hero.facing && aside(hero, body(*f)) > .2f) face(*f);
        if (swing <= 0 && blow < 0 && hero.act.which < 0 && aside(hero, body(*f)) < 1.1f) {
            swingAt(Body::Hit1 + turn++ % 3, Skills), swing = 3.5f;
        }
    }
    // After everybody has been bent: where the blade is now
    void watch(const Person &spear) {
        const Body::Move *m = hero.doing();
        const int act = hero.act.which;
        if (!inHand || !m || hero.act.more || act < Body::Hit1 || act > Body::Thrust) return;
        const float hit = contact(act);
        // Start on the first action sound cue for the three plain swings.
        const float start = act == Body::Hit1 ? 8 : act == Body::Hit2 ? 6 : act == Body::Hit3 ? 5 : hit - 5;
        if (hero.into() < start || hero.into() > hit + 2) return;
        // The second plain blow drives the butt forward. The blade is behind him.
        const float tip = act == Body::Hit2 ? -1.34f : 1.42f;
        f32 w[3][4];
        spear.frame(w);
        Edge e = {{}, {}, 0, skillTrail};
        for (int a = 0; a < 3; a++) e.in[a] = w[a][1] * (tip * .55f) + w[a][3], e.out[a] = w[a][1] * tip + w[a][3];
        if (trail.size() == 32) trail.erase(trail.begin());
        trail.push_back(e);
    }
};
