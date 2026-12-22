// The Definitive edition's way into a level (included in native_menu.cpp). Play: three games on cards, who plays and how fast.
// A card opens Levels: its chapters on the left and pictures of the chosen one's levels beside them. The buttons are the game's
// own elements with nothing written on them; the overlay draws the cards over them (PlayScreen, OverlayRenderer::DrawPlay).
// Characters is made the same way: the five heroes move on cards of their own, and one is chosen for each of the two.

// The games by their chapter_levels number, as the cards stand.
constexpr int kGameSets[kCards] = { 0, 7, 6 };
int CardOf(int set) { for (int i = 0; i < kCards; ++i) if (kGameSets[i] == set) return i; return 0; }

// The ten levels of 2002 have no chapters and no names in the game: these are ours.
const wchar_t* const kOldChapters[3] = { L"First Steps", L"Deep Winter", L"Last Presents" };
const wchar_t* const kOldLevels[10] = { L"Village Square", L"The Long Road", L"Pine Corner", L"Stone Courtyard", L"Turning Discs",
                                          L"Stepping Stones", L"Snowy Stumps", L"The Lonely House", L"Stump Stairs", L"Welcome Party" };

std::wstring OldName(int n) { return kOldLevels[std::clamp(n - 1, 0, 9)]; }

int ChaptersOf(int set) { return set == 6 ? 6 : set == 7 ? 3 : 5; }
int LevelsOf(int set, int ch) {
    if (set == 7) return ch == 2 ? 2 : 4;
    return set == 6 ? 5 - scit::random::FirstLevelOf(scit::random::kRosso + 1 + ch) : 4;
}
int LevelCount(int set) { int n = 0; for (int c = 0; c < ChaptersOf(set); ++c) n += LevelsOf(set, c); return n; }
int SlotOf(int set, int ch, int l) { return set == 6 ? scit::random::FirstLevelOf(scit::random::kRosso + 1 + ch) + l : l + 1; }
std::wstring ChapterName(int set, int ch) {
    if (set == 6) return gameplay::random_chapter::HardChapterName(scit::random::kRosso + 1 + ch);
    if (set == 7) return kOldChapters[std::clamp(ch, 0, 2)];
    const std::wstring* s = GameString(kStrChapter1 + uint32_t(ch));
    static const wchar_t* const plain[] = { L"Prologue", L"Nasty Woods", L"Frosty Heights", L"Snowy Roofs", L"Modern Times" };
    return s ? *s : std::wstring(plain[std::clamp(ch, 0, 4)]);
}
std::wstring LevelName(int set, int ch, int l) {
    if (set == 6) return gameplay::random_chapter::HardStageName(scit::random::kRosso + 1 + ch, SlotOf(set, ch, l));
    if (set == 7) return kOldLevels[std::clamp(ch * 4 + l, 0, 9)];
    return L"Level " + std::to_wstring(l + 1);
}
bool GameHere(int set) { return set != 6 || gameplay::random_chapter::HardStatus(scit::random::kRosso + 1) == L"Ready"; }

// The game's own save knows every level that was finished: a tree of chapter << 8 | level (Rosso's chapters by their numbers, see
// heroes.cpp) with the most points and the best time. Seconds, 0 = never finished.
int BestSeconds(int set, int ch, int l) {
    const int level = set == 7 ? ch * 4 + l + 1 : SlotOf(set, ch, l), chapter = set == 7 ? 0 : set == 6 ? scit::random::kRosso + 1 + ch : ch + 1;
    const uint16_t key = uint16_t(chapter << 8 | level);
    const uint8_t* session = game::Session();
    if (!session) return 0;
    __try {
        const auto* profile = *reinterpret_cast<const uint8_t* const*>(session);
        if (!profile) return 0;
        const auto* head = *reinterpret_cast<const uint8_t* const*>(profile + 0x78);
        const auto* n = head ? *reinterpret_cast<const uint8_t* const*>(head + 4) : nullptr;
        for (int guard = 0; n && !n[0x0D] && guard < 64; ++guard) {
            const uint16_t k = *reinterpret_cast<const uint16_t*>(n + 0x10);
            if (k == key) return std::max(1, *reinterpret_cast<const int*>(n + 0x18));
            n = *reinterpret_cast<const uint8_t* const*>(n + (k < key ? 8 : 0));
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return 0;
}
int FinishedOf(int set, int ch) { int n = 0; for (int l = 0; l < LevelsOf(set, ch); ++l) n += BestSeconds(set, ch, l) > 0 ? 1 : 0; return n; }
std::wstring Clock(int s) { wchar_t b[24]; swprintf_s(b, L"%d:%02d", s / 60, s % 60); return b; }

int g_chosen = 0;                          // the chapter whose levels show
int g_lastChapter[kCards] = { -1, -1, -1 }, g_lastLevel[kCards] = {};
PlayDraw g_play;                           // what the overlay draws; the words are made once a Refresh

bool PlayPage() { return core::kDefinitive && g_view == View::Page && g_cat == kNewGameGroup; }
bool CastPage() { return core::kDefinitive && g_view == View::Page && g_cat == 0; }
bool PlayViews() { return PlayPage() || CastPage() || g_view == View::Levels; }

void RefreshCards() {
    g_play = PlayDraw{};
    g_play.screen = 1;
    for (int i = 0; i < kCards; ++i) {
        const int set = kGameSets[i];
        auto& k = g_play.card[i];
        k.name = Utf8(SetName(set));
        k.here = GameHere(set);
        k.total = LevelCount(set);
        for (int c = 0; c < ChaptersOf(set); ++c) k.done += FinishedOf(set, c);
        for (int c = 0; c < ChaptersOf(set) && k.picture.empty(); ++c)   // the first of its levels there is a picture of
            for (int l = 0; l < LevelsOf(set, c) && k.picture.empty(); ++l)
                if (const std::string key = rendering::level_pictures::Key(set, c + 1, l + 1); rendering::level_pictures::Have(key)) k.picture = key;
        k.line = Utf8(!k.here ? std::wstring(L"Not imported yet") : k.done ? std::to_wstring(k.done) + L" of " + std::to_wstring(k.total) + L" levels finished"
                                                                        : std::to_wstring(k.total) + L" levels");
    }
}
// Characters: Santa's three looks and Rosso's two, by santa_look (0-2) and rosso_look (3-4).
const wchar_t* const kCastNames[kCast] = { L"Santa 2002", L"Santa HD", L"Santa Enhanced", L"Rosso 2004", L"Rosso Enhanced" };
bool CastHere(int i) {
    namespace he = gameplay::heroes;
    return i == 0 ? he::Here(he::kClassicSanta) : i < 3 || he::Here(he::kRosso);
}
bool CastChosen(int i) { return i < 3 ? Cfg().santa_look == i : Cfg().rosso_look == i - 3; }
int CastNow() { return Cfg().hero == 2 && CastHere(3) ? 3 + std::clamp(Cfg().rosso_look, 0, 1) : std::clamp(Cfg().santa_look, 0, 2); }
void RefreshCast() {
    g_play = PlayDraw{};
    g_play.screen = 3;
    for (int i = 0; i < kCast; ++i) {
        auto& k = g_play.cast[i];
        k.name = Utf8(kCastNames[i]);
        k.here = CastHere(i);
        k.chosen = k.here && CastChosen(i);
        k.line = Utf8(!k.here ? L"Not imported yet" : k.chosen ? (i < 3 ? L"Your Santa" : L"Your Rosso") : L"");
    }
}
void PressCast(int i) {
    if (!CastPage() || i < 0 || i >= kCast) return;
    if (!CastHere(i)) { PlayMenuSound(4); return; }
    auto& c = Cfg();
    if (i < 3) { c.santa_look = i; c.plusSuit = i == 2; }
    else c.rosso_look = i - 3;
    PlayMenuSound(0);
    Refresh();
}
void RefreshLevels() {
    const int set = Cfg().chapter_levels, n = ChaptersOf(set);
    g_chosen = std::clamp(g_chosen, 0, n - 1);
    for (int i = 0; i < kElems; ++i) ShowElem(i, false);
    std::vector<int> order;
    g_play = PlayDraw{};
    g_play.screen = 2;
    g_play.game = CardOf(set);
    g_play.chapters = n;
    for (int c = 0; c < n; ++c) {
        ShowElem(kChap0 + c, true);
        order.push_back(kChap0 + c);
        auto& k = g_play.chapter[c];
        k.name = Utf8(ChapterName(set, c));
        k.total = LevelsOf(set, c);
        k.done = FinishedOf(set, c);
        k.chosen = c == g_chosen;
        k.extra = set == 6 && c == 5;
    }
    g_play.levels = LevelsOf(set, g_chosen);
    for (int l = 0; l < g_play.levels; ++l) {
        ShowElem(kLvl0 + l, true);
        order.push_back(kLvl0 + l);
        auto& k = g_play.level[l];
        const int best = BestSeconds(set, g_chosen, l);
        k.name = Utf8(LevelName(set, g_chosen, l));
        k.done = best > 0;
        k.line = best > 0 ? Utf8(Clock(best)) : std::string();
        k.picture = rendering::level_pictures::Key(set, g_chosen + 1, l + 1);
        k.number = l + 1;
        for (int c = 0; c < g_chosen; ++c) k.number += LevelsOf(set, c);
    }
    order.push_back(kBack);
    ShowElem(kBack, true);
    SetText(kBack, L"Back");
    ShowElem(kTitle, true);
    SetText(kTitle, SetName(set));
    ShowElem(kNote, true);
    SetNote();
    WriteGrid(order);
    g_helpFor = -2;
}
void FocusOn(int elem) { g_lastFocus = elem; FocusElem(elem); }
void OpenPlay() {
    OpenGroup(kNewGameGroup);
    FocusOn(kCard0 + CardOf(Cfg().chapter_levels));
}
// The levels of the game that is set: on the chapter played last, else the first with something left to finish.
void OpenLevels(int chapter = -1) {
    const int set = Cfg().chapter_levels, card = CardOf(set);
    if (chapter < 0) chapter = g_lastChapter[card];
    if (chapter < 0) {
        chapter = 0;
        for (int c = ChaptersOf(set) - 1; c >= 0; --c) if (FinishedOf(set, c) < LevelsOf(set, c)) chapter = c;
    }
    g_chosen = chapter;
    g_view = View::Levels;
    RefreshLevels();
    FocusOn(kChap0 + g_chosen);
}
void PickChapter(int c) {
    if (c == g_chosen || c < 0 || c >= ChaptersOf(Cfg().chapter_levels)) return;
    g_chosen = c;
    g_lastChapter[CardOf(Cfg().chapter_levels)] = c;
    RefreshLevels();
}
void PressCard(int i) {
    if (!PlayPage() || i < 0 || i >= kCards) return;
    if (g_checkStart) { g_checkStart = 0; Close(true); GameCommand(8, 1); return; }   // the developer check: the pause menu's Quit
    if (!GameHere(kGameSets[i])) { PlayMenuSound(4); return; }
    UseLevels(kGameSets[i]);
    PlayMenuSound(0);
    OpenLevels();
}
// One of the ten levels of 2002. The game's Classic Mode command starts its session (chapter 0) at the first; the level is only
// read after this, so the session can still say another one.
bool StartOld(int n) {
    uint8_t* s = nullptr;
    if (!g_realCmd || !game::Desk() || n < 1 || n > 10) return false;
    g_fromSets = false;
    gameplay::heroes::Asked(1);
    __try {
        g_realCmd(game::Desk(), nullptr, 0, kCmdClassic, 0);
        s = game::Session();
        if (!s || *reinterpret_cast<uint32_t*>(s + game::kSessLevel) != 0x10000u) return false;
        for (uint32_t at : { 0x0Cu, 0x10u, game::kSessLevel }) *reinterpret_cast<uint32_t*>(s + at) = uint32_t(n) << 16;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void PressLevel(int l) {
    namespace rc = gameplay::random_chapter;
    const int set = Cfg().chapter_levels;
    if (g_view != View::Levels || l < 0 || l >= LevelsOf(set, g_chosen)) return;
    const int id = scit::random::kRosso + 1 + g_chosen;
    if (set == 6 && !rc::StartHard(id)) { PlayMenuSound(4); return; }   // (it says why on the screen)
    g_lastChapter[CardOf(set)] = g_chosen;
    g_lastLevel[CardOf(set)] = l;
    Log("Play: %s", Narrow(std::wstring(SetName(set)) + L", " + ChapterName(set, g_chosen) + L", " + LevelName(set, g_chosen, l)).c_str());
    Close(true);
    const bool ok = set == 7 ? StartOld(g_chosen * 4 + l + 1) : StartLevel(set == 6 ? rc::kEpisode : g_chosen + 1, SlotOf(set, g_chosen, l));
    if (!ok) Log("Play: %s", "the level could not be started");
}
bool PlayCommand(int cmd) {
    if (cmd >= kCmdCard && cmd < kCmdCard + kCards) PressCard(cmd - kCmdCard);
    else if (cmd >= kCmdCast && cmd < kCmdCast + kCast) PressCast(cmd - kCmdCast);
    else if (cmd >= kCmdLevel && cmd < kCmdLevel + kLevelCards) PressLevel(cmd - kCmdLevel);
    else if (cmd >= kCmdChapterRow && cmd < kCmdChapterRow + kChapterRows) {
        if (g_view != View::Levels) return true;
        const int c = cmd - kCmdChapterRow;
        const bool keys = FocusDesk() != nullptr;
        PickChapter(c);
        if (keys) FocusOn(kLvl0);   // on to its levels
        PlayMenuSound(0);
    } else return false;
    return true;
}

// Keys and pad: every step is made here (the elements stand too far apart in the game's focus grid for its own).
int PlayStep(int f, int dx, int dy) {
    if (PlayPage()) {
        const int r0 = kValue0 + kPlayRow, card = CardOf(Cfg().chapter_levels);
        if (f >= kCard0 && f < kCard0 + kCards) return dx ? std::clamp(f + dx, kCard0, kCard0 + kCards - 1) : dy > 0 ? r0 : f;
        if (dx) return f;   // the game's own: left and right on a setting change it
        if (f == r0) return dy > 0 ? r0 + 1 : kCard0 + card;
        if (f == r0 + 1) return dy > 0 ? kBack : r0;
        return f == kBack && dy < 0 ? r0 + 1 : f;
    }
    if (CastPage()) {
        const int r0 = kValue0 + kCastRow, last = r0 + kCastRows - 1;
        if (f >= kCast0 && f < kCast0 + kCast) return dx ? std::clamp(f + dx, kCast0, kCast0 + kCast - 1) : dy > 0 ? r0 : f;
        if (dx) return f;
        if (f >= r0 && f <= last) return dy > 0 ? (f == last ? kBack : f + 1) : f == r0 ? kCast0 + CastNow() : f - 1;
        return f == kBack && dy < 0 ? last : f;
    }
    const int set = Cfg().chapter_levels, chapters = ChaptersOf(set), n = LevelsOf(set, g_chosen);
    if (f >= kChap0 && f < kChap0 + kChapterRows) {
        if (dx) return dx > 0 ? kLvl0 + (n > 2 && f - kChap0 > 2 ? 2 : 0) : f;   // the row of pictures beside it
        const int c = f - kChap0 + dy;
        return c < 0 ? f : c >= chapters ? kBack : kChap0 + c;
    }
    if (f >= kLvl0 && f < kLvl0 + kLevelCards) {
        const int l = f - kLvl0;
        if (dx > 0) return l % 2 == 0 && l + 1 < n ? f + 1 : f;
        if (dx < 0) return l % 2 ? f - 1 : kChap0 + g_chosen;
        if (dy < 0) return l >= 2 ? f - 2 : f;
        return l + 2 < n ? f + 2 : l < 2 && n > 2 ? kLvl0 + n - 1 : kBack;
    }
    return f == kBack && dy < 0 ? kChap0 + g_chosen : f;
}
void PlayKeys() {
    static int heldX = 0, heldY = 0;
    static double repeatAt = 0;
    const WORD pad = g_pad.load();
    const HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    const bool keys = pid == GetCurrentProcessId();
    const SHORT lx = g_stickX.load(), ly = g_stickY.load();
    const auto dir = [](bool less, bool more) { return less == more ? 0 : more ? 1 : -1; };
    int x = dir((pad & XINPUT_GAMEPAD_DPAD_LEFT) || lx < -16000 || (keys && g_keyLeft.load()), (pad & XINPUT_GAMEPAD_DPAD_RIGHT) || lx > 16000 || (keys && g_keyRight.load()));
    const int y = dir((pad & XINPUT_GAMEPAD_DPAD_UP) || ly > 16000 || (keys && g_keyUp.load()), (pad & XINPUT_GAMEPAD_DPAD_DOWN) || ly < -16000 || (keys && g_keyDown.load()));
    if (y) x = 0;
    bool fire = false;
    if (x != heldX || y != heldY) { heldX = x; heldY = y; fire = x || y; repeatAt = Now() + 0.42; }
    else if ((x || y) && Now() >= repeatAt) { fire = true; repeatAt = Now() + 0.14; }
    if (!fire || !g_open || !PlayViews() || Now() - g_openedAt < 0.15) return;
    int f = FocusedElem();
    if (f < 0) f = PlayPage() ? kCard0 : CastPage() ? kCast0 : kChap0 + g_chosen;
    const int to = PlayStep(f, x, y);
    if (to == f) return;
    if (g_view == View::Levels && to >= kChap0 && to < kChap0 + kChapterRows && to - kChap0 != g_chosen) PickChapter(to - kChap0);
    FocusOn(to);
    g_helpFor = -2;
    PlayMenuSound(3);
}

std::wstring PlayHelp(int f) {
    const int set = Cfg().chapter_levels;
    if (PlayPage() && f >= kCard0 && f < kCard0 + kCards) {
        const int s = kGameSets[f - kCard0];
        return GameHere(s) ? std::wstring(SetInfo(s)) : L"Not imported yet: run definitive-import.exe with your copy of Rosso Rabbit in Trouble.";
    }
    if (CastPage() && f >= kCast0 && f < kCast0 + kCast) {
        const int i = f - kCast0;
        if (!CastHere(i)) return i ? L"Not imported yet: run definitive-import.exe with your copy of Rosso Rabbit in Trouble."
                                   : L"Not imported yet: run definitive-import.exe with your copy of the 2002 game.";
        static const wchar_t* const kSays[kCast] = { L"The Santa of the first game, from your own copy of it.", L"Santa as in the HD game.",
                                                     L"The HD Santa with finer cloth, fur and leather, and a smoother shape.", L"Rosso as in his own game.",
                                                     L"Rosso with four times the detail: round where he was angular, and a sharper picture on him." };
        return kSays[i];
    }
    if (g_view != View::Levels) return L"";
    if (f >= kLvl0 && f < kLvl0 + kLevelCards && f - kLvl0 < LevelsOf(set, g_chosen)) {
        const int best = BestSeconds(set, g_chosen, f - kLvl0);
        return ChapterName(set, g_chosen) + (set == 0 ? L", level " + std::to_wstring(f - kLvl0 + 1) : L": " + LevelName(set, g_chosen, f - kLvl0)) +
               (best ? L". Finished, best time " + Clock(best) + L"." : L". Not finished yet.");
    }
    const int c = f >= kChap0 && f < kChap0 + kChapterRows ? f - kChap0 : g_chosen;
    if (c >= ChaptersOf(set)) return L"";
    return (set == 6 && c == 5 ? std::wstring(L"Rosso's extra levels, made for Easter. ") : L"Chapter " + std::to_wstring(c + 1) + L" of " + std::to_wstring(ChaptersOf(set) - (set == 6 ? 1 : 0)) + L". ") +
           std::to_wstring(FinishedOf(set, c)) + L" of " + std::to_wstring(LevelsOf(set, c)) + L" levels finished.";
}

// The 2002 level being played, 1-10 (0: another one, or none).
int OldLevelNow() {
    const uint8_t* s = game::Session();
    uint32_t classic = 0, v = 0;
    if (!core::kDefinitive || !s || !game::ReadU32(s + game::kSessClassic, classic) || (classic & 0xFF) != 1 || !game::ReadU32(s + game::kSessLevel, v)) return 0;
    const int n = int(v >> 16);
    return (v & 0xFFFF) == 0 && n >= 1 && n <= 10 ? n : 0;
}
void StepChapter(int dir) {   // LB / RB, Q / E: round and round, with the focus on the chapter
    const int n = ChaptersOf(Cfg().chapter_levels);
    PickChapter((g_chosen + dir + n) % n);
    FocusOn(kChap0 + g_chosen);
    PlayMenuSound(3);
}
