#pragma once
// What one can be, and what one can do as that. As in the game the weapon in the hand decides: with a gladius he is a gladiator, with a spear a
// lancer. A class is one row of work() and five skills here, one row of SETS in tools/fight.py for its weapon and motions, and its signs in
// tools/ui.py and sounds in tools/sound.py. docs/equipment.md goes through all of it. Nothing here draws or knows of the PS3.
//
// The five actions now open over levels 1 to 5. Base costs, waits and strength are those of 1.23b. How a rule works out in numbers is ours, as the game's server knew that.
// The words are ours, too.

struct Armoury {
    enum Work { Lancer, Gladiator, Conjurer, Thaumaturge, Works }; // In the order of SETS in tools/fight.py
    enum { Skills = 5 };                    // Of every class, for the bar and the gauges
    // What is special about a skill, one bit each
    enum Rule {
        Sure = 1,        // Never misses,
        SureInFront = 2, // or not from the front.
        AfterMiss = 4,   // Only right after he has missed
        AfterBlock = 8,  // Only right after his shield has caught a blow
        Behind = 16,     // Often critical from behind
        Daze = 32,       // Three times out of four the enemy stands dazed
        Alone = 64,      // For himself. It needs no target and hits nobody.
        Blood = 128,     // Costs HP, and the next skill is stronger
        Rampart = 256,   // Less harm for a minute, for his companion as well if she is near
        Boon = 512,      // His shield catches more for half a minute
        Heal = 1024, Protect = 2048, Cleric = 4096, Medicine = 8192, Parsimony = 16384, Necrogenesis = 32768
    };
    struct Skill {
        const char *name, *what;
        unsigned level, tp;
        float again;    // Seconds until it can be used again
        unsigned power; // 100 is as much as nothing special.
        int act;        // One of Body::Act
        unsigned rules;
        int after;      // Stronger right after this one, or -1
        // By the schedule of the skill in client/vfx: in which frame its sound begins, in which it calls its target, and how many frames later
        // the damage comes. A 0 for `lands` leaves that to ui.ui, which has it for the lancer.
        float sounds, lands, late;
        unsigned mp = 0;
    };
    struct Class {
        const char *name, *plain; // For the interface, and in the middle of a sentence
        bool shield;              // Whether there is something in the other hand that can catch a blow
        bool blade;               // Whether it cuts. Otherwise it stabs.
        unsigned order[Skills];   // Which skill stands where on the bar
    };
    static const Class &work(unsigned w) {
        static const Class all[Works] = {{"Lancer", "lancer", false, false, {0, 1, 2, 4, 3}}, {"Gladiator", "gladiator", true, true, {0, 1, 2, 3, 4}},
                                          {"Conjurer", "conjurer", false, false, {0, 1, 2, 3, 4}},
                                          {"Thaumaturge", "thaumaturge", false, false, {0, 1, 2, 3, 4}}};
        return all[w < Works ? w : 0];
    }
    // Acts by their number, as this file knows nothing of bodies. battle.h checks them.
    enum Act { Slash = 5, Thrust = 6, Able = 7, BoonAct = 14 };
    static const Skill &skill(unsigned w, unsigned i) {
        static const Skill all[Works][Skills] = {
            {{"True Thrust", "A quick thrust. From the front it never misses.", 1, 1000, 10, 105, Thrust, SureInFront, -1, 28, 0, 1},
             {"Vorpal Thrust", "A strong thrust. From behind it is often critical, and right after True Thrust it is stronger.", 2, 1500, 20, 130, Thrust, Behind, 0, 0, 0, 2},
             {"Feint", "Never misses, but can only be used right after a miss.", 3, 250, 10, 89, Thrust, Sure | AfterMiss, -1, 0, 0, 0},
             {"Heavy Thrust", "Three times out of four the enemy stands dazed for 4 seconds.", 5, 1500, 20, 116, Slash, Daze, -1, 0, 0, 6},
             {"Blood for Blood", "Costs a tenth of your HP. Your next skill hits half as hard again.", 4, 0, 60, 0, Able, Alone | Blood, -1, 0, 0, 0}},
            {{"Fast Blade", "A quick cut. Savage Blade is stronger right after it.", 1, 1000, 10, 105, Slash, 0, -1, 0, 30, 1},
             {"Savage Blade", "A savage cut, stronger right after Fast Blade.", 5, 1000, 30, 105, Slash, 0, 0, 20, 34, 0},
             {"Phalanx", "Never misses, but can only be used right after your shield has caught a blow.", 3, 250, 5, 92, Slash, Sure | AfterBlock, -1, 27, 30, 2},
             {"Rampart", "Reduce damage taken for one minute. Enhanced Rampart also guards nearby allies.", 2, 0, 120, 0, Able, Alone | Rampart, -1, 0, 0, 0},
             {"Aegis Boon", "For 30s, widen the L1 guard window. With Stamina off, block more often.", 4, 0, 60, 0, BoonAct, Alone | Boon, -1, 0, 0, 0}},
            {{"Stone", "Strike a foe within 20 yalms with earth. Takes two seconds.", 1, 0, 6, 95, Slash, Sure, -1, 10, 60, 13, 75},
             {"Cure", "Confirm, choose a party member with the arrows and confirm again. Range 20 yalms. Cast 2s.", 2, 0, 5, 0, Slash, Alone | Heal, -1, 10, 60, 0, 40},
             {"Aero", "Strike a foe within 20 yalms with wind. Takes three seconds.", 3, 0, 6, 80, Thrust, Sure, -1, 10, 90, 0, 75},
             {"Protect", "For five minutes you and a nearby companion take less harm. Takes three seconds.", 4, 0, 30, 0, Thrust, Alone | Protect, -1, 10, 90, 0, 80},
             {"Cleric Stance", "Strengthen attack spells and weaken Cure. Use again to leave the stance.", 5, 0, 30, 0, Able, Alone | Cleric, -1, 0, 0, 0}},
            {{"Thunder", "Strike one foe with lightning. Range 20 yalms. Cast 2s.", 1, 0, 6, 105, Slash, Sure, -1, 10, 60, 10, 75},
             {"Parsimony", "Halve the MP cost of your next attack spell.", 2, 0, 90, 0, Able, Alone | Parsimony, -1, 0, 0, 0},
             {"Blizzard", "Strike one foe with ice. Range 20 yalms. Cast 3s.", 3, 0, 10, 80, Thrust, Sure, -1, 10, 90, 1, 90},
             {"Necrogenesis", "Recover half the damage of your next attack spell as HP.", 4, 0, 90, 0, Able, Alone | Necrogenesis, -1, 0, 0, 0},
             {"Fire", "Strike one foe with fire. Range 20 yalms. Cast 3s.", 5, 0, 8, 95, Thrust, Sure, -1, 10, 90, 8, 105}}};
        return all[w < Works ? w : 0][i < Skills ? i : 0];
    }
    struct Trait { const char *name, *effect; unsigned level; };
    static const Trait &trait(unsigned work, unsigned row) {
        static const Trait all[Works][2] = {
            {{"Enhanced Physical Attack Power", "Attack +8", 8}, {"Store TP", "TP gain +5%", 12}},
            {{"Enhanced Physical Defense", "Defense +8", 8}, {"Enhanced Rampart", "Party effect", 12}},
            {{"Greater Healing", "Healing +8", 8}, {"Greater Enhancing Magic", "Enhancing +8", 12}},
            {{"Greater Magic Attack", "Spell damage +8%", 8}, {"Greater MP Efficiency", "Attack spells cost 5 MP less", 12}}};
        return all[work][row];
    }
    static bool learned(unsigned work, unsigned level, unsigned kind, unsigned row) {
        return work == kind && level >= trait(kind, row).level;
    }
    // How often a shield catches a blow from the front, how much still comes through, and what Rampart leaves of it. Ours.
    // A tie goes to the caster. Compare shares so that different maximum HP do not bias the choice.
    static bool cureCompanion(int hp, int most, int other, int otherMost) {
        return other > 0 && other * most < hp * otherMost;
    }
    static int cure(int hp, int most, unsigned level, bool cleric) {
        const int after = hp + (cleric ? 4 : 8) * int(level);
        return after < most ? after : most;
    }
    static constexpr float SpellRange = 20;
    static constexpr float BoonWindow = .6f, Often = .2f, OftenBoon = .7f, Spared = .75f, Near = 8;
    // Five levels either way keep timing more important than gear.
    static float through(bool timed, bool held, bool shield, int advantage) {
        if (!timed && !held) return shield ? .4f : 1; // Passive block with Stamina off.
        const int spared = timed ? (shield ? 40 : 25) : (shield ? 20 : 10);
        const int adjustment = advantage < -5 ? -5 : advantage > 5 ? 5 : advantage;
        return (100 - spared - adjustment) / 100.f;
    }
    enum { RampartLasts = 60, BoonLasts = 30, Chance = 8 }; // Seconds. Chance: how long one can follow up on a miss, a block or a skill
};
