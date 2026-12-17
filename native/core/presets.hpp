#pragma once
// Gameplay styles: each preset sets every gameplay setting (Santa's animations, movement and moves, assists, camera,
// creatures), so picking one is a reset to that style. Changing something afterwards keeps its name and shows what
// differs. The game mode is not part of a style (v21: a mode keeps the player's settings); only picking Classic, the
// original game in every way, goes back to Present Hunt.
#include <string>
#include <vector>

#include "core/config.hpp"

namespace scit::core::presets {

// v33: Classic, Classic + looks (the animations only), Classic + 3D, Recommended, Speedrunner, Adventurer.
constexpr int kClassicAnims = 1, kClassicPlus = 2, kSpeedrunner = 4, kAdventure = 5;   // up to kClassicPlus: the original game in everything else

// v37: the creatures' numbers at once: 0 as they come, 1 hard, 2 brutal; -1 = an own mix.
void SetCreatureLevel(ModConfig& c, int level);
int CreatureLevel(const ModConfig& c);
// v40: the first page's Difficulty for the mode being played: 0 calm (their original paths), 1 normal, 2 hard, 3 brutal; -1 = an own mix.
void SetDifficulty(ModConfig& c, int d);
int Difficulty(const ModConfig& c);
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
bool Changed(const ModConfig& c);   // a mix of the player's own
void NormalizeMasters(ModConfig& c);   // gameplay / camera / controls on or off as a whole, from what is set. Needed before saving or using a preset
void CopyStyle(ModConfig& to, const ModConfig& from);   // all a preset sets, and what Classic resets besides

// v33: the Preset row. The player's own mix is one more place in the list, after the presets: stepping away keeps it.
struct Chooser {
    ModConfig mine;
    bool has = false;
    void Begin(const ModConfig& c, const ModConfig* file);   // the menu opens; file = the mix saved earlier, or null
    void Keep(const ModConfig& c);                           // a mix becomes "mine"
    void Pick(ModConfig& c, int i);                          // a preset, or Count() for the mix
    void Step(ModConfig& c, int dir);
private:
    ModConfig before_;
};

} // namespace scit::core::presets
