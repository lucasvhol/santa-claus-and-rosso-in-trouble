#pragma once
// v42: Santa on moving platforms (swings, movers, rotating trunks): drawn at his place on the platform as it is drawn, and
// the numbers PhysX carries him by. See ride_math.hpp and docs/ENGINE_NOTES.md "Moving boards". Game thread only.
#include "gameplay/ride_math.hpp"

namespace scit::gameplay::ride {

void Install();
bool ActorFrame(void* actor, Frame& out);               // a rigid actor's pose in the physics now
struct Carry { bool known = false, sideways = false; V3 delta; };
// What PhysX is about to carry the controller by in its next move. shape / actor: what getState says he stands on.
Carry NextCarry(void* controller, void* shape, void* actor);
void AfterStep(void* controller, void* actor);          // after Santa's move; actor = the platform he rides, or null
bool Active();                                          // he is drawn elsewhere than he really is
V3 Offset();                                            // the drawn place - the real one

} // namespace scit::gameplay::ride
