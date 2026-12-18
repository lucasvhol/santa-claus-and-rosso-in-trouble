#pragma once
// v34 the installer's logic, without its window (setup_window.cpp) so tests/native_tests can run it on throwaway
// folders. It only ever touches the files listed in setup_core.cpp: the mod's own.
#include <atomic>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace scit::setup {

namespace fs = std::filesystem;

// ---- finding the game ----
// The library folders in Steam's libraryfolders.vdf (its "path" entries).
std::vector<fs::path> ParseLibraryFolders(const std::string& vdf);
// The game in these Steam libraries: by its app manifest, else by the usual folder name. Only folders with its exe.
std::vector<fs::path> FindGameIn(const std::vector<fs::path>& libraries);
std::vector<fs::path> FindGame();   // the same, starting from Steam's registry entries

// ---- what is in a folder ----
enum class Proxy { None, Ours, Other };   // whose d3d9.dll
struct Look {
    bool game = false;          // SantaClausInTrouble.exe is here
    bool knownVersion = false;  // and it is the version the mod is made for
    Proxy proxy = Proxy::None;
    std::string version;        // the installed mod's version ("" if unknown or not installed)
    bool leftovers = false;     // the mod isn't installed, but files of it are here
    bool settings = false;      // scit-enhanced.toml
    int edition = 0;            // v64: what those settings say is installed (InstallOptions::edition)
    bool running = false;       // the game, from this folder
    bool writable = false;
    int chaptersReady = 0, chapters = 0;
};
Look Inspect(const fs::path& dir);
bool PlatformSettingsKept(const fs::path& dir);   // v64: the platform mod's settings wait beside, from before Blizzard alone was installed
bool IsOurProxy(const fs::path& dll);
void AcceptExeForTests(const std::string& sha256);   // the tests have no game: a stand-in exe
std::string FileProductVersion(const fs::path& file);

// ---- install and uninstall ----
// v35: the mod's own carols (assets/carols; resources 110.. of the installer, in this order).
inline constexpr const wchar_t* kCarols[] = {
    L"scit-music\\carols\\Angels We Have Heard on High.mid",
    L"scit-music\\carols\\Auld Lang Syne.mid",
    L"scit-music\\carols\\Away in a Manger.mid",
    L"scit-music\\carols\\Carol of the Bells.mid",
    L"scit-music\\carols\\Deck the Halls.mid",
    L"scit-music\\carols\\God Rest Ye Merry Gentlemen.mid",
    L"scit-music\\carols\\Good King Wenceslas.mid",
    L"scit-music\\carols\\Greensleeves.mid",
    L"scit-music\\carols\\Hark the Herald Angels Sing.mid",
    L"scit-music\\carols\\Homeward 01 - Jingle Bells.mid",
    L"scit-music\\carols\\Homeward 02 - Deck the Halls.mid",
    L"scit-music\\carols\\Homeward 03 - Good King Wenceslas.mid",
    L"scit-music\\carols\\Homeward 04 - We Wish You a Merry Christmas.mid",
    L"scit-music\\carols\\Homeward 05 - O Christmas Tree.mid",
    L"scit-music\\carols\\Homeward 06 - Greensleeves.mid",
    L"scit-music\\carols\\Homeward 07 - Carol of the Bells.mid",
    L"scit-music\\carols\\Homeward 08 - Away in a Manger.mid",
    L"scit-music\\carols\\Homeward 09 - We Three Kings.mid",
    L"scit-music\\carols\\Homeward 10 - God Rest Ye Merry Gentlemen.mid",
    L"scit-music\\carols\\Homeward 11 - O Come O Come Emmanuel.mid",
    L"scit-music\\carols\\Homeward 12 - Hark the Herald Angels Sing.mid",
    L"scit-music\\carols\\Homeward 13 - Jolly Old Saint Nicholas.mid",
    L"scit-music\\carols\\Homeward 14 - Santa Comes Tomorrow.mid",
    L"scit-music\\carols\\Homeward 15 - I Saw Three Ships.mid",
    L"scit-music\\carols\\Homeward 16 - Angels We Have Heard on High.mid",
    L"scit-music\\carols\\Homeward 17 - Auld Lang Syne.mid",
    L"scit-music\\carols\\Homeward 18 - O Come All Ye Faithful.mid",
    L"scit-music\\carols\\Homeward 19 - The First Noel.mid",
    L"scit-music\\carols\\Homeward 20 - Silent Night.mid",
    L"scit-music\\carols\\I Saw Three Ships.mid",
    L"scit-music\\carols\\Jingle Bells.mid",
    L"scit-music\\carols\\Jolly Old Saint Nicholas.mid",
    L"scit-music\\carols\\Joy to the World.mid",
    L"scit-music\\carols\\O Christmas Tree.mid",
    L"scit-music\\carols\\O Come All Ye Faithful.mid",
    L"scit-music\\carols\\O Come O Come Emmanuel.mid",
    L"scit-music\\carols\\Santa Comes Tomorrow.mid",
    L"scit-music\\carols\\Silent Night.mid",
    L"scit-music\\carols\\The First Noel.mid",
    L"scit-music\\carols\\We Three Kings.mid",
    L"scit-music\\carols\\We Wish You a Merry Christmas.mid",
    L"scit-music\\carols\\While Shepherds Watched.mid" };
struct File { std::wstring name; const void* data = nullptr; size_t size = 0; };
struct InstallOptions {
    std::string preset = "Recommended";   // for a new settings file only
    bool setAside = false;                // another mod's d3d9.dll may be moved out of the way
    // v64: what to install. 0 the platform mod and Blizzard, 1 the platform mod alone, 2 Blizzard alone (the original game with
    // the fixes and the first-person mode). The files are the same; the settings say which, so a second run changes it.
    // Going to Blizzard alone keeps the platform mod's settings in a file beside, and coming back takes them from there.
    int edition = 0;
};
// All or nothing: on an error every file is as it was, and `error` says why in plain words.
bool Install(const fs::path& dir, const std::vector<File>& files, const InstallOptions& o, std::wstring& error);
// Removes all the mod made. `mine`: also the settings, records and ghosts. The game's saves and scit-music stay.
bool Uninstall(const fs::path& dir, bool mine, std::wstring& error);

// ---- the player's own music (v35) ----
struct MusicFound { std::vector<fs::path> files; unsigned long long bytes = 0; bool menu = false; };   // menu: one is named "...menu..."
MusicFound FindMusic(const fs::path& from);   // the mp3, ogg, wav, flac and mid files right in this folder
struct MusicAdded { int added = 0, there = 0; };   // there: a file of that name was there already and stays
// Copies them to scit-music\classic or scit-music\custom.
bool AddMusic(const fs::path& dir, const MusicFound& found, bool classic, MusicAdded& result, std::wstring& error);

// ---- the extra chapters ----
bool ChapterReady(const fs::path& dir, int id);
std::vector<int> MissingChapters(const fs::path& dir);
constexpr unsigned long long kChapterBytes = 64ull << 20;   // on average
enum class Build { Done, Cancelled, Failed, NoSpace };
// Runs the installed scit-levels.exe for every missing chapter, a few at a time. `progress`: 0..1, chapters done, total.
Build BuildChapters(const fs::path& dir, const std::atomic<bool>& cancel, const std::function<void(double, int, int)>& progress, std::wstring& error);

} // namespace scit::setup
