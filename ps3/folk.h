#pragma once
// Who the people are and what they say. All of it is made up for this viewer, none of it is from the game. When the viewer signs
// in to the server, names and words will come from there.
#include <string.h>
#include <ppu-types.h>

struct Folk {
    // In the order of CAST in tools/chara.py, him first.
    static const char *people(u32 cast) {
        static const char *const all[] = {"Midlander, man", "Midlander, woman", "Miqo'te, woman", "Johnny Carbuncle", "Elezen, man", "Roegadyn, man", "Midlander, woman", "Highlander, man", "Lalafell, woman", "Elezen, woman",
                                          "Midlander, man", "Miqo'te, woman", "Roegadyn, man", "Lalafell, man", "Elezen, woman", "Elezen, man", "Midlander, woman", "Lalafell, woman", "Highlander, man", "Miqo'te, woman", "Midlander, man"};
        return cast < sizeof all / sizeof *all ? all[cast] : "Somebody";
    }
    // Of the one who is number i of the crowd, which goes through the cast without him again and again.
    static const char *name(u32 i) {
        static const char *const all[] = {"Maribel", "H'naya", "Popokuli", "Aurcelain", "Ahldwyrm", "Edlyne", "Gundric", "Mimiruna", "Vivienel", "Osbert", "K'shuri", "Brynhaswyn", "Dodorimo", "Ysolaine", "Renaulaix", "Rosamund", "Lululani", "Haldred", "J'mihra", "Wystan",
                                          "Clemence", "T'khali", "Nanagaro", "Fulquerand", "Skaetwyrm", "Annora", "Torgar", "Kikimeya", "Celestaine", "Edric", "V'lenne", "Blyssthal", "Zozobari", "Oriane", "Guillemaux", "Hester", "Pepenara", "Radulf", "S'oryn", "Aldous", "Linnet"};
        return all[i % (sizeof all / sizeof *all)];
    }
    // What they say in passing. An empty line begins another page.
    static const char *word(const char *map, u32 i) {
        static const char *const city[] = {
            "Mind your purse in this crowd, adventurer. The quickest hands in the city belong to people who smile.",
            "Every road in Thanalan ends at these gates, they say. My feet would agree.",
            "The lamps burn all night, and so do the ledgers. That is the whole of the city for you.",
            "I had a stall by the steps once. Then the man next to me began to sell the same thing, for less, and louder.",
            "You have the look of somebody who means to go far. Then take more water than that.",
            "It looks as if the wind will turn. When the dust comes, shut your mouth and hold on to your hat.",
            "My grandmother walked here from the coast with nine children and one waterskin. I complain about the stairs.",
            "There is honest work to be had, if you can live with what honest work pays.",
            "Do not stand in the sun at midday. The stones here remember it until midnight.",
            "I am waiting for a friend. He is always late, and always worth it.",
            "Did you see the moon come up over the walls? No? Stay until evening, then. It costs nothing, which is rare here.",
            "If somebody offers you a map to a silver vein, ask why he is not digging.",
            "I was an adventurer myself. I still have most of my fingers.",
            "The best soup in the city is two streets down. The second best is a long way off.",
            "Keep to the shade, keep to the left, and never pay the first price.",
            "They swept the square this morning. By now you would not know it."};
        static const char *const field[] = {
            "The city is that way. The trouble is every other way.",
            "Drink before you are thirsty. Out here that is the only rule there is.",
            "I have been following these tracks since dawn. I am beginning to think that they are mine.",
            "At night you can see fires on the ridge. I have never met anybody who lit one.",
            "The marmots are bold this year. One of them went off with my lunch, and he looked back at me.",
            "The road is safe enough while there are two of you. Do you have a companion?"};
        static const char *const mine[] = {
            "Watch your head. The roof does not watch it for you.",
            "Down here you can tell the time by how tired you are.",
            "Knock on the props as you go by. If one of them sounds hollow, do not knock again.",
            "It is cool, it is quiet, and nobody sells anything. I have come to like it."};
        static const char *const port[] = {
            "Mind the wet stone by the edge. It has taken better boots than yours, and the people in them.",
            "They say the city was a ship once. On nights with wind I can believe it: everything creaks.",
            "Up is the tavern, down is the harbour, and whoever stands on the stairs is in the way.",
            "I sail on the evening tide. I have been saying so for three years, mind you.",
            "Do you smell that? Tar, salt and fried fish. If it ever smells of anything else, run.",
            "The lift is quicker, the stairs are honest. I take the lift.",
            "Never play cards with somebody who has a parrot. The parrot is the one who cheats.",
            "My brother went to look for treasure and came home with a goat. Mother likes the goat better.",
            "If they ask you what is in the crate, it is turnips. It is always turnips.",
            "You can see three islands from the plaza when the air is clear, and four when you have been to the tavern.",
            "The gulls here work in pairs. One looks at you, and the other one has your bread.",
            "We have a law for everything and a boat for whoever does not like it.",
            "I mend nets. Everybody laughs until theirs has a hole in it.",
            "The bell rings when a ship comes in. When it does not stop ringing, that is something else."};
        static const char *const coast[] = {
            "Stay on the high ground if you can. Down there the dodos think that everything is theirs.",
            "A dodo does nothing to you until you do something to it. Then it does not stop, though.",
            "There is a big one up by the rocks. We call him Old Stumpfoot. He has three of my buckets.",
            "Hit them from behind if you can get there. They turn slowly, and they are not proud of their backs.",
            "The wind smells of rain and of sheep. It will be the sheep.",
            "I counted eleven dodos from here yesterday. Today there are ten and one lancer who limps.",
            "If you miss with that thing, do not stand there and be sorry. Feint, and it will not see the second one coming.",
            "The bay is to the south. Follow the slope until your feet are wet."};
#define ONE(a) return a[(i * 7 + 3) % (sizeof a / sizeof *a)]
        if (!strcmp(map, "uldah")) ONE(city);
        if (!strcmp(map, "mine")) ONE(mine);
        if (!strcmp(map, "limsa")) ONE(port);
        if (!strcmp(map, "lower-la-noscea")) ONE(coast);
        ONE(field);
#undef ONE
    }
    // The first one of a group has time for questions.
    enum { Questions = 4 };
    static bool asks(u32 i, u32 group, u32 many) { return many > 1 && i == group; }
    static const char *greeting() { return "New here, are you? I can always tell by the neck: it is bent back to look at the rooftops.\n\nAsk away, if there is something you want to know."; }
    static const char *question(u32 q) {
        static const char *const all[Questions] = {"Where am I?", "What does an adventurer do here?", "What is a guildleve?", "Nothing, thank you."};
        return all[q];
    }
    static const char *answer(const char *map, u32 q) {
        if (q == 0 && !strcmp(map, "limsa")) return "In Limsa Lominsa, where the sea ends and the stairs begin. It stands on rocks, and the rocks stand on luck.\n\nThe tavern is at the top. If you are lost, climb. If you are still lost, stay there and have something warm.";
        if (q == 0 && !strcmp(map, "lower-la-noscea")) return "In Lower La Noscea. This is Cedarwood, and there is not much more to it than you see: some grass, some rocks and a good many dodos.\n\nThe city lies to the west, a long walk along the cliffs.";
        if (q == 0) return !strcmp(map, "uldah") ? "In Ul'dah, the jewel of the desert, as those call it who own a part of it. The rest of us call it home.\n\nIf you lose your way, follow the ring. It brings everybody back in the end." :
                           !strcmp(map, "mine") ? "Under Thanalan, and deeper than I like. The way out is up. Whenever you are not sure, go up." : "In Central Thanalan, half a day from the city if your boots are good. Keep the walls in sight and you will not go astray.";
        if (q == 1) return "Whatever nobody else cares to do. You carry things, you guard things, and now and then you hit things.\n\nIt is not a bad life. You meet people. You are meeting me, for one.";
        if (q == 2) return "A plate of glass and lead, with a saint on it and a promise in it: somebody needs a hand, and somebody else will pay for that.\n\nIdrielle keeps the plates. You find her by the docks of Limsa Lominsa, and in Cedarwood. Look for the sign beside her name.";
        return "Then fare you well. Mind the steps.";
    }

    // Whoever has the guildleves, and what one can ask her
    static const char *clerk() { return "Idrielle"; }
    enum { ClerkQuestions = 3 };
    static const char *clerkGreeting() { return "Plates, glass and promises. What can I do for you, adventurer?"; }
    static const char *clerkQuestion(u32 q) { static const char *const all[ClerkQuestions] = {"Show me your guildleves.", "How does this work?", "Nothing, thank you."}; return all[q]; }
    static const char *clerkAnswer(u32 q) {
        if (q == 0) return "You still carry one. One plate at a time: they are made of glass, and so are most promises.";
        if (q == 1) return "You take a plate and go where it says. Open your journal there and begin. Then the clock runs, and what you are after shows itself.\n\nBe done in time and you are paid on the spot. If not, the plate goes dark for a moment, and you may try again.\n\nAnd do not go alone. K'rhesa has been looking for somebody to walk with.";
        return "Come back when you feel brave. Or poor. Most people come when they are poor.";
    }
    // His companion, when there is nothing to do
    static const char *friendly(u32 i) {
        static const char *const all[] = {"I hit what you hit. That is the whole of my plan, and it has worked so far.", "You go first. You have the better hat.", "If one of them turns to me, stab it in the back. I will do the same for you.",
                                          "Dodo again tonight? I do not mind. I only ask.", "My mother wanted me to mend nets. I told her that nets do not pay by the plate."};
        return all[i % (sizeof all / sizeof *all)];
    }
};
