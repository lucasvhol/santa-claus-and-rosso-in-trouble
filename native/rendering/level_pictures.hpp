#pragma once
// The Definitive edition's Levels screen shows a picture of every level. The mod takes them itself, the first time a level is
// played, and once more after an update: the game's picture before its counters are drawn over it, kept as <game>\santa-rosso-pictures\<key>.jpg.
#include <d3d9.h>
#include <string>
namespace scit::rendering::level_pictures {
std::string Key(int game, int chapter, int level);   // game: chapter_levels (0 Santa, 7 Santa 2002, 6 Rosso)
bool Have(const std::string& key, bool fresh = false);   // there is a file of it; fresh: made since this mod was installed
void OnHud(IDirect3DDevice9* dev);                   // the game is about to draw its counters
void OnFrame(IDirect3DDevice9* dev);                 // Present
IDirect3DTexture9* Get(IDirect3DDevice9* dev, const std::string& key);   // null: there is none (yet)
void Release();
}
