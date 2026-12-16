#pragma once
// The game's own menu font: Inika as the game ships it (ui/FntInika.jff + textures/ui/FntInika_dc_dm_00.dds),
// so the mod's panels use exactly the glyphs, spacing and kerning of the game's menus.
//
// FntInika.jff ("ffdj"): header at 0x10 = u16 2, size 22, 22, space advance 7, ascent 18, 6, 0, first codepoint
// 0x21, last codepoint, glyph count. Glyph records from 0x24, 36 bytes each + 4 per kerning pair:
//   +0 x0 y0 x1 y1 (u16, atlas px)  +8 A (i16)  +10 B (box width)  +12 C (i16)  +14 height  +16 y offset from the
//   baseline (i16, -16 = cap top)  +24 channel mask (4 bytes, the pixel byte holding the glyph)  +28 kerning count
//   then pairs (next codepoint u16, adjustment i16). Advance = A + B + C.
// After the records: u16 glyph index per codepoint - first (0xFFFF = none).
// The atlas is 1024x1024 A8R8G8B8 with glyphs packed into the four byte planes (plain coverage, not a distance
// field). The mod copies the glyphs it uses into a small white + alpha atlas of its own.
#include "overlay/game_skin.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace scit::overlay::gamefont {

struct Glyph {
    uint16_t x0 = 0, y0 = 0, x1 = 0, y1 = 0;   // in the game's atlas
    int16_t a = 0, b = 0, c = 0;
    uint16_t h = 0;
    int16_t yoff = 0;
    int channel = 0;                           // pixel byte (B G R A order in memory) that holds the glyph
    std::vector<std::pair<uint16_t, int16_t>> kern;   // (next codepoint, adjustment)
    // In the mod's repacked atlas (0..1):
    float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
    int Advance() const { return a + b + c; }
};

struct Font {
    int size = 22, ascent = 18, descent = 6, space = 7;
    uint32_t first = 0, last = 0;
    std::vector<Glyph> glyphs;
    std::vector<uint16_t> index;               // codepoint - first -> glyph
    const Glyph* Find(uint32_t cp) const;
    int Kern(const Glyph& g, uint32_t next) const;
};

// Pure parser (unit-tested). False if the data doesn't look like a JFF font.
bool ParseJff(const std::string& data, Font& out, size_t* end = nullptr);
// The file holds one font after another, the same glyphs at 22, 30, 38, 50 and 18 px.
bool ParseJffSize(const std::string& data, int size, Font& out);

// Copies the glyphs for ASCII and a few typographic symbols out of the game's atlas (RGBA8 as DecodeDds returns
// it, i.e. byte 0 = R) into a white + alpha atlas with mips, and fills each glyph's u/v.
skin::Image BuildAtlas(Font& font, const std::vector<uint8_t>& gameRgba, uint32_t w, uint32_t h);

// Loaded by the skin's background thread (game_skin.cpp). Null until ready / on failure.
const Font* LoadedFont();
const skin::Image* LoadedAtlas();
void ReleaseCpuAtlas();
// Called by the skin thread.
void Load(const std::wstring& dataPak, const std::wstring& texturePak);

} // namespace scit::overlay::gamefont
