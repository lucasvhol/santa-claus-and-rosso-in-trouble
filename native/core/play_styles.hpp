#pragma once
// v48: what Mod Options offers: play styles (a preset of presets.hpp plus the game mode it is made for). v74: and the
// player's own saved styles; the five questions are gone. No game access, so the tests walk through all of it.
#include <functional>
#include <string>
#include <vector>

#include "core/config.hpp"

namespace scit::core::styles {

struct Play { const wchar_t* name; const wchar_t* blurb; int preset, mode; };
int Count();
const Play& At(int i);
// The style the settings are, or -1: a mix of the player's own. The two rows on the first page (Difficulty, Animations) don't make a
// mix of it; only the two Original styles are exact, they promise the original game.
int Now(const ModConfig& c);
std::wstring NameNow(const ModConfig& c);          // its name, or "My settings"
std::wstring About(const ModConfig& c);            // one line: what it is, or which preset it comes from and what differs

// Picking a style sets everything about how the game plays. The player's own mix is one more place after the styles.
struct Shelf;
struct Chooser {
    ModConfig mine;
    bool has = false;
    void Begin(const ModConfig& c, const ModConfig* file);   // the menu opens; file = the mix saved earlier, or null
    void Keep(const ModConfig& c);                           // a mix becomes "mine"
    void Pick(ModConfig& c, int i);                          // a style, or Count() for the mix
    const Shelf* shelf = nullptr;                     // v74: what is saved in a place is no mix to keep
private:
    ModConfig before_;
};

// v74: the player's own styles, five places. A saved one is everything a style sets (presets::CopyStyle); sound, screen and
// controls are no part of it.
constexpr int kSlots = 5;
bool SameStyle(const ModConfig& a, const ModConfig& b);
struct Shelf {
    ModConfig slot[kSlots];
    bool has[kSlots] = {};
    int Find(const ModConfig& c) const;   // the place that holds exactly how the game plays now, or -1
    int Filled() const;
};
int Root(const ModConfig& c);                              // the built-in style the settings are nearest to
std::vector<const wchar_t*> Changes(const ModConfig& c);   // what differs from it, by menu name; nothing: it is that style
std::wstring Built(const ModConfig& c);                    // "Adventure" or "Adventure + 3 changes"
std::wstring From(const ModConfig& c);                     // "From Adventure, with other Dash, Sack and 2 more."

// The Style row: the built-in styles, the filled places in order, and last a mix that is saved nowhere.
struct Place { int kind, index; };   // kind 0 built-in, 1 a saved one, 2 the unsaved mix
std::vector<Place> Places(const Shelf& s, const Chooser& ch, const ModConfig& c);
int PlaceNow(const std::vector<Place>& places, const Shelf& s, const ModConfig& c);
void Go(ModConfig& c, Chooser& ch, const Shelf& s, Place p);
std::wstring PlaceName(Place p);

} // namespace scit::core::styles
