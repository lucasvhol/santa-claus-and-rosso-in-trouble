#pragma once
// v45 "Movement: A / D sidestep", for mouse and keyboard: A and D step sideways, W and S run, the mouse or the left and right
// arrow keys turn Santa. The game has no sidestep, but it moves him along "forward turned by his yaw", worked out in two places
// (on the ground 0x4285C8, in the air 0x428446). Only that angle is shifted, so the run, the jumps, ice and the air control stay
// the game's own.
#include <cstdint>

namespace scit::gameplay::strafe {

// What the game is told and how its direction is turned (degrees, + = to his right). x: D - A, y: W - S.
struct Plan { bool on = false, forward = false, back = false; float turn = 0.f, travel = 0.f; };
inline Plan Make(int x, int y) {
    Plan p;
    if (!x) return p;
    p.on = true;
    p.forward = y >= 0;
    p.back = y < 0;                                   // backwards keeps the game's slower walk
    const float side = x > 0 ? 1.f : -1.f;
    p.travel = side * (y > 0 ? 45.f : y < 0 ? 135.f : 90.f);
    p.turn = p.back ? p.travel - side * 180.f : p.travel;
    return p;
}

void Install();                                       // hooks the two places
// Around the game's keyboard scheme: it doesn't see A and D, so they don't turn him.
void Before(uint8_t* keys);                           // the scheme's key table
void After(uint8_t* keys);
void Finish(uint32_t* out, bool can);                 // last word on what the game is told
bool Active();                                        // stepping sideways now
float Travel();                                       // the way he goes, degrees from his facing

} // namespace scit::gameplay::strafe
