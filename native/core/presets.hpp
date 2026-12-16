#pragma once
// Gameplay styles: each preset sets every gameplay setting (Santa's animations, movement and moves, assists, camera,
// creatures), so picking one is a reset to that style. Changing something afterwards keeps its name and shows what
// differs. The game mode is not part of a style (v21: a mode keeps the player's settings); only picking Classic, the
// original game in every way, goes back to Present Hunt.
#include <string>
#include <vector>

#include "core/config.hpp"

namespace scit::core::presets {

constexpr int kClassicPlus = 1;     // v21: Classic with the Enhanced animations and 3D analog movement

int Count();
const wchar_t* Name(int i);
const wchar_t* Blurb(int i);        // one short line for the menu; i < 0 = custom
std::string FileName(int i);        // the name in the settings file
int Find(const std::string& fileName);
void Apply(ModConfig& c, int i);
std::vector<const wchar_t*> Differences(const ModConfig& c, int i);   // what is set differently, by its menu name
int Detect(const ModConfig& c);     // the preset the settings match, or -1
int Nearest(const ModConfig& c);    // the one with the fewest differences
int Base(const ModConfig& c);       // the matching one, else the one picked last

} // namespace scit::core::presets
