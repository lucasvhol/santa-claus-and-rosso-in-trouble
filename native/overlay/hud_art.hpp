#pragma once
// v25: art for the mod's counters, in the style of the game's own (ui/interface.cui, IngameLeftUpper and
// IngameRightUpper): big digits with a pale edge and a diagonal shine, and painted icons with a thin dark line and a
// warm white glow. Baked once at start, on the skin's background thread: the digits and the danger sign from the
// player's own game files, the hearts by the code below. The game draws its counters at a fixed size in pixels.
#include "overlay/game_font.hpp"
#include "overlay/game_skin.hpp"

#include <cstdint>
#include <string_view>

namespace scit::overlay::hudart {

enum Style : int { kGreen, kGrey, kRed, kGold, kStyles };                            // the presents' numbers, the clock's, late, best
enum Icon : int { kDanger, kHeart, kHeartLost, kNext0, kNext1, kNext2, kNext3, kPiece, kShield, kIcons };

struct Sprite { float u0 = 0, v0 = 0, u1 = 0, v1 = 0, w = 0, h = 0; };                // w, h in texture pixels
struct Digit { Sprite s; float x = 0, y = 0, advance = 0; };                         // x, y from the pen and the line's top, in HUD pixels

// The font's large strike and its texture (RGBA as DecodeDds gives it); kept until Build.
void SetDigits(const gamefont::Font& font, const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h);
bool Build(const std::vector<uint8_t>& ui, uint32_t w, uint32_t h);                   // from the decoded menu atlas
const skin::Image* Loaded();
void ReleaseCpuCopy();

bool IconOf(Icon i, Sprite& out);
bool DigitOf(Style s, char c, Digit& out);                                            // 0-9 : . /
float Measure(std::string_view text);                                                // HUD pixels
constexpr float kLineH = 42.f;                                                        // the counters' line
constexpr int kIconSize = 128;                                                        // the hearts' texture size; the heart itself fills 0.76 of it

} // namespace scit::overlay::hudart
