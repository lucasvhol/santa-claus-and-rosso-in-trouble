// Developer check of the Definitive edition (included in native_menu.cpp). SCIT_CHECK holds runs separated by ';':
//   <chapter id: 71-76 Rosso's, 0 the levels of 2002, -1..-5 the HD game's> <level> <hero 0-2> <looks 0 original, 1 enhanced, 2 Santa of 2002> [day] [s<speed>] [x y z ...]
// From the main menu each one is started from its picture on the Levels screen, pressed with the self-test's pad, and photographed: the
// start, a jump, and each place given (he is put there). scit-shots\def-<run>-<n>.png; "check: done" ends the log.
// "moves" (after the looks): 3D analog, the dash, the attack and the finder on: a dash on the ground and in the air, the finder, then walking
// creatures attacked with both attacks (def-<run>-dash, -airdash, -finder, -hit1 ..; the log says whether each is gone). All off again afterwards.
// "day": Santa's level is turned from night to day at the end and photographed again (def-<run>-day.png).
// "quit" (last): back to the main menu and its Quit; tools/gamerun.ps1 -Quit times how long the game takes to go.
// "p<chapter id> <level>": only its picture for the Levels screen, quickly.
// "menu": pictures of every page, then Play and Levels by pad. "screen": Windowed and Borderless chosen on the Display page by pad, and the window
// measured then, 17 s later and with the menu closed; "window": only measured (after a restart).
// "mouse": Play and Levels as with a mouse (the real pointer over each button, then the command a click on it sends: clicks made by
// a program do not reach the game): Rosso's card, his third chapter, Back, Back.
// A crash during the check says where: the first access violation inside the game's own code, with the calls on the stack.
LONG CALLBACK CheckCrash(EXCEPTION_POINTERS* e) {
    static bool said = false;
    const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    const CONTEXT& r = *e->ContextRecord;
    if (said || e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || r.Eip < base + 0x1000 || r.Eip > base + 0x245000) return EXCEPTION_CONTINUE_SEARCH;
    said = true;
    char where[240];
    std::snprintf(where, sizeof where, "check: CRASH at %05X reading %08X; eax %08X ebx %08X ecx %08X edx %08X esi %08X edi %08X", unsigned(r.Eip - base),
                  unsigned(e->ExceptionRecord->ExceptionInformation[1]), unsigned(r.Eax), unsigned(r.Ebx), unsigned(r.Ecx), unsigned(r.Edx), unsigned(r.Esi), unsigned(r.Edi));
    Log("%s", where);
    std::string calls;
    const auto* s = reinterpret_cast<const uint32_t*>(r.Esp);
    const auto* top = reinterpret_cast<const uint32_t*>(__readfsdword(4));
    int n = 0;
    for (int i = 0; i < 700 && s + i < top && n < 40; ++i) {
        if (s[i] < base + 0x1000 || s[i] > base + 0x245000 || *reinterpret_cast<const uint8_t*>(s[i] - 5) != 0xE8) continue;
        char t[16];
        std::snprintf(t, sizeof t, " %05X", unsigned(s[i] - base));
        calls += t;
        ++n;
    }
    Log("check: calls%s", calls.c_str());
    return EXCEPTION_CONTINUE_SEARCH;
}
void RunDefinitiveCheck() {
    struct Run { bool menu = false, quit = false, day = false, moves = false; int screen = 0; bool mouse = false, picture = false; int id = 0, level = 1, hero = 0, looks = 1; float speed = 0.f; std::vector<game::Vec3> places; };
    static std::vector<Run> runs;
    static size_t at = 0, place = 0;
    static int state = 0, tries = 0;
    static double since = 0;
    static bool movesDone = false;
    if (state < 0) return;
    const double now = Now();
    if (state == 0) {
        const char* all = std::getenv("SCIT_CHECK");
        state = all ? 1 : -1;
        if (!all) return;
        AddVectoredExceptionHandler(1, CheckCrash);
        std::istringstream list(all);
        for (std::string one; std::getline(list, one, ';');) {
            std::istringstream in(one);
            Run r;
            if (one == "menu") { r.menu = true; runs.push_back(r); continue; }
            if (one == "quit") { r.quit = true; runs.push_back(r); continue; }
            if (one == "mouse") { r.mouse = true; runs.push_back(r); continue; }
            if (one == "screen" || one == "window") { r.screen = one == "screen" ? 1 : 2; runs.push_back(r); continue; }
            if ((in >> std::ws).peek() == 'p') { in.get(); r.picture = true; }
            if (!(in >> r.id >> r.level)) continue;
            in >> r.hero >> r.looks;
            if ((in >> std::ws).peek() == 'm') { std::string w; in >> w; r.moves = true; }
            if ((in >> std::ws).peek() == 'd') { std::string w; in >> w; r.day = true; }
            if ((in >> std::ws).peek() == 's') { in.get(); in >> r.speed; }
            for (game::Vec3 p{}; in >> p.x >> p.y >> p.z;) r.places.push_back(p);
            runs.push_back(r);
        }
        since = now;
    }
    if (tour::Pending()) return;
    auto& c = Cfg();
    const auto next = [&](int s) { state = s; since = now; };
    const auto shot = [&](const wchar_t* what) { tour::Request(L"def-" + std::to_wstring(at + 1) + L"-" + what); };
    if (at >= runs.size()) { g_testPad = -1; state = -1; Log("check: done"); return; }
    const Run& r = runs[at];
    switch (state) {
    case 1:   // the main menu; from a level by the pause menu's Quit
        if (game::InLevel()) {
            if (now - since < 0.5) return;
            SetCursorPos(4, 4);
            Open(false);
            g_checkStart = -1;
            OpenPlay();
            g_testPad = 0;
            next(10);
            return;
        }
        if (!g_open && !game::WindowVisible(game::kDeskMainMenu)) {   // the window after a level: Continue
            const double t = std::fmod(now, 1.2);
            g_testPad = t < 0.12 ? XINPUT_GAMEPAD_A : 0;
            since = now;
            return;
        }
        g_testPad = 0;
        if (g_open) { since = now; return; }
        if (now - since < (r.picture ? 0.8 : 2.0)) return;
        if (r.quit) { Log("check: %s", "quitting to the desktop"); g_testPad = -1; state = -1; GameCommand(5, 0); return; }   // the main menu's Quit button
        if (r.menu) { if (at == 0) shot(L"main"); tries = 0; next(20); return; }
        if (r.mouse) { tries = 0; next(40); return; }
        if (r.screen) { tries = 0; next(30); return; }
        SetLooks(c, r.looks ? 1 : 0);
        if (r.looks == 2) { c.santa_look = 0; c.plusSuit = false; }
        c.hero = r.hero;
        if (r.day) c.santa_sky = false;   // from night to day while it is played
        c.santa_speed = r.speed > 0.f ? r.speed : 1.f;
        c.chapter_levels = r.id == 0 ? 7 : r.id > 70 ? 6 : 0;
        if (at == 0) shot(L"main");
        next(2);
        return;
    case 2:
        if (now - since < 0.4) return;
        SetCursorPos(4, 4);   // the pointer off the cards: where it rests it holds the focus
        if (!Open(false)) { Log("check: %s", "the menu did not open"); ++at; next(1); return; }
        OpenPlay();
        g_testPad = 0;
        tries = 0;
        next(3);
        return;
    case 3:   // the first press only wakes the pad's focus, on the first button: it is made before a level is chosen
        g_testPad = now - since > 0.1 && now - since < 0.22 ? XINPUT_GAMEPAD_DPAD_RIGHT : 0;
        if (now - since < 0.7) return;
        OpenLevels(r.id == 0 ? (r.level - 1) / 4 : r.id > 70 ? r.id - 71 : -r.id - 1);
        FocusOn(kLvl0 + (r.id == 0 ? (r.level - 1) % 4 : r.level - (r.id > 70 ? scit::random::FirstLevelOf(r.id) : 1)));
        next(4);
        return;
    case 4:   // A, held 0.12 s, until the level comes
        g_testPad = now - since > 0.3 && now - since < 0.42 ? XINPUT_GAMEPAD_A : 0;
        if (now - since < 1.5) return;
        if (!g_open) { g_testPad = 0; next(5); return; }
        if (++tries > 5) { Log("check: the level did not take the press (focus %s)", std::to_string(FocusedElem()).c_str()); ++at; Close(false); next(1); return; }
        since = now;
        return;
    case 5:
        if (!game::InLevel()) { if (now - since > 30) { Log("check: %s", "the level did not come"); ++at; next(1); } return; }
        place = 0;
        next(r.picture ? 12 : 6);
        return;
    case 12: {   // only its picture for the Levels screen
        int g = 0, ch = 0, l = 0;
        const bool have = menu::PlayedLevel(g, ch, l) && rendering::level_pictures::Have(rendering::level_pictures::Key(g, ch, l), true);
        if (!have && now - since < 6.0) return;
        if (now - since < 0.5) return;
        Log("check: picture %s", have ? "there" : "MISSING");
        ++at;
        next(1);
        return;
    }
    case 6: {
        const double t = now - since;
        if (t < 2.6) return;
        shot(L"start");
        Log("check: run %s: %s", std::to_string(at + 1).c_str(), gameplay::heroes::At(gameplay::heroes::Playing()).name);
        next(7);
        return;
    }
    case 7: {   // a jump, and the second one in the air: the flip, in four pictures from when the game says it is spent
        const double t = now - since;
        static int seen = 0;
        static double up = 0, spent = 0;
        static float from = 0.f;   // the pictures go by the game's own time in the air: saving one holds the game up
        float air = 0.f;
        uint32_t flags = 0;
        if (const uint8_t* p = game::Player()) { game::ReadF(p + 0x1574, air); game::ReadU32(p + game::kPlayerFlags, flags); }
        if (t < 0.2) { seen = 0; up = spent = 0; return; }
        if (!up && air > 0.f) up = now;
        if (up && !spent && (flags & 4u)) { spent = now; from = air; Log("check: the second jump after %s ms in the air", std::to_string(int((now - up) * 1000)).c_str()); }
        g_testPad = (t < 0.32 || (up && !spent && now - up > 0.3)) ? XINPUT_GAMEPAD_A : 0;
        static constexpr double kWhen[4] = { 0.08, 0.20, 0.32, 0.44 };
        if (spent && seen < 4 && air - from >= float(kWhen[seen])) { shot((L"flip" + std::to_wstring(seen)).c_str()); ++seen; return; }
        if (seen < 4 && t < 4.0) return;
        if (seen < 4) { char w[120]; std::snprintf(w, sizeof w, "%s: %d of 4 pictures, flags %X, in the air %.2f s", !up ? "no jump at all" : spent ? "the second jump was short" : "no second jump", seen, unsigned(flags), double(air)); Log("check: %s", w); }
        g_testPad = 0;
        next(r.speed > 0.f ? 11 : 8);
        return;
    }
    case 11: {   // how fast he runs: half a second of the stick forward, after half a second to get going
        static float from[3];
        static double began = 0;
        static bool timed = false;
        const double t = now - since;
        uint8_t* p = game::Player();
        g_testPad = 0;
        g_testAhead = t > 0.9 && t < 1.7;
        if (t < 0.9) { timed = false; return; }
        float at3[3]{};
        for (int k = 0; p && k < 3; ++k) game::ReadF(p + game::kPlayerPos + 4 * k, at3[k]);
        if (!timed && t >= 1.2) { timed = true; began = now; memcpy(from, at3, sizeof from); return; }
        if (!timed || now - began < 0.4) return;
        char line[96];
        std::snprintf(line, sizeof line, "check: at %.2fx he runs %.2f m/s", double(r.speed), std::hypot(at3[0] - from[0], at3[2] - from[2]) / (now - began));
        Log("%s", line);
        g_testAhead = false;
        next(8);
        return;
    }
    case 8:
        if (now - since < 1.2) return;
        if (place >= r.places.size()) { if (r.moves && !movesDone) { movesDone = true; next(14); return; } movesDone = false; if (r.day) { c.santa_sky = true; next(13); return; } ++at; next(1); return; }
        game::Teleport(r.places[place]);
        next(9);
        return;
    case 14: {   // the moves by pad, each press held 0.12 s
        static int step = 0, victims = 0;
        static uint8_t* who = nullptr;
        static double at0 = 0;
        static bool shotDone = false;
        const auto set = [&](bool on) {
            c.free_move = on; c.santa_dash = on ? 1 : 0; c.santa_dash_style = on ? 1 : 0; c.santa_sack = on ? 2 : 0; c.gift_finder = on; c.gift_finder_mode = 0;
            NormalizeMasters(c);
        };
        const auto go = [&](int s) { step = s; at0 = now; shotDone = false; };
        const double t = now - at0;
        const auto press = [&](double from, WORD b) { return t > from && t < from + 0.12 ? int(b) : 0; };
        const auto once = [&](double when, const std::wstring& name) { if (!shotDone && t > when) { shotDone = true; shot(name.c_str()); } };
        if (step == 0) { set(true); victims = 0; go(1); return; }
        if (step == 1) { g_testPad = press(0.3, XINPUT_GAMEPAD_RIGHT_SHOULDER); once(0.42, L"dash"); if (t > 1.4) go(2); return; }
        if (step == 2) { g_testPad = press(0.2, XINPUT_GAMEPAD_A) | press(0.6, XINPUT_GAMEPAD_RIGHT_SHOULDER); once(0.78, L"airdash"); if (t > 2.2) go(3); return; }
        if (step == 3) {
            g_testPad = press(0.2, XINPUT_GAMEPAD_LEFT_SHOULDER);
            if (!shotDone && t > 0.9) { const auto f = gameplay::moves::Finder(); char w[110]; std::snprintf(w, sizeof w, "finder %s, %s, %.0f m, %d left", f.visible ? "shows" : "MISSING", f.garden ? "vegetables" : "presents", double(f.distance), f.left); Log("check: %s", w); }
            once(0.9, L"finder");
            if (t > 1.6) go(4);
            return;
        }
        // Walking creatures, met head on from outside their touch: the first with Swings + spin, the second with Swipes, up to six tries.
        struct Seen { uint8_t* elem; game::Vec3 pos; };
        static std::vector<Seen> seen;
        static std::vector<uint8_t*> tried;
        static float ahead = 0.f;
        uint8_t* pl = game::Player();
        float death = -1.f;
        const bool alive = pl && game::ReadF(pl + game::kPlayerDeath, death) && death < 0.f;
        if (step == 4) {
            g_testPad = 0;
            if (!alive) { at0 = now; return; }
            if (t < 0.5) { seen.clear(); return; }
            if (seen.empty()) { game::ForEachElement([&](const game::Element& e) { if (gameplay::lock::IsTarget(e)) seen.push_back({ e.elem, e.pos }); return true; }); if (seen.empty()) seen.push_back({}); return; }
            if (t < 0.9) return;
            who = nullptr;
            game::Vec3 at{}, to{};
            float radius = 0.f, speed = 0.f;
            if (victims < 2 && tried.size() < 6) game::ForEachElement([&](const game::Element& e) {
                if (!gameplay::lock::IsTarget(e) || std::find(tried.begin(), tried.end(), e.elem) != tried.end()) return true;
                for (const Seen& was : seen) {
                    const float dx = e.pos.x - was.pos.x, dz = e.pos.z - was.pos.z, d = std::sqrt(dx * dx + dz * dz);
                    if (was.elem != e.elem || d < 0.2f || std::fabs(e.pos.y - was.pos.y) > 0.05f) continue;
                    who = e.elem; at = e.pos; to = { dx / d, 0.f, dz / d }; speed = d / 0.4f;
                    game::ReadF(e.type + game::kTypeSphereRadius, radius);
                    return false;
                }
                return true;
            });
            if (!who) {
                Log("check: %s", tried.empty() ? "no walking creature here" : victims == 2 ? "both attacks hit" : "NOT BOTH ATTACKS HIT");
                tried.clear(); set(false); step = 0; next(8);
                return;
            }
            tried.push_back(who);
            c.santa_sack = victims == 0 ? 2 : 1;
            ahead = radius + 1.2f + speed * 0.45f;
            char w[120]; std::snprintf(w, sizeof w, "%s at a creature of radius %.1f, %.1f m/s, from %.1f m", victims == 0 ? "swings" : "swipes", double(radius), double(speed), double(ahead));
            Log("check: %s", w);
            game::Teleport({ at.x + to.x * ahead, at.y + 0.3f, at.z + to.z * ahead });
            game::WriteF(pl + game::kPlayerYaw, std::atan2(-to.x, -to.z) * 57.29578f);
            go(5);
            return;
        }
        g_testPad = press(0.35, XINPUT_GAMEPAD_X) | press(0.6, XINPUT_GAMEPAD_X) | press(0.85, XINPUT_GAMEPAD_X) | press(1.1, XINPUT_GAMEPAD_X);
        once(0.5, L"hit" + std::to_wstring(tried.size()));
        game::Element e{};
        void* after = nullptr;
        const bool gone = !game::ReadElement(who, e, after) || (e.flags & 1u);
        if (!gone && alive && t < 1.6) return;
        Log("check: %s", gone ? "creature defeated" : alive ? "creature STILL THERE" : "the creature got the hero first");
        if (gone) ++victims;
        go(4);
        return;
    }
    case 13:
        if (now - since < 1.6) return;
        shot(L"day");
        ++at;
        next(1);
        return;
    case 9:
        if (now - since < 1.6) return;
        shot((L"at" + std::to_wstring(++place)).c_str());
        next(8);
        return;
    case 10:   // Quit, pressed as Start is
        g_testPad = now - since > 0.3 && now - since < 0.42 ? XINPUT_GAMEPAD_A : 0;
        if (now - since < 1.5) return;
        if (!g_checkStart) { g_testPad = 0; next(1); return; }
        OpenPlay();
        since = now;
        return;
    case 40: {
        static const struct { float x, y; const wchar_t* name; int cmd; } kAt[] = {
            { CardBox(2).x + 100.f, CardBox(2).y + 100.f, L"mouse-card", kCmdCard + 2 }, { ChapterBox(2).x + 100.f, ChapterBox(2).y + 25.f, L"mouse-chapter", kCmdChapterRow + 2 },
            { 512.f, 596.f, L"mouse-back", kCmdBack }, { 512.f, 596.f, L"mouse-back2", kCmdBack } };
        const auto mouseMode = [] { __try { if (auto* d = g_win ? *reinterpret_cast<uint8_t**>(g_win + 0x4C) : nullptr) *reinterpret_cast<int*>(d + 0x134) = 0; } __except (EXCEPTION_EXECUTE_HANDLER) {} };
        const double t = now - since;
        static int did = 0;
        g_testPad = -1;
        if (tries >= int(std::size(kAt))) { Log("check: %s", g_open ? "mouse: the menu is still open" : "mouse: back in the main menu"); if (g_open) Close(true); ++at; next(1); return; }
        if (did == 0) {
            if (!tries) { UseLevels(0); Open(false); OpenPlay(); }
            did = 1; since = now; return;
        }
        if (did == 1 && t > 0.6) {
            const HWND w = GetForegroundWindow();
            Place p;
            RECT a{};
            DWORD pid = 0;
            GetWindowThreadProcessId(w, &pid);
            if (pid == GetCurrentProcessId() && g_open && WindowPlace(p) && GetClientRect(w, &a)) {
                POINT pt{ LONG((p.ox + kAt[tries].x * p.sx) * float(a.right)), LONG((p.oy + kAt[tries].y * p.sy) * float(a.bottom)) };
                ClientToScreen(w, &pt);
                mouseMode();
                SetCursorPos(pt.x, pt.y);
            } else { Log("check: %s", "mouse: not our window, no click"); tries = 99; did = 0; return; }
            did = 2;
        }
        if (did == 2 && t > 1.0) {
            std::string lit;   // the buttons the game itself shows under the pointer
            for (int e = 0; e < kElems; ++e) { uint32_t f = 0; if (const uint8_t* p = ElemPtr(e)) if (game::ReadU32(p + 4, f) && (f & 4u) && (f & 1u)) lit += " " + std::to_string(e); }
            Log("check: mouse over %s", (std::to_string(FocusedElem()) + ", lit" + lit).c_str());
            shot(kAt[tries].name);
            did = 3;
            return;
        }
        if (did == 3 && t > 1.3) { mouseMode(); HookDeskCommand(game::Desk(), nullptr, 0, kAt[tries].cmd, 0); did = 5; }
        if (did == 5 && t > 1.9) {
            char line[120];
            std::snprintf(line, sizeof line, "check: mouse click %d: view %d, game %d, chapter %d, open %d", tries, int(g_view), c.chapter_levels, g_chosen, g_open ? 1 : 0);
            Log("%s", line);
            did = 0; ++tries;
        }
        return;
    }
    case 30: {   // the window: chosen, kept, and kept with the menu closed
        const auto say = [&](const char* when) {
            const HWND w = GetForegroundWindow();
            DWORD pid = 0;
            GetWindowThreadProcessId(w, &pid);
            RECT a{};
            GetWindowRect(w, &a);
            MONITORINFO m{ sizeof m };
            GetMonitorInfoW(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), &m);
            char line[220];
            std::snprintf(line, sizeof line, "check: window %s: setting %d, ours %d, title bar %d, topmost %d, %ld,%ld %ldx%ld on a screen of %ldx%ld", when, int(c.window_mode), pid == GetCurrentProcessId(),
                          (GetWindowLongW(w, GWL_STYLE) & WS_CAPTION) == WS_CAPTION, (GetWindowLongW(w, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0, a.left, a.top, a.right - a.left, a.bottom - a.top,
                          m.rcMonitor.right - m.rcMonitor.left, m.rcMonitor.bottom - m.rcMonitor.top);
            Log("%s", line);
        };
        const double t = now - since;
        if (r.screen == 2) { if (t < 1.5) return; say("after the start"); ++at; next(1); return; }
        const auto press = [&](double from) { return t > from && t < from + 0.12; };
        if (tries == 0) { say("before"); SetCursorPos(4, 4); Open(false); OpenGroup(3); tries = 1; since = now; return; }
        if (tries == 1) {
            for (size_t i = 0; i < g_shown.size(); ++i) if (g_shown[i]->label == L"Screen mode") FocusRow(int(i));
            tries = 2; since = now; return;
        }
        g_testPad = press(0.5) || press(3.5) || press(3.9) ? XINPUT_GAMEPAD_DPAD_RIGHT : 0;   // Borderless -> Windowed; -> Fullscreen -> Borderless
        if (tries == 2 && t > 3.0) { say("windowed"); tries = 5; return; }
        if (tries == 5 && t > 6.5) { say("borderless"); shot(L"borderless"); tries = 3; return; }
        if (tries == 3 && t > 23.0) { say("17 s later"); Close(true); tries = 4; return; }
        if (tries == 4 && t > 25.0) { say("menu closed"); g_testPad = -1; ++at; next(1); }
        return;
    }
    case 20: {   // the menu's pages, then by pad through Play: the chapters and the last chapter's levels, for each game
        struct Step { double wait; int group; WORD press; const wchar_t* name; int set; };
#define K(button) { .3, -1, XINPUT_GAMEPAD_DPAD_##button, nullptr, -1 }
#define K2(button) { .3, -1, XINPUT_GAMEPAD_##button, nullptr, -1 }
        static const Step kSteps[] = {
            { .7, kMainGroup, 0, L"general", -1 }, { .9, 0, 0, L"characters", -1 }, K(RIGHT), K(RIGHT), { .9, -1, 0, L"characters-2", -1 }, K(DOWN), { .4, -1, 0, L"characters-row", -1 }, { .7, 4, 0, L"moves", -1 }, { .7, 1, 0, L"world", -1 }, { .7, 2, 0, L"camera", -1 }, { .7, 3, 0, L"display", -1 },
            { .7, 9, 0, L"sound", -1 }, { .7, 99, 0, L"hub", -1 },
            // Play by pad: along the cards, down to the settings, into each game's levels, and back
            { .9, kNewGameGroup, 0, L"play-1", 0 }, K(RIGHT), { .9, -1, 0, L"play-2", -1 }, K(RIGHT), { .9, -1, 0, L"play-3", -1 }, K(DOWN), { .3, -1, 0, L"play-row", -1 }, K(DOWN), { .3, -1, 0, L"play-row2", -1 },
            { .9, kNewGameGroup, 0, nullptr, 0 }, K2(A), { .9, -1, 0, L"levels-santa", -1 }, K(DOWN), K(DOWN), K(RIGHT), { .4, -1, 0, L"levels-santa3", -1 }, K(DOWN), K(RIGHT), { .4, -1, 0, L"levels-santa3-4", -1 }, K2(B), { .5, -1, 0, L"back", -1 },
            { .9, kNewGameGroup, 0, nullptr, 7 }, K2(A), { .9, -1, 0, L"levels-2002", -1 }, K2(RIGHT_SHOULDER), K2(RIGHT_SHOULDER), { .4, -1, 0, L"levels-2002-3", -1 }, K2(B),
            { .9, kNewGameGroup, 0, nullptr, 6 }, K2(A), { .9, -1, 0, L"levels-rosso", -1 }, K2(LEFT_SHOULDER), { .5, -1, 0, L"levels-easter", -1 }, K2(LEFT_SHOULDER), { .5, -1, 0, L"levels-rosso5", -1 },
            K(DOWN), K(DOWN), { .3, -1, 0, L"levels-back", -1 }, K2(B), { .4, -1, 0, nullptr, -1 }, K2(B) };
#undef K
#undef K2
        static bool acted = false;
        if (tries >= int(std::size(kSteps))) { g_testPad = -1; if (g_open) Close(true); ++at; next(1); return; }
        const Step& s = kSteps[tries];
        if (!acted) {
            acted = true;
            since = now;
            SetCursorPos(4, 4);
            if (s.set >= 0) UseLevels(s.set);
            if (s.group >= 0) {
                if (!g_open) Open(false);
                if (s.group == 99) ShowHub(0);
                else if (s.group == kNewGameGroup) OpenPlay();
                else OpenGroup(s.group);
            }
            return;
        }
        if (now - since < s.wait) return;
        if (s.press && now - since < s.wait + 0.12) { g_testPad = s.press; return; }
        g_testPad = 0;
        if (s.name) shot(s.name);
        acted = false;
        ++tries;
        return;
    }
    }
}
