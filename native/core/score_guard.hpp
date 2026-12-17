#pragma once
// v34: keeps scores made with the mod's help off the game's public leaderboards. Once something that changes the
// gameplay was on in a level (leaderboard_guard.hpp), or a chapter of the mod was played, no score goes out until the
// game is started again: a score may be sent later than the level it was made in. Classic and everything that only
// changes the looks send scores as always.
#include "core/config.hpp"

namespace scit::core::score_guard {

void Frame(const ModConfig& c);   // once a frame
bool Tainted();

// The decision, for the tests too: a level is on, its episode, what the settings allow.
bool Spoils(bool inLevel, int episode, bool settingsClean);
void Note(bool spoils);
// What stands in for ISteamUserStats::UploadLeaderboardScore (slot 31).
constexpr size_t kUploadSlot = 31;
bool Hook(void** vtable);

} // namespace scit::core::score_guard
