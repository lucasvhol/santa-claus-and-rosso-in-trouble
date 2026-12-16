#pragma once
// v9 Random chapter, the game side.
//
// The chapter select has a sixth row, "Random" (menu_files.cpp). Picking it starts episode 6, levels
// 601-604, which the game loads from loose files under bin_win32 (it reads files on disk before its paks).
// Those files are made by scit-levels.exe (tools/random_builder.cpp) in its own process: four levels
// stitched from the 20 chapter levels, every one checked walkable from start to exit, cut ground closed
// with the kits' own edge tiles, and lit with lightmap pages of their own (native/random/relight.hpp).
//
// The next chapter is always built ahead into bin_win32\random_next. Picking Random moves it into place
// (bin_win32\levels\60N.*, bin_win32\textures\lmaps_60N_*.dds) and starts the next build; with "Replay"
// chosen in Mod Options the chapter on disk is played again. Game thread only.
#include <cstdint>
#include <string>

namespace scit::gameplay::random_chapter {

constexpr int kEpisode = 6;
// v28: what a Hard chapter (1-5, 11-15) and its level (1-4) are called in the game's own windows.
std::wstring HardChapterName(int id);
std::string IdText(int id);   // for the log: "Hard chapter 2 (New)"
std::wstring HardStageName(int id, int level);

// Once at startup (exact build only): the renderer hook that gives each chapter's lightmap pages their own
// names. The game keeps textures by name (renderer 0x51E560 -> lookup 0x51ED70, count at entry +0x3C);
// a page still held from the last chapter would be drawn on this chapter's pieces otherwise.
void Install();

void Frame(double now);   // every frame: starts / watches the builder
// "Random" picked: puts the chapter in place. False (with a notice shown) if none is ready yet.
bool Start();

// v10 Hard chapters: chapter c (1-5) of the original game made longer and harder (levelgen::BuildHardChapter),
// built once by scit-levels.exe into bin_win32\hard\<c> and copied into the episode-6 slot when picked.
// v27: StartHard, HardStatus and CurrentHard take and give ids: 1-5 Remix, 11-15 New (random/hard_version.hpp).
bool RandomEnabled();             // false in this build: the chapter select's sixth row is "Hard"
bool StartHard(int c);            // the chapter in place (true), or a notice why not
std::wstring HardStatus(int c);   // "Ready", "Preparing 40 s", "Waiting", ...
std::wstring HardThemeName(int c);    // v12: "Moonlit Night" (scit-hard-themes.ini may rename it)
std::wstring HardThemeBlurb(int c);   // v12: one sentence about the chapter's look
int HardId(int c);                // v27: chapter c as the list shows it now (New where it exists, or Remix)
int CurrentHard();                // the Hard chapter in the slot (0: none)

bool InRandomLevel(int* level = nullptr);   // 1..4 (episode 6: a Hard or Random chapter)
uint32_t Seed();
// The exit of Random level 1-4 as the generator placed it (false if unknown).
bool ExitOf(int level, float out[3]);                            // the chapter on disk; 0 = none
std::wstring Status();                      // next chapter: "Ready", "Preparing 35 s", ...
std::wstring CurrentText();                 // "Seed 1234ABCD" or "None yet"

float RouteOf(int level);   // v28: the way as it is walked, m (0: unknown)
bool CanSkip();       // in a Random level, its exit known
void RequestSkip();   // puts Santa on the exit once the menu has closed

// The notice under the menus ("Preparing the Random chapter..."); empty when none.
std::string Notice(double now);

} // namespace scit::gameplay::random_chapter
