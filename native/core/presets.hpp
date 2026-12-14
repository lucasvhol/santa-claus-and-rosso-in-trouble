#pragma once
// Gameplay styles: each preset sets every gameplay setting (movement, assists, camera, experimental moves), so
// picking one is a reset to that style; changing any of them afterwards shows "Custom". The movement style
// (Classic / 3D analog) and the move animations stay the player's choice, except that Classic is the original
// game in every way.
#include "core/config.hpp"

namespace scit::core::presets {

int Count();
const wchar_t* Name(int i);
const wchar_t* Blurb(int i);        // one short line for the menu; i < 0 = custom
void Apply(ModConfig& c, int i);
int Detect(const ModConfig& c);     // the preset the settings match, or -1

} // namespace scit::core::presets
