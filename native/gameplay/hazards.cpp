#include "gameplay/hazards.hpp"

#include "core/config.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "game/scene_ray.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/creature_ai.hpp"
#include "gameplay/moves.hpp"
#include "shooter/enemy_brain.hpp"

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <vector>

namespace scit::gameplay::hazards {
namespace {

using game::Vec3;
using shooter::enemy::Role;

// kind as shooter::ZoneView: 0 icicles about to fall, 2 a ring running out, 3 spines, 4 a raven's icicle.
struct Zone { Vec3 at; float radius, age, warn, life; int kind; bool hit; float grow; };
struct Act { uint8_t* elem; float wait; Vec3 last; bool air, here; };
std::vector<Zone> g_zones;
std::vector<Act> g_acts;
std::mutex g_mu;
std::vector<shooter::ZoneView> g_views;
unsigned g_seed = 0x2468ACE1u, g_logs = 0;

float Chance() { g_seed = g_seed * 1664525u + 1013904223u; return float(g_seed >> 8) / 16777216.f; }
void Log(const char* fmt, ...) {
    char b[200];
    va_list a;
    va_start(a, fmt);
    std::vsnprintf(b, sizeof b, fmt, a);
    va_end(a);
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "hazard", "%s", b);
}
bool GroundY(Vec3 p, float& y) {
    void* c = game::SantaController();
    game::ray::Hit hit;
    if (!c || !game::ray::Usable() || game::ray::Cast(c, p.x, p.y + 0.8f, p.z, 0.f, -1.f, 0.f, 10.f, hit) != 1) return false;
    y = p.y + 0.8f - hit.dist;
    return true;
}
void Add(Vec3 at, float radius, float warn, float life, int kind, float grow = 0.f) {
    float y = at.y;
    if (GroundY(at, y)) at.y = y;
    if (g_zones.size() < 24) g_zones.push_back({ at, radius, 0.f, warn, life, kind, false, grow });
}
bool On() {
    const auto& c = core::PluginMain::Instance().GetConfig();
    return c.creature_attacks != 0 && !shooter::Active() && !coop::Active() && core::ResolveCreatures(c, false).fights && game::InLevel();
}
void Publish() {
    std::lock_guard<std::mutex> lk(g_mu);
    g_views.clear();
    for (const Zone& z : g_zones) {
        const bool falls = z.kind == 0 || z.kind == 4;
        if (falls && z.hit) continue;
        g_views.push_back({ { z.at.x, z.at.y, z.at.z }, z.kind == 2 ? z.grow * z.age : z.radius, z.kind, falls ? std::clamp(z.age / z.warn, 0.f, 1.f) : std::clamp(z.age / z.life, 0.f, 1.f) });
    }
}

} // namespace

void Leave() {
    g_zones.clear();
    g_acts.clear();
    Publish();
}

int Views(shooter::ZoneView* out, int most) {
    std::lock_guard<std::mutex> lk(g_mu);
    if (!game::InLevel() || shooter::Active()) return 0;   // nothing of a level that is over
    const int n = std::min(most, int(g_views.size()));
    for (int i = 0; i < n; ++i) out[i] = g_views[i];
    return n;
}

void Frame(bool newLevel, bool paused, double dtReal) {
    if (newLevel) { g_zones.clear(); g_acts.clear(); g_logs = 0; }
    if (!On()) { if (!g_zones.empty() || !g_acts.empty()) Leave(); return; }
    Vec3 feet{};
    if (paused || dtReal <= 0.0 || dtReal > 0.25 || !game::GetPos(feet)) return;
    const float dt = float(dtReal);

    // What lies and runs.
    for (size_t i = 0; i < g_zones.size();) {
        Zone& z = g_zones[i];
        z.age += dt;
        const float hd = std::sqrt((feet.x - z.at.x) * (feet.x - z.at.x) + (feet.z - z.at.z) * (feet.z - z.at.z)), up = feet.y - z.at.y;
        bool gone = z.age > z.life;
        switch (z.kind) {
        case 0: case 4:
            if (!z.hit && z.age >= z.warn) {
                z.hit = true;
                for (int k = 0; k < 3; ++k) game::SpawnPresentSparkle({ z.at.x + std::cos(2.1f * float(k)) * 0.4f, z.at.y + 0.3f, z.at.z + std::sin(2.1f * float(k)) * 0.4f }, k);
                game::PlaySound("Jumper_Action", &z.at, 0.9f);
                if (hd < z.radius && up > -2.f && up < 3.f && moves::HazardHit(z.at.x, z.at.y + 3.f, z.at.z)) Log("falling icicles hit him");
            }
            break;
        case 2: {
            const float r = z.grow * z.age;
            if (!z.hit && std::fabs(hd - r) < 0.7f && up > -1.5f && up < 0.55f) { z.hit = true; if (moves::HazardHit(z.at.x, z.at.y, z.at.z)) Log("a ring of snow hits him"); }
            if (r > z.radius) gone = true;
            break;
        }
        default:
            if (hd < z.radius && std::fabs(up) < 0.5f) { if (moves::HazardHit(z.at.x, z.at.y, z.at.z)) Log("he steps on spines"); gone = true; }
            break;
        }
        if (gone) { g_zones[i] = g_zones.back(); g_zones.pop_back(); } else ++i;
    }

    // What each kind does by itself. Slower and with longer warnings than in Blizzard: he has no gun here.
    if (!creature_ai::Quiet()) {
        for (Act& a : g_acts) a.here = false;
        game::ForEachElement([&](const game::Element& e) {
            uint32_t tf = 0, id = 0;
            if ((e.flags & 3u) || !(game::IsCreatureBehaviour(e.behaviour) || e.behaviour == 12)) return true;
            if (!game::ReadU32(e.type + game::kTypeFlags, tf) || !(tf & (1u << 28))) return true;
            game::ReadU32(e.type + game::kTypeId, id);
            const Role role = shooter::enemy::RoleOf(id, e.behaviour == 12);
            const Vec3 at{ e.pos.x, e.pos.y + 0.6f, e.pos.z };
            Act* a = nullptr;
            for (Act& q : g_acts) if (q.elem == e.elem) a = &q;
            if (!a) {
                if (g_acts.size() < 96) g_acts.push_back({ e.elem, 3.f + 5.f * Chance(), at, false, true });
                return true;
            }
            a->here = true;
            a->wait = std::max(0.f, a->wait - dt);
            const float hd = std::sqrt((feet.x - at.x) * (feet.x - at.x) + (feet.z - at.z) * (feet.z - at.z)), up = at.y - feet.y;
            const bool yeti = id >= 16 && id <= 19;
            if (role == Role::Rusher) {
                if (a->wait <= 0.f && creature_ai::Managed(e.elem) && hd > 3.f && hd < 9.f && std::fabs(up) < 2.f) {
                    a->wait = 9.f + 4.f * Chance();
                    Add(at, 10.f, 0.f, 3.f, 2, 6.f);
                    game::SpawnPresentSparkle(at, 1);
                    game::PlaySound("Jumper_Action", &at, 1.0f);
                    if (++g_logs <= 20) Log("a troll slams the ground %.0f m away", double(hd));
                }
            } else if (role == Role::Roller) {
                const float moved = std::sqrt((at.x - a->last.x) * (at.x - a->last.x) + (at.z - a->last.z) * (at.z - a->last.z));
                if (moved > 30.f) a->last = at;
                else if (moved > 2.6f && creature_ai::Managed(e.elem)) {
                    a->last = at;
                    int lying = 0;
                    for (const Zone& z : g_zones) lying += z.kind == 3;
                    if (lying < 8) Add(at, 0.75f, 0.f, 5.f, 3);
                }
            } else if (role == Role::Flyer) {
                if (a->wait <= 0.f && hd < 6.f && up > 2.5f && up < 18.f) {
                    a->wait = 8.f + 4.f * Chance();
                    Add(feet, 1.4f, 1.3f, 1.8f, 4);
                    game::PlaySound("Shoot_01", &at, 0.6f);
                    if (++g_logs <= 20) Log("a raven lets an icicle fall from %.0f m above", double(up));
                }
            } else if (role == Role::Thrower || yeti) {
                if (a->wait <= 0.f && hd > 4.f && hd < 16.f && std::fabs(up) < 5.f) {
                    a->wait = 8.f + 4.f * Chance();
                    Add(feet, 2.3f, 1.4f, 1.9f, 0);
                    game::SpawnPresentSparkle({ at.x, at.y + 1.2f, at.z }, 2);
                    game::PlaySound("Shoot_01", &at, 0.8f);
                    if (++g_logs <= 20) Log("a %s calls icicles down where he stands (%.0f m)", yeti ? "yeti" : "snowman", double(hd));
                }
            } else if (role == Role::Leaper) {
                const bool air = creature_ai::Airborne(e.elem);
                if (a->air && !air && hd < 8.f) { Add(at, 4.f, 0.f, 1.5f, 2, 6.f); game::PlaySound("Jumper_Action", &at, 0.6f); }
                a->air = air;
            }
            return true;
        });
        for (size_t i = 0; i < g_acts.size();) if (!g_acts[i].here) { g_acts[i] = g_acts.back(); g_acts.pop_back(); } else ++i;
    }
    Publish();
}

} // namespace scit::gameplay::hazards
