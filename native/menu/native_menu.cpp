// The mod's settings as a real game window.
//
// menu_files.cpp appends a "ModOptions" template (index 21) to the game's interface.cui with the layout
// of the game's own Options screen: a title, 9 rows of label (StaticTextMedium) + left/right value button
// (ButtonBig), a note line and a Back button. This file builds a window from that template exactly the
// way the game's desktop init builds its own (0x42C590 / COptionsWindow ctor 0x4491E0), adds it to the
// desktop, and fills the texts at runtime with CWindowElement::SetText.
//
// Every menu command goes through XMas::CDesktop::OnCommand (0x42DB40, vtable slot rva 0x290374,
// thiscall(u8, int cmd, int param) ret 0Ch), which only knows 0..0x12. The hook takes our ids: 0x40 / 0x41
// open the window, 0x50.. are its rows, 0x12 (Back) closes it. While it is open the game's own menu
// windows are disabled exactly the way the game does it for its Options screen.
//
// Row 0 picks the page; rows 1..8 are settings. Values apply live (the mod reads its config every frame;
// screen mode / vsync changes go through the game's own lost-device recovery) and are saved on close.
#include "menu/native_menu.hpp"
#include "menu/menu_files.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "display/display_manager.hpp"
#include "game/game_api.hpp"
#include "gameplay/gameplay_qol.hpp"
#include "audio/audio_config.hpp"

#include <Xinput.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include "gameplay/modes.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/random_chapter.hpp"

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
constexpr uint32_t kRvaOptionsSize  = 0x28E37C;  // short w, h of the Options window (1024 x 700)
constexpr uint8_t  kDeskCmdSig[10]  = { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x0C, 0x53, 0x8B, 0xD9, 0x56 };
constexpr uint8_t  kPrologue[3]     = { 0x55, 0x8B, 0xEC };

constexpr int kCmdContinue = 6;     // pause menu "Continue"
constexpr int kCmdPlayLevel = 0xE;  // level select: param = episode << 8 | level

// Element indexes = positions in our name table (unique names, so the game's lookup is exact).
constexpr int kTitle = 0, kLabel0 = 1, kValue0 = 1 + kNativeRows, kNote = 1 + 2 * kNativeRows, kBack = kNote + 1, kElems = kBack + 1;
const char* kNames[kElems] = { "Title",
    "Label0", "Label1", "Label2", "Label3", "Label4", "Label5", "Label6", "Label7", "Label8",
    "Value0", "Value1", "Value2", "Value3", "Value4", "Value5", "Value6", "Value7", "Value8",
    "Note", "Back" };

static_assert(sizeof(std::wstring) == 24, "SetText expects the MSVC x86 std::wstring layout");

using PFN_DeskCmd = bool(__fastcall*)(void* desk, void* edx, int a, int cmd, int param);
PFN_DeskCmd g_realCmd = nullptr;

bool     g_available = false, g_nativeWindow = false, g_tried = false, g_open = false, g_fromPause = false;
uint8_t* g_win = nullptr;
int      g_page = 0;
bool     g_hardOnly = false;          // v10: opened from the chapter select's "Hard" row: the Hard page only
void*    g_hardDesk = nullptr;        // the chapter select's desk and argument, for starting episode 6
int      g_hardArg = 0;
void StartHardChapter(int c);
double   g_openedAt = 0;
std::atomic<WORD> g_pad{ 0 };
std::atomic<bool> g_hold{ false };          // the key that closed the window is still down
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

// ---- presets (Quick setup) --------------------------------------------------------------------------
// Presets are resets: every gameplay and camera setting is set, so Classic is exactly the original game.
// HUD items, the restart key, display, controls and audio are left alone.
void ApplyPreset(core::ModConfig& c, int i) { core::presets::Apply(c, i); }
int DetectPreset(const core::ModConfig& c) { return core::presets::Detect(c); }

// The feature groups' master switches follow their settings, so the menu has no "enable" rows.
void NormalizeMasters(core::ModConfig& c) {
    c.gameplay_enabled = c.jump_buffering || c.coyote_time_override || std::fabs(c.air_control_scale - 1.f) > 0.01f ||
                         std::fabs(c.santa_speed - 1.f) > 0.01f || c.present_tracker || c.quick_restart_enabled ||
                         c.dash_enabled || c.stomp_kills || c.gift_finder || c.checkpoint_travel || c.free_move ||
                         c.practice_mode || c.infinite_lives || c.AnyExperimental();
    c.camera_enabled = std::fabs(c.fov_degrees - 100.f) > 0.1f || std::fabs(c.camera_distance - 1.f) > 0.01f ||
                       std::fabs(c.camera_height - 1.f) > 0.01f || c.camera_smoothing > 0.01f;
    c.controls_enabled = std::fabs(c.left_stick_deadzone - 0.15f) > 0.001f || std::fabs(c.right_stick_deadzone - 0.15f) > 0.001f ||
                         std::fabs(c.right_stick_sensitivity - 1.f) > 0.01f || c.invert_camera_x || c.invert_camera_y ||
                         std::fabs(c.mouse_sensitivity - 1.f) > 0.01f || std::fabs(c.rumble_scale - 1.f) > 0.01f ||
                         !c.key_remaps.empty() || !c.gamepad_button_remaps.empty();
}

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
    return { L"Santa speed",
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
Row MovementRow(core::ModConfig& c) {
    return Choice(L"Movement", { L"Classic", L"3D analog" }, [&c] { return c.free_move ? 1 : 0; },
                  [&c](int i) { c.free_move = i == 1; });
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

std::vector<Page> BuildPages() {
    core::ModConfig& c = Cfg();
    std::vector<Page> p;

    // -- Quick setup --
    {
        Page pg{ L"Quick setup", {} };
        std::vector<std::wstring> names;
        for (int i = 0; i < core::presets::Count(); ++i) names.push_back(core::presets::Name(i));
        pg.rows.push_back(Choice(L"Preset", names, [&c] { return DetectPreset(c); }, [&c](int i) { ApplyPreset(c, i); }));
        pg.rows.push_back(Row{ L"Style", [&c] { return std::wstring(core::presets::Blurb(DetectPreset(c))); }, [](int) {} });
        std::vector<std::wstring> modes;
        for (int i = 0; i < gameplay::modes::kModeCount; ++i) modes.push_back(gameplay::modes::Name(i));
        pg.rows.push_back(Choice(L"Game mode", modes, [&c] { return c.game_mode; }, [&c](int i) { gameplay::modes::Select(c, i); }));
        pg.rows.push_back(Row{ L"Goal", [&c] { return std::wstring(gameplay::modes::Goal(c.game_mode)); }, [](int) {} });
        {   // v10: the level's best Time Attack run as a ghost marker
            Row ghostRow = Toggle(L"Race your best run", c.ta_ghost);
            ghostRow.visible = [&c] { return c.game_mode == 3; };
            pg.rows.push_back(ghostRow);
        }
        pg.rows.push_back(MovementRow(c));
        pg.rows.push_back(SpeedRow(c));
        pg.rows.push_back(Toggle(L"Dash (RB/Shift)", c.dash_enabled));
        pg.rows.push_back(Toggle(L"Bounce kills", c.stomp_kills));
        pg.rows.push_back(FinderRow(c));
        pg.rows.push_back(Toggle(L"Checkpoint travel", c.checkpoint_travel));
        Row restart{ L"Restart level", [] { return std::wstring(L"Restart now"); }, [](int) { RequestRestartLevel(); }, [] { return CanRestartHere(); } };
        restart.action = true;
        pg.rows.push_back(restart);
        p.push_back(std::move(pg));
    }

    // -- Hard chapters (v10): only from the chapter select's "Hard" row --
    {
        Page pg{ L"Hard chapters", {}, true };
        static const wchar_t* kHardNames[] = { L"", L"Chapter 1", L"Chapter 2", L"Chapter 3", L"Chapter 4", L"Chapter 5" };
        for (int ch = 1; ch <= 5; ++ch) {
            Row r{ kHardNames[ch], [ch] { return gameplay::random_chapter::HardStatus(ch); }, [ch](int) { StartHardChapter(ch); } };
            r.action = true;
            pg.rows.push_back(r);
        }
        pg.rows.push_back(Row{ L"Hard levels", [] { return std::wstring(L"Longer, wider gaps, fewer checkpoints"); }, [](int) {} });
        p.push_back(std::move(pg));
    }

    // -- Co-op (v11): the Steam friends playing the game right now --
    {
        Page pg{ L"Co-op", {}, false, true };
        pg.rows.push_back(Row{ L"Together", [] { return gameplay::coop::StatusText(); }, [](int) {} });
        for (int i = 0; i < 5; ++i) {   // the window has 8 rows under the page row
            Row r{ L"", [i] { return gameplay::coop::FriendAction(i); }, [i](int) { gameplay::coop::PickFriend(i); },
                   [i] { return i < gameplay::coop::FriendCount(); } };
            r.dynLabel = [i] { return gameplay::coop::FriendName(i); };
            pg.rows.push_back(r);
        }
        pg.rows.push_back(Row{ L"Friends in game", [] { return std::wstring(L"None right now"); }, [](int) {},
                               [] { return !gameplay::coop::Active() && gameplay::coop::FriendCount() == 0 && gameplay::coop::Available(); } });
        Row go{ L"Go to your partner", [] { return std::wstring(L"Travel now"); }, [](int) { gameplay::coop::GoToPartner(); },
                [] { return gameplay::coop::CanGoToPartner(); } };
        go.action = true;
        pg.rows.push_back(go);
        pg.rows.push_back(Row{ L"Stop playing together", [] { return std::wstring(L"Leave"); }, [](int) { gameplay::coop::Leave(); },
                               [] { return gameplay::coop::CanLeave(); } });
        p.push_back(std::move(pg));
    }

    // -- Random chapter (v9; off in v10) --
    if (gameplay::random_chapter::RandomEnabled()) {
        Page pg{ L"Random chapter", {} };
        pg.rows.push_back(Choice(L"Random plays", { L"A new chapter", L"The last one again" }, [&c] { return c.random_replay ? 1 : 0; },
                                 [&c](int i) { c.random_replay = i == 1; }));
        pg.rows.push_back(Row{ L"This chapter", [] { return gameplay::random_chapter::CurrentText(); }, [](int) {} });
        pg.rows.push_back(Row{ L"Next chapter", [] { return gameplay::random_chapter::Status(); }, [](int) {} });
        Row skip{ L"Skip this level", [] { return std::wstring(L"Go to the exit"); }, [](int) { gameplay::random_chapter::RequestSkip(); },
                  [] { return g_fromPause && gameplay::random_chapter::CanSkip(); } };
        skip.action = true;
        pg.rows.push_back(skip);
        p.push_back(std::move(pg));
    }

    // -- Gameplay --
    {
        Page pg{ L"Gameplay", {} };
        pg.rows.push_back(SpeedRow(c));
        static const std::vector<int> buf = { 0, 80, 120, 160, 200 };
        pg.rows.push_back(Choice(L"Jump buffer", { L"Off", L"80 ms", L"120 ms", L"160 ms", L"200 ms" },
                                 [&c] { return c.jump_buffering ? IndexOf(buf, c.jump_buffer_ms) : 0; },
                                 [&c](int i) { c.jump_buffering = i > 0; if (i > 0) c.jump_buffer_ms = buf[size_t(i)]; }));
        static const std::vector<int> coyote = { 0, 150, 200, 250, 300 };
        pg.rows.push_back(Choice(L"Ledge jump time", { L"Original", L"150 ms", L"200 ms", L"250 ms", L"300 ms" },
                                 [&c] { return c.coyote_time_override ? IndexOf(coyote, c.coyote_time_ms) : 0; },
                                 [&c](int i) { c.coyote_time_override = i > 0; if (i > 0) c.coyote_time_ms = coyote[size_t(i)]; }));
        pg.rows.push_back(Scale(L"Air control", c.air_control_scale, 0.5f, 2.f, 0.25f));
        pg.rows.push_back(Toggle(L"Infinite lives", c.infinite_lives));
        static const std::vector<std::string> keys = { "", "F5", "F6", "F7", "F8", "BACKSPACE" };
        pg.rows.push_back(Choice(L"Restart key", { L"Off", L"F5", L"F6", L"F7", L"F8", L"Backspace" },
                                 [&c] { return c.quick_restart_enabled ? IndexOf(keys, c.quick_restart_key) : 0; },
                                 [&c](int i) { c.quick_restart_enabled = i > 0; if (i > 0) c.quick_restart_key = keys[size_t(i)]; }));
        Row restart{ L"Restart level", [] { return std::wstring(L"Restart now"); }, [](int) { RequestRestartLevel(); }, [] { return CanRestartHere(); } };
        restart.action = true;
        pg.rows.push_back(restart);
        p.push_back(std::move(pg));
    }

    // -- Moves --
    {
        Page pg{ L"Moves", {} };
        pg.rows.push_back(MovementRow(c));
        pg.rows.push_back(Toggle(L"Dash (RB/Shift)", c.dash_enabled));
        pg.rows.push_back(Toggle(L"Bounce kills", c.stomp_kills));
        pg.rows.push_back(FinderRow(c));
        pg.rows.push_back(Toggle(L"Checkpoint travel", c.checkpoint_travel));
        p.push_back(std::move(pg));
    }

    // -- Experimental --
    {
        Page pg{ L"Experimental", {} };
        pg.rows.push_back(Toggle(L"Experimental moves", c.experimental));
        auto on = [&c] { return c.experimental; };
        auto add = [&](Row r, std::function<bool()> visible) { r.visible = std::move(visible); pg.rows.push_back(std::move(r)); };
        add(Choice(L"Bunny hop", { L"Off", L"Keep speed", L"Build speed" }, [&c] { return c.exp_bunny_hop; },
                   [&c](int i) { c.exp_bunny_hop = i; }), on);
        add(Toggle(L"Wall jump + slide", c.exp_wall_jump), on);
        add(Toggle(L"Ground pound (B/Ctrl)", c.exp_ground_pound), on);
        add(Toggle(L"Super bounce", c.exp_super_bounce), [&c] { return c.experimental && c.stomp_kills; });
        add(Toggle(L"Glide (hold jump)", c.exp_glide), on);
        add(Choice(L"Low gravity", { L"Off", L"Moon", L"Floaty" }, [&c] { return c.exp_low_gravity; },
                   [&c](int i) { c.exp_low_gravity = i; }), on);
        add(Toggle(L"Ledge grab + climb", c.exp_ledge_grab), on);
        add(Toggle(L"Belly slide (B/Ctrl)", c.exp_slide), on);
        add(Toggle(L"Wall run", c.exp_wall_run), on);
        add(Toggle(L"Sack attack (X/F)", c.exp_sack_attack), on);
        add(Toggle(L"Move animations", c.move_anims), on);
        p.push_back(std::move(pg));
    }

    // -- Camera --
    {
        Page pg{ L"Camera", {} };
        pg.rows.push_back(FovRow(c));
        pg.rows.push_back(Scale(L"Distance", c.camera_distance, 0.6f, 1.6f, 0.1f));
        pg.rows.push_back(Scale(L"Height", c.camera_height, 0.5f, 2.f, 0.1f));
        static const std::vector<float> smooth = { 0.f, 0.33f, 0.66f, 1.f };
        pg.rows.push_back(Choice(L"Smooth follow", { L"Off", L"Light", L"Medium", L"Strong" },
                                 [&c] {
                                     for (size_t i = 0; i < smooth.size(); ++i) if (std::fabs(c.camera_smoothing - smooth[i]) < 0.02f) return int(i);
                                     return -1;
                                 },
                                 [&c](int i) { c.camera_smoothing = smooth[size_t(i)]; }));
        p.push_back(std::move(pg));
    }

    // -- Display --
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
        pg.rows.push_back(mode);

        static const std::vector<std::pair<int, int>> sizes = { { 0, 0 }, { 1280, 720 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 } };
        Row size = Choice(L"Window size", { L"Original", L"1280 x 720", L"1600 x 900", L"1920 x 1080", L"2560 x 1440" },
                          [&c] { return IndexOf(sizes, std::make_pair(c.width, c.height)); },
                          [&c](int i) { c.width = sizes[size_t(i)].first; c.height = sizes[size_t(i)].second; });
        size.display = true;
        size.visible = [&c] { return c.window_mode == core::WindowMode::Windowed; };
        pg.rows.push_back(size);

        Row mon{ L"Monitor",
                 [&c] { return Fmt(L"Monitor %.0f", double(c.monitor_index + 1)); },
                 [&c](int dir) {
                     const int n = std::max<int>(1, int(display::DisplayManager::Instance().GetMonitors().size()));
                     c.monitor_index = Wrap(c.monitor_index + dir, n);
                 },
                 [&c] { return c.window_mode != core::WindowMode::Vanilla && display::DisplayManager::Instance().GetMonitors().size() > 1; } };
        mon.display = true;
        pg.rows.push_back(mon);

        Row vs = Choice(L"Vertical sync", { L"Original", L"On", L"Off" },
                        [&c] { return c.vsync == core::VSyncMode::Vanilla ? 0 : c.vsync == core::VSyncMode::On ? 1 : 2; },
                        [&c](int i) { c.vsync = i == 0 ? core::VSyncMode::Vanilla : i == 1 ? core::VSyncMode::On : core::VSyncMode::Off; });
        vs.display = true;
        pg.rows.push_back(vs);

        static const std::vector<int> fps = { 0, 30, 60, 75, 90, 120, 144 };
        pg.rows.push_back(Choice(L"Frame rate limit", { L"Off", L"30 fps", L"60 fps", L"75 fps", L"90 fps", L"120 fps", L"144 fps" },
                                 [&c] { return IndexOf(fps, c.fps_limit); }, [&c](int i) { c.fps_limit = fps[size_t(i)]; }));
        static const std::vector<int> aniso = { -1, 2, 4, 8, 16 };
        pg.rows.push_back(Choice(L"Texture filtering", { L"Original", L"2x", L"4x", L"8x", L"16x" },
                                 [&c] { return IndexOf(aniso, c.anisotropy); }, [&c](int i) { c.anisotropy = aniso[size_t(i)]; }));
        p.push_back(std::move(pg));
    }

    // -- HUD --
    {
        Page pg{ L"HUD", {} };
        pg.rows.push_back(Choice(L"HUD position", { L"Top left", L"Top right", L"Bottom left", L"Bottom right" },
                                 [&c] { return c.hud_corner; }, [&c](int i) { c.hud_corner = i; }));
        pg.rows.push_back(Toggle(L"Presents left", c.present_tracker));
        pg.rows.push_back(Toggle(L"Level timer", c.practice_mode));
        pg.rows.push_back(Toggle(L"FPS counter", c.show_fps_counter));
        pg.rows.push_back(Toggle(L"Frame time graph", c.show_frametime_graph));
        p.push_back(std::move(pg));
    }

    // -- Controls --
    {
        Page pg{ L"Controls", {} };
        pg.rows.push_back(Number(L"Move deadzone", c.left_stick_deadzone, 0.f, 0.5f, 0.05f, L"%.2f"));
        pg.rows.push_back(Number(L"Camera deadzone", c.right_stick_deadzone, 0.f, 0.5f, 0.05f, L"%.2f"));
        pg.rows.push_back(Number(L"Camera stick speed", c.right_stick_sensitivity, 0.5f, 2.5f, 0.25f, L"%.2fx"));
        pg.rows.push_back(Toggle(L"Invert camera X", c.invert_camera_x));
        pg.rows.push_back(Toggle(L"Invert camera Y", c.invert_camera_y));
        pg.rows.push_back(Number(L"Mouse speed", c.mouse_sensitivity, 0.25f, 3.f, 0.25f, L"%.2fx"));
        pg.rows.push_back(Number(L"Vibration", c.rumble_scale, 0.f, 1.f, 0.25f, L"%.0f%%", 100.f));
        p.push_back(std::move(pg));
    }

    // -- Audio (on top of the game's own Music / Effects volumes) --
    {
        Page pg{ L"Audio", {} };
        pg.rows.push_back(Choice(L"Soundtrack", { L"Game", L"Classic", L"Classic + Game", L"Christmas MIDI", L"Everything", L"Custom folder" },
                                 [&c] { return c.music_source; }, [&c](int i) { c.music_source = i; }));
        pg.rows.push_back(Toggle(L"Shuffle music", c.music_shuffle));
        pg.rows.push_back(Volume(L"Effects", c.fx_volume));
        pg.rows.push_back(Volume(L"Music", c.music_volume));
        pg.rows.push_back(Volume(L"Ambience", c.ambient_volume));
        pg.rows.push_back(Volume(L"Voices", c.voices_volume));
        pg.rows.push_back(Volume(L"Menu sounds", c.interface_volume));
        p.push_back(std::move(pg));
    }
    return p;
}
std::vector<Page>& Pages() { static std::vector<Page> p = BuildPages(); return p; }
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

void Refresh() {
    Page& page = Pages()[size_t(g_page)];
    g_shown.clear();
    for (Row& r : page.rows) if (!r.visible || r.visible()) g_shown.push_back(&r);
    wchar_t buf[96];
    swprintf_s(buf, L"Mod Options  -  %ls", page.name);
    SetText(kTitle, buf);
    SetText(kLabel0, L"Page");
    int shownPages = 0, myIndex = 0;
    for (size_t i = 0; i < Pages().size(); ++i) {
        if (Pages()[i].hardList) continue;
        ++shownPages;
        if (int(i) <= g_page) myIndex = shownPages;
    }
    if (g_hardOnly) swprintf_s(buf, L"%ls", page.name);
    else swprintf_s(buf, L"%ls  %d/%d", page.name, myIndex, shownPages);
    SetText(kValue0, buf);
    for (int r = 1; r < kNativeRows; ++r) {
        const Row* row = size_t(r - 1) < g_shown.size() ? g_shown[size_t(r - 1)] : nullptr;
        ShowElem(kLabel0 + r, row != nullptr);
        ShowElem(kValue0 + r, row != nullptr);
        if (!row) continue;
        SetText(kLabel0 + r, LabelOf(*row));
        SetText(kValue0 + r, row->value());
    }
    ShowElem(kNote, true);
    SetText(kNote, g_hardOnly ? L"Pick a chapter - B / Esc: back" : L"LB / RB or Q / E: page");
}

void ChangePage(int dir) {
    if (g_hardOnly) return;
    const int n = int(Pages().size());
    for (int guard = 0; guard < n; ++guard) {   // the Hard page is not in the cycle
        g_page = Wrap(g_page + dir, n);
        if (!Pages()[size_t(g_page)].hardList) break;
    }
    Refresh();
    PlayMenuSound(3);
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
        Fn<void(__fastcall*)(void*, void*, int, const char**)>(kRvaNameTable)(win + 0x50, nullptr, kElems, kNames);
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

void Close(bool save) {
    if (!g_open) return;
    g_open = false;
    SetWindowVisible(false);
    SetGameMenusEnabled(true);
    PlayMenuSound(0);
    ApplyDisplayNow();
    NormalizeMasters(Cfg());
    if (save) core::PluginMain::Instance().SaveConfig();
    g_hold = true;   // the closing B / Esc must not reach the game's menu
    Log("Mod Options closed (%s menu), settings saved", g_fromPause ? "pause" : "main");
}

bool Open(bool fromPause) {
    if (!g_tried) { g_tried = true; if (!Create()) { g_available = false; return false; } }
    if (!g_win) return false;
    if (g_open) return true;
    g_fromPause = fromPause;
    g_page = 0;
    g_hardOnly = false;
    SetGameMenusEnabled(false);
    if (!SetWindowVisible(true)) { SetGameMenusEnabled(true); return false; }
    g_open = true;
    g_openedAt = Now();
    Refresh();
    PlayMenuSound(0);
    Log("Mod Options opened from the %s menu", fromPause ? "pause" : "main");
    return true;
}

bool RowCommand(int cmd) {
    const int r = (cmd - kCmdRow) / 2, dir = (cmd - kCmdRow) % 2 ? 1 : -1;
    if (r == 0) {
        ChangePage(dir);
        return true;
    } else if (size_t(r - 1) < g_shown.size()) {
        Row* row = g_shown[size_t(r - 1)];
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

bool __fastcall HookDeskCommand(void* desk, void* edx, int a, int cmd, int param) {
    game::SetDesk(desk);
    if (g_open) {
        if (cmd == kCmdBack) { Close(true); return true; }
        if (cmd >= kCmdRow && cmd < kCmdRow + 2 * kNativeRows) return RowCommand(cmd);
    }
    if (cmd == kCmdModOptionsMain || cmd == kCmdModOptionsPause) {
        if (g_available) Open(cmd == kCmdModOptionsPause);
        return true;
    }
    if (cmd == kCmdRandomChapter && !gameplay::random_chapter::RandomEnabled()) {
        // v10: the "Hard" row: the Hard chapters page of the mod's window, over the chapter select.
        g_hardDesk = desk;
        g_hardArg = a;
        if (g_available && Open(false)) {
            for (size_t i = 0; i < Pages().size(); ++i) if (Pages()[i].hardList) g_page = int(i);
            g_hardOnly = true;
            Refresh();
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
    struct Site { uint32_t pushNames, pushCount, names; uint8_t count; const char* what; const char* button; };
    static const Site sites[] = {
        { 0x4255F, 0x42564, 0x38C6D0, 7, "main", "ModOptions" },             // window ctor of template 1 (MainMenu)
        { 0x2C6EF, 0x2C6F4, 0x38C5BC, 9, "pause", "ModOptions" },            // template 2 (IngameMenu)
        { 0x48D3B, 0x48D40, 0x38C6F8, 13, "chapter", "RandomChapter" },      // template 4 (NewGame), v9
    };
    static const char* lists[3][16];
    for (int i = 0; i < 3; ++i) {
        const Site& s = sites[i];
        uint8_t* pn = game::Rva<uint8_t>(s.pushNames);
        uint8_t* pc = game::Rva<uint8_t>(s.pushCount);
        const char** orig = game::Rva<const char*>(s.names);
        uint32_t imm;
        memcpy(&imm, pn + 1, 4);
        if (pn[0] != 0x68 || imm != uint32_t(reinterpret_cast<uintptr_t>(orig)) || pc[0] != 0x6A || pc[1] != s.count) {
            Log("The %s menu's name list differs: %s is mouse-only there", s.what, s.button);
            continue;
        }
        for (int k = 0; k < s.count; ++k) lists[i][k] = orig[k];
        lists[i][s.count] = s.button;
        const uint32_t mine = uint32_t(reinterpret_cast<uintptr_t>(&lists[i][0]));
        DWORD old;
        if (!VirtualProtect(pn, 8, PAGE_EXECUTE_READWRITE, &old)) continue;
        memcpy(pn + 1, &mine, 4);
        pc[1] = uint8_t(s.count + 1);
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
    g_nativeWindow = native_window;
    g_available = native_window;
    if (native_window) AddButtonToFocusOrder();
    Log("Menu command hook installed%s", native_window ? ", Mod Options button active" : " (no native window)");
}

bool Available() { return g_available; }
bool IsOpen() { return g_open; }
void FeedPad(WORD raw_buttons) { g_pad = raw_buttons; }
bool SwallowBack() { return g_open || g_hold.load(); }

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
    if (g_open && Pages()[size_t(g_page)].live && Now() - lastLive > 0.5) { lastLive = Now(); Refresh(); }
    static bool wasBack = false;
    const bool back = BackDown();
    if (g_open && Now() - g_openedAt > 0.15 && back && !wasBack) Close(true);
    if (g_hold && !back) g_hold = false;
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
}

void UiSound(int id) { if (game::Desk()) PlayMenuSound(id); }

} // namespace scit::menu
