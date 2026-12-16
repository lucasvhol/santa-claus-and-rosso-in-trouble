#pragma once
// v20 creatures that fight back: the decisions (unit-tested; no game access). Ported from the author's santa-patcher.
// A creature that leaves its path walks from one checked point to the next (floor below, no wall between, near its own
// path), remembers the way and goes back along it. Ground plane x / z, metres, seconds.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace scit::gameplay::brain {

struct V { float x = 0.f, y = 0.f, z = 0.f; };
inline V Add(V a, V d, float k) { return { a.x + d.x * k, a.y + d.y * k, a.z + d.z * k }; }
inline float HDist(V a, V b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z)); }
inline V HDir(V from, V to) {
    const float l = HDist(from, to);
    return l > 1e-4f ? V{ (to.x - from.x) / l, 0.f, (to.z - from.z) / l } : V{ 0.f, 0.f, 1.f };
}
// Ground distance from p to the segment a-b.
inline float SegDist(V p, V a, V b) {
    const float bx = b.x - a.x, bz = b.z - a.z, l2 = bx * bx + bz * bz;
    const float t = l2 > 1e-6f ? std::clamp(((p.x - a.x) * bx + (p.z - a.z) * bz) / l2, 0.f, 1.f) : 0.f;
    return HDist(p, { a.x + bx * t, 0.f, a.z + bz * t });
}
// The game's yaw for walking along d.
inline float Yaw(V d) {
    const float y = 180.f - std::atan2(d.x, d.z) * 57.29578f;
    return y < 0.f ? y + 360.f : y >= 360.f ? y - 360.f : y;
}

constexpr float kAlert = 0.4f, kWindup = 0.5f, kAim = 0.3f, kLunge = 0.4f, kRecover = 0.7f;
constexpr float kLungeLen = 1.5f;
constexpr float kHitStagger = 0.9f, kParryStagger = 1.2f;
constexpr float kStep = 0.7f;                // m up or down between two points
constexpr float kRest = 3.f;                 // s on its own path before it looks again

// 1.4x its walk; the slow ones at least a threat, the fast ones no faster than they are.
inline float ChaseSpeed(float walk) { return std::max(std::clamp(walk * 1.4f, 2.5f, 5.f), walk); }
inline float LungeSpeed(float walk) { return std::clamp(ChaseSpeed(walk), 4.8f, 8.f); }
inline float SightOf(int setting) { return setting == 0 ? 6.f : setting == 2 ? 13.f : 9.f; }

// Hits a creature takes in Adventure, by its id in elements.txt; everywhere else 1. `extra` = the Toughness setting.
inline int Hits(uint32_t id, bool adventure, int extra) {
    int n = 1;
    if (adventure) {
        switch (id) {
        case 367: n = 6; break;                                        // the big troll
        case 13: case 14: case 15: case 400: n = 4; break;             // polar bears
        case 2: case 366: case 397: case 399: case 20: n = 3; break;   // trolls, little yeti
        default: n = 2;
        }
    }
    return n + std::clamp(extra, 0, 2);
}
// The ones that can leave their path: on foot, on the ground.
inline bool Walker(uint32_t id) {
    switch (id) {
    case 1: case 2: case 366: case 367: case 20: case 11: case 13: case 14: case 15: case 400: return true;
    default: return false;
    }
}

struct Rules {
    bool on = true;
    float sight = 9.f;
    int attackers = 1;                       // at once; 0 = all
    float Leash() const { return std::max(6.f, sight - 4.f); }   // m around its own path
};

enum class St : uint8_t { Patrol, Alert, Chase, Windup, Lunge, Recover, Stagger, Return };
enum class Cue : uint8_t { None, Notice, Warn, GaveUp, Home };

struct Body {
    St st = St::Patrol;
    float t = 0.f;
    V pos;
    bool engaged = false;                    // off its own walk, which is kept here
    V prev, target;
    float speed = 0.f;
    static constexpr int kCrumbs = 24;
    V crumbs[kCrumbs];
    int nCrumbs = 0;
    bool floorKnown = false, noFloor = false;
    float floorOff = 0.f;                    // its height above the floor
    bool hasWant = false, probed = false, wantOk = false;   // the next point, and what the rays said
    V want;
    bool going = false;
    V go;
    bool los = false;
    float unseen = 0.f, blocked = 0.f, rest = 0.f;
    bool token = false;                      // one of the attackers
    V lungeTo;
    float staggerLen = 0.f, push = 0.f, knockT = 0.f;
    bool knocking = false;
    V knockFrom, knockTo, away;
};

// What the game is told this frame. Drive: previous point = where it stands, so it walks straight at the target.
struct Out {
    bool drive = false;
    V target;
    float speed = 0.f, yaw = 0.f;
    float rate = 1.f;                        // x its walking animation
    bool place = false;                      // put it at `at`
    V at;
    bool restore = false;                    // give it its own walk back (Body::prev, target, speed)
    Cue cue = Cue::None;
};

inline bool Harmless(const Body& b) { return b.st == St::Stagger || b.st == St::Recover; }
inline bool Danger(const Body& b) { return b.st == St::Windup || b.st == St::Lunge; }

inline void Set(Body& b, St st, int& active) {
    const bool fights = st == St::Chase || st == St::Windup || st == St::Lunge;
    if (b.token && !fights) { b.token = false; --active; }
    b.st = st;
    b.t = 0.f;
    b.hasWant = b.going = b.knocking = false;
    b.blocked = 0.f;
}
inline void Want(Body& b, V p) { b.want = p; b.hasWant = true; b.probed = false; }
inline void Crumb(Body& b) {
    if (b.nCrumbs > 0 && HDist(b.crumbs[b.nCrumbs - 1], b.pos) < 1.f) return;
    if (b.nCrumbs == Body::kCrumbs) {        // thin out, the first one stays
        int k = 1;
        for (int i = 2; i < Body::kCrumbs; i += 2) b.crumbs[k++] = b.crumbs[i];
        b.nCrumbs = k;
    }
    b.crumbs[b.nCrumbs++] = b.pos;
}
// Leaves its walk (`prev`, `target` and `speed` as the game has them now).
inline bool Engage(Body& b, V prev, V target, float speed) {
    if (b.engaged) return true;
    if (!b.floorKnown || b.noFloor) return false;
    b.prev = prev;
    b.target = target;
    b.speed = speed;
    b.engaged = true;
    b.nCrumbs = 0;
    Crumb(b);
    return true;
}
// At once back where it left its path (Santa died).
inline Out Home(Body& b, int& active) {
    Out o;
    if (b.engaged) {
        o.place = o.restore = true;
        o.at = b.crumbs[0];
        b.pos = o.at;
        b.engaged = false;
    }
    Set(b, St::Patrol, active);
    b.rest = kRest;
    return o;
}
// A hit it survived (or a parry). The caller has engaged it.
inline void Stagger(Body& b, V santa, float seconds, float push, int& active) {
    Set(b, St::Stagger, active);
    b.away = HDir(santa, b.pos);
    b.staggerLen = seconds;
    b.push = push;
}

// One frame. `reach` = the distance at which touching it hurts; `walk` = its own walking speed; prev / target / speed =
// the game's values now (used when it leaves its path); `active` = how many attack at the moment.
inline Out Tick(Body& b, const Rules& r, V santa, float reach, float walk, V prev, V target, float speed, int& active, float dt) {
    Out o;
    b.t += dt;
    b.rest = std::max(0.f, b.rest - dt);
    b.unseen = b.los ? 0.f : b.unseen + dt;
    const V to = HDir(b.pos, santa);
    const float d = HDist(b.pos, santa), dy = std::fabs(santa.y - b.pos.y);
    const auto hold = [&](V dir, float rate) {   // stands, with the target ahead so it never "arrives"
        o.drive = true;
        o.target = Add(b.pos, dir, 0.6f);
        o.speed = 0.f;
        o.yaw = Yaw(dir);
        o.rate = rate;
    };
    const auto walkTo = [&](V p, float v) {
        if (HDist(b.pos, p) < 0.05f) { hold(to, 0.5f); return; }
        o.drive = true;
        o.target = p;
        o.speed = v;
        o.yaw = Yaw(HDir(b.pos, p));
        o.rate = std::min(2.f, v / std::max(walk, 0.5f));
    };
    const auto onLeash = [&](V p) { return SegDist(p, b.prev, b.target) <= r.Leash(); };

    if (!r.on && b.engaged && b.st != St::Return) Set(b, St::Return, active);
    switch (b.st) {
    case St::Patrol: {
        if (!r.on || b.rest > 0.f || !b.floorKnown || b.noFloor || !b.los || d > r.sight || dy > 2.5f) break;
        const V facing = HDir(prev, target);
        const bool sees = HDist(prev, target) < 0.05f || facing.x * to.x + facing.z * to.z > 0.5f || d < reach + 1.f;
        if (!sees || SegDist(santa, prev, target) > r.Leash() + 2.f || !Engage(b, prev, target, speed)) break;
        Set(b, St::Alert, active);
        hold(to, 0.5f);
        o.cue = Cue::Notice;
        break;
    }
    case St::Alert:
        hold(to, 0.5f);
        if (b.t >= kAlert) Set(b, St::Chase, active);
        break;
    case St::Chase: {
        Crumb(b);
        if (SegDist(santa, b.prev, b.target) > r.Leash() + 3.f || b.unseen > 3.f || b.blocked > 2.5f) {
            Set(b, St::Return, active);
            hold(to, 0.5f);
            o.cue = Cue::GaveUp;
            break;
        }
        // A turn is taken from further out than where the others wait, or a lone one would wait for ever.
        if (!b.token && d < reach + 2.6f && (r.attackers <= 0 || active < r.attackers)) { b.token = true; ++active; }
        else if (b.token && d > reach + 4.f) { b.token = false; --active; }
        if (b.token && d < reach + 0.9f && dy < 1.5f) {
            Set(b, St::Windup, active);
            hold(to, 2.2f);
            o.cue = Cue::Warn;
            break;
        }
        if (b.hasWant && b.probed) {
            b.hasWant = false;
            b.going = b.wantOk;
            if (b.wantOk) { b.go = b.want; b.blocked = 0.f; }
        }
        const float step = std::min(1.5f, d - (b.token ? reach + 0.5f : reach + 2.f));
        if (step < 0.25f) { b.hasWant = b.going = false; b.blocked = 0.f; hold(to, 0.5f); break; }
        const V p = Add(b.pos, to, step);
        if (!onLeash(p)) b.going = false;
        else if (!b.hasWant) Want(b, p);
        if (b.going) walkTo(b.go, ChaseSpeed(walk));
        else { b.blocked += dt; hold(to, 0.5f); }
        break;
    }
    case St::Windup: {
        if (b.t < kAim) { hold(to, 2.2f); break; }
        if (!b.hasWant) {                    // from here the direction is fixed: step aside
            b.lungeTo = Add(b.pos, to, kLungeLen);
            Want(b, b.lungeTo);
        }
        hold(HDir(b.pos, b.lungeTo), 2.2f);
        if (b.t < kWindup) break;
        const bool ok = b.probed && b.wantOk && onLeash(b.want);
        const V go = b.want;
        Set(b, ok ? St::Lunge : St::Recover, active);
        if (ok) { b.go = go; walkTo(b.go, LungeSpeed(walk)); }
        break;
    }
    case St::Lunge:
        walkTo(b.go, LungeSpeed(walk));
        if (b.t >= kLunge || HDist(b.pos, b.go) < 0.1f) { Set(b, St::Recover, active); hold(to, 0.3f); }
        break;
    case St::Recover:
        hold(to, 0.3f);
        if (b.t >= kRecover) Set(b, St::Chase, active);
        break;
    case St::Stagger:
        if (b.push > 0.f) {
            const V p = Add(b.pos, b.away, b.push);
            b.push = 0.f;
            if (onLeash(p)) Want(b, p);
        } else if (b.hasWant && b.probed) {
            b.hasWant = false;
            if (b.wantOk) { b.knocking = true; b.knockT = 0.f; b.knockFrom = b.pos; b.knockTo = b.want; }
        }
        if (b.knocking) {
            b.knockT = std::min(1.f, b.knockT + dt / 0.15f);
            o.place = true;
            o.at = { b.knockFrom.x + (b.knockTo.x - b.knockFrom.x) * b.knockT, b.knockFrom.y + (b.knockTo.y - b.knockFrom.y) * b.knockT,
                     b.knockFrom.z + (b.knockTo.z - b.knockFrom.z) * b.knockT };
            b.pos = o.at;
            b.knocking = b.knockT < 1.f;
        }
        hold({ -b.away.x, 0.f, -b.away.z }, 0.02f);
        if (b.t >= b.staggerLen) Set(b, r.on ? St::Chase : St::Return, active);
        break;
    case St::Return: {
        while (b.nCrumbs > 1 && HDist(b.pos, b.crumbs[b.nCrumbs - 1]) < 0.35f) --b.nCrumbs;
        const V c = b.crumbs[b.nCrumbs - 1];
        if ((b.nCrumbs == 1 && HDist(b.pos, c) < walk * dt + 0.05f) || b.t > 20.f) {
            o = Home(b, active);
            o.cue = Cue::Home;
            break;
        }
        walkTo(b.nCrumbs == 1 ? c : Add(c, HDir(b.pos, c), 0.5f), walk);
        break;
    }
    }
    return o;
}

// The rays it needs now. ray(from, unit direction, length, distance) = 1 hit, 0 nothing, -1 can't ask. True = it used some.
template <class Ray> bool Probe(Body& b, V santa, float sight, Ray&& ray) {
    const float d = HDist(b.pos, santa);
    bool used = false;
    float hit = 0.f;
    const V down{ 0.f, -1.f, 0.f };
    if (!b.floorKnown && !b.noFloor && d < sight + 5.f) {
        used = true;
        const int r = ray(V{ b.pos.x, b.pos.y + 1.f, b.pos.z }, down, 2.5f, hit);
        if (r == 1) { b.floorOff = hit - 1.f; b.floorKnown = true; }
        if (r == 0 || (r == 1 && std::fabs(b.floorOff) > 0.6f)) b.noFloor = true;   // in the air, or on something that moves
    }
    if (b.noFloor || !b.floorKnown) return used;
    if (b.st != St::Patrol || d < sight + 1.f) {
        used = true;
        const V from{ b.pos.x, b.pos.y + 1.f, b.pos.z };
        const float dx = santa.x - from.x, dy = santa.y + 0.9f - from.y, dz = santa.z - from.z, l = std::sqrt(dx * dx + dy * dy + dz * dz);
        const int r = l > 0.1f ? ray(from, V{ dx / l, dy / l, dz / l }, l, hit) : 0;
        b.los = r == 0 || (r == 1 && hit >= l - 0.3f);
    } else b.los = false;
    if (b.hasWant && !b.probed) {
        used = true;
        b.probed = true;
        b.wantOk = false;
        const V dir = HDir(b.pos, b.want);
        const float l = HDist(b.pos, b.want);
        float ground = b.pos.y - b.floorOff;
        const float start = ground;
        for (float part : { 0.34f, 0.67f, 1.f }) {   // the floor along the way too: no gaps
            const V at = Add(b.pos, dir, l * part);
            if (ray(V{ at.x, ground + 1.2f, at.z }, down, 1.2f + kStep + 0.3f, hit) != 1) return true;
            const float y = ground + 1.2f - hit;
            if (std::fabs(y - ground) > kStep) return true;
            ground = y;
        }
        if (l > 0.05f && ray(V{ b.pos.x, start + 0.9f, b.pos.z }, dir, l + 0.4f, hit) != 0) return true;   // a wall
        b.wantOk = true;
        b.want.y = ground + b.floorOff;
    }
    return used;
}

} // namespace scit::gameplay::brain
