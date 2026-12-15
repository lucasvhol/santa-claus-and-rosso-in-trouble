#pragma once
// v8 game modes (v17.1: + Adventure, see adventure.hpp) on the game's own levels: Present Hunt (the game), Creature Slayer, Hunt + Slay and Time
// Attack, each ranked S-D at the level's exit, with a best per level and mode in scit-records.ini.
// Game thread only (the frame update). Reads level elements and draws; it never changes the level.
#include <string>

namespace scit::core { struct ModConfig; }

namespace scit::gameplay::modes {

constexpr int kModeCount = 5;
const wchar_t* Name(int mode);
const wchar_t* Goal(int mode);
// Selecting a mode in the menu: Time Attack also applies the Speedrunner style once, Adventure its own.
void Select(core::ModConfig& c, int mode);

struct View {
    int mode = 0;
    bool active = false;        // in a level, in a mode with a HUD
    int presents_total = 0, presents_found = 0;
    int creatures_total = 0, creatures_defeated = 0;
    double time = 0.0, target = 0.0;   // Time Attack: running time and the level's target (s)
    // results (at the exit, until the level is left)
    bool results = false;
    int rank = -1;
    double result_time = 0.0;
    int best_rank = -1;
    double best_time = 0.0;
    bool new_best = false;
};

void Frame(const core::ModConfig& c, double dt);
View Get();
// v9: this level's run gets no rank or record (it was skipped).
void VoidRun();
// v13 co-op: Santa (feet) stands in one of this level's exits; exitPos = its centre.
bool AtExitNow(const float feet[3], float exitPos[3]);

} // namespace scit::gameplay::modes
