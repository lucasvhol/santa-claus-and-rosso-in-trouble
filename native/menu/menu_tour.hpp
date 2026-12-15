#pragma once
// v16 menu tour: screenshots of the game's back buffer as PNG files, for checking the Mod Options window
// screen by screen (menu_tour = true in the toml; see native_menu.cpp). Also F9 while the tour key is on.
#include <d3d9.h>
#include <string>

namespace scit::menu::tour {

// Asks for a shot of the next finished frame, saved as <game>\scit-shots\<name>.png.
void Request(const std::wstring& name);
bool Pending();
// Present, after everything (the mod's overlay too) is drawn: takes the requested shot.
void Capture(IDirect3DDevice9* dev);

} // namespace scit::menu::tour
