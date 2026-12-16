#pragma once
// v17.2 lock-on: the rules (unit-tested; no game access). Ground plane x / z, metres, degrees; a heading h looks
// along (sin h, cos h), and its right is (cos h, -sin h): turning right raises it.
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace scit::gameplay::lockm {

constexpr float kDeg = 0.017453292f;
constexpr float kRange = 15.f, kKeepRange = 20.f;   // m to lock onto a creature, and to stay locked
constexpr float kConeCos = 0.342f;                  // 70 degrees to either side of the view's middle
constexpr float kSideSpeed = 0.75f;                 // x the run speed, sideways and backwards
constexpr float kGuardSpeed = 0.3f;

inline float Wrap(float a) { while (a > 180.f) a -= 360.f; while (a < -180.f) a += 360.f; return a; }

// Offsets from Santa's chest to each creature.
struct Cand { float dx, dy, dz; };
inline bool Reachable(const Cand& c, float range) {
    return c.dx * c.dx + c.dy * c.dy + c.dz * c.dz <= range * range && c.dy < 3.5f && c.dy > -4.f;
}
// The creatures that can be locked onto, best first: near, and near the middle of the view.
inline std::vector<int> Order(const std::vector<Cand>& list, float fx, float fz, float range = kRange, float coneCos = kConeCos) {
    std::vector<std::pair<float, int>> keyed;
    for (size_t i = 0; i < list.size(); ++i) {
        const Cand& c = list[i];
        if (!Reachable(c, range)) continue;
        const float hd = std::sqrt(c.dx * c.dx + c.dz * c.dz);
        const float dot = hd > 0.5f ? (c.dx * fx + c.dz * fz) / hd : 1.f;
        if (dot < coneCos) continue;
        keyed.push_back({ std::sqrt(hd * hd + c.dy * c.dy) * (1.f + 2.f * (1.f - dot)), int(i) });
    }
    std::sort(keyed.begin(), keyed.end());
    std::vector<int> out;
    for (const auto& k : keyed) out.push_back(k.second);
    return out;
}
// The next creature to the right (side 1) or left (-1) of where Santa faces; -1 = none.
inline int Next(const std::vector<Cand>& list, int current, float heading, int side) {
    int best = -1;
    float bestOff = 181.f;
    for (size_t i = 0; i < list.size(); ++i) {
        if (int(i) == current || !Reachable(list[i], kRange)) continue;
        const float off = Wrap(std::atan2(list[i].dx, list[i].dz) / kDeg - heading) * float(side);
        if (off > 1.f && off < bestOff) { bestOff = off; best = int(i); }
    }
    return best;
}

// v19.1: about to run into Santa: near, and coming closer by itself (m/s toward him), not while it is stunned.
inline bool Danger(float distance, float closing, bool stunned) { return !stunned && distance < 2.5f && closing > 0.3f; }

// The stick (world direction x tilt) seen from the heading: y toward the creature, x to Santa's right.
struct Local { float x = 0.f, y = 0.f; };
inline Local ToLocal(float sx, float sz, float heading) {
    const float s = std::sin(heading * kDeg), c = std::cos(heading * kDeg);
    return { sx * c - sz * s, sx * s + sz * c };
}
// 1 toward the creature, -1 away, 0 sideways or standing.
inline int Walk(const Local& l) {
    const float m = std::sqrt(l.x * l.x + l.y * l.y);
    return m < 0.2f || std::fabs(l.x) > std::fabs(l.y) ? 0 : l.y > 0.f ? 1 : -1;
}
// v18.1: the way he moves seen from where he faces, degrees, + = to his right.
inline float TravelAngle(const Local& v) { return std::atan2(v.x, v.y) / kDeg; }
// Which sidestep clip: 5 directions a side. Straight ahead and straight back (-1) keep the game's own walk. `now`
// (the clip playing, -1 = none) holds on a few degrees longer, so a stick on the border doesn't flicker.
constexpr float kSideAngles[5] = { 35.f, 62.f, 90.f, 118.f, 145.f };
inline int SideClip(float angle, int now) {
    const float a = std::fabs(angle), keep = now >= 0 ? 5.f : 0.f;
    if (a < 24.f - keep || a > 156.f + keep) return -1;
    int best = 0;
    for (int i = 1; i < 5; ++i) if (std::fabs(a - kSideAngles[i]) < std::fabs(a - kSideAngles[best])) best = i;
    const int side = angle < 0.f ? 0 : 5;
    if (now >= side && now < side + 5 && std::fabs(a - kSideAngles[now - side]) < std::fabs(a - kSideAngles[best]) + 2.f * keep) return now;
    return side + best;
}
// What a jump press does while locked: 0 the game's own jump, 1 hop left, 2 hop right, 3 backflip.
inline int Dodge(const Local& l) {
    if (std::sqrt(l.x * l.x + l.y * l.y) < 0.4f) return 0;
    if (std::fabs(l.x) > std::fabs(l.y)) return l.x < 0.f ? 1 : 2;
    return l.y < 0.f ? 3 : 0;
}
// Santa's walking velocity while locked. (tx, tz) = the way to the creature ((0, 0) = none), circle = the distance
// kept while stepping sideways (a straight sidestep would spiral outward); 0 = not circling yet.
inline void Velocity(float sx, float sz, const Local& l, float run, float tx, float tz, float& circle, float& vx, float& vz) {
    const float mag = std::sqrt(sx * sx + sz * sz);
    vx = vz = 0.f;
    if (mag < 0.2f) { circle = 0.f; return; }
    const float speed = run * (Walk(l) == 1 ? 1.f : kSideSpeed) * std::min(1.f, mag);
    vx = sx / mag * speed;
    vz = sz / mag * speed;
    const float dist = std::sqrt(tx * tx + tz * tz);
    if (dist < 0.5f || std::fabs(l.x) <= std::fabs(l.y)) { circle = 0.f; return; }
    if (circle <= 0.f) circle = dist;
    const float pull = std::clamp((dist - circle) * 4.f, -2.f, 2.f);
    vx += tx / dist * pull;
    vz += tz / dist * pull;
}

// How far a dodge may carry Santa: the whole reach, half of it, or not at all (a hop on the spot). floorAt(m) =
// there is floor m metres along the way; checked at the landing point and a little past it.
template <class F> float SafeReach(float reach, F&& floorAt) {
    for (float r : { reach, reach * 0.5f })
        if (floorAt(r) && floorAt(r + 0.4f)) return r;
    return 0.f;
}

// The sack held up stops what comes from within 60 degrees of the front ((dx, dz) = from Santa to it).
inline bool Blocks(float fx, float fz, float dx, float dz) {
    const float l = std::sqrt(dx * dx + dz * dz);
    return l < 0.1f || (dx * fx + dz * fz) / l > 0.5f;
}

// Dodges: a quick arc with its own gravity (the game's, 9.2, floats for this).
constexpr float kDodgeGravity = 18.f;
struct DodgeArc { float up, reach; };                       // take-off m/s, metres
inline DodgeArc ArcOf(int kind) { return kind == 3 ? DodgeArc{ 6.2f, 2.4f } : DodgeArc{ 3.7f, 2.3f }; }
inline float ArcTime(const DodgeArc& a) { return 2.f * a.up / kDodgeGravity; }

} // namespace scit::gameplay::lockm
