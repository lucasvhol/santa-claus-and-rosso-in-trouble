#pragma once
// Pure helpers of the experimental moves (unit-tested; no game access).
#include <algorithm>
#include <cmath>

namespace scit::gameplay::exp {

constexpr float kHopWindow = 0.12f;      // s on the ground that still counts as a hop
constexpr float kHopGain = 1.08f;        // build speed: per hop
constexpr float kHopBuildCap = 1.6f;     // build speed: x the run speed
constexpr float kHopKeepCap = 2.2f;      // never more than the dash speed

// Speed carried into the air by a hop. mode 1 keeps the landing speed, 2 builds on it.
inline float NextHopSpeed(int mode, float landed, float run) {
    if (landed <= 0.f || run <= 0.f) return 0.f;
    const float kept = std::min(landed, kHopKeepCap * run);
    if (mode != 2) return kept;
    const float built = std::min(std::max(landed, run) * kHopGain, kHopBuildCap * run);
    return std::max(built, kept);
}

// Direction away from a wall Santa ran into: against the attempted displacement, or against his facing when
// he was barely moving. Returns false if neither gives a direction.
inline bool WallAway(float dx, float dz, float fx, float fz, float& nx, float& nz) {
    float len = std::sqrt(dx * dx + dz * dz);
    if (len > 1e-4f) { nx = -dx / len; nz = -dz / len; return true; }
    len = std::sqrt(fx * fx + fz * fz);
    if (len > 1e-4f) { nx = -fx / len; nz = -fz / len; return true; }
    return false;
}

// Santa's yaw (degrees) that faces along (x, z): forward = (sin yaw, cos yaw).
inline float YawFacing(float x, float z) { return std::atan2(x, z) * 57.29578f; }

// Low gravity: the vertical velocity to add this step to make gravity k times the game's.
inline float LowGravityLift(int mode, float gravity, float dt) {
    const float k = mode == 1 ? 0.6f : mode == 2 ? 0.8f : 1.f;
    return (1.f - k) * gravity * dt;
}

} // namespace scit::gameplay::exp
