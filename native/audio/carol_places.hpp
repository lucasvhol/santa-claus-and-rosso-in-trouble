#pragma once
// v52, the "Carols" soundtrack: a piece of its own for the menus, for every level and for the end of one, instead of a
// shuffle. Which file plays where; no game or FMOD in here, so the tests can check it (tests/native_tests).
// The files are the mod's own arrangements of old tunes (tools/make_carols.py -> assets/carols -> scit-music\carols).
namespace scit::audio::music {

struct CarolPlace {
    bool inLevel = false;    // else the menus
    bool complete = false;   // Santa touched the exit: the results
    bool home = false;       // a Homeward chapter: its own versions
    int chapter = 0;         // 1-5; the chapter's place in its set, whatever the set
    int level = 0;           // 1-4
};
inline bool operator==(const CarolPlace& a, const CarolPlace& b) {
    return a.inLevel == b.inLevel && a.complete == b.complete && a.home == b.home && a.chapter == b.chapter && a.level == b.level;
}

inline constexpr const wchar_t* kCarolMenu = L"The First Noel.mid";
inline constexpr const wchar_t* kCarolComplete = L"Auld Lang Syne.mid";
inline constexpr const wchar_t* kCarolTheEnd = L"Joy to the World.mid";   // after Homeward's last level
inline constexpr const wchar_t* kCarolLevels[20] = {
    L"Jingle Bells.mid", L"Deck the Halls.mid", L"Jolly Old Saint Nicholas.mid", L"Good King Wenceslas.mid",
    L"O Christmas Tree.mid", L"I Saw Three Ships.mid", L"We Wish You a Merry Christmas.mid", L"Greensleeves.mid",
    L"We Three Kings.mid", L"Carol of the Bells.mid", L"God Rest Ye Merry Gentlemen.mid", L"O Come O Come Emmanuel.mid",
    L"Hark the Herald Angels Sing.mid", L"Angels We Have Heard on High.mid", L"Santa Comes Tomorrow.mid", L"O Come All Ye Faithful.mid",
    L"Away in a Manger.mid", L"While Shepherds Watched.mid", L"Silent Night.mid", L"Joy to the World.mid" };
inline constexpr const wchar_t* kCarolHome[20] = {
    L"Homeward 01 - Jingle Bells.mid", L"Homeward 02 - Deck the Halls.mid", L"Homeward 03 - Good King Wenceslas.mid", L"Homeward 04 - We Wish You a Merry Christmas.mid",
    L"Homeward 05 - O Christmas Tree.mid", L"Homeward 06 - Greensleeves.mid", L"Homeward 07 - Carol of the Bells.mid", L"Homeward 08 - Away in a Manger.mid",
    L"Homeward 09 - We Three Kings.mid", L"Homeward 10 - God Rest Ye Merry Gentlemen.mid", L"Homeward 11 - O Come O Come Emmanuel.mid", L"Homeward 12 - Hark the Herald Angels Sing.mid",
    L"Homeward 13 - Jolly Old Saint Nicholas.mid", L"Homeward 14 - Santa Comes Tomorrow.mid", L"Homeward 15 - I Saw Three Ships.mid", L"Homeward 16 - Angels We Have Heard on High.mid",
    L"Homeward 17 - Auld Lang Syne.mid", L"Homeward 18 - O Come All Ye Faithful.mid", L"Homeward 19 - The First Noel.mid", L"Homeward 20 - Silent Night.mid" };

inline const wchar_t* CarolFile(const CarolPlace& p) {
    if (!p.inLevel) return kCarolMenu;
    const bool known = p.chapter >= 1 && p.chapter <= 5 && p.level >= 1 && p.level <= 4;
    if (p.complete) return p.home && p.chapter == 5 && p.level == 4 ? kCarolTheEnd : kCarolComplete;
    if (!known) return kCarolLevels[0];
    return (p.home ? kCarolHome : kCarolLevels)[(p.chapter - 1) * 4 + p.level - 1];
}

} // namespace scit::audio::music
