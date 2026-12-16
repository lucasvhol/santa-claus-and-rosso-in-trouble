#pragma once
// v17.2 lock-on (Adventure only): LT / right mouse held keeps Santa facing one creature while the stick moves him
// around it. This file owns the target and the hint; analog_move turns Santa and the camera to Heading(), moves.cpp
// does the walking, dodges, guard and jump attack. Ported from the author's santa-patcher (v5.29-v5.33).
#include <cstdint>

#include "game/game_api.hpp"

namespace scit::gameplay::lock {

// Once per game update. `playing` = Santa can act; pad = the controller was used last (for the hint's button name).
void Input(bool held, bool playing, bool pad);
void Flick(float rightStickX);                // the next creature that way
void Step(void* controller);                  // inside Santa's controller move: picks targets (rays for the sight check)

bool Held();                                  // the button is held and counts
bool Picking();                               // pressed just now, no creature chosen yet
bool HasTarget(game::Vec3* at = nullptr, uint8_t** elem = nullptr);
float Heading(float fallback);                // degrees; `fallback` while nothing is locked onto

// Creatures the sack and the lock can reach. Adventure also counts the ones standing still or moving on fixed
// lines (behaviour 12 EnemyElevator), which the other modes leave alone.
bool IsTarget(const game::Element& e);
game::Vec3 AimPoint(const game::Element& e);

struct View {
    bool show = false;                        // a creature is locked onto
    bool preview = false;
    game::Vec3 head{};
    int left = 0, total = 0;                  // hits
    bool danger = false;                      // it is about to strike
    bool next = false;                        // v19.1: not locked yet, the creature a press would take
    bool ring = false;                        // a ring on the floor under it
    game::Vec3 foot{};
    float radius = 0.8f, age = 10.f;          // m; s since the lock (the ring closes in)
    float hint = 0.f;                         // "LT: lock on", 0..1
    bool pad = true;
};
View Get();
bool WantsCamera();

} // namespace scit::gameplay::lock
