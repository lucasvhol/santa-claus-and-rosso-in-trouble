#pragma once
// "Mod Options" in the game's own menus, as data.
//
// The game opens <cwd>\bin_win32\<path> from disk before looking in its paks, so the mod writes edited
// copies of ui/interface.cui (menu layouts) and ui/main.ctx (15-language string table) there at startup,
// generated from the ORIGINAL files inside data_win32.pak. Nothing in the paks is changed; deleting the
// two loose files (uninstalling does) restores the original menus.
#include <cstdint>
#include <string>

namespace scit::menu {

// Command ids. CDesktop::OnCommand only handles 0..0x12 and ignores anything else, so these buttons
// do nothing without the mod.
constexpr int kCmdModOptionsMain  = 0x40;
constexpr int kCmdModOptionsPause = 0x41;
constexpr int kCmdBlizzard        = 0x42;   // v54: the shooter mode's button in the main menu
constexpr int kCmdBack            = 0x12;   // the game's own Options "Confirm" / back command
// String id 11 is empty in every language of the game; it would name a sixth chapter, so it says "Hard".
constexpr uint32_t kRandomNameId  = 11;

// The native settings window: one more .cui template ("ModOptions") after the game's 0..20.
// v12: two views in one template. The hub: up to kHubRows category buttons (the chapter select's look) that
// send kCmdHub + i. A page: kNativeRows rows of a label and a left/right value button that sends
// kCmdRow + 2i (left) / +1 (right). Both: a framed list, a help text above OK, a hint line and Back.
constexpr int kNativeTemplate = 21;
constexpr int kNativeRows     = 8;
constexpr int kHubRows        = 8;   // v13: + Co-op
constexpr int kSetRows        = 6;   // v41: "Choose your levels", before New Game, in New Game's geometry
// v41: a page's buttons stand in a box of their own below the settings. v48: two places for it: up to 5 buttons below 2 settings
// (the first page), up to 2 below 5 (the summary of a play style). Buttons are numbered through: 0-4, 5-6.
constexpr int kButtonSets     = 2;
constexpr int kButtonAfter[kButtonSets] = { 2, 5 };   // settings above it
constexpr int kButtonMost[kButtonSets]  = { 5, 2 };
constexpr int kButtonFirst[kButtonSets] = { 0, 5 };
constexpr int kButtons        = 7;
constexpr int kCmdRow         = 0x50;
constexpr int kCmdHub         = 0x70;
constexpr int kCmdPage        = 0x80;   // v36: the arrows beside a page's title: previous, +1 next
constexpr int kCmdButton      = 0x88;   // v41: + button
// Text boxes (the tests check that every text fits them).
constexpr uint16_t kLabelW = 378, kValueW = 430, kHelpW = 816, kHelpY = 512, kNoteW = 290, kListW = 640;
constexpr uint16_t kLevelInfoW = 302;   // v31: the small line under a level button


struct MenuFilesResult {
    bool ok = false;
    bool native_window = false;
    bool chapters = false;       // v41: the chapter select's Classic Mode box has a name, the level select its lines
    uint32_t string_id = 0;
    uint32_t mode_string_id = 0; // v54: "Blizzard"
    bool mode_button = false;    // ... and its button is in the main menu
    std::string note;
};

// Pure data transform (unit-tested): original ctx + cui in, edited copies out.
// edition (v64, core::ModConfig): 1 has no Blizzard button in the main menu.
MenuFilesResult BuildMenuFiles(const std::string& ctx_in, const std::string& cui_in, std::string& ctx_out, std::string& cui_out, int edition = 0);

// Reads one file out of a PKBE archive without loading the whole archive.
bool PakReadFile(const std::wstring& pak, const std::string& name, std::string& out);

// Startup: (re)writes bin_win32\ui\interface.cui + main.ctx under game_dir when they differ from what
// the current pak + this mod version would produce. Returns true if the loose files are in place.
MenuFilesResult EnsureMenuFiles(const std::wstring& game_dir, int edition = 0);

} // namespace scit::menu
