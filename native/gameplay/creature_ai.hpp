#pragma once
// v20: creatures that notice Santa, chase him and strike after a warning, and how fast all creatures are. The
// decisions are in creature_brain.hpp. Game thread only. Off in online co-op: both players must see the same.
#include <cstdint>

namespace scit::gameplay::creature_ai {

void Frame(bool newLevel, bool paused, double dt);   // from modes::Frame, in a level
void Leave();                                        // not in a level
void Probe(void* controller);                        // inside Santa's controller move: the only place for rays

bool Managed(uint8_t* elem);                         // off its own path right now
bool Harmless(uint8_t* elem);                        // staggered, or open after a strike
bool Danger(uint8_t* elem);                          // about to strike, or striking
bool Hit(uint8_t* elem);                             // survived a hit: staggers. False = not a walker
bool Parry(uint8_t* elem);                           // guarded against its strike
void HurtSanta(uint8_t* elem);                       // it backs off for a moment

} // namespace scit::gameplay::creature_ai
