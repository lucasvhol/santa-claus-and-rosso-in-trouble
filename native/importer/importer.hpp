#pragma once
// What the importer makes: paths inside the game's bin_win32 folder -> bytes. The caller writes them.
#include "importer/old_formats.hpp"
#include "random/pak_index.hpp"
#include <functional>
#include <map>
#include <string>

namespace scit::importer {
using Files = std::map<std::string, std::string>;
using LogFn = std::function<void(const std::string&)>;
struct Sources {
    const random::GameData* hd = nullptr;
    const Xpk* classic = nullptr;   // Santa Claus in Trouble (2002)
    const Xpk* rosso = nullptr;     // Rosso Rabbit in Trouble (2003)
    int onlyLevel = -1;             // for trying things out: just this level of Rosso's (0-22), -1 = all
};
// The playable characters of the old games: rosso_01.crf, rossoplus_01.crf, classicsanta_01.crf, ... with their clips and pictures.
bool ImportHeroes(const Sources& s, Files& out, const LogFn& log);
// Rosso's levels (chapters of the slot the mod plays its own levels in: hard/<id>/), every piece, creature and pickup they
// use, their sounds, and the game's element, collision and sound lists with those added.
constexpr int kRossoChapters = 71;   // 71-74: levels 1-16, 75: 17 and 18, 76: the three Easter levels
constexpr int kRossoVersion = 1;
bool ImportRosso(const Sources& s, Files& out, const LogFn& log);
// Rosso's counters and the old games' music (the two files may be missing: ""). The music goes to scit-music beside bin_win32.
bool ImportExtras(const Sources& s, const std::wstring& classicMusic, const std::wstring& rossoMusic, Files& out, const LogFn& log);
// The old games' files anywhere below a folder ("" for what isn't there).
struct OldGames { std::wstring rosso, classic, rossoMusic, classicMusic; };
OldGames FindOldGames(const std::wstring& folder);
bool ImportAll(const std::wstring& hdFolder, const OldGames& old, int onlyLevel, Files& out, const LogFn& log);
bool PlainWav(const std::string& in, std::string& out);
} // namespace scit::importer
