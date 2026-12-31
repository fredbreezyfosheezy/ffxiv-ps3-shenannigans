#!/usr/bin/env python3
"""patch.py play|look MAIN.CPP OUT.CPP: puts what a check needs into a copy of main.cpp. ps3/main.cpp itself stays as it is.
Every place it looks for has to be there exactly once. If an assert stops it, main.cpp has changed there: mend it here."""
import os, sys
what, come, go = sys.argv[1:4]
s=open(come).read()

if what == 'play':
    # Twelve times a second or so: where he is, whom he aims at, and how the fight goes
    a="        if (!people.away) battle.live(seconds);\n"; assert s.count(a)==1
    s=s.replace(a,a+'''        { static int n = 0; if (++n % 12 == 0) { const Battle::Foe *f = battle.foe(); f32 near = 1e9f; s32 who = -1; for (u32 i = 0; i < battle.foes.size(); i++) if (battle.foes[i].state != Battle::Dead && battle.gap(battle.foes[i]) < near) near = battle.gap(battle.foes[i]), who = i;
            printf("PLAY %4d %s at %.1f %.1f yaw %.2f cam %.2f speed %.1f, target %d engaged %d %s, nearest %d at %.1f, foe hp %d state %d, his hp %d tp %u act %d, lvl %u exp %u, drawn %d fallen %d opened %u wish %d\\n", n, names[at].c_str(), hero.at[0], hero.at[2], hero.yaw, camera.yaw, hero.speed, play.target, battle.engaged, play.talking() ? "talking" : "", who, near, f ? f->hp : -1, f ? f->state : -1, battle.self.hp, battle.self.tp, hero.act.which, battle.self.level, battle.self.exp, battle.drawn, battle.fallen, u32(play.opened.size()), play.wish.what); } }
''')
    if os.environ.get('FAST'): s=s.replace("    for (u32 n = 0; n < names.size() && running; n++) {\n        curtain","    for (u32 n = 0; n < 0u && running; n++) {\n        curtain")

if what == 'look':
    # One map, him at a place, buttons as letters, and whole pictures. The letters are in the note of look.sh.
    a="        if (!open(n)) { failed = 3; continue; }\n"; assert s.count(a)==1
    s=s.replace(a,'''        if (n != u32(atoi(getenv("MAP")))) continue;
'''+a+'''        {
            if (getenv("NOWORLD")) map.head.models = 0;
            sky.hour = getenv("HOUR") ? atof(getenv("HOUR")) : 14.87f, sky.clock = 40, sky.live(0, false); walking = !getenv("FLYING"); if (getenv("SPOT") && *getenv("SPOT")) go(atoi(getenv("SPOT")));
            if (getenv("AT")) { f32 x, z; sscanf(getenv("AT"), "%f,%f", &x, &z); const bool ok = hero.put(ground, x, z); printf("LOOK %s at %.1f %.1f %.1f\\n", ok ? "stands" : "CANNOT STAND", hero.at[0], hero.at[1], hero.at[2]); battle.ally.weapons.drop(), crowd.leave(poses), gathered(); } play.hidden = getenv("HIDE") != nullptr; if (getenv("CUTS")) sscanf(getenv("CUTS"), "%f,%f,%f", &cuts.small, &cuts.plants, &cuts.coarse);
            if (getenv("SHADE")) play.settings.shade = atoi(getenv("SHADE")), play.settings.creases = getenv("CREASES") != nullptr, play.apply();
            wear(getenv("ME") ? atoi(getenv("ME")) : play.settings.me); if (getenv("CLASS")) play.settings.work = atoi(getenv("CLASS")), play.classed(), printf("LOOK he is a %s\\n", battle.self.work); if (getenv("ALONE")) people.away = true; play.arrived = getenv("ARRIVED") ? atof(getenv("ARRIVED")) : 1e9f; play.rate = 59.6f; if (atof(getenv("YAW")) > -90) camera.yaw = hero.yaw = atof(getenv("YAW")); camera.pitch = atof(getenv("PITCH"));
            play.say("Welcome to Eorzea!", Play::Hello);
            for (int i = 0; i < 30; i++) crowd.live(ground, &hero, 1 / 30.f), hero.step(ground, 0, 0, 0, 1 / 30.f);
            bool fixed = false; auto see = [&]() { if (walking && !fixed) camera.follow(hero.at, far, hero.body->tall * hero.size * .96f); pose(); };
            auto tick = [&](float x, float z, int how, float dt) { crowd.live(ground, &hero, dt), battle.live(dt), hero.step(ground, x, z, battle.rooted() ? 0 : how, dt, &crowd.people); see(); play.show(dt); };
            see(); play.show(.02f);
            for (const char *k = getenv("KEYS"); *k; k++) {
                if (*k == '.') { for (int i = 0; i < 3; i++) crowd.live(ground, &hero, 1 / 30.f), hero.step(ground, 0, 0, 0, 1 / 30.f); see(); play.show(.1f); continue; }
                if (*k == 'r' || *k == 'w' || *k == 's' || *k == 'l') { static float way = hero.yaw; if (*k == 'l') way += .35f; for (int i = 0; i < 6; i++) { crowd.live(ground, &hero, 1 / 60.f), hero.step(ground, sinf(way), cosf(way), *k == 's' ? 0 : *k == 'w' ? 1 : 2, 1 / 60.f); see(); play.show(1 / 60.f); } continue; }
                if (*k == ',') { tick(0, 0, 0, 1 / 30.f); continue; }
                if (*k == ';') { for (int i = 0; i < 30; i++) tick(0, 0, 0, 1 / 30.f); continue; }
                if (*k == 'E' && !battle.foes.empty()) { // Next to a dodo: FOE says which one
                    const Battle::Foe &f = battle.foes[getenv("FOE") ? atoi(getenv("FOE")) : 0]; const Person &p = battle.body(f); const float a = getenv("SIDE") ? atof(getenv("SIDE")) : p.yaw, d = getenv("AWAY") ? atof(getenv("AWAY")) : 2.2f;
                    for (int i = 0; i < 16; i++) if (hero.put(ground, p.at[0] + d * sinf(a + i * .39f), p.at[2] + d * cosf(a + i * .39f))) break;
                    hero.yaw = atan2f(p.at[0] - hero.at[0], p.at[2] - hero.at[2]), camera.yaw = hero.yaw + (getenv("TURN") ? atof(getenv("TURN")) : .7f), camera.pitch = atof(getenv("PITCH")); see(); play.aimAt(f.who); continue; }
                if (*k == 'G') { for (Battle::Foe &f : battle.foes) printf("LOOK foe %s hp %d/%d state %d at %.1f %.1f gap %.2f bite %d act %d how %d\\n", Battle::kind(f.kind).name, f.hp, f.most, f.state, battle.body(f).at[0], battle.body(f).at[2], battle.gap(f), f.bite, battle.body(f).act.which, f.how); printf("LOOK he hp %d tp %u act %d much %.2f manner %d drawn %d engaged %d swing %.2f blow %d level %u exp %u speed %.2f\\n", battle.self.hp, battle.self.tp, hero.act.which, hero.act.much, hero.manner, battle.drawn, battle.engaged, battle.swing, battle.blow, battle.self.level, battle.self.exp, hero.speed); continue; }
                if (*k == 'K') { battle.self.hp = 3; continue; }
                if (*k == 'V') { battle.leve.take(getenv("LEVE") ? atoi(getenv("LEVE")) : 0); printf("LOOK a guildleve %s\\n", battle.begin(0) ? "begins" : "CANNOT begin"); continue; }
                if (*k == 'b') { if (hero.body->acts[Body::Guard]) hero.perform(Body::Guard); continue; }
                if (*k == 'P') { battle.self.tp = 3000; continue; }
                if (*k == 'p') { static int n = 0; see(), play.show(.001f); draw(); char name[32]; sprintf(name, "p%d.ppm", n++); save(name, 1); flip(); continue; }
                if (*k == 'F') { fixed = !fixed; continue; }
                if (*k == 'm') { play.show(.04f); continue; }
                if (*k == 'c') { camera.yaw += .785f; continue; }
                if (*k == 'B') { see(); focus.before = camera, focus.known = true, camera.yaw += .07f, passed = 1 / 30.f; continue; }
                if (*k == 'C') { // Counts what would be drawn from many places, for some ways of leaving things out
                    static const f32 at[][2] = {{114.3f, -721.4f}, {93, -734.7f}, {129.1f, -709.1f}, {145.5f, -685.7f}, {161.8f, -666.2f}, {172.8f, -661.1f}, {20.1f, -764.3f}, {50.9f, -758.7f}};
                    static const f32 how[][3] = {{0, 0, 0}, {4, 2, .4f}, {4, 2, .7f}, {4, 2, 1}};
                    for (auto &h : how) {
                        cuts.small = h[0], cuts.plants = h[1], cuts.coarse = h[2]; u32 places = 0, draws = 0, most = 0, mostT = 0; double triangles = 0; int n = 0; u32 histogram[6] = {};
                        for (auto &a : at) for (int y = 0; y < 8; y++) {
                            if (!hero.put(ground, a[0], a[1])) continue;
                            camera.yaw = y * .7853982f, camera.pitch = -.05f, camera.follow(hero.at, far, hero.body->tall * hero.size * .96f); pose(); const Counts c = draw(); if (&h == how && c.draws > most) printf("LOOK most so far at %.1f %.1f yaw %.2f: %u draws\\n", a[0], a[1], camera.yaw, c.draws);
                            places += c.places, draws += c.draws, triangles += c.triangles, most = std::max(most, c.draws), mostT = std::max(mostT, c.triangles), n++;
                            for (const Group &g : groups) for (u32 i = g.first; i < g.end; i++) histogram[std::min(5, int(placed[i].away / 60))] += map.models[g.model].count;
                        }
                        printf("LOOK small %.1f plants %.1f coarse %.1f: %d views, %u places, %u draws (at most %u), %.0f triangles (at most %u); draws by 60 m:", h[0], h[1], h[2], n, places / n, draws / n, most, triangles / n, mostT); for (u32 v : histogram) printf(" %u", v / n); printf("\\n");
                    } continue; }
                if (*k == 'W') { // For ten minutes in all directions, without a picture
                    float way = 0, sum = 0, close = 1e9f, jump = 0; u32 stuck = 0, still = 0, most = 0; double tests = 0; srand(5); float turn = 0;
                    const int spots = map.head.spots;
                    for (int i = 0; i < 36000; i++) {
                        if (i % 4500 == 0) go(play.spots.empty() ? 0 : play.spots[i / 4500 % play.spots.size()]);
                        if (i % 90 == 0) turn = (rand() % 1000 - 500) / 500.f * 1.5f; if (still > 20) way += 1.8f, still = 0;
                        way += turn / 60;
                        const float was[3] = {hero.at[0], hero.at[1], hero.at[2]};
                        if (i % 8 == 0) crowd.live(ground, &hero, 1 / 60.f);
                        hero.step(ground, sinf(way), cosf(way), 2, 1 / 60.f, &crowd.people);
                        const float d = sqrtf((hero.at[0] - was[0]) * (hero.at[0] - was[0]) + (hero.at[2] - was[2]) * (hero.at[2] - was[2]));
                        if (i % 4500) sum += d, jump = fmaxf(jump, fmaxf(d, fabsf(hero.at[1] - was[1])));
                        if (d < .01f) still++, stuck++; else still = 0;
                        for (const Person &o : crowd.people) { const float x = o.at[0] - hero.at[0], z = o.at[2] - hero.at[2]; if (fabsf(o.at[1] - hero.at[1]) < 1) close = fminf(close, sqrtf(x * x + z * z) - o.room() - hero.room()); }
                        most = std::max(most, u32(ground.walls.kept.size())), tests += ground.walls.kept.size();
                        float y; if (!ground.walls.stand(hero.at[0], hero.at[2], hero.at[1], y)) { static int n = 0; if (n++ < 5) printf("LOOK no floor at %.2f %.2f %.2f\\n", hero.at[0], hero.at[1], hero.at[2]); }
                        if (i % 1500 == 1499) printf("LOOK %5d: %.1f %.1f %.1f, %.0f m, %u stuck\\n", i, hero.at[0], hero.at[1], hero.at[2], sum, stuck);
                    }
                    printf("LOOK wandered %.0f m, stuck %u of 36000, farthest in one step %.3f, nearest to somebody %.2f, triangles at hand %.0f, at most %u, room %.2f wide %.2f\\n", sum, stuck, jump, close, tests / 36000, most, hero.room(), hero.body->wide); continue; }
                if (*k == 'v') { far = far < 2.5f ? usualDistance : 1.9f; continue; }
                if (*k == 'n') { hero.gazing = play.there(play.target); if (hero.gazing) { const Person &p = crowd.people[play.target]; hero.gaze[0] = p.at[0], hero.gaze[1] = p.at[1] + p.body->tall * .9f, hero.gaze[2] = p.at[2]; } continue; }
                if (*k == 't') { s32 who = play.target; if (who < 0) { f32 best = 1e9f; for (u32 i = 0; i < crowd.people.size(); i++) if (play.away(i) < best) best = play.away(i), who = i; } const Person &p = crowd.people[who]; for (int i = 0; i < 16; i++) if (hero.put(ground, p.at[0] + 1.5f * sinf(p.yaw + i * .3926991f), p.at[2] + 1.5f * cosf(p.yaw + i * .3926991f))) break; hero.yaw = atan2f(p.at[0] - hero.at[0], p.at[2] - hero.at[2]), camera.yaw = hero.yaw + .5f; see(); continue; }
                play.press(*k == 'U' ? Play::Up : *k == 'D' ? Play::Down : *k == 'L' ? Play::Left : *k == 'R' ? Play::Right : *k == 'X' ? Play::Yes : *k == 'O' ? Play::No : *k == 'S' ? Play::Menu : *k == 'T' ? Play::Chart : *k == 'A' ? Play::Arm : Play::Hide, .02f), play.press(0, .02f);
                if (play.wish.what) printf("LOOK wish %d %u\\\\n", play.wish.what, play.wish.n);
            }
            see(), play.show(.02f); draw(); save("over.ppm", 1); printf("LOOK %u squares, %u runs\\\\n", play.ui.squares(), u32(play.ui.runs.size())); return finish(0);
        }
''')
    s=s.replace("    Counts count = {};\n    const float reach = 1600;\n    camera.aim();\n","""    Counts count = {};
    const float reach = 1600;
    camera.aim();
    if (getenv("BACK")) { setRenderTarget(curr_fb), environment(), rsxClearSurface(context, 0); FILE *f = fopen(getenv("BACK"), "rb"); char line[32]; for (int i = 0; i < 3; i++) fgets(line, 32, f); for (int i = 0; i < 1280 * 720; i++) { u8 c[3]; fread(c, 3, 1, f); color_buffer[curr_fb][i] = c[0] << 16 | c[1] << 8 | c[2]; } fclose(f); drawOver(); return count; }
""")

open(go,'w').write(s)
