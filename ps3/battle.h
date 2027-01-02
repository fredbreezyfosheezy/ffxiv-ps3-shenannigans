#pragma once
#include "actions.h"
#include "spellfit.h"
#include "stamina.h"
#include "gearstats.h"
#include "leve.h"
#include "feedback.h"
// Fighting: what he can do with his weapon, what a dodo does about it, and who wins. It is a part of main.cpp and uses what stands
// there. It draws nothing and says nothing by itself: words, numbers and hits lie here until play.h takes them.
//
// The rules never were in the game's files, as the server knew them, so these are ours. What is known was kept: which skills
// somebody has (they stand in armoury.h), what they cost and how soon they can be used again, that TP grow by a third of a thousand with every
// hit, that he strikes every 3.5 seconds and a dodo every 4.2, and where in La Noscea they live.

struct Battle {
    Vibration vibration;
    Stamina stamina;
    typedef Armoury A;
    typedef A::Skill Skill;
    enum { Skills = A::Skills };
    static constexpr f32 SwingInterval = 3.5f;
    static_assert(int(A::Slash) == Body::Slash && int(A::Thrust) == Body::Thrust && int(A::Able) == Body::Able && int(A::BoonAct) == Body::Boon, "armoury.h says otherwise");
    u32 work = A::Lancer;         // What he is. The weapon in his main hand decides, see become().
    const Skill &skill(u32 i) const { return i > Skills ? ActionBar::skill(i - Skills) : A::skill(work, i); }
    bool follows(u32 action, int after) const {
        if (after < 0 || link < 0 || linked <= 0) return false;
        if (action < Skills) return link == after;
        return link > Skills && ActionBar::owner(link - Skills) == ActionBar::owner(action - Skills) &&
               ActionBar::index(link - Skills) == u32(after);
    }
    // One cue for damage and the hit reaction. It belongs to the weapon in his hand.
    static const Equipment::Blow &timing(const Person &p, int act) { return gear.sets[p.body->wields].blows[act == Body::Hit1 ? 0 : act == Body::Hit2 ? 1 : 2]; }
    static float contact(const Person &p, int act) {
        return act == Body::Slash ? 29 : act == Body::Thrust ? 30 : timing(p, act).hit;
    }
    struct Kind { const char *name, *plain; u32 body, level, hp, hits, exp; f32 size, sight = 0; bool boss = false; };
    enum { Bomb = 8, Aldgoat, Crab, Jellyfish, FirstBoss, Kinds = FirstBoss + 3 };
    static const Kind &kind(u32 i) {
        static const Kind all[Kinds] = {{"Lesser Dodo", "lesser dodo", 0, 9, 170, 15, 130, .84f}, {"Dodo", "dodo", 1, 11, 230, 19, 190, 1}, {"Fat Dodo", "fat dodo", 2, 12, 310, 23, 260, 1.14f}, {"Old Stumpfoot", "Old Stumpfoot", 2, 14, 640, 29, 1200, 1.75f, 0, true},
                                   {"Eggbreaker Dodo", "eggbreaker dodo", 1, 10, 210, 17, 140, .94f},
                                   {"Sea Puk", "sea puk", 4, 10, 200, 16, 140, 1},
                                   {"Yarzon Scavenger", "yarzon scavenger", 5, 10, 285, 21, 200, .8f},
                                   {"Nestling Buzzard", "nestling buzzard", 6, 10, 185, 16, 130, 1},
                                   {"Bomb", "bomb", 10, 12, 240, 22, 225, 1, 8},
                                   {"Aldgoat", "aldgoat", 11, 11, 285, 20, 210, 1},
                                   {"Rock Crab", "rock crab", 12, 10, 260, 17, 175, 1},
                                   {"Jellyfish", "jellyfish", 13, 10, 185, 16, 165, 1, 7},
                                   {"Cindermaw", "Cindermaw", 10, 14, 530, 28, 1050, 1, 12, true},
                                   {"Ironcarapace", "Ironcarapace", 12, 14, 670, 24, 1100, 1, 12, true},
                                   {"Stormhorn", "Stormhorn", 11, 15, 610, 29, 1250, 1, 12, true}};
        return all[i];
    }
    struct Home { const char *map; u32 kind; f32 x, z; };
    static const Home *homes(u32 &count) {
        static const Home all[] = {{"lower-la-noscea", 1, 640.6f, -87}, {"lower-la-noscea", 0, 626.7f, -83.5f}, {"lower-la-noscea", 2, 657, -69.2f}, {"lower-la-noscea", 1, 594.7f, -69.9f}, {"lower-la-noscea", 2, 560.8f, -66}, {"lower-la-noscea", 1, 552.1f, -26.3f},
                                   {"lower-la-noscea", 0, 554.6f, 22.1f}, {"lower-la-noscea", 0, 607, -33}, {"lower-la-noscea", 0, 619, -52}, {"lower-la-noscea", 3, 635, -8},
                                   {"lower-la-noscea", Aldgoat, 570, -10}, {"lower-la-noscea", Aldgoat, 620, 10},
                                   {"lower-la-noscea", Crab, 580, 30}, {"lower-la-noscea", Crab, 650, 20},
                                   {"lower-la-noscea", Bomb, 540, -50}, {"lower-la-noscea", Bomb, 660, -10},
                                   {"lower-la-noscea", Jellyfish, 540, 10}, {"lower-la-noscea", Jellyfish, 630, 50}};
        count = sizeof all / sizeof *all;
        return all;
    }
    static u32 needs(u32 level) { static const u32 all[] = {5000, 5900, 6800, 7700, 8700, 9700, 11000, 12000, 13000, 15000, 16000, 20000, 22000, 23000, 25000, 27000}; return all[level < 10 ? 0 : level > 25 ? 15 : level - 10]; }

    // He as he will come from the server one day. Until then he begins as in Fred's recording and grows here.
    enum { MaxMp = 157, MaxLevel = 50 };
    bool cleric = false, parsimony = false, necrogenesis = false;
    f32 mana = 0;
    struct Self { const char *name = "Johnny Carbuncle", *work = A::work(A::Lancer).name; u32 level = 11; s32 hp = 342, mostHp = 342, mp = MaxMp; u32 tp = 0, mostTp = 3000, exp = 4859, next = 5900; } self;
    void grow(u32 level, u32 exp) { self.level = std::max(1u, std::min(u32(MaxLevel), level)), self.next = needs(self.level), self.exp = std::min(exp, self.next - 1), self.mostHp = 342 + 26 * (s32(self.level) - 11), self.hp = std::min(self.hp, self.mostHp); }

    enum State { Calm, Angry, Back, Dead };
    struct Foe { u32 who, kind; s32 hp, most; f32 home[3]; State state; f32 wait, next, dazed, dead, flash; u32 bites; f32 to[2]; int how, bite; bool hit; u32 level; s32 hurtBy[2]; bool other, marked; BeastMove move{}; bool interrupted = false; f32 flinch = 0; }; // hurtBy: how much he and his companion did to it. other: that it is after the companion. marked: that it belongs to the guildleve
    std::vector<Foe> foes;
    s32 engaged = -1;             // Which one he fights
    Leve leve;
    bool armed = true;            // Whether he has a weapon with him, see the page Gear
    // What his clothes are good for, as the 57 he has in the recording. The shares of the pieces are ours.
    static u32 guard(u32 slot) { static const u32 all[Slots] = {8, 18, 7, 12, 9, 3}; return all[slot]; }
    static u32 defense(const Person &p) { u32 n = 0; for (u32 s = 0; s < Slots; s++) n += !p.body->wardrobe || p.worn >> s & 1 ? guard(s) : 0; return n; }

    // His companion. She walks with him, joins a fight that has begun and never begins one herself.
    struct Ally {
        static const char *name() { return "K'rhesa Volh"; }
        static const char *first() { return "K'rhesa"; }
        s32 who = -1;             // Which one of the crowd
        bool with = true, drawn = false, fallen = false;
        u32 inHand = 0;           // Which of her weapons are, one bit each
        enum { MaxMp = 170 };
        s32 hp = 318, most = 318, mp = MaxMp, foe = -1, blow = -1;
        f32 next = 0, again = 0, idle = 0, down = 0, heal = 0, stuck = 0;
        u32 turn = 0;
        bool voiced = false, swung = false;
        int how = 0;
        Held weapons;
    } ally;
    Person *friend_() { return ally.who >= 0 && ally.who < s32(crowd.people.size()) ? &crowd.people[ally.who] : nullptr; }
    bool helped() { return friend_() && ally.with && !ally.fallen && friend_()->shown > .5f; } // Whether she is there and on her feet
    u32 inHand = 0;               // Which of his weapons are, one bit each
    bool drawn = false, fallen = false, fresh = false; // fresh: that he has more experience than is written down
    f32 swing = 0, idle = 0, missed = 0, blocked = 0, linked = 0, blood = 0, since = 9, down = 0; // Until the next blow, since the last fight, how long a miss, a block, a skill and blood still count, since he was hurt, since he fell
    bool shieldOn = true;
    bool trait(unsigned kind, unsigned row) const { return A::learned(work, self.level, kind, row); }
    u32 defense() const { return defense(hero) + (trait(A::Gladiator, 0) ? 8 : 0); }
    f32 protect = 0;
    f32 protection(bool party, bool near = true) const {
        if (party && !near) return 1;
        if (protect > 0) return trait(A::Conjurer, 1) ? A::Spared - .08f : A::Spared;
        return rampart > 0 && (!party || trait(A::Gladiator, 1)) ? A::Spared : 1;
    }
    f32 rampart = 0, boon = 0;    // How long these still last
    s32 link = -1;                // The skill that hit last, for one that is stronger after it
    f32 castLeft = 0;
    int force = 0, charge = 0; // Both fixed when the blow starts, even if another slice comes before contact.
    // With stamina the next action may begin soon after the last one has landed, and need not wait for the end of the motion. A skill
    // lasts 110 frames, a blow 34 to 39, and both land long before. Ours, as is how early one can ask for the next.
    static constexpr f32 Soon = .6f;
    f32 rest = 0;                 // Seconds until his hands are free again
    f32 attackTime = 0;          // From a manual swing to the end of its recovery
    f32 touched = 9;              // Seconds since he last chose something on the bar
    f32 recovery(u32 which) const { return (which == Skills ? (stamina.enabled && !charge ? 6 : 9) : skill(which).mp ? 8 : 10 + skill(which).late) / 30; }
    // In which frame the blow lands that is on its way. The target schedule can begin later than the weapon reaches furthest.
    int acting() const { return blow != Skills ? skill(blow).act : Body::Hit1 + int((turn + 2) % 3); }
    f32 lands() const { return blow == Skills ? contact(hero, acting()) : skill(blow).lands > 0 ? skill(blow).lands : blow < Skills && arrival[blow] > 0 ? arrival[blow] : contact(hero, acting()); }
    float attackProgress() const {
        if (attackTime <= 0) return 1;
        const float left = blow == Skills ? fmaxf(0, lands() - hero.into()) / 30 + recovery(Skills) : rest;
        return fmaxf(0, 1 - left / attackTime);
    }
    // Seconds until his hands and the gauge allow this one
    f32 until(u32 which, int held = 0) {
        const bool off = which != Skills && Stamina::shielded(skill(which));
        const int cost = which == Skills ? Stamina::price(held) : Stamina::cost(skill(which));
        f32 hands = rest, gauge = stamina.until(off, cost);
        if (blow >= 0) {
            const f32 left = blow > Skills && skill(blow).mp ? fmaxf(0, castLeft) : fmaxf(0, lands() - hero.into()) / 30;
            hands = left + recovery(blow);
        }
        return fmaxf(hands, gauge);
    }
    bool free(bool off, int cost) const {
        if (stamina.enabled) return blow < 0 && rest <= 0 && stamina.ready(off, cost);
        return !((hero.busy(Body::Thrust) || hero.busy(Body::Slash)) && !hero.act.recovered()) && !hero.busy(Body::Able) && !hero.busy(Body::Boon) && !hero.busy(Body::Draw) && blow < 0;
    }
    f32 again[Skills + 1 + ActionBar::Count] = {};       // Until each can be used again
    f32 waitFor(u32 i) const { return stamina.wait(skill(i), again[i]); }
    ActionBar::Kit kit;
    static constexpr unsigned FirstItem = Skills + 1 + ActionBar::Skills;
    const char *medicineProblem(unsigned n) const {
        if (!kit.left[n]) return "You have none left.";
        if ((n < 2 || n == 4) && self.hp < self.mostHp) return nullptr;
        if (n >= 2 && self.mp < MaxMp) return nullptr;
        return n < 2 ? "HP full" : n < 4 ? "MP full" : "HP and MP full";
    }
    void drink(unsigned n) {
        const Skill &s = ActionBar::medicine(n);
        const s32 hp = self.hp, mp = self.mp;
        if (n < 2 || n == 4) self.hp = std::min(self.mostHp, hp + self.mostHp * s32(s.power) / 100);
        if (n >= 2) self.mp = std::min(s32(MaxMp), mp + MaxMp * s32(s.power) / 100);
        for (unsigned i = 0; i < ActionBar::Medicines; ++i) again[FirstItem + i] = s.again;
        --kit.left[n], fresh = true, rest = .5f, idle = 0;
        char restored[24];
        if (hp != self.hp && mp != self.mp) snprintf(restored, sizeof restored, "+%d HP +%d MP", self.hp - hp, self.mp - mp);
        else if (hp != self.hp) snprintf(restored, sizeof restored, "+%d HP", self.hp - hp);
        else snprintf(restored, sizeof restored, "+%d MP", self.mp - mp);
        number(hero, Restored, restored, false);
        tell(Good, "%s  %s", s.name, restored);
    }
    f32 heal = 0, tire = 0;
    u32 turn = 0, dice = 88172645;
    s32 blow = -1, victim = -1;   // What he is about to hit with (a skill, or Skills for a plain blow), and whom
    enum Tone { Mine, Theirs, Good, Plain, Grown };
    struct Word { std::string text; Tone tone; };
    std::vector<Word> words;
    enum Look { White, Strong, Red, Miss, Exp, Restored };
    struct Number { f32 at[3]; char text[24]; Look look; f32 age; bool large; };
    std::vector<Number> numbers;
    // Separate clocks let the aura finish while the next attack starts.
    struct Light { f32 frame = 1000; bool landed = false; f32 at[3] = {}, round = 0, grown = 1; } light[Skills], spells[2 * Skills];
    enum Recipient { Automatic, Myself, Companion } recipient = Automatic;
    bool curingAlly = false;
    f32 casting() { // How much of a spell is cast, from 0 to 1. Less than 0 without one.
        if (blow < 0 || blow == Skills || !skill(blow).mp) return -1;
        const f32 done = blow > Skills ? 1 - castLeft * 30 / skill(blow).lands : hero.into() / skill(blow).lands;
        return fmaxf(0, fminf(1, done));
    }
    bool castingCure() { return blow >= 0 && blow != Skills && (skill(blow).rules & A::Heal); }
    bool canCureAlly() { return helped() && ally.hp > 0 && gap(*friend_(), hero) <= A::SpellRange; }
    bool cureAlly() {
        if (castingCure()) return curingAlly;
        if (recipient != Automatic) return recipient == Companion;
        return canCureAlly() && A::cureCompanion(self.hp, self.mostHp, ally.hp, ally.most);
    }
    void shine(u32 i, const Person &p) {
        spells[i] = {0, true, {p.at[0], p.at[1] + p.lift + p.body->tall * p.size * .52f, p.at[2]}, p.body->round * p.size, SpellFit::grow(p.body->tall * p.size, p.body->wide * p.size)};
    }
    f32 arrival[Skills] = {};     // When the schedule of a skill calls its target
    struct Impact { f32 at[3], age; u32 skill; } impact = {{}, 1, Skills};
    static constexpr u32 GuardFlash = 1u << Hits::Sets; // Reuse the strike clock and contact point with the installed ring and glow.
    std::vector<Hits::Strike> strikes; // The light of the hits, for hits.h
    bool voiced = false, swung = false, sounded = false;
    void swingAt(int act, int which) {
        voiced = swung = sounded = false;
        blow = which, victim = engaged;
        hero.perform(act);
    }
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
    static f32 gap(const Person &a, const Person &b) { const f32 x = a.at[0] - b.at[0], z = a.at[2] - b.at[2]; return sqrtf(x * x + z * z) - a.room() - b.room(); }
    f32 gap(const Foe &f) const { return gap(body(f), hero); }
    const Person &prey(const Foe &f) { return f.other && helped() ? *friend_() : hero; }
    static constexpr f32 Reach = 2;
    bool can() const { return armed && hero.body && hero.body->hand >= 0; } // Whether he has a weapon and knows how to use it
    Foe *foe() { return engaged >= 0 && engaged < s32(foes.size()) ? &foes[engaged] : nullptr; }
    static s32 of(s32 i) { return i >= 0 && i < s32(crowd.minds.size()) ? crowd.minds[i].foe : -1; } // Which one of them somebody of the crowd is
    bool rooted() const { return fallen || hero.reeling() || ((blow > Skills && skill(blow).mp) || (work >= A::Conjurer && blow >= 0 && blow < Skills)) || ((hero.busy(Body::Thrust) || hero.busy(Body::Slash)) && (stamina.enabled ? blow >= 0 || rest > 0 : !hero.act.more)); } // While he uses a skill he does not walk.
    bool fighting() const { for (const Foe &f : foes) if (f.state == Angry) return true; return false; }
    u32 most() const { u32 n = 0, count; const Home *h = homes(count); for (u32 i = 0; i < count; i++) n += !strcmp(h[i].map, here.c_str()); u32 goal = 0; for (u32 i = 0; i < Leve::Plates; i++) if (here == Leve::plate(i).map) goal = std::max(goal, Leve::plate(i).goal); return n + 2 + goal + (here == "lower-la-noscea" && gear.bodies.size() >= 14 ? Kinds - FirstBoss : 0); } // And his companion, the levemete, and those of the largest guildleve here

    // ---- Coming and going ----

    std::string here;
    // The beasts of a map take their places behind the people. After the crowd was filled, every time.
    void enter() {
        stamina.stop();
        cues.chant(false);
        impact.age = 1, attackTime = 0;
        for (Light &l : light) l = {};
        for (Light &l : spells) l = {};
        foes.clear(), numbers.clear(), strikes.clear(), engaged = -1, blow = -1, fallen = false;
        strikes.reserve(12);
        if (hero.body) hero.stop();
        put();
        crowd.people.reserve(Most), crowd.minds.reserve(Most); // Nobody may move while others point at them.
        u32 count;
        const Home *h = homes(count);
        for (u32 i = 0; i < count && gear.bodies.size() > 3; i++) {
            f32 y;
            if (here != h[i].map || !ground.at(h[i].x, h[i].z, y)) continue;
            const Kind &k = kind(h[i].kind);
            if (k.body >= gear.bodies.size()) continue;
            add(h[i].kind, h[i].x, y, h[i].z, k.level, k.hp);
        }
        // Roll once per visit, away from the landing and the leve grounds. Leave combat dice alone for the roll.
        if (here == "lower-la-noscea" && gear.bodies.size() >= 14) {
            wildDice = u32(sysGetSystemTime()) | 1u;
            nextHome = 0, search = 0;
            const u32 first = roll() % (Kinds - FirstBoss);
            static const f32 places[][2] = {{530, 40}, {680, -40}, {660, 90}};
            for (u32 i = 0; i < Kinds - FirstBoss; ++i) {
                const u32 which = FirstBoss + (first + i) % (Kinds - FirstBoss);
                const Kind &k = kind(which);
                const f32 x = places[i][0], z = places[i][1];
                f32 y;
                if (ground.at(x, z, y)) add(which, x, y, z, k.level, k.hp);
            }
        }
        clerk(), join();
        // Whoever returns to Cedarwood in the middle of the leve goes on with it. Elsewhere it is over.
        if (leve.state == Leve::Running) { if (here == leve.is().map) mark(leve.is().goal - leve.done); else leve.fail(), tell(Theirs, "You have left the guildleve behind. The plate has gone dark."); }
    }
    static f32 hover(const Kind &k) { return k.body == kind(Bomb).body ? 1.f : 0.f; }
    void add(u32 which, f32 x, f32 y, f32 z, u32 level, u32 hp) {
        const Kind &k = kind(which);
        Person p(gear.bodies[k.body]);
        p.lift = hover(k);
        p.size = k.size, p.girth = .4f, p.put(ground, x, z), p.yaw = chance() * 6.28f, p.time[Body::Stand] = chance() * p.how().length(Body::Stand);
        foes.push_back({u32(crowd.people.size()), which, s32(hp), s32(hp), {x, y, z}, Calm, 2 + 6 * chance(), 0, 0, 0, 9, 0, {}, 0, -1, false, level, {}, false, false});
        crowd.people.push_back(p), crowd.minds.push_back({{}, 0, 0, 0, u32(crowd.minds.size()), 1, 0, false, 0, -2, s32(foes.size()) - 1});
    }

    // Reuse the same bodies as he travels. Crowd::along keeps a list of open cells
    // connected to his feet. Keep the search bounded, even in a narrow passage.
    u32 wildDice = 1, nextHome = 0;
    f32 search = 0;
    u32 roll() { wildDice ^= wildDice << 13, wildDice ^= wildDice >> 17, wildDice ^= wildDice << 5; return wildDice; }
    void range(f32 seconds, s32 target) {
        if (here != "lower-la-noscea" || fallen || crowd.cells.empty() || foes.empty()) return;
        search -= seconds;
        if (search > 0) return;
        search = .12f;
        for (u32 left = foes.size(); left; --left) {
            const u32 i = nextHome++ % foes.size();
            Foe &f = foes[i];
            if (f.marked || f.kind == 3 || f.state != Calm || f.hp != f.most || s32(f.who) == target ||
                s32(i) == engaged || s32(i) == ally.foe || (blow >= 0 && s32(i) == victim)) continue;
            Person &p = body(f);
            const bool boss = kind(f.kind).boss;
            const float far = boss ? 165 : 85;
            if (p.shown > .01f || hypotf(p.at[0] - hero.at[0], p.at[2] - hero.at[2]) < far) continue;
            for (int attempt = 0; attempt < 16; ++attempt) {
                float x, z, y;
                crowd.middle(ground, crowd.cells[roll() % crowd.cells.size()], x, z);
                const float d = hypotf(x - hero.at[0], z - hero.at[2]);
                if (d < (boss ? 44 : 32) || d > 64 || !crowd.alone(x, z, boss ? 19 : 14, &p)) continue;
                if (hypotf(x - ground.head.stand[0], z - ground.head.stand[2]) < (boss ? 60 : 25)) continue;
                bool clear = true;
                for (const Foe &other : foes) if (&other != &f && !other.marked) {
                    const float room = boss && kind(other.kind).boss ? 105 : boss || kind(other.kind).boss ? 19 : 14;
                    if (hypotf(x - other.home[0], z - other.home[2]) < room) { clear = false; break; }
                }
                if (!clear || !ground.at(x, z, y)) continue;
                if (ground.walls) {
                    float at[] = {x, y, z};
                    if (!ground.walls.stand(x, z, y, at[1])) continue;
                    ground.walls.gather(at);
                    if (!ground.walls.push(at, p.room(), p.body->tall * p.size + p.lift) || hypotf(x - at[0], z - at[2]) > .04f) continue;
                }
                if (!p.put(ground, x, z)) continue;
                poses.drop(p), p.trail.picture = 0, p.speed = 0, p.shown = 0;
                memcpy(f.home, p.at, sizeof f.home);
                f.how = 0, f.wait = 3, f.bites = 0;
                return;
            }
            return;
        }
    }

    // ---- The guildleve ----

    s32 levemete = -1; // Which one of the crowd she is. Near where one comes in, in Limsa and in Cedarwood.
    void clerk() {
        levemete = -1;
        if (cast.bodies.empty() || (here != "limsa" && here != "lower-la-noscea") || crowd.people.size() >= Most - 1) return;
        const f32 *s = ground.head.stand, way = s[3] * .0174533f;
        for (int i = 0; i < 16 && levemete < 0; i++) for (f32 far : {4.5f, 6.f, 3.f}) {
            const f32 a = way + (i & 1 ? -.35f : .35f) * ((i + 1) / 2 + 1), x = s[0] + sinf(a) * far, z = s[2] + cosf(a) * far;
            f32 y;
            if (!ground.at(x, z, y) || fabsf(y - s[1]) > .8f || !crowd.alone(x, z, 1.3f)) continue;
            Person p(cast.bodies[std::min(u32(cast.bodies.size()) - 1, 9u)]); // An Elezen
            p.put(ground, x, z), p.yaw = Person::wrap(atan2f(s[0] - x, s[2] - z));
            levemete = crowd.people.size();
            crowd.people.push_back(p), crowd.minds.push_back({{x, z}, 0, 0, 0, u32(levemete), 1, 0, false, 0, -2, -1, Crowd::Clerk});
            break;
        }
    }
    bool nearLeve() const { const f32 x = hero.at[0] - leve.is().x, z = hero.at[2] - leve.is().z; return here == leve.is().map && x * x + z * z < leve.is().near * leve.is().near; }
    static bool aggressive(const Foe &f) { return f.marked || kind(f.kind).sight > 0; }
    static bool notices(const Foe &f, float distanceSquared, float height, float shown) {
        const float sight = kind(f.kind).sight;
        return sight > 0 && shown >= .95f && fabsf(height) <= 3 && distanceSquared <= sight * sight;
    }
    static bool marked(const Foe &f) { return f.marked; }
    void mark(u32 count) { // Its beasts come, somewhere he can walk to.
        if (gear.bodies.size() <= kind(leve.is().kind).body) return;
        crowd.reach(ground, hero.at[0], hero.at[2], 55);
        const Leve::Plate &is = leve.is();
        const u32 level = leve.level(), hp = kind(is.kind).hp * (100 + 30 * leve.stars) / 100;
        for (f32 apart : {9.f, 5.f, 2.f}) for (int tries = 0; tries < 400 && count && !crowd.cells.empty() && crowd.people.size() < Most; tries++) {
            f32 x, z, y;
            crowd.middle(ground, crowd.cells[u32(chance() * crowd.cells.size())], x, z);
            const f32 dx = x - is.x, dz = z - is.z, hx = x - hero.at[0], hz = z - hero.at[2];
            // If he has come so far round the cliffs that nothing in the area can be reached, they come to him in the last round.
            if ((dx * dx + dz * dz > is.around * is.around && apart > 2) || hx * hx + hz * hz < 81 || !crowd.alone(x, z, apart) || !ground.at(x, z, y)) continue;
            add(is.kind, x, y, z, level, hp), foes.back().marked = true, crowd.people.back().shown = 0, count--;
        }
        if (count) printf("VIEW no room for %u of the beasts of the guildleve\n", count);
    }
    bool begin(u32 stars) {
        if (fallen || !nearLeve()) return false;
        if (gear.bodies.size() <= kind(leve.is().kind).body) {
            tell(Theirs, "This hunt needs a newer fight.chr.");
            return false;
        }
        if (!leve.begin(stars)) return false;
        clear();
        mark(leve.is().goal), lit = 0, memcpy(node, hero.at, sizeof node);
        if (drawn && !fighting()) draw(false);
        tell(Good, "You have begun \"%s\".", leve.is().title), tell(Plain, "Fell %u %s within %.0f minutes.", leve.is().goal, leve.is().beasts, leve.is().time / 60);
        return true;
    }
    f32 node[3] = {}, lit = 99; // Where he began or ended it, and for how long the light has stood there
    u32 paid = 0, paidExp = 0;  // The last reward: gil with the bonus. play.h keeps them.
    void clear() { // They all came last, so they can go again.
        while (!foes.empty() && marked(foes.back())) {
            poses.drop(crowd.people.back());
            crowd.people.pop_back(), crowd.minds.pop_back(), foes.pop_back();
        }
        const s32 n = foes.size();
        if (engaged >= n) engaged = -1;
        if (victim >= n) cues.chant(false), victim = blow = -1;
        if (ally.foe >= n) ally.foe = ally.blow = -1;
    }
    void run(f32 seconds) {
        const Leve::State before = leve.state;
        leve.live(seconds), lit += seconds;
        if (before == Leve::Running && leve.state == Leve::Lost) tell(Theirs, "Your time is up. The plate has gone dark.");
        if (leve.state == Leve::Running) return;
        bool gone = true;
        for (Foe &f : foes) if (marked(f)) { // What is left of them goes its way.
            Person &p = body(f);
            if (f.state != Dead) f.state = Back, p.ghost = true, gone = gone && p.shown < .02f;
            else gone = gone && f.dead > 6 && p.shown < .02f;
        }
        if (gone && !foes.empty() && marked(foes.back())) clear();
    }

    // ---- His companion ----

    void join() { // She takes her place beside him, behind everybody who lives here.
        const bool with = ally.with;
        const s32 hp = ally.hp;
        ally = Ally(), ally.with = with, ally.hp = hp > 0 ? hp : ally.most;
        if (cast.bodies.size() < 12 || gear.bodies.size() < 4 || !hero.body || crowd.people.size() >= Most) return;
        ally.who = crowd.people.size(), ally.weapons.load(A::Lancer);
        Person p(cast.bodies[hero.body == cast.bodies[2] ? 11 : 2]);
        p.shown = 0, p.ghost = true, memcpy(p.at, hero.at, sizeof p.at), p.yaw = hero.yaw;
        crowd.people.push_back(p), crowd.minds.push_back({{}, 0, 0, 0, u32(ally.who), 1, 0, false, 0, -2, -1, Crowd::Friend});
        learn(); // help() finds her a place.
    }
    void learn() { // Her body may be the one he had until now, and that has just forgotten how to fight.
        Person *p = friend_();
        if (!p) return;
        if (p->body == hero.body) { // One body knows one weapon, so she cannot have the same as he.
            const u32 other = hero.body == cast.bodies[2] ? 11 : 2;
            if (cast.bodies.size() <= other) return;
            poses.drop(*p), p->body = cast.bodies[other];
            p->act.which = -1, p->manner = Body::Peace, p->last.clear(), p->held.clear(), p->strands.clear(), p->once = -1;
            for (int c = 0; c < Body::Clips; c++) p->time[c] = fmodf(p->time[c], fmaxf(1, p->how().length(c)));
            ally.drawn = false, ally.inHand = 0, ally.blow = -1;
        }
        if (p->body->hand >= 0 && p->body->wields == A::Lancer) return;
        for (u32 i = 0; i < cast.bodies.size(); i++) if (cast.bodies[i] == p->body && !gear.teach(*p->body, i)) printf("VIEW his companion cannot learn to fight\n");
    }
    bool beside() { // To somewhere near him, behind his back if there is room. Only on his own floor.
        Person &p = *friend_();
        for (f32 far : {1.7f, 2.4f, 1.1f}) for (int i = 0; i < 12; i++) {
            const f32 a = hero.yaw + 2.5f + (i & 1 ? -.5f : .5f) * ((i + 1) / 2), x = hero.at[0] + sinf(a) * far, z = hero.at[2] + cosf(a) * far;
            f32 y;
            if (!ground.at(x, z, y) || fabsf(y - hero.at[1]) > 1.2f || !crowd.alone(x, z, .7f, &p)) continue;
            p.put(ground, x, z), p.yaw = hero.yaw, p.speed = 0, p.once = -1, p.shown = 0, ally.how = 0, ally.stuck = 0, poses.drop(p);
            return true;
        }
        return false;
    }
    void put(Ally &a) { a.drawn = false, a.inHand = 0, a.foe = a.blow = -1, friend_()->become(Body::Peace); }
    void help(f32 seconds) {
        Person *who = friend_();
        if (!who) return;
        Person &p = *who;
        Ally &a = ally;
        const f32 want = a.with ? 1 : 0;
        p.shown += fmaxf(-seconds / .6f, fminf(seconds / .6f, want - p.shown));
        if (!a.with) { if (!p.ghost) p.ghost = true, p.stop(), put(a); return p.step(ground, 0, 0, 0, seconds); }
        if (p.ghost && !a.fallen) { if (beside()) p.ghost = false; else { p.shown = 0; return; } }
        a.next -= seconds, a.again = fmaxf(0, a.again - seconds), a.idle += seconds;
        a.inHand = p.holding(a.drawn, a.inHand);
        const bool busy = fighting();
        if (a.fallen) {
            a.down += seconds, p.step(ground, 0, 0, 0, seconds);
            if (a.down < 10 || busy) return;
            a.fallen = false, a.hp = a.most / 3, p.ghost = false, p.act.which = -1, p.last.clear(), put(a);
            return tell(Good, "%s is back on her feet.", a.first());
        }
        if (!busy && a.idle > 3) { a.heal += a.most * .06f * seconds; if (a.heal >= 1) a.hp = std::min(a.most, a.hp + s32(a.heal)), a.heal -= floorf(a.heal); }
        // Whom he fights comes first, and then whoever is after one of them.
        if (a.blow < 0) {
            const s32 before = a.foe;
            f32 best = 1e9f;
            a.foe = -1;
            for (u32 i = 0; i < foes.size() && !fallen; i++) if (foes[i].state == Angry) {
                const f32 d = gap(body(foes[i]), p) - (s32(i) == engaged ? 30 : 0) - (s32(i) == before ? 2 : 0);
                if (d < best && d < 30) best = d, a.foe = i;
            }
        }
        const f32 hx = hero.at[0] - p.at[0], hz = hero.at[2] - p.at[2], him = sqrtf(hx * hx + hz * hz);
        f32 x = hx, z = hz;
        int how = 0;
        if (a.foe >= 0) {
            Foe &f = foes[a.foe];
            Person &b = body(f);
            a.idle = 0;
            if (!a.drawn) a.drawn = true, a.next = 1.4f + chance(), p.perform(Body::Draw), p.become(Body::Battle);
            if (a.blow >= 0) {
                if (p.busy(a.blow) && a.blow != Body::Thrust) {
                    const auto &frames = timing(p, a.blow);
                    if (!a.voiced && p.into() >= frames.voice) a.voiced = true, cues.companion(a.blow != Body::Hit1);
                    if (!a.swung && p.into() >= frames.swing) a.swung = true, cues.play(a.blow == Body::Hit1 ? Cues::Swing : Cues::Reverse);
                }
                if (!p.busy(a.blow)) a.blow = -1;
                else if (p.into() >= contact(p, a.blow)) { const int act = a.blow; a.blow = -1; if (f.state == Angry && gap(b, p) < Reach + 1.2f) hit(f, act); }
                return p.step(ground, 0, 0, 0, seconds);
            }
            x = b.at[0] - p.at[0], z = b.at[2] - p.at[2];
            const f32 between = gap(b, p);
            how = between > (a.how ? 1.2f : Reach) ? between > 3 ? 2 : 1 : 0;
            if (!how) {
                const f32 way = atan2f(x, z);
                if (fabsf(Person::wrap(way - p.yaw)) > .2f) p.turnTo(way);
                if (a.next < 0 && p.act.which < 0 && aside(p, b) < .7f) {
                    const bool strong = a.again <= 0;
                    a.blow = strong ? Body::Thrust : Body::Hit1 + int(a.turn++ % 3), a.next = 3.9f;
                    a.voiced = a.swung = false;
                    if (strong) a.again = 12, cues.play(Cues::Cast + 1); // Vorpal Thrust
                    p.perform(a.blow);
                }
            }
        } else {
            if (a.drawn && a.idle > 2.5f && p.act.which < 0) a.drawn = false, p.perform(Body::Sheathe), p.become(Body::Peace);
            how = him > (a.how ? 2 : 3) ? him > (a.how == 2 ? 3 : 5) || (hero.speed > 3 && him > 3) ? 2 : 1 : 0;
        }
        p.gazing = a.foe >= 0 || him < 5;
        const Person &at = a.foe >= 0 ? body(foes[a.foe]) : hero;
        if (p.gazing) p.gaze[0] = at.at[0], p.gaze[1] = at.at[1] + at.lift + at.body->tall * at.size * .8f, p.gaze[2] = at.at[2];
        a.how = how;
        // Round whoever is in the way
        const f32 n = 1 / fmaxf(.01f, sqrtf(x * x + z * z));
        x *= n, z *= n;
        if (how) for (const Person &o : crowd.people) {
            const f32 dx = o.at[0] - p.at[0], dz = o.at[2] - p.at[2], d = dx * dx + dz * dz;
            if (&o == &p || &o == &at || o.ghost || d > 1.7f || dx * x + dz * z < 0) continue;
            const f32 side = dx * z - dz * x > 0 ? -1 : 1, push = 1.3f * (1 - sqrtf(d) / 1.31f), sx = z * side * push, sz = -x * side * push;
            x += sx, z += sz;
        }
        const f32 from[2] = {p.at[0], p.at[2]};
        p.step(ground, x, z, how, seconds);
        f32 to[3] = {p.at[0], p.at[1], p.at[2]}, y;
        bool met = p.apart(crowd.people, to);
        met |= p.apart(hero, to);
        if (met && ground.at(to[0], to[2], y) && fabsf(y - p.at[1]) < .8f) p.at[0] = to[0], p.at[2] = to[2];
        const f32 dx = p.at[0] - from[0], dz = p.at[2] - from[1], slow = p.speed * seconds * .3f;
        a.stuck = how && dx * dx + dz * dz <= slow * slow ? a.stuck + seconds : fmaxf(0, a.stuck - 2 * seconds);
        // A cliff or a stair keeps her from him: she turns up beside him again, if nobody sees her go.
        if (a.foe < 0 && (him > 45 || ((a.stuck > 1.5f || him > 25) && p.level < 0) || (a.stuck > 5 && him > 8))) beside();
        // In a fight as well. Otherwise she stands on a ledge, and the beast that is after her runs on the spot below.
        else if (a.foe >= 0 && a.stuck > 2.5f && him > 4) beside();
    }
    void hit(Foe &f, int act) { // Her blow arrives.
        const Kind &k = kind(f.kind);
        Person &p = body(f), &from = *friend_();
        const bool strong = act == Body::Thrust;
        if (!strong && chance() < .1f) return number(p, Miss, "Miss"), burst(p, from, false, 1 << Hits::Evade), tell(Plain, "%s misses the %s.", ally.first(), k.plain);
        const s32 n = std::max(1, s32(.62f * (13 + self.level) * (strong ? 2.6f : 1) * (.88f + .24f * chance()) * (1 + .04f * (s32(self.level) - s32(f.level)))));
        f.hp = std::max(0, f.hp - n), f.flash = 0, f.hurtBy[1] += strong ? 2 * n : n; // Her thrust draws it to her.
        char text[24];
        snprintf(text, sizeof text, "%d", n), number(p, White, text, false, Shown);
        burst(p, from, false, 1 << Hits::Large | 1 << (f.hp ? Hits::Normal : Hits::Kill) | 1 << Hits::Thrust);
        tell(Plain, "%s hits the %s for %d points of damage.", ally.first(), k.plain, n), cues.play(strong ? Cues::Hit + 1 : Cues::Impact);
        if (!f.hp) return kill(f, true);
        if (f.bite < 0) cues.beast(k.body, Cues::Pain);
        if (f.bite < 0 && p.act.which < 0) p.perform(reaction(p, from)), p.act.most = .4f;
    }
    void hurtHer(Foe &f, bool strong) {
        const Kind &k = kind(f.kind);
        Person &p = *friend_();
        ally.idle = 0;
        if (!strong && chance() < .15f) return number(p, Miss, "Evade"), burst(p, body(f), true, 1 << Hits::Evade);
        const s32 n = std::max(1, s32(k.hits * (strong ? 1.9f : 1) * (.85f + .3f * chance()) * (1 + .05f * (s32(f.level) - s32(self.level))) * protection(true, gap(p, hero) < A::Near)));
        char text[24];
        snprintf(text, sizeof text, "%d", n);
        cues.companion(2);
        if (f.move.name) tell(Theirs, "%s hits %s for %d points of damage.", f.move.name, ally.first(), n);
        ally.hp = std::max(0, ally.hp - n), number(p, Red, text, false, Shown);
        burst(p, body(f), true, 1 << Hits::Large | 1 << (ally.hp ? Hits::Normal : Hits::Kill) | 1 << Hits::Blunt);
        if (p.act.which < 0) p.perform(reaction(p, body(f))), p.act.most = .45f;
        if (ally.hp) return;
        ally.fallen = true, ally.down = 0, ally.foe = ally.blow = -1, p.perform(Body::Fall, true), p.ghost = true;
        tell(Theirs, "%s falls to the %s.", ally.first(), k.plain);
    }
    void put() { cues.chant(false), blow = -1, recipient = Automatic, drawn = false, inHand = 0, hero.become(Body::Peace); } // The weapon is where he carries it again, at once.
    // The weapon in his main hand makes him what he is. False if fight.chr has nothing for it, and then he stays what he was.
    // Every class has its own level and experience. play.h keeps them.
    bool become(u32 what, u32 level, u32 exp) {
        if (what >= A::Works || what >= gear.sets.size() || !hero.body) return false;
        put(), hero.stop(), engaged = blow = -1;
        weapons.drop();
        if (!gear.teach(*hero.body, u32(std::find(cast.bodies.begin(), cast.bodies.end(), hero.body) - cast.bodies.begin()), what)) return false;
        hero.last.clear(), hero.held.clear();
        for (int c = 0; c < Body::Clips; c++) hero.time[c] = fmodf(hero.time[c], fmaxf(1, hero.how().length(c)));
        weapons.load(what);
        cues.chant(false);
        cleric = parsimony = necrogenesis = false;
        work = what, self.work = A::work(what).name;
        for (unsigned i = 0; i < FirstItem; ++i) again[i] = 0;
        for (Light &l : light) l = {};
        for (Light &l : spells) l = {};
        missed = blocked = linked = blood = rampart = protect = boon = 0, link = -1;
        const f32 share = f32(self.hp) / self.mostHp;
        grow(level, exp), self.hp = std::max(1, s32(self.mostHp * share)), self.tp = 0;
        learn(); // His companion may have the same body.
        return true;
    }
    void draw(bool on) {
        if (!can() || on == drawn || fallen) return;
        recipient = Automatic, drawn = on, idle = touched = attackTime = 0, rest = on ? .6f : 0;
        hero.perform(on ? Body::Draw : Body::Sheathe), hero.become(on ? Body::Battle : Body::Peace);
        cues.chant(false), blow = -1; // Drawing can interrupt a spell too.
        if (!on) stamina.stop(), engaged = -1;
    }
    void engage(s32 i) {
        if (!can() || fallen || i < 0 || foes[i].state == Dead) return;
        if (!drawn) draw(true), swing = 1.1f;
        else if (engaged != i) swing = fmaxf(swing, .4f);
        engaged = i; // He walks up to it himself.
    }

    // ---- What he does ----

    // Whether L1 is the guard now, see Shoulder in travel.h. Otherwise it lets him run on.
    bool guards() const { return stamina.enabled && drawn && !fallen; }
    bool canGuard() const {
        // He may break off the recovery of a blow for it, but not the blow.
        return guards() && recipient == Automatic && blow < 0 && !stamina.up && stamina.shield.holds() && !(hero.busy(Body::Draw) && rest > 0);
    }
    f32 asked = 0; // A guard asked for in the middle of a blow comes right after it.
    bool askGuard() {
        if (brace()) return true;
        if (!guards() || recipient != Automatic || !stamina.shield.holds() || stamina.up) return false;
        asked = .4f;
        return true;
    }
    int guarding() const { return !shieldOn && hero.body->acts[Body::Parry] ? Body::Parry : Body::Guard; }
    bool brace() {
        if (!canGuard() || !stamina.brace()) return false;
        if (boon > 0 && shieldOn) stamina.guard = stamina.stays = A::BoonWindow;
        hero.raise(guarding());
        rest = stamina.stays, touched = asked = 0;
        vibration.brace();
        return true;
    }
    bool manualAttack(s32 selected, int held = 0) {
        if (!stamina.enabled || !can() || !drawn || fallen) return false;
        if (selected < 0 || selected >= s32(foes.size()) || foes[selected].state == Dead) return false;
        if (gap(foes[selected]) > Reach) { tell(Plain, "The target is too far away."); return false; }
        const int cost = Stamina::price(held);
        if (!free(false, cost)) return false;
        force = stamina.spend(false, cost), charge = held;
        engaged = selected, idle = 0;
        face(foes[selected]);
        swingAt(Body::Hit1 + turn++ % 3, Skills);
        attackTime = lands() / 30 + recovery(Skills);
        swing = SwingInterval;
        return true;
    }

    s32 mpCost(const Skill &s) const {
        if (!s.mp || (s.rules & A::Alone)) return s.mp;
        const s32 cost = s.mp - (trait(A::Thaumaturge, 1) ? 5 : 0);
        return parsimony ? (cost + 1) / 2 : cost;
    }
    u32 tpCost(u32 i) const {
        const Skill &s = skill(i);
        return stamina.enabled && follows(i, s.after) ? s.tp / 2 : s.tp;
    }
    // Why a skill cannot be used now, or nothing
    const char *wrong(u32 i, s32 selected) {
        const Skill &s = skill(i);
        const Foe *f = selected >= 0 && selected < s32(foes.size()) ? &foes[selected] : nullptr;
        if (i > Skills && !ActionBar::compatible(work, i - Skills)) return "That action cannot be set on this class.";
        if (i < Skills && s.level > self.level) return "You have not learned that yet.";
        if (!shieldOn && (s.rules & (A::Boon | A::AfterBlock))) return "Equip a shield first.";
        if (waitFor(i) > 0) return "That is not ready yet.";
        if (s.rules & A::Medicine) {
            if (const char *why = medicineProblem(i - FirstItem)) return why;
            return free(false, 0) && rest <= 0 ? nullptr : "";
        }
        if (self.mp < mpCost(s)) return "You have not enough MP.";
        if (self.tp < tpCost(i)) return "You have not enough TP.";
        if ((s.rules & A::Heal) && recipient == Companion && !canCureAlly()) return "Your companion is unavailable or too far away.";
        const bool alone = s.rules & A::Alone;
        if (s.rules & A::AfterMiss && missed <= 0) return "Only right after a miss.";
        if (s.rules & A::AfterBlock && blocked <= 0) return "Only right after a block.";
        if (!alone && (!f || f->state == Dead)) return "You have no target.";
        if (!alone && gap(*f) > (s.mp ? A::SpellRange : Reach + .6f)) return "The target is too far away.";
        if (s.rules & A::Blood && blood > 0) return "Your blood is up already.";
        return free(Stamina::shielded(s), Stamina::cost(s)) ? nullptr : "";
    }
    const char *wrong(u32 i) { return wrong(i, engaged); }
    // Whether something of his own is missing for it, whatever the target and the gauges say.
    bool lacks(u32 i) {
        const Skill &s = skill(i);
        if (s.rules & A::Medicine) return medicineProblem(i - FirstItem) != nullptr;
        return self.mp < mpCost(s) || self.tp < tpCost(i) || (!shieldOn && Stamina::shielded(s)) || (s.rules & A::AfterMiss && missed <= 0) || (s.rules & A::AfterBlock && blocked <= 0);
    }
    bool use(u32 i) { return use(i, engaged); }
    bool use(u32 i, s32 selected) {
        if (fallen || (!drawn && (!can() || !(skill(i).rules & A::Alone)))) return false;
        if (const char *w = wrong(i, selected)) {
            if (skill(i).rules & A::Medicine) {
                char message[24];
                if (again[i] > 0) snprintf(message, sizeof message, "Recast %ds", int(ceilf(again[i])));
                else snprintf(message, sizeof message, "%s", *w ? w : "Hands busy");
                number(hero, Miss, message, false);
                tell(Plain, "%s  %s", skill(i).name, message);
            } else if (*w) tell(Plain, "%s", w);
            return false;
        }
        const Skill &s = skill(i);
        if (s.rules & A::Medicine) { drink(i - FirstItem); return true; }
        force = stamina.use(s), charge = 0;
        // ui.ui has the lights of the lancer's skills only, and sound.h goes by them.
        const unsigned source = i > Skills ? ActionBar::owner(i - Skills) : work;
        const unsigned number = i > Skills ? ActionBar::index(i - Skills) : i;
        if (source == A::Lancer) light[number] = {0, false, {}};
        self.tp -= tpCost(i), again[i] = stamina.enabled && Stamina::weapon(s) ? 0 : stamina.recast(s), idle = 0;
        if (s.mp) {
            if (s.rules & A::Heal) curingAlly = cureAlly(), recipient = Automatic;
            if (!(s.rules & A::Alone)) face(foes[selected]);
            // The sword and spear have spell motions of their own. Keep the timer for older packs without them.
            if (i > Skills) {
                swingAt(s.act == Body::Slash ? Body::ShortCast : Body::LongCast, i);
                castLeft = s.lands / 30;
            } else swingAt(s.act, i);
            victim = s.rules & A::Alone ? -1 : selected;
            cues.chant(false);
            tell(Plain, "You begin casting %s.", s.name);
            return true;
        }
        if (s.rules & A::Alone) {
            rest = .7f;
            if (s.rules & A::Cleric) {
                cleric = !cleric;
                shine(i, hero);
                cues.play(Cues::Spell + i), hero.perform(s.act);
                tell(Good, cleric ? "You enter Cleric Stance." : "You leave Cleric Stance.");
                return true;
            }
            if (source == A::Thaumaturge) {
                if (s.rules & A::Parsimony) parsimony = true;
                if (s.rules & A::Necrogenesis) necrogenesis = true;
                shine(Skills + number, hero);
                cues.play(Cues::Thunder + number);
            }
            if (s.rules & A::Blood) self.hp = std::max(1, self.hp - self.mostHp / 10), blood = 30;
            if (s.rules & A::Rampart) rampart = fmaxf(rampart, A::RampartLasts);
            if (s.rules & A::Boon) boon = A::BoonLasts;
            if (source == A::Gladiator) cues.play(Cues::SwordCast + number);
            vibration.pulse(.05f, 90, .12f);
            hero.perform(s.act), tell(Good, "You use %s.", s.name);
            return true;
        }
        swing = fmaxf(swing, 2.2f);
        face(foes[selected]), swingAt(s.act, i), victim = selected, tell(Plain, "You use %s.", s.name);
        return true;
    }
    static void face(const Foe &f) { const Person &p = crowd.people[f.who]; hero.turnTo(atan2f(p.at[0] - hero.at[0], p.at[2] - hero.at[2])); }
    static f32 aside(const Person &a, const Person &b) { return fabsf(Person::wrap(atan2f(b.at[0] - a.at[0], b.at[2] - a.at[2]) - a.yaw)); } // How far b is from where a looks

    void number(const Person &p, Look look, const char *text, bool large = false, f32 wait = 0) {
        Number n = {{p.at[0] + (chance() - .5f) * .3f, p.at[1] + p.lift + p.body->tall * p.size * .62f, p.at[2] + (chance() - .5f) * .3f}, {}, look, -wait, large};
        snprintf(n.text, sizeof n.text, "%s", text), numbers.push_back(n);
        if (numbers.size() > 24) numbers.erase(numbers.begin());
    }
    static int reaction(const Person &p, const Person &from) {
        const HitSide side = hitSide(atan2f(from.at[0] - p.at[0], from.at[2] - p.at[2]) - p.yaw);
        const int clip = side == HitSide::Left ? Body::HurtLeft : side == HitSide::Right ? Body::HurtRight : side == HitSide::Back ? Body::HurtBack : Body::Hurt;
        return p.body->acts[clip] ? clip : Body::Hurt;
    }
    // Every skill asks for the damage some frames after it has called its target.
    f32 late(u32 action) const { return action != Skills ? skill(action).late : 0; }
    static constexpr f32 Shown = .1f; // The number comes that long after the light, as at 348.13 and 348.23 s of the recording.
    // Where a blow lands, and which light it makes there. The game's server said how strong, what kind and with what result.
    void burst(const Person &p, const Person &from, bool red, u32 sets, u32 action = Skills) {
        const f32 x = from.at[0] - p.at[0], z = from.at[2] - p.at[2], n = 1 / fmaxf(.01f, sqrtf(x * x + z * z)), facing = cosf(atan2f(x, z) - p.yaw), side = p.body->wide * .54f, ahead = p.girth > 0 ? p.body->tall * .66f : side * .6f; // A dodo is longer than it is wide.
        // Aim for the breast, not the end of the beak. At close range the beak reaches behind his hands.
        const f32 out = fminf(sqrtf(side * side * (1 - facing * facing) + ahead * ahead * facing * facing), red ? side : .28f) * p.size;
        const f32 height = p.at[1] + p.lift + p.body->tall * p.size * (red ? .52f : .64f);
        if (!red && &from == &hero) impact = {{p.at[0] + x * n * out, height, p.at[2] + z * n * out}, 0, action};
        const u32 source = action > Skills ? ActionBar::owner(action - Skills) : work;
        const u32 index = action > Skills ? ActionBar::index(action - Skills) : action;
        if (index < Skills && source >= A::Conjurer) {
            // The target schedule supplies its own flash and sound. Skip the physical hit layers.
            shine((source - A::Conjurer) * Skills + index, p);
            // Fire calls its target one frame after release. Its picture already includes that delay.
            if (source != A::Thaumaturge || index != 4) cues.play((source == A::Thaumaturge ? Cues::Thunder : Cues::Spell) + index);
            return;
        }
        // What hits him and his companion stays as it is.
        const f32 round = red ? 0 : p.body->round * p.size, grown = red ? 1 : SpellFit::blow(SpellFit::grow(p.body->tall * p.size, p.body->wide * p.size));
        if (index < Skills && source == A::Lancer) {
            Light &l = light[index];
            l.landed = true, l.frame = hero.into(), l.round = round, l.grown = grown;
            memcpy(l.at, impact.at, sizeof l.at);
        }
        if (strikes.size() == 12) strikes.erase(strikes.begin());
        strikes.push_back({{p.at[0] + x * n * out, height, p.at[2] + z * n * out}, atan2f(x, z), -late(action), sets, dice ^ u32(strikes.size()), round, grown});
    }
    void alert(Foe &f) {
        f.next = stamina.enabled ? .45f + .4f * chance() : 1.6f + chance();
        f.interrupted = false;
    }
    void strike() { // His blow arrives.
        const u32 with = blow;
        blow = -1, rest = recovery(with);
        // A cancelled cast spends no MP. Cure and Protect have no victim.
        const bool spell = with != Skills && skill(with).mp;
        if (spell) {
            cues.chant(false);
            const Skill &cast = skill(with);
            if ((cast.rules & A::Heal) && curingAlly && !canCureAlly())
                return tell(Plain, "Cure could not reach %s.", Ally::first());
            self.mp -= mpCost(cast);
            if (!(cast.rules & A::Alone)) parsimony = false;
            const unsigned number = with > Skills ? ActionBar::index(with - Skills) : with;
            if (cast.rules & A::Alone) cues.play(Cues::Spell + number);
            if (cast.rules & A::Heal) {
                s32 &hp = curingAlly ? ally.hp : self.hp;
                const s32 before = hp;
                hp = A::cure(hp, curingAlly ? ally.most : self.mostHp, self.level + (trait(A::Conjurer, 0) ? 1 : 0), cleric);
                shine(number, curingAlly ? *friend_() : hero);
                return tell(Good, "Cure restores %d HP to %s.", hp - before, curingAlly ? Ally::first() : "you");
            }
            if (cast.rules & A::Protect) {
                shine(number, hero);
                protect = 300;
                return tell(Good, "Protect surrounds you.");
            }
        }
        if (victim < 0 || victim >= s32(foes.size())) return;
        Foe &f = foes[victim];
        const Kind &k = kind(f.kind);
        Person &p = body(f);
        if (f.state == Dead || gap(f) > (spell ? A::SpellRange : Reach + 1.4f)) return;
        const f32 side = aside(p, hero);
        const bool front = side < .8f, behind = side > 2.3f, plain = with == Skills;
        if (f.state != Angry) p.perform(Body::Draw), alert(f);
        f.state = Angry, f.how = 0, idle = 0;
        const Skill *const s = plain ? nullptr : &skill(with);
        const bool sure = s && (s->rules & A::Sure || (s->rules & A::SureInFront && front));
        if (!sure && chance() < .09f) {
            missed = A::Chance, number(p, Miss, "Miss"), burst(p, hero, false, 1 << Hits::Evade);
            return tell(Plain, plain ? "Your attack misses the %s." : "Your skill misses the %s.", k.plain);
        }
        const bool critical = chance() < (s && s->rules & A::Behind && behind ? .5f : .07f);
        f32 much = (13 + self.level) * (.88f + .24f * chance()) * (1 + .04f * (s32(self.level) - s32(f.level)));
        much *= Stamina::power(force);
        if (!spell && trait(A::Lancer, 0)) much *= 1.08f;
        if (s) much *= 2.9f * s->power / 100 * (follows(with, s->after) ? 1.4f : 1) * (blood > 0 ? 1.5f : 1), blood = 0;
        else {
            if (stamina.enabled) much *= Stamina::strength(charge);
            u32 earned = stamina.enabled ? Stamina::tp(charge) : 333;
            if (trait(A::Lancer, 1)) earned = (earned * 105 + 50) / 100;
            self.tp = std::min(self.mostTp, self.tp + (force == 2 ? earned * 115 / 100 : earned));
        }
        if (spell && trait(A::Thaumaturge, 0)) much *= 1.08f;
        if (spell && cleric) much *= 1.25f;
        if (critical) much *= 1.5f, stamina.spur();
        // A free hit can build TP for the finisher, but cannot extend the combo window.
        if (!plain || !stamina.enabled) link = plain ? -1 : s32(with), linked = A::Chance;
        const s32 n = std::max(1, s32(much));
        if (spell && necrogenesis) {
            const s32 recovered = std::min(self.mostHp - self.hp, std::min(f.hp, n) / 2);
            self.hp += recovered, necrogenesis = false;
            tell(Good, "Necrogenesis restores %d HP.", recovered);
        }
        f.hp = std::max(0, f.hp - n), f.flash = spell ? -late(with) / 30 : 0, f.hurtBy[0] += n;
        char text[24];
        snprintf(text, sizeof text, critical ? "%d!" : "%d", n);
        number(p, plain && !critical ? White : Strong, text, !plain || critical, Shown + late(with) / 30);
        burst(p, hero, false, 1 << (critical ? Hits::Critical : Hits::Large) | 1 << (f.hp ? Hits::Normal : Hits::Kill) | (1 << (work >= A::Conjurer ? Hits::Blunt : A::work(work).blade ? Hits::Cut : Hits::Thrust)), with);
        tell(Mine, "%s%s hits the %s%s for %d points of damage.", critical ? "Critical! " : "", plain ? "Your attack" : s->name, k.plain, front ? "" : behind ? " from behind" : " from the side", n);
        vibration.hit(!plain || charge > 0, critical);
        // A skill brings its own.
        if (with > Skills) {
            if (ActionBar::owner(with - Skills) == A::Gladiator) cues.play(Cues::SwordHit + ActionBar::index(with - Skills));
        } else if (work == A::Gladiator) cues.play(plain ? int(Cues::SwordImpact) : Cues::SwordHit + with);
        else if (plain) cues.play(work == A::Thaumaturge ? Cues::ScepterImpact : work == A::Conjurer ? Cues::CaneImpact : Cues::Impact);
        if (!f.hp) return kill(f);
        if (!spell && f.bite < 0) cues.beast(k.body, Cues::Pain);
        const bool daze = s && (s->rules & A::Daze) && chance() < .75f;
        if (daze) f.dazed = 4, tell(Good, "The %s is dazed.", k.plain);
        if (stamina.enabled && f.bite >= 0) {
            // The hit still flashes. Replacing the motion here used to erase the bite as well.
            if (!daze && (charge != 2 || f.hit || f.interrupted)) return;
            if (!f.hit) {
                f.interrupted = true;
                if (!daze) tell(Good, "You interrupt the %s.", k.plain);
            }
        }
        if (spell && late(with) > 0) f.bite = -1, f.flinch = late(with) / 30;
        else if (!plain || critical || charge == 2) f.bite = -1, p.perform(reaction(p, hero));
        else if (p.act.which < 0 || p.busy(Body::Draw)) p.perform(reaction(p, hero)), p.act.most = .5f;
    }
    void earn(u32 n) {
        self.exp += n, fresh = true;
        while (self.exp >= self.next && self.level < MaxLevel) {
            const u32 left = self.exp - self.next;
            grow(self.level + 1, left), self.hp = self.mostHp, grown = 0;
            tell(Grown, "You are now a %s of level %u!", A::work(work).plain, self.level);
            for (unsigned i = 0; i < 2; ++i)
                if (self.level == A::trait(work, i).level) tell(Grown, "You acquire %s.", A::trait(work, i).name);
        }
    }
    void kill(Foe &f, bool hers = false) {
        const Kind &k = kind(f.kind);
        f.state = Dead, f.dead = 0, f.bite = -1, f.how = 0;
        body(f).perform(Body::Fall, true), body(f).ghost = true;
        if (engaged >= 0 && &foes[engaged] == &f) engaged = -1;
        if (!hers) stamina.refill();
        if (hers) tell(Plain, "%s defeats the %s.", ally.first(), k.plain);
        else tell(Plain, "You defeat the %s.", k.plain);
        const u32 n = u32(k.exp * fmaxf(.2f, 1 + .12f * (s32(f.level) - s32(self.level))) * (.95f + .1f * chance()));
        char text[24];
        snprintf(text, sizeof text, "%u EXP", n), number(hero, Exp, text), tell(Plain, "You gain %u experience points.", n);
        earn(n);
        if (marked(f) && leve.state == Leve::Running) {
            const bool all = leve.felled();
            tell(Good, "%s: %u of %u.", k.name, leve.done, leve.is().goal);
            if (all) {
                paid = leve.gil() + leve.bonus(), paidExp = leve.exp(), lit = 0, memcpy(node, hero.at, sizeof node);
                tell(Good, "You have completed \"%s\"!", leve.is().title), tell(Plain, "You receive %u gil and %u experience points.", paid, paidExp), earn(paidExp);
                if (grown && !hero.busy(Body::Cheer)) hero.perform(Body::Cheer);
            }
        }
        if (!grown && !fighting()) hero.perform(Body::Cheer);
    }
    static BeastBlow blowOf(const Foe &f) { return BeastBlow::of(kind(f.kind).body, f.bite != Body::Hit1); }
    static f32 biteFrame(const Foe &f) {
        // The dodo's headbutt and leap have no name and keep their own frame.
        return f.move.name ? f.move.contact : f.bite == Body::Hit1 || f.bite == Body::Hit2 ? blowOf(f).contact : 27;
    }
    f32 incoming(const Foe &f, const Person &p) const {
        if (!stamina.enabled || fallen || f.state != Angry || f.bite < 0 || f.hit || !p.busy(f.bite)) return 0;
        if (f.other && f.move.kind != BeastMove::Tail) return 0;
        return fmaxf(0, (biteFrame(f) - p.into()) / 30);
    }
    static bool facingBlow(const Person &p) { return aside(hero, p) < 1.2f; }
    // The earliest hit wins. Only a full cue means a guard now will catch it.
    float guardCue() const {
        // In the middle of his own blow there is still the blue, so that he sees it coming.
        if (!guards() || recipient != Automatic || stamina.up || !stamina.shield.holds()) return 0;
        const float full = canGuard() ? 1 : .9f;
        constexpr float lead = .30f;
        const float window = boon > 0 && shieldOn ? A::BoonWindow : Stamina::GuardWindow;
        float soonest = window + lead;
        for (const Foe &f : foes) {
            const Person &p = body(f);
            const float left = incoming(f, p);
            if (left <= 0 || left >= soonest || !facingBlow(p) || !f.move.lands(gap(f), aside(p, hero))) continue;
            if (left <= window) return full;
            soonest = left;
        }
        return fminf(full, (window + lead - soonest) / lead);
    }
    void hurt(Foe &f, float untilHit = 0) { // Its bite arrives.
        const Kind &k = kind(f.kind);
        const bool strong = f.bite == Body::Slash || f.bite == Body::Thrust;
        if (fallen) return;
        const bool circle = f.move.kind == BeastMove::Tail;
        if (circle && helped() && gap(*friend_(), body(f)) <= f.move.reach) hurtHer(f, true);
        const Person &target = circle ? hero : prey(f);
        if (!f.move.lands(gap(target, body(f)), aside(body(f), target))) {
            if (f.move.name && !circle) tell(Plain, "The %s's %s misses.", k.plain, f.move.name);
            return;
        }
        if (&target != &hero) return hurtHer(f, strong);
        since = 0, idle = 0;
        const bool front = facingBlow(body(f));
        const bool timed = stamina.catchBlow(front, untilHit);
        if (!timed && !strong && chance() < .12f) return number(hero, Miss, "Evade"), burst(hero, body(f), true, 1 << Hits::Evade), tell(Plain, "You evade the %s's attack.", k.plain);
        const bool held = !timed && stamina.holdBlow(front, untilHit);
        // Only the auto-attack mode lacks a guard button and needs a passive shield roll.
        const bool shield = shieldOn && A::work(work).shield && inHand & 2 && front && blow < 0 && !hero.busy(Body::Boon) && !hero.busy(Body::Able);
        const bool block = shield && hero.body->acts[Body::Guard] && (timed || held || (!stamina.enabled && chance() < (boon > 0 ? A::OftenBoon : A::Often)));
        stamina.cancel();
        const bool caught = timed || held || block;
        int advantage = 0;
        if ((timed || held) && work < gear.sets.size()) {
            const Equipment &set = gear.sets[work];
            if (const auto *item = GearStats::find(block ? set.other : set.name))
                advantage = item->level - int(f.level);
        }
        if (timed) tell(Good, "You turn the blow aside.");
        else if (held) tell(Good, stamina.up ? "You hold against the blow." : "The blow breaks through your guard.");
        if (caught) vibration.guard(), cues.play(Cues::Guard);
        else vibration.hurt(strong), cues.character(2);
        const s32 n = std::max(1, s32(k.hits * (strong ? 1.9f : 1) * (.85f + .3f * chance()) * (1 + .05f * (s32(f.level) - s32(self.level))) * 157 / (100 + defense()) * A::through(timed, held, block, advantage) * protection(false)));
        char text[24];
        snprintf(text, sizeof text, "%d", n);
        self.hp = std::max(0, self.hp - n), self.tp = std::min(self.mostTp, self.tp + 26);
        number(hero, Red, text, strong, Shown);
        const u32 damage = 1 << Hits::Large | 1 << (self.hp ? Hits::Normal : Hits::Kill) | 1 << Hits::Blunt;
        burst(hero, body(f), true, caught && self.hp ? GuardFlash : damage);
        const char *attack = f.move.name ? f.move.name : strong ? f.bite == Body::Slash ? "headbutt" : "leap" : "attack";
        if (block) blocked = A::Chance, tell(Good, "Your shield catches the %s's %s. %d points of damage come through.", k.plain, attack, n);
        else tell(Theirs, "The %s's %s hits you for %d points of damage.", k.plain, attack, n);
        if (caught) {
            if (!timed && !held) hero.perform(Body::Guard);
            hero.recoil(); // With the blow, however far the guard has come up
        }
        else if (hero.act.which < 0 || hero.act.falls) {
            hero.perform(reaction(hero, body(f))), hero.act.most = strong ? .9f : .45f;
        }
        if (self.hp) return;
        cues.chant(false), stamina.stop(), fallen = true, down = 0, blow = -1, engaged = -1, self.tp = 0;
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
        // It goes for whoever has hurt it more, but does not change its mind for a little.
        f.other = f.state == Angry && helped() && (f.bite >= 0 ? f.other : f.hurtBy[1] > f.hurtBy[0] * (f.other ? .85f : 1.2f) + 15);
        const Person &him = prey(f);
        const f32 x = him.at[0] - p.at[0], z = him.at[2] - p.at[2], hx = f.home[0] - p.at[0], hz = f.home[2] - p.at[2], home = sqrtf(hx * hx + hz * hz);
        if (f.flinch > 0) {
            f.flinch -= seconds;
            if (f.state != Angry || f.bite >= 0) f.flinch = 0;
            else if (f.flinch <= .000001f) f.flinch = 0, p.perform(reaction(p, hero));
        }
        f.flash += seconds, f.dazed = fmaxf(0, f.dazed - seconds);
        const bool far = here == "lower-la-noscea" && !f.marked && f.kind != 3 && f.state == Calm && f.hp == f.most &&
                         x*x + z*z > 78*78;
        const f32 want = far || (f.state == Dead && f.dead > 6) || (marked(f) && leve.state != Leve::Running && f.state != Dead) ? 0 : 1;
        p.shown += fmaxf(-seconds / 1.4f, fminf(seconds / 1.4f, want - p.shown));
        p.become(f.state == Angry ? Body::Battle : Body::Peace);
        p.gazing = f.state == Angry || (f.state == Calm && !f.how && x * x + z * z < 36);
        if (p.gazing) p.gaze[0] = him.at[0], p.gaze[1] = him.at[1] + him.body->tall * .8f, p.gaze[2] = him.at[2];
        switch (f.state) {
        case Calm:
            if (!walking || people.away || fallen ||
                !(marked(f) ? leve.notices(x*x + z*z, him.at[1] - p.at[1], p.shown) :
                              notices(f, x*x + z*z, him.at[1] - p.at[1], p.shown))) return roam(f, seconds);
            if (ground.walls) {
                const f32 eye[] = {p.at[0], p.at[1] + p.lift + .7f * p.body->tall * p.size, p.at[2]};
                const f32 y = him.at[1] + .7f * him.body->tall * him.size - eye[1];
                const f32 distance = sqrtf(x*x + y*y + z*z);
                if (distance > .01f) {
                    const f32 way[] = {x / distance, y / distance, z / distance};
                    if (ground.walls.see(eye, way, distance) < distance) return roam(f, seconds);
                }
            }
            f.state = Angry, f.how = 0, alert(f), idle = 0;
            p.become(Body::Battle), p.perform(Body::Draw);
            tell(Theirs, "The %s spots you!", k.plain);
            return;
        case Back:
            f.hp = std::min(f.most, f.hp + std::max(1, s32(f.most * seconds * .3f)));
            f.hurtBy[0] = f.hurtBy[1] = 0;
            if (home < 1.5f) f.state = Calm, f.hp = f.most, f.how = 0, f.wait = 4;
            return go(f, hx, hz, 2, seconds);
        case Dead:
            if (f.dead < 10.f / 30 && f.dead + seconds >= 10.f / 30) cues.beast(k.body, Cues::Fall);
            f.dead += seconds, p.step(ground, 0, 0, 0, seconds);
            if (p.lift > 0) p.lift = fmaxf(0, hover(k) - 4.9f * f.dead * f.dead);
            if (marked(f) || f.dead < (k.boss && k.sight ? 180 : 45) || x * x + z * z < 36 || (k.sight && hypotf(him.at[0] - f.home[0], him.at[2] - f.home[2]) <= k.sight + 3)) return; // Those of a guildleve do not come back.
            p.lift = hover(k);
            p.act.which = -1, p.last.clear(), p.ghost = false, p.shown = 0, p.manner = Body::Peace, p.put(ground, f.home[0], f.home[2]), poses.drop(p);
            f.state = Calm, f.hp = f.most, f.how = 0, f.wait = 3, f.dazed = 0, f.hurtBy[0] = f.hurtBy[1] = 0;
            return;
        default: break;
        }
        if (home > 45 || fallen || people.away || !walking) { f.state = Back, f.bite = -1; if (engaged == s32(&f - foes.data())) engaged = -1; tell(Plain, "The %s loses interest in you.", k.plain); return; }
        // In manual combat count from the start of the motion. A long special still leaves a recovery.
        if (stamina.enabled) f.next -= seconds;
        if (f.bite >= 0) { // In the middle of a bite
            const float before = p.into();
            p.step(ground, 0, 0, 0, seconds);
            const bool first = f.bite == Body::Hit1;
            const bool plain = !f.move.name && (first || f.bite == Body::Hit2);
            // A sound in frame 0 still has to be passed once.
            const float call = f.move.name ? 4 : plain ? fmaxf(.01f, blowOf(f).call) : 15;
            const float strikeFrame = f.move.name ? f.move.contact - 5 : plain ? blowOf(f).strike : 18;
            if (p.busy(f.bite)) {
                if (before < call && p.into() >= call) cues.beast(k.body, first ? Cues::Cry : Cues::Call);
                if (before < strikeFrame && p.into() >= strikeFrame) cues.beast(k.body, first ? Cues::Bite : Cues::Peck);
            }
            const f32 frame = biteFrame(f);
            if (!f.hit && p.busy(f.bite) && p.into() >= frame) {
                f.hit = true, f.interrupted = false;
                hurt(f, fmaxf(0, frame - before) / 30);
            }
            if (!p.busy(f.bite)) {
                f.bite = -1;
                if (stamina.enabled) f.next = fmaxf(f.next, .45f);
            }
            return;
        }
        if (!stamina.enabled && f.dazed <= 0) f.next -= seconds;
        const f32 between = gap(him, p);
        if (f.dazed > 0) return p.step(ground, 0, 0, 0, seconds);
        f.how = between > (f.how ? Person::buffer + .2f : 1.25f) ? between > 2.5f ? 2 : 1 : 0;
        if (!f.how) {
            const f32 way = atan2f(x, z);
            if (fabsf(Person::wrap(way - p.yaw)) > .25f) p.turnTo(way);
            if (f.next < 0 && aside(p, him) < .6f && !p.busy(Body::Draw)) {
                f.hit = false, f.bites++;
                f.bite = k.body < 3 && f.bites % 4 == 0 ? f.bites % 8 ? Body::Slash : Body::Thrust : f.bites % 3 == 0 ? Body::Hit2 : Body::Hit1;
                f.move = BeastMove::choose(k.body, f.bites, f.who);
                if (f.move.name) {
                    const int act = f.move.kind == BeastMove::Flip ? Body::Thrust : Body::Slash;
                    // Old fight packs have only the two ordinary attacks.
                    if (p.body->acts[act]) {
                        f.bite = act;
                        tell(Theirs, "The %s readies %s.", k.plain, f.move.name);
                    } else f.move = BeastMove::choose(k.body, 0);
                }
                const bool special = f.bite == Body::Slash || f.bite == Body::Thrust;
                f.next = stamina.enabled ? (special ? 3.6f : 2.45f + .4f * chance()) : 4.2f;
                p.perform(f.bite);
            }
        }
        go(f, x, z, f.how, seconds);
    }
    void live(f32 seconds) {
        // Six 30 Hz steps can leave a few nanoseconds and delay the next input by a frame.
        rest = rest <= seconds + .000001f ? 0 : rest - seconds;
        touched += seconds;
        if (!guards()) asked = 0;
        if (asked > 0 && (canGuard() ? !brace() : !stamina.holding)) asked -= seconds;
        impact.age += seconds;
        const Light &fire = spells[Skills + 4];
        if (fire.landed && fire.frame < 1 && fire.frame + 30 * seconds >= 1) cues.play(Cues::Thunder + 4);
        for (Light &l : spells) if (l.frame < 300) l.frame += 30 * seconds;
        for (Light &l : light) if (l.frame < 300) l.frame += 30 * seconds;
        for (f32 &a : again) a = fmaxf(0, a - seconds);
        protect = fmaxf(0, protect - seconds);
        missed = fmaxf(0, missed - seconds), blocked = fmaxf(0, blocked - seconds), linked = fmaxf(0, linked - seconds), blood = fmaxf(0, blood - seconds), rampart = fmaxf(0, rampart - seconds), boon = fmaxf(0, boon - seconds), since += seconds, grown += seconds, idle += seconds, down += fallen ? seconds : 0;
        for (Number &n : numbers) n.age += seconds;
        numbers.erase(std::remove_if(numbers.begin(), numbers.end(), [](const Number &n) { return n.age > 1.3f; }), numbers.end());
        for (Hits::Strike &h : strikes) h.frame += 30 * seconds;
        strikes.erase(std::remove_if(strikes.begin(), strikes.end(), [](const Hits::Strike &h) { return h.frame > Hits::Last; }), strikes.end());
        // Test contact within this step before ageing the guard window.
        if (hero.body) for (Foe &f : foes) live(f, seconds);
        const bool behind = stamina.up;
        stamina.advance(seconds);
        if (behind && !stamina.up && stamina.holding) tell(Plain, "Your arms give out and your guard drops."), vibration.pulse(.05f, 90, .1f);
        if (stamina.up) hero.hold(guarding()), rest = fmaxf(rest, .04f), touched = idle = 0;
        else if (hero.act.which >= 0 && (hero.act.waits || hero.act.more)) hero.lower();
        if (blow != Skills && rest <= 0) attackTime = 0;
        vibration.guardCue(hero.body && guardCue() >= .9f); // Also in the middle of a swing, as a guard asked for then follows it.
        if (!hero.body) return;
        run(seconds), help(seconds);
        inHand = hero.holding(drawn, inHand);
        if (fallen) return;
        const bool busy = fighting();
        if (self.mp < MaxMp) {
            mana += (busy ? 6 : 16) * seconds;
            self.mp = std::min(s32(MaxMp), self.mp + s32(mana)), mana -= floorf(mana);
        }
        if (!busy && idle > 4) { // He gets his breath back.
            heal += self.mostHp * .04f * seconds;
            if (heal >= 1) self.hp = std::min(self.mostHp, self.hp + s32(heal)), heal -= floorf(heal);
            if (!drawn) { tire += 90 * seconds; if (tire >= 1) self.tp -= std::min(self.tp, u32(tire)), tire -= floorf(tire); }
        }
        if (drawn && !busy && engaged < 0 && idle > 9 && touched > 9 && recipient == Automatic && hero.act.which < 0) return draw(false); // Nobody is left, and he is not choosing either.
        if (hero.busy(Body::Cheer) && hero.speed > .5f) hero.stop();
        if (blow > Skills && skill(blow).mp) {
            castLeft -= seconds;
            if (castLeft <= .00001f) strike();
            else if (!sounded && skill(blow).lands - castLeft * 30 + .0001f >= skill(blow).sounds)
                sounded = true, cues.chant(true);
        } else if (blow >= 0) {
            const int act = acting();
            if (!hero.busy(act)) cues.chant(false), blow = -1;
            else {
                const float frame = hero.into();
                const bool sword = work == A::Gladiator;
                if (blow != Skills && !sounded && frame >= skill(blow).sounds) {
                    sounded = true;
                    if (skill(blow).mp) cues.chant(true);
                    if (blow < Skills && sword) cues.play(Cues::SwordCast + blow);
                    if (blow > Skills && ActionBar::owner(blow - Skills) == A::Gladiator) cues.play(Cues::SwordCast + ActionBar::index(blow - Skills));
                }
                if (blow == Skills && !voiced && frame >= timing(hero, act).voice) voiced = true, cues.character(act == Body::Hit1 ? 0 : 1);
                if (blow == Skills && !swung && frame >= timing(hero, act).swing)
                    swung = true, cues.play(work == A::Thaumaturge ? int(Cues::ScepterSwing) : work == A::Conjurer ? int(Cues::CaneSwing) : (sword ? Cues::SwordSwing : Cues::Swing) + (act != Body::Hit1));
                if (frame >= lands()) strike();
            }
        }
        if (!drawn) return;
        Foe *f = foe();
        if (!f) return;
        if (gap(*f) > 32) { engaged = -1; return; }
        swing -= seconds;
        if (gap(*f) > Reach) { swing = fmaxf(swing, .25f); return; }
        if (hero.speed < .3f && !hero.facing && aside(hero, body(*f)) > .2f) face(*f);
        if (!stamina.enabled && swing <= 0 && blow < 0 && hero.act.which < 0 && aside(hero, body(*f)) < 1.1f) {
            force = charge = 0, swingAt(Body::Hit1 + turn++ % 3, Skills), swing = SwingInterval;
        }
    }
};
