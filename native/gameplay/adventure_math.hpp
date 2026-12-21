#pragma once
// v17.1: the rules of the Adventure mode, the present combo and the pit rescue (unit-tested; no game access).
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace scit::gameplay::adv {

constexpr int kStartHearts = 3, kMaxHearts = 6, kPiecesPerHeart = 4;
constexpr double kProtect = 1.2;       // s without harm after a hit
constexpr double kStun = 0.8;          // s a creature that was hit can't hurt Santa
constexpr float kAimRange = 5.f;       // m (v19.3: was 3.5)
constexpr float kAimCos = 0.342f;      // 70 degrees to either side
constexpr float kAimStop = 1.6f;       // m in front of the creature where the step ends
constexpr float kAimStep = 3.f;        // m, the longest step
constexpr float kLungeSpeed = 14.f;    // m/s
constexpr float kDiveStop = 1.2f;      // m, the jump attack

// v19.3: the sack. Swings: 1 and 2 left and right, 3 the spin in the air, 4 the wide last one, 5 the jump attack.
constexpr float kSwingLen = 0.40f;     // s
constexpr float kSwingCut = 0.62f;     // of it: from here the next swing or a jump takes over
constexpr double kHitStop = 0.05;      // s he holds still on contact
constexpr float kPush = 0.8f, kPushTime = 0.15f;   // m, s: a creature that stays up
inline float Reach(int swing, bool adventure) {
    if (!adventure) return swing >= 4 ? 2.4f : 1.8f;
    return swing == 4 ? 3.2f : swing == 3 ? 2.8f : swing == 5 ? 2.4f : 2.6f;
}
inline double HitFrom(int swing) { return swing >= 3 ? 0.08 : 0.10; }
inline double HitTo(int swing) { return swing >= 3 ? 0.40 : 0.25; }
// Accept the next tap from first contact, including during hit stop.
// The cut point and attack speed are unchanged.
inline bool QueueSwing(int kind, bool wide, bool adventure, double time, float length) {
    if (kind != 1 && !(kind == 2 && wide)) return false;
    return adventure ? time >= .085 : time > .35*length;
}
inline float StepTo(float distance) { return std::clamp(distance - kAimStop, 0.f, kAimStep); }
// Time into a swing, without the moment he held still (hit < 0: nothing hit yet).
inline double SwingTime(double now, double start, double hit) {
    return now - start - (hit < 0.0 ? 0.0 : std::clamp(now - hit, 0.0, kHitStop));
}
// A creature walks from waypoint a to b and picks the next one on arrival, so it is only ever pushed along that line
// and never onto either end. Metres along a -> b for a push of `by` towards (dx, dz); 0 = it isn't walking there.
inline float PushAlong(float px, float pz, float ax, float az, float bx, float bz, float dx, float dz, float by) {
    const float lx = bx - ax, lz = bz - az, l = std::sqrt(lx * lx + lz * lz);
    if (!(l > 0.5f) || l > 200.f) return 0.f;
    const float ux = lx / l, uz = lz / l, at = (px - ax) * ux + (pz - az) * uz, side = (px - ax) * uz - (pz - az) * ux, c = dx * ux + dz * uz;
    if (std::fabs(side) > 0.3f || std::fabs(c) < 0.3f || at < 0.1f || at > l - 0.1f) return 0.f;
    return std::clamp(at + (c > 0.f ? by : -by), 0.1f, l - 0.1f) - at;
}

// v19.1: the dash is a short dodge (the other modes keep theirs), holding the button goes on as a sprint.
// v19.4: the game takes A, B, LB and RB as jump (its table at 0x6901F8). The ones a move of the mod is on are kept
// from it, or every dash would be a jump as well. A always jumps. (XInput bits.)
inline uint16_t HiddenJumpButtons(bool dash, bool pound, bool finder) {
    return uint16_t((dash ? 0x0200 : 0) | (pound ? 0x2000 : 0) | (finder ? 0x0100 : 0));
}

constexpr float kDashDist = 3.f;       // m, on the ground and in the air
constexpr float kDashSafe = 0.2f;      // s of it nothing hurts him
constexpr float kDashWait = 0.5f;      // s before the next
constexpr float kDashWaitNightmare = 0.9f;   // v39
constexpr float kSprint = 1.35f;       // x the run speed
// v23: the dash that stays on the ground: a fast start that eases into the sprint. `end` = the sprint's speed as a share
// of the dash's, `part` = 0 .. 1 of its time.
constexpr float kGlideDist = 3.6f, kGlideFrom = 0.25f;
inline float GlideShare(float part, float end) { return 1.f - (1.f - end) * std::clamp((part - kGlideFrom) / (1.f - kGlideFrom), 0.f, 1.f); }
inline float GlideTime(float speed, float end) { return kGlideDist / std::max(1.f, speed * (1.f - (1.f - end) * 0.5f * (1.f - kGlideFrom))); }
inline float DashTime(float speed) { return kDashDist / std::max(1.f, speed); }
inline bool DashSafe(float time) { return time < kDashSafe; }
// v19.2: a ground dash leaves the floor by a jump, or after a moment without it: at this speed the contact is
// often missed for a single step, which used to end nearly every dash at once.
struct DashFloor {
    float off = 0.f;                   // s without contact
    bool Left(bool contact, float vy, float dt) {
        off = contact ? 0.f : off + dt;
        return !contact && (vy > 2.f || off > 0.1f);
    }
};
struct Sprint {
    bool on = false;
    float k = 1.f;                     // x the run speed now
    void Start() { on = true; k = kSprint; }
    void Stop() { on = false; }
    // In the air the speed stays as it was at the jump, also with the button let go.
    void Step(bool held, bool moving, bool airborne, float dt) {
        if (!held) on = false;
        if (airborne && moving) return;
        const float want = on && moving ? kSprint : 1.f, by = dt * (kSprint - 1.f) / (moving ? (want>k?.16f:.145f) : .105f);
        k = k < want ? std::min(want, k + by) : std::max(want, k - by);
    }
};

// v37: how a hit throws Santa back. setting: 0 as before (stops at an edge), 1 off ledges too, 2 far.
struct Knock { float speed, time, up; bool edges; float Reach() const { return speed * time; } };
inline Knock KnockOf(int setting, bool charge) {
    Knock k = setting <= 0 ? Knock{ 7.f, 0.22f, 3.5f, false } : setting == 1 ? Knock{ 8.f, 0.32f, 4.f, true } : Knock{ 10.f, 0.42f, 5.f, true };
    if (setting > 0 && charge) k.speed *= 1.25f;
    return k;
}

// v49: what jumping on a creature counts. again = the same one, without landing in between.
inline int HeadDamage(bool pound, bool again, bool nightmare) { return (pound ? 3 : 2) - (again || nightmare ? 1 : 0); }

struct Hearts {
    int now = kStartHearts, max = kStartHearts, pieces = 0;
    // A hit: true = survived (a heart less). On the last heart false: the game's own death happens.
    bool Hurt(int by = 1) {
        if (now <= by) { now = 0; return false; }
        now -= by;
        return true;
    }
    bool Heal() { if (now >= max) return false; ++now; return true; }
    void Refill() { now = max; }
    // A heart piece: true = it completed a new heart (which also fills up all of them).
    bool AddPiece() {
        if (max >= kMaxHearts) return false;
        if (++pieces < kPiecesPerHeart) return false;
        pieces = 0;
        ++max;
        now = max;
        return true;
    }
};

// A defeated creature leaves a heart about one time in four.
inline bool DropsHeart(uint32_t& seed) {
    seed = seed * 1664525u + 1013904223u;
    return ((seed >> 16) & 3u) == 0;
}

// On the last heart only, cap the dry streak. Full health and Nightmare
// never bank credit for the next encounter.
struct Recovery {
    int misses = 0;
    bool Award(bool rolled, int health, bool adventure) {
        if (!adventure || health != 1 || rolled) {
            misses = 0;
            return rolled && health > 0;
        }
        if (++misses < 4) return false;
        misses = 0;
        return true;
    }
};

// Soft aim: the creature a swing turns to (offsets from Santa on the ground plane, his facing a unit vector);
// near and straight ahead wins. -1 = none.
struct Target { float dx, dy, dz; bool attacking = false; };
inline int PickTarget(const std::vector<Target>& list, float fx, float fz) {
    int best = -1;
    float bestScore = 1e30f;
    for (size_t i = 0; i < list.size(); ++i) {
        const Target& t = list[i];
        const float d = std::sqrt(t.dx * t.dx + t.dz * t.dz);
        if (d > kAimRange || std::fabs(t.dy) > 1.5f) continue;
        const float c = d > 0.05f ? (t.dx * fx + t.dz * fz) / d : 1.f;
        if (c < kAimCos) continue;
        const float score = d + (1.f - c) * 3.f - (t.attacking && d <= 3.5f ? 1.3f : 0.f);
        if (score < bestScore) { bestScore = score; best = int(i); }
    }
    return best;
}

// Present combo: presents within kComboWindow of each other.
constexpr double kComboWindow = 2.5;
struct Combo {
    int count = 0;
    double last = -100.0;
    void Add(int n, double now) {
        if (n <= 0) return;
        count = now - last <= kComboWindow ? count + n : n;
        last = now;
    }
    bool Running(double now) const { return count >= 2 && now - last <= kComboWindow; }
};
inline const char* ComboCall(int n) {
    return n >= 10 ? "HO HO HO!" : n >= 7 ? "Merry!" : n >= 5 ? "Jolly!" : n >= 3 ? "Nice!" : "";
}
// The jingle climbs the major scale, one step per present, up to an octave.
inline float ComboPitch(int n) {
    static const int scale[] = { 0, 2, 4, 5, 7, 9, 11, 12 };
    return std::pow(2.f, float(scale[size_t(std::clamp(n - 1, 0, 7))]) / 12.f);
}

// Pit rescue: after three rescues within 5 s the fall is let through (a safe spot that isn't).
struct RescueGuard {
    double at[3] = { -100.0, -100.0, -100.0 };
    bool Allow(double now) {
        if (now - at[0] < 5.0) return false;   // the third last one
        at[0] = at[1]; at[1] = at[2]; at[2] = now;
        return true;
    }
};
// Falling at vy (m/s, negative), how far above the kill height to catch Santa: three frames at 60 fps.
inline float CatchMargin(float vy) { return std::clamp(0.2f - vy * 0.05f, 0.3f, 2.f); }

} // namespace scit::gameplay::adv
