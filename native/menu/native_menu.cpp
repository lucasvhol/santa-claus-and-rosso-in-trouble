// The mod's settings as a real game window.
//
// menu_files.cpp appends a "ModOptions" template (index 21) to the game's interface.cui, built from the
// game's own widgets: frames, the chapter select's buttons (the hub), rows of label + left/right value
// button (a page), the Help screen's text (the help under the list), a note line and Back. This file builds
// a window from that template exactly the way the game's desktop init builds its own (0x42C590 /
// COptionsWindow ctor 0x4491E0), adds it to the desktop, and fills the texts at runtime with
// CWindowElement::SetText.
//
// Every menu command goes through XMas::CDesktop::OnCommand (0x42DB40, vtable slot rva 0x290374,
// thiscall(u8, int cmd, int param) ret 0Ch), which only knows 0..0x12. The hook takes our ids: 0x40 / 0x41
// open the window, 0x70.. are the hub's groups, 0x50.. a page's rows, 0x12 (Back) goes back to the hub or
// closes. While it is open the game's own menu windows are disabled the way the game does it for Options.
//
// v12: the window opens on the hub (Categories()); a group opens its page, LB / RB step through the pages,
// and the help text follows the focus (window +0x70). Values apply live (the mod reads its config every
// frame; screen mode / vsync changes go through the game's own lost-device recovery), saved on close.
#include "input/key_hold.hpp"
#include "menu/native_menu.hpp"
#include "menu/menu_files.hpp"
#include "menu/focus_grid.hpp"
#include "menu/menu_tour.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "display/display_manager.hpp"
#include "game/game_api.hpp"
#include "gameplay/gameplay_qol.hpp"
#include "audio/audio_config.hpp"
#include "audio/music_player.hpp"
#include "core/version_text.hpp"

#include <Xinput.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include "gameplay/mode_math.hpp"
#include "gameplay/modes.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/random_chapter.hpp"
#include "random/hard_version.hpp"

#include "core/instance.hpp"
#include "core/presets.hpp"
#include <string>
#include <vector>

namespace scit::menu {
namespace {

using diagnostics::LogLevel;

// ---- game functions (rva) ---------------------------------------------------------------------------
constexpr uint32_t kRvaNew          = 0x1E06D0;  // cdecl operator new(size)
constexpr uint32_t kRvaWindowCtor   = 0x7DEC0;   // thiscall CWindow::CWindow(const short rect[4], int flags) ret 8
constexpr uint32_t kRvaFactoryCtor  = 0x7F470;   // thiscall factory(desk) ret 4, at window+0x40
constexpr uint32_t kRvaNameTable    = 0x7FF60;   // thiscall names(int count, const char** names) ret 8, at window+0x50
constexpr uint32_t kRvaLoadTemplate = 0x82AD0;   // thiscall uiMgr->Load(int tmpl, factory*, window*, int layer) ret 10h
constexpr uint32_t kRvaFocusInit    = 0x80FB0;   // thiscall names->(int) ret 4
constexpr uint32_t kRvaFocusFirst   = 0x81240;   // thiscall names->(u16 out[2]) -> out, ret 4
constexpr uint32_t kRvaAddChild     = 0x7D6A0;   // thiscall desk->AddChild(window) ret 4
constexpr uint32_t kRvaSetVisible   = 0x7DA00;   // thiscall window->SetVisible(bool) ret 4
constexpr uint32_t kRvaSetEnabled   = 0x7DC00;   // thiscall window->SetEnabled(bool, bool recursive) ret 8
constexpr uint32_t kRvaElemText     = 0x80810;   // thiscall names->SetText(int idx, const std::wstring*) ret 8
constexpr uint32_t kRvaElemVisible  = 0x80D30;   // thiscall names->SetVisible(int idx, bool) ret 8
constexpr uint32_t kRvaElemEnabled  = 0x80D80;   // thiscall names->SetEnabled(int idx, bool) ret 8
constexpr uint32_t kRvaElem         = 0x80E50;   // thiscall names->Get(int idx) ret 4
constexpr uint32_t kRvaBaseVtbl     = 0x28E768;  // XMas::CBaseWindow
constexpr uint32_t kRvaFactoryVtbl  = 0x28E738;
constexpr uint32_t kRvaNewGameVtbl  = 0x292764;  // the chapter select's window (ctor 0x448CA0)
constexpr uint32_t kRvaButtonVtbl   = 0x2950A0;  // text button with arrows: +0x108 command, +0x164 arrow mode
constexpr uint32_t kRvaButtonArrows = 0x560D0;   // thiscall(a, rect*, rect*, bool) ret 0x10, slot 19: draws the arrows, only when highlighted
constexpr uint32_t kRvaNewGameLocks = 0x48FA0;   // thiscall: the chapters' locks from the savegame
constexpr uint32_t kRvaGetTexts     = 0x6E710;   // thiscall desk->(table id) ret 4: the text table (+0x38 count, +0x60 std::wstring[])
constexpr uint32_t kRvaTitleCalls[] = { 0x3BCD3, 0x3DC8F };   // SetText(0, chapter name): pause menu, level completed
constexpr uint32_t kRvaStartCalls[] = { 0x2D615, 0x2DE29 };   // v40: GetText(5, episode): the name over a chapter's first level
constexpr uint32_t kRvaGetText      = 0x2ACE0;   // thiscall desk->GetText(int base, int plus) ret 8, const std::wstring*
constexpr uint32_t kRvaCaption      = 0x2DAF0;   // thiscall desk->ShowCaption(const std::wstring*) ret 4, xmm2 s in all, xmm3 s before
constexpr uint8_t  kCaptionSig[10]  = { 0x55, 0x8B, 0xEC, 0x56, 0x8B, 0xB1, 0xF0, 0x02, 0x00, 0x00 };
constexpr uint32_t kDeskCaption     = 0x2F0;     // its window: flags +4 (bit 0 hidden), +0x74 s before, +0x70 s shown
constexpr uint32_t kRvaNumberCall   = 0x3BD65;                // SetText(1, "Level N"): pause menu
constexpr uint32_t kRvaNewGameCmd   = 0x49100;   // thiscall(a, cmd, param) ret 0xC, slot 1 of its vtable: a chapter (0xC) opens the
                                                 // level window at +0x78, a level there (0xE) goes to the desk as episode << 8 | level
constexpr int      kPickTitle = 2, kPickLevel0 = 3, kPickLock0 = 7;   // the level window's names
constexpr int      kNewGameChapter0 = 3, kNewGameLock0 = 8;
constexpr int      kNewGameOurRow   = 13;        // "RandomChapter" in its name list (AddButtonToFocusOrder)
constexpr int      kNewGameInfo     = 14;        // v31: "LevelsInfo", and "LevelInfo0".. in the level window
constexpr int      kPickInfo0       = 11;
constexpr uint32_t kRvaOptionsSize  = 0x28E37C;  // short w, h of the Options window (1024 x 700)
constexpr uint8_t  kDeskCmdSig[10]  = { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x0C, 0x53, 0x8B, 0xD9, 0x56 };
constexpr uint8_t  kPrologue[3]     = { 0x55, 0x8B, 0xEC };

constexpr int kCmdContinue = 6;     // pause menu "Continue"
constexpr int kCmdPlayLevel = 0xE;  // level select: param = episode << 8 | level

// Element indexes = positions in our name table (unique names, so the game's lookup is exact).
// v12.1: a frame per row count (FrameHub<n>, FramePage<n>), so the frame fits its rows.
constexpr int kTitle = 0, kTitleHard = 1, kLabel0 = 2, kValue0 = kLabel0 + kNativeRows, kHub0 = kValue0 + kNativeRows,
              kHard0 = kHub0 + kHubRows, kFrameHub1 = kHard0 + kHardRows, kFramePage1 = kFrameHub1 + kHubRows,
              kFrameHard = kFramePage1 + kNativeRows, kHelp = kFrameHard + 1, kNote = kHelp + 1, kBack = kNote + 1, kPages = kBack + 1, kElems = kPages + 1;
const char** ElemNames() {
    static std::vector<std::string> s;
    static const char* p[kElems] = {};
    if (s.empty()) {
        s.resize(kElems);
        s[kTitle] = "Title";
        s[kTitleHard] = "TitleHard";
        for (int i = 0; i < kNativeRows; ++i) {
            s[size_t(kLabel0 + i)] = "Label" + std::to_string(i);
            s[size_t(kValue0 + i)] = "Value" + std::to_string(i);
            s[size_t(kFramePage1 + i)] = "FramePage" + std::to_string(i + 1);
        }
        for (int i = 0; i < kHubRows; ++i) {
            s[size_t(kHub0 + i)] = "Hub" + std::to_string(i);
            s[size_t(kFrameHub1 + i)] = "FrameHub" + std::to_string(i + 1);
        }
        for (int i = 0; i < kHardRows; ++i) s[size_t(kHard0 + i)] = "Hard" + std::to_string(i);
        s[kFrameHard] = "FrameHard";
        s[kHelp] = "Help";
        s[kNote] = "Note";
        s[kBack] = "Back";
        s[kPages] = "Pages";
        for (int i = 0; i < kElems; ++i) p[i] = s[size_t(i)].c_str();
    }
    return p;
}

static_assert(sizeof(std::wstring) == 24, "SetText expects the MSVC x86 std::wstring layout");

using PFN_DeskCmd = bool(__fastcall*)(void* desk, void* edx, int a, int cmd, int param);
PFN_DeskCmd g_realCmd = nullptr;

bool     g_available = false, g_nativeWindow = false, g_tried = false, g_open = false, g_fromPause = false;
uint8_t* g_win = nullptr;
int      g_page = 0;
enum class View { Hub, Page };
View     g_view = View::Hub;          // v12: the category list or one page
constexpr int kAdvanced = 6, kMainGroup = 6, kCoopGroup = 7;   // v40: Categories(): the list under Advanced, then the first page and Co-op
int      g_cat = kMainGroup;                   // v12: the category the page belongs to
int      g_helpFor = -2;              // v12: the element the help text was last written for
std::vector<int> g_order;             // v17: the buttons on screen, top to bottom = the focus grid's rows
int      g_lastFocus = -1;            // v17: the button last focused or under the mouse
bool     g_usingPad = false, g_notePad = false;   // v17: what the hints are for, and what they show now
std::vector<void*> g_hidden;          // v12.1: the chapter select, hidden while the Hard list is open
bool     g_hardOnly = false;          // v10: opened from the chapter select's "Hard" row: the Hard page only
void*    g_hardDesk = nullptr;        // the chapter select's desk and argument, for starting episode 6
int      g_hardArg = 0;
void StartHardChapter(int c);
void PlayMenuSound(int which);
double   g_openedAt = 0;
std::atomic<WORD> g_pad{ 0 };
input::KeyHold g_holdKeys, g_holdPad;       // the key / button that closed the window isn't released yet
bool     g_displayDirty = false;
double   g_displayChangedAt = 0;
// Deferred level restart: 1 = resume from pause first, 2 = waiting for the pause menu to go, 3 = start.
int      g_restartStage = 0;
double   g_restartAt = 0;

double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}

template <class F> F Fn(uint32_t rva) { return reinterpret_cast<F>(game::Rva(rva)); }
void* Names() { return g_win + 0x50; }
core::ModConfig& Cfg() { return core::PluginMain::Instance().GetConfig(); }

void Log(const char* fmt, const char* a = "", const char* b = "") {
    diagnostics::Logger::Instance().Log(LogLevel::Info, "menu", fmt, a, b);
}

// ---- settings model ---------------------------------------------------------------------------------
struct Row {
    std::wstring label;
    std::function<std::wstring()> value;
    std::function<void(int dir)> step;      // dir -1 / +1
    std::function<bool()> visible;          // empty = always
    bool display = false;                   // needs the device reset (applied shortly after the last change)
    bool action = false;                    // runs something; the window closes
    std::function<std::wstring()> dynLabel; // v11: a label that changes (a friend's name)
    std::function<std::wstring()> help;     // v12: the help text while the row has the focus
    std::function<void()> open;             // v40: opens another page; the window stays
};
struct Page { const wchar_t* name; std::vector<Row> rows; bool hardList = false; bool live = false; };
std::wstring LabelOf(const Row& r) { return r.dynLabel ? r.dynLabel() : r.label; }

std::wstring OnOff(bool b) { return b ? L"On" : L"Off"; }
int Wrap(int i, int n) { return ((i % n) + n) % n; }
std::wstring Fmt(const wchar_t* fmt, double v) { wchar_t b[48]; swprintf_s(b, fmt, v); return b; }

Row Toggle(const wchar_t* label, bool& v) { return { label, [&v] { return OnOff(v); }, [&v](int) { v = !v; } }; }

// Cycles through choices; `cur` returns the current index or -1 (shown as `custom`, the first step picks 0).
Row Choice(const wchar_t* label, std::vector<std::wstring> names, std::function<int()> cur, std::function<void(int)> set,
           const wchar_t* custom = L"Custom") {
    std::wstring customS = custom;
    return { label,
             [=] { const int i = cur(); return i >= 0 && i < int(names.size()) ? names[size_t(i)] : customS; },
             [=](int dir) { const int i = cur(); set(i < 0 ? 0 : Wrap(i + dir, int(names.size()))); } };
}

// A number stepped within [lo, hi] (stops at the ends, like the game's own sliders).
Row Number(const wchar_t* label, float& v, float lo, float hi, float step, const wchar_t* fmt, float shown = 1.f) {
    return { label,
             [=, &v] { return Fmt(fmt, double(v * shown)); },
             [=, &v](int dir) { v = std::clamp(std::round((v + dir * step) / step) * step, lo, hi); } };
}

template <class T> int IndexOf(const std::vector<T>& list, const T& v) {
    for (size_t i = 0; i < list.size(); ++i) if (list[i] == v) return int(i);
    return -1;
}

// ---- presets and the player's own mix (core/presets.hpp) ---------------------------------------------------
core::presets::Chooser g_presets;
bool g_mineRead = false;
std::wstring MinePath() { return core::PluginMain::Instance().GetBaseDirectory() + L"\\scit-my-settings.toml"; }
void PresetsBegin() {
    core::ModConfig file;
    bool ok = false;
    if (!g_mineRead) {
        g_mineRead = true;
        if (GetFileAttributesW(MinePath().c_str()) != INVALID_FILE_ATTRIBUTES) {
            const auto res = core::LoadConfigFile(MinePath());
            ok = !res.had_parse_errors;
            file = res.config;
        }
    }
    g_presets.Begin(Cfg(), ok ? &file : nullptr);
}
void PresetsEnd() {
    g_presets.Keep(Cfg());
    static std::string written;
    if (!g_presets.has || core::instance::Index() != 0) return;
    const std::string now = core::SerializeConfigToml(g_presets.mine);
    if (now != written && core::SaveConfigFileAtomic(MinePath(), g_presets.mine)) written = now;
}
std::wstring PresetNow(const core::ModConfig& c) { return core::presets::Changed(c) ? std::wstring(L"My settings") : std::wstring(core::presets::Name(core::presets::Base(c))); }
// The preset made for a mode, or -1.
int FitFor(int mode) { return mode == 3 ? core::presets::kSpeedrunner : core::AdventureLike(mode) ? core::presets::kAdventure : -1; }

// The feature groups' master switches follow their settings, so the menu has no "enable" rows.
using core::presets::NormalizeMasters;

std::wstring Percent(float v) { return Fmt(L"%.0f%%", double((v < 0.f ? 1.f : v) * 100.f)); }
Row Volume(const wchar_t* label, float& v) {
    return { label, [&v] { return Percent(v); },
             [&v](int dir) {
                 const float cur = v < 0.f ? 1.f : v;
                 const float next = std::clamp(std::round(cur * 10.f + float(dir)) / 10.f, 0.f, 1.f);
                 v = next >= 0.999f ? -1.f : next;   // 100% = the game's own mix
             } };
}

bool CanRestartHere() {
    if (!g_fromPause || !game::InLevel()) return false;
    int e = 0, l = 0;
    uint8_t* s = game::Session();
    uint32_t classic = 1;
    return game::SessionLevel(e, l) && s && game::ReadU32(s + game::kSessClassic, classic) && classic == 0;
}

// ---- shared rows ----------------------------------------------------------------------------------------
Row SpeedRow(core::ModConfig& c) {
    static const std::vector<float> k = { 1.00f, 1.15f, 1.30f, 1.50f };
    static const wchar_t* names[] = { L"Original", L"Brisk", L"Fast", L"Turbo" };
    return { L"Speed",
             [&c] {
                 int i = -1;
                 for (size_t j = 0; j < k.size(); ++j) if (std::fabs(c.santa_speed - k[j]) < 0.005f) i = int(j);
                 const float run = gameplay::GameplayQol::Instance().VanillaRunSpeed() * c.santa_speed;
                 wchar_t b[64];
                 if (i == 0) swprintf_s(b, run > 0.f ? L"Original  %.1f m/s" : L"Original", double(run));
                 else if (run > 0.f) swprintf_s(b, L"%ls %.2fx  %.1f m/s", i >= 0 ? names[i] : L"", double(c.santa_speed), double(run));
                 else swprintf_s(b, L"%ls %.2fx", i >= 0 ? names[i] : L"", double(c.santa_speed));
                 return std::wstring(b);
             },
             [&c](int dir) {
                 int i = 0;
                 for (size_t j = 0; j < k.size(); ++j) if (c.santa_speed >= k[j] - 0.005f) i = int(j);
                 c.santa_speed = k[size_t(std::clamp(i + dir, 0, int(k.size()) - 1))];
             } };
}
Row FinderRow(core::ModConfig& c) {
    return Choice(L"Gift finder (LB/Tab)", { L"Off", L"Hidden first", L"Nearest" },
                  [&c] { return c.gift_finder ? 1 + c.gift_finder_mode : 0; },
                  [&c](int i) { c.gift_finder = i > 0; if (i > 0) c.gift_finder_mode = i - 1; });
}
Row FovRow(core::ModConfig& c) {
    return { L"Field of view",
             [&c] { return std::fabs(c.fov_degrees - 100.f) < 0.1f ? std::wstring(L"Original (100)") : Fmt(L"%.0f", c.fov_degrees); },
             [&c](int dir) { c.fov_degrees = std::clamp(std::round(c.fov_degrees / 5.f) * 5.f + 5.f * dir, 70.f, 130.f); } };
}
Row Scale(const wchar_t* label, float& v, float lo, float hi, float step) {
    return { label,
             [&v] { return std::fabs(v - 1.f) < 0.005f ? std::wstring(L"Original") : Fmt(L"%.2fx", v); },
             [=, &v](int dir) { v = std::clamp(std::round((v + dir * step) / step) * step, lo, hi); } };
}

// v12: one plain sentence for the help text under the list (shown while the row has the focus).
Row Help(Row r, const wchar_t* text) { std::wstring t = text; r.help = [t] { return t; }; return r; }
Row HelpFn(Row r, std::function<std::wstring()> f) { r.help = std::move(f); return r; }

// v21: the help text of the choice that is set.
Row HelpEach(Row r, std::function<int()> cur, std::vector<std::wstring> texts) {
    r.help = [cur = std::move(cur), texts = std::move(texts)] { const int i = cur(); return i >= 0 && i < int(texts.size()) ? texts[size_t(i)] : std::wstring(); };
    return r;
}
// v40: a row that does nothing as things are stays where it is, and its help text says why.
Row Needs(Row r, std::function<bool()> ok, const wchar_t* why) {
    r.help = [h = std::move(r.help), ok = std::move(ok), w = std::wstring(why)] { return !ok() ? w : h ? h() : std::wstring(); };
    return r;
}
// The Slayer modes and Nightmare can't be won without the sack: they bring the swipes when it is off.
bool SackGiven(const core::ModConfig& c) { return c.game_mode == 1 || c.game_mode == 2 || core::Nightmare(c); }
int DashNow(const core::ModConfig& c) { return core::Nightmare(c) && !c.santa_dash ? 1 : c.santa_dash; }   // v38
int SackNow(const core::ModConfig& c) { return SackGiven(c) ? std::max(1, c.santa_sack) : c.santa_sack; }

// v38: a creature row that doesn't count right now says so and can't be changed.
const wchar_t* CreaturesLocked(const core::ModConfig& c) { return gameplay::coop::Active() ? L"Paused in co-op" : core::Nightmare(c) ? L"Nightmare" : nullptr; }
void LockCreatures(Row& r) {
    r.value = [v = r.value] { const wchar_t* w = CreaturesLocked(Cfg()); return w ? std::wstring(w) : v(); };
    r.step = [s = r.step](int dir) { if (!CreaturesLocked(Cfg())) s(dir); };
    r.help = [h = r.help]() -> std::wstring {
        if (gameplay::coop::Active()) return L"Playing together, creatures keep to their original paths.";
        if (core::Nightmare(Cfg())) return L"Nightmare has its own creatures. Your settings come back in the other modes.";
        return h ? h() : std::wstring();
    };
}

std::wstring List(const std::vector<std::wstring>& parts, size_t most) {
    std::wstring s;
    for (size_t i = 0; i < parts.size() && i < most; ++i) s += (i ? L", " : L"") + parts[i];
    if (parts.size() > most) s += L" and " + std::to_wstring(parts.size() - most) + L" more";
    return s;
}
std::wstring PresetHelp(const core::ModConfig& c) {
    const int i = core::presets::Base(c);
    const auto d = core::presets::Differences(c, i);
    const int fit = FitFor(c.game_mode);      // v40: was a row of its own
    const std::wstring hint = fit >= 0 && fit != i ? std::wstring(L"  ") + core::presets::Name(fit) + L" is made for this mode." : std::wstring();
    if (d.empty()) return std::wstring(core::presets::Blurb(i)) + (!hint.empty() ? L"." + hint : g_presets.has ? L".  My settings stays in this list until you change something." : L".  A style sets how Santa plays; the mode stays.");
    return L"Your own mix: " + std::wstring(core::presets::Name(i)) + L", with other " + List({ d.begin(), d.end() }, hint.empty() ? 4 : 2) + L".  It is kept when you try a style." + hint;
}
std::wstring ModeHelp(const core::ModConfig& c) {
    if (gameplay::coop::Active() && c.game_mode) return L"Paused while you play together: it is Present Hunt for both of you.";   // v38
    const std::wstring t = std::wstring(gameplay::modes::Goal(c.game_mode)) + L".  ";
    if (core::Nightmare(c)) return t + L"Brings the sack and the dash.";
    if (SackGiven(c)) return t + L"This mode always has the sack and bounce kills.";
    return t + L"Picking a mode keeps your settings.";
}
// What is set now, for the list of groups.
std::wstring SantaNow(const core::ModConfig& c) {
    std::vector<std::wstring> v{ c.santa_anims ? L"Enhanced animations" : L"original animations", c.free_move ? L"3D analog" : L"original movement" };
    v.push_back(DashNow(c) == 0 ? L"dash off" : DashNow(c) == 1 ? L"short dash" : L"long dash");
    if (c.santa_ledge) v.push_back(L"ledges");
    if (SackNow(c)) v.push_back(L"sack");
    if (c.AnyExtraMove()) v.push_back(L"extra moves");
    return List(v, 9);
}
std::wstring CreaturesNow(const core::ModConfig& c) {
    if (core::Nightmare(c)) return L"set by Nightmare";
    std::vector<std::wstring> v{ c.creature_fight == 0 || (!c.creature_where && c.game_mode != 4) ? L"original paths" : std::wstring(c.creature_fight == 2 ? L"fierce" : L"normal") + (c.creature_where ? L" in every mode" : L"") };
    if (c.creature_speed > 1.001f) v.push_back(L"speed " + Fmt(L"%.4gx", double(c.creature_speed)));
    if (c.creature_tough) v.push_back(L"+" + std::to_wstring(c.creature_tough) + (c.creature_tough == 1 ? L" hit" : L" hits"));
    if (c.creature_rush) v.push_back(L"rushes");
    if (c.creature_knock) v.push_back(L"knockback");
    if (c.stomp_kills) v.push_back(L"bounce kills");
    return List(v, 9);
}
std::wstring HelpersNow(const core::ModConfig& c) {
    std::vector<std::wstring> v;
    if (c.gift_finder) v.push_back(L"gift finder");
    if (c.checkpoint_travel) v.push_back(L"checkpoint travel");
    if (c.pit_rescue) v.push_back(L"pit rescue");
    if (c.jump_buffering || c.coyote_time_override) v.push_back(L"easier jumps");
    if (c.infinite_lives) v.push_back(L"infinite lives");
    return v.empty() ? std::wstring(L"all off") : List(v, 9);
}

// v12 layout: the hub lists the categories; a category is one or two pages (LB / RB between pages).
// Every setting is on exactly one page.
void ShowHub(int focusRow);
void OpenGroup(int group);
std::vector<Page> BuildPages() {
    core::ModConfig& c = Cfg();
    std::vector<Page> p;

    // -- The first page (v40): what matters; everything else is under Advanced --
    {
        Page pg{ L"Mod Options", {} };
        std::vector<std::wstring> modes;
        for (int i = 0; i < gameplay::modes::kModeCount; ++i) modes.push_back(gameplay::modes::Name(i));
        pg.rows.push_back(HelpFn(Choice(L"Game mode", modes, [&c] { return c.game_mode; }, [&c](int i) { gameplay::modes::Select(c, i); }),
                                 [&c] { return ModeHelp(c); }));
        // Difficulty, or in Nightmare what a hit costs: one row in the same place.
        Row level = Choice(L"Difficulty", { L"Calm", L"Normal", L"Hard", L"Brutal" }, [&c] { return core::presets::Difficulty(c); }, [&c](int i) { core::presets::SetDifficulty(c, i); });
        Row cost = Choice(L"A hit costs", { L"One heart", L"Two hearts", L"Everything" }, [&c] { return c.nightmare_hit; }, [&c](int i) { c.nightmare_hit = i; });
        Row both{ L"Difficulty",
                  [&c, level, cost] { return gameplay::coop::Active() ? std::wstring(L"Paused in co-op") : core::Nightmare(c) ? cost.value() : level.value(); },
                  [&c, level, cost](int dir) { if (!gameplay::coop::Active()) (core::Nightmare(c) ? cost : level).step(dir); } };
        both.dynLabel = [&c] { return std::wstring(core::Nightmare(c) ? L"A hit costs" : L"Difficulty"); };
        both.help = [&c]() -> std::wstring {
            if (gameplay::coop::Active()) return L"Playing together, creatures keep to their original paths.";
            if (core::Nightmare(c)) return c.nightmare_hit == 0 ? L"Creatures take one heart a hit." : c.nightmare_hit == 1 ? L"Creatures take two hearts a hit."
                                         : L"True Nightmare: the first hit of a creature is the last. Its bests are kept apart.";
            const bool hearts = c.game_mode == 4;
            switch (core::presets::Difficulty(c)) {
            case 0: return L"Creatures keep to their own paths, as in the original game.";
            case 1: return hearts ? L"Creatures notice Santa, chase him and strike after a warning." : L"Creatures chase Santa and strike after a warning. Without hearts a touch costs a life.";
            case 2: return L"Fierce and faster creatures, two attack at once, they rush at Santa and can throw him off a ledge.";
            case 3: return L"They all attack at once, hardly warn, rush often and throw Santa far.";
            default: return L"Your own mix, from Advanced > Creatures. Left or right picks one of the levels instead.";
            }
        };
        pg.rows.push_back(both);
        pg.rows.push_back(HelpFn(Row{ L"Santa's style", [&c] { return PresetNow(c); }, [&c](int dir) { g_presets.Step(c, dir); } }, [&c] { return PresetHelp(c); }));
        {   // v10: the level's best Time Attack run as a ghost marker
            Row ghostRow = Help(Toggle(L"Race your best run", c.ta_ghost), L"Shows where your best Time Attack run was at this moment.");
            ghostRow.visible = [&c] { return c.game_mode == 3; };
            pg.rows.push_back(ghostRow);
        }
        Row coop = Help(Row{ L"Co-op", [] { return std::wstring(gameplay::coop::Active() ? L"Playing" : L"Open"); }, [](int) {} },
                        L"Beta: play together with a Steam friend who has the game and this mod.");
        coop.open = [] { OpenGroup(kCoopGroup); };
        pg.rows.push_back(coop);
        Row restart{ L"Restart level", [] { return std::wstring(L"Restart now"); }, [](int) { RequestRestartLevel(); }, [] { return CanRestartHere(); } };
        restart.action = true;
        pg.rows.push_back(Help(restart, L"Starts this level again from the beginning."));
        Row more = Help(Row{ L"Advanced", [] { return std::wstring(L"Open"); }, [](int) {} },
                        L"Every detail: Santa's look and moves, creatures, helpers, camera, controls, screen and sound.");
        more.open = [] { ShowHub(0); };
        pg.rows.push_back(more);
        p.push_back(std::move(pg));
    }

    // -- Santa (v21): one row a thing, the same in every mode. v33: Look changes nothing about how he plays, Moves does --
    {
        Page pg{ L"Look", {} };
        pg.rows.push_back(HelpEach(Choice(L"Animations", { L"Original", L"Enhanced", L"Enhanced v20" }, [&c] { return c.santa_anims; }, [&c](int i) { c.santa_anims = i; }),
                                   [&c] { return c.santa_anims; },
                                   { L"Santa's own animations, as in the original game.", L"A livelier run, jump and idle, and real steps. Looks only: he moves the same.",
                                     L"Enhanced as it was in v20, before the new steps. Here to compare." }));
        pg.rows.push_back(HelpEach(Toggle(L"Feet on the ground", c.feet_ground), [&c] { return c.feet_ground ? 1 : 0; },
                                   { L"Santa's boots stay level, as in the original game.", L"Santa's boots fit slopes and stairs. Looks only: he moves the same." }));
        pg.rows.push_back(Help(Choice(L"Suit colour", { L"Original", L"Green", L"Blue", L"Gold", L"Rainbow" },
                                      [&c] { return c.suit_colour; }, [&c](int i) { c.suit_colour = i; }),
                               L"The colour of your own Santa's suit. Rainbow changes slowly."));
        pg.rows.push_back(Help(Toggle(L"Present combo", c.present_combo),
                               L"Presents picked up quickly after each other count up, with sparkles and rising jingles."));
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"Moves", {} };
        pg.rows.push_back(HelpEach(Choice(L"Movement", { L"Original", L"3D analog" }, [&c] { return c.free_move ? 1 : 0; }, [&c](int i) { c.free_move = i == 1; }),
                                   [&c] { return c.free_move ? 1 : 0; },
                                   { L"As in the original game: left and right turn Santa, up runs.", L"Santa runs where the stick points, at any angle and speed. Works in every game mode." }));
        pg.rows.push_back(Help(SpeedRow(c), L"How fast Santa runs."));
        pg.rows.push_back(HelpEach(Choice(L"Dash (RB/Shift)", { L"Off", L"Short + sprint", L"Long" }, [&c] { return DashNow(c); }, [&c](int i) { c.santa_dash = i ? i : core::Nightmare(c) ? 1 : 0; }),
                                   [&c] { return DashNow(c); },
                                   { L"No dash, as in the original game.", L"Tap RB / Shift for a short dash, keep holding to sprint.",
                                     L"A long burst for as long as you hold RB / Shift. Works once in the air too." }));
        Row style = HelpEach(Choice(L"Dash style", { L"Hop", L"Ground" }, [&c] { return c.santa_dash_style; }, [&c](int i) { c.santa_dash_style = i; }),
                             [&c] { return c.santa_dash_style; },
                             { L"A dash from the ground starts with a jump. In the air and locked on it stays level.", L"A dash from the ground glides along it. Jump yourself to take the speed along." });
        pg.rows.push_back(Needs(style, [&c] { return DashNow(c) != 0; }, L"Only counts when the Dash is on."));
        pg.rows.push_back(HelpEach(Choice(L"Ledges", { L"Off", L"Grab + climb", L"Full" }, [&c] { return c.santa_ledge; }, [&c](int i) { c.santa_ledge = i; }),
                                   [&c] { return c.santa_ledge; },
                                   { L"Santa can't hold on to ledges, as in the original game.", L"Santa catches a ledge he just misses and pulls himself up.",
                                     L"Also: move along the edge, leap off it, climb low blocks and catch the edge you walk off." }));
        Row sack{ L"Sack (X/F)",
                  [&c] { static const wchar_t* n[] = { L"Off", L"Swipes", L"Swings + spin" }; return std::wstring(n[SackNow(c)]); },
                  [&c](int dir) { c.santa_sack = SackGiven(c) ? (SackNow(c) == 1 ? 2 : 1) : Wrap(c.santa_sack + dir, 3); } };
        pg.rows.push_back(HelpFn(sack, [&c] {
            static const wchar_t* t[] = { L"Santa can't swing his sack, as in the original game.", L"X / F: two quick swings, and a spin in the air.",
                                          L"X / F: three wide swings in a row that reach further, and a spin in the air." };
            return std::wstring(t[SackNow(c)]) + (SackGiven(c) ? L" This game mode needs the sack, so it can't be off." : L"");
        }));
        p.push_back(std::move(pg));
    }

    // -- Creatures (v20) --
    {
        Page pg{ L"Behaviour", {} };
        pg.rows.push_back(Help(Toggle(L"Bounce kills", c.stomp_kills), L"Jumping on a creature defeats it and bounces Santa up."));
        pg.rows.push_back(HelpFn(Choice(L"Fighting", { L"Calm", L"Normal", L"Fierce" }, [&c] { return c.creature_fight; }, [&c](int i) { c.creature_fight = i; }), [&c] {
            return std::wstring(c.creature_fight == 0 ? L"Creatures keep to their own paths." :
                                c.creature_fight == 1 ? L"The ones on foot chase Santa and strike once after a warning." :
                                SackNow(c) ? L"They charge and strike in a row. Swing (X / F) at the bright flash to parry; the next hit counts double."
                                           : L"They charge and strike in a row. Parrying needs the Sack: turn it on under Santa > Moves."); }));
        Row where = HelpEach(Choice(L"Where", { L"In Adventure", L"Every mode" }, [&c] { return c.creature_where; }, [&c](int i) { c.creature_where = i; }),
                             [&c] { return c.creature_where; },
                             { L"Creatures fight only in the Adventure mode.", L"Creatures fight in every mode. Without hearts a touch costs a life. Not in online co-op." });
        pg.rows.push_back(Needs(where, [&c] { return c.creature_fight != 0; }, L"Only counts when Fighting isn't Calm."));
        const auto fights = [&c] { return core::ResolveCreatures(c, false).fights; };
        const wchar_t* why = L"Only counts when creatures fight: set Difficulty on the first page to Normal or higher.";
        Row high = HelpEach(Choice(L"Out of reach", { L"Wait", L"Jump", L"Throw", L"Both" }, [&c] { return c.creature_reach; }, [&c](int i) { c.creature_reach = i; }),
                            [&c] { return c.creature_reach; },
                            { L"If they can't get to Santa, they wait and go home.", L"If they can't walk to Santa, they leap up to him or down after him.",
                              L"If they can't get to Santa, they throw snowballs. A well-timed swing (X / F) sends one back.",
                              L"If they can't walk to Santa, they leap after him or throw snowballs. A well-timed swing (X / F) sends one back." });
        pg.rows.push_back(Needs(high, fights, why));
        Row sight = Help(Choice(L"Sight", { L"Near (6 m)", L"Normal (9 m)", L"Far (13 m)" }, [&c] { return c.creature_sight; }, [&c](int i) { c.creature_sight = i; }),
                         L"How far they see ahead. Close by they also hear him on every side: walk slowly with the stick to be quiet.");
        pg.rows.push_back(Needs(sight, fights, why));
        for (size_t i = 1; i < pg.rows.size(); ++i) LockCreatures(pg.rows[i]);   // all but Bounce kills
        p.push_back(std::move(pg));
    }
    {   // v37: how strong they are, one by one; v40: at once = Difficulty on the first page
        Page pg{ L"Strength", {} };
        const auto fights = [&c] { return core::ResolveCreatures(c, false).fights; };
        const wchar_t* why = L"Only counts when creatures fight: set Difficulty on the first page to Normal or higher.";
        static const std::vector<float> speeds = { 1.f, 1.25f, 1.5f, 1.75f };
        pg.rows.push_back(Help(Choice(L"Speed", { L"Original", L"1.25x", L"1.5x", L"1.75x" },
                                      [&c] {
                                          for (size_t i = 0; i < speeds.size(); ++i) if (std::fabs(c.creature_speed - speeds[i]) < 0.01f) return int(i);
                                          return -1;
                                      },
                                      [&c](int i) { c.creature_speed = speeds[size_t(i)]; }),
                               L"How fast creatures are, in every mode. Not in online co-op."));
        Row quick = HelpEach(Choice(L"Reactions", { L"Normal", L"Quick", L"Very quick" }, [&c] { return c.creature_quick; }, [&c](int i) { c.creature_quick = i; }),
                             [&c] { return c.creature_quick; },
                             { L"They warn before every strike and rest after it.", L"Shorter warnings and shorter rests.", L"Hardly a warning, hardly a rest." });
        pg.rows.push_back(Needs(quick, fights, why));
        static const std::vector<int> count = { 1, 2, 0 };
        Row many = Help(Choice(L"Attackers at once", { L"One", L"Two", L"All" }, [&c] { return IndexOf(count, c.creature_attackers); },
                               [&c](int i) { c.creature_attackers = count[size_t(i)]; }),
                        L"How many strike at the same time. The others wait a few steps away.");
        pg.rows.push_back(Needs(many, fights, why));
        Row rush = HelpFn(Choice(L"Rush", { L"Off", L"Sometimes", L"Often" }, [&c] { return c.creature_rush; }, [&c](int i) { c.creature_rush = i; }), [&c]() -> std::wstring {
            if (!c.creature_rush) return L"Creatures don't run at Santa from afar.";
            return std::wstring(L"They run at Santa and throw him far, also off ledges. Dodge late, or ") +
                   (SackNow(c) ? L"parry: swing (X / F) at the bright flash." : L"parry. That needs the Sack: turn it on under Santa > Moves.");
        });
        pg.rows.push_back(Needs(rush, fights, why));
        pg.rows.push_back(HelpEach(Choice(L"Knockback", { L"Stops at edges", L"Off ledges", L"Far" }, [&c] { return c.creature_knock; }, [&c](int i) { c.creature_knock = i; }),
                                   [&c] { return c.creature_knock; },
                                   { L"In Adventure a hit pushes Santa back, but never over an edge.",
                                     L"A hit throws Santa back, also off a ledge. Without hearts the hit itself costs no life, only the fall does.",
                                     L"A hit throws Santa far, a charge even further. Without hearts the hit itself costs no life, only the fall does." }));
        pg.rows.push_back(Needs(Help(Choice(L"Damage", { L"One heart", L"Two hearts" }, [&c] { return c.creature_damage - 1; }, [&c](int i) { c.creature_damage = i + 1; }),
                               L"What a creature's hit costs in the Adventure mode."), [&c] { return c.game_mode == 4; }, L"Only counts in the Adventure mode, where Santa has hearts."));
        static const std::vector<int> tough = { 0, 1, 2 };
        pg.rows.push_back(Help(Choice(L"Toughness", { L"Original", L"+1 hit", L"+2 hits" }, [&c] { return IndexOf(tough, c.creature_tough); },
                                      [&c](int i) { c.creature_tough = i; }),
                               L"How many more hits it takes to defeat a creature, in every mode. Not in online co-op."));
        for (Row& row : pg.rows) LockCreatures(row);
        p.push_back(std::move(pg));
    }

    // -- Helpers --
    {
        Page pg{ L"Helpers", {} };
        pg.rows.push_back(Help(FinderRow(c), L"Hold LB / Tab for an arrow to the next present."));
        pg.rows.push_back(Help(Toggle(L"Checkpoint travel", c.checkpoint_travel), L"At a checkpoint, press Y / E to travel to any checkpoint you have reached."));
        pg.rows.push_back(Help(Toggle(L"Pit rescue", c.pit_rescue), L"Falling into a pit puts Santa back on the last safe ground. Off in Time Attack."));
        static const std::vector<int> buf = { 0, 80, 120, 160, 200 };
        pg.rows.push_back(Help(Choice(L"Jump buffer", { L"Off", L"80 ms", L"120 ms", L"160 ms", L"200 ms" },
                                      [&c] { return c.jump_buffering ? IndexOf(buf, c.jump_buffer_ms) : 0; },
                                      [&c](int i) { c.jump_buffering = i > 0; if (i > 0) c.jump_buffer_ms = buf[size_t(i)]; }),
                               L"A jump pressed just before landing still happens."));
        static const std::vector<int> coyote = { 0, 150, 200, 250, 300 };
        pg.rows.push_back(Help(Choice(L"Ledge jump time", { L"Original", L"150 ms", L"200 ms", L"250 ms", L"300 ms" },
                                      [&c] { return c.coyote_time_override ? IndexOf(coyote, c.coyote_time_ms) : 0; },
                                      [&c](int i) { c.coyote_time_override = i > 0; if (i > 0) c.coyote_time_ms = coyote[size_t(i)]; }),
                               L"How long after running off a ledge Santa can still jump."));
        pg.rows.push_back(Help(Scale(L"Air control", c.air_control_scale, 0.5f, 2.f, 0.25f), L"How much Santa can steer in the air."));
        pg.rows.push_back(Help(Toggle(L"Infinite lives", c.infinite_lives), L"Falling or getting hurt never ends the game."));
        p.push_back(std::move(pg));
    }

    // -- Extra moves (page 3 of Santa) --
    {
        Page pg{ L"Extra moves", {} };
        pg.rows.push_back(HelpEach(Choice(L"Bunny hop", { L"Off", L"Keep speed", L"Build speed" }, [&c] { return c.exp_bunny_hop; }, [&c](int i) { c.exp_bunny_hop = i; }),
                                   [&c] { return c.exp_bunny_hop; },
                                   { L"A jump right after landing is a normal jump.", L"Jumping again right as Santa lands keeps his speed.",
                                     L"Jumping again right as Santa lands makes him faster each time." }));
        pg.rows.push_back(Help(Toggle(L"Wall jump + slide", c.exp_wall_jump), L"Slide down walls and jump off them."));
        pg.rows.push_back(Help(Toggle(L"Wall run", c.exp_wall_run), L"Run along walls for a short way."));
        pg.rows.push_back(Help(Toggle(L"Ground pound (B/Ctrl)", c.exp_ground_pound), L"Slam down from the air."));
        pg.rows.push_back(Help(Toggle(L"Belly slide (B/Ctrl)", c.exp_slide), L"Slide on Santa's belly while running."));
        pg.rows.push_back(Help(Toggle(L"Glide (hold jump)", c.exp_glide), L"Hold jump while falling to float down slowly."));
        pg.rows.push_back(HelpEach(Choice(L"Low gravity", { L"Off", L"Moon", L"Floaty" }, [&c] { return c.exp_low_gravity; }, [&c](int i) { c.exp_low_gravity = i; }),
                                   [&c] { return c.exp_low_gravity; },
                                   { L"Santa falls as in the original game.", L"Much higher and longer jumps.", L"Slightly higher and longer jumps." }));
        Row super = Help(Toggle(L"Super bounce", c.exp_super_bounce), L"Press jump just as you bounce on a creature to fly much higher.");
        super.visible = [&c] { return c.stomp_kills || (c.game_mode != 0 && c.game_mode != 3); };   // the modes that always have bounce kills
        pg.rows.push_back(super);
        p.push_back(std::move(pg));
    }

    // -- Camera & controls --
    {
        Page pg{ L"Camera", {} };
        pg.rows.push_back(Help(FovRow(c), L"How wide the camera sees."));
        pg.rows.push_back(Help(Scale(L"Distance", c.camera_distance, 0.6f, 1.6f, 0.1f), L"How far the camera stays behind Santa."));
        pg.rows.push_back(Help(Scale(L"Height", c.camera_height, 0.5f, 2.f, 0.1f), L"How high the camera sits."));
        static const std::vector<float> smooth = { 0.f, 0.33f, 0.66f, 1.f };
        pg.rows.push_back(Help(Choice(L"Smooth follow", { L"Off", L"Light", L"Medium", L"Strong" },
                                      [&c] {
                                          for (size_t i = 0; i < smooth.size(); ++i) if (std::fabs(c.camera_smoothing - smooth[i]) < 0.02f) return int(i);
                                          return -1;
                                      },
                                      [&c](int i) { c.camera_smoothing = smooth[size_t(i)]; }),
                               L"The camera eases after Santa instead of following every step."));
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"Controls", {} };
        pg.rows.push_back(Help(Number(L"Move deadzone", c.left_stick_deadzone, 0.f, 0.5f, 0.05f, L"%.2f"), L"How far the left stick moves before Santa does."));
        pg.rows.push_back(Help(Number(L"Camera deadzone", c.right_stick_deadzone, 0.f, 0.5f, 0.05f, L"%.2f"), L"The same for the right stick."));
        pg.rows.push_back(Help(Number(L"Camera stick speed", c.right_stick_sensitivity, 0.5f, 2.5f, 0.25f, L"%.2fx"), L"How fast the right stick turns the camera."));
        pg.rows.push_back(Help(Toggle(L"Invert camera X", c.invert_camera_x), L"Turns the camera the other way left and right."));
        pg.rows.push_back(Help(Toggle(L"Invert camera Y", c.invert_camera_y), L"Turns the camera the other way up and down."));
        pg.rows.push_back(Help(Number(L"Mouse speed", c.mouse_sensitivity, 0.25f, 3.f, 0.25f, L"%.2fx"), L"How fast the mouse turns the camera."));
        pg.rows.push_back(Help(Number(L"Vibration", c.rumble_scale, 0.f, 1.f, 0.25f, L"%.0f%%", 100.f), L"Controller rumble strength."));
        static const std::vector<std::string> keys = { "", "F5", "F6", "F7", "F8", "BACKSPACE" };
        pg.rows.push_back(Help(Choice(L"Restart key", { L"Off", L"F5", L"F6", L"F7", L"F8", L"Backspace" },
                                      [&c] { return c.quick_restart_enabled ? IndexOf(keys, c.quick_restart_key) : 0; },
                                      [&c](int i) { c.quick_restart_enabled = i > 0; if (i > 0) c.quick_restart_key = keys[size_t(i)]; }),
                               L"A keyboard key that restarts the level at once."));
        p.push_back(std::move(pg));
    }

    // -- Screen & HUD --
    {
        Page pg{ L"Display", {} };
        Row mode = Choice(L"Window", { L"Original", L"Fullscreen", L"Borderless", L"Windowed" },
                          [&c] {
                              switch (c.window_mode) {
                              case core::WindowMode::Vanilla: return 0;
                              case core::WindowMode::Exclusive: return 1;
                              case core::WindowMode::Borderless: return 2;
                              default: return 3;
                              }
                          },
                          [&c](int i) {
                              static const core::WindowMode m[] = { core::WindowMode::Vanilla, core::WindowMode::Exclusive,
                                                                    core::WindowMode::Borderless, core::WindowMode::Windowed };
                              c.window_mode = m[i];
                          });
        mode.display = true;
        pg.rows.push_back(Help(mode, L"How the game shows on your screen. Changes apply in a moment."));

        static const std::vector<std::pair<int, int>> sizes = { { 0, 0 }, { 1280, 720 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 } };
        Row size = Choice(L"Window size", { L"Original", L"1280 x 720", L"1600 x 900", L"1920 x 1080", L"2560 x 1440" },
                          [&c] { return IndexOf(sizes, std::make_pair(c.width, c.height)); },
                          [&c](int i) { c.width = sizes[size_t(i)].first; c.height = sizes[size_t(i)].second; });
        size.display = true;
        size.visible = [&c] { return c.window_mode == core::WindowMode::Windowed; };
        pg.rows.push_back(Help(size, L"The size of the game's window."));

        Row mon{ L"Monitor",
                 [&c] { return Fmt(L"Monitor %.0f", double(c.monitor_index + 1)); },
                 [&c](int dir) {
                     const int n = std::max<int>(1, int(display::DisplayManager::Instance().GetMonitors().size()));
                     c.monitor_index = Wrap(c.monitor_index + dir, n);
                 },
                 [&c] { return c.window_mode != core::WindowMode::Vanilla && display::DisplayManager::Instance().GetMonitors().size() > 1; } };
        mon.display = true;
        pg.rows.push_back(Help(mon, L"Which screen the game uses."));

        Row vs = Choice(L"Vertical sync", { L"Original", L"On", L"Off" },
                        [&c] { return c.vsync == core::VSyncMode::Vanilla ? 0 : c.vsync == core::VSyncMode::On ? 1 : 2; },
                        [&c](int i) { c.vsync = i == 0 ? core::VSyncMode::Vanilla : i == 1 ? core::VSyncMode::On : core::VSyncMode::Off; });
        vs.display = true;
        pg.rows.push_back(Help(vs, L"Waits for the screen's refresh: no tearing, a little more delay."));

        static const std::vector<int> fps = { 0, 30, 60, 75, 90, 120, 144 };
        pg.rows.push_back(Help(Choice(L"Frame rate limit", { L"Off", L"30 fps", L"60 fps", L"75 fps", L"90 fps", L"120 fps", L"144 fps" },
                                      [&c] { return IndexOf(fps, c.fps_limit); }, [&c](int i) { c.fps_limit = fps[size_t(i)]; }),
                               L"The most frames per second the game draws."));
        static const std::vector<int> aniso = { -1, 2, 4, 8, 16 };
        pg.rows.push_back(Help(Choice(L"Texture filtering", { L"Original", L"2x", L"4x", L"8x", L"16x" },
                                      [&c] { return IndexOf(aniso, c.anisotropy); }, [&c](int i) { c.anisotropy = aniso[size_t(i)]; }),
                               L"Sharper ground and walls at a distance."));
        p.push_back(std::move(pg));
    }
    {
        Page pg{ L"On-screen info", {} };
        pg.rows.push_back(Help(Choice(L"Mod info position", { L"Top left", L"Top right", L"Bottom left", L"Bottom right" },
                                      [&c] { return c.hud_corner; }, [&c](int i) { c.hud_corner = i; }),
                               L"Where the mod's own counters sit on screen."));
        pg.rows.push_back(Help(Toggle(L"Presents left", c.present_tracker), L"How many presents are still hidden in the level."));
        Row cues = Toggle(L"Lock-on cues", c.lock_cues);
        pg.rows.push_back(Needs(Help(cues, L"Marks the creature you would lock onto, and the pointer warns in red."), [&c] { return core::AdventureLike(c.game_mode); },
                                L"Only counts in Adventure and Nightmare, which have the lock-on."));
        pg.rows.push_back(Help(Toggle(L"Level timer", c.practice_mode), L"A clock for the current level."));
        pg.rows.push_back(Help(Toggle(L"FPS counter", c.show_fps_counter), L"Frames per second."));
        pg.rows.push_back(Help(Toggle(L"Frame time graph", c.show_frametime_graph), L"A small graph of how smoothly frames arrive."));
        pg.rows.push_back(Help(Toggle(L"Ranks", c.ranks), L"S to D at the exit and under the levels. Off: Time Attack shows only the time. Your bests are kept either way."));
        pg.rows.push_back(Help(Choice(L"Chapter colours", { L"Original", L"Own" }, [&c] { return c.chapter_tone ? 1 : 0; }, [&c](int i) { c.chapter_tone = i == 1; }),
                               L"The light, sky and fog of the Towers and Remix chapters. Shows when a level starts."));
        p.push_back(std::move(pg));
    }

    // -- Sound (on top of the game's own Music / Effects volumes) --
    {
        Page pg{ L"Sound", {} };
        // v34: the mod brings no music files; a source without any says so (the game's music plays then).
        Row track = Choice(L"Soundtrack", { L"Game", L"Classic", L"Classic + Game", L"Christmas MIDI", L"Everything", L"Custom folder" },
                           [&c] { return c.music_source; }, [&c](int i) { c.music_source = i; });
        auto empty = [&c] { return c.music_source != 0 && audio::music::TrackCount(c.music_source) == 0; };
        track.dynLabel = [empty] { return std::wstring(empty() ? L"Soundtrack: no files" : L"Soundtrack"); };
        track.help = [&c, empty]() -> std::wstring {
            if (!empty()) return L"What plays in the menus and levels. A track goes on where it stopped.";
            const wchar_t* folder = c.music_source == 3 ? L"scit-music\\midi" : c.music_source == 5 ? L"scit-music\\custom" : c.music_source == 4 ? L"scit-music" : L"scit-music\\classic";
            return L"No files yet. \"Add my music\" in the mod's installer brings them in, or put them in " + std::wstring(folder) + L" yourself.";
        };
        pg.rows.push_back(track);
        pg.rows.push_back(Help(Toggle(L"Shuffle music", c.music_shuffle), L"Plays the soundtrack in a random order. Classic keeps its own."));
        pg.rows.push_back(Help(Volume(L"Effects", c.fx_volume), L"On top of the game's own volume settings."));
        pg.rows.push_back(Help(Volume(L"Music", c.music_volume), L"On top of the game's own volume settings."));
        pg.rows.push_back(Help(Volume(L"Ambience", c.ambient_volume), L"Wind, fire and other background sounds."));
        pg.rows.push_back(Help(Volume(L"Voices", c.voices_volume), L"Santa's and the creatures' voices."));
        pg.rows.push_back(Help(Volume(L"Menu sounds", c.interface_volume), L"Clicks in the menus."));
        p.push_back(std::move(pg));
    }

    // -- Hard chapters (v10): only from the chapter select's "Hard" row; v12: each with a look of its own --
    // -- Co-op (v11; v13: the Rust core): the Steam friends playing the game right now --
    {
        Page pg{ L"Co-op", {}, false, true };
        namespace co = gameplay::coop;
        pg.rows.push_back(HelpFn(Row{ L"Status", [] { return co::StatusText(); }, [](int) {} }, [] {
            return std::wstring(co::Active() ? L"The one who invited leads; the other follows them into each level."
                                             : L"Beta. Invite a friend or let them join you. Both need this mod, version " +
                                                   [] { const std::string v = core::VersionText(); return std::wstring(v.begin(), v.end()); }() + L".");
        }));
        // v16: Steam's own friend picker.
        Row steamInvite{ L"Invite through Steam", [] { return std::wstring(L"Open Steam"); }, [](int) { co::SteamInvite(); },
                         [] { return co::CanSteamInvite(); } };
        pg.rows.push_back(Help(steamInvite, L"Your friend gets a Steam invite. It starts the game for them and joins you."));
        Row open = Toggle(L"Friends can join", c.coop_open);
        open.visible = [] { return co::Available() && !co::Local() && !co::Active(); };
        pg.rows.push_back(Help(open, L"Friends can pick Join Game on you in Steam while you play alone."));
        for (int i = 0; i < 5; ++i) {
            Row r{ L"", [i] { return co::FriendAction(i); }, [i](int) { co::PickFriend(i); }, [i] { return i < co::FriendCount(); } };
            r.dynLabel = [i] { return co::FriendName(i) + (co::FriendInGame(i) && !co::Local() ? L"  (in game)" : L""); };
            r.help = [i] {
                if (co::Local()) return std::wstring(L"Another copy of the game on this PC.");
                if (co::FriendInvitesMe(i)) return std::wstring(L"They invited you. Join to play in their game.");
                return std::wstring(co::FriendInGame(i) ? L"Playing now. Invite them to play together."
                                                        : L"Online. Sends a Steam invite that starts the game for them.");
            };
            pg.rows.push_back(r);
        }
        Row none{ L"Friends", [] { return std::wstring(L"None online"); }, [](int) {},
                  [] { return !co::Active() && co::FriendCount() == 0 && co::Available(); } };
        pg.rows.push_back(HelpFn(none, [] {
            return std::wstring(co::Local() ? L"Start the game a second time to play together on this PC."
                                            : L"Steam friends who are online show here.");
        }));
        Row go{ L"Go to your partner", [] { return std::wstring(L"Travel now"); }, [](int) { co::GoToPartner(); },
                [] { return co::CanGoToPartner(); } };
        go.action = true;
        pg.rows.push_back(Help(go, L"Jump to where your partner is in this level."));
        Row leave{ L"Stop playing together", [] { return std::wstring(co::SessionState() == 3 ? L"Leave" : L"Cancel"); },
                   [](int) { co::Leave(); }, [] { return co::CanLeave(); } };
        leave.dynLabel = [] {
            const int st = co::SessionState();
            return std::wstring(st == 1 ? L"Invite pending" : st == 2 ? L"Joining" : L"Stop playing together");
        };
        leave.help = [] {
            return std::wstring(co::SessionState() == 3 ? L"Ends the session; you both keep playing on your own." : L"Stops waiting for your friend.");
        };
        pg.rows.push_back(leave);
        p.push_back(std::move(pg));
    }

    // -- What works together (v38) --
    {
        Page pg{ L"Together", {} };
        const auto say = [&pg](const wchar_t* label, const wchar_t* value, const wchar_t* text) {
            pg.rows.push_back(Help(Row{ label, [value] { return std::wstring(value); }, [](int) {} }, text));
        };
        say(L"Presents, lives", L"Shared", L"Presents, checkpoints, defeated creatures and lives count for both.");
        say(L"Moves and looks", L"Your own", L"Dash, sack, ledges, animations, 3D movement, camera, suit and music: each player's own settings.");
        say(L"Levels", L"All but Random", L"The original levels, and Towers, Journeys and Remix chapters that are ready on both PCs.");
        say(L"Game mode", L"Present Hunt", L"Adventure, Nightmare, the Slayer modes and Time Attack pause while you play together.");
        say(L"Creatures", L"Original", L"No chasing, rushing, throwing or extra speed and toughness while you play together.");
        say(L"Ranks and bests", L"Team rank only", L"Nothing is saved as a best. The Team style has a rank of its own.");
        p.push_back(std::move(pg));
    }

    // -- Co-op style (v18): the leader's settings count for both; the partner sees them --
    {
        Page pg{ L"Co-op style", {}, false, true };
        namespace co = gameplay::coop;
        auto rules = [&c] {
            return co::Leading() ? ScRules{ uint8_t(c.coop_style == 1), uint8_t(c.coop_bubble), uint8_t(c.coop_bubble_limit), uint8_t(c.coop_bounce),
                                            uint8_t(c.coop_twins), uint8_t(c.coop_exit), uint8_t(c.coop_combo), uint8_t(c.coop_rank) }
                                 : co::TeamNow().rules;
        };
        auto help = [](Row r, const wchar_t* text) {
            std::wstring t = text;
            r.help = [t] { return co::Leading() ? t : std::wstring(L"Your partner leads and picks this for both of you."); };
            return r;
        };
        auto onlyTeam = [rules] { return rules().team != 0; };
        pg.rows.push_back(help(Row{ L"Co-op style", [rules] { return std::wstring(rules().team ? L"Team" : L"Standard"); },
                                    [&c](int) { if (co::Leading()) c.coop_style = c.coop_style == 1 ? 0 : 1; } },
                               L"Standard: the normal game, shared. Team: moves and goals made for two. The leader's choice counts for both."));
        Row bubble{ L"Bubble", [rules]() -> std::wstring {
                        const ScRules r = rules();
                        return r.bubble == 0 ? L"Off" : r.bubble == 2 ? L"Unlimited" : std::to_wstring(int(r.limit)) + L" per level";
                    },
                    [&c](int dir) { if (co::Leading()) c.coop_bubble = Wrap(c.coop_bubble + dir, 3); }, onlyTeam };
        pg.rows.push_back(help(bubble, L"A fall or a hit puts you in a bubble until your partner touches it. Off: it costs a life, as usual."));
        auto sw = [&](const wchar_t* label, uint8_t ScRules::*now, bool core::ModConfig::*set, const wchar_t* text) {
            pg.rows.push_back(help(Row{ label, [rules, now] { return OnOff(rules().*now != 0); },
                                        [&c, set](int) { if (co::Leading()) c.*set = !(c.*set); }, onlyTeam }, text));
        };
        sw(L"Head bounce", &ScRules::bounce, &core::ModConfig::coop_bounce, L"Land on your partner's head to jump higher. Hold jump for even more.");
        sw(L"Twin presents", &ScRules::twins, &core::ModConfig::coop_twins, L"Three sparkling presents a level open only when you are both there. All three give a life.");
        sw(L"Exit waits for both", &ScRules::exit, &core::ModConfig::coop_exit, L"The level ends when you are both at the exit. Off: the first one there ends it for both.");
        sw(L"Shared combo", &ScRules::combo, &core::ModConfig::coop_combo, L"Presents picked up quickly by either of you count up together.");
        sw(L"Team rank", &ScRules::rank, &core::ModConfig::coop_rank, L"S to D at the exit, from your presents. Both being down costs a step.");
        Row reset{ L"Default rules", [] { return std::wstring(L"Reset"); }, [&c](int) { if (co::Leading()) c.ResetTeamRules(); }, onlyTeam };
        pg.rows.push_back(help(reset, L"Puts the rules above back to how they came."));
        p.push_back(std::move(pg));
    }

    {
        Page pg{ L"Hard chapters", {}, true, true };
        static const wchar_t* kHardNames[] = { L"", L"Chapter 1", L"Chapter 2", L"Chapter 3", L"Chapter 4", L"Chapter 5" };
        namespace rc = gameplay::random_chapter;
        for (int ch = 1; ch <= 5; ++ch) {
            Row r{ kHardNames[ch], [ch] { return rc::HardId(ch) ? rc::HardStatus(rc::HardId(ch)) : std::wstring(L"Coming later"); }, [ch](int) { if (const int id = rc::HardId(ch)) StartHardChapter(id); else PlayMenuSound(4); } };
            r.action = true;
            r.dynLabel = [ch] { return std::wstring(L"Chapter ") + std::to_wstring(ch) + L": " + rc::HardThemeName(ch); };
            r.help = [ch, &c] {
                const std::string names = scit::random::HardLevelNames(rc::HardId(ch));
                if (!names.empty()) return rc::HardThemeBlurb(ch) + L"  " + std::wstring(names.begin(), names.end()) + L".";
                if (c.hard_new) return rc::HardThemeBlurb(ch) + L"  Its new levels aren't made yet, so this plays the Remix ones.";
                return rc::HardThemeBlurb(ch) +
                       L"  Longer levels with stretches from other chapters, new traps and creatures, fewer checkpoints.";
            };
            pg.rows.push_back(r);
        }
        Row which{ L"Levels", [&c] { return std::wstring(c.hard_new ? L"Towers" : L"Remix"); }, [&c](int) { c.hard_new = !c.hard_new; if (c.chapter_levels) c.chapter_levels = c.hard_new ? 1 : 2; } };   // v27
        which.help = [] { return std::wstring(L"Towers: levels of their own, built upwards. Remix: the original levels, longer and harder."); };
        which.dynLabel = [&c] { return std::wstring(c.hard_new ? L"Levels: Towers" : L"Levels: Remix"); };
        pg.rows.push_back(which);
        p.push_back(std::move(pg));
    }
    return p;
}
std::vector<Page>& Pages() { static std::vector<Page> p = BuildPages(); return p; }

// The hub's categories: pages of Pages() by name, in order.
struct Category { const wchar_t* name; const wchar_t* blurb; std::function<std::wstring()> now; std::vector<int> pages; };
// The help text in the list: what it is about and, v21, how it is set.
std::wstring HubHelp(const Category& k) { const std::wstring n = k.now ? k.now() : L""; return std::wstring(k.blurb) + (n.empty() ? L"" : L"  Now: " + n + L"."); }
std::vector<Category>& Categories() {
    static std::vector<Category> cats = [] {
        std::vector<Category> v = {
            { L"Santa", L"His look and his moves, in every game mode.", [] { return SantaNow(Cfg()); }, {} },
            { L"Creatures", L"How they act and how strong they are, one by one.", [] { return CreaturesNow(Cfg()); }, {} },
            { L"Helpers", L"Gift finder, checkpoint travel and easier jumps.", [] { return HelpersNow(Cfg()); }, {} },
            { L"Camera & controls", L"Camera view, sticks, mouse and vibration.", {}, {} },
            { L"Screen", L"Window, frame rate and what shows on screen.", {}, {} },
            { L"Sound", L"The soundtrack and the volumes.", {}, {} },
            { L"Mod Options", L"Every setting applies at once and is saved when you leave.", {}, {} },        // kMainGroup
            { L"Co-op", L"Beta: play together with a Steam friend who has the game and this mod.", {}, {} },   // kCoopGroup
        };
        static const std::vector<std::vector<const wchar_t*>> of = {
            { L"Look", L"Moves", L"Extra moves" }, { L"Behaviour", L"Strength" }, { L"Helpers" }, { L"Camera", L"Controls" }, { L"Display", L"On-screen info" }, { L"Sound" },
            { L"Mod Options" }, { L"Co-op", L"Co-op style", L"Together" } };
        for (size_t k = 0; k < v.size(); ++k)
            for (const wchar_t* nm : of[k])
                for (size_t i = 0; i < Pages().size(); ++i)
                    if (!Pages()[i].hardList && wcscmp(Pages()[i].name, nm) == 0 &&
                        std::find(v[k].pages.begin(), v[k].pages.end(), int(i)) == v[k].pages.end())
                        v[k].pages.push_back(int(i));
        return v;
    }();
    return cats;
}
static_assert(kAdvanced <= kHubRows);
// v40: where a page is: "Creatures: Strength  2/2".
std::wstring PageTitle(const Category& k, const Page& page, int mine, int count) {
    std::wstring t = wcscmp(k.name, page.name) ? std::wstring(k.name) + L": " + page.name : std::wstring(page.name);
    if (count > 1) t += L"  " + std::to_wstring(mine) + L"/" + std::to_wstring(count);
    return t;
}
std::vector<Row*> g_shown;   // the current page's visible rows, row r = g_shown[r - 1]

// ---- game calls (SEH-guarded) -----------------------------------------------------------------------
void SetText(int idx, const std::wstring& s) {
    __try { Fn<void(__fastcall*)(void*, void*, int, const std::wstring*)>(kRvaElemText)(Names(), nullptr, idx, &s); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void ShowElem(int idx, bool on) {
    __try {
        Fn<void(__fastcall*)(void*, void*, int, int)>(kRvaElemVisible)(Names(), nullptr, idx, on);
        Fn<void(__fastcall*)(void*, void*, int, int)>(kRvaElemEnabled)(Names(), nullptr, idx, on);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void SetGameMenusEnabled(bool on) {
    auto setEnabled = Fn<void(__fastcall*)(void*, void*, int, int)>(kRvaSetEnabled);
    for (uint32_t off : { game::kDeskMainMenu, game::kDeskPauseMenu }) {
        void* w = nullptr;
        if (!game::ReadPtr(static_cast<uint8_t*>(game::Desk()) + off, w) || !w) continue;
        __try { setEnabled(w, nullptr, on, 1); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
}
void PlayMenuSound(int id) {   // desktop vtable slot 10: 0 click, 3 focus, 4 error
    void* desk = game::Desk();
    __try {
        void** vt = *static_cast<void***>(desk);
        reinterpret_cast<void(__fastcall*)(void*, void*, int)>(vt[10])(desk, nullptr, id);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
bool SetWindowVisible(bool on) {
    __try { Fn<void(__fastcall*)(void*, void*, int)>(kRvaSetVisible)(g_win, nullptr, on); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool GameCommand(int cmd, int param) {
    if (!g_realCmd || !game::Desk()) return false;
    __try { g_realCmd(game::Desk(), nullptr, 0, cmd, param); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

const Page& HardPage() {
    for (const Page& p : Pages()) if (p.hardList) return p;
    return Pages().back();
}
// The list's buttons: the categories, or the Hard chapters (v17: rows of their own, as New Game's chapters).
int HubCount() { return g_hardOnly ? std::min(int(HardPage().rows.size()), kHardRows) : kAdvanced; }
int List0() { return g_hardOnly ? kHard0 : kHub0; }

bool Shows(int page) {   // a page with at least one row to show
    for (Row& r : Pages()[size_t(page)].rows) if (!r.visible || r.visible()) return true;
    return false;
}
// A chapter that isn't built yet says so in the help text (in the row it would run under the arrows).
std::wstring HardHelp(const Row& r) {
    if (!r.action) return r.help();   // v27: New / Remix
    const std::wstring st = r.value();
    return st == L"Ready" ? r.help() : L"This chapter: " + st + L".  The levels are built once, in the background.";
}
// The hints name the buttons of what was used last.
enum class Hint { Chapters, List, First, Page, Pages };
std::wstring HintText(bool pad, Hint h) {
    switch (h) {
    case Hint::Chapters: return pad ? L"A: choose    B: back" : L"Enter: choose    Esc: back";
    case Hint::List:     return pad ? L"A: open    B: back" : L"Enter: open    Esc: back";
    case Hint::First:    return pad ? L"B: close" : L"Esc: close";
    case Hint::Page:     return pad ? L"B: back" : L"Esc: back";
    default:             return pad ? L"LB / RB: page    B: back" : L"Q / E: page    Esc: back";
    }
}

uint8_t* ElemPtr(int idx) {
    if (!g_win) return nullptr;
    __try { return static_cast<uint8_t*>(Fn<void*(__fastcall*)(void*, void*, int)>(kRvaElem)(Names(), nullptr, idx)); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
// The desktop (window +0x4C) keeps its own copy of the focus at its +0x70 while keys / pad drive the menus
// ([desk+0x134] == 1); that copy is the one the game moves and draws the arrows for (0x424020 / 0x42B13B).
// When the player changes from the mouse to the pad the game starts from the window's copy (0x423FD3).
uint8_t* FocusDesk() {
    if (!g_win) return nullptr;
    __try {
        auto* d = *reinterpret_cast<uint8_t**>(g_win + 0x4C);
        return d && *reinterpret_cast<int*>(d + 0x134) == 1 ? d : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
// The button at the focus position (x, y words; the window's or the desktop's +0x70), -1 = none.
int GridElem() {
    if (!g_win) return -1;
    uint8_t* d = FocusDesk();
    const uint32_t f = *reinterpret_cast<uint32_t*>((d ? d : g_win) + 0x70);
    for (size_t i = 0; i < g_order.size(); ++i) if (grid::Pos(int(i)) == f) return g_order[i];
    return -1;
}
// Puts the focus on element idx (its position, as the game's own focus moves do).
void FocusElem(int idx) {
    const auto it = std::find(g_order.begin(), g_order.end(), idx);
    if (!g_win || it == g_order.end()) return;
    const uint32_t p = grid::Pos(int(it - g_order.begin()));
    *reinterpret_cast<uint32_t*>(g_win + 0x70) = p;
    if (uint8_t* d = FocusDesk()) *reinterpret_cast<uint32_t*>(d + 0x70) = p;
}
void SetElemPos(int idx, uint32_t pos) {
    uint8_t* e = ElemPtr(idx);
    if (!e) return;
    __try { *reinterpret_cast<uint32_t*>(e + 0x14) = pos; } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
// v17: the buttons on screen are the only steps of the focus grid (see focus_grid.hpp).
void WriteGrid(const std::vector<int>& order) {
    const int before = GridElem();
    g_order = order;
    const std::vector<uint32_t> pos = grid::Positions(kElems, order);
    for (int i = 0; i < kElems; ++i) SetElemPos(i, pos[size_t(i)]);
    FocusElem(grid::Keep(order, before));
}
// The button the player looks at: under the mouse (its highlight flag, +4 bit 2, the one the game draws the
// arrows for), or the pad / keyboard focus.
int FocusedElem() {
    if (!g_win) return -1;
    if (FocusDesk()) return g_lastFocus = GridElem();
    for (int idx : g_order) {
        uint8_t* e = ElemPtr(idx);
        uint32_t flags = 0;
        if (!e || !game::ReadU32(e + 4, flags) || !(flags & 4u)) continue;
        if (idx != g_lastFocus) FocusElem(idx);   // a pad picked up now goes on from here
        return g_lastFocus = idx;
    }
    // Between two rows: the last one stays.
    return std::find(g_order.begin(), g_order.end(), g_lastFocus) != g_order.end() ? g_lastFocus : -1;
}

int PagesHere() {   // of this group, with something to show
    int n = 0;
    for (int pi : Categories()[size_t(g_cat)].pages) n += Shows(pi) || pi == g_page ? 1 : 0;
    return n;
}
Hint HintNow() {
    if (g_view == View::Hub) return g_hardOnly ? Hint::Chapters : Hint::List;
    return g_cat == kMainGroup ? Hint::First : PagesHere() > 1 ? Hint::Pages : Hint::Page;
}

void SetNote() {
    g_notePad = g_usingPad;
    SetText(kNote, HintText(g_usingPad, HintNow()));
}

void Refresh() {
    const bool hub = g_view == View::Hub;
    g_shown.clear();
    int rows = 0;
    std::vector<int> order;
    if (hub) {
        rows = HubCount();
        for (int i = 0; i < kHubRows; ++i) {
            const bool on = !g_hardOnly && i < rows;
            ShowElem(kHub0 + i, on);
            if (on) { SetText(kHub0 + i, Categories()[size_t(i)].name); order.push_back(kHub0 + i); }
        }
        for (int i = 0; i < kHardRows; ++i) {
            const bool on = g_hardOnly && i < rows;
            ShowElem(kHard0 + i, on);
            if (on) { SetText(kHard0 + i, LabelOf(HardPage().rows[size_t(i)])); order.push_back(kHard0 + i); }
        }
        for (int r = 0; r < kNativeRows; ++r) { ShowElem(kLabel0 + r, false); ShowElem(kValue0 + r, false); }
        SetText(g_hardOnly ? kTitleHard : kTitle, g_hardOnly ? L"Hard chapters" : L"Advanced");
    } else {
        for (int i = 0; i < kHubRows; ++i) ShowElem(kHub0 + i, false);
        for (int i = 0; i < kHardRows; ++i) ShowElem(kHard0 + i, false);
        Page& page = Pages()[size_t(g_page)];
        for (Row& r : page.rows) if (!r.visible || r.visible()) g_shown.push_back(&r);
        rows = std::min(int(g_shown.size()), kNativeRows);
        // Pages of this category with something to show (LB / RB), and where this one is among them.
        int count = 0, mine = 0;
        for (int pi : Categories()[size_t(g_cat)].pages) {
            if (!Shows(pi) && pi != g_page) continue;
            ++count;
            if (pi == g_page) mine = count;
        }
        SetText(kTitle, PageTitle(Categories()[size_t(g_cat)], page, mine, count));
        if (count > 1) order.push_back(kPages);   // v36: one step above the first row; left / right there turns the page
        for (int r = 0; r < kNativeRows; ++r) {
            const Row* row = r < rows ? g_shown[size_t(r)] : nullptr;
            ShowElem(kLabel0 + r, row != nullptr);
            ShowElem(kValue0 + r, row != nullptr);
            if (!row) continue;
            SetText(kLabel0 + r, LabelOf(*row));
            SetText(kValue0 + r, row->value());
            order.push_back(kValue0 + r);
        }
    }
    order.push_back(kBack);
    const bool hard = hub && g_hardOnly;
    ShowElem(kTitle, !hard);
    ShowElem(kPages, !hub && PagesHere() > 1);
    ShowElem(kTitleHard, hard);
    ShowElem(kFrameHard, hard);
    rows = std::max(rows, 1);
    for (int n = 1; n <= kHubRows; ++n) ShowElem(kFrameHub1 + n - 1, hub && !hard && n == rows);
    for (int n = 1; n <= kNativeRows; ++n) ShowElem(kFramePage1 + n - 1, !hub && n == rows);
    SetNote();
    ShowElem(kNote, true);
    WriteGrid(order);
    g_helpFor = -2;   // the help text follows on the next frame
}

std::wstring HelpText(int f) {
    if (g_view == View::Hub) {
        const int i = f - List0();
        const bool row = i >= 0 && i < HubCount();
        if (g_hardOnly) return row ? HardHelp(HardPage().rows[size_t(i)]) : std::wstring(L"The five chapters, longer and harder, each with a look of its own.");
        return row ? HubHelp(Categories()[size_t(i)]) : std::wstring(L"Every setting applies at once and is saved when you leave.");
    }
    if (f >= kValue0 && f < kValue0 + kNativeRows && size_t(f - kValue0) < g_shown.size()) {
        const Row* r = g_shown[size_t(f - kValue0)];
        return r->help ? r->help() : std::wstring();
    }
    return Categories()[size_t(g_cat)].blurb;
}
void UpdateHelp() {
    const int f = FocusedElem();
    if (f == g_helpFor) return;
    g_helpFor = f;
    const std::wstring text = HelpText(f);
    SetText(kHelp, text);
    ShowElem(kHelp, !text.empty());
}

void ShowHub(int focusRow) {
    g_view = View::Hub;
    Refresh();
    g_lastFocus = List0() + std::clamp(focusRow, 0, HubCount() - 1);
    FocusElem(g_lastFocus);
}
void ShowPage(int page, int focusRow = 0) {
    g_view = View::Page;
    g_page = page;
    Refresh();
    g_lastFocus = kValue0 + std::clamp(focusRow, 0, std::max(0, std::min(int(g_shown.size()), kNativeRows) - 1));
    FocusElem(g_lastFocus);
}
// v40: a group's first page with something to show.
void OpenGroup(int group) {
    const Category& cat = Categories()[size_t(group)];
    if (cat.pages.empty()) return;
    g_cat = group;
    int first = cat.pages.front();
    for (int pi : cat.pages) if (Shows(pi)) { first = pi; break; }
    ShowPage(first);
}
// The first page, on the row it was left from.
void ShowFirst(const wchar_t* from = nullptr) {
    OpenGroup(kMainGroup);
    if (!from) return;
    for (size_t i = 0; i < g_shown.size(); ++i) if (g_shown[i]->label == from) { g_lastFocus = kValue0 + int(i); FocusElem(g_lastFocus); }
}

// LB / RB: the next page of this group with something to show, round and round.
void ChangePage(int dir, bool arrows = false) {
    if (g_hardOnly || g_view != View::Page || PagesHere() < 2) return;
    const std::vector<int>& pages = Categories()[size_t(g_cat)].pages;
    int at = std::max(0, IndexOf(pages, g_page));
    for (size_t guard = 0; guard < pages.size(); ++guard) {
        at = Wrap(at + dir, int(pages.size()));
        if (Shows(pages[size_t(at)])) break;
    }
    ShowPage(pages[size_t(at)]);
    if (arrows) { g_lastFocus = kPages; FocusElem(kPages); }   // the arrows keep the focus for the next press
    PlayMenuSound(3);
}

// v36: the page arrows. The game draws a button's arrows only while it is highlighted; these two always show, so
// this one button has a copy of its class's vtable with the arrow drawing (slot 19) wrapped.
using PFN_Arrows = void(__fastcall*)(void*, void*, void*, const short*, const short*, int);
constexpr int kArrowSlot = 19, kButtonSlots = 20;
void* g_pageVtbl[kButtonSlots + 1] = {};   // [0] = the class's type info, which stands before the first slot
void __fastcall DrawPageArrows(void* self, void*, void* to, const short* box, const short* text, int skip) {
    auto* b = static_cast<uint8_t*>(self);
    auto& flags = *reinterpret_cast<uint32_t*>(b + 4);
    const uint32_t was = flags;
    const uint8_t sides = b[0x16C];
    if (!(was & 4u)) b[0x16C] = 0;   // not under the mouse: both arrows the same, not one of them dimmed
    flags |= 4u;
    reinterpret_cast<PFN_Arrows>(game::Rva(kRvaButtonArrows))(self, nullptr, to, box, text, skip);
    flags = was;
    b[0x16C] = sides;
}
void MakePageArrows(uint8_t* b) {
    if (!b) return;
    SetText(kPages, L" ");   // the title is an element of its own, in the titles' look
    *reinterpret_cast<int*>(b + 0x164) = 2;
    *reinterpret_cast<int*>(b + 0x168) = kCmdPage + 1;
    b[0x16C] = 1;
    void** vt = *reinterpret_cast<void***>(b);
    if (vt != game::Rva<void*>(kRvaButtonVtbl) || vt[kArrowSlot] != game::Rva(kRvaButtonArrows)) { Log("Page arrows: the button differs, they show only when pointed at"); return; }
    memcpy(g_pageVtbl, vt - 1, sizeof g_pageVtbl);
    g_pageVtbl[1 + kArrowSlot] = reinterpret_cast<void*>(&DrawPageArrows);
    *reinterpret_cast<void***>(b) = g_pageVtbl + 1;
}

// ---- building the window ----------------------------------------------------------------------------
bool Create() {
    auto* desk = static_cast<uint8_t*>(game::Desk());
    void* mgr = nullptr;
    if (!desk || !game::ReadPtr(desk + game::kDeskUiMgr, mgr) || !mgr) { Log("Native window: no UI manager"); return false; }
    for (uint32_t rva : { kRvaNew, kRvaWindowCtor, kRvaFactoryCtor, kRvaNameTable, kRvaLoadTemplate, kRvaFocusInit,
                          kRvaFocusFirst, kRvaAddChild, kRvaSetVisible, kRvaSetEnabled, kRvaElemText, kRvaElemVisible,
                          kRvaElemEnabled, kRvaElem }) {
        if (memcmp(game::Rva<uint8_t>(rva), kPrologue, sizeof kPrologue) != 0) { Log("Native window: game code differs"); return false; }
    }
    __try {
        auto* win = static_cast<uint8_t*>(Fn<void*(__cdecl*)(size_t)>(kRvaNew)(0x78));
        if (!win) return false;
        memset(win, 0, 0x78);
        // Centered like COptionsWindow (+0x12), in the desktop's own coordinates.
        const short* size = game::Rva<short>(kRvaOptionsSize);
        const short* dr = reinterpret_cast<short*>(desk + 0x0C);   // l, t, r, b
        short rect[4];
        rect[0] = short(((dr[2] - dr[0]) - size[0]) / 2 + 0x12);
        rect[1] = short(((dr[3] - dr[1]) - size[1]) / 2 + 0x12);
        rect[2] = short(rect[0] + size[0]);
        rect[3] = short(rect[1] + size[1]);
        Fn<void(__fastcall*)(void*, void*, const short*, int)>(kRvaWindowCtor)(win, nullptr, rect, 0x80);
        Fn<void(__fastcall*)(void*, void*, void*)>(kRvaFactoryCtor)(win + 0x40, nullptr, desk);
        *reinterpret_cast<void**>(win) = game::Rva(kRvaBaseVtbl);
        *reinterpret_cast<void**>(win + 0x40) = game::Rva(kRvaFactoryVtbl);
        *reinterpret_cast<uint32_t*>(win + 0x48) = kNativeTemplate;
        *reinterpret_cast<void**>(win + 0x4C) = desk;
        Fn<void(__fastcall*)(void*, void*, int, const char**)>(kRvaNameTable)(win + 0x50, nullptr, kElems, ElemNames());
        *reinterpret_cast<uint16_t*>(win + 0x70) = 0xFFFF;
        *reinterpret_cast<uint16_t*>(win + 0x72) = 0xFFFF;
        win[0x74] = 0;
        auto load = Fn<void(__fastcall*)(void*, void*, int, void*, void*, int)>(kRvaLoadTemplate);
        load(mgr, nullptr, 3, win + 0x40, win, 0x14);                 // FrameTemplateDefault: frame + parchment
        load(mgr, nullptr, kNativeTemplate, win + 0x40, win, 0x14);
        Fn<void(__fastcall*)(void*, void*, int)>(kRvaFocusInit)(win + 0x50, nullptr, 0);
        uint16_t out[2] = { 0xFFFF, 0xFFFF };
        const uint16_t* f = Fn<const uint16_t*(__fastcall*)(void*, void*, uint16_t*)>(kRvaFocusFirst)(win + 0x50, nullptr, out);
        if (f) { *reinterpret_cast<uint16_t*>(win + 0x70) = f[0]; *reinterpret_cast<uint16_t*>(win + 0x72) = f[1]; }
        Fn<void(__fastcall*)(void*, void*, void*)>(kRvaAddChild)(desk, nullptr, win);
        Fn<void(__fastcall*)(void*, void*, int)>(kRvaSetVisible)(win, nullptr, 0);
        g_win = win;
        // Value buttons become left/right selectors, like the game's Options rows (factory override 0x449670).
        int found = 0;
        for (int i = 0; i < kNativeRows; ++i) {
            auto* b = static_cast<uint8_t*>(Fn<void*(__fastcall*)(void*, void*, int)>(kRvaElem)(win + 0x50, nullptr, kValue0 + i));
            if (!b) continue;
            ++found;
            *reinterpret_cast<int*>(b + 0x164) = 2;
            *reinterpret_cast<int*>(b + 0x168) = kCmdRow + 2 * i + 1;
            b[0x16C] = 1;
        }
        MakePageArrows(static_cast<uint8_t*>(Fn<void*(__fastcall*)(void*, void*, int)>(kRvaElem)(win + 0x50, nullptr, kPages)));
        // v17: the lists' arrows stand at the row's edges and point inwards, as on New Game's chapters (its
        // factory 0x448EC0 gives them mode 1; the plain factory's 0 puts the arrows tight around the text).
        for (int i = 0; i < kHubRows + kHardRows; ++i)
            if (auto* b = static_cast<uint8_t*>(Fn<void*(__fastcall*)(void*, void*, int)>(kRvaElem)(win + 0x50, nullptr, kHub0 + i)))
                *reinterpret_cast<int*>(b + 0x164) = 1;
        diagnostics::Logger::Instance().Log(LogLevel::Info, "menu", "Native window created (%d of %d value buttons)", found, kNativeRows);
        return found == kNativeRows;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Log("Native window: creating it faulted");
        g_win = nullptr;
        return false;
    }
}

void ApplyDisplayNow() {
    if (!g_displayDirty) return;
    g_displayDirty = false;
    display::DisplayManager::Instance().RequestLiveReset();
    Log("Display settings changed: resetting the device through the game's own recovery");
}

// v17: New Game's own factory knows only its chapters (commands 0xC / 0xD), so our "Hard" row came out with
// the arrows tight around the text. Same arrows as its neighbours (arrow mode 1).
// v28: the same row chooses what the five chapters above it are: the game's own, the Hard ones or the Remixes.
void WinText(uint8_t* w, int idx, const std::wstring& s) {
    __try { Fn<void(__fastcall*)(void*, void*, int, const std::wstring*)>(kRvaElemText)(w + 0x50, nullptr, idx, &s); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void WinElem(uint8_t* w, int idx, int visible, int enabled) {   // -1: leave it
    __try {
        if (visible >= 0) Fn<void(__fastcall*)(void*, void*, int, int)>(kRvaElemVisible)(w + 0x50, nullptr, idx, visible);
        if (enabled >= 0) Fn<void(__fastcall*)(void*, void*, int, int)>(kRvaElemEnabled)(w + 0x50, nullptr, idx, enabled);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
void WinLocks(uint8_t* w) {
    __try { Fn<void(__fastcall*)(void*, void*)>(kRvaNewGameLocks)(w, nullptr); } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
const std::wstring* GameString(uint32_t id) {   // one of the game's own texts, in the language it runs in
    auto* desk = static_cast<uint8_t*>(game::Desk());
    __try {
        auto* t = static_cast<uint8_t*>(Fn<void*(__fastcall*)(void*, void*, uint32_t)>(kRvaGetTexts)(desk, nullptr, *reinterpret_cast<uint32_t*>(desk + 0x298)));
        if (!t || id >= *reinterpret_cast<uint32_t*>(t + 0x38)) return nullptr;
        return *reinterpret_cast<const std::wstring**>(t + 0x60) + id;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}

std::wstring LevelsRow(int which) { return which == 1 ? L"Levels: Towers" : which == 3 ? L"Levels: Journeys" : which == 2 ? L"Levels: Remix" : L"Levels: Original"; }
std::wstring LevelsInfo(int which) {   // v31: what that choice is
    return which == 1 ? L"Open levels, built upwards." : which == 3 ? L"Narrow paths through forest, town and more."
         : which == 2 ? L"The original levels, longer and harder." : L"The game's own levels.";
}
// v31: the small line under a level: its name where it has one of its own, and the best rank in the mode that is on.
std::wstring LevelInfo(const std::wstring& name, int rank) {
    if (rank < 0) return name;
    const std::string l = gameplay::modemath::RankLetter(rank);
    const std::wstring letter(l.begin(), l.end());
    return name.empty() ? L"Best: " + letter : name + L"  (" + letter + L")";
}
// The game numbers every named element for the focus, our texts too, and the pad only moves to the next number: take the
// texts out and close the gap. Once per window; a text that is out already stays out.
void SkipInGrid(uint8_t* w, int first, int count) {
    __try {
        const int n = std::min(*reinterpret_cast<int*>(w + 0x50), 64);
        auto** all = *reinterpret_cast<uint8_t***>(w + 0x50 + 0x14);
        int16_t* pos[64] = {};
        for (int i = 0; i < n; ++i) pos[i] = all[i] ? reinterpret_cast<int16_t*>(all[i] + 0x14) : nullptr;
        for (int k = first; k < first + count; ++k) grid::Drop(pos, n, k, reinterpret_cast<int16_t*>(w + 0x70));
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
std::wstring ChapterRow(int id) {
    namespace rc = gameplay::random_chapter;
    if (!id) return L"Coming later";   // v30: Hard 2 grows chapter by chapter
    const std::wstring s = rc::HardStatus(id);
    // Short, the row is narrow; picking a chapter that isn't ready says the rest.
    const bool soon = s.rfind(L"Preparing", 0) == 0 || s == L"Waiting";
    return rc::HardChapterName(id) + (s == L"Ready" ? L"" : soon ? L" (wait)" : L" (failed)");
}

uint8_t* g_newGame = nullptr;   // the chapter window while it shows
bool g_rowsWork = false;        // its rows are ours to name

uint8_t* LevelWindow(uint8_t* w) {   // the chapter window's own "which level" window, while it shows
    auto* p = *reinterpret_cast<uint8_t**>(w + 0x78);
    return p && !(*reinterpret_cast<uint32_t*>(p + 4) & 1) ? p : nullptr;
}

void DressChapters(uint8_t* w) {
    static int last = -1;
    static double at = 0;
    static std::wstring shown[7];
    const bool visible = w && !(*reinterpret_cast<uint32_t*>(w + 4) & 1);
    if (!visible) { g_newGame = nullptr; last = -1; return; }
    g_newGame = w;
    g_rowsWork = true;
    uint8_t* pick = LevelWindow(w);
    if (pick) { last = -1; return; }   // the level window is in front: the chapters are locked behind it
    const int which = Cfg().chapter_levels;
    const bool fresh = last != which;
    if (!fresh && Now() - at < 0.25) return;
    at = Now();
    auto put = [&](int slot, int idx, const std::wstring& s) { if (fresh || shown[slot] != s) { shown[slot] = s; WinText(w, idx, s); } };
    put(5, kNewGameOurRow, LevelsRow(which));
    SkipInGrid(w, kNewGameInfo, 1);
    put(6, kNewGameInfo, LevelsInfo(which));
    for (int i = 0; i < 5; ++i) {
        if (which) {
            const int id = gameplay::random_chapter::HardId(i + 1);
            put(i, kNewGameChapter0 + i, ChapterRow(id));
            WinElem(w, kNewGameLock0 + i, id ? 0 : 1, -1);
            WinElem(w, kNewGameChapter0 + i, -1, id ? 1 : 0);
        } else if (fresh) {
            if (const std::wstring* s = GameString(uint32_t(6 + i))) put(i, kNewGameChapter0 + i, *s);
        }
    }
    if (!which && fresh) WinLocks(w);
    last = which;
}

// Where the game names the chapter and the level of the one being played.
int HardPlaying(int& level) {
    int e = 0;
    const int hard = gameplay::random_chapter::CurrentHard();
    return hard && game::SessionLevel(e, level) && e == gameplay::random_chapter::kEpisode ? hard : 0;
}
void NamesText(void* names, int idx, const std::wstring* s) { Fn<void(__fastcall*)(void*, void*, int, const std::wstring*)>(kRvaElemText)(names, nullptr, idx, s); }
void __fastcall TitleThunk(void* names, void*, int idx, const std::wstring* s) {
    int l = 0;
    if (const int hard = HardPlaying(l)) {
        const std::wstring own = gameplay::random_chapter::HardChapterName(hard);
        NamesText(names, idx, &own);
        return;
    }
    NamesText(names, idx, s);
}
void __fastcall NumberThunk(void* names, void*, int idx, const std::wstring* s) {
    int l = 0;
    if (const int hard = HardPlaying(l); hard && scit::random::IsNewHard(hard)) {
        const std::wstring own = *s + L": " + gameplay::random_chapter::HardStageName(hard, l);
        NamesText(names, idx, &own);
        return;
    }
    NamesText(names, idx, s);
}

// v40: the name over a chapter's first level, when it starts: the game's own words only know "Hard".
const std::wstring* __fastcall StartNameThunk(void* desk, void*, int base, int plus) {
    int l = 0;
    const int hard = base == 5 ? HardPlaying(l) : 0;
    if (hard) {
        static std::wstring own;
        own = gameplay::random_chapter::HardChapterName(hard);
        return &own;
    }
    return Fn<const std::wstring*(__fastcall*)(void*, void*, int, int)>(kRvaGetText)(desk, nullptr, base, plus);
}
bool ShowCaption(const std::wstring& text, float before) {   // the same lettering, for a level's own name
    void* desk = game::Desk();
    void* call_to = game::Rva(kRvaCaption);
    if (!desk || memcmp(call_to, kCaptionSig, sizeof kCaptionSig) != 0) return false;
    const std::wstring* words = &text;
    const float all = 5.6f;   // as the game's own
    __try {
        __asm {
            movss xmm2, all
            movss xmm3, before
            mov ecx, desk
            push words
            call call_to
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
// Each new level says its name: at once, or after the chapter's name at a first level.
void NameLevel() {
    static int wasE = 0, wasL = 0;
    static void* wasP = nullptr;
    static bool due = false;
    static double since = 0;
    int e = 0, l = 0;
    if (!game::InLevel() || !game::SessionLevel(e, l)) { wasE = 0; due = false; return; }
    void* p = game::Level();
    int n = 0;
    const int hard = HardPlaying(n);
    const bool first = l == 1;
    if (e != wasE || l != wasL || p != wasP) {
        wasE = e; wasL = l; wasP = p;
        due = hard && (!first || scit::random::IsNewHard(hard));   // Remix levels have the chapter's name only
        since = Now();
    }
    if (!due || !hard || Now() - since < 0.2) return;
    if (first) {   // the chapter's name is on screen: wait for it
        void* win = nullptr;
        uint32_t flags = 0;
        if (Now() - since < 3.0 || !game::ReadPtr(static_cast<uint8_t*>(game::Desk()) + kDeskCaption, win) || !win ||
            !game::ReadU32(static_cast<uint8_t*>(win) + 4, flags) || !(flags & 1u)) return;
    }
    due = false;
    const std::wstring name = gameplay::random_chapter::HardStageName(hard, l);
    const bool ok = ShowCaption(name, first ? 0.3f : 2.0f);
    std::string plain;
    for (wchar_t c : name) plain += char(c);
    Log(ok ? "Level name shown: %s" : "The caption differs: no level name for %s", plain.c_str());
}

void DressLevels(uint8_t* p, int hard, int episode) {   // v31
    SkipInGrid(p, kPickInfo0, 4);
    for (int i = 0; i < 4; ++i) {
        const std::wstring name = hard && scit::random::IsNewHard(hard) ? gameplay::random_chapter::HardStageName(hard, i + 1) : L"";
        WinText(p, kPickInfo0 + i, LevelInfo(name, Cfg().ranks ? gameplay::modes::BestRank(hard, episode, i + 1, gameplay::modes::RecordMode(Cfg())) : -1));
    }
}

// The chapter window's own commands. With Hard or Remix chosen, a chapter opens the game's level window as episode 6,
// under its own name and with all four levels open; picking one puts that chapter's files in place and goes on as ever.
using PFN_WinCmd = bool(__fastcall*)(void*, void*, int, int, int);
PFN_WinCmd g_realNewGameCmd = nullptr;
int g_pickHard = 0;
bool __fastcall HookNewGameCmd(void* win, void* edx, int a, int cmd, int param) {
    namespace rc = gameplay::random_chapter;
    auto* w = static_cast<uint8_t*>(win);
    if (cmd == 0x0C) {
        g_pickHard = 0;
        if (Cfg().chapter_levels && !rc::RandomEnabled() && param >= 0 && param < 5) {
            const int id = rc::HardId(param + 1);
            if (!id) { PlayMenuSound(4); return true; }
            if (rc::HardStatus(id) != L"Ready") {   // says why, and has it built next
                rc::StartHard(id);
                PlayMenuSound(4);
                return true;
            }
            const bool r = g_realNewGameCmd(win, edx, a, cmd, rc::kEpisode - 1);
            if (uint8_t* p = LevelWindow(w)) {
                g_pickHard = id;
                WinText(p, kPickTitle, rc::HardChapterName(id));
                for (int i = 0; i < 4; ++i) { WinElem(p, kPickLevel0 + i, -1, 1); WinElem(p, kPickLock0 + i, 0, -1); }
                DressLevels(p, id, 0);
            }
            Log("Chapter selection: %s, which level?", rc::IdText(id).c_str());
            return r;
        }
        const bool r = g_realNewGameCmd(win, edx, a, cmd, param);
        if (uint8_t* p = LevelWindow(w)) DressLevels(p, 0, param + 1);
        return r;
    } else if (cmd == kCmdPlayLevel && g_pickHard) {
        const int id = g_pickHard;
        if (!rc::StartHard(id)) { PlayMenuSound(4); return true; }
        Log("Starting %s", (rc::IdText(id) + ", level " + std::to_string(param + 1)).c_str());
    }
    return g_realNewGameCmd(win, edx, a, cmd, param);
}

uint8_t* FixChapterRowArrows() {
    auto* desk = static_cast<uint8_t*>(game::Desk());
    if (!desk) return nullptr;
    static bool logged = false;
    __try {
        auto* head = *reinterpret_cast<uint8_t**>(desk + 0x1C);
        if (!head) return nullptr;
        int guard = 0;
        for (auto* n = *reinterpret_cast<uint8_t**>(head); n && n != head && guard < 64; n = *reinterpret_cast<uint8_t**>(n), ++guard) {
            auto* w = *reinterpret_cast<uint8_t**>(n + 8);
            if (!w || *reinterpret_cast<void**>(w) != game::Rva(kRvaNewGameVtbl)) continue;
            auto* b = static_cast<uint8_t*>(Fn<void*(__fastcall*)(void*, void*, int)>(kRvaElem)(w + 0x50, nullptr, kNewGameOurRow));
            if (!b || *reinterpret_cast<void**>(b) != game::Rva(kRvaButtonVtbl) || *reinterpret_cast<int*>(b + 0x108) != kCmdRandomChapter) return nullptr;
            if (*reinterpret_cast<int*>(b + 0x164) == 0) {
                *reinterpret_cast<int*>(b + 0x164) = 1;
                if (!logged) { logged = true; Log("The chapter select's extra row has the chapters' arrows"); }
            }
            return w;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return nullptr;
}

// v12.1: the Hard list hides the chapter select behind it (the desktop's child list at +0x1C:
// std::list nodes, window at +8; visible = flags +4 bit 0 clear) and shows it again on close.
void HideOtherWindows() {
    g_hidden.clear();
    auto* desk = static_cast<uint8_t*>(game::Desk());
    if (!desk) return;
    auto setVisible = Fn<void(__fastcall*)(void*, void*, int)>(kRvaSetVisible);
    __try {
        auto* head = *reinterpret_cast<uint8_t**>(desk + 0x1C);
        int guard = 0;
        for (auto* n = *reinterpret_cast<uint8_t**>(head); n && n != head && guard < 64; n = *reinterpret_cast<uint8_t**>(n), ++guard) {
            auto* w = *reinterpret_cast<uint8_t**>(n + 8);
            if (!w || w == g_win || (*reinterpret_cast<uint32_t*>(w + 4) & 1)) continue;
            g_hidden.push_back(w);
        }
        for (void* w : g_hidden) setVisible(w, nullptr, 0);
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_hidden.clear(); }
}
void ShowOtherWindows() {
    auto setVisible = Fn<void(__fastcall*)(void*, void*, int)>(kRvaSetVisible);
    for (void* w : g_hidden) { __try { setVisible(w, nullptr, 1); } __except (EXCEPTION_EXECUTE_HANDLER) {} }
    g_hidden.clear();
}

void Close(bool save) {
    if (!g_open) return;
    g_open = false;
    SetWindowVisible(false);
    ShowOtherWindows();
    SetGameMenusEnabled(true);
    PlayMenuSound(0);
    ApplyDisplayNow();
    NormalizeMasters(Cfg());
    if (save) PresetsEnd();
    if (save) core::PluginMain::Instance().SaveConfig();
    g_holdKeys.Begin(Now());   // the closing Esc / B must not reach the game
    g_holdPad.Begin(Now());
    Log("Mod Options closed (%s menu), settings saved", g_fromPause ? "pause" : "main");
}

bool Open(bool fromPause) {
    if (!g_tried) { g_tried = true; if (!Create()) { g_available = false; return false; } }
    if (!g_win) return false;
    if (g_open) return true;
    g_fromPause = fromPause;
    g_hardOnly = false;
    SetGameMenusEnabled(false);
    if (!SetWindowVisible(true)) { SetGameMenusEnabled(true); return false; }
    g_open = true;
    g_openedAt = Now();
    PresetsBegin();
    ShowFirst();
    PlayMenuSound(0);
    Log("Mod Options opened from the %s menu", fromPause ? "pause" : "main");
    return true;
}

bool RowCommand(int cmd) {
    const int r = (cmd - kCmdRow) / 2, dir = (cmd - kCmdRow) % 2 ? 1 : -1;
    if (g_view != View::Page) return true;
    if (size_t(r) < g_shown.size()) {
        Row* row = g_shown[size_t(r)];
        if (row->open) { const auto open = row->open; open(); PlayMenuSound(0); return true; }   // v40
        if (row->action) {
            Close(true);
            row->step(dir);
            return true;
        }
        row->step(dir);
        NormalizeMasters(Cfg());
        if (row->display) { g_displayDirty = true; g_displayChangedAt = Now(); }
        audio::AudioMixer::Instance().Apply(Cfg());
        char label[64], value[64];
        WideCharToMultiByte(CP_UTF8, 0, LabelOf(*row).c_str(), -1, label, sizeof label, nullptr, nullptr);
        WideCharToMultiByte(CP_UTF8, 0, row->value().c_str(), -1, value, sizeof value, nullptr, nullptr);
        Log("%s -> %s", label, value);
    }
    Refresh();
    PlayMenuSound(3);
    return true;
}

// Back / B / Esc, v40: always one step: a page to the list under Advanced, that list and Co-op to the first page.
// The first page, and the Hard chapters opened by the chapter select, close.
void GoBack() {
    if (g_hardOnly || (g_view == View::Page && g_cat == kMainGroup)) { Close(true); return; }
    if (g_view == View::Hub) ShowFirst(L"Advanced");
    else if (g_cat == kCoopGroup) ShowFirst(L"Co-op");
    else ShowHub(g_cat);
    PlayMenuSound(0);
}

bool HubCommand(int i) {
    if (g_view != View::Hub) return true;
    if (g_hardOnly) {   // a Hard chapter picked: the window closes, the chapter starts
        if (size_t(i) >= HardPage().rows.size()) return true;
        Row r = HardPage().rows[size_t(i)];
        if (!r.action) {   // v27: the New / Remix switch stays in the list
            r.step(1);
            Log("Hard %s", Cfg().hard_new ? "levels: New" : "levels: Remix");
            Refresh();
            PlayMenuSound(3);
            return true;
        }
        Close(true);
        r.step(1);
        return true;
    }
    if (i < 0 || i >= kAdvanced) return true;
    OpenGroup(i);
    PlayMenuSound(0);
    return true;
}

bool __fastcall HookDeskCommand(void* desk, void* edx, int a, int cmd, int param) {
    game::SetDesk(desk);
    if (g_open) {
        if (cmd == kCmdBack) { GoBack(); return true; }
        if (cmd >= kCmdRow && cmd < kCmdRow + 2 * kNativeRows) return RowCommand(cmd);
        if (cmd == kCmdPage || cmd == kCmdPage + 1) { ChangePage(cmd == kCmdPage ? -1 : 1, true); return true; }
        if (cmd >= kCmdHub && cmd < kCmdHub + kHubRows) return HubCommand(cmd - kCmdHub);
    }
    if (cmd == kCmdModOptionsMain || cmd == kCmdModOptionsPause) {
        if (g_available) Open(cmd == kCmdModOptionsPause);
        return true;
    }
    if (g_newGame && g_rowsWork && !gameplay::random_chapter::RandomEnabled()) {   // v28: the chapter selection itself
        auto& c = Cfg();
        if (cmd == kCmdRandomChapter) {
            static constexpr int kNext[] = { 1, 3, 0, 2 };   // Original, Towers, Journeys, Remix
            c.chapter_levels = kNext[std::clamp(c.chapter_levels, 0, 3)];
            if (c.chapter_levels) c.hard_new = c.chapter_levels != 2;
            DressChapters(g_newGame);
            PlayMenuSound(3);
            core::PluginMain::Instance().SaveConfig();
            Log("Chapter selection: %s levels", c.chapter_levels == 1 ? "Towers" : c.chapter_levels == 3 ? "Journeys" : c.chapter_levels == 2 ? "Remix" : "original");
            return true;
        }
    }
    if (cmd == kCmdRandomChapter && !gameplay::random_chapter::RandomEnabled()) {
        // v10: the "Hard" row: the Hard chapters page of the mod's window, over the chapter select.
        g_hardDesk = desk;
        g_hardArg = a;
        if (g_available && Open(false)) {
            g_hardOnly = true;
            HideOtherWindows();
            ShowHub(0);
            Log("Hard chapters opened from the chapter select");
        }
        return true;
    }
    if (cmd == kCmdRandomChapter) {
        // v9: the chapter's files in place first, then episode 6 exactly like the game's chapter buttons.
        if (!gameplay::random_chapter::Start()) { PlayMenuSound(4); return true; }
        Log("Starting the Random chapter (episode 6)");
        return g_realCmd(desk, edx, a, 0x0C, gameplay::random_chapter::kEpisode - 1);
    }
    return g_realCmd(desk, edx, a, cmd, param);
}

// v10: a Hard chapter picked (the window has closed): its files in place, then episode 6 exactly like the
// game's chapter buttons.
void StartHardChapter(int c) {
    if (!gameplay::random_chapter::StartHard(c)) { PlayMenuSound(4); return; }
    char what[48];
    std::snprintf(what, sizeof what, "Starting Hard chapter %d (episode 6)", c);
    Log("%s", what);
    void* desk = g_hardDesk ? g_hardDesk : game::Desk();
    if (!g_realCmd || !desk) return;
    __try { g_realCmd(desk, nullptr, g_hardArg, 0x0C, gameplay::random_chapter::kEpisode - 1); }
    __except (EXCEPTION_EXECUTE_HANDLER) { Log("starting the Hard chapter faulted"); }
}

// Keyboard / controller focus. A menu window only lets focus visit the elements named in its name table
// (built by 0x47FF60 from a static array: `push names; push count`), so "ModOptions" is appended to the
// main menu's and the pause menu's arrays before the game builds those windows. Appending keeps every
// index the game uses.
void AddButtonToFocusOrder() {
    struct Site { uint32_t pushNames, pushCount, names; uint8_t count; const char* what; std::vector<const char*> own; };
    static const std::vector<Site> sites = {
        { 0x4255F, 0x42564, 0x38C6D0, 7, "main", { "ModOptions" } },             // window ctor of template 1 (MainMenu)
        { 0x2C6EF, 0x2C6F4, 0x38C5BC, 9, "pause", { "ModOptions" } },            // template 2 (IngameMenu)
        { 0x48D3B, 0x48D40, 0x38C6F8, 13, "chapter", { "RandomChapter", "LevelsInfo" } },      // template 4 (NewGame), v9, v31
        { 0x2ADDA, 0x2ADDF, 0x38C3D4, 11, "level", { "LevelInfo0", "LevelInfo1", "LevelInfo2", "LevelInfo3" } },   // template 20, v31
    };
    static const char* lists[4][16];
    for (size_t i = 0; i < sites.size(); ++i) {
        const Site& s = sites[i];
        uint8_t* pn = game::Rva<uint8_t>(s.pushNames);
        uint8_t* pc = game::Rva<uint8_t>(s.pushCount);
        const char** orig = game::Rva<const char*>(s.names);
        uint32_t imm;
        memcpy(&imm, pn + 1, 4);
        if (pn[0] != 0x68 || imm != uint32_t(reinterpret_cast<uintptr_t>(orig)) || pc[0] != 0x6A || pc[1] != s.count) {
            Log("The %s menu's name list differs: %s is mouse-only there", s.what, s.own[0]);
            continue;
        }
        for (int k = 0; k < s.count; ++k) lists[i][k] = orig[k];
        for (size_t k = 0; k < s.own.size(); ++k) lists[i][s.count + k] = s.own[k];
        const uint32_t mine = uint32_t(reinterpret_cast<uintptr_t>(&lists[i][0]));
        DWORD old;
        if (!VirtualProtect(pn, 8, PAGE_EXECUTE_READWRITE, &old)) continue;
        memcpy(pn + 1, &mine, 4);
        pc[1] = uint8_t(s.count + s.own.size());
        VirtualProtect(pn, 8, old, &old);
        FlushInstructionCache(GetCurrentProcess(), pn, 8);
    }
}

bool BackDown() {
    const bool pad = (g_pad.load() & XINPUT_GAMEPAD_B) != 0;
    const HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    const bool esc = pid == GetCurrentProcessId() && (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
    return pad || esc;
}

// v17: which hints to show: a pad button, or any key / mouse move since.
void TrackInput() {
    static POINT last{};
    POINT p{};
    GetCursorPos(&p);
    const bool mouse = p.x != last.x || p.y != last.y;
    last = p;
    bool key = false;
    for (int vk : { VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN, VK_ESCAPE, VK_SPACE, int('Q'), int('E'), int('W'), int('A'), int('S'), int('D') })
        key |= (GetAsyncKeyState(vk) & 0x8000) != 0;
    if (g_pad.load()) g_usingPad = true;
    else if (mouse || key) g_usingPad = false;
}

void RunRestart() {
    if (g_restartStage == 0) return;
    if (!game::InLevel()) { g_restartStage = 0; return; }
    if (g_restartStage == 1) {
        if (game::WindowVisible(game::kDeskPauseMenu)) GameCommand(kCmdContinue, 0);
        g_restartStage = 2;
        g_restartAt = Now();
        return;
    }
    if (g_restartStage == 2) {
        if (game::Paused() && Now() - g_restartAt < 1.5) return;   // give the pause menu time to go
        g_restartStage = 3;
    }
    g_restartStage = 0;
    int e = 0, l = 0;
    if (game::Paused() || !game::SessionLevel(e, l)) { Log("Restart skipped (paused or no level)"); return; }
    char buf[64];
    snprintf(buf, sizeof buf, "%d-%d", e, l);
    Log("Restarting level %s", buf);
    gameplay::GameplayQol::Instance().OnLevelRestart();
    GameCommand(kCmdPlayLevel, (e << 8) | l);
}

// ---- v16 menu tour: every screen of the window photographed once (menu_tour = true) ----
struct TourStep { int cat = -1, page = -1, row = 0; std::wstring name; };
std::vector<TourStep> g_tour;
int g_tourAt = -1, g_tourWait = 0;
double g_tourMenuSince = 0;
bool g_tourShots = false;   // F9 takes a shot any time once the tour key was on in this run

std::wstring ShotName(int n, const std::wstring& what) {
    std::wstring s;
    for (wchar_t c : what) s += (iswalnum(c) ? c : L'-');
    wchar_t b[16];
    swprintf_s(b, L"%02d-", n);
    return b + s;
}

void BuildTour() {
    g_tour.clear();
    int n = 0;
    for (size_t k = 0; k < size_t(kAdvanced); ++k)
        g_tour.push_back({ int(k), -1, 0, ShotName(n++, std::wstring(L"hub-") + Categories()[k].name) });
    for (size_t k = 0; k < Categories().size(); ++k)
        for (int pi : Categories()[k].pages) {
            int shown = 0;
            for (Row& r : Pages()[size_t(pi)].rows) shown += (!r.visible || r.visible()) ? 1 : 0;
            shown = std::min(shown, kNativeRows);
            for (int r = 0; r < shown; ++r)
                g_tour.push_back({ int(k), pi, r, ShotName(n++, std::wstring(Pages()[size_t(pi)].name) + L"-row" + std::to_wstring(r + 1)) });
        }
}

// ---- v17 controller self-test: after the photographs, the pad's buttons are pressed through the mod's own
// XInput hook (no system input), and the log says where the focus went.
struct PadStep { WORD button; const char* what; std::function<void()> before; std::function<bool()> ok; std::wstring shot; };
std::vector<PadStep> g_pads;
int g_padAt = -1, g_padStage = 0, g_padBad = 0;
double g_padSince = 0;
std::atomic<int> g_testPad{ -1 };   // -1 = not running, else the buttons held

void BuildPadTest() {
    g_pads.clear();
    g_padBad = 0;
    auto add = [](WORD b, const char* what, std::function<bool()> ok, std::wstring shot = L"", std::function<void()> before = {}) {
        g_pads.push_back({ b, what, std::move(before), std::move(ok), std::move(shot) });
    };
    auto at = [](int elem) { return [elem] { return FocusedElem() == elem; }; };
    const int hub = kAdvanced;
    add(XINPUT_GAMEPAD_DPAD_DOWN, "first page: down", at(kValue0 + 1), L"", [] { ShowFirst(); });
    add(XINPUT_GAMEPAD_A, "first page: A on Advanced opens the list", [] { return g_view == View::Hub; }, L"", [] { ShowFirst(L"Advanced"); });
    add(XINPUT_GAMEPAD_DPAD_DOWN, "list: down", at(kHub0 + 1), L"", [] { ShowHub(0); });
    for (int i = 2; i < hub; ++i) add(XINPUT_GAMEPAD_DPAD_DOWN, "list: down", at(kHub0 + i));
    add(XINPUT_GAMEPAD_DPAD_DOWN, "list: down to OK", at(kBack), L"pad-ok");
    add(XINPUT_GAMEPAD_DPAD_UP, "list: up from OK", at(kHub0 + hub - 1));
    add(XINPUT_GAMEPAD_A, "list: A opens a page", [] { return g_view == View::Page && g_cat == 1 && FocusedElem() == kValue0; },
        L"pad-page", [] { FocusElem(kHub0 + 1); });
    add(XINPUT_GAMEPAD_DPAD_DOWN, "page: down", at(kValue0 + 1));
    static int fight = 0;   // the creatures' Behaviour page: row 2 is Fighting
    add(XINPUT_GAMEPAD_DPAD_RIGHT, "page: right changes the value", [] { return Cfg().creature_fight != fight; }, L"",
        [] { fight = Cfg().creature_fight; });
    add(XINPUT_GAMEPAD_DPAD_LEFT, "page: left changes it back", [] { return Cfg().creature_fight == fight; });
    add(XINPUT_GAMEPAD_RIGHT_SHOULDER, "page: RB, its second page", [] { return g_view == View::Page && g_cat == 1 && g_page == Categories()[1].pages[1]; });
    add(XINPUT_GAMEPAD_RIGHT_SHOULDER, "page: RB, round to its first page", [] { return g_view == View::Page && g_cat == 1 && g_page == Categories()[1].pages[0]; });
    add(XINPUT_GAMEPAD_DPAD_UP, "page: up to the page arrows", at(kPages), L"pad-arrows");
    static int turned = 0;
    add(XINPUT_GAMEPAD_DPAD_RIGHT, "arrows: right turns the page", [] { return g_page != turned && FocusedElem() == kPages; }, L"", [] { turned = g_page; });
    add(XINPUT_GAMEPAD_DPAD_LEFT, "arrows: left turns it back", [] { return g_page == turned && FocusedElem() == kPages; });
    add(XINPUT_GAMEPAD_DPAD_DOWN, "arrows: down to the first row", at(kValue0));
    add(XINPUT_GAMEPAD_B, "page: B, back to the list", [] { return g_view == View::Hub && g_open; });
    add(XINPUT_GAMEPAD_B, "list: B, back to the first page on Advanced", [] { return g_open && g_view == View::Page && g_cat == kMainGroup && FocusedElem() > kValue0; });
    add(XINPUT_GAMEPAD_A, "first page: A on OK closes", [] { return !g_open; }, L"", [] { FocusElem(kBack); });
}

// True while it runs. One step: set up, hold the button 0.12 s, let go, look 0.35 s later.
bool RunPadTest() {
    if (g_padAt < 0) return false;
    if (tour::Pending()) return true;
    if (size_t(g_padAt) >= g_pads.size()) {
        Log("Controller check done: %s of %s steps right", std::to_string(int(g_pads.size()) - g_padBad).c_str(), std::to_string(g_pads.size()).c_str());
        g_padAt = -1;
        g_testPad = -1;
        return false;
    }
    const PadStep& s = g_pads[size_t(g_padAt)];
    const double t = Now() - g_padSince;
    if (g_padStage == 0) {
        if (s.before) s.before();
        g_padStage = 1;
        g_padSince = Now();
    } else if (g_padStage == 1 && t > 0.15) {
        g_testPad = s.button;
        g_padStage = 2;
        g_padSince = Now();
    } else if (g_padStage == 2 && t > 0.12) {
        g_testPad = 0;
        g_padStage = 3;
        g_padSince = Now();
    } else if (g_padStage == 3 && t > 0.35) {
        const bool ok = s.ok();
        if (!ok) ++g_padBad;
        Log(ok ? "pad check ok: %s (element %s)" : "pad check WRONG: %s (element %s)", s.what, std::to_string(FocusedElem()).c_str());
        if (!s.shot.empty()) tour::Request(s.shot);
        g_padStage = 0;
        ++g_padAt;
    }
    return true;
}

void RunTour() {
    if (RunPadTest()) return;
    static bool wasF9 = false;
    const bool f9 = (GetAsyncKeyState(VK_F9) & 0x8000) != 0;
    if (g_tourShots && f9 && !wasF9 && !tour::Pending()) {
        static int manual = 0;
        tour::Request(ShotName(90 + manual++, L"manual"));
    }
    wasF9 = f9;
    if (!Cfg().menu_tour) return;
    g_tourShots = true;
    if (g_tourAt < 0) {   // wait on the main menu for a few quiet seconds, then start
        if (g_open || !game::WindowVisible(game::kDeskMainMenu) || game::InLevel()) { g_tourMenuSince = 0; return; }
        if (g_tourMenuSince == 0) g_tourMenuSince = Now();
        if (Now() - g_tourMenuSince < 3.0 || !Open(false)) return;
        BuildTour();
        g_tourAt = 0;
        g_tourWait = -1;
        Log("Menu tour: %s screens to photograph", std::to_string(g_tour.size()).c_str());
        return;
    }
    if (!g_open) { g_tourAt = -1; Cfg().menu_tour = false; return; }   // closed by hand: stop
    if (tour::Pending()) return;
    if (g_tourWait < 0) {   // show the step
        if (size_t(g_tourAt) >= g_tour.size()) {
            Cfg().menu_tour = false;
            g_tourAt = -1;
            Log("Menu tour done: the shots are in scit-shots. Now the controller");
            BuildPadTest();
            g_testPad = 0;
            g_padAt = g_padStage = 0;
            g_padSince = Now();
            return;
        }
        const TourStep& s = g_tour[size_t(g_tourAt)];
        if (s.page < 0) {
            ShowHub(s.cat);
        } else {
            g_cat = s.cat;
            ShowPage(s.page);
            FocusElem(kValue0 + s.row);
        }
        g_helpFor = -2;
        g_tourWait = 8;   // frames for the texts and help to settle
        return;
    }
    if (g_tourWait > 0) { --g_tourWait; return; }
    tour::Request(g_tour[size_t(g_tourAt)].name);
    ++g_tourAt;
    g_tourWait = -1;
}

} // namespace

void Install(bool native_window) {
    if (!game::Ready()) return;
    void** slot = game::Rva<void*>(game::kRvaDeskCmdSlot);
    if (*slot != game::Rva(game::kRvaDeskCmd) || memcmp(game::Rva<uint8_t>(game::kRvaDeskCmd), kDeskCmdSig, sizeof kDeskCmdSig) ||
        memcmp(game::Rva<uint8_t>(kRvaSetEnabled), kPrologue, sizeof kPrologue)) {
        Log("Desktop command handler differs: Mod Options disabled");
        return;
    }
    g_realCmd = reinterpret_cast<PFN_DeskCmd>(*slot);
    game::PatchPointer(slot, reinterpret_cast<void*>(&HookDeskCommand));
    if (!game::WatchDesk()) Log("The desktop's update differs: the title screen's version shows after the first click");
    g_nativeWindow = native_window;
    g_available = native_window;
    if (native_window) AddButtonToFocusOrder();
    if (native_window) {
        void** cmdSlot = game::Rva<void*>(kRvaNewGameVtbl + 4);
        if (*cmdSlot == game::Rva(kRvaNewGameCmd)) {
            g_realNewGameCmd = reinterpret_cast<PFN_WinCmd>(*cmdSlot);
            game::PatchPointer(cmdSlot, reinterpret_cast<void*>(&HookNewGameCmd));
        } else Log("The chapter window's commands differ: it starts the original levels only");
    }
    if (!game::PatchCall(kRvaNumberCall, kRvaElemText, reinterpret_cast<void*>(&NumberThunk))) Log("The level number's call differs");
    for (uint32_t call : kRvaStartCalls)
        if (!game::PatchCall(call, kRvaGetText, reinterpret_cast<void*>(&StartNameThunk))) Log("A level start's name call differs: it says Hard there");
    for (uint32_t call : kRvaTitleCalls)
        if (!game::PatchCall(call, kRvaElemText, reinterpret_cast<void*>(&TitleThunk))) Log("A stage title call differs: Hard stages keep the chapter's name there");
    Log("Menu command hook installed%s", native_window ? ", Mod Options button active" : " (no native window)");
}

bool Available() { return g_available; }
bool IsOpen() { return g_open; }
void FeedPad(WORD raw_buttons) {
    g_pad = raw_buttons;
    g_holdPad.Read((raw_buttons & (XINPUT_GAMEPAD_B | XINPUT_GAMEPAD_START)) != 0, Now());
}
void FeedKeys(const uint8_t* raw) { g_holdKeys.Read(((raw[0x01] | raw[0xC5]) & 0x80) != 0, Now()); }   // Esc, Pause
bool TestPad(WORD& buttons) {
    const int b = g_testPad.load();
    if (b < 0) return false;
    buttons = WORD(b);
    return true;
}
bool SwallowKeys() { return g_open || g_holdKeys.On(); }
bool SwallowPad() { return g_open || g_holdPad.On(); }

bool ContinueGame() {
    if (!game::WindowVisible(game::kDeskPauseMenu)) return false;
    return GameCommand(kCmdContinue, 0);
}

bool RequestRestartLevel() {
    if (!game::InLevel()) return false;
    g_restartStage = 1;
    return true;
}

bool StartLevel(int episode, int level) {
    if (!g_realCmd || !game::Desk() || episode < 1 || episode > 255 || level < 1 || level > 255) return false;
    __try { g_realCmd(game::Desk(), nullptr, 0, 0x0E, (episode << 8) | level); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

void OnFrame() {
    // v11: a live page (Co-op) shows changes as they happen.
    static double lastLive = 0;
    if (g_open && (g_hardOnly || (g_view == View::Page && Pages()[size_t(g_page)].live)) && Now() - lastLive > 0.5) { lastLive = Now(); Refresh(); }
    if (g_open) {
        TrackInput();
        if (g_usingPad != g_notePad) SetNote();
        UpdateHelp();
    } else if (g_available && !game::InLevel()) {
        DressChapters(FixChapterRowArrows());
    } else {
        g_newGame = nullptr;
    }
    NameLevel();   // v40
    static bool wasBack = false;
    const bool back = BackDown();
    if (g_open && Now() - g_openedAt > 0.15 && back && !wasBack) GoBack();
    g_holdKeys.Frame(back, Now());
    g_holdPad.Frame(back, Now());
    wasBack = back;
    // Leaving the level / main menu behind the window's back (e.g. the game's own focus-loss pause):
    // nothing to do, the window stays modal until Back.
    if (g_displayDirty && Now() - g_displayChangedAt > 0.7) ApplyDisplayNow();
    RunRestart();

    // Page switching: LB / RB on the pad, Q / E or Page Up / Page Down on the keyboard.
    static bool wasPrev = false, wasNext = false;
    const WORD pad = g_pad.load();
    const HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    const bool focused = pid == GetCurrentProcessId();
    auto key = [&](int vk) { return focused && (GetAsyncKeyState(vk) & 0x8000) != 0; };
    const bool prev = (pad & XINPUT_GAMEPAD_LEFT_SHOULDER) || key('Q') || key(VK_PRIOR);
    const bool next = (pad & XINPUT_GAMEPAD_RIGHT_SHOULDER) || key('E') || key(VK_NEXT);
    if (g_open && Now() - g_openedAt > 0.15) {
        if (prev && !wasPrev) ChangePage(-1);
        else if (next && !wasNext) ChangePage(1);
    }
    wasPrev = prev;
    wasNext = next;
    RunTour();
}

std::vector<MenuText> AllTexts() {
    std::vector<MenuText> out;
    const core::ModConfig saved = Cfg();
    out.push_back({ MenuText::Title, L"Mod Options" });
    out.push_back({ MenuText::Title, L"Hard chapters" });
    out.push_back({ MenuText::Title, L"Advanced" });
    for (int i = 0; i < 4; ++i) { out.push_back({ MenuText::List, LevelsRow(i) }); out.push_back({ MenuText::Line, LevelsInfo(i) }); }
    out.push_back({ MenuText::List, ChapterRow(0) });
    for (int id : { 1, 2, 3, 4, 5, 11, 12, 13, 14, 15, 21, 22, 23, 24, 25 }) {
        if (!scit::random::HardExists(id)) continue;
        out.push_back({ MenuText::List, gameplay::random_chapter::HardChapterName(id) + L" (failed)" });
        for (int l = 1; l <= 4; ++l) {
            out.push_back({ MenuText::Title, gameplay::random_chapter::HardStageName(id, l) });
            out.push_back({ MenuText::Small, LevelInfo(gameplay::random_chapter::HardStageName(id, l), 0) });
        }
        out.push_back({ MenuText::Title, gameplay::random_chapter::HardChapterName(id) });
    }
    for (const Category& c : Categories()) {
        out.push_back({ MenuText::List, c.name });
        out.push_back({ MenuText::Help, c.blurb });
        for (int i = 0; i < core::presets::Count(); ++i) {   // v21: the line with how it is set
            core::presets::Apply(Cfg(), i);
            for (int m = 0; m < gameplay::modes::kModeCount; ++m) { Cfg().game_mode = m; out.push_back({ MenuText::Help, HubHelp(c) }); out.push_back({ MenuText::Help, PresetHelp(Cfg()) }); }
            Cfg().santa_anims = 2 - Cfg().santa_anims;
            Cfg().creature_speed = 1.75f;
            Cfg().creature_fight = 2;
            Cfg().creature_where = 1;
            Cfg().creature_tough = 2;
            Cfg().creature_knock = 2;
            Cfg().santa_dash = 1;
            Cfg().santa_ledge = 1;
            Cfg().santa_sack = 2;
            Cfg().exp_wall_jump = Cfg().pit_rescue = Cfg().checkpoint_travel = true;
            out.push_back({ MenuText::Help, HubHelp(c) });
            for (int m = 0; m < gameplay::modes::kModeCount; ++m) { Cfg().game_mode = m; out.push_back({ MenuText::Help, PresetHelp(Cfg()) }); }
            out.push_back({ MenuText::Value, PresetNow(Cfg()) });
        }
        Cfg() = saved;
        for (int pi : c.pages)
            out.push_back({ MenuText::Title, PageTitle(c, Pages()[size_t(pi)], 2, int(c.pages.size())) });
    }
    for (bool pad : { false, true })
        for (Hint h : { Hint::Chapters, Hint::List, Hint::First, Hint::Page, Hint::Pages }) out.push_back({ MenuText::Note, HintText(pad, h) });
    out.push_back({ MenuText::Value, L"Paused in co-op" });   // v38
    out.push_back({ MenuText::Help, L"Playing together, creatures keep to their original paths." });
    out.push_back({ MenuText::Help, L"Paused while you play together: it is Present Hunt for both of you." });
    for (Page& p : Pages()) {
        if (p.live && !p.hardList && wcscmp(p.name, L"Co-op style") != 0) continue;   // Co-op: names and status come from Steam
        for (Row& r : p.rows) {
            if (p.hardList) {
                for (bool fresh : { true, false }) {
                    Cfg().hard_new = fresh;
                    out.push_back({ MenuText::List, LabelOf(r) });
                    out.push_back({ MenuText::Help, r.help() });
                    out.push_back({ MenuText::Help, HardHelp(r) });
                }
                Cfg() = saved;
                continue;
            }
            out.push_back({ MenuText::Label, LabelOf(r) });
            for (int mode : { 0, 1, 4, 5 }) {   // the mode changes some rows
            Cfg().game_mode = mode;
            for (int i = 0; i < 24; ++i) {
                out.push_back({ MenuText::Value, r.value() });
                if (r.help) out.push_back({ MenuText::Help, r.help() });
                if (r.action || r.open) break;
                r.step(i < 12 ? 1 : -1);
            }
            }
            Cfg() = saved;
        }
    }
    return out;
}

std::vector<MenuPlace> Outline() {
    std::vector<MenuPlace> out;
    for (const Category& k : Categories())
        for (int pi : k.pages) {
            MenuPlace m{ k.name, Pages()[size_t(pi)].name, {}, 0 };
            for (const Row& r : Pages()[size_t(pi)].rows) { m.rows.push_back(r.label); m.shown += !r.visible || r.visible() ? 1 : 0; }
            out.push_back(std::move(m));
        }
    return out;
}

void UiSound(int id) { if (game::Desk()) PlayMenuSound(id); }

} // namespace scit::menu
