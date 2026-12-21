#include "gameplay/snow_fx.hpp"
#include <windows.h>
#include "gameplay/hazards.hpp"

#include "core/config.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "game/scene_ray.hpp"
#include "gameplay/coop.hpp"
#include "gameplay/creature_ai.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/ride.hpp"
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

// kind as shooter::ZoneView: 0 icicles about to fall, 1 a patch that burns (after its warning, drawn as 7), 2 a ring running out,
// 3 spines, 4 a raven's icicle. v74: 6 is a rolling snowball (Roll below).
struct Zone { Vec3 at; float radius, age, warn, life; int kind; bool hit; float grow; };
struct Act { uint8_t* elem; float wait; Vec3 last; bool air, here, other; };
struct Roll { Vec3 at; float dx, dz, left, spin; };                 // v74: a yeti's snowball on the ground: jump it, dash or swing through it
struct Volley { uint8_t* elem; Vec3 from; int left; float wait; };  // v74: a walking snowman's three in a row
std::vector<Zone> g_zones;
std::vector<Act> g_acts;
std::vector<Roll> g_rolls;
std::vector<Volley> g_volleys;
constexpr float kRollSpeed = 6.f, kRollRadius = 0.8f, kBall = 15.f;
std::mutex g_mu;
std::atomic<bool> visible{};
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
// v74: nothing starts while he rides a moving platform or stands on something narrow: there is no room to answer it there.
bool Fair(const Vec3& feet, float dt) {
    static float wait = 0.f;
    static bool fair = true;
    wait -= dt;
    if (wait > 0.f) return fair;
    wait = 0.25f;
    if (ride::Active()) return fair = false;
    if (!moves::GetMotion().grounded) return fair;   // in the air: as it was where he left the ground
    int missing = 0;
    for (int k = 0; k < 4; ++k) {
        float y = 0.f;
        const Vec3 p{ feet.x + (k == 0 ? 0.9f : k == 1 ? -0.9f : 0.f), feet.y, feet.z + (k == 2 ? 0.9f : k == 3 ? -0.9f : 0.f) };
        if (!GroundY(p, y) || y < feet.y - 1.2f) ++missing;
    }
    return fair = missing < 2;
}
bool Sees(const Vec3& from, const Vec3& to) {
    void* c = game::SantaController();
    const float dx = to.x - from.x, dy = to.y - from.y, dz = to.z - from.z, l = std::sqrt(dx * dx + dy * dy + dz * dz);
    game::ray::Hit hit;
    return c && game::ray::Usable() && l > 0.5f && game::ray::Cast(c, from.x, from.y, from.z, dx / l, dy / l, dz / l, l - 0.4f, hit) == 0;
}
void Burst(const Vec3& at) {
    snow::Emit(at, snow::Event::Hit, GetTickCount64());
    for (int k = 0; k < 4; ++k) game::SpawnPresentSparkle({ at.x + std::cos(1.57f * float(k)) * 0.5f, at.y + 0.6f, at.z + std::sin(1.57f * float(k)) * 0.5f }, 0);
    game::PlaySound("Shoot_01", &at, 0.7f);
}
void Publish() {
    std::lock_guard<std::mutex> lk(g_mu);
    g_views.clear();
    for (const Zone& z : g_zones) {
        const bool falls = z.kind == 0 || z.kind == 4;
        if (falls && z.hit) continue;
        const bool warns = (z.kind == 1 || z.kind == 2) && z.age < z.warn;
        const float radius = z.kind != 2 ? z.radius : warns ? 1.25f : z.grow * (z.age - z.warn);
        g_views.push_back({ { z.at.x, z.at.y, z.at.z }, radius, warns ? 7 : z.kind,
                            falls || warns ? std::clamp(z.age / z.warn, 0.f, 1.f) : std::clamp((z.age - z.warn) / std::max(0.1f, z.life - z.warn), 0.f, 1.f) });
    }
    for (const Roll& r : g_rolls) g_views.push_back({ { r.at.x, r.at.y, r.at.z }, kRollRadius, 6, r.spin });
    visible.store(!g_views.empty());
}

} // namespace

bool HasViews() { return visible.load(); }

void Leave() {
    g_zones.clear();
    g_acts.clear();
    g_rolls.clear();
    g_volleys.clear();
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
    if (newLevel) { g_zones.clear(); g_acts.clear(); g_rolls.clear(); g_volleys.clear(); g_logs = 0; }
    if (!On()) { if (!g_zones.empty() || !g_acts.empty() || !g_rolls.empty() || !g_volleys.empty()) Leave(); return; }
    Vec3 feet{};
    if (paused || dtReal <= 0.0 || dtReal > 0.25 || !game::GetPos(feet)) return;
    const float dt = float(dtReal);
    const moves::SwingView swing = moves::Swing();
    const bool fair = Fair(feet, dt);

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
                snow::Emit(z.at, snow::Event::Hit, GetTickCount64());
                for (int k = 0; k < 3; ++k) game::SpawnPresentSparkle({ z.at.x + std::cos(2.1f * float(k)) * 0.4f, z.at.y + 0.3f, z.at.z + std::sin(2.1f * float(k)) * 0.4f }, k);
                game::PlaySound("Jumper_Action", &z.at, 0.9f);
                if (hd < z.radius && up > -2.f && up < 3.f && moves::HazardHit(z.at.x, z.at.y + 3.f, z.at.z)) Log("falling icicles hit him");
            }
            break;
        case 2: {
            if (z.age < z.warn) break;
            const float r = z.grow * (z.age - z.warn);
            if (!z.hit && std::fabs(hd - r) < 0.7f && up > -1.5f && up < 0.55f) {
                z.hit = true;
                if (swing.open) { moves::HazardReward(feet.x, feet.y, feet.z); Log("he cuts through a ring of snow"); }
                else if (moves::HazardHit(z.at.x, z.at.y, z.at.z)) Log("a ring of snow hits him");
            }
            if (r > z.radius) gone = true;
            break;
        }
        case 1:
            if (z.age >= z.warn && !z.hit) { z.hit = true; game::PlaySound("Jumper_Action", &z.at, 0.8f); }
            if (z.age >= z.warn && hd < z.radius && std::fabs(up) < 0.7f && moves::HazardHit(z.at.x, z.at.y, z.at.z)) Log("the burning patch hits him");
            break;
        default:
            if (hd < z.radius && std::fabs(up) < 0.5f) { if (moves::HazardHit(z.at.x, z.at.y, z.at.z)) Log("he steps on spines"); gone = true; }
            break;
        }
        if (gone) { g_zones[i] = g_zones.back(); g_zones.pop_back(); } else ++i;
    }

    // v74: what rolls. It follows the ground, ends at a wall, an edge or its length; a dash or a swing breaks it.
    for (size_t i = 0; i < g_rolls.size();) {
        Roll& r = g_rolls[i];
        r.at.x += r.dx * kRollSpeed * dt;
        r.at.z += r.dz * kRollSpeed * dt;
        r.left -= kRollSpeed * dt;
        r.spin += dt;
        float y = r.at.y;
        bool gone = r.left <= 0.f || !GroundY(r.at, y) || y < r.at.y - 1.5f || y > r.at.y + 0.6f ||
                    !Sees({ r.at.x, r.at.y + 0.6f, r.at.z }, { r.at.x + r.dx * 1.4f, r.at.y + 0.6f, r.at.z + r.dz * 1.4f });   // a wall before it
        if (!gone) {
            r.at.y = y;
            const float hd = std::sqrt((feet.x - r.at.x) * (feet.x - r.at.x) + (feet.z - r.at.z) * (feet.z - r.at.z)), up = feet.y - r.at.y;
            if (up > -1.5f && up < 2.f * kRollRadius + 0.3f) {
                if (swing.open && hd < swing.reach + kRollRadius) { gone = true; moves::HazardReward(r.at.x, r.at.y, r.at.z); Log("his swing breaks a rolling snowball"); }
                else if (moves::Dash().dashing && hd < kRollRadius + 0.6f) { gone = true; moves::HazardReward(r.at.x, r.at.y, r.at.z); Log("he dashes through a rolling snowball"); }
                else if (hd < kRollRadius + 0.3f && up < 0.9f) { gone = true; if (moves::HazardHit(r.at.x - r.dx, r.at.y, r.at.z - r.dz)) Log("a rolling snowball hits him"); }
            }
        }
        if (gone) { Burst(r.at); g_rolls[i] = g_rolls.back(); g_rolls.pop_back(); } else ++i;
    }
    // v74: three snowballs one after the other, each at where he is then. The swing sends back what is in its reach.
    for (size_t i = 0; i < g_volleys.size();) {
        Volley& v = g_volleys[i];
        v.wait -= dt;
        if (v.wait <= 0.f) {
            uint8_t* ball = game::CanThrowSnowball() ? game::ThrowSnowball(v.from, { feet.x, feet.y + 0.9f, feet.z }, kBall) : nullptr;
            if (ball) { moves::BallFrom(ball, v.elem); game::PlaySound("Shoot_01", &v.from, 1.0f); }
            --v.left;
            v.wait = 0.10f;
        }
        if (v.left <= 0) { g_volleys[i] = g_volleys.back(); g_volleys.pop_back(); } else ++i;
    }

    // What each kind does by itself. Slower and with longer warnings than in Blizzard: he has no gun here.
    // v74: no more of the large ones at once than creatures may attack at once (Creatures > Attackers).
    const int attackers = core::ResolveCreatures(core::PluginMain::Instance().GetConfig(), false).attackers;
    int large = int(g_rolls.size() + g_volleys.size());
    for (const Zone& z : g_zones) large += z.kind == 0 || z.kind == 1 || z.kind == 4 || (z.kind == 2 && z.radius > 5.f);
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
                if (g_acts.size() < 96) g_acts.push_back({ e.elem, 3.f + 5.f * Chance(), at, false, true, Chance() < 0.5f });
                return true;
            }
            const bool room = Room(fair, large, attackers) && creature_ai::CanSpecial(e.elem);
            a->here = true;
            a->wait = std::max(0.f, a->wait - dt);
            const float hd = std::sqrt((feet.x - at.x) * (feet.x - at.x) + (feet.z - at.z) * (feet.z - at.z)), up = at.y - feet.y;
            const bool yeti = id >= 16 && id <= 19, walker = id == 6 || id == 7 || id == 368;
            if (role == Role::Brute && !yeti) {   // v74: the big troll and the bears set the ground under him alight
                if (room && a->wait <= 0.f && creature_ai::Managed(e.elem) && hd > 4.f && hd < 12.f && std::fabs(up) < 3.f) {
                    a->wait = 10.f + 4.f * Chance();
                    Add(feet, 1.8f, 1.2f, 5.2f, 1);
                    creature_ai::StartSpecial(e.elem, .42f);
                    ++large;
                    game::SpawnPresentSparkle({ at.x, at.y + 1.2f, at.z }, 1);
                    game::PlaySound("Shoot_01", &at, 0.8f);
                    if (++g_logs <= 20) Log("a large one sets the ground alight where he stands (%.0f m)", double(hd));
                }
            } else if (role == Role::Rusher) {
                if (room && a->wait <= 0.f && creature_ai::Managed(e.elem) && hd > 3.f && hd < 9.f && std::fabs(up) < 2.f) {
                    a->wait = 9.f + 4.f * Chance();
                    Add(at, 10.f, .42f, 3.f, 2, 6.f);
                    creature_ai::StartSpecial(e.elem, .52f);
                    ++large;
                    game::SpawnPresentSparkle(at, 1);
                    game::PlaySound("Jumper_Action", &at, 1.0f);
                    if (++g_logs <= 20) Log("a troll slams the ground %.0f m away", double(hd));
                }
            } else if (role == Role::Roller) {
                const float moved = std::sqrt((at.x - a->last.x) * (at.x - a->last.x) + (at.z - a->last.z) * (at.z - a->last.z));
                if (moved > 30.f) a->last = at;
                else if (moved > 2.6f && creature_ai::Managed(e.elem) && !creature_ai::Harmless(e.elem)) {
                    a->last = at;
                    int lying = 0;
                    for (const Zone& z : g_zones) lying += z.kind == 3;
                    if (lying < 8) Add(at, 0.75f, 0.f, 5.f, 3);
                }
            } else if (role == Role::Flyer) {
                if (room && a->wait <= 0.f && hd < 6.f && up > 2.5f && up < 18.f) {
                    a->wait = 8.f + 4.f * Chance();
                    Add(feet, 1.4f, 1.3f, 1.8f, 4);
                    creature_ai::StartSpecial(e.elem, 0.f);
                    ++large;
                    game::PlaySound("Shoot_01", &at, 0.6f);
                    if (++g_logs <= 20) Log("a raven lets an icicle fall from %.0f m above", double(up));
                }
            } else if (yeti && a->other) {   // v74: a yeti's turns: a snowball along the ground, then icicles
                if (room && a->wait <= 0.f && hd > 5.f && hd < 18.f && std::fabs(up) < 1.5f) {
                    a->wait = 8.f + 4.f * Chance();
                    a->other = false;
                    const float dx = (feet.x - at.x) / hd, dz = (feet.z - at.z) / hd;
                    creature_ai::StartSpecial(e.elem, 0.f);
                    g_rolls.push_back({ { e.pos.x + dx * 1.2f, e.pos.y, e.pos.z + dz * 1.2f }, dx, dz, 24.f, 0.f });
                    ++large;
                    game::SpawnPresentSparkle({ at.x, at.y + 1.2f, at.z }, 0);
                    game::PlaySound("Shoot_01", &at, 1.0f);
                    if (++g_logs <= 20) Log("a yeti rolls a snowball at him (%.0f m)", double(hd));
                } else if (a->wait <= 0.f && std::fabs(up) >= 1.5f) a->other = false;   // not on his floor: the icicles instead
            } else if (walker) {                // v74: a walking snowman throws three in a row
                if (room && a->wait <= 0.f && hd > 5.f && hd < 15.f && std::fabs(up) < 4.f && game::CanThrowSnowball()) {
                    a->wait = 1.f;              // looks again soon when he is out of sight
                    const Vec3 from{ at.x + (feet.x - at.x) / hd * 0.5f, e.pos.y + 1.1f, at.z + (feet.z - at.z) / hd * 0.5f };
                    if (Sees(from, { feet.x, feet.y + 0.9f, feet.z })) {
                        a->wait = 9.f + 4.f * Chance();
                        g_volleys.push_back({ e.elem, from, 3, 0.45f });
                        creature_ai::StartSpecial(e.elem, .75f);
                        ++large;
                        game::SpawnPresentSparkle({ at.x, at.y + 1.2f, at.z }, 2);
                        if (++g_logs <= 20) Log("a walking snowman throws three in a row (%.0f m)", double(hd));
                    }
                }
            } else if (role == Role::Thrower || yeti) {
                if (room && a->wait <= 0.f && hd > 4.f && hd < 16.f && std::fabs(up) < 5.f) {
                    a->other = true;
                    a->wait = 8.f + 4.f * Chance();
                    Add(feet, 2.3f, 1.4f, 1.9f, 0);
                    creature_ai::StartSpecial(e.elem, 0.f);
                    ++large;
                    game::SpawnPresentSparkle({ at.x, at.y + 1.2f, at.z }, 2);
                    game::PlaySound("Shoot_01", &at, 0.8f);
                    if (++g_logs <= 20) Log("a %s calls icicles down where he stands (%.0f m)", yeti ? "yeti" : "snowman", double(hd));
                }
            } else if (role == Role::Leaper) {
                const bool air = creature_ai::Airborne(e.elem);
                if (fair && a->air && !air && hd < 8.f) { Add(at, 4.f, 0.f, 1.5f, 2, 6.f); game::PlaySound("Jumper_Action", &at, 0.6f); }
                a->air = air;
            }
            return true;
        });
        for (size_t i = 0; i < g_acts.size();) if (!g_acts[i].here) { g_acts[i] = g_acts.back(); g_acts.pop_back(); } else ++i;
    }
    Publish();
}

} // namespace scit::gameplay::hazards
