#pragma once
// v9 Random chapter, the game side.
//
// The chapter select has a sixth row, "Random" (menu_files.cpp). Picking it starts episode 6, levels
// 601-604, which the game loads from loose files under bin_win32 (it reads files on disk before its paks).
// Those files are made by scit-random.exe (tools/random_builder.cpp) in its own process: four levels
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

void Frame(double now);   // every frame: starts / watches the builder
// "Random" picked: puts the chapter in place. False (with a notice shown) if none is ready yet.
bool Start();

bool InRandomLevel(int* level = nullptr);   // 1..4
uint32_t Seed();                            // the chapter on disk; 0 = none
std::wstring Status();                      // next chapter: "Ready", "Preparing 35 s", ...
std::wstring CurrentText();                 // "Seed 1234ABCD" or "None yet"

bool CanSkip();       // in a Random level, its exit known
void RequestSkip();   // puts Santa on the exit once the menu has closed

// The notice under the menus ("Preparing the Random chapter..."); empty when none.
std::string Notice(double now);

} // namespace scit::gameplay::random_chapter
