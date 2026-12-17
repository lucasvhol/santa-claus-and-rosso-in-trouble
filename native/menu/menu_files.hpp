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
constexpr int kCmdBack            = 0x12;   // the game's own Options "Confirm" / back command
// v9: the chapter select's sixth row, "Random" (string id 11, empty in every language of the game).
constexpr int kCmdRandomChapter   = 0x42;
constexpr uint32_t kRandomNameId  = 11;

// The native settings window: one more .cui template ("ModOptions") after the game's 0..20.
// v12: two views in one template. The hub: up to kHubRows category buttons (the chapter select's look) that
// send kCmdHub + i. A page: kNativeRows rows of a label and a left/right value button that sends
// kCmdRow + 2i (left) / +1 (right). Both: a framed list, a help text above OK, a hint line and Back.
constexpr int kNativeTemplate = 21;
constexpr int kNativeRows     = 8;
constexpr int kHubRows        = 8;   // v13: + Co-op
constexpr int kHardRows       = 6;   // v17: the Hard chapters have rows of their own (New Game's geometry)
constexpr int kCmdRow         = 0x50;
constexpr int kCmdHub         = 0x70;
constexpr int kCmdPage        = 0x80;   // v36: the arrows beside a page's title: previous, +1 next
// Text boxes (the tests check that every text fits them).
constexpr uint16_t kLabelW = 378, kValueW = 430, kHelpW = 816, kHelpY = 512, kNoteW = 290, kListW = 640;
constexpr uint16_t kLevelInfoW = 302;   // v31: the small line under a level button


struct MenuFilesResult {
    bool ok = false;
    bool native_window = false;
    bool random_row = false;     // v9: "Random" added to the chapter select
    uint32_t string_id = 0;
    std::string note;
};

// Pure data transform (unit-tested): original ctx + cui in, edited copies out.
MenuFilesResult BuildMenuFiles(const std::string& ctx_in, const std::string& cui_in, std::string& ctx_out, std::string& cui_out);

// Reads one file out of a PKBE archive without loading the whole archive.
bool PakReadFile(const std::wstring& pak, const std::string& name, std::string& out);

// Startup: (re)writes bin_win32\ui\interface.cui + main.ctx under game_dir when they differ from what
// the current pak + this mod version would produce. Returns true if the loose files are in place.
MenuFilesResult EnsureMenuFiles(const std::wstring& game_dir);

} // namespace scit::menu
