#pragma once
// v18 Team style: the small rules of the game side (unit-tested; no game access). Metres, seconds.
#include <algorithm>
#include <cmath>

namespace scit::gameplay::teamm {

constexpr float kBounce = 1.16f, kBounceHeld = 1.35f;   // x the jump's take-off speed: 1.35 and 1.8 times as high
constexpr float kGateMargin = 1.0f;                     // the closed exit stops Santa this far outside its trigger

// Santa comes down on the partner's head. (dx, dy, dz) = my feet - the partner's feet.
inline bool OnHead(float dx, float dy, float dz, float vy) {
    return vy < -0.5f && dx * dx + dz * dz < 0.75f * 0.75f && dy > 0.8f && dy < 2.2f;
}

// No step further in: takes the part toward the exit off a move. (ex, ez) = the exit from Santa, r = the stop.
inline void Gate(float ex, float ez, float r, float& dx, float& dz) {
    const float l = std::sqrt(ex * ex + ez * ez);
    if (l < 0.01f) return;
    const float ux = ex / l, uz = ez / l, in = dx * ux + dz * uz;
    if (in <= 0.f || l - in >= r) return;
    const float off = std::min(in, r - (l - in));
    dx -= ux * off;
    dz -= uz * off;
}

// One step toward the bubble's place.
inline void Toward(float x, float y, float z, float speed, float dt, float& dx, float& dy, float& dz) {
    const float l = std::sqrt(x * x + y * y + z * z), k = l > speed * dt ? speed * dt / l : 1.f;
    dx = x * k;
    dy = y * k;
    dz = z * k;
}

// The team's rank: from the presents, a step lower for each time both were down (0 = S .. 4 = D).
inline int Rank(int fromPresents, int falls) { return std::clamp(fromPresents + std::max(0, falls), 0, 4); }

} // namespace scit::gameplay::teamm
