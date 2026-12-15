#pragma once
// v17.1 the "Fun" group: the present combo (presents picked up quickly after each other count up, the jingle
// climbs, "HO HO HO!"). Looks and sounds only: nothing is added to the level's count. The suit colours are in
// rendering/suit.hpp.
namespace scit::core { struct ModConfig; }

namespace scit::gameplay::fun {

void Frame(const core::ModConfig& c, bool inLevel, int presentsFound);   // from modes::Frame
struct View {
    bool show = false;
    int count = 0;
    const char* call = "";
    float age = 0.f;       // s since the last present
    float fade = 1.f;
};
View Get();

} // namespace scit::gameplay::fun
