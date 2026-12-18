#pragma once
// v48: what Mod Options offers: play styles (a preset of presets.hpp plus the game mode it is made for), and the five
// questions of "Make it my own". No game access, so the tests walk through all of it.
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
struct Chooser {
    ModConfig mine;
    bool has = false;
    void Begin(const ModConfig& c, const ModConfig* file);   // the menu opens; file = the mix saved earlier, or null
    void Keep(const ModConfig& c);                           // a mix becomes "mine"
    void Pick(ModConfig& c, int i);                          // a style, or Count() for the mix
private:
    ModConfig before_;
};

// The questions. An answer sets its part of the settings and nothing else.
struct Answer { std::wstring name, help; std::function<void(ModConfig&)> set; };
struct Question { std::wstring title; std::vector<Answer> answers; };
constexpr int kQuestions = 5;
Question Ask(int i, const ModConfig& c);           // the creatures' question depends on the mode
int Answered(const Question& q, const ModConfig& c);   // the answer the settings already are, or -1

} // namespace scit::core::styles
