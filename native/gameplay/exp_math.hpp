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

// Ledge grab: 0 out of reach, 1 low enough to vault straight over, 2 hang and climb. `height` = ledge top
// above Santa's feet.
inline int LedgeKind(float height) {
    if (height < 0.9f || height > 2.1f) return 0;
    return height < 1.4f ? 1 : 2;
}

// Belly slide: acceleration along the slide direction (dx, dz, unit) on ground with normal (nx, ny, nz), or 0 on
// ground flatter than 12 degrees or when sliding across / up the slope.
inline float SlopeAccel(float nx, float ny, float nz, float dx, float dz, float gravity) {
    const float len = std::sqrt(nx * nx + ny * ny + nz * nz);
    if (len < 1e-5f) return 0.f;
    const float hx = nx / len, hz = nz / len;
    const float sinT = std::sqrt(hx * hx + hz * hz);
    if (sinT < 0.2079f) return 0.f;               // sin 12 degrees
    const float along = (hx * dx + hz * dz) / sinT;   // 1 = straight downhill
    return along > 0.3f ? gravity * sinT * along : 0.f;
}

// Wall run: moving (mx, mz) along a wall with horizontal normal (nx, nz) rather than into or away from it
// (within 35 degrees of the wall).
inline bool WallRunOk(float mx, float mz, float nx, float nz) {
    const float m = std::sqrt(mx * mx + mz * mz), n = std::sqrt(nx * nx + nz * nz);
    if (m < 1e-4f || n < 1e-4f) return false;
    return std::fabs((mx * nx + mz * nz) / (m * n)) < 0.5736f;   // sin 35 degrees
}

} // namespace scit::gameplay::exp
