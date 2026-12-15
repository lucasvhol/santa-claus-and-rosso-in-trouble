// See lock_on.hpp.
#include "gameplay/lock_on.hpp"

#include "diagnostics/logger.hpp"
#include "game/scene_ray.hpp"
#include "gameplay/adventure.hpp"
#include "gameplay/analog_move.hpp"
#include "gameplay/lock_math.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <vector>

namespace scit::gameplay::lock {
namespace {

int g_logs = 0;
void Log(const char* fmt, ...) {
    if (++g_logs > 60) return;
    char b[160];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "lock", "%s", b);
}
double Now() { return double(GetTickCount64()) / 1000.0; }

bool g_held = false, g_pick = false, g_flickHeld = false, g_pad = true;
int g_flick = 0;
uint8_t* g_elem = nullptr;
game::Vec3 g_at{}, g_head{};
float g_heading = 0.f;
// The hint: a creature within 8 m while nothing was ever locked onto in this session; three times, 4 s each.
bool g_everLocked = false, g_close = false, g_closePrev = false;
int g_hints = 0;
double g_hintAt = -100.0;
uint32_t g_scan = 0;

struct Found { uint8_t* elem; game::Vec3 aim; };
void Collect(const game::Vec3& feet, std::vector<Found>& found, std::vector<lockm::Cand>& cands) {
    game::ForEachElement([&](const game::Element& e) {
        if (!IsTarget(e)) return true;
        const game::Vec3 a = AimPoint(e);
        const lockm::Cand c{ a.x - feet.x, a.y - (feet.y + 0.8f), a.z - feet.z };
        if (!lockm::Reachable(c, lockm::kKeepRange)) return true;
        found.push_back({ e.elem, a });
        cands.push_back(c);
        return true;
    });
}
void Follow(const game::Vec3& feet, const game::Element& e) {
    g_at = AimPoint(e);
    float r = 0.8f;
    game::ReadF(e.type + game::kTypeSphereRadius, r);
    g_head = { g_at.x, g_at.y + std::clamp(r, 0.4f, 3.f), g_at.z };
    const float dx = g_at.x - feet.x, dz = g_at.z - feet.z;
    if (dx * dx + dz * dz > 0.09f) g_heading = std::atan2(dx, dz) / lockm::kDeg;
}

} // namespace

bool IsTarget(const game::Element& e) {
    if ((e.flags & 3) || !(game::IsCreatureBehaviour(e.behaviour) || (e.behaviour == 12 && adventure::On()))) return false;
    uint32_t tf = 0;
    return game::ReadU32(e.type + game::kTypeFlags, tf) && (tf & (1u << 28));   // animated: a creature, not a trap
}
game::Vec3 AimPoint(const game::Element& e) {
    float yoff = 0.f;
    game::ReadF(e.type + game::kTypeSphereYOff, yoff);
    return { e.pos.x, e.pos.y + yoff, e.pos.z };
}

void Input(bool held, bool playing, bool pad) {
    g_pad = pad;
    const bool on = adventure::On();
    const bool now = held && playing && on;
    if (now && !g_held) g_pick = true;
    if (!now) { g_elem = nullptr; g_pick = false; g_flick = 0; }
    g_held = now;
    if (!on || !playing) { g_close = g_closePrev = false; return; }
    if (g_close && !g_closePrev && !g_everLocked && g_hints < 3 && Now() - g_hintAt > 20.0) { ++g_hints; g_hintAt = Now(); }
    g_closePrev = g_close;
}

void Flick(float x) {
    if (std::fabs(x) < 0.35f) { g_flickHeld = false; return; }
    if (std::fabs(x) < 0.7f || g_flickHeld) return;
    g_flickHeld = true;
    g_flick = x > 0.f ? 1 : -1;
}

void Step(void* controller) {
    if (!adventure::On()) return;
    game::Vec3 feet{};
    if (!game::GetPos(feet)) return;
    if (!g_held) {
        if ((++g_scan % 15) != 0) return;
        std::vector<Found> found;
        std::vector<lockm::Cand> cands;
        Collect(feet, found, cands);
        g_close = std::any_of(cands.begin(), cands.end(), [](const lockm::Cand& c) { return lockm::Reachable(c, 8.f); });
        return;
    }
    // Still there? A defeated one hands over to the next creature close by.
    bool handOver = false;
    if (g_elem) {
        game::Element e{};
        void* next = nullptr;
        if (game::ReadElement(g_elem, e, next) && e.type && IsTarget(e)) {
            Follow(feet, e);
            const lockm::Cand c{ g_at.x - feet.x, 0.f, g_at.z - feet.z };
            if (!lockm::Reachable(c, lockm::kKeepRange)) { Log("too far, let go"); g_elem = nullptr; }
        } else {
            g_elem = nullptr;
            handOver = true;
        }
    }
    if (!g_pick && !handOver && !(g_flick && g_elem)) { g_flick = 0; return; }
    std::vector<Found> found;
    std::vector<lockm::Cand> cands;
    Collect(feet, found, cands);
    std::vector<int> order;
    if (g_pick || handOver) {
        float yaw = g_heading;
        if (g_pick && !analog::CameraYaw(yaw))
            if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, yaw);
        order = lockm::Order(cands, std::sin(yaw * lockm::kDeg), std::cos(yaw * lockm::kDeg),
                             g_pick ? lockm::kRange : 8.f, g_pick ? lockm::kConeCos : -0.2f);
    } else {
        int current = -1;
        for (size_t i = 0; i < found.size(); ++i) if (found[i].elem == g_elem) current = int(i);
        const int n = lockm::Next(cands, current, g_heading, g_flick);
        if (n >= 0) order.push_back(n);
    }
    for (size_t k = 0; k < order.size() && k < 4; ++k) {
        const Found& f = found[size_t(order[k])];
        const lockm::Cand& c = cands[size_t(order[k])];
        const float dist = std::sqrt(c.dx * c.dx + c.dy * c.dy + c.dz * c.dz);
        game::ray::Hit h;
        if (dist > 1.f && game::ray::Usable() &&
            game::ray::Cast(controller, feet.x, feet.y + 0.8f, feet.z, c.dx / dist, c.dy / dist, c.dz / dist, dist, h) == 1 &&
            h.dist < dist - 0.6f)
            continue;   // behind a wall or a floor
        game::Element e{};
        void* next = nullptr;
        if (!game::ReadElement(f.elem, e, next) || !e.type) continue;
        g_elem = f.elem;
        Follow(feet, e);
        g_everLocked = true;
        game::PlaySound("Present_A", &feet, 0.35f);
        Log("%s a creature at %.1f m", g_pick ? "locked onto" : handOver ? "on to" : "switched to", double(dist));
        break;
    }
    if (g_pick && !g_elem) { analog::SwingBehind(); Log("nothing to lock onto (%d creatures around)", int(found.size())); }
    g_pick = false;
    g_flick = 0;
}

bool Held() { return g_held; }
bool Picking() { return g_held && g_pick; }
bool HasTarget(game::Vec3* at, uint8_t** elem) {
    if (!g_held || !g_elem) return false;
    if (at) *at = g_at;
    if (elem) *elem = g_elem;
    return true;
}
float Heading(float fallback) { return g_held && g_elem ? g_heading : fallback; }

View Get() {
    // Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=lockon shows a sample.
    static const bool preview = [] {
        char buf[32]{};
        return GetEnvironmentVariableA("SCIT_UI_PREVIEW", buf, sizeof buf) && strstr(buf, "lockon");
    }();
    View v;
    if (preview) {
        v.show = v.preview = v.danger = true;
        v.left = 2;
        v.total = 3;
        v.hint = 1.f;
        return v;
    }
    if (!adventure::On()) return v;
    v.pad = g_pad;
    const double age = Now() - g_hintAt;
    if (!g_everLocked && age < 4.0) v.hint = float(std::clamp(std::fmin(age / 0.25, (4.0 - age) / 0.5), 0.0, 1.0));
    if (!HasTarget()) return v;
    v.show = true;
    v.head = g_head;
    adventure::HitsLeft(g_elem, v.left, v.total);
    return v;
}
bool WantsCamera() { return adventure::On() && (g_held || g_close); }

} // namespace scit::gameplay::lock
