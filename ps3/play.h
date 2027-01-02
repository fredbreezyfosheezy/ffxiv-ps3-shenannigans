#pragma once
// What the player sees over the picture and does with the buttons: names, gauges, the log, the round map, the menus and talking.
// It is a part of main.cpp and uses what stands there. Where things are and what they look like follows a recording of FINAL
// FANTASY XIV 1.23b that Fred made. The files that say so in the game are locked, and were left so.

#include "folk.h"
#include "gearstats.h"

// Kept in settings.txt beside the program, one a line.
struct Settings {
    ActionBar bars[Armoury::Works];
    ActionBar::Kit kit;
    Settings() { for (unsigned w = 0; w < Armoury::Works; ++w) bars[w].reset(w), bars[w].supplies(); }
    u32 scenery = 0;
    u32 shade = 2; // Shadows: none, light or deep
    bool creases = false, blur = false, motion = true, swing = true, names = true, log = true, chart = true, people = true, rate = false, half = false, sound = true, vibration = true, alphaHud = false, stamina = false, visitors = false, headgear = true;
    u32 voice = 0, closeSound = 1;
    static constexpr u32 Johnny = 3; // His place in CAST in tools/chara.py
    u32 me = Johnny;
    u32 level = 11, exp = 4859; // What he has reached by fighting
    u32 caneLevel = 10, caneExp = 0, scepterLevel = 10, scepterExp = 0;
    u32 work = 0, swordLevel = 10, swordExp = 0; // What he is, and how far he is as a gladiator.
    u32 shield = 1; // Old saves paired the shield with the sword.
    u32 worn = 127;             // What he has on: one bit for each Slot in hero.h, and one more for the weapon
    u32 clothes = 0;            // And one bit for each Slot where he has chosen the second thing he owns
    u32 gil = 19010, leve = 0, leves = 0, party = 1; // His gil as in the recording. Which guildleve he carries, counted from 1, or 0, how many he has done, and whether his companion walks with him
    // What belongs to him and not to the program. "As it was at first" leaves it alone.
    struct His { const char *name; u32 Settings::*what; };
    struct Grown { u32 &level, &exp; };
    Grown grown(u32 work) { return work == Armoury::Thaumaturge ? Grown{scepterLevel, scepterExp} : work == Armoury::Conjurer ? Grown{caneLevel, caneExp} : work == Armoury::Gladiator ? Grown{swordLevel, swordExp} : Grown{level, exp}; } // How far he is in a class
    static const His *his(u32 &count) {
        static const His all[] = {{"me", &Settings::me}, {"level", &Settings::level}, {"exp", &Settings::exp}, {"class", &Settings::work}, {"gladiatorLevel", &Settings::swordLevel}, {"gladiatorExp", &Settings::swordExp}, {"conjurerLevel", &Settings::caneLevel}, {"conjurerExp", &Settings::caneExp}, {"thaumaturgeLevel", &Settings::scepterLevel}, {"thaumaturgeExp", &Settings::scepterExp}, {"worn", &Settings::worn}, {"clothes", &Settings::clothes}, {"shield", &Settings::shield}, {"gil", &Settings::gil}, {"leve", &Settings::leve}, {"leves", &Settings::leves}, {"party", &Settings::party}};
        count = sizeof all / sizeof *all;
        return all;
    }
    struct Entry { const char *name; bool Settings::*what; };
    static const Entry *entries(u32 &count) {
        static const Entry all[] = {{"creases", &Settings::creases}, {"blur", &Settings::blur}, {"motion", &Settings::motion}, {"swing", &Settings::swing}, {"names", &Settings::names}, {"log", &Settings::log}, {"map", &Settings::chart}, {"people", &Settings::people}, {"rate", &Settings::rate}, {"half", &Settings::half}, {"sound", &Settings::sound}, {"vibration", &Settings::vibration}, {"alphaHud", &Settings::alphaHud}, {"stamina", &Settings::stamina}, {"visitors", &Settings::visitors}, {"headgear", &Settings::headgear}};
        count = sizeof all / sizeof *all;
        return all;
    }
    void load(const char *path) {
        FILE *f = fopen(path, "r");
        if (!f) return;
        char line[64], name[32];
        u32 n, own, value;
        const Entry *all = entries(n);
        const His *mine = his(own);
        bool swapped = false, savedVoice = false, savedKit = false;
        bool older = true; // Kept before the blur in the distance was off at first. Then its line only says what nobody chose.
        while (fgets(line, sizeof line, f)) {
            unsigned w;
            char layout[31];
            if (sscanf(line, "bar%u %30[A-Z]", &w, layout) == 2 && w < Armoury::Works && strlen(layout) == ActionBar::Size) {
                for (unsigned j = 0; j < ActionBar::Size; ++j) bars[w].cells[j] = ActionBar::saved(layout[j] - 'A');
                continue;
            }
            if (sscanf(line, "medicine%u %u", &w, &value) == 2 && w < ActionBar::Medicines) {
                kit.left[w] = std::min(value, 99u), savedKit = true;
                continue;
            }
            if (sscanf(line, "%31s %u", name, &value) != 2) continue;
            if (!strcmp(name, "half")) older = false;
            for (u32 i = 0; i < n; i++) if (!strcmp(name, all[i].name)) this->*all[i].what = value;
            for (u32 i = 0; i < own; i++) if (!strcmp(name, mine[i].name)) this->*mine[i].what = value;
            if (!strcmp(name, "voicePair")) swapped = value != 0;
            if (!strcmp(name, "voice")) savedVoice = true, voice = value % 2;
            if (!strcmp(name, "closeSound")) closeSound = std::max(1u, value % 4); // 0 was a tone of our own.
            if (!strcmp(name, "scenery")) scenery = std::min(2u, value);
            if (!strcmp(name, "shade")) shade = std::min(2u, value);
        }
        fclose(f);
        for (unsigned w = 0; w < Armoury::Works; ++w) {
            u32 &rank = grown(w).level;
            rank = std::max(1u, std::min(50u, rank));
        }
        const unsigned levels[] = {level, swordLevel, caneLevel, scepterLevel};
        for (unsigned w = 0; w < Armoury::Works; ++w) {
            bars[w].restore(w, levels);
            if (!savedKit) bars[w].supplies();
        }
        if (savedVoice && !swapped) voice ^= 1;
        if (older) blur = false;
    }
    bool save(const char *path) const {
        FILE *f = fopen(path, "w");
        if (!f) return false;
        u32 n;
        const Entry *all = entries(n);
        for (u32 i = 0; i < n; i++) fprintf(f, "%s %u\n", all[i].name, u32(this->*all[i].what));
        fprintf(f, "voicePair 1\nvoice %u\ncloseSound %u\n", voice, closeSound);
        fprintf(f, "scenery %u\n", scenery);
        fprintf(f, "shade %u\n", shade);
        const His *mine = his(n);
        for (u32 i = 0; i < n; i++) fprintf(f, "%s %u\n", mine[i].name, this->*mine[i].what);
        for (unsigned i = 0; i < ActionBar::Medicines; ++i) fprintf(f, "medicine%u %u\n", i, kit.left[i]);
        for (unsigned w = 0; w < Armoury::Works; ++w) {
            fprintf(f, "bar%u ", w);
            for (unsigned id : bars[w].cells) fputc('A' + ActionBar::saved(id), f);
            fputc('\n', f);
        }
        return !fclose(f);
    }
};

#include "targeting.h"

struct Play {
    typedef Ui U;
    // Buttons, one bit each
    enum Key { Up = 1, Down = 2, Left = 4, Right = 8, Yes = 16, No = 32, Menu = 64, Hide = 128, Chart = 256, Fly = 512, Arm = 1024, Lock = 2048, Brace = 4096, Rows = 8192, Arrows = 4 };
    enum Page { Main, Attributes, Actions, Teleport, Places, Return, Config, Support, Quit, Map, Asking, Gear, Journal, Party, Leves, Offer, Hard, Reward, Items, Inventory, Pages };
    enum : Colour { White = 0xf6f5f0ffu, Gold = 0xf0e8b8ffu, Pale = 0xc9c6b6ffu, Grey = 0x85858cffu, Told = 0x8f8cffffu, Hello = 0xa06ee6ffu, Said = 0xe6e4dcffu, Green = 0x74f084ffu, Red = 0xf08c84ffu, Beast = 0xf2d878ffu, Foul = 0xf8a070ffu, Did = 0xeee6a0ffu, Suffered = 0xf07c88ffu };
    static constexpr f32 Slant = .2f, Reach = 5, Sight = 24;
    // What the program has to do for it, between two pictures
    struct Wish { enum What { Nothing, Travel, Go, Back, Land, Body, End } what = Nothing; u32 n = 0; } wish;
    struct Opened { Page page; s32 at; f32 age = 0; }; // age: seconds since it was opened, or closed
    struct Row { std::string text, value; const char *later; s32 on; }; // later: why it does nothing yet. on: 0 or 1 where it is a switch, or -1
    struct Line { std::string text; Colour colour; f32 in, born; };

    Ui ui;
    Settings settings;
    u32 offered = 0; // Which guildleve the levemete shows
    Battle::Self &self = battle.self;
    DamageGauge health, enemy;
    ActionLight ready[ActionBar::Size] = {};
    LockArrows darts;
    void clearLights() {
        for (ActionLight &light : ready) light = {};
    }
    float response = 1;
    u32 used = 0;
    bool accepted = false;
    ActionBar &bar() { return settings.bars[battle.work]; }
    u32 action(u32 position) {
        unsigned id = bar().cells[position];
        return ActionBar::owner(id) == battle.work ? ActionBar::index(id) : Battle::Skills + id;
    }
    static U::Sprite icon(unsigned id) {
        if (ActionBar::item(id)) return U::Sprite(U::Potion + ActionBar::place(id));
        unsigned w = ActionBar::owner(id);
        return U::Sprite((w == Armoury::Thaumaturge ? U::Thunder : w == Armoury::Conjurer ? U::Stone : w == Armoury::Gladiator ? U::FastBlade : U::True) + ActionBar::place(id));
    }
    static U::Sprite badge(u32 work) { return work == Armoury::Thaumaturge ? U::Scepter : work == Armoury::Conjurer ? U::Cane : work == Armoury::Gladiator ? U::Sword : U::Lance; }
    // A manual strike sits before the first equipped action. It never takes a saved slot.
    bool basic = false;
    void moveAction(bool forward) {
        if (basic) {
            slot = bar().across(slot / 10 * 10 + (forward ? 9 : 0), forward);
            basic = false;
        } else {
            const u32 next = bar().across(slot, forward);
            basic = settings.stamina && (forward ? next <= slot : next >= slot);
            if (!basic) slot = next;
        }
        tip = 0;
    }
    // Attack stays to the left of every row. All thirty saved slots line up with the editor.
    int place() const { return basic ? -1 : int(slot % 10); }
    u32 slot = 0;                 // Which skill is chosen
    // What he asked for a little too early. It goes off as soon as his hands and the gauge allow it.
    struct Asked { f32 left = 0; bool basic = false; u32 slot = 0; Battle::Recipient who = Battle::Automatic; int charge = 0, target = -1; } wanted;
    bool refusedShield = false;
    int refusedCost = 1;
    f32 refused_ = 9;             // Seconds since the gauge was not enough
    f32 slide = 0, raised = 0, beside = 0, gaugeSize = .68f, tip = 9;
    std::string settingsPath, key; // key: the map's file name without its end
    std::vector<Line> log;
    std::vector<Opened> opened, closed; // closed: those that are still fading
    std::vector<u32> spots; // Of this map, those that can be walked to
    bool hidden = false, changed = false, keeps = false; // keeps: whether settings.txt has been read. Before that nothing may be written, or the test would wipe out what he has reached.
    void keep() { settings.kit = battle.kit; if (keeps && !settings.save(settingsPath.c_str())) printf("VIEW settings cannot be written\n"); }
    f32 clock = 0, arrived = 1e9f, held[Arrows] = {}, rate = 0;
    u32 last = 0, spot = 0;
    Targeting targeting;
    s32 target = -1;
    bool selected(int i) const { return i == Targeting::Self ? walking && hero.body : there(i); }
    s32 marker() const {
        if (battle.recipient == Battle::Myself) return Targeting::Self;
        if (battle.recipient == Battle::Companion) return battle.ally.who;
        return targeting.member == Targeting::None ? target : targeting.member;
    }
    // Whether left and right belong to the bar: while it is open, unless he is choosing whom a spell is for.
    bool onBar() const { return walking && targeting.bar && battle.recipient == Battle::Automatic; }
    bool friendly(s32 i) const { return i == Targeting::Self || part(i) == Crowd::Friend; } // Himself or his companion
    // Whom Cure would go to: whoever is marked or chosen, and otherwise the one who needs it more
    bool curesHer() const { const s32 who = marker(); return battle.castingCure() || !friendly(who) ? battle.cureAlly() : who != Targeting::Self; }
    f32 lost = 0, aimed_ = 9, striking = 0;     // For how long the target has been out of sight, and for how long it is the one
    f32 step = 0, full = 0, rolled = 0, flash = 1, asking = 0; // Seconds of this picture; how full the gauges are, how far the log has rolled; since a row was chosen, and since a question was asked
    f32 glide[Pages] = {};        // Where the highlight is on its way from one row to the next
    std::vector<f32> plate;       // How much is seen of a name
    struct { s32 who = -1; std::vector<std::vector<std::string>> pages; std::vector<std::string> words; u32 page = 0; f32 shown = 0, face = 0; bool asks = false, group = false, clerk = false; s32 at = 0; f32 age = 0; } talk;
    struct { f32 x = 0, z = 0, scale = .8f; } view; // Of the large map: what is in the middle, and metres of a point

    bool talking() const { return talk.who >= 0; }
    bool gearOpen() const { return !opened.empty() && (opened.back().page == Gear || opened.back().page == Items); }
    bool charting() const { return !opened.empty() && opened.back().page == Map; }
    bool still() const { return talking() || charting(); } // He does not walk then.
    __attribute__((format(printf, 1, 2))) static std::string print(const char *how, ...) {
        char s[256];
        va_list a;
        va_start(a, how), vsnprintf(s, sizeof s, how, a), va_end(a);
        return s;
    }

    void say(const std::string &text, Colour c, bool speech = false) {
        if (!ui) return;
        const std::vector<std::string> lines = ui.lines(U::Small, text, 374, speech ? 20 : 0);
        for (size_t i = 0; i < lines.size(); i++) log.push_back({lines[i], c, i && speech ? 20.f : 0, clock + .05f * i});
        if (log.size() > 80) rolled -= log.size() - 60, log.erase(log.begin(), log.begin() + (log.size() - 60));
    }
    bool there(s32 i) const { return i >= 0 && i < s32(crowd.people.size()) && !people.away && crowd.people[i].shown >= .01f; }
    // Beasts stand among the people. Whether this is one, and what somebody is called
    static bool beast(s32 i) { return Battle::of(i) >= 0; }
    static bool dead(s32 i) { return beast(i) && battle.foes[Battle::of(i)].state == Battle::Dead; }
    static int part(s32 i) { return i >= 0 && i < s32(crowd.minds.size()) ? crowd.minds[i].part : int(Crowd::Folk); }
    static const char *temper(const Battle::Foe &f) { return Battle::aggressive(f) ? "Aggressive" : "Passive"; }
    static const char *called(s32 i) { return part(i) == Crowd::Friend ? Battle::Ally::name() : part(i) == Crowd::Clerk ? Folk::clerk() : beast(i) ? Battle::kind(battle.foes[Battle::of(i)].kind).name : Folk::name(i); }
    f32 away(s32 i) const { const Person &p = crowd.people[i]; const f32 *me = walking ? hero.at : camera.eye, x = p.at[0] - me[0], z = p.at[2] - me[2]; return sqrtf(x * x + z * z); }

    // On another map, or somewhere else on this one.
    void arrive(const std::string &map, bool other) {
        end(), letGo(), plate.clear(), opened.clear();
        health = {}, enemy = {}, response = 1, raised = beside = 0, gaugeSize = .68f;
        clearLights();
        key = map, spots.clear(), arrived = other ? 0 : 1e9f;
        if (other) full = 0;
        for (u32 i = 0; i < ::map.head.spots; i++) { const f32 *s = ::map.head.spot[i]; f32 y; if (ground.at(s[0], s[2], y) && fabsf(y + 1.6f - s[1]) < 1) spots.push_back(i); }
    }
    static const char *title() { return ::map.head.name; }

    // Where something is on the map, in squares of 50 m from the upper left
    std::string square(f32 x, f32 z) const { return print("(%d,%d)", int((x - ui.chart.x) / 50) + 1, int((z - ui.chart.z) / 50) + 1); }
    std::string direction(u32 spot) const { // Of a place, seen from the middle of the map
        const f32 half = ui.chart.metres * ui.chart.side / 2, x = (::map.head.spot[spot][0] - ui.chart.x - half) / half, z = (::map.head.spot[spot][2] - ui.chart.z - half) / half;
        static const char *const names[] = {"East", "Southeast", "South", "Southwest", "West", "Northwest", "North", "Northeast"};
        if (!ui.chart.at) return print("Place %u", spot + 1);
        if (x * x + z * z < .02f) return "The middle";
        return names[int(floorf(atan2f(z, x) / .7853982f + 8.5f)) % 8];
    }

    // ---- What the buttons do ----

    // The page Gear: where something is worn, which bit of Settings::worn that is, its sign, and what he has there. The names are ours.
    enum { Pieces = Slots + 2, OffHand = Slots + 1 }; // The hands come first. What is in the other one goes with the weapon.
    u32 changing = 0;
    struct Piece { const char *place; u32 bit; U::Sprite sign; const char *name; };
    static U::Sprite weaponIcon(u32 work) {
        if (work >= gear.sets.size()) return badge(work);
        const char *name = gear.sets[work].name;
        if (!strcmp(name, "Bone Harpoon")) return U::Harpoon;
        if (!strcmp(name, "Bronze Gladius")) return U::Gladius;
        if (!strcmp(name, "Weathered Scepter")) return U::WeatheredRod;
        if (!strcmp(name, "Weathered Cane")) return U::Weathered;
        return badge(work);
    }
    // What he owns for a slot: what he came in, and for most of them a second thing, see SECOND in tools/chara.py.
    struct Garment { const char *name; U::Sprite icon; };
    static Garment garment(u32 bit, u32 which) {
        static const Garment all[Slots][2] = {{{"Wayfarer's Cap", U::PotHelm}, {}}, {{"Wayfarer's Coat", U::Coat}, {"Storm Sergeant's Tabard", U::Tabard}}, {{"Leather Gloves", U::Limbs}, {"Brass Vambraces", U::Vambraces}},
                                              {{"Cotton Trousers", U::Legs}, {"Grey Chausses", U::Legs}}, {{"Wayfarer's Boots", U::Limbs}, {"Tarred Leather Thighboots", U::Thighboots}}, {{"Leather Belt", U::Survival}, {"Steel Plate Belt", U::PlateBelt}}};
        return all[bit][which];
    }
    static u32 garments(u32 bit) { return !hero.body || !(hero.body->wardrobe >> bit & 1) ? 0 : 1 + (hero.body->owns >> bit & 1); }
    static u32 chosenOf(u32 bit) { return garments(bit) > 1 ? hero.second >> bit & 1 : 0; }
    static U::Sprite itemIcon(u32 index, bool worn) {
        const Piece p = piece(index);
        if (!worn) return p.sign;
        if (p.bit == Slots) return weaponIcon(battle.work);
        if (p.bit == OffHand && !strcmp(p.name, "Bronze Hoplon")) return U::Hoplon;
        return p.bit < Slots ? garment(p.bit, chosenOf(p.bit)).icon : p.sign;
    }
    static Piece piece(u32 i) {
        static const Equipment empty{};
        const Equipment &held = battle.work < gear.sets.size() ? gear.sets[battle.work] : empty;
        auto has = [](u32 bit) { return garment(bit, chosenOf(bit)).name; };
        const Piece all[Pieces] = {{"Main Hand", Slots, badge(battle.work), held.name}, {"Off Hand", OffHand, U::Shield, held.count == 2 && held.other[0] ? held.other : "Empty"}, {"Head", Cap, U::Hat, has(Cap)}, {"Body", Coat, U::Coat, has(Coat)}, {"Hands", Gloves, U::Limbs, has(Gloves)},
                                          {"Waist", Belt, U::Belt, has(Belt)}, {"Legs", Trousers, U::Legs, has(Trousers)}, {"Feet", Boots, U::Limbs, has(Boots)}};
        return all[i];
    }
    // The packed weapons and wardrobe are the items he owns today. A shield stays in the bag even while he carries a spear.
    struct Owned { unsigned slot, work; const char *name; bool worn, fits; }; // work: whose weapon it is, or which of his clothes for that slot
    struct Bag { Owned items[Armoury::Works * 2 + Slots * 2]; unsigned count = 0; };
    Bag inventory() const {
        Bag bag{};
        for (unsigned w = 0; w < Armoury::Works && w < gear.sets.size(); ++w) {
            const Equipment &set = gear.sets[w];
            const bool active = battle.armed && battle.work == w;
            bag.items[bag.count++] = {0, w, set.name, active, true};
            if (set.count == 2 && set.other[0]) bag.items[bag.count++] = {1, w, set.other, active && battle.shieldOn, active};
        }
        for (unsigned i = 2; i < Pieces; ++i) {
            const u32 bit = piece(i).bit;
            for (unsigned k = 0; k < garments(bit); ++k) bag.items[bag.count++] = {i, k, garment(bit, k).name, settings.worn >> bit & 1 && chosenOf(bit) == k, true};
        }
        return bag;
    }
    std::vector<Row> rows(Page page) const {
        static const char *const soon = "is not available yet.";
        const Settings &s = settings;
        switch (page) {
        case Main: return {{"Attributes", "", nullptr, -1}, {"Gear", "", nullptr, -1}, {"Actions & Traits", "", nullptr, -1}, {"Point Allotment", "", soon, -1}, {"Inventory", "", nullptr, -1}, {"Journal", "", nullptr, -1}, {"Party", "", nullptr, -1}, {"Map", "", ui.chart.at ? nullptr : "is not here for this place.", -1},
                           {"Teleport", "", nullptr, -1}, {"Return", "", nullptr, -1}, {"Support Desk", "", nullptr, -1}, {"Configuration", "", nullptr, -1}, {"Exit Game", "", nullptr, -1}};
        case Teleport: { std::vector<Row> r; for (const std::string &n : names) r.push_back({placeName(n), n == key ? "You are here" : "", nullptr, -1}); return r; }
        case Actions: return {};
        case Places: { std::vector<Row> r; for (u32 i : spots) r.push_back({placed(i), square(::map.head.spot[i][0], ::map.head.spot[i][2]), nullptr, -1}); return r; }
        case Inventory:
        case Items: {
            const Bag bag = inventory();
            std::vector<Row> r;
            for (unsigned i = 0; i < bag.count; ++i) {
                const Owned &item = bag.items[i];
                if (page == Items && (item.slot != changing || !item.fits)) continue;
                r.push_back({item.name, !item.slot ? Armoury::work(item.work).name : page == Inventory ? piece(item.slot).place : "",
                    item.fits ? nullptr : "requires a one-handed weapon.", item.worn});
            }
            if (page == Items) r.push_back({"Remove", "", nullptr, -1});
            return r;
        }
        case Gear: {
            std::vector<Row> r;
            for (u32 i = 0; i < Pieces; i++) {
                const Piece p = piece(i);
                if (p.bit == OffHand) {
                    const bool can = battle.armed && battle.work < gear.sets.size() && gear.sets[battle.work].count == 2 && gear.sets[battle.work].other[0];
                    r.push_back({p.place, battle.shieldOn ? p.name : "Empty", can ? nullptr : "requires a one-handed weapon.", battle.shieldOn});
                    continue;
                }
                const bool on = s.worn >> p.bit & 1, can = p.bit == Slots || (hero.body && hero.body->wardrobe >> p.bit & 1);
                r.push_back({p.place, !can ? "" : on ? p.name : "Empty", can ? nullptr : "can only be changed by Johnny Carbuncle.", !can || on});
            }
            return r;
        }
        case Leves: { std::vector<Row> r; for (u32 i = 0; i < Leve::Plates; i++) r.push_back({Leve::plate(i).title, print("Level %u", Leve::plate(i).level), nullptr, -1}); return r; }
        case Offer: return {{"Accept", "", nullptr, -1}, {"Decline", "", nullptr, -1}};
        case Journal:
            if (battle.leve.state == Leve::Taken) return {{"Begin", "", nullptr, -1}, {"Abandon", "", nullptr, -1}, {"Return", "", nullptr, -1}};
            if (battle.leve.state == Leve::Running) return {{"Abandon", "", nullptr, -1}, {"Return", "", nullptr, -1}};
            return {{"Return", "", nullptr, -1}};
        case Hard: { std::vector<Row> r; for (u32 i = 0; i <= Leve::Hardest; i++) { Leve l = battle.leve; l.stars = i; r.push_back({print("Level %u", l.level()), print("%u gil, %u EXP", l.gil(), l.exp()), nullptr, -1}); } return r; }
        case Reward: return {{"Stay here", "", nullptr, -1}, {"Return to " + camp(), "", nullptr, -1}};
        case Party: return {{Battle::Ally::name(), "", nullptr, s32(s.party)}};
        case Return: case Quit: return {{"Yes.", "", nullptr, -1}, {"No.", "", nullptr, -1}};
        case Config: return {{"Shadows", s.shade > 1 ? "Deep" : s.shade ? "Light" : "Off", nullptr, -1}, {"Scenery texture quality", s.scenery == 2 ? "Very High" : s.scenery ? "High" : "Normal", nullptr, -1}, {"Dark creases", "", nullptr, s.creases}, {"Blur in the distance", "", nullptr, s.blur}, {"Motion blur", "", nullptr, s.motion}, {"Swinging hair and clothes", "", nullptr, s.swing}, {"Names", "", nullptr, s.names}, {"Log", "", nullptr, s.log}, {"Round map", "", nullptr, s.chart}, {"People and enemies", "", nullptr, s.people}, {"Pictures a second", "", nullptr, s.rate}, {"Max frame rate", s.half ? "30" : "60", nullptr, -1}, {"Sound effects", "", nullptr, s.sound}, {"Controller vibration", "", nullptr, s.vibration}, {"Alpha HUD", "", nullptr, s.alphaHud}, {"Stamina", "", nullptr, s.stamina}, {"Townspeople and levemetes", "", nullptr, s.visitors}, {"Show headgear", "", nullptr, s.headgear}, {"As it was at first", "", nullptr, -1}};
        case Support: return {{"Fly", "", hero.body && !ground.cells.empty() ? nullptr : "is all one can do here.", !walking}, {"Time of day", sky ? print("%02d:%02d", int(sky.hour), int(sky.hour * 60) % 60) : std::string("-"), nullptr, -1},
                              {"Weather", sky && ::map.head.open ? weather(sky.weather) : "None", nullptr, -1}, {"You are", hero.body ? Folk::people(s.me) : "-", nullptr, -1},
                              {"Battle voice", s.voice ? "2" : "1", nullptr, -1},
                              {"Menu close", s.closeSound == 1 ? "Back" : s.closeSound == 2 ? "Confirm" : "Open", nullptr, -1}};
        default: return {};
        }
    }
    static std::string placeName(const std::string &n) { return n == "uldah" ? "Ul'dah" : n == "central-thanalan" ? "Central Thanalan" : n == "mine" ? "Thanalan mine" : n == "limsa" ? "Limsa Lominsa" : n == "lower-la-noscea" ? "Lower La Noscea" : n; }
    std::string camp() const { return key == "lower-la-noscea" ? "Cedarwood" : placeName(key); } // Where one comes in on this map
    static std::string where(const Leve::Plate &p, const char *between) { return p.place + (between + placeName(p.map)); }
    // What a place is called where it has a name. They stand in the order of MAPS in tools/maps.py, so the nearest one is meant.
    std::string placed(u32 spot) const {
        static const struct { const char *map; f32 x, z; const char *name; } all[] = {
            {"limsa", -352, 46, "The docks"}, {"limsa", -48, 123.5f, "Hyaline"}, {"limsa", 5, 3, "The Drowning Wench"}, {"limsa", -329, 8, "Arcanists' house"}, {"limsa", -168, 155, "Fishermen's guild"}, {"limsa", -50, 221, "The forges"}, {"limsa", -60, -150, "The Bismarck"},
            {"limsa", -157, -239, "Musketeers' guild"}, {"limsa", -295, 195, "Coral Tower"}, {"limsa", -245, 45.8f, "Market hall"},
            {"lower-la-noscea", 600, -14, "Cedarwood"}, {"lower-la-noscea", 45, -22, "Bearded Rock"}, {"lower-la-noscea", 318, 575, "The western shore"}, {"lower-la-noscea", 958, 832, "The far shore"}};
        const f32 *p = ::map.head.spot[spot];
        for (const auto &a : all) if (key == a.map && (a.x - p[0]) * (a.x - p[0]) + (a.z - p[2]) * (a.z - p[2]) < 30 * 30) return a.name;
        return direction(spot);
    }
    static std::string weather(u32 w) { static const char *const all[] = {"Fair", "Clear", "Overcast", "Fog"}; return w < 4 ? all[w] : ""; }

    void open(Page p, s32 at = 0) { opened.push_back({p, at}), glide[p] = at; }
    void close() {
        const Page p = opened.back().page;
        closed.push_back(opened.back()), closed.back().age = 0;
        opened.pop_back();
        if (p == Reward) battle.leve.paid();
        if ((p == Config || p == Support || p == Gear || p == Actions || p == Party) && changed) changed = false, keep();
    }
    void arm(u32 work, bool wear) {
        const u32 was = battle.work;
        remember();
        if (wear) settings.worn |= 1u << Slots, settings.work = work;
        else settings.worn &= ~(1u << Slots);
        if (settings.work != was) classed();
        apply();
        if (battle.work != was) say(print("You are now a %s of level %u.", Armoury::work(battle.work).plain, self.level), Told);
    }
    void remember() { bar().learn(battle.work, self.level); const Settings::Grown mine = settings.grown(battle.work); mine.level = self.level, mine.exp = self.exp; }
    void classed() { // Makes him what the settings say, as far as fight.chr allows it.
        if (settings.work >= Armoury::Works || settings.work >= gear.sets.size()) settings.work = Armoury::Lancer;
        const Settings::Grown mine = settings.grown(settings.work);
        if (!battle.become(settings.work, mine.level, mine.exp)) battle.grow(mine.level, mine.exp);
        battle.recipient = Battle::Automatic;
        offHand();
        slot = bar().next(ActionBar::Size - 1, true), slide = slot % 10;
        clearLights();
    }
    void closeAll() { while (!opened.empty()) close(); }
    void offHand() {
        battle.shieldOn = settings.shield && battle.armed && battle.work < gear.sets.size() && gear.sets[battle.work].count == 2;
        if (!battle.shieldOn) battle.blocked = battle.boon = 0;
    }
    void apply() {
        if (settings.stamina != battle.stamina.enabled) {
            clearLights();
            restore();
            battle.stamina.stop(), wanted = {};
            battle.stamina.enabled = settings.stamina;
            basic = settings.stamina; // He keeps his choice after that, also when he puts the weapon away.
        }
        cues.enabled = settings.sound, cues.second = settings.voice == 1;
        sceneryQuality = settings.scenery, eachFor = settings.half ? 2 : 1;
        if (shadows.deep != (settings.shade > 1)) shadows.deep = settings.shade > 1, shadows.forget();
        shadows.on = settings.shade > 0, creases.turn(settings.creases), focus.on = settings.blur, focus.moves = settings.motion, swinging = settings.swing;
        hero.showHeadgear = settings.headgear;
        hero.worn = settings.worn & Dressed, hero.second = settings.clothes & Dressed, battle.armed = settings.worn >> Slots & 1, battle.ally.with = settings.party;
        offHand();
        if (!battle.armed && (battle.drawn || targeting.bar || battle.casting() >= 0)) battle.put(), letGo();
        if (people.away == settings.people) end(), letGo();
        people.away = !settings.people;
        if (!settings.visitors && there(target) && !beast(target) && part(target) != Crowd::Friend) end(), letGo();
        crowd.visitors(settings.visitors);
    }

    void choose(Page page, s32 at) {
        const std::vector<Row> all = rows(page);
        if (at < 0 || at >= s32(all.size())) return;
        flash = 0;
        if (all[at].later) return say(all[at].text + " " + all[at].later, Told);
        switch (page) {
        case Main: {
            const std::string &t = all[at].text;
            if (t == "Attributes") open(Attributes);
            else if (t == "Inventory") open(Inventory);
            else if (t == "Gear") gearAngle = 0, open(Gear);
            else if (t == "Journal") open(Journal);
            else if (t == "Party") open(Party);
            else if (t == "Actions & Traits") category = battle.work, section = listRow = column = carrying = 0, notice = nullptr, open(Actions);
            else if (t == "Map") { const f32 *p = walking ? hero.at : camera.eye; view.x = p[0], view.z = p[2], view.scale = .5f, open(Map); }
            else if (t == "Teleport") { s32 n = 0; for (u32 i = 0; i < names.size(); i++) if (names[i] == key) n = i; open(Teleport, n); }
            else if (t == "Return") open(Return, 1);
            else if (t == "Support Desk") open(Support);
            else if (t == "Configuration") open(Config);
            else if (t == "Exit Game") open(Quit, 1);
            break;
        }
        case Teleport:
            if (names[at] == key) { if (!spots.empty()) open(Places); }
            else say("Teleporting to " + all[at].text + "...", Told), wish = {Wish::Travel, u32(at)};
            break;
        case Actions: break;
        case Inventory: {
            const Owned item = inventory().items[at];
            if (item.slot < 2 && (battle.fighting() || battle.engaged >= 0 || battle.blow >= 0 || battle.fallen)) return say("Not in the middle of a fight.", Told);
            changing = item.slot, gearAngle = 0;
            open(Gear, changing);
            open(Items, changing == 1 ? 0 : item.work);
            break;
        }
        case Gear:
            if (piece(at).bit >= Slots && (battle.fighting() || battle.engaged >= 0 || battle.blow >= 0 || battle.fallen)) return say("Not in the middle of a fight.", Told);
            changing = at;
            open(Items, !all[at].on ? rows(Items).size() - 1 : !changing ? battle.work : changing == 1 ? 0 : chosenOf(piece(changing).bit));
            break;
        case Items: {
            const u32 bit = piece(changing).bit;
            const bool wear = u32(at) + 1 < all.size();
            if (bit >= Slots && (battle.fighting() || battle.engaged >= 0 || battle.blow >= 0 || battle.fallen)) return say("Not in the middle of a fight.", Told);
            if (bit == OffHand) {
                if (wear != battle.shieldOn) settings.shield = wear, changed = true, offHand();
            } else if (bit < Slots) {
                const u32 one = 1u << bit, worn = wear ? settings.worn | one : settings.worn & ~one, clothes = !wear ? settings.clothes : at ? settings.clothes | one : settings.clothes & ~one;
                if (worn != settings.worn || clothes != settings.clothes) settings.worn = worn, settings.clothes = clothes, changed = true, apply();
            } else if (wear != bool(settings.worn >> bit & 1) || (wear && u32(at) != battle.work)) changed = true, arm(at, wear);
            close();
            break;
        }
        case Party:
            settings.party ^= 1, changed = true, apply();
            say(std::string(Battle::Ally::first()) + (settings.party ? " walks with you." : " stays behind."), Told);
            break;
        case Leves: offered = at, open(Offer); break;
        case Offer:
            close();
            if (at == 0 && battle.leve.take(offered)) closeAll(), say(print("You accept \"%s\".", battle.leve.is().title), Green), say("Go to " + where(battle.leve.is(), " in ") + " and open your journal there.", Told);
            break;
        case Journal: {
            const std::string &t = all[at].text;
            if (t == "Return") close();
            else if (t == "Abandon") close(), battle.leve.drop(), say(print("You give up \"%s\".", battle.leve.is().title), Told);
            else if (!walking || people.away || !battle.nearLeve()) say("You can only begin it near " + where(battle.leve.is(), " in ") + ".", Told);
            else open(Hard);
            break;
        }
        case Hard: if (!battle.begin(at)) say("You cannot begin it now.", Told); closeAll(); break;
        case Reward: close(); if (at == 1) say("Returning to " + camp() + "...", Told), wish = {Wish::Back}; break;
        case Places: say("Teleporting...", Told), closeAll(), wish = {Wish::Go, spots[at]}; break;
        case Return: close(); if (at == 0) closeAll(), say(print("Returning to %s...", title()), Told), wish = {Wish::Back}; break;
        case Quit: close(); if (at == 0) wish = {Wish::End}; break;
        case Config:
            if (at < 2) { change(page, at, 1); break; }
            if (at == s32(all.size()) - 1) { const Settings old = settings; settings = Settings(); for (unsigned w = 0; w < Armoury::Works; ++w) settings.bars[w] = old.bars[w]; u32 n; const Settings::His *mine = Settings::his(n); for (u32 i = 0; i < n; i++) settings.*mine[i].what = old.*mine[i].what; }
            else { u32 n; bool &is = settings.*Settings::entries(n)[at - 2].what; is = !is; } // They stand in the same order.
            changed = true, apply();
            break;
        case Support:
            if (at == 0) wish = {Wish::Land};
            else if (at == 3) {
                if (hero.body && settings.me != Settings::Johnny && cast.bodies.size() > Settings::Johnny)
                    settings.me = Settings::Johnny, changed = true, wish = {Wish::Body, settings.me};
            } else change(page, at, 1);
            break;
        default: break;
        }
    }
    void change(Page page, s32 at, int by) { // To the left or the right in a row that holds something
        if (page == Config && at < 2) {
            u32 &value = at == 0 ? settings.shade : settings.scenery;
            value = (value + 3 + by) % 3, changed = true, flash = 0, apply();
        } else if (page == Config) {
            u32 count;
            Settings::entries(count);
            if (at < 2 + s32(count)) choose(page, at);
        }
        if (page == Party) return choose(page, at);
        if (page != Support) return;
        if (at == 0) wish = {Wish::Land};
        if (at == 1 && sky) sky.turn(by * .25f);
        if (at == 2 && sky && ::map.head.open && sky.change >= 1) sky.next(by), say("The weather turns: " + weather(sky.weather) + ".", Told);
        if (at == 4) {
            settings.voice ^= 1, changed = true;
            cues.second = settings.voice == 1;
            cues.character(0);
        }
        if (at == 5) {
            settings.closeSound = 1 + (settings.closeSound + 2 + by) % 3, changed = true;
            cues.play(Cues::closing(settings.closeSound));
        }
        if (at == 3 && hero.body) { const u32 n = cast.bodies.size(); settings.me = (settings.me + n + by) % n, changed = true, wish = {Wish::Body, settings.me}; }
    }

    void speak(const char *text) {
        talk.pages.clear(), talk.words.clear();
        const std::string all = text;
        for (size_t i = 0; i <= all.size();) {
            const size_t e = std::min(all.find("\n\n", i), all.size());
            talk.words.push_back(all.substr(i, e - i)), talk.pages.push_back(ui.lines(U::Middle, talk.words.back(), 570));
            i = e + 2;
        }
        turnTo(0);
    }
    void turnTo(u32 page) { talk.page = page, talk.shown = 0, say(std::string(called(talk.who)) + ": " + talk.words[page], Said, true); }
    void begin(s32 i) {
        const Crowd::Mind &m = crowd.minds[i];
        talk.who = i, talk.at = 0, glide[Asking] = 0, talk.face = crowd.people[i].yaw, talk.group = m.many > 1, talk.clerk = m.part == Crowd::Clerk, talk.asks = talk.clerk || (m.part == Crowd::Folk && Folk::asks(i, m.group, m.many));
        crowd.busy = i, turn(i, atan2f(hero.at[0] - crowd.people[i].at[0], hero.at[2] - crowd.people[i].at[2]));
        if (m.part == Crowd::Friend) crowd.people[i].turnTo(crowd.minds[i].face);
        hero.turnTo(atan2f(crowd.people[i].at[0] - hero.at[0], crowd.people[i].at[2] - hero.at[2]));
        closeAll(), talk.age = 0, battle.draw(false);
        speak(talk.clerk ? Folk::clerkGreeting() : talk.asks ? Folk::greeting() : m.part == Crowd::Friend ? Folk::friendly(chats++) : Folk::word(key.c_str(), i));
    }
    u32 chats = 0;
    s32 questions() const { return talk.clerk ? s32(Folk::ClerkQuestions) : s32(Folk::Questions); }
    const char *question(u32 q) const { return talk.clerk ? Folk::clerkQuestion(q) : Folk::question(q); }
    const char *answer(u32 q) const { return talk.clerk ? Folk::clerkAnswer(q) : Folk::answer(key.c_str(), q); }
    static void turn(s32 i, f32 face) { crowd.minds[i].face = face, crowd.minds[i].turns = true; }
    void end() {
        if (!talking()) return;
        if (talk.who < s32(crowd.minds.size())) { if (talk.group) turn(talk.who, talk.face); crowd.minds[talk.who].how = 0, crowd.minds[talk.who].left = 2; }
        talk.who = crowd.busy = -1, letGo();
    }
    u32 letters() const { u32 n = 0; for (const std::string &l : talk.pages[talk.page]) n += l.size(); return n; }
    bool choosing() const { return talk.asks && talk.page + 1 == talk.pages.size() && talk.shown >= letters(); }

    // ---- Aiming ----

    void aimAt(s32 i, bool sound = true) {
        lost = 0;
        if (i != target) {
            target = i, aimed_ = striking = 0, enemy = {}, darts = {};
            if (beast(i)) targeting.enemy = Targeting::None; // He has another one in mind now.
            if (i == Targeting::Self) targeting.locked = false;
            if (sound && i != Targeting::None) cues.play(Cues::Target);
        }
    }
    void letGo() { targeting = {}, wanted = {}, battle.stamina.cancel(), battle.recipient = Battle::Automatic, aimAt(-1), battle.engaged = -1; }
    void restore() { targeting.member = Targeting::None, battle.recipient = Battle::Automatic; }
    bool opposed() const { return there(target) && beast(target) && !dead(target); } // Whether he has an enemy in mind
    s32 attacker() const {
        if (target != Targeting::None || targeting.member != Targeting::None || battle.recipient != Battle::Automatic) return -1;
        s32 who = -1;
        f32 best = TargetOrder::range * TargetOrder::range;
        for (const Battle::Foe &f : battle.foes) {
            if (f.state != Battle::Angry || f.other || f.hp <= 0 || !there(f.who)) continue;
            const Person &p = crowd.people[f.who];
            const f32 x = p.at[0] - hero.at[0], y = p.at[1] - hero.at[1], z = p.at[2] - hero.at[2];
            const f32 distance = x*x + y*y + z*z;
            if (distance < best || (who < 0 && distance == best)) best = distance, who = f.who;
        }
        return who;
    }
    s32 lastLock = Targeting::None;
    bool cameraButton(CameraTrigger &trigger, bool pressed, bool active, float seconds) {
        // Use the confirmed target, even with the weapon put away. Target loss is handled in show().
        if (trigger.mode == CameraTrigger::Up) trigger.seeking = active && pressed && target == Targeting::None;
        const s32 candidate = trigger.seeking && trigger.mode != CameraTrigger::Ignored ? attacker() : -1;
        const bool forward = trigger.update(pressed, active, (there(target) && !dead(target)) || candidate >= 0, hero.yaw, seconds);
        targeting.gripping = trigger.mode == CameraTrigger::Hold;
        if (targeting.gripping && candidate >= 0) aimAt(candidate, false), trigger.seeking = false;
        const bool lockable = there(target) && !dead(target);
        if (targeting.gripping && battle.drawn) battle.touched = 0;
        // R3 has already been read this frame. Hear only the combined change, never a handoff or a lost target.
        const bool locked = lockable && targeting.tracking();
        if (active && locked && lastLock < 0) cues.play(Cues::LockOn);
        if (active && !locked && lockable && lastLock == target) cues.play(Cues::LockOff);
        lastLock = locked ? target : Targeting::None;
        return forward;
    }
    void aim(int by) {
        float now = 640, x, y, z;
        if (by && onScreen(there(target) ? crowd.people[target] : hero, x, y, z)) now = x;
        TargetOrder order{by, by ? target : Targeting::None, now};
        TargetOrder fallback{0, Targeting::None, now};
        for (const Seen &s : seen) {
            if (s.p == &hero || s.p->holder) continue;
            const s32 i = s.p - crowd.people.data();
            if (!there(i) || dead(i) || !onScreen(*s.p, x, y, z)) continue;
            if (battle.drawn && !beast(i)) continue;
            if (part(i) == Crowd::Friend && !battle.helped()) continue;
            const float distance = away(i), height = s.p->at[1] - hero.at[1];
            if (distance * distance + height * height > TargetOrder::range * TargetOrder::range) continue;
            if (by) {
                order.consider(i, x);
                if (target == Targeting::None) fallback.confirm(i, distance, 1);
            } else {
                if (battle.drawn) fallback.confirm(i, distance, 1); // With nobody in front of him the nearest one will do.
                const float forward = (s.p->at[0] - hero.at[0]) * sinf(hero.yaw) + (s.p->at[2] - hero.at[2]) * cosf(hero.yaw);
                order.confirm(i, distance, distance > 0 ? forward / distance : 1);
            }
        }
        if (order.choice >= 0 && !(order.wrapped && target == Targeting::None)) aimAt(order.choice);
        else if (fallback.choice >= 0) aimAt(fallback.choice);
        else if (!battle.drawn) aimAt(Targeting::Self);
    }
    // When an enemy falls, the nearest one that is after him comes next. What minds its own business is left alone.
    bool onward() {
        if (!battle.drawn) return false;
        s32 next = -1;
        for (u32 i = 0; i < battle.foes.size(); i++) {
            const Battle::Foe &f = battle.foes[i];
            if (f.state == Battle::Angry && there(f.who) && (next < 0 || battle.gap(f) < battle.gap(battle.foes[next]))) next = i;
        }
        if (next < 0) return false;
        aimAt(battle.foes[next].who), battle.engage(next);
        return true;
    }
    // The one of his party that is marked becomes the target. The enemy waits until he is done with it.
    void settle(int mate) {
        const int member = targeting.decide();
        if (member != Targeting::Self && (member < 0 || member != mate)) return;
        if (member != target) targeting.leave(opposed() ? target : Targeting::None);
        aimAt(member);
    }
    // And back to the enemy that he fights, or had in mind before
    bool back() {
        const s32 who = battle.foe() ? s32(battle.foe()->who) : targeting.enemy;
        if (!there(who) || !beast(who) || dead(who) || away(who) > TargetOrder::range) return false;
        Targeting then = targeting;
        then.back(who);
        aimAt(who), targeting = then;
        return true;
    }
    static void chest(const Person &p, f32 *to) { to[0] = p.at[0], to[1] = p.at[1] + p.lift + p.body->tall * p.size * .56f, to[2] = p.at[2]; }

    void act(const Asked &a) {
        const s32 foe = Battle::of(target);
        if (a.basic) {
            cues.play(battle.manualAttack(foe, a.charge) ? Cues::Accept : Cues::Refused);
            return;
        }
        const u32 which = action(a.slot), rules = battle.skill(which).rules;
        const Battle::Recipient before = battle.recipient;
        if (rules & Armoury::Heal) battle.recipient = a.who;
        used = a.slot, response = 0, accepted = battle.use(which, foe);
        cues.play(accepted ? Cues::Accept : Cues::Refused);
        if (!accepted) battle.recipient = before;
        else if (!(rules & Armoury::Alone)) battle.engage(foe);
        else if (battle.drawn && rules & Armoury::Heal && friendly(target)) back(); // The cast knows whom it is for.
    }
    // With stamina a press counts that comes a moment too early. Much too early the gauge flashes red.
    void ask(Battle::Recipient who = Battle::Automatic, int charge = 0) {
        const Asked a = {0, basic, slot, who, charge, target};
        const s32 foe = Battle::of(target);
        const u32 which = basic ? u32(Battle::Skills) : action(slot);
        wanted = {};
        if (!basic && battle.skill(which).rules & Armoury::Medicine) {
            // Keep a bottle through a short swing or recovery, never through a long recast or held guard.
            const char *why = battle.wrong(which, foe);
            if (why && !*why && !battle.stamina.up && battle.until(which) <= 1.f) {
                wanted = a, wanted.left = 1.2f;
                return;
            }
            return act(a);
        }
        const f32 until = settings.stamina ? battle.until(which, charge) : 0, again = basic ? 0 : battle.waitFor(which), wait = fmaxf(until, again);
        bool early = wait > 0 && again <= Battle::Soon;
        if (early && basic) early = battle.gap(battle.foes[foe]) <= Battle::Reach;
        else if (early) { // Whatever else is missing he hears at once.
            const Battle::Recipient before = battle.recipient;
            if (battle.skill(which).rules & Armoury::Heal) battle.recipient = who;
            const char *wrong = again > 0 ? nullptr : battle.wrong(which, foe);
            battle.recipient = before, early = !wrong || !*wrong;
        }
        if (!early || !settings.stamina) return act(a);
        if (wait > Battle::Soon) {
            refusedShield = !basic && Stamina::shielded(battle.skill(which));
            refusedCost = basic ? Stamina::price(charge) : Stamina::cost(battle.skill(which));
            refused_ = 0, cues.play(Cues::Refused);
            return;
        }
        wanted = a, wanted.left = wait + .2f;
        battle.recipient = Battle::Automatic; // He has chosen.
    }
    void due() {
        if (wanted.left <= 0) return;
        wanted.left -= step;
        const u32 which = wanted.basic ? u32(Battle::Skills) : action(wanted.slot);
        if ((!battle.drawn && !targeting.bar) || battle.fallen || talking() || !opened.empty() || wanted.left <= 0) { wanted = {}; return; }
        if (!wanted.basic && battle.skill(which).rules & Armoury::Medicine) {
            const char *why = battle.wrong(which, Battle::of(target));
            if (why && !*why && wanted.left > step) return;
        } else if (battle.until(which, wanted.charge) > 0 || (!wanted.basic && battle.waitFor(which) > 0)) return;
        const Asked a = wanted;
        wanted = {};
        if ((a.target == target && opposed()) || (!a.basic && battle.skill(which).rules & Armoury::Alone)) act(a); // If it has fallen meanwhile there is nobody to hit.
    }

    // The list remembers its class and row while the cursor is on the bar.
    unsigned category = 0, section = 0, listRow = 0, column = 0, carrying = 0, origin = 0, originalColumn = 0;
    const char *notice = nullptr;
    static unsigned library(unsigned work, unsigned row) {
        // The icon order in a save differs from the order in which a gladiator learns.
        static const unsigned order[] = {0, 3, 2, 4, 1};
        return work * Armoury::Skills + (work == Armoury::Gladiator ? order[row] : row) + 1;
    }
    bool available(unsigned id) {
        if (ActionBar::item(id)) return true;
        const unsigned w = ActionBar::owner(id);
        return ActionBar::compatible(battle.work, id) &&
            (w == battle.work ? self.level : settings.grown(w).level) >= ActionBar::skill(id).level;
    }
    void editActions(unsigned fresh) {
        notice = nullptr;
        if (section < 5) listRow = section;
        if (fresh & No) {
            if (carrying) section = origin, column = originalColumn, carrying = 0;
            else if (section >= 5) section = listRow;
            else close();
            return;
        }
        if (fresh & (Up | Down)) {
            const unsigned first = carrying ? 5 : 0, count = 8 - first;
            section = first + (section - first + (fresh & Down ? 1 : count - 1)) % count;
        }
        if (fresh & (Left | Right)) {
            if (section < 5) category = (category + (fresh & Right ? 1 : Armoury::Works)) % (Armoury::Works + 1);
            else column = (column + (fresh & Right ? 1 : 9)) % 10;
        }
        if (!(fresh & Yes)) return;
        if (battle.fighting() || battle.engaged >= 0 || battle.blow >= 0) {
            notice = "Finish the fight before changing actions.";
            return;
        }
        if (section < 5) {
            const unsigned id = library(category, section);
            if (!available(id)) { notice = "This action is unavailable."; return; }
            carrying = id, origin = listRow = section, originalColumn = column;
            unsigned pos = bar().find(id);
            if (pos == ActionBar::Size) pos = bar().find(0);
            if (pos == ActionBar::Size) pos = 0;
            section = 5 + pos / 10, column = pos % 10;
            return;
        }
        const unsigned pos = (section - 5) * 10 + column;
        const unsigned here = bar().cells[pos];
        if (!carrying && !here) return;
        if (!carrying && ActionBar::owner(here) == battle.work && bar().count(here) == 1) {
            carrying = here, origin = section, originalColumn = column;
            return;
        }
        if (!bar().put(battle.work, self.level, carrying, pos, carrying && (last & Rows))) {
            notice = here && ActionBar::owner(here) == battle.work ? "Class actions may only be moved." : "Choose another slot.";
            return;
        }
        battle.recipient = Battle::Automatic;
        slot = carrying ? pos : bar().next(pos, true);
        slide = slot % 10, tip = 0, changed = true;
        clearLights();
        notice = carrying ? "Action set." : "Action removed.";
        carrying = 0;
    }
    void drawActions() {
        window(110, 84, 1060, 560, "Actions & Traits");
        auto label = [&](int x, int y, const char *text) {
            ui.put(U::Star, x, y - 15);
            ui.text(U::Small, x + 24, y, text, Gold, Slant);
            ui.across(x, y + 9, 486, 1, 0xf0e8b890u, 0xf0e8b830u);
        };
        ui.put(badge(battle.work), 132, 94, 36, 36);
        ui.text(U::Small, 180, 119, print("%s   Level %u", self.work, self.level).c_str(), White);
        ui.right(U::Small, 1144, 119, print("Slots used    %u / 30", ActionBar::Size - bar().count(0)).c_str(), Gold);
        panel(132, 142, 486, 42);
        const bool items = category == Armoury::Works;
        ui.put(items ? U::Bag : badge(category), 149, 147, 30, 30);
        ui.centred(U::Small, 375, 170, items ? "<   Items   >" : print("<   %s   Lv. %u   >", Armoury::work(category).name,
            category == battle.work ? self.level : settings.grown(category).level).c_str(), Gold);
        for (unsigned i = 0; i < 5; ++i) {
            const unsigned id = library(category, i), at = bar().find(id);
            const auto &a = ActionBar::skill(id);
            const int y = 194 + 48 * i;
            if (!(i % 2)) ui.fill(132, y, 486, 46, 0xbfc6ff19u);
            if (section == i) {
                ui.framed(U::Row, 129, y - 1, 492, 48, 10, 10, 10, 10);
                cursor(135, y + 22);
            }
            const bool can = available(id);
            ui.put(icon(id), 152, y + 3, 40, 40, can ? ~0u : 0x707080ffu);
            ui.text(U::Small, 207, y + 30, a.name, can ? White : Grey);
            ui.right(U::Small, 501, y + 30, (items ? print("x%u", battle.kit.left[i]) : print("Lv. %u", a.level)).c_str(), Pale);
            if (at < ActionBar::Size) ui.right(U::Small, 604, y + 30, print("%u - %u", at / 10 + 1, at % 10 + 1).c_str(), Gold);
        }
        label(132, 466, "Traits");
        for (unsigned i = 0; i < 2; ++i) {
            const auto &t = Armoury::trait(battle.work, i);
            const int y = 504 + i * 36;
            ui.text(U::Small, 144, y, print("%u", t.level).c_str(), Gold);
            ui.text(U::Small, 180, y, t.name, self.level >= t.level ? White : Grey);
            ui.right(U::Small, 610, y, t.effect, self.level >= t.level ? Green : Grey);
        }
        label(660, 164, "Action Bar Layout");
        unsigned selected = carrying ? carrying : section < 5 ? library(category, section) : 0;
        for (unsigned r = 0; r < 3; ++r) {
            const int y = 188 + 50 * r;
            ui.right(U::Small, 679, y + 29, print("%u", r + 1).c_str(), Gold);
            for (unsigned c = 0; c < 10; ++c) {
                const int x = 688 + c * 46;
                const unsigned id = bar().cells[r * 10 + c];
                panel(x, y, 44, 44);
                if (id) ui.put(icon(id), x, y, 44, 44);
                if (r + 5 == section && c == column) {
                    ui.put(U::Select, x - 6, y - 8, 56, 60);
                    if (!carrying) selected = id;
                }
            }
        }
        panel(660, 350, 486, 222);
        if (selected) {
            const auto &a = ActionBar::skill(selected);
            const unsigned w = ActionBar::owner(selected);
            ui.put(icon(selected), 676, 364, 48, 48);
            ui.text(U::Small, 740, 384, a.name, White);
            if (ActionBar::item(selected)) {
                ui.text(U::Small, 740, 409, print("Medicine    x%u", battle.kit.left[ActionBar::place(selected)]).c_str(), Gold);
                ui.text(U::Small, 678, 443, print("Self     Shared recast %.0fs", a.again).c_str(), Gold);
            } else {
                ui.text(U::Small, 740, 409, print("%s   Level %u", Armoury::work(w).name, a.level).c_str(), Gold);
                ui.text(U::Small, 678, 443, print("Cast %.0fs     Recast %.0fs     %u TP     %u MP", a.mp ? a.lands / 30 : 0.f, battle.stamina.recast(a), a.tp, a.mp).c_str(), Gold);
            }
            int y = 475;
            for (const auto &line : ui.lines(U::Small, a.what, 444)) ui.text(U::Small, 678, y, line.c_str(), Pale), y += 20;
            const char *status = ActionBar::item(selected) ? "Replenished after a successful guildleve." : !ActionBar::compatible(battle.work, selected) ? "Incompatible with current class" :
                !available(selected) ? "Not yet learned" : w == battle.work ? "Class action" : "Additional action";
            ui.text(U::Small, 678, 556, status, available(selected) ? Gold : Red);
        } else ui.text(U::Small, 678, 391, "Empty slot", Grey);
        ui.text(U::Small, 142, 590, notice ? notice : carrying ? "Cross to move or swap. L2 + Cross to copy." : "Traits apply to your current class.", Gold);
        ui.put(U::Cross, 142, 605, 22, 22);
        ui.text(U::Small, 172, 622, carrying ? "Place or swap" : section < 5 ? items ? "Choose item" : "Choose action" : !selected ? "Empty" : ActionBar::item(selected) ? "Remove item" : bar().count(selected) > 1 ? "Remove copy" : ActionBar::owner(selected) == battle.work ? "Move action" : "Remove additional", White);
        ui.put(U::Circle, 390, 605, 22, 22);
        ui.text(U::Small, 420, 622, carrying ? "Cancel" : section >= 5 ? "Back to list" : "Back", White);
        ui.text(U::Small, 678, 622, section < 5 ? "Left / Right   Classes and items" : "Left / Right   Choose slot", Pale);
    }
    // Only an explicit Attack press can start a hold. Drawing, opening the bar and confirming a party member never strike on release.
    void prepare(u32 down, u32 &fresh, f32 seconds) {
        Stamina &s = battle.stamina;
        if (s.preparing < 0) return;
        if (!onBar() || !basic || target != s.preparing || !opposed() || battle.fallen || talking() || !opened.empty() ||
            (fresh & (No | Up | Down | Left | Right | Menu | Chart | Fly | Arm | Brace))) {
            s.cancel();
            fresh &= ~No; // Cancel the preparation and leave the bar open.
            return;
        }
        battle.touched = 0;
        if (battle.until(Battle::Skills) <= 0) {
            const int before = s.charge();
            s.held += seconds;
            if (s.charge() > before) battle.vibration.pulse(.05f, s.charge() == 2 ? 145 : 80, .1f);
        }
        if (!(down & Yes)) {
            const int held = s.charge();
            s.cancel();
            ask(Battle::Automatic, held);
        }
    }
    void press(u32 down, f32 seconds) {
        u32 fresh = down & ~last & ~Rows;
        const bool paging = (down & Rows) && onBar() && opened.empty() && !talking();
        for (int i = 0; i < Arrows; i++) {
            held[i] = down >> i & 1 ? held[i] + seconds : 0;
            if (held[i] > .4f && !(i < 2 && onBar() && opened.empty())) held[i] -= .07f, fresh |= 1 << i;
        }
        last = down;
        prepare(down, fresh, seconds);
        if (!fresh) return;
        if (paging && (fresh & (Up | Down)) && !(fresh & No)) {
            const u32 next = bar().page(slot, fresh & Down);
            if (next != slot) {
                slot = next, basic = false, slide = place(), tip = 0, battle.touched = 0;
                cues.play(Cues::Move);
            }
            return;
        }
        if (battle.fallen) { // He can only get up again, where one comes in.
            if (fresh & Yes && battle.down > 3) cues.play(Cues::Accept), battle.rise(), closeAll(), wish = {Wish::Back};
            return;
        }
        const bool preview = !opened.empty() && opened.back().page == Support && opened.back().at >= 4 && (fresh & (Left | Right | Yes));
        if (fresh & No) {
            if (!opened.empty() || talking() || selected(marker()) || battle.drawn || battle.recipient != Battle::Automatic)
                cues.play(!opened.empty() && opened.back().page == Main ? Cues::closing(settings.closeSound) : Cues::Back);
        }
        else if ((fresh & Menu) && !talking()) cues.play(opened.empty() ? Cues::Menu : Cues::closing(settings.closeSound));
        else if (preview) { /* The selected sound plays alone in change(). */ }
        else if (fresh & Chart) cues.play(charting() ? Cues::Back : Cues::Accept);
        else if ((fresh & Yes) && (talking() || !opened.empty() || (selected(target) && !targeting.bar && (battle.drawn ? targeting.member == Targeting::None : battle.engaged < 0)))) cues.play(Cues::Accept);
        else if ((fresh & (Up | Down | Left | Right)) && (!opened.empty() || (talking() && choosing()) || (onBar() && (fresh & (Left | Right))))) cues.play(Cues::Move);
        if (talking()) {
            const bool all = talk.shown >= letters();
            if (choosing()) {
                if (fresh & Yes) flash = 0;
                if (fresh & (Up | Down)) talk.at = (talk.at + (fresh & Down ? 1 : questions() - 1)) % questions();
                if (fresh & No) talk.asks = false, speak(answer(questions() - 1));
                else if (fresh & Yes && talk.clerk && talk.at == 0 && battle.leve.state == Leve::None) end(), open(Leves);
                else if (fresh & Yes) { if (talk.at == questions() - 1) talk.asks = false; speak(answer(talk.at)); }
            } else if (fresh & (Yes | No)) {
                if (!all) talk.shown = 1e6f;
                else if (talk.page + 1 < talk.pages.size()) turnTo(talk.page + 1);
                else end();
            }
            return;
        }
        if (fresh & Hide) hidden = !hidden;
        if (!opened.empty()) {
            const Page page = opened.back().page;
            if (fresh & Menu) { closeAll(); return; }
            if (page == Actions) return editActions(fresh);
            if (fresh & No) return close();
            if (page == Attributes || page == Map) { if (fresh & (Yes | (page == Map ? u32(Chart) : 0u))) close(); return; }
            const s32 n = rows(page).size(), extra = page == Main && there(target) && walking ? 1 : 0; // The first one is what can be done with the target.
            s32 &at = opened.back().at;
            if (!n) return;
            at = std::max(-extra, std::min(at, n - 1));
            if (page == Gear) {
                // Head and feet join the two columns at the top and bottom.
                static const int across[Pieces] = {1, 0, 2, 4, 3, 6, 5, 7};
                static const int above[Pieces] = {2, 2, 7, 0, 1, 3, 4, 5};
                static const int below[Pieces] = {3, 4, 0, 5, 6, 7, 7, 2};
                if (fresh & (Left | Right)) at = at == 2 ? (fresh & Left ? 0 : 1) : at == 7 ? (fresh & Left ? 5 : 6) : across[at];
                if (fresh & Up) at = above[at];
                if (fresh & Down) at = below[at];
                if (fresh & Yes) choose(page, at);
                return;
            }
            if (fresh & Up) at = at <= -extra ? n - 1 : at - 1;
            if (fresh & Down) at = at >= n - 1 ? -extra : at + 1;
            if (fresh & Yes) { if (at < 0) meet(); else choose(page, at); }
            else if (fresh & (Left | Right)) change(page, at, fresh & Right ? 1 : -1);
            return;
        }
        if (fresh & (Menu | Chart | Fly)) restore();
        if (fresh & Menu) return hidden = false, open(Main, there(target) && walking ? -1 : 0);
        if (fresh & Chart && ui.chart.at) return hidden = false, choose(Main, 7);
        if (fresh & Fly) { wish = {Wish::Land}; return; }
        if (!walking) { if (fresh & Yes && ::map.head.spots) spot = (spot + 1) % ::map.head.spots, wish = {Wish::Go, spot}; return; }
        if (fresh & No) {
            if (targeting.member != Targeting::None || battle.recipient != Battle::Automatic) restore();
            else if (wanted.left > 0) wanted = {};
            else if (targeting.bar) targeting.bar = false;
            else if (selected(target) || battle.foe()) letGo();
            else if (battle.drawn && !battle.fighting()) battle.draw(false);
            return;
        }
        if ((fresh & Brace) && settings.stamina && battle.drawn && battle.recipient == Battle::Automatic) {
            if (battle.askGuard()) wanted = {};
            else cues.play(Cues::Refused);
            return;
        }
        if (fresh & Lock) {
            if (battle.recipient == Battle::Automatic && targeting.member == Targeting::None) {
                if (target == Targeting::None) aimAt(attacker(), false);
                if (there(target) && !dead(target)) targeting.toggle(target);
            }
            return;
        }
        if (fresh & Arm) {
            if (!battle.can()) return say(unarmed(), Told);
            restore();
            battle.draw(!battle.drawn);
            // With it in hand only an enemy, his companion and he himself are of use.
            if (battle.drawn && there(target) && !beast(target) && target != battle.ally.who) letGo();
            targeting.bar = battle.drawn && selected(target); // With nobody chosen he looks for somebody first.
            return;
        }
        const int mate = battle.ally.with && battle.friend_() ? battle.ally.who : Targeting::None;
        if (battle.drawn || targeting.bar) return fight(fresh, mate);
        if (fresh & (Up | Down)) {
            targeting.browse(target, mate, fresh & Down);
            cues.play(Cues::Target);
            return;
        }
        if (fresh & (Left | Right)) {
            targeting.member = Targeting::None;
            return aim(fresh & Right ? 1 : -1);
        }
        if (!(fresh & Yes)) return;
        if (targeting.member != Targeting::None) {
            settle(mate);
            if (!friendly(target)) return;
        }
        // His party gets the bar and not a talk, or it takes too long to cure them. The first row of the menu still talks to her.
        if (friendly(target)) {
            if (!battle.can()) return say(unarmed(), Told);
            targeting.bar = true;
        } else if (there(target)) meet();
        else aim(0);
    }
    // With his weapon drawn the bar is open or closed, and closed it is gone. Then left and right go through the enemies, and cross opens it on the
    // one that is chosen. While it is open they go along it and cross acts. Up and down mark one of his party either way, and cross
    // makes the marked one the target. Only Cure needs no target first: it goes to whoever is marked, or asks.
    void fight(u32 fresh, int mate) {
        battle.touched = 0;
        const u32 rules = basic ? 0 : battle.skill(action(slot)).rules;
        const auto choose = [&](bool hers) { battle.recipient = hers ? Battle::Companion : Battle::Myself, cues.play(Cues::Target); };
        if (battle.recipient != Battle::Automatic) { // Until he has answered all four arrows belong to that.
            if (fresh & Yes) ask(battle.recipient);
            else if (fresh & (Up | Down | Left | Right)) choose(mate >= 0 && battle.recipient == Battle::Myself);
        } else if (fresh & (Up | Down)) targeting.browse(target, mate, fresh & Down), cues.play(Cues::Target);
        else if (fresh & (Left | Right)) {
            if (targeting.bar) return moveAction(fresh & Right);
            targeting.member = Targeting::None, aim(fresh & Right ? 1 : -1);
        } else if (!(fresh & Yes)) return;
        else if (targeting.bar && rules & Armoury::Medicine) {
            // Medicines always go to the player. A party highlight must not take this press or change the enemy.
            targeting.member = Targeting::None;
            ask();
        } else if (targeting.bar && rules & Armoury::Heal) {
            const s32 who = marker();
            if (battle.castingCure() || wanted.left > 0) cues.play(Cues::Refused);
            else if (friendly(who) || mate < 0) {
                ask(who != Targeting::Self && mate >= 0 ? Battle::Companion : Battle::Myself);
                if (battle.castingCure() || wanted.left > 0) targeting.member = Targeting::None;
            } else choose(battle.cureAlly()); // Whoever needs it more stands first.
        } else if (targeting.member != Targeting::None) settle(mate), targeting.bar = true, tip = 0;
        else if (!targeting.bar) {
            targeting.bar = true, tip = 0;
            if (opposed()) { if (!settings.stamina || battle.foe()) battle.engage(Battle::of(target)); } // The fight goes with him, and without stamina his own blows begin.
            else if (!friendly(target)) { aim(0); if (!opposed()) cues.play(Cues::Accept); }
        } else if (rules & Armoury::Alone) ask();
        else {
            if (friendly(target) && (!battle.drawn || !back())) {
                if (!onward()) say(target == Targeting::Self ? "You cannot attack yourself." : print("You cannot attack %s.", Battle::Ally::first()), Told), cues.play(Cues::Refused);
                return;
            }
            if (!opposed()) { // The first press only marks it, so that nobody strikes what he has not seen.
                aim(0);
                if (!opposed()) say("You have no target.", Told), cues.play(Cues::Refused);
            } else if (!settings.stamina && battle.engaged != Battle::of(target)) battle.engage(Battle::of(target));
            else if (basic && settings.stamina) wanted = {}, battle.stamina.preparing = target;
            else ask();
        }
    }
    const char *unarmed() const { return battle.armed ? "You have no weapon." : "You carry no weapon. Put one on under Gear."; }
    void meet() {
        if (beast(target)) {
            if (!battle.can()) return say(unarmed(), Told);
            closeAll();
            battle.engage(Battle::of(target)), targeting.bar = battle.drawn;
            return;
        }
        if (away(target) > Reach) return say(std::string(called(target)) + " is too far away.", Told);
        begin(target);
    }

    // ---- What it looks like ----

    static bool onScreen(const Person &p, f32 &x, f32 &y, f32 &deep, bool above = false) { // Over his head. deep: as the depth of the picture has it, a little nearer
        const f32 at[3] = {p.at[0], p.at[1] + p.lift + p.body->tall * p.size + .2f, p.at[2]};
        f32 c[4];
        for (int a = 0; a < 4; a++) c[a] = dot(camera.row[a], at) + camera.row[a][3];
        if (c[3] < .5f) return false;
        x = 640 + 640 * c[0] / c[3], y = 360 - 360 * c[1] / c[3];
        const f32 d = c[3] - fminf(.4f, c[3] * .1f), n = .1f, f = 6000;
        deep = (f + n) / (f - n) - 2 * f * n / (f - n) / d;
        return x > -80 && x < 1360 && (above || y > -20) && y < 740;
    }
    void thin(f32 x, f32 y, f32 w, f32 share, Colour c, f32 much = 1) { // A line that says how much there is
        ui.fill(x - 1, y - 1, w + 2, 5, faded(0x101014d0u, much));
        ui.fill(x, y, w * share, 3, faded(c, much));
    }
    static f32 soft(f32 t) { t = fmaxf(0, fminf(1, t)); return 1 - (1 - t) * (1 - t) * (1 - t); } // Fast at first, and then it settles
    // The light round the flames of lamps, which is there whether or not the rest is hidden. The nearest ones, and none in broad daylight.
    void flames() {
        struct Glow { f32 x, y, z, size, much; };
        lamps.burn(sky ? sky.hour : 12);
        if (lamps.much < .01f) return;
        std::vector<Glow> all;
        for (u32 i = 0; i < lamps.flames.size(); i++) {
            const Lamps::Flame &l = lamps.flames[i];
            const f32 d[3] = {l.at[0] - camera.eye[0], l.at[1] - camera.eye[1], l.at[2] - camera.eye[2]}, w = dot(d, camera.forward);
            if (w < .5f || w > 150) continue;
            const f32 x = 640 + 640 * camera.across * dot(d, camera.right) / w, y = 360 - 360 * camera.tall * dot(d, camera.up) / w, size = fabsf(l.size) * 360 * camera.tall / w * .5f + 1.5f, burns = lamps.of(l);
            if (burns < .01f || x < -size || x > 1280 + size || y < -size || y > 720 + size) continue;
            const f32 near = w - fminf(.5f, w * .2f), n = .1f, f = 6000, waver = 1 + .07f * sinf(clock * 9 + i * 2.4f) * sinf(clock * 5.3f + i);
            all.push_back({x, y, (f + n) / (f - n) - 2 * f * n / (f - n) / near, size * waver, burns * waver * (1 - w / 150) * fminf(1, w / 1.5f)});
        }
        std::sort(all.begin(), all.end(), [](const Glow &a, const Glow &b) { return a.size > b.size; });
        if (all.size() > 90) all.resize(90);
        for (size_t i = all.size(); i--;) ui.glowing(all[i].x, all[i].y, all[i].z, all[i].size, faded(0xffb45cffu, .8f * all[i].much)), ui.glowing(all[i].x, all[i].y, all[i].z, all[i].size * .42f, faded(0xfff0c8ffu, .85f * all[i].much));
    }
    // The ring closes when a guard can last until contact. Keep the shield bright through that window.
    void plates() {
        plate.resize(crowd.people.size());
        std::vector<bool> there_(plate.size());
        for (size_t k = seen.size(); k--;) { // The nearest one last
            const Seen &s = seen[k];
            const bool him = s.p == &hero;
            if (s.p->holder) continue; // That is a weapon.
            const s32 i = him ? Targeting::Self : s32(s.p - crowd.people.data());
            const bool wild = !him && beast(i);
            if (wild && dead(i)) continue;
            f32 x, y, z;
            const f32 far = him ? 0 : s.away;
            if (far > Sight + 6 || !onScreen(*s.p, x, y, z, wild) || (x > 900 && !opened.empty())) continue;
            if (wild) {
                const Battle::Foe &f = battle.foes[Battle::of(i)];
                ui.deepness = i == target ? 0 : z;
                const bool preparing = f.state == Battle::Angry && f.bite >= 0 && f.move.name && !f.hit && s.p->busy(f.bite);
                if (y <= -20) { ui.deepness = 0; continue; }
                if (hunt(i) && !settings.names && i != target) {
                    const f32 lift = preparing ? 62 : 22;
                    ui.put(U::Leve, x - 9, y - lift, 18, 18, faded(~0u, s.p->shown));
                } // Otherwise it stands beside the name.
                if (preparing) {
                    ui.centred(U::Small, x, y - 27, f.move.name, 0xffb45cffu, Slant, 1);
                    thin(x - 36, y - 24, 72, fminf(1, s.p->into() / f.move.contact), 0xff6238ffu);
                }
                ui.deepness = 0;
            }
            if (!settings.names && i != marker() && i != target) continue;
            if (!him) there_[i] = true, plate[i] = fminf(1, plate[i] + step / .3f); // They come and go softly.
            const f32 much = fminf(1, (Sight + 6 - far) / 6) * (i == target || !talking() ? 1 : .35f) * (him ? 1 : plate[i]);
            const char *name = him ? self.name : called(i);
            const Battle::Foe *foe = wild ? &battle.foes[Battle::of(i)] : nullptr;
            char label[64];
            if (foe) {
                snprintf(label, sizeof label, "%s%sLv.%u  %s", Battle::aggressive(*foe) ? "! " : "",
                         Battle::kind(foe->kind).boss ? "Boss " : "", foe->level, name);
                name = label;
            }
            const bool mate = !him && part(i) == Crowd::Friend, signed_ = him || wild ? battle.leve.state == Leve::Running && (him || Battle::marked(*foe)) : part(i) == Crowd::Clerk;
            const Colour own = him ? White : mate ? 0xa4dcffffu : wild ? foe->state == Battle::Angry ? (settings.alphaHud ? Red : Foul) : Beast : Green;
            ui.deepness = i == target ? 0 : z, ui.grown = fmaxf(.62f, fminf(1, 1.12f - far * .022f));
            const U::Size size = ui.grown > .92f ? U::Middle : U::Small;
            ui.grown = size == U::Middle ? 1 : fminf(1, ui.grown * 1.19f);
            if (i == target) ui.grown *= 1 + .22f * (1 - soft(aimed_ / .25f)); // It jumps when he is aimed at.
            x = floorf(x + .5f), y = floorf(y);
            const f32 gap = settings.alphaHud ? 0 : 1;
            ui.centred(size, x, y - (him ? 7 : 0), name, faded(i == target && !him && !wild ? 0xb4ffc4ffu : own, much), Slant, gap);
            if (signed_) { const f32 s = 17 * ui.grown; ui.put(U::Leve, x - ui.wide(size, name, gap) * .5f - s - 5, y - (him ? 7 : 0) - s + 3, s, s, faded(~0u, much)); }
            // In the alpha the names stand alone. HP is already beside the target and the party.
            if (settings.alphaHud) { ui.deepness = 0, ui.grown = 1; continue; }
            if (mate) thin(x - 38, y + 7, 76, f32(battle.ally.hp) / battle.ally.most, 0xf0a4acffu, much);
            if (him) thin(x - 38, y, 76, f32(self.hp) / self.mostHp, 0xf0a4acffu, much);
            if (wild && (i == target || foe->hp < foe->most || foe->state == Battle::Angry)) thin(x - 34, y + 7, 68, f32(foe->hp) / foe->most, 0xe85a64ffu, much);
            ui.deepness = 0, ui.grown = 1;
        }
        for (size_t i = 0; i < plate.size(); i++) if (!there_[i]) plate[i] = fmaxf(0, plate[i] - step / .2f);
    }

    void aimedAt() {
        shine.who = nullptr;
        const int who = marker();
        if (!selected(who)) return;
        const Person &p = who == Targeting::Self ? hero : crowd.people[who];
        shine.who = &p;
        // Start a fresh pulse on selection. Engaging or locking the same beast keeps its rhythm.
        const bool wild = beast(who);
        const f32 beat = .5f + .5f * sinf((wild ? aimed_ : clock) * 7), first = expf(-fabsf(aimed_ - .2f) * 6);
        const f32 calm = talking() ? 1 - soft(talk.age / .22f) : 1;
        if (wild) {
            shine.all = (.04f + .17f * beat + .14f * first) * calm;
            shine.edge = (.21f + .44f * beat + .32f * first) * calm;
            shine.halo = (.14f + .48f * beat + .32f * first) * calm;
        } else {
            shine.all = (.05f + .12f * beat + .4f * first) * calm;
            shine.edge = (.32f + .36f * beat + first) * calm;
            shine.halo = (.18f + .32f * beat + first) * calm;
        }
        f32 at[3], q[4];
        chest(p, at);
        for (int a = 0; a < 4; a++) q[a] = dot(camera.row[a], at) + camera.row[a][3];
        if (q[3] < .5f || calm <= 0 || !walking) return;
        const f32 sx = 640 + 640 * q[0] / q[3], sy = 360 - 360 * q[1] / q[3];
        const f32 size = fmaxf(18, fminf(92, 360 * camera.tall * p.body->tall * p.size * .39f / q[3]));
        // Keep the turning crescents for selection. Only a camera lock draws the points in.
        const f32 in = soft(aimed_ / .16f) * calm;
        const f32 lock = who == target ? darts.amount : 0;
        const f32 points = in * lock;
        const f32 crescents = in * (1 - lock) * (1 - lock);
        for (int i = 0; i < 3; i++) {
            const f32 angle = 3.1415927f + i * 2.0943951f;
            if (crescents > 0) {
                const f32 a = angle + 4.2f * aimed_, d = size * (1.6f - .6f * in);
                const f32 x = sx + sinf(a) * d, y = sy - cosf(a) * d;
                ui.turned(U::Horn, x, y, a - 3.1415927f, d / 22, faded(~0u, crescents));
                ui.turned(U::Horn, x, y, a - 3.1415927f, d / 22, faded(~0u, crescents * .8f));
            }
            if (points > 0) {
                const f32 d = size * (1.02f + .08f * beat + .64f * (1 - lock) * (1 - lock));
                const f32 x = sx + sinf(angle) * d, y = sy - cosf(angle) * d;
                ui.turned(U::Dart, x, y, angle + 3.1415927f, 1.25f, faded(0xff9838ffu, points));
                ui.turned(U::Dart, x, y, angle + 3.1415927f, .92f, faded(~0u, points));
            }
        }
    }
    void gauge(f32 x, f32 y, const char *name, U::Sprite fill, U::Sprite flow, u32 value, f32 share) {
        share *= soft(full);
        const f32 w = 152;
        ui.put(U::Swoosh, x + 8, y + 7, 126, 20);
        ui.framed(U::Gauge, x, y, w, 12, 10, 0, 10, 0);
        if (fill == U::Hp && health.high * soft(full) > share + .001f)
            ui.fill(x + 9 + (w - 18) * share, y + 3, (w - 18) * (health.high * soft(full) - share), 6, 0xffca80e0u);
        if (share > 0) ui.put(fill, x + 9, y + 3, (w - 18) * share, 6), ui.flowing(flow, x + 9, y + 3, (w - 18) * share, 6, 1 - fmodf(clock * .22f, 1), 0xffffff90u);
        ui.text(U::Small, x + 16, y + 21, name, 0xe2cf8effu, Slant, 1);
        ui.right(U::Middle, x + w - 8, y + 24, print("%u", value).c_str(), White, Slant, 1);
    }
    #include "alpha.h"
    void about() {
        if (settings.alphaHud) return alphaVitals();
        gauge(468, 655, "HP", U::Hp, U::HpFlow, self.hp, f32(self.hp) / self.mostHp), gauge(618, 655, "MP", U::Mp, U::MpFlow, self.mp, f32(self.mp) / Battle::MaxMp), gauge(768, 655, "TP", U::Tp, U::TpFlow, self.tp, f32(self.tp) / self.mostTp);
        ui.put(badge(battle.work), 456, 685);
        ui.text(U::Small, 492, 696, print("%s Level: %u", self.work, self.level).c_str(), White);
        ui.fill(490, 701, 432, 6, 0x0c1014d8u), ui.fill(492, 703, 428, 2, 0x34444cffu), ui.fill(492, 703, 428 * soft(full * .8f) * self.exp / self.next, 2, 0x9adcf0ffu, 0x62a8ccffu);
        ui.centred(U::Small, 706, 715, print("Next %u/%u", self.exp, self.next).c_str(), White, Slant);
    }
    void panel(f32 x, f32 y, f32 w, f32 h) { // Dark, and one sees through it
        ui.fill(x, y, w, h, 0x0a0a0c98u, 0x060608b0u);
        ui.fill(x + 3, y + 3, w - 6, 1, 0x9a9aa048u), ui.fill(x + 3, y + h - 4, w - 6, 1, 0x9a9aa048u), ui.fill(x + 3, y + 4, 1, h - 8, 0x9a9aa048u), ui.fill(x + w - 4, y + 4, 1, h - 8, 0x9a9aa048u);
    }
    void written() { // The log, on the left below
        if (settings.alphaHud) return alphaLog();
        if (!gearOpen()) ui.way.down = -88; // Keep Say and the frame above the L2 row number.
        panel(30, 450, 402, 226);
        ui.across(36, 456, 74, 19, 0x6c6c72a0u, 0x50505640u), ui.text(U::Small, 47, 470, "General", White, Slant);
        ui.fill(36, 650, 390, 18, 0x54545a90u, 0x2c2c3090u), ui.text(U::Small, 42, 663, "Say", White, Slant);
        // New lines come in from the left, and the others roll up to make room.
        const u32 many = 9;
        const f32 first = log.size() > many ? log.size() - many : 0;
        rolled = first - rolled > 12 ? first : rolled + (first - rolled) * fminf(1, step * 12);
        for (u32 i = u32(rolled); i < log.size(); i++) {
            const f32 in = soft((clock - log[i].born) / .3f), y = 494 + 18 * (i - rolled), much = in * fmaxf(0, 1 - fmaxf(0, rolled - i) * 1.5f) * fmaxf(0, fminf(1, (650 - y) / 6));
            if (much > .01f) ui.text(U::Small, 44 + log[i].in - 12 * (1 - in), y, log[i].text.c_str(), faded(log[i].colour, much));
        }
        ui.way = {};
    }
    void guild() { // The guildleve that runs, on the left above: its plate, how much time there is, and what is still to do
        const Leve &l = battle.leve;
        if (l.state != Leve::Running) return;
        const f32 in = soft((l.since - .4f) / .5f), x = 30, y = 36;
        ui.way.much = in, ui.way.right = -60 * (1 - in);
        if (settings.alphaHud) return alphaLeve(l);
        ui.across(x + 20, y + 4, 330, 66, 0x08080c90u, 0x08080c00u);
        ui.put(U::Plaque, x, y);
        ui.put(U::Star, x + 54, y + 1), ui.text(U::Small, x + 72, y + 13, l.is().title, Gold, Slant, 1);
        ui.text(U::Small, x + 56, y + 31, l.is().task, 0xf4a860ffu);
        const u32 left = u32(ceilf(l.left));
        ui.put(U::Clock, x + 54, y + 35, 18, 18), ui.text(U::Small, x + 76, y + 49, print("%u:%02u", left / 60, left % 60).c_str(), left < 60 ? Red : White, Slant, 1);
        ui.put(U::Lance, x + 54, y + 53, 18, 18), ui.text(U::Small, x + 76, y + 67, Battle::kind(l.is().kind).name, White), ui.right(U::Small, x + 262, y + 67, print("%u/%u", l.done, l.is().goal).c_str(), White, Slant, 1);
        thin(x + 76, y + 73, 186, f32(l.done) / l.is().goal, 0xf0c060ffu);
        ui.way = {};
    }
    // The light where a guildleve has begun, and the plate over his head. At the end it stands there until the reward is taken.
    void light() {
        const Leve &l = battle.leve;
        const f32 stays = l.state == Leve::Won ? fminf(1, battle.lit / .5f) : l.state == Leve::Running && l.since < 2.4f ? fminf(1, fminf(l.since / .3f, (2.4f - l.since) / .8f)) : 0;
        if (stays <= 0 || people.away) return;
        for (int k = 0; k < 3; k++) {
            const f32 half = (k == 0 ? .7f : k == 1 ? .4f : .14f) * (1 + .06f * sinf(clock * 3 + k)), tall = k == 2 ? 9 : 7;
            const Colour c = faded(k == 2 ? 0xc8ecffffu : 0x3c8cffffu, stays * (k == 2 ? .55f : .3f));
            f32 q[3][3][3]; // Above, a little over the ground, and on it. It fades out at both ends.
            bool there_ = true;
            for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) {
                const f32 at[3] = {battle.node[0] + camera.right[0] * half * (i - 1), battle.node[1] + (j == 0 ? tall : j == 1 ? .7f : 0), battle.node[2] + camera.right[2] * half * (i - 1)};
                there_ = there_ && inWorld(at, q[i][j][0], q[i][j][1], q[i][j][2]);
            }
            if (!there_) return;
            for (int i = 0; i < 2; i++) for (int row = 0; row < 2; row++) {
                f32 p[4][3];
                Colour of[4];
                for (int j = 0; j < 4; j++) { const int k = i ? 2 - (j & 1) : j & 1, down = row + (j >> 1); memcpy(p[j], q[k][down], 12), of[j] = k == 1 && down == 1 ? c : faded(c, 0); } // The right half is the left one mirrored, or its foot leans.
                ui.lit(p, of);
            }
        }
        if (l.state != Leve::Running || hidden) return;
        const f32 over[3] = {hero.at[0], hero.at[1] + hero.body->tall * hero.size + .75f, hero.at[2]};
        f32 x, y, z;
        if (!inWorld(over, x, y, z)) return;
        const f32 s = .5f * (.7f + .3f * soft(l.since / .35f)), w = 109 * s, h = 170 * s;
        ui.disc(x, y, 80, 60, faded(0xffe8a0ffu, .35f * stays));
        ui.put(U::Plate, x - w / 2, y - h / 2 - 8 * soft(l.since / 2.4f), w, h, faded(~0u, stays));
    }
    void ended() { // How it went, where the name of a place stands otherwise
        const Leve &l = battle.leve;
        if (l.state != Leve::Won && l.state != Leve::Lost) return;
        const f32 much = fminf(1, fminf(l.since / .4f, (3.6f - l.since) / .6f)), out = soft(l.since / .9f);
        if (much <= 0) return;
        const std::string s = print(l.state == Leve::Won ? "\"%s\" complete!" : "\"%s\" has failed", l.is().title);
        const f32 w = ui.wide(U::Large, s.c_str(), 1) + 120;
        ui.framed(U::Soft, 640 - w / 2 - 40, 112, w + 80, 92, 60, 30, 60, 30, faded(0xffffffb0u, much));
        ui.centred(U::Large, 640, 166, s.c_str(), faded(l.state == Leve::Won ? 0xffe9a8ffu : 0xd8b0b0ffu, much), Slant, 1);
        ui.across(640 - w / 2 * out, 180, w / 2 * out, 1, faded(Gold, 0), faded(Gold, much)), ui.across(640, 180, w / 2 * out, 1, faded(Gold, much), faded(Gold, 0));
    }
    void mates() {
        if (settings.alphaHud) return; // Both are already beside their gauges.
        const Person *p = battle.friend_();
        if (!walking || people.away) return;
        if (!p || !battle.ally.with) {
            if (targeting.member == Targeting::Self) ui.right(U::Small, 1240, 576, "Self", Gold, Slant);
            else if (battle.recipient != Battle::Automatic)
                ui.right(U::Small, 1240, 576, battle.recipient == Battle::Myself ? "Self" : "Unavailable", battle.recipient == Battle::Myself ? Gold : Red, Slant);
            return;
        }
        const struct { const char *name; s32 hp, most, mp; bool down; } all[] = {{self.name, self.hp, self.mostHp, self.mp, battle.fallen}, {Battle::Ally::name(), battle.ally.hp, battle.ally.most, battle.ally.mp, battle.ally.fallen}};
        ui.across(996, 556, 258, 90, 0x08080c20u, 0x08080ca0u);
        for (int i = 0; i < 2; i++) {
            const f32 b = 576 + 42 * i;
            if (battle.recipient != Battle::Automatic || battle.castingCure()) {
                if (i == int(battle.cureAlly())) ui.right(U::Small, 1240, b, "Cure", i && !battle.canCureAlly() ? Red : Gold, Slant);
            } else if (targeting.member == (i ? battle.ally.who : Targeting::Self))
                ui.right(U::Small, 1240, b, "Confirm", Gold, Slant);
            else if (target == (i ? battle.ally.who : Targeting::Self))
                ui.right(U::Small, 1240, b, "Target", Gold, Slant);
            ui.text(U::Small, 1010, b, all[i].name, all[i].down ? Red : White, Slant, 1);
            thin(1010, b + 8, 120, f32(all[i].hp) / all[i].most, 0xf0a4acffu), thin(1144, b + 8, 96, 1, 0x9cc4f4ffu);
            ui.right(U::Small, 1130, b + 25, print("%d", all[i].hp).c_str(), Pale, Slant), ui.right(U::Small, 1240, b + 25, print("%d", all[i].mp).c_str(), Pale, Slant);
        }
    }
    // Where the beasts of a guildleve are, on a map: a yellow circle of r points around (x, y). What lies outside of a second circle, that of the round map, is cut off.
    void zone(f32 x, f32 y, f32 r, f32 mx = 0, f32 my = 0, f32 mr = 0) {
        enum { Parts = 48 };
        const f32 dx = x - mx, dy = y - my, d = sqrtf(dx * dx + dy * dy);
        f32 ox = x, oy = y; // From here one sees all of the rim. It is in both circles.
        if (mr > 0 && d > .01f) { const f32 a = fmaxf(-mr, d - r), b = fminf(mr, d + r); if (a >= b) return; ox = mx + dx / d * (a + b) * .5f, oy = my + dy / d * (a + b) * .5f; }
        auto out = [&](f32 cx, f32 cy, f32 cr, f32 s, f32 c) { const f32 px = ox - cx, py = oy - cy, m = px * s + py * c; return -m + sqrtf(fmaxf(0, m * m - px * px - py * py + cr * cr)); };
        f32 at[2][2][2], last = 0;
        for (int i = 0; i <= Parts; i++) {
            const f32 a = i * 6.2831853f / Parts, s = sinf(a), c = cosf(a), own = out(x, y, r, s, c), edge = mr > 0 ? out(mx, my, mr, s, c) : 1e9f, far = fminf(own, edge), rim = own <= edge ? 1 : 0;
            for (int k = 0; k < 2; k++) { const f32 l = k ? fmaxf(0, far - 2.5f) : far; at[1][k][0] = ox + s * l, at[1][k][1] = oy + c * l; }
            if (i) {
                ui.bent({{ox, oy}, {at[0][0][0], at[0][0][1]}, {at[1][0][0], at[1][0][1]}, {at[1][0][0], at[1][0][1]}}, {0xffe03838u, 0xffe03858u, 0xffe03858u, 0xffe03858u});
                ui.bent({{at[0][0][0], at[0][0][1]}, {at[1][0][0], at[1][0][1]}, {at[0][1][0], at[0][1][1]}, {at[1][1][0], at[1][1][1]}}, {faded(0xffec70e0u, last), faded(0xffec70e0u, rim), faded(0xffd830a0u, last), faded(0xffd830a0u, rim)});
            }
            memcpy(at[0], at[1], sizeof at[0]), last = rim;
        }
    }
    bool hunt(s32 i) const {
        return battle.leve.state == Leve::Running && beast(i) && !dead(i) && Battle::marked(battle.foes[Battle::of(i)]);
    }
    // What a guildleve is after, as in the recording at 330 s: a red dot that stays, and a ring that closes in on it, faint at first, every
    // .456 seconds. From 27 points across to 9. Of the picture of the ring 17 of 20 points are seen.
    void beacon(f32 x, f32 y, bool selected) {
        const f32 t = fmodf(clock / .456f, 1), ring = (27 - 18 * t) * (20 / 17.f), dot = selected ? 13 : 10;
        ui.put(U::Ring, x - ring / 2, y - ring / 2, ring, ring, faded(~0u, t));
        ui.put(U::Mark, x - dot / 2, y - dot / 2, dot, dot);
    }
    void around() { // The round map, on the right above
        const f32 x = settings.alphaHud ? 1124 : 1150, y = settings.alphaHud ? 132 : 172, r = 98, scale = .5f, *me = walking ? hero.at : camera.eye, facing = walking ? hero.yaw : camera.yaw;
        ui.disc(x, y, r + 5, 22, 0x00000070u);
        if (ui.chart.at) ui.round(x, y, r, 26, 0xfffffff0u, true, me[0], me[2], scale);
        const Leve::Plate &leve = battle.leve.is();
        const bool runs = battle.here == leve.map && (battle.leve.state == Leve::Taken || battle.leve.state == Leve::Running);
        const f32 lx = (leve.x - me[0]) / scale, ly = (leve.z - me[2]) / scale, far = sqrtf(lx * lx + ly * ly);
        if (runs) zone(x + lx, y + ly, leve.around / scale, x, y, r - 10);
        auto turned = [](f32 yaw) { return 3.1415927f - yaw; }; // North is up, and at yaw 0 one looks south.
        ui.view(x, y, turned(camera.yaw), .62f, 70, 0xffffffc0u);
        if (!people.away) for (u32 i = 0; i < crowd.people.size(); i++) {
            const Person &p = crowd.people[i];
            if (p.shown < .01f) continue;
            const f32 dx = (p.at[0] - me[0]) / scale, dy = (p.at[2] - me[2]) / scale, d = sqrtf(dx * dx + dy * dy);
            if (hunt(i)) {
                const f32 k = d > r - 12 ? (r - 12) / d : 1;
                beacon(x + dx*k, y + dy*k, s32(i) == target);
            } else if (!dead(i) && d < r - 14) {
                const f32 s = s32(i) == target ? 9 : 7;
                const Colour c = s32(i) == target ? 0xffffa0ffu : beast(i) ? 0xff8060ffu : part(i) == Crowd::Friend ? 0x9cd8ffffu : 0x68f08cffu;
                if (settings.alphaHud && beast(i)) ui.put(U::Mark, x + dx - s/2, y + dy - s/2, s, s, faded(~0u, (r - 14 - d) / 12));
                else ui.put(U::Dot, x + dx - s/2, y + dy - s/2, s, s, faded(c, (r - 14 - d) / 12));
                if (part(i) == Crowd::Clerk) ui.put(U::Leve, x + dx - 7, y + dy - 7, 14, 14);
            }
        }
        ui.turned(U::Me, x, y, turned(facing));
        if (runs && far * scale >= leve.around + 8) { const f32 k = fminf(1, (r - 10) / far); ui.put(U::Leve, x + lx * k - 9, y + ly * k - 9, 18, 18); }
        ui.centred(U::Middle, x, y - r + 12, "N", 0xc8503cffu, Slant);
        if (!sky || settings.alphaHud) return;
        const bool day = sky.hour >= 6 && sky.hour < 18;
        ui.put(U::Moon, 1146, 34, faded(~0u, day ? .45f : 1)), ui.put(U::Sun, 1174, 34, faded(~0u, day ? 1 : .35f));
        ui.text(U::Small, 1206, 45, ::map.head.open ? weather(sky.weather).c_str() : "", White, Slant);
        ui.text(U::Small, 1206, 61, print("%02d:%02d", int(sky.hour), int(sky.hour * 60) % 60).c_str(), White, Slant, 1);
    }
    void aimed() {
        if (settings.alphaHud && (selected(target) || targeting.member != Targeting::None)) {
            const f32 in = targeting.member == Targeting::None ? soft(aimed_ / .25f) : 1;
            ui.way.much = in, ui.way.right = 70 * (1 - in);
            return alphaTarget();
        }
        if (targeting.member != Targeting::None) {
            const bool myself = targeting.member == Targeting::Self;
            ui.put(U::Swoosh, 1052, 456, 226, 18);
            ui.text(U::Middle, 1080, 450, myself ? self.name : Battle::Ally::name(), Green, Slant, 1);
            ui.text(U::Small, 1080, 474, "Confirm", Gold, Slant);
            return;
        }
        if (target == Targeting::Self && selected(target)) {
            ui.put(U::Swoosh, 1052, 456, 226, 18);
            ui.text(U::Middle, 1080, 450, self.name, Green, Slant, 1);
            thin(1080, 458, 174, f32(self.hp) / self.mostHp, 0xf0a4acffu, 1);
            ui.text(U::Small, 1080, 480, "Self", Pale, Slant);
            return;
        }
        if (!there(target)) return;
        const f32 in = soft(aimed_ / .25f);
        ui.way.much = in, ui.way.right = 70 * (1 - in);
        if (beast(target)) {
            const Battle::Foe &f = battle.foes[Battle::of(target)];
            const bool near = battle.gap(f) <= Battle::Reach;
            if (striking > 0) ui.put(U::Hostile, 978, 416, 278, 31);
            ui.put(U::Swoosh, 957, 445, 298, 18);
            ui.across(980, 446, 278, 1, 0xe8e8e8ffu, 0xe8e8e820u);
            const f32 full_ = f32(f.hp) / f.most;
            ui.text(U::Middle, 1012, 441, called(target), f.state == Battle::Angry ? Foul : Beast, Slant, 1);
            ui.framed(U::Gauge, 972, 448, 230, 12, 10, 0, 10, 0);
            if (full_ > 0) ui.put(U::Hp, 981, 451, 212 * full_, 6);
            if (enemy.high > full_ + .001f) ui.fill(981 + 212 * full_, 451, 212 * (enemy.high - full_), 6, 0xffca80ffu);
            if (striking > 0) {
                ui.put(near ? U::Ready : U::Distant, 953, 450, 25, 11);
                ui.put(U::Weapon, 1228, 418, 27, 23);
            }
            ui.right(U::Small, 1254, 454, targeting.tracking() ? "Locked" : "Target", Pale, Slant);
            if (f.flash >= 0 && f.flash < .25f) ui.fill(981, 451, 212 * full_, 6, faded(~0u, 1 - f.flash / .25f));
            if (walking) {
                const char *what = f.dazed > 0 ? "Dazed" : striking > 0 ? near ? "Fighting" : "Go nearer" : "Attack";
                char detail[48];
                snprintf(detail, sizeof detail, "Lv.%u   %s   %s", f.level, temper(f), what);
                ui.grown = fminf(1, 242 / ui.wide(U::Small, detail));
                ui.text(U::Small, 1012, 478, detail, Pale, Slant);
                ui.grown = 1;
                if (battle.engaged < 0) ui.put(U::Cross, 980, 464, 18, 18, faded(~0u, .75f + .25f * sinf(clock * 6)));
            }
            ui.way = {};
            return;
        }
        ui.put(U::Swoosh, 1052, 456, 226, 18);
        ui.across(1062, 456, 218, 1, 0xe8e8e8ffu, 0xe8e8e820u);
        ui.text(U::Middle, 1080, 450, called(target), Green, Slant, 1);
        if (friendly(target)) thin(1080, 458, 174, f32(battle.ally.hp) / battle.ally.most, 0xf0a4acffu, 1);
        if (walking && friendly(target)) ui.text(U::Small, 1080, 480, "Party", Pale, Slant);
        else if (walking) ui.text(U::Small, 1096, 474, away(target) <= Reach ? "Talk" : print("%.0f m", away(target)).c_str(), Pale, Slant), ui.put(U::Cross, 1070, 460, 18, 18, away(target) <= Reach ? faded(~0u, .75f + .25f * sinf(clock * 6)) : 0xffffff60u);
        ui.way = {};
    }

    // ---- Fighting ----

    static bool inWorld(const f32 *at, f32 &x, f32 &y, f32 &deep) {
        f32 c[4];
        for (int a = 0; a < 4; a++) c[a] = dot(camera.row[a], at) + camera.row[a][3];
        if (c[3] < .4f) return false;
        const f32 n = .1f, f = 6000;
        x = 640 + 640 * c[0] / c[3], y = 360 - 360 * c[1] / c[3], deep = (f + n) / (f - n) - 2 * f * n / (f - n) / c[3];
        return true;
    }
    void fought() { // What has happened since the last picture
        static const Colour tones[] = {Did, Suffered, Green, White, Gold};
        for (const Battle::Word &w : battle.words) say(w.text, tones[w.tone]);
        battle.words.clear();
        const Leve &l = battle.leve;
        const u32 carries = l.state == Leve::Taken || l.state == Leve::Running || l.state == Leve::Lost ? l.which + 1 : 0;
        if (battle.paid) {
            cues.play(Cues::Reward), settings.gil += battle.paid, settings.leves++, battle.paid = 0, battle.fresh = true;
            battle.kit = {};
            say("Your medicines have been replenished.", Green);
        }
        if (battle.fresh || carries != settings.leve) battle.fresh = false, settings.leve = carries, remember(), keep();
        if (l.state == Leve::Lost && l.since > 4) cues.play(Cues::Back), battle.leve.again();
        if (l.state == Leve::Won && l.since > 4 && !talking() && opened.empty() && !battle.fallen) open(Reward);
        if (battle.fallen) letGo();
        tip += step, response += step;
        if (targeting.bar && !battle.drawn && !friendly(target)) targeting.bar = false;
        slide += (place() - slide) * (1 - expf(-26 * step));
        raised = std::clamp(raised + step * (targeting.bar ? 1 / .24f : -1 / .17f), 0.f, 1.f);
        // The gauges are for an action on somebody. With nobody chosen they go, but not while one is still on its way.
        const bool showing = targeting.bar || battle.casting() >= 0 || (battle.drawn && (selected(marker()) || wanted.left > 0 || (settings.stamina && battle.fighting())));
        // Keep the current size when he changes his mind halfway through a fade.
        const f32 before = beside;
        beside = std::clamp(beside + step * (showing ? 1 / .24f : -1 / .16f), 0.f, 1.f);
        if (!beside) gaugeSize = .68f;
        else if (!showing) gaugeSize += .20f * (before - beside);
        else if (before < .55f && beside < .55f) gaugeSize += (1.09f - gaugeSize) * soft((beside - before) / (.55f - before));
        else if (before < 1) {
            if (before < .55f) gaugeSize = 1.09f;
            const f32 start = fmaxf(before, .55f);
            gaugeSize += (1 - gaugeSize) * soft((beside - start) / (1 - start));
        }
        due();
        refused_ += step, mainBeat.follow(battle.stamina.main, step), shieldBeat.follow(battle.stamina.shield, step);
        health.update(float(self.hp) / self.mostHp, step);
        if (there(target) && beast(target)) {
            const Battle::Foe &f = battle.foes[Battle::of(target)];
            enemy.update(float(f.hp) / f.most, step);
        }
        watchActions();
    }
    void watchActions() {
        const bool visible = targeting.bar && !battle.fallen;
        const s32 foe = Battle::of(target);
        for (u32 i = 0; i < ActionBar::Size; i++) {
            if (!bar().cells[i]) continue;
            const u32 which = action(i);
            const Battle::Skill &s = battle.skill(which);
            const bool missing = battle.waitFor(which) > 0 || battle.lacks(which) || !battle.stamina.ready(Stamina::shielded(s), Stamina::cost(s));
            // An empty reason means just the short recovery between blows. Leave the row steady through it.
            const char *wrong = visible && !missing && ready[i].needsCheck() ? battle.wrong(which, foe) : nullptr;
            ready[i].follow(missing, visible && (!wrong || !*wrong), step);
        }
    }
    void guardFlash(f32 x, f32 y, f32 z, f32 radius, f32 frame) {
        const f32 t = frame / 9, fade = 1 - t;
        ui.glowing(x, y, z, radius * (.35f + .75f * soft(t)), faded(0xffd67affu, fade), U::HitRing);
        ui.glowing(x, y, z, radius * .82f, faded(0xffbf52ffu, fade * fade), U::HitGlow);
        ui.glowing(x, y, z, radius * .52f, faded(0xfff6daffu, fade * fade), U::HitCore);
    }
    void lights() { // Those of the skills, and those of the hits
        f32 x, y, z;
        const f32 eye[3] = {hero.at[0] - camera.eye[0], hero.at[1] - camera.eye[1], hero.at[2] - camera.eye[2]}, him = dot(camera.forward, eye); // How far away he is
        auto show = [&](const Hits::Layer &layer, const Battle::Light &light, const Person *follow, bool offensive = false) {
            const f32 frame = (light.frame - layer.start) * 2;
            if (frame < 0 || frame >= layer.count - 1 || (layer.where && !light.landed)) return;
            f32 chest[3];
            if (follow) {
                chest[0] = follow->at[0], chest[1] = follow->at[1] + follow->lift + follow->body->tall * follow->size * .52f, chest[2] = follow->at[2];
            }
            const Hits::Sample &a = ui.samples[layer.first + u32(frame)], &b = ui.samples[layer.first + u32(frame) + 1];
            const f32 blend = frame - floorf(frame);
            auto between = [blend](f32 x, f32 y) { return x + (y - x) * blend; };
            const f32 *centre = follow ? chest : light.at;
            if (layer.set >= Hits::Spell) {
                // Follow the sampled path in the camera plane. Positive local Z comes towards the eye.
                const f32 dx = between(a.shift[0], b.shift[0]), dy = between(a.shift[1], b.shift[1]), dz = between(a.shift[2], b.shift[2]);
                for (int k = 0; k < 3; k++) chest[k] = centre[k] + dx * camera.right[k] + dy * camera.up[k] - dz * camera.forward[k];
                centre = chest;
            }
            if (!inWorld(centre, x, y, z)) return;
            // The projected spell meshes lose the spread of moving particles. Limit their size near the camera.
            const f32 projected = 1800 * camera.tall * (1 - z);
            const f32 unit = offensive ? SpellFit::unit(projected, light.grown) : (layer.where && !follow ? light.grown : 1) * fminf(230, projected);
            const f32 wide = unit * .5f * fabsf(between(a.width, b.width)), high = unit * .5f * fabsf(between(a.height, b.height));
            if (wide < .5f || high < .5f) return;
            // Test the near side of the light so that the dodo does not hide the whole burst.
            const f32 deep = .2f / fmaxf(.00001f, 1 - z);
            const f32 nearer = !layer.where ? .42f : follow ? .85f : SpellFit::pull(light.round, deep, him);
            z = 1 - .2f / fmaxf(.4f, deep - nearer);
            const f32 opacity = between(a.rgba[3], b.rgba[3]);
            const f32 angle = between(a.angle, b.angle);
            const auto sprite = Ui::Sprite(blend < .5f ? a.sprite : b.sprite);
            Surface &surface = ui.surfaces[&layer - ui.layers.data()];
            if (!surface.vertices.empty()) {
                const float rgb[3] = {opacity * between(a.rgba[0], b.rgba[0]), opacity * between(a.rgba[1], b.rgba[1]), opacity * between(a.rgba[2], b.rgba[2])};
                // Keep the depth within the mesh. Only offset the depth test to clear the recipient.
                const float scale = fminf(offensive ? light.grown : 1, unit / fmaxf(.01f, projected));
                surface.draw(frame, between(a.width, b.width), between(a.height, b.height), angle,
                    [&](float u, float v, float w, float *out) {
                        float at[3], local[3] = {u, v, w};
                        for (int k = 0; k < 3; k++) at[k] = centre[k] + scale * (surface.facing ?
                            u * camera.right[k] + v * camera.up[k] - w * camera.forward[k] : local[k]);
                        if (!inWorld(at, out[0], out[1], out[2])) return false;
                        const float depth = .2f / fmaxf(.00001f, 1 - out[2]);
                        out[2] = 1 - .2f / fmaxf(.4f, depth - nearer);
                        return true;
                    }, [&](const Surface::Point (&p)[3]) { ui.triangle(p, rgb, sprite); });
                return;
            }
            f32 corners[4][3];
            if (angle != 0) {
                const f32 c = cosf(angle), s = sinf(angle);
                for (int k = 0; k < 4; k++) {
                    const f32 u = k & 1 ? wide : -wide, v = k & 2 ? high : -high;
                    corners[k][0] = x + c * u + s * v;
                    corners[k][1] = y - s * u + c * v;
                    corners[k][2] = z;
                }
            }
            // The sheet uses eight bits per channel. Extra additive passes carry values above one.
            for (int pass = 0; pass < 4; pass++) {
                Colour colour = 0;
                for (int c = 0; c < 3; c++) {
                    const f32 value = opacity * between(a.rgba[c], b.rgba[c]) - pass;
                    colour = (colour << 8) | u32(.5f + 255 * fmaxf(0, fminf(1, value)));
                }
                if (!colour) break;
                if (angle != 0) ui.hung(corners, (colour << 8) | 255, sprite);
                else ui.glowing(x, y, z, wide, (colour << 8) | 255, sprite, high);
            }
        };
        for (const Hits::Layer &layer : ui.layers) {
            if (layer.set < Battle::Skills) show(layer, battle.light[layer.set], layer.where ? nullptr : &hero);
            if (layer.set < Hits::Spell) continue;
            const u32 i = layer.set - Hits::Spell;
            const Battle::Light &light = battle.spells[i];
            if (!light.landed || light.frame >= 300) continue;
            const u32 rules = Armoury::skill(Armoury::Conjurer + i / Armoury::Skills, i % Armoury::Skills).rules;
            // Offensive spells stay where they landed. A ward or a cure moves with its recipient.
            if ((rules & Armoury::Heal) && battle.curingAlly) {
                if (battle.helped()) show(layer, light, battle.friend_());
            } else {
                if (rules & Armoury::Alone) show(layer, light, &hero);
                else show(layer, light, nullptr, true);
                if ((rules & Armoury::Protect) && battle.helped() && Battle::gap(*battle.friend_(), hero) < Armoury::Near)
                    show(layer, light, battle.friend_());
            }
        }
        // The near side counts, so that whoever was hit does not hide it.
        auto see = [him](const Hits::Strike &hit, const f32 *at, f32 *to) {
            f32 p[3];
            for (int k = 0; k < 3; k++) p[k] = hit.at[k] + hit.grown * (at[k] - hit.at[k]);
            if (!inWorld(p, to[0], to[1], to[2])) return false;
            const f32 deep = .2f / fmaxf(.00001f, 1 - to[2]);
            to[2] = 1 - .2f / fmaxf(.4f, deep - SpellFit::pull(hit.round, deep, him));
            return true;
        };
        auto shade = [](f32 r, f32 g, f32 b) {
            Colour c = 0;
            for (f32 v : {r, g, b}) c = (c << 8) | u32(.5f + 255 * fmaxf(0, fminf(1, v)));
            return (c << 8) | 255;
        };
        for (const Hits::Strike &hit : battle.strikes) {
            if (hit.sets == Battle::GuardFlash) {
                f32 at[3];
                if (hit.frame >= 0 && hit.frame < 9 && see(hit, hit.at, at))
                    guardFlash(at[0], at[1], at[2], std::clamp(1200 * camera.tall * (1 - at[2]), 36.f, 96.f), hit.frame);
                continue;
            }
            Hits::pictures(hit, ui.layers.data(), ui.layers.size(), ui.samples.data(), camera.right, camera.up, [&](const f32 (&at)[4][3], u32 sprite, f32 r, f32 g, f32 b) {
                f32 q[4][3];
                for (int k = 0; k < 4; k++) if (!see(hit, at[k], q[k])) return;
                // The sheet uses eight bits per channel. Another pass carries what is above one.
                for (int pass = 0; pass < 2 && fmaxf(r, fmaxf(g, b)) > pass + .004f; pass++) ui.hung(q, shade(r - pass, g - pass, b - pass), Ui::Sprite(sprite));
            });
            Hits::lines(hit, ui.sprays.data(), ui.sprays.size(), camera.eye, [&](const f32 *tail, const f32 *head, const f32 *a, const f32 *b, const f32 *c, bool ray) {
                // Bright along the middle and nothing at the sides. A ray fades outwards, a spark backwards.
                const Colour full = shade(c[0], c[1], c[2]), tailed = faded(full, ray ? 1 : .15f), headed = faded(full, ray ? .1f : 1);
                f32 m[2][3], s[4][3];
                if (!see(hit, tail, m[0]) || !see(hit, head, m[1])) return;
                for (int side = 0; side < 2; side++) {
                    f32 p[2][3];
                    for (int k = 0; k < 3; k++) p[0][k] = tail[k] + (side ? a[k] : -a[k]), p[1][k] = head[k] + (side ? b[k] : -b[k]);
                    if (!see(hit, p[0], s[0]) || !see(hit, p[1], s[1])) return;
                    ui.lit({{s[0][0], s[0][1], s[0][2]}, {m[0][0], m[0][1], m[0][2]}, {s[1][0], s[1][1], s[1][2]}, {m[1][0], m[1][1], m[1][2]}},
                           {faded(full, 0), tailed, faded(full, 0), headed});
                }
            });
        }
    }
    void numbers() {
        for (const Battle::Number &n : battle.numbers) {
            f32 x, y, z;
            if (!inWorld(n.at, x, y, z)) continue;
            if (n.age < 0) continue;
            const bool damage = n.look != Battle::Miss && n.look != Battle::Exp && n.look != Battle::Restored;
            const f32 fade = soft((n.age - .78f) / .22f);
            if (damage && n.age >= 1) continue;
            const f32 in = damage ? 1.35f - .35f * soft(n.age / .16f) : n.age < .12f ? .5f + 6 * n.age : fmaxf(1, 1.22f - (n.age - .12f) * 1.6f), much = damage ? fminf(1, n.age / .06f) * (1 - fade) : fminf(1, (1.3f - n.age) / .35f);
            y -= damage ? 16 * fade : 46 * soft(n.age / 1.1f);
            static const Colour colours[] = {0xffffffffu, 0xffe08cffu, 0xff8078ffu, 0xc8d0d8ffu, 0xd8f0ffffu, 0x86ffc0ffu};
            ui.grown = (n.large ? 1.f : .84f) * in;
            const Colour c = settings.alphaHud && n.look == Battle::Strong ? 0xffffffffu : colours[n.look];
            x -= ui.wide(U::Large, n.text, 1) * .5f;
            auto draw = [&](const char *text, f32 base) {
                for (int k = 0; k < 4; k++) ui.text(U::Large, x + (k & 1 ? 1.6f : -1.6f), base + (k & 2 ? 1.6f : -1.6f), text, faded(0x181008ffu, much * .55f), Slant, 1);
                x = ui.text(U::Large, x, base, text, faded(c, much), Slant, 1);
            };
            if (!damage) draw(n.text, y);
            else for (int i = 0; n.text[i]; i++) {
                // At 5:58.7 both digits are there before the 2 lifts away from the 0.
                const f32 age = fmaxf(0, n.age - .06f - .085f * i);
                const f32 t = age < .28f ? age / .28f : fminf(1, (age - .28f) / .15f);
                const f32 height = age < .28f ? 17 : 3;
                const char digit[] = {n.text[i], 0};
                draw(digit, y - 4 * height * t * (1 - t));
            }
            ui.grown = 1;
        }
    }
    void skills() { // The bar over the gauges, there while it is open
        if (settings.alphaHud) return alphaActions();
        if (settings.stamina && beside >= .01f && !battle.fallen) gaugeWay(), staminaGauges(), ui.way = {};
        if (raised <= 0) return;
        const f32 in = raised, x = 509, y = 609, gap = 44;
        barWay(0);
        ui.across(482, 626, 452, 13, 0x18152db0u, 0x18152d40u);
        ui.across(486, 636, 446, 1, 0xf0e8b8a0u, 0xf0e8b820u);
        for (int i = 9; i >= 0; i--) {
            const f32 cx = x + gap * i;
            const int pos = slot / 10 * 10 + i;
            const bool has = bar().cells[pos] != 0;
            ui.disc(cx, y, 21, 3, 0x100e14a0u);
            ui.grown = .8f;
            if (has) {
                const Battle::Skill &s = battle.skill(action(pos));
                const char *wrong = battle.wrong(action(pos), Battle::of(target));
                const Colour tint = (!wrong || !*wrong) && battle.stamina.ready(Stamina::shielded(s), Stamina::cost(s)) ? ~0u : 0x727980ffu;
                ui.put(icon(bar().cells[pos]), cx - 22, y - 22, tint);
                if (battle.waitFor(action(pos)) > 0) {
                    const float progress = alphaReady(pos);
                    ui.disc(cx, y, 17, 3, 0x000000a8u);
                    // Sweep a narrow rim clockwise from twelve. Keep the seconds legible in the centre.
                    float dx = 0, dy = -1;
                    for (int k = 0; k < 16 && k < progress * 16; k++) {
                        const float angle = 6.2831853f * fminf(progress, (k + 1) / 16.f);
                        const float nx = sinf(angle), ny = -cosf(angle);
                        ui.bent({{cx + 15 * dx, y + 15 * dy}, {cx + 18 * dx, y + 18 * dy},
                                 {cx + 15 * nx, y + 15 * ny}, {cx + 18 * nx, y + 18 * ny}},
                                {0x82c8ef90u, 0xffedbaffu, 0x82c8ef90u, 0xffedbaffu});
                        dx = nx, dy = ny;
                    }
                    ui.grown = 1, ui.centred(U::Small, cx, y + 5, print("%.0f", ceilf(battle.waitFor(action(pos)))).c_str(), White), ui.grown = .8f;
                }
                actionGlow(ready[pos], icon(bar().cells[pos]), cx, y, 1, Stamina::shielded(s));
                if (pos == int(used) && response < .24f)
                    ui.disc(cx, y, 17 + 9 * soft(response / .24f), 8, faded(accepted ? 0xffffdaffu : 0xf04430ffu, .8f * (1 - response / .24f)));
                if (s.rules & Armoury::Medicine) ui.right(U::Small, cx + 9, y + 24, print("x%u", battle.kit.left[ActionBar::place(bar().cells[pos])]).c_str(), Gold, Slant);
                else if (s.mp) ui.right(U::Small, cx + 9, y + 24, print("%d", battle.mpCost(s)).c_str(), self.mp >= battle.mpCost(s) ? 0x9ae4f4ffu : 0x7c8c94ffu, Slant);
                else if (s.tp) ui.right(U::Small, cx + 9, y + 24, print("%u", battle.tpCost(action(pos))).c_str(), self.tp >= battle.tpCost(action(pos)) ? 0x9ae4f4ffu : 0x7c8c94ffu, Slant);
            }
            ui.text(U::Small, cx + 13, y + 24, print("%d", (i + 1) % 10).c_str(), has ? Pale : Grey, Slant);
            ui.grown = 1;
        }
        const f32 sx = x + gap * slide, beat = .7f + .3f * sinf(clock * 6);
        ui.put(U::Weapon, 442, y - 17);
        ui.right(U::Small, 432, y + 6, print("L2   %u", slot / 10 + 1).c_str(), Gold);
        if (basic) {
            ui.put(U::Select, 434, y - 28, 56, 60);
            ui.centred(U::Small, 461, y - 35, "Attack", Gold, Slant);
            ui.way = {};
            return;
        }
        ui.put(U::Select, sx - 28, y - 30, 56, 60, faded(~0u, beat));
        if (battle.recipient != Battle::Automatic || battle.castingCure() || (onBar() && battle.skill(action(slot)).rules & Armoury::Heal && friendly(marker())))
            ui.centred(U::Small, sx, y - 35, curesHer() ? Battle::Ally::first() : "Self", curesHer() && !battle.canCureAlly() ? Red : Gold, Slant);
        // What it is, for a while after another one was chosen
        const f32 much = fminf(1, fminf(tip / .1f, (3.2f - tip) / .4f));
        if (much > 0 && onBar()) {
            const Battle::Skill &s = battle.skill(action(slot));
            const std::vector<std::string> all = ui.lines(U::Small, s.what, 400);
            const f32 h = 44 + 18 * all.size(), t = 571 - h;
            ui.way.much = in * much, panel(480, t, 446, h);
            ui.text(U::Small, 494, t + 19, s.name, White);
            ui.text(U::Small, 494, t + 36, (s.rules & Armoury::Medicine ? print("Self    Shared recast %.0f s", s.again) :
                s.mp ? print("%d MP, ready again after %.0f seconds", battle.mpCost(s), s.again) : s.tp ? print("%u TP, ready again after %.0f seconds", battle.tpCost(action(slot)), battle.stamina.recast(s)) : print("No TP, ready again after %.0f seconds", s.again)).c_str(), Gold, Slant);
            if (settings.stamina) ui.right(U::Small, 912, t + 19, staminaCost(s), Gold, Slant);
            for (size_t i = 0; i < all.size(); i++) ui.text(U::Small, 494, t + 54 + 18 * i, all[i].c_str(), Pale);
        }
        ui.way = {};
    }
    void gone() { // When he has fallen, and when he has reached another level
        if (battle.fallen) {
            const f32 much = fminf(1, battle.down / 2);
            ui.fill(0, 0, 1280, 720, faded(0x100408ffu, .5f * much));
            ui.centred(U::Large, 640, 320, "You have fallen", faded(0xf4d8d0ffu, much), 0, 4 * much);
            if (battle.down > 3) hint(640 - 78, 366, U::Cross, "Get up and return");
        }
        const f32 much = fminf(1, fminf(battle.grown / .3f, (3.6f - battle.grown) / .8f));
        if (much <= 0 || battle.fallen) return;
        const f32 out = soft(battle.grown / .9f);
        ui.framed(U::Soft, 420, 214, 440, 100, 60, 30, 60, 30, faded(0xffffffb0u, much));
        ui.centred(U::Large, 640, 262, "Level Up", faded(0xfff0b0ffu, much), Slant, -2 + 7 * out);
        ui.centred(U::Small, 640, 288, print("%s, level %u", self.work, self.level).c_str(), faded(White, much), Slant, 1);
        ui.across(640 - 190 * out, 270, 190 * out, 1, faded(Gold, 0), faded(Gold, much)), ui.across(640, 270, 190 * out, 1, faded(Gold, much), faded(Gold, 0));
    }

    void hint(f32 x, f32 y, U::Sprite button, const char *what) { ui.put(button, x, y - 15, 20, 20), ui.text(U::Small, x + 25, y, what, Pale); }
    void cursor(f32 x, f32 y) { static const U::Sprite all[] = {U::Point0, U::Point1, U::Point2, U::Point3}; ui.put(all[int(clock * 7) & 3], x - 34 + 2 * sinf(clock * 7), floorf(y - 15)); }
    void inside(f32 x, f32 y, f32 w, f32 h) { // The blue of the windows
        ui.fill(x, y, w, h, 0x1a1c58ecu, 0x0b0b38f0u);
        ui.tiled(U::Weave, x, y, w, h, 0xffffffffu);
    }
    void window(f32 x, f32 y, f32 w, f32 h, const char *title) { // x to h are those of its inside.
        inside(x - 2, y - 2, w + 4, h + 4);
        ui.framed(U::Blue, x - 13, y - 31, w + 23, h + 43, 54, 36, 16, 18);
        ui.put(U::Star, x + 18, y - 26), ui.text(U::Small, x + 36, y - 14, title, Gold, Slant, 1), ui.put(U::Close, x + w - 14, y - 27);
    }
    void box(f32 x, f32 y, f32 w, f32 h) {
        inside(x - 2, y - 2, w + 4, h + 4);
        ui.framed(U::Ornate, x - 13, y - 12, w + 25, h + 25, 32, 32, 16, 18);
    }
    // The highlight glides from row to row, breathes, and flashes when the row is chosen. at: its row, y: where the text of the first one stands
    void chosen(Page page, f32 at, f32 x, f32 y, f32 w, f32 gap, bool front) {
        f32 &now = glide[page];
        now = fabsf(at - now) > 3.5f ? at : now + (at - now) * fminf(1, step * 26); // From the last one to the first one it jumps.
        const f32 t = y + now * gap - 16;
        ui.framed(U::Row, x - 5, t - 5, w + 10, 32, 10, 10, 10, 10, faded(~0u, front ? .88f + .12f * sinf(clock * 5) : .5f));
        if (!front) return;
        if (flash < .22f) ui.fill(x, t, w, 22, faded(0xd8f0ffffu, .75f * (1 - flash / .22f)));
        cursor(x, t + 11);
    }
    void list(Page page, const std::vector<Row> &all, s32 at, f32 x, f32 y, f32 w, f32 gap, bool front) {
        chosen(page, at, x, y, w, gap, front);
        for (s32 i = 0; i < s32(all.size()); i++) {
            const Row &r = all[i];
            const f32 b = y + i * gap;
            if (page == Gear) ui.put(piece(i).sign, x + 8, b - 15, 20, 20, r.on ? ~0u : 0xffffff60u), ui.text(U::Small, x + 148, b, r.value.c_str(), r.on ? White : Grey);
            ui.text(U::Small, x + (page == Gear ? 36 : 8), b, r.text.c_str(), r.later ? Grey : White);
            if (r.on >= 0) ui.middle(r.on ? U::Checked : U::Unchecked, x + w - 18, b - 5);
            else if (!r.value.empty()) ui.right(U::Small, x + w - 10, b, r.value.c_str(), i == at ? White : Pale);
        }
    }
    void menu(s32 at, bool front) {
        const f32 x = 962, much = front ? 1 : .45f; // Darker behind another window
        ui.across(x, 0, 1280 - x, 720, 0x06070cd0u, 0x0a0a10b8u);
        ui.put(U::Edge, x - 4, 0, 22, 720);
        auto head = [&](f32 y, const char *t) { ui.put(U::Star, x + 14, y - 13, faded(~0u, much)), ui.text(U::Small, x + 32, y, t, faded(Gold, much), Slant, 1), ui.put(U::Line, x + 14, y + 4, 300, 14, faded(~0u, much)); };
        const std::vector<Row> all = rows(Main);
        if (there(target) && walking) {
            head(86, "Interaction Menu");
            if (at < 0 && front) glide[Main] = -1, chosen(Main, -1, x + 28, 112 + 26, 262, 26, true);
            ui.text(U::Small, x + 36, 112, (std::string(beast(target) ? "Attack " : "Talk to ") + called(target)).c_str(), faded(beast(target) || away(target) <= Reach ? White : Grey, much));
        }
        head(254, "Main Menu"), ui.put(U::Close, x + 250, 240, faded(~0u, much));
        if (at >= 0 && front) chosen(Main, at, x + 28, 282, 224, 22, true);
        for (s32 i = 0; i < s32(all.size()); i++) {
            const f32 b = 282 + 22 * i;
            ui.text(U::Small, x + 36, b, all[i].text.c_str(), faded(all[i].later ? Grey : White, much));
        }
        if (front) hint(x + 32, 628, U::Cross, "Choose"), hint(x + 142, 628, U::Circle, "Back");
    }
    void question(Page page, const char *text, const std::vector<std::string> &all, s32 at, f32 x, f32 y, f32 w, bool front) { // x is its middle, y its lower end.
        const f32 h = 38 + 25 * all.size(), l = x - w / 2, t = y - h;
        box(l, t, w, h);
        ui.text(U::Small, l + 14, t + 21, text, White);
        ui.across(l + 10, t + 29, w - 20, 1, 0x8c98d870u, 0x8c98d820u);
        chosen(page, at, l + 10, t + 50, w - 20, 25, front);
        for (s32 i = 0; i < s32(all.size()); i++) {
            const f32 b = t + 50 + 25 * i;
            ui.text(U::Small, l + 20, b, all[i].c_str(), White);
        }
    }
    void attributes() {
        const f32 x = 90, y = 92, w = 360, h = 374;
        window(x, y, w, h, "Attributes");
        ui.text(U::Middle, x + 18, y + 32, self.name, White, 0, 1);
        const f32 *me = walking ? hero.at : camera.eye;
        const struct { const char *what; std::string is; } all[] = {{"People", hero.body ? Folk::people(settings.me) : "-"}, {"Class", print("%s, level %u", self.work, self.level)}, {"Experience", print("%u of %u", self.exp, self.next)}, {"HP", print("%d / %d", self.hp, self.mostHp)}, {"MP", print("%d / %d", self.mp, int(Battle::MaxMp))},
                                                                    {"TP", print("%u / %u", self.tp, self.mostTp)}, {"Defense", hero.body ? print("%u", battle.defense()) : "-"}, {"Gil", print("%u", settings.gil)}, {"Where", title() + (ui.chart.at ? " " + square(me[0], me[2]) : std::string())}};
        ui.put(U::Line, x + 14, y + 40, w - 24, 14);
        f32 b = y + 74;
        for (const auto &r : all) ui.text(U::Small, x + 20, b, r.what, Gold, Slant), ui.text(U::Small, x + 140, b, r.is.c_str(), White), b += 26;
        b += 2;
        for (const std::string &l : ui.lines(U::Small, "Level, experience and gil grow with your fights and guildleves, and are kept on this PS3.", w - 40)) ui.text(U::Small, x + 20, b, l.c_str(), Grey), b += 19;
    }
    // A guildleve as the journal shows it, with its plate on the right. Below it what can be done with it.
    void sheet(Page page, const std::vector<Row> &all, s32 at, bool front) {
        const f32 x = 90, y = 92, w = 520, low = y + 368, h = 384 + 26 * all.size();
        const Leve &l = battle.leve;
        Leve shown = l; // The one he carries, or the one he looks at
        if (page == Offer) shown.which = offered;
        const Leve::Plate &is = shown.is();
        window(x, y, w, h, page == Offer ? "Leve Selection" : "Regional Levequests");
        if (page == Journal && l.state != Leve::Taken && l.state != Leve::Running) {
            f32 b = y + 34;
            for (const std::string &s : ui.lines(U::Small, print("You carry no guildleve. %s has one for you. She stands by the docks of Limsa Lominsa and in Cedarwood.\n\nGuildleves done: %u", Folk::clerk(), settings.leves), w - 40)) ui.text(U::Small, x + 20, b, s.c_str(), Pale), b += 20;
            return list(page, all, at, x + 12, low + 14, w - 24, 26, front);
        }
        ui.text(U::Middle, x + 18, y + 30, is.title, White, 0, 1), ui.text(U::Small, x + 18, y + 52, is.client, Pale, Slant);
        ui.put(U::Line, x + 14, y + 57, w - 24, 14), ui.put(U::Plate, x + w - 129, y + 78);
        f32 b = y + 92;
        for (const std::string &s : ui.lines(U::Small, is.about, w - 170)) ui.text(U::Small, x + 18, b, s.c_str(), White), b += 19;
        b += 8;
        const struct { const char *what; std::string is; } facts[] = {{"Reward", print("%u to %u gil", is.gil, is.gil + is.gilMore * Leve::Hardest)}, {"For", "Disciples of War"}, {"Issued by", "Limsa Lominsa"}, {"Time", print("%.0f minutes", is.time / 60)}, {"Where", where(is, ", ")}, {"Fell", print("%s x %u", Battle::kind(is.kind).name, is.goal)}};
        for (const auto &f : facts) {
            ui.text(U::Small, x + 18, b, f.what, Gold, Slant);
            for (const std::string &s : ui.lines(U::Small, f.is, w - 250)) ui.text(U::Small, x + 110, b, s.c_str(), White), b += 19; // Beside the plate
            b += 4;
        }
        if (l.state == Leve::Running) ui.text(U::Small, x + 18, b, print("%u of %u are done.", l.done, is.goal).c_str(), Green);
        else if (page == Journal) ui.text(U::Small, x + 18, b, battle.nearLeve() ? "You are there. You can begin." : "Go there to begin.", battle.nearLeve() ? Green : Grey);
        list(page, all, at, x + 12, low + 14, w - 24, 26, front);
    }
    void reward(const std::vector<Row> &all, s32 at, bool front) {
        const f32 x = 440, y = 180, w = 400, h = 250 + 26 * all.size();
        const Leve &l = battle.leve;
        window(x, y, w, h, "Guildleve Complete");
        ui.text(U::Middle, x + 18, y + 30, l.is().title, White, 0, 1), ui.put(U::Line, x + 14, y + 38, w - 24, 14), ui.put(U::Plate, x + w - 126, y + 54);
        f32 b = y + 78;
        auto gil = [&](const char *what, u32 n) { ui.text(U::Small, x + 18, b, what, Gold, Slant), ui.put(U::Gil, x + 18, b + 8), ui.text(U::Small, x + 48, b + 24, print("%u gil", n).c_str(), White), b += 50; };
        gil("Reward", l.gil());
        if (l.bonus()) gil("For being quick", l.bonus());
        ui.text(U::Small, x + 18, b, "Experience", Gold, Slant), ui.text(U::Small, x + 130, b, print("%u", l.exp()).c_str(), White), b += 24;
        const u32 t = u32(l.took());
        ui.put(U::Clock, x + 18, b - 15, 20, 20), ui.text(U::Small, x + 48, b, print("%u:%02u", t / 60, t % 60).c_str(), White, Slant, 1);
        list(Reward, all, at, x + 12, y + 266, w - 24, 26, front);
    }
    void large() { // The map, all over the screen
        const f32 side = ui.chart.metres * ui.chart.side, k = 1 / view.scale;
        ui.fill(0, 0, 1280, 720, 0x4b391dffu);
        auto x = [&](f32 wx) { return 640 + (wx - view.x) * k; };
        auto y = [&](f32 wz) { return 360 + (wz - view.z) * k; };
        const f32 l = fmaxf(0, x(ui.chart.x)), r = fminf(1280, x(ui.chart.x + side)), t = fmaxf(0, y(ui.chart.z)), b = fminf(720, y(ui.chart.z + side));
        auto u = [&](f32 sx) { return (view.x + (sx - 640) * view.scale - ui.chart.x) / side; };
        auto v = [&](f32 sy) { return (view.z + (sy - 360) * view.scale - ui.chart.z) / side; };
        if (r > l && b > t) ui.whole(l, t, r - l, b - t, u(l), v(t), u(r) - u(l), v(b) - v(t), ~0u);
        const Colour none = 0x4b391d00u, all = 0x4b391dffu; // It has no edges.
        const f32 rim = 10 * k;
        ui.across(l, t, rim, b - t, x(ui.chart.x) < 0 ? none : all, none), ui.across(r - rim, t, rim, b - t, none, x(ui.chart.x + side) > 1280 ? none : all);
        ui.fill(l, t, r - l, rim, y(ui.chart.z) < 0 ? none : all, none), ui.fill(l, b - rim, r - l, rim, none, y(ui.chart.z + side) > 720 ? none : all);
        const Leve::Plate &leve = battle.leve.is();
        if (battle.here == leve.map && (battle.leve.state == Leve::Taken || battle.leve.state == Leve::Running)) { const f32 r = leve.around * 1.35f * k; ui.put(U::Area, x(leve.x) - r, y(leve.z) - r, 2 * r, 2 * r, 0xffffffc0u), zone(x(leve.x), y(leve.z), leve.around * k); }
        for (int i = 0; i * 50 <= side; i++) { // Squares of 50 m with their numbers
            const f32 sx = floorf(x(ui.chart.x + i * 50)), sy = floorf(y(ui.chart.z + i * 50));
            if (sx > 0 && sx < 1280) ui.fill(sx, 0, 1, 720, 0xfff4d030u);
            if (sy > 0 && sy < 720) ui.fill(0, sy, 1280, 1, 0xfff4d030u);
            const std::string n = print("%d", i + 1);
            if (sx + 25 * k > 0 && sx + 25 * k < 1280 && k > .4f) ui.centred(U::Small, sx + 25 * k, 20, n.c_str(), 0xf0e4c0c0u);
            if (sy + 25 * k > 0 && sy + 25 * k < 720 && k > .4f) ui.text(U::Small, 6, sy + 25 * k + 5, n.c_str(), 0xf0e4c0c0u);
        }
        if (!people.away) for (u32 i = 0; i < crowd.people.size(); i++) {
            const Person &p = crowd.people[i];
            if (dead(i) || p.shown <= .01f) continue;
            const f32 px = x(p.at[0]), py = y(p.at[2]);
            if (hunt(i)) beacon(px, py, s32(i) == target);
            else ui.put(U::Dot, px - 4, py - 4, 8, 8, beast(i) ? 0xff8060ffu : part(i) == Crowd::Friend ? 0x9cd8ffffu : 0x68f08cffu);
            if (part(i) == Crowd::Clerk) ui.put(U::Leve, px - 9, py - 9, 18, 18);
        }
        const f32 *me = walking ? hero.at : camera.eye;
        ui.view(x(me[0]), y(me[2]), 3.1415927f - camera.yaw, .55f, 90, 0xfffbe080u);
        ui.turned(U::Me, x(me[0]), y(me[2]), 3.1415927f - (walking ? hero.yaw : camera.yaw), 1.2f);
        panel(34, 40, 262, 74);
        ui.text(U::Middle, 50, 66, title(), White), ui.text(U::Small, 50, 96, square(view.x, view.z).c_str(), Pale, Slant, 1);
        box(1010, 50, 220, 104);
        ui.put(U::Star, 1022, 58), ui.text(U::Small, 1040, 70, "Map Menu", Gold, Slant, 1);
        ui.text(U::Small, 1026, 96, "Left stick: look around", White), ui.text(U::Small, 1026, 118, "R2, L2: nearer, further", White), hint(1024, 143, U::Circle, "Close");
    }
    void dialogue() {
        const f32 x = 442, y = 502, w = 640, h = 122, in = soft(talk.age / .22f);
        ui.way.much = in, ui.way.down = 18 * (1 - in);
        ui.framed(U::Soft, x - 26, y - 10, w + 60, h + 26, 46, 24, 46, 24);
        ui.fill(x + 14, y + 8, w - 28, h - 14, 0x04040660u);
        ui.framed(U::Strip, x, y - 24, 320, 40, 40, 0, 60, 0);
        ui.text(U::Middle, x + 24, y, called(talk.who), White, Slant, 1);
        const std::vector<std::string> &page = talk.pages[talk.page];
        s32 left = s32(fminf(talk.shown, 1e5f));
        f32 b = y + 42;
        for (const std::string &l : page) { if (left <= 0) break; ui.text(U::Middle, x + 26, b, l.substr(0, left).c_str(), White), left -= l.size(), b += 24; }
        if (choosing()) {
            std::vector<std::string> all;
            for (s32 q = 0; q < questions(); q++) all.push_back(question(q));
            opening(asking, 640, 400), question(Asking, "What do you want to know?", all, talk.at, 640, 464, 340, true);
        } else if (talk.shown >= letters()) ui.middle(U::More, x + w - 22, y + h - 14 + 2.5f * sinf(clock * 6));
        ui.way = {};
    }
    void banner() { // Where one has arrived
        const f32 much = fminf(1, fminf((arrived - .3f) / .6f, (4.2f - arrived) / 1.0f));
        if (much <= 0) return;
        const f32 w = fmaxf(360, ui.wide(U::Large, title(), 2) + 160);
        ui.framed(U::Soft, 640 - w / 2 - 40, 130, w + 80, 96, 60, 30, 60, 30, faded(0xffffffb0u, much));
        const f32 out = soft((arrived - .3f) / 1.1f); // The letters move apart and the line grows.
        ui.centred(U::Large, 640, 190, title(), faded(White, much), 0, -4 + 6 * out);
        ui.across(640 - w / 2 * out, 204, w / 2 * out, 1, faded(Gold, 0), faded(Gold, much)), ui.across(640, 204, w / 2 * out, 1, faded(Gold, much), faded(Gold, 0)), ui.middle(U::Star, 640, 204, faded(~0u, much));
    }
    void loading(const char *name, const char *says) {
        ui.begin();
        ui.fill(0, 0, 1280, 720, 0x000000ffu);
        ui.centred(U::Large, 640, 356, name, White, 0, 2);
        ui.across(420, 374, 220, 1, 0xf0e8b800u, Gold), ui.across(640, 374, 220, 1, Gold, 0xf0e8b800u), ui.middle(U::Star, 640, 374);
        ui.centred(U::Small, 640, 404, says, Grey, Slant);
    }

    void bagList(const std::vector<Row> &all, int at, bool front) {
        const Bag bag = inventory();
        window(138, 82, 740, 548, "Inventory");
        ui.put(U::Star, 156, 101);
        ui.text(U::Small, 180, 117, print("Equipment   %u", bag.count).c_str(), Gold, Slant);
        ui.put(U::Gil, 734, 100);
        ui.right(U::Small, 849, 117, print("%u", settings.gil).c_str(), White);
        ui.put(U::Line, 151, 126, 712, 10);
        const float gap = fminf(36, 396.f / std::max(1u, bag.count - 1)), side = fminf(28, gap - 2); // All of it on one page
        if (bag.count) chosen(Inventory, at, 171, 167, 676, gap, front);
        for (unsigned i = 0; i < bag.count; ++i) {
            const Owned &item = bag.items[i];
            const float y = 167 + gap * i;
            const auto sign = !item.slot ? weaponIcon(item.work) : item.slot == 1 ? (!strcmp(item.name, "Bronze Hoplon") ? U::Hoplon : U::Shield) : garment(piece(item.slot).bit, item.work).icon;
            ui.put(sign, 195 - side / 2, y - 8 - side / 2, side, side);
            ui.text(U::Small, 225, y, item.name, item.fits ? White : Grey);
            ui.text(U::Small, 504, y, all[i].value.c_str(), Pale);
            if (item.worn) ui.right(U::Small, 836, y, "Equipped", Green);
            else if (!item.fits) ui.right(U::Small, 836, y, "Incompatible", Grey);
        }
        ui.put(U::Line, 151, 574, 712, 10);
        const char *help = !bag.count ? "No equipment." : !bag.items[at].fits ? "Equip a one-handed weapon first." : "Choose an item to open Gear.";
        ui.text(U::Small, 173, 608, help, Gold);
        window(892, 82, 270, 340, "Medicines");
        for (unsigned i = 0; i < ActionBar::Medicines; ++i) {
            const f32 y = 147 + i * 42;
            ui.put(U::Sprite(U::Potion + i), 908, y - 23, 32, 32);
            ui.text(U::Small, 948, y, ActionBar::medicine(i).name, White);
            ui.right(U::Small, 1142, y, print("x%u", battle.kit.left[i]).c_str(), Gold);
        }
        ui.text(U::Small, 910, 365, "Set on the action bar in", Pale);
        ui.text(U::Small, 910, 386, "Actions & Traits.", Gold);
    }
    void gearAttributes() {
        window(48, 58, 354, 340, "Gear");
        ui.put(U::Star, 57, 68);
        ui.text(U::Middle, 80, 86, "General Attributes", Gold, Slant);
        ui.put(U::Line, 54, 92, 342, 10);
        ui.text(U::Middle, 62, 126, self.name, White, Slant);
        ui.put(badge(battle.work), 62, 140, 34, 34);
        ui.text(U::Small, 106, 162, print("%s Level: %u", self.work, self.level).c_str(), White);
        const struct { const char *label; int value; Colour tint; } bars[] = {
            {"HP", self.hp, 0xb25d79a0u}, {"MP", self.mp, 0x599377a0u}, {"TP", int(self.tp), 0x599ab9a0u}};
        for (int i = 0; i < 3; ++i) {
            const float x = 55 + i * 114;
            ui.across(x, 188, 111, 24, bars[i].tint, 0xffffff10u);
            ui.text(U::Small, x + 5, 206, bars[i].label, White);
            ui.right(U::Small, x + 105, 206, print("%d", bars[i].value).c_str(), White);
        }
        auto row = [&](int i, const char *label, const std::string &value) {
            float y = 242 + i * 34;
            if (!(i % 2)) ui.fill(55, y - 20, 340, 29, 0xbfc6ff19u);
            ui.text(U::Small, 63, y, label, Pale);
            ui.right(U::Small, 386, y, value.c_str(), White);
        };
        row(0, "Experience", print("%u / %u", self.exp, self.next));
        row(1, "Defense", hero.body ? print("%u", battle.defense()) : "-");
        row(2, "Main Hand", battle.armed ? piece(0).name : "Empty");
        row(3, "Off Hand", battle.shieldOn ? piece(1).name : "Empty");
        row(4, "Gil", print("%u", settings.gil));
    }
    void gearList(u32 index, const std::vector<Row> &items, int at, bool selecting) {
        const Piece p = piece(index);
        window(810, 58, 418, 530, p.place);
        ui.put(p.sign, 827, 66, 28, 28);
        ui.text(U::Small, 864, 86, selecting ? "Select an item" : "Equipped", Gold, Slant);
        ui.put(U::Gil, 1080, 68);
        ui.right(U::Small, 1206, 86, print("%u", settings.gil).c_str(), White);
        ui.fill(822, 106, 394, 184, 0x050719a0u);
        if (selecting) chosen(Items, at, 837, 142, 362, 40, true);
        for (int i = 0; i < int(items.size()); ++i) {
            const Row &r = items[i];
            if (!selecting) {
                const float y = 126 + 22 * i;
                if (i == at) ui.framed(U::Row, 825, y - 19, 388, 28, 10, 10, 10, 10);
                ui.put(itemIcon(i, r.on && !r.value.empty()), 835, y - 16, 19, 19, r.on ? White : Grey);
                ui.text(U::Small, 863, y, r.value.empty() ? "Fixed outfit" : r.value.c_str(), i == at ? White : Pale);
                ui.right(U::Small, 1200, y, r.text.c_str(), i == at ? Gold : Grey);
                continue;
            }
            const float y = 142 + 40 * i;
            if (i + 1 < int(items.size())) ui.put(!index ? weaponIcon(i) : index == 1 ? itemIcon(index, true) : garment(p.bit, i).icon, 844, y - 20, 26, 26);
            ui.text(U::Small, 880, y, r.text.c_str(), at == i ? White : Pale);
            const bool worn = r.on == 1;
            ui.right(U::Small, 1200, y, worn ? "Equipped" : r.value.c_str(), worn ? Green : Gold);
        }
        details(index, selecting ? at : -1, selecting && at + 1 == int(items.size()));
        ui.put(U::Line, 822, 526, 394, 10);
        ui.text(U::Small, 834, 562, selecting ? "Cross confirms. Circle cancels." : "Use the arrows to select a slot.", Pale, Slant);
    }
    void details(u32 slotIndex, int choice, bool remove) {
        const Piece p = piece(slotIndex);
        const bool comparing = choice >= 0, main = p.bit == Slots;
        const bool armed = settings.worn >> Slots & 1;
        const bool on = p.bit == OffHand ? battle.shieldOn : bool(settings.worn >> p.bit & 1);
        const float x = 822;
        ui.put(U::Line, x, 296, 394, 12);
        ui.text(U::Small, x + 10, 330, comparing ? "Equipment Comparison" : "Equipment Details", Gold, Slant);
        ui.fill(x, 342, 394, 174, 0x07091e99u);
        for (int i = 0; i < 5; i += 2) ui.fill(x, 344 + i * 34, 394, 32, 0xa6b1e71cu);
        auto line = [&](int row, const char *label, const std::string &value, Colour colour = White) {
            ui.text(U::Small, x + 12, 366 + row * 34, label, Pale);
            ui.right(U::Small, x + 382, 366 + row * 34, value.c_str(), colour);
        };
        auto stat = [&](int row, const char *label, int before, int after, bool delay = false) {
            const int change = after - before;
            const Colour colour = !change ? White : (change > 0) != delay ? Green : Red;
            if (delay) line(row, label, change ? print("%.1f to %.1fs (%+.1f)", before * .1, after * .1, change * .1) : print("%.1fs", after * .1), colour);
            else line(row, label, change ? print("%d to %d (%+d)", before, after, change) : print("%d", after), colour);
        };
        const char *name = remove || (!comparing && !on) ? "Empty" : main && comparing ? gear.sets[choice].name : comparing && p.bit < Slots ? garment(p.bit, choice).name : p.name;
        if (p.bit >= Slots && battle.work >= gear.sets.size()) return line(0, p.place, "Unavailable");
        if (p.bit < Slots && (!hero.body || !(hero.body->wardrobe >> p.bit & 1))) return line(0, p.place, "Fixed outfit");
        line(0, p.place, name, Gold);
        if (p.bit < Slots) {
            const int guard = Battle::guard(p.bit), total = battle.defense();
            const bool wear = comparing ? !remove : on;
            stat(1, "Slot Defense", on ? guard : 0, wear ? guard : 0);
            stat(2, "Total Defense", total, GearStats::defense(total, guard, on, wear));
            return;
        }
        const auto *next = GearStats::find(name);
        if (next) line(1, "Level", print("%d", next->level));
        if (!main) {
            line(2, "Main Hand", armed ? gear.sets[battle.work].name : "Empty");
            line(3, "Shield block", next ? "Enabled" : "Unavailable", next ? Green : Grey);
            return;
        }
        const auto *old = armed ? GearStats::find(p.name) : nullptr;
        if ((!old && armed) || (!next && !remove && (on || comparing))) return line(2, "Catalog", "Unknown");
        if (!old && !next) return;
        stat(2, "Damage", old ? old->damage : 0, next ? next->damage : 0);
        if (old && next) stat(3, "Delay", old->tenths, next->tenths, true);
        else line(3, "Delay", next ? print("%.1fs", next->tenths * .1) : "None");
        if (next) {
            const Equipment &set = gear.sets[comparing ? u32(choice) : battle.work];
            line(4, "Off Hand", set.count == 2 && settings.shield ? set.other : "Empty");
        } else line(4, "Off Hand", "Empty");
    }
    // Windows grow out of their middle when they open, and fade when they close.
    void opening(f32 age, f32 x, f32 y) { const f32 k = soft(age / .16f); ui.way = {}, ui.way.much = k, ui.way.zoom = .93f + .07f * k, ui.way.x = x, ui.way.y = y; }
    void page(const Opened &o, bool front, bool chart, bool closing) {
        const std::vector<Row> all = rows(o.page);
        const f32 tall = 40 + 26 * all.size();
        if (closing) { const f32 k = 1 - o.age / .14f; ui.way = {}, ui.way.much = k, ui.way.zoom = .97f + .03f * k, ui.way.x = 640, ui.way.y = 300; }
        else opening(o.age, o.page == Attributes || o.page == Config || o.page == Support || o.page == Party || o.page == Journal || o.page == Leves || o.page == Offer ? 270 : 640, 250);
        switch (o.page) {
        case Main:
            ui.way = {};
            ui.way.much = closing ? 1 - o.age / .14f : fminf(1, o.age / .22f);
            ui.way.right = closing ? 320 * (o.age / .14f) * (o.age / .14f) : 320 * (1 - soft(o.age / .26f));
            if (!chart) menu(o.at, front);
            break;
        case Attributes: attributes(); break;
        case Map: ui.way.zoom = 1, large(); break;
        case Actions: drawActions(); break;
        case Inventory: bagList(all, o.at, front); break;
        case Items:
            gearList(changing, all, o.at, true);
            break;
        case Gear: {
            gearAttributes();
            if (front) gearList(o.at, all, o.at, false);
            static const float centres[Pieces][2] = {{474, 224}, {770, 224}, {632, 148}, {474, 306}, {770, 306}, {474, 388}, {770, 388}, {632, 588}};
            for (int i = 0; i < Pieces; ++i) {
                const float x = centres[i][0], y = centres[i][1];
                const bool selected = o.at == i;
                if (selected) ui.fill(x - 30, y - 30, 60, 60, Gold);
                ui.fill(x - 27, y - 27, 54, 54, 0x382913ffu);
                ui.fill(x - 25, y - 25, 50, 50, selected ? 0xffe7aaffu : 0xcab585eeu, 0x948363eeu);
                ui.put(itemIcon(i, all[i].on && !all[i].value.empty()), x - 20, y - 20, 40, 40, all[i].on && !all[i].value.empty() ? White : 0x463a2880u);
                if (selected && front) cursor(x - 25, y);
            }
            panel(494, 53, 276, 46);
            ui.centred(U::Middle, 632, 83, piece(o.at).place, Gold, Slant);
            ui.centred(U::Small, 640, 216, self.name, White, Slant);
            thin(596, 226, 88, float(self.hp) / self.mostHp, 0xf0a4acffu);
            const char *hint = "Right stick rotates the view.";
            if (piece(o.at).bit == OffHand && all[o.at].later) hint = "Requires a one-handed weapon.";
            else if (all[o.at].later) hint = "This outfit is fixed.";
            else if (o.at < 2 && (battle.fighting() || battle.engaged >= 0 || battle.blow >= 0 || battle.fallen)) hint = "Cannot change weapons now.";
            if (!front) hint = "Choose equipment.";
            panel(461, 625, 342, 40);
            ui.centred(U::Small, 632, 651, hint, Pale);
            break;
        }
        case Party: {
            window(90, 92, 400, tall + 90, "Party"), list(o.page, all, o.at, 102, 120, 376, 26, front);
            f32 b = 132 + 26 * all.size();
            for (const std::string &l : ui.lines(U::Small, "She walks with you and helps in every fight that you begin. If she falls she gets up again when it is over.", 366)) ui.text(U::Small, 112, b, l.c_str(), Pale), b += 19;
            break;
        }
        case Leves: {
            const Leve::Plate &is = Leve::plate(o.at);
            window(90, 92, 520, tall + 60, "Leve Selection"), list(o.page, all, o.at, 102, 120, 496, 26, front);
            ui.text(U::Small, 112, 128 + 26 * all.size(), is.client, Pale, Slant), ui.text(U::Small, 112, 150 + 26 * all.size(), where(is, ", ").c_str(), Gold, Slant);
            break;
        }
        case Journal: case Offer: sheet(o.page, all, o.at, front); break;
        case Hard: window(470, 200, 340, tall + 26, "Difficulty"), list(o.page, all, o.at, 482, 228, 316, 26, front), ui.text(U::Small, 492, 232 + 26 * all.size(), print("You are of level %u.", self.level).c_str(), Grey, Slant); break;
        case Reward: reward(all, o.at, front); break;
        case Teleport: window(470, 150, 340, tall, "Teleport"), list(o.page, all, o.at, 482, 178, 316, 26, front); break;
        case Places: window(540, 236, 330, tall, title()), list(o.page, all, o.at, 552, 264, 306, 26, front); break;
        case Config:
            window(90, 92, 400, tall, "Configuration"), list(o.page, all, o.at, 102, 120, 376, 26, front);
            if (front && o.at == 15) {
                panel(507, 444, 413, 89);
                ui.text(U::Small, 521, 465, "Attack", Gold, Slant);
                ui.put(U::Cross, 522, 473), ui.text(U::Small, 550, 490, "Tap to strike. Hold for a stronger blow.", White);
                ui.text(U::Small, 522, 516, "L1   Weapon drawn? Hold to guard. Aim for gold.", White);
            }
            break;
        case Support: window(90, 92, 400, tall + 26, "Support Desk"), list(o.page, all, o.at, 102, 120, 376, 26, front), ui.text(U::Small, 112, 124 + 26 * all.size(), o.at == 3 ? "Left/right to cycle. X for Johnny." : "Left and right change what is chosen.", Grey, Slant); break;
        case Return: question(o.page, "Do you wish to return?", {all[0].text, all[1].text}, o.at, 640, 400, 300, front); break;
        case Quit: question(o.page, "Do you wish to leave the game?", {all[0].text, all[1].text}, o.at, 640, 400, 300, front); break;
        default: break;
        }
        ui.way = {};
    }
    // Puts the next picture's together, after the camera and the people are where they belong.
    void show(f32 seconds) {
        step = seconds, clock += seconds, arrived += seconds, aimed_ += seconds, flash += seconds, talk.age += seconds, full = fminf(1, full + seconds * .9f);
        if (talking()) {
            if (!there(talk.who)) end();
            else talk.shown += 48 * seconds, asking = choosing() ? asking + seconds : 0;
        }
        fought();
        if (targeting.member >= 0 && (!battle.ally.with || !there(targeting.member) || targeting.member != battle.ally.who))
            targeting.member = Targeting::None;
        if (target >= 0 && part(target) == Crowd::Friend && !battle.ally.with) letGo();
        striking = battle.foe() && s32(battle.foe()->who) == target ? striking + seconds : 0;
        if (there(target)) {
            bool now = gearOpen() || talking() || part(target) == Crowd::Friend || (battle.foe() && s32(battle.foe()->who) == target);
            for (const Seen &s : seen) now = now || s.p == &crowd.people[target];
            lost = now ? 0 : lost + seconds;
            if (lost > 1.5f || dead(target) || (!talking() && walking && away(target) > TargetOrder::range)) {
                if (dead(target) && onward()) {}
                else if (battle.recipient != Battle::Automatic) aimAt(-1), targeting.locked = false; // He is choosing whom to cure.
                else if (battle.foe() && s32(battle.foe()->who) != target) aimAt(battle.foe()->who);
                else letGo();
            }
        } else if (target != Targeting::None && !selected(target)) letGo();
        darts.follow(targeting.tracking() && target >= 0, seconds);
        for (Opened &o : opened) o.age += seconds;
        for (Opened &o : closed) o.age += seconds;
        closed.erase(std::remove_if(closed.begin(), closed.end(), [](const Opened &o) { return o.age >= .14f; }), closed.end());
        ui.begin();
        shine.who = nullptr;
        if (!ui) return;
        if (!opened.empty() && opened.back().page == Actions) {
            page(opened.back(), true, false, false);
            return;
        }
        if (gearOpen()) {
            if (settings.log) written();
            for (const Opened &o : opened) if (o.page == Gear || o.page == Items) page(o, &o == &opened.back(), false, false);
            return;
        }
        flames(), lights(), light();
        const bool chart = charting();
        if (!hidden && !chart) aimedAt();
        if (!hidden && !(chart && opened.back().age > .16f)) {
            plates();
            if (settings.log) written();
            about();
            if (settings.chart) around();
            if (!talking() && opened.empty()) aimed(), skills(), mates();
            if (!talking()) guild();
            numbers();
            banner(), ended();
            if (talking()) dialogue();
            gone();
        }
        if (settings.rate) ui.text(U::Middle, 40, battle.leve.state == Leve::Running ? 146 : 52, print("%.0f", rate).c_str(), rate > (settings.half ? 28.5f : 57) ? Green : rate > (settings.half ? 24 : 29) ? Gold : Red);
        for (size_t i = 0; i < opened.size(); i++) page(opened[i], i + 1 == opened.size(), chart && i + 1 < opened.size(), false);
        for (const Opened &o : closed) if (o.page != Gear && o.page != Items) page(o, false, false, true);
    }
    // The large map moves with the stick and grows with the triggers.
    void look(f32 x, f32 z, f32 nearer, f32 seconds) {
        view.scale = fmaxf(.25f, fminf(1.2f * ui.chart.metres * ui.chart.side / 720, view.scale * expf(-nearer * 1.6f * seconds)));
        view.x += x * 520 * view.scale * seconds, view.z -= z * 520 * view.scale * seconds;
        const f32 side = ui.chart.metres * ui.chart.side;
        view.x = fmaxf(ui.chart.x, fminf(ui.chart.x + side, view.x)), view.z = fmaxf(ui.chart.z, fminf(ui.chart.z + side, view.z));
    }
};
