#pragma once
// v60 Long Night: the loot mode. Santa seen from above in wide levels of its own (random/blueprints/night.inc), packs of
// creatures, a sack swing, a snowball, a frost ring and a dash, things to find and wear, levels to gain; he is kept in
// scit-night.ini beside the game. It starts from its own button in the main menu and ends when the player is back
// there; nothing here runs outside it, and while it runs the platform game's own extras are off (PluginMain hands out
// a plain copy of the settings), as in Blizzard, whose hooks it shares:
//  - input: moves.cpp OnSchemeInput -> Input; the mouse is taken from the keyboard scheme (Before / AfterKeyboard);
//  - his speed over the ground in every physics step (moves.cpp HookMove -> StepBefore / StepAfter); no jump;
//  - the camera, high above and behind him, looking north (camera_control.cpp);
//  - a touch of a creature, trap or snowball costs health (moves.cpp ScitStompDecide -> Touch);
//  - his swings as the mod's own animations (moves.cpp GetAnimRequest -> Anim).
// Everything on the game thread, which is also the render thread.
#include <cstdint>

#include "gameplay/moves.hpp"
#include "night/night_math.hpp"

namespace scit::night {

bool On();                    // the mode was started and not left yet (also while a level loads)
bool Active();                // ... and a level is being played right now
bool Playing();               // ... and nothing is over it: not paused, alive
void Begin();                 // the main menu's button
void Frame(double dt);        // once a picture, after Present
void SetScreen(float w, float h);   // the picture's size, for the pointer

void BeforeKeyboard(uint8_t* manager);
void AfterKeyboard(uint8_t* manager);
void Input(uint32_t* out);
uint16_t HiddenPadButtons();
bool HidesTriggers();
int Noise();

void StepBefore(void* controller, float* d, float dt, bool grounded);
void StepAfter(float doneX, float doneY, float doneZ, float dt, bool blocked);
void Camera(uint8_t* camera);
int Touch(uint8_t* type, const float* pos);   // 1: he lives (health paid), 0: the game takes a life
gameplay::moves::AnimRequest Anim();
gameplay::moves::Motion Motion();

// For the pictures.
struct FoeBar { rules::V3 at; float left = 1.f; bool big = false; };
struct Number { rules::V3 at; int amount = 0; bool hard = false, his = false; float age = 0.f; };
struct Drop { rules::V3 at; uint8_t rarity = 0; char name[56] = {}; float age = 0.f; };
struct Arc { rules::V3 at; float yaw = 0.f, reach = 0.f, half = 0.f, age = 10.f; bool ring = false; };
struct Hud {
    bool show = false;
    int health = 0, healthMost = 100, spirit = 0, spiritMost = 100, level = 1, flasks = 0;
    float xp = 0.f;                               // 0 .. 1 of the way to the next level
    float wait[int(rules::Skill::Count)] = {};    // 0 ready .. 1 just used
    bool can[int(rules::Skill::Count)] = {};
    float hurt = 0.f, levelUp = 10.f;             // 1 right after a hit .. 0; s since the last level gained
    bool pointer = false;                         // the mouse aims: the pointer is drawn at px, py
    float px = 0.f, py = 0.f;
    int foes = 0, foesAll = 0;
    char place[48] = {};
    int bars = 0, numbers = 0, drops = 0, balls = 0, arcs = 0;
    FoeBar bar[24];
    Number number[24];
    Drop drop[16];
    rules::V3 ball[12];
    Arc arc[4];
    char note[72] = {};
    float noteAge = 10.f;
    uint8_t noteRarity = 0;
    bool bag = false;                             // the bag is open: what he wears and carries
    int pick = 0;                                 // 0 .. Slot::Count - 1 worn, then the bag
    bool pad = false;                             // the last input came from the controller (which names the bar shows)
    rules::Hero hero;
    rules::Stats stats;
};
Hud GetHud();
// Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=night shows a sample of the play, nightbag the bag. 0: none.
int Preview();

} // namespace scit::night
