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
// v65: two mods in one set of files. Each has its own installer, its own list of what is installed (which is also how
// the game knows that it is there) and its own settings; either can be installed and removed without the other.
enum class Part { Platform, Blizzard };
struct Look {
    bool game = false;          // SantaClausInTrouble.exe is here
    bool knownVersion = false;  // and it is the version the mod is made for
    Proxy proxy = Proxy::None;
    std::string version;        // the installed mod's version ("" if unknown or not installed)
    bool leftovers = false;     // the mod isn't installed, but files of it are here
    bool settings = false;      // scit-enhanced.toml
    bool platform = false, blizzard = false;   // v65: which of the two mods is installed
    bool blizzardSettings = false;             // scit-blizzard.toml
    bool running = false;       // the game, from this folder
    bool writable = false;
    int chaptersReady = 0, chapters = 0;
};
Look Inspect(const fs::path& dir);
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
    L"scit-music\\carols\\Fireside 01 - Tinsel Parade.mid",
    L"scit-music\\carols\\Fireside 02 - Twelve Days of Christmas.mid",
    L"scit-music\\carols\\Fireside 03 - Deck the Halls.mid",
    L"scit-music\\carols\\Fireside 04 - Fireside Glow.mid",
    L"scit-music\\carols\\Fireside 05 - Jolly Old Saint Nicholas.mid",
    L"scit-music\\carols\\Fireside 06 - It Came Upon a Midnight Clear.mid",
    L"scit-music\\carols\\Fireside 07 - Good King Wenceslas.mid",
    L"scit-music\\carols\\Fireside 08 - O Come O Come Emmanuel.mid",
    L"scit-music\\carols\\Fireside 09 - Jingle Bells.mid",
    L"scit-music\\carols\\Fireside 10 - Away in a Manger.mid",
    L"scit-music\\carols\\Fireside 11 - We Three Kings.mid",
    L"scit-music\\carols\\Fireside 12 - God Rest Ye Merry Gentlemen.mid",
    L"scit-music\\carols\\Fireside 13 - I Saw Three Ships.mid",
    L"scit-music\\carols\\Fireside 14 - Angels We Have Heard on High.mid",
    L"scit-music\\carols\\Fireside 15 - We Wish You a Merry Christmas.mid",
    L"scit-music\\carols\\Fireside 16 - O Come All Ye Faithful.mid",
    L"scit-music\\carols\\Fireside 17 - Greensleeves.mid",
    L"scit-music\\carols\\Fireside 18 - Silent Night.mid",
    L"scit-music\\carols\\Fireside 19 - Hark the Herald Angels Sing.mid",
    L"scit-music\\carols\\Fireside 20 - Joy to the World.mid",
    L"scit-music\\carols\\Fireside Complete - Fireside Glow.mid",
    L"scit-music\\carols\\Fireside Finale - Deck the Halls.mid",
    L"scit-music\\carols\\Fireside Home 01 - Twelve Days of Christmas.mid",
    L"scit-music\\carols\\Fireside Home 02 - Auld Lang Syne.mid",
    L"scit-music\\carols\\Fireside Home 03 - Carol of the Bells.mid",
    L"scit-music\\carols\\Fireside Home 04 - Tinsel Parade.mid",
    L"scit-music\\carols\\Fireside Home 05 - O Christmas Tree.mid",
    L"scit-music\\carols\\Fireside Home 06 - Santa Comes Tomorrow.mid",
    L"scit-music\\carols\\Fireside Home 07 - The First Noel.mid",
    L"scit-music\\carols\\Fireside Home 08 - Fireside Glow.mid",
    L"scit-music\\carols\\Fireside Home 09 - Deck the Halls.mid",
    L"scit-music\\carols\\Fireside Home 10 - While Shepherds Watched.mid",
    L"scit-music\\carols\\Fireside Home 11 - It Came Upon a Midnight Clear.mid",
    L"scit-music\\carols\\Fireside Home 12 - Jolly Old Saint Nicholas.mid",
    L"scit-music\\carols\\Fireside Home 13 - God Rest Ye Merry Gentlemen.mid",
    L"scit-music\\carols\\Fireside Home 14 - Away in a Manger.mid",
    L"scit-music\\carols\\Fireside Home 15 - Jingle Bells.mid",
    L"scit-music\\carols\\Fireside Home 16 - Angels We Have Heard on High.mid",
    L"scit-music\\carols\\Fireside Home 17 - Greensleeves.mid",
    L"scit-music\\carols\\Fireside Home 18 - We Three Kings.mid",
    L"scit-music\\carols\\Fireside Home 19 - O Come All Ye Faithful.mid",
    L"scit-music\\carols\\Fireside Home 20 - Silent Night.mid",
    L"scit-music\\carols\\Fireside Menu - It Came Upon a Midnight Clear.mid",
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
    L"scit-music\\carols\\While Shepherds Watched.mid",
    L"scit-music\\carols\\Winter 01 - The First Noel.mid",
    L"scit-music\\carols\\Winter 02 - O Come O Come Emmanuel.mid",
    L"scit-music\\carols\\Winter 03 - Carol of the Bells.mid",
    L"scit-music\\carols\\Winter 04 - Silent Night.mid",
    L"scit-music\\carols\\Winter 05 - Greensleeves.mid",
    L"scit-music\\carols\\Winter 06 - God Rest Ye Merry Gentlemen.mid",
    L"scit-music\\carols\\Winter 07 - We Three Kings.mid",
    L"scit-music\\carols\\Winter 08 - Away in a Manger.mid",
    L"scit-music\\carols\\Winter 09 - Angels We Have Heard on High.mid",
    L"scit-music\\carols\\Winter 10 - O Come All Ye Faithful.mid",
    L"scit-music\\carols\\Winter 11 - Hark the Herald Angels Sing.mid",
    L"scit-music\\carols\\Winter 12 - Auld Lang Syne.mid",
    L"scit-music\\carols\\Winter 13 - Good King Wenceslas.mid",
    L"scit-music\\carols\\Winter 14 - While Shepherds Watched.mid",
    L"scit-music\\carols\\Winter 15 - O Christmas Tree.mid",
    L"scit-music\\carols\\Winter 16 - I Saw Three Ships.mid",
    L"scit-music\\carols\\Winter 17 - Joy to the World.mid",
    L"scit-music\\carols\\Winter 18 - We Wish You a Merry Christmas.mid",
    L"scit-music\\carols\\Winter 19 - Jingle Bells.mid",
    L"scit-music\\carols\\Winter 20 - Deck the Halls.mid",
    L"scit-music\\carols\\Winter 21 - Jolly Old Saint Nicholas.mid",
    L"scit-music\\carols\\Winter 22 - Santa Comes Tomorrow.mid",
    L"scit-music\\carols\\Winter Finale - Joy to the World.mid",
    L"scit-music\\carols\\Winter Home 01 - God Rest Ye Merry Gentlemen.mid",
    L"scit-music\\carols\\Winter Home 02 - O Come O Come Emmanuel.mid",
    L"scit-music\\carols\\Winter Home 03 - Carol of the Bells.mid",
    L"scit-music\\carols\\Winter Home 04 - Deck the Halls.mid",
    L"scit-music\\carols\\Winter Home 05 - Away in a Manger.mid",
    L"scit-music\\carols\\Winter Home 06 - Angels We Have Heard on High.mid",
    L"scit-music\\carols\\Winter Home 07 - Hark the Herald Angels Sing.mid",
    L"scit-music\\carols\\Winter Home 08 - Greensleeves.mid",
    L"scit-music\\carols\\Winter Home 09 - O Christmas Tree.mid",
    L"scit-music\\carols\\Winter Home 10 - Good King Wenceslas.mid",
    L"scit-music\\carols\\Winter Home 11 - We Three Kings.mid",
    L"scit-music\\carols\\Winter Home 12 - I Saw Three Ships.mid",
    L"scit-music\\carols\\Winter Home 13 - We Wish You a Merry Christmas.mid",
    L"scit-music\\carols\\Winter Home 14 - While Shepherds Watched.mid",
    L"scit-music\\carols\\Winter Home 15 - O Come All Ye Faithful.mid",
    L"scit-music\\carols\\Winter Home 16 - Jingle Bells.mid",
    L"scit-music\\carols\\Winter Home 17 - Jolly Old Saint Nicholas.mid",
    L"scit-music\\carols\\Winter Home 18 - Joy to the World.mid",
    L"scit-music\\carols\\Winter Home 19 - Santa Comes Tomorrow.mid",
    L"scit-music\\carols\\Winter Home 20 - Silent Night.mid",   // v69: the Winter versions (tools/make_laments.py)
    // v92: Machinations, all three soundtracks (resources 238..)
    L"scit-music\\carols\\Fireside Machinations 01 - Il Est Ne.mid",
    L"scit-music\\carols\\Fireside Machinations 02 - Softly Falls the Snow.mid",
    L"scit-music\\carols\\Fireside Machinations 03 - Christmas Is Coming.mid",
    L"scit-music\\carols\\Fireside Machinations 04 - The Wexford Carol.mid",
    L"scit-music\\carols\\Fireside Machinations 05 - Patapan.mid",
    L"scit-music\\carols\\Fireside Machinations 06 - In Dulci Jubilo.mid",
    L"scit-music\\carols\\Fireside Machinations 07 - Unto Us Is Born a Son.mid",
    L"scit-music\\carols\\Fireside Machinations 08 - Coventry Carol.mid",
    L"scit-music\\carols\\Fireside Machinations 09 - March of the Wooden Soldiers.mid",
    L"scit-music\\carols\\Fireside Machinations 10 - Ring Little Bell.mid",
    L"scit-music\\carols\\Fireside Machinations 11 - Gloucestershire Wassail.mid",
    L"scit-music\\carols\\Fireside Machinations 12 - Bring a Torch.mid",
    L"scit-music\\carols\\Fireside Machinations 13 - Ding Dong Merrily on High.mid",
    L"scit-music\\carols\\Fireside Machinations 14 - Quem Pastores.mid",
    L"scit-music\\carols\\Fireside Machinations 15 - The Holly and the Ivy.mid",
    L"scit-music\\carols\\Fireside Machinations 16 - Sweeter Ring the Bells.mid",
    L"scit-music\\carols\\Fireside Machinations 17 - Come All Ye Shepherds.mid",
    L"scit-music\\carols\\Fireside Machinations 18 - Resonet in Laudibus.mid",
    L"scit-music\\carols\\Fireside Machinations 19 - Lo How a Rose.mid",
    L"scit-music\\carols\\Fireside Machinations 20 - O Holy Night.mid",
    L"scit-music\\carols\\Fireside Machinations Finale - Wind-Up Soldiers.mid",
    L"scit-music\\carols\\Machinations 01 - Il Est Ne.mid",
    L"scit-music\\carols\\Machinations 02 - Softly Falls the Snow.mid",
    L"scit-music\\carols\\Machinations 03 - Christmas Is Coming.mid",
    L"scit-music\\carols\\Machinations 04 - The Wexford Carol.mid",
    L"scit-music\\carols\\Machinations 05 - Patapan.mid",
    L"scit-music\\carols\\Machinations 06 - In Dulci Jubilo.mid",
    L"scit-music\\carols\\Machinations 07 - Unto Us Is Born a Son.mid",
    L"scit-music\\carols\\Machinations 08 - Coventry Carol.mid",
    L"scit-music\\carols\\Machinations 09 - March of the Wooden Soldiers.mid",
    L"scit-music\\carols\\Machinations 10 - Ring Little Bell.mid",
    L"scit-music\\carols\\Machinations 11 - Gloucestershire Wassail.mid",
    L"scit-music\\carols\\Machinations 12 - Bring a Torch.mid",
    L"scit-music\\carols\\Machinations 13 - Ding Dong Merrily on High.mid",
    L"scit-music\\carols\\Machinations 14 - Quem Pastores.mid",
    L"scit-music\\carols\\Machinations 15 - The Holly and the Ivy.mid",
    L"scit-music\\carols\\Machinations 16 - Sweeter Ring the Bells.mid",
    L"scit-music\\carols\\Machinations 17 - Come All Ye Shepherds.mid",
    L"scit-music\\carols\\Machinations 18 - Resonet in Laudibus.mid",
    L"scit-music\\carols\\Machinations 19 - Lo How a Rose.mid",
    L"scit-music\\carols\\Machinations 20 - O Holy Night.mid",
    L"scit-music\\carols\\Machinations Finale - Wind-Up Soldiers.mid",
    L"scit-music\\carols\\Winter Machinations 01 - Il Est Ne.mid",
    L"scit-music\\carols\\Winter Machinations 02 - Softly Falls the Snow.mid",
    L"scit-music\\carols\\Winter Machinations 03 - Christmas Is Coming.mid",
    L"scit-music\\carols\\Winter Machinations 04 - The Wexford Carol.mid",
    L"scit-music\\carols\\Winter Machinations 05 - Patapan.mid",
    L"scit-music\\carols\\Winter Machinations 06 - In Dulci Jubilo.mid",
    L"scit-music\\carols\\Winter Machinations 07 - Unto Us Is Born a Son.mid",
    L"scit-music\\carols\\Winter Machinations 08 - Coventry Carol.mid",
    L"scit-music\\carols\\Winter Machinations 09 - March of the Wooden Soldiers.mid",
    L"scit-music\\carols\\Winter Machinations 10 - Ring Little Bell.mid",
    L"scit-music\\carols\\Winter Machinations 11 - Gloucestershire Wassail.mid",
    L"scit-music\\carols\\Winter Machinations 12 - Bring a Torch.mid",
    L"scit-music\\carols\\Winter Machinations 13 - Ding Dong Merrily on High.mid",
    L"scit-music\\carols\\Winter Machinations 14 - Quem Pastores.mid",
    L"scit-music\\carols\\Winter Machinations 15 - The Holly and the Ivy.mid",
    L"scit-music\\carols\\Winter Machinations 16 - Sweeter Ring the Bells.mid",
    L"scit-music\\carols\\Winter Machinations 17 - Come All Ye Shepherds.mid",
    L"scit-music\\carols\\Winter Machinations 18 - Resonet in Laudibus.mid",
    L"scit-music\\carols\\Winter Machinations 19 - Lo How a Rose.mid",
    L"scit-music\\carols\\Winter Machinations 20 - O Holy Night.mid",
    L"scit-music\\carols\\Winter Machinations Finale - Wind-Up Soldiers.mid" };
struct File { std::wstring name; const void* data = nullptr; size_t size = 0; };
struct InstallOptions {
    std::string preset = "Recommended";   // for a new settings file only
    bool setAside = false;                // another mod's d3d9.dll may be moved out of the way
    Part part = Part::Platform;           // v65
};
// All or nothing: on an error every file is as it was, and `error` says why in plain words.
bool Install(const fs::path& dir, const std::vector<File>& files, const InstallOptions& o, std::wstring& error);
// Removes all the mod made. `mine`: also the settings, records and ghosts. The game's saves and scit-music stay.
// v65: while the other mod is installed, only this one's list (and with `mine` its settings and records) goes.
bool Uninstall(const fs::path& dir, bool mine, std::wstring& error, Part part = Part::Platform);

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
