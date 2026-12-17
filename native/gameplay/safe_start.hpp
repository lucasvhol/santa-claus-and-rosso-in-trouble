#pragma once
// v40: a moment without creatures after a level start, a respawn and checkpoint travel. Santa is dropped in from above
// and the camera may still show his front: until he has landed and it is behind him (or he walks off himself) nobody
// can see what comes, so the time only runs from then.
#include <cmath>

namespace scit::gameplay {

struct SafeStart {
    static constexpr float kTime = 1.5f;       // s from then
    static constexpr float kLongest = 8.f;     // s in all, whatever happens
    static constexpr float kWalked = 0.7f;     // m: he is on his way
    float left = 0.f, total = 0.f, x = 0.f, z = 0.f;
    bool landed = false, walked = false;
    void Begin(float atX, float atZ) { *this = {}; left = kTime; x = atX; z = atZ; }
    void End() { left = 0.f; }
    bool On() const { return left > 0.f; }
    bool Opening(bool front) const { return !landed || (front && !walked); }
    void Tick(float dt, float atX, float atZ, bool air, bool front) {
        if (!On()) return;
        total += dt;
        if (!air && total > 0.1f) landed = true;       // the first steps after the start can still say "on the ground"
        if (landed && std::hypot(atX - x, atZ - z) > kWalked) walked = true;
        if (!landed) { x = atX; z = atZ; }
        if (!Opening(front)) left -= dt;
        if (total >= kLongest) End();
    }
};
// The camera's eye is on the side Santa looks to. yaw: degrees, forward = (sin, cos).
inline bool SeesFront(float eyeX, float eyeZ, float x, float z, float yaw) {
    const float dx = eyeX - x, dz = eyeZ - z, l = std::hypot(dx, dz), a = yaw * 0.0174533f;
    return l > 0.3f && (dx * std::sin(a) + dz * std::cos(a)) / l > -0.3f;
}

} // namespace scit::gameplay
