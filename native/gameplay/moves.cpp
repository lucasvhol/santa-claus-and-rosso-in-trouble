#include "gameplay/moves.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/analog_move.hpp"
#include "gameplay/exp_math.hpp"
#include "gameplay/travel.hpp"
#include "menu/native_menu.hpp"

#include <Xinput.h>

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cmath>
#include <cstring>
#include <vector>

namespace scit::gameplay::moves {
namespace {

using diagnostics::LogLevel;

constexpr float kDeg = 0.017453292f;
constexpr float kDashSpeedMul = 2.2f;     // x the live run speed (MMX: dash about 2.3x the walk)
constexpr float kDashMaxTime = 0.50f;     // held
constexpr float kDashMinTime = 0.12f;     // a tap
constexpr float kAirDashTime = 0.32f;
constexpr float kDashCooldown = 0.10f;
constexpr double kFinderShowSec = 6.0;
constexpr float kStompGrace = 0.5f;

const core::ModConfig& Cfg() { return core::PluginMain::Instance().GetConfig(); }

double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}

void Log(LogLevel lv, const char* fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(lv, "moves", "%s", buf);
}

bool GameFocused() {
    const HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    return pid == GetCurrentProcessId();
}
bool KeyDown(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

// Santa can act: a level is being played, nothing on top, alive.
bool Playing() {
    if (!game::InLevel() || game::Paused() || menu::IsOpen()) return false;
    uint8_t* pl = game::Player();
    float death = -1.f;
    return pl && game::ReadF(pl + game::kPlayerDeath, death) && death < 0.f;
}

float AirTime() {
    uint8_t* pl = game::Player();
    float a = 0.f;
    return pl && game::ReadF(pl + game::kPlayerAirTime, a) ? a : 0.f;
}

// Santa's forward on the ground plane: the game moves him along row 2 of RotY(-yaw) (0x42841E, 0x4885C0),
// which is (sin yaw, cos yaw) with yaw in degrees.
bool Facing(float& x, float& z) {
    uint8_t* pl = game::Player();
    float yaw = 0.f;
    if (!pl || !game::ReadF(pl + game::kPlayerYaw, yaw) || !std::isfinite(yaw)) return false;
    x = std::sin(yaw * kDeg);
    z = std::cos(yaw * kDeg);
    return true;
}

// ---- input (game thread) -------------------------------------------------------------------------------
std::atomic<WORD> g_pad{ 0 };
XINPUT_GAMEPAD g_padState{};

bool g_dashHeldPrev = false, g_finderHeldPrev = false;
bool g_jumpHeld = false;
bool g_forwardHeld = false;

// ---- dash state ----------------------------------------------------------------------------------------
enum class DashState { None, Ground, Air };
DashState g_dash = DashState::None;
float g_dashTime = 0.f;          // s since the dash started (physics time)
float g_dashLimit = 0.f;
bool g_dashReleased = false;
bool g_dashJump = false;         // dash speed carried in the air until landing
bool g_airDashUsed = false;
float g_cooldown = 0.f;
bool g_wasAirborne = false;
bool g_forceForward = false;
uint32_t g_dashes = 0;

void EndDash(const char* why) {
    if (g_dash == DashState::None) return;
    if (g_dashes <= 20) Log(LogLevel::Info, "dash end (%s) after %.2f s", why, double(g_dashTime));
    g_dash = DashState::None;
    g_cooldown = kDashCooldown;
}

void ResetDash() {
    g_dash = DashState::None;
    g_dashJump = false;
    g_airDashUsed = false;
    g_cooldown = 0.f;
    g_forceForward = false;
}

// ---- experimental moves (Experimental page) --------------------------------------------------------------
// One owner per physics step: Pound > Dash / air dash > wall kick; then the soft effects (hop carry, wall slide,
// glide, low gravity) only touch what no owner holds.
enum class Exp { None, WallKick, PoundHover, PoundSlam };
Exp g_exp = Exp::None;
float g_expTime = 0.f;
float g_kickX = 0.f, g_kickZ = 0.f;
double g_wallAt = -1.0;          // last wall contact in the air
float g_wallNX = 0.f, g_wallNZ = 0.f;
int g_wallJumps = 0;
double g_landAt = -1.0;
float g_landSpeed = 0.f, g_lastAirSpeed = 0.f, g_hopSpeed = 0.f;
bool g_hopActive = false;
int g_hopChain = 0;
bool g_prevGround = true;
double g_poundLandAt = -1.0;
double g_jumpPressAt = -1.0;
bool g_jumpHeldPrev = false, g_poundHeldPrev = false;
uint32_t g_expLogs = 0;
constexpr float kKickOut = 5.0f;           // m/s away from the wall
constexpr float kKickTime = 0.30f;         // s the kick owns the horizontal motion
constexpr float kWallSlide = 2.5f;         // m/s max fall against a wall
constexpr float kGlideFall = 1.8f;
constexpr float kPoundHover = 0.15f, kPoundSpeed = 20.f;
constexpr float kGravity = 9.2f;           // global.txt

bool ExpOn() { const auto& c = Cfg(); return c.gameplay_enabled && c.experimental; }
bool Pounding() { return g_exp == Exp::PoundHover || g_exp == Exp::PoundSlam; }

void ExpLog(const char* fmt, ...) {
    if (++g_expLogs > 40) return;
    char buf[200];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(LogLevel::Info, "exp", "%s", buf);
}

void ResetExp() {
    g_exp = Exp::None;
    g_wallAt = -1.0;
    g_wallJumps = 0;
    g_hopActive = false;
    g_hopChain = 0;
    g_landAt = -1.0;
    g_poundLandAt = -1.0;
}

void ResetMoves() {
    ResetDash();
    ResetExp();
}

void SetVy(float vy) {
    if (uint8_t* nx = game::NX()) game::WriteF(nx + game::kNXVelocity + 4, vy);
}
float GetVy() {
    float vy = 0.f;
    if (uint8_t* nx = game::NX()) game::ReadF(nx + game::kNXVelocity + 4, vy);
    return vy;
}

void StartDash(bool ground) {
    g_dash = ground ? DashState::Ground : DashState::Air;
    g_dashTime = 0.f;
    g_dashLimit = ground ? kDashMaxTime : kAirDashTime;
    g_dashReleased = false;
    if (!ground) { g_airDashUsed = true; g_dashJump = false; }
    ++g_dashes;
    game::Vec3 feet{};
    if (game::GetPos(feet)) {
        game::SpawnPresentSparkle(feet, 1);
        game::PlaySound("Player_Jump_2nd", &feet, 0.7f);
    }
    if (g_dashes <= 20)
        Log(LogLevel::Info, "%s dash at %.1f m/s", ground ? "ground" : "air", double(game::MoveSpeed() * kDashSpeedMul));
}

// ---- gift finder ---------------------------------------------------------------------------------------
double g_finderUntil = 0.0;
bool g_finderNone = false;
uint8_t* g_finderTarget = nullptr;
FinderView g_view;

bool PresentLive(const game::Element& e) { return e.behaviour == game::kBehaviourPresent && !(e.flags & 3); }

// "Hidden" presents: the ones off the trails. Presents mostly come in lines and groups; one with no other
// present within 6 m (collected ones count: they were part of a trail) sits somewhere on its own, and those are
// the ones players miss. Cached per level (presents don't move).
struct Lonely { uint8_t* elem; bool lonely; int variant; };
std::vector<Lonely> g_lonely;
void* g_lonelyLevel = nullptr;

void BuildLonely() {
    void* first = nullptr;
    if (!game::FirstElement(first) || first == g_lonelyLevel) return;
    g_lonelyLevel = first;
    g_lonely.clear();
    std::vector<game::Element> all;
    game::ForEachElement([&](const game::Element& e) {
        if (e.behaviour == game::kBehaviourPresent && !(e.flags & 2)) all.push_back(e);
        return true;
    });
    int n = 0;
    for (const auto& e : all) {
        bool lonely = true;
        for (const auto& o : all) {
            if (o.elem == e.elem) continue;
            const float dx = o.pos.x - e.pos.x, dy = o.pos.y - e.pos.y, dz = o.pos.z - e.pos.z;
            if (dx * dx + dy * dy + dz * dz < 36.f) { lonely = false; break; }
        }
        float misc = -1.f;
        const int v = game::ReadF(e.type + game::kTypeMisc, misc) && misc >= 0.f && misc < 3.f ? int(misc) : 0;
        g_lonely.push_back({ e.elem, lonely, v });
        if (lonely) ++n;
    }
    Log(LogLevel::Info, "gift finder: %d presents, %d off the trails", int(all.size()), n);
}
const Lonely* LonelyInfo(uint8_t* elem) {
    for (const auto& l : g_lonely) if (l.elem == elem) return &l;
    return nullptr;
}

// Hidden first: a lonely present counts as 25 m nearer, the rarer present kinds a little more; Nearest: plain
// distance (height counts double: climbing is the hard part).
uint8_t* PickPresent(const game::Vec3& from, bool hiddenFirst) {
    BuildLonely();
    uint8_t* best = nullptr;
    float bestScore = 1e30f;
    game::ForEachElement([&](const game::Element& e) {
        if (!PresentLive(e)) return true;
        const float dx = e.pos.x - from.x, dy = e.pos.y - from.y, dz = e.pos.z - from.z;
        float score = std::sqrt(dx * dx + dz * dz + dy * dy * 2.f);
        if (hiddenFirst) {
            if (const Lonely* l = LonelyInfo(e.elem)) score -= (l->lonely ? 25.f : 0.f) + (l->variant == 2 ? 15.f : l->variant == 1 ? 6.f : 0.f);
        }
        if (score < bestScore) { bestScore = score; best = e.elem; }
        return true;
    });
    return best;
}

void FinderPress() {
    game::Vec3 feet{};
    if (!game::GetPos(feet)) return;
    g_finderTarget = PickPresent(feet, Cfg().gift_finder_mode == 0);
    g_finderNone = g_finderTarget == nullptr;
    g_finderUntil = Now() + (g_finderNone ? 2.0 : kFinderShowSec);
    if (!g_finderNone) game::PlaySound("Present_Collected", &feet, 0.35f);
}

void FinderUpdate() {
    FinderView v;
    const double now = Now();
    const auto& c = Cfg();
    game::Vec3 feet{};
    if (!c.gameplay_enabled || !c.gift_finder || now >= g_finderUntil || !Playing() || !game::GetPos(feet)) {
        if (now >= g_finderUntil) g_finderTarget = nullptr;
        g_view = v;
        return;
    }
    v.fade = float(std::fmin(1.0, std::fmin((g_finderUntil - now) / 0.4, 1.0)));
    if (g_finderNone) {
        v.visible = true;
        v.none_left = true;
        g_view = v;
        return;
    }
    // The target was collected: point at the next one.
    game::Element e{};
    void* next = nullptr;
    if (!g_finderTarget || !game::ReadElement(g_finderTarget, e, next) || !PresentLive(e)) {
        g_finderTarget = PickPresent(feet, c.gift_finder_mode == 0);
        if (!g_finderTarget) { g_finderNone = true; g_finderUntil = now + 2.0; g_view = v; return; }
        game::ReadElement(g_finderTarget, e, next);
    }
    // Relative to the camera's view in 3D analog movement, else to Santa's facing (the camera sits behind him).
    // Forward = (sin yaw, cos yaw); turning right raises the yaw, so right = (cos yaw, -sin yaw).
    float yaw = 0.f;
    uint8_t* pl = game::Player();
    if (!analog::CameraYaw(yaw) && !(pl && game::ReadF(pl + game::kPlayerYaw, yaw))) yaw = 0.f;
    const float fx = std::sin(yaw * kDeg), fz = std::cos(yaw * kDeg);
    const float dx = e.pos.x - feet.x, dz = e.pos.z - feet.z;
    const float fwd = dx * fx + dz * fz;
    const float right = dx * fz - dz * fx;
    v.visible = true;
    v.angle_deg = std::atan2(right, fwd) / kDeg;
    v.distance = std::sqrt(dx * dx + dz * dz);
    v.height = e.pos.y - feet.y;
    const Lonely* l = LonelyInfo(e.elem);
    v.hidden = l && l->lonely;
    v.variant = l ? l->variant : 0;
    int left = 0, total = 0;
    game::CountPresents(total, left);
    v.left = total - left;
    g_view = v;
}

// ---- PhysX capsule controller move() -------------------------------------------------------------------
struct PxVec3 { float x, y, z; };
struct PxControllerState {
    PxVec3 deltaXP;
    void* touchedShape;
    void* touchedActor;
    uint32_t touchedObstacleHandle;
    uint32_t collisionFlags;
    bool standOnAnotherCCT, standOnObstacle, isMovingUp;
};
constexpr uint32_t eCOLLISION_SIDES = 1u << 0;
constexpr uint32_t eCOLLISION_DOWN = 1u << 2;
constexpr int kSlotMove = 2, kSlotGetState = 22;

struct CollisionFlags { uint8_t bits; };
using MoveFn = CollisionFlags*(__fastcall*)(void* self, void* edx, CollisionFlags* ret, const PxVec3* disp, float minDist,
                                            float elapsedTime, const void* filters, const void* obstacles);
using GetStateFn = void(__fastcall*)(const void* self, void* edx, PxControllerState* state);

struct Hooked { void** vtbl; MoveFn orig; GetStateFn getState; };
Hooked g_hooked[2];
int g_numHooked = 0;
std::atomic<uint32_t> g_steps{ 0 };

CollisionFlags* __fastcall HookMove(void* self, void* edx, CollisionFlags* ret, const PxVec3* disp, float minDist,
                                    float elapsedTime, const void* filters, const void* obstacles) {
    void** vtbl = *reinterpret_cast<void***>(self);
    Hooked* h = nullptr;
    for (int i = 0; i < g_numHooked; ++i) if (g_hooked[i].vtbl == vtbl) h = &g_hooked[i];
    if (!h) return ret;
    if (self != game::SantaController()) return h->orig(self, edx, ret, disp, minDist, elapsedTime, filters, obstacles);
    ++g_steps;

    PxVec3 d = *disp;
    const float dt = elapsedTime > 0.001f && elapsedTime < 0.1f ? elapsedTime : 1.f / 60.f;
    const auto& c = Cfg();
    const bool on = c.gameplay_enabled && c.dash_enabled;
    float fx = 0.f, fz = 0.f;
    const bool haveFacing = Facing(fx, fz);
    const float speed = game::MoveSpeed() * kDashSpeedMul;
    if (!on || !haveFacing) { g_dash = DashState::None; g_dashJump = false; }

    const auto& xc = Cfg();
    const bool xon = ExpOn() && haveFacing;
    if (!xon && g_exp != Exp::None) g_exp = Exp::None;
    const bool airborne = AirTime() > 0.f || !g_prevGround;
    const float vyBefore = GetVy();
    bool ownsY = false;

    if (Pounding()) {
        // Ground pound: a short hover, then straight down.
        g_expTime += dt;
        g_dash = DashState::None;
        g_dashJump = false;
        g_hopActive = false;
        d.x = d.z = 0.f;
        if (g_exp == Exp::PoundHover) {
            d.y = 0.f;
            SetVy(0.f);
            if (g_expTime >= kPoundHover) { g_exp = Exp::PoundSlam; g_expTime = 0.f; }
        } else {
            d.y = -kPoundSpeed * dt;
            SetVy(-kPoundSpeed);
        }
        ownsY = true;
    } else if (g_dash != DashState::None) {
        g_dashTime += dt;
        d.x = fx * speed * dt;
        d.z = fz * speed * dt;
        if (g_dash == DashState::Air) {
            // Level flight: no gravity build-up while it lasts.
            d.y = 0.f;
            if (uint8_t* nx = game::NX()) game::WriteF(nx + game::kNXVelocity + 4, 0.f);
            ownsY = true;
        }
    } else if (g_exp == Exp::WallKick) {
        // Off the wall: the kick owns the horizontal motion briefly so air control can't cancel it.
        g_expTime += dt;
        d.x = g_kickX * kKickOut * dt;
        d.z = g_kickZ * kKickOut * dt;
        if (g_expTime >= kKickTime) g_exp = Exp::None;
    } else if (!g_dashJump && AirTime() <= 0.f) {
        // 3D analog: a partly tilted stick walks.
        const float k = analog::SpeedScale();
        d.x *= k;
        d.z *= k;
    } else if (g_dashJump && g_forwardHeld && haveFacing) {
        // Dash-jump: the dash speed carries through the air while forward is held (steer by turning).
        const float horiz = std::sqrt(d.x * d.x + d.z * d.z);
        if (horiz < speed * dt) { d.x = fx * speed * dt; d.z = fz * speed * dt; }
    }

    // Soft effects: only what no owner holds.
    if (xon && airborne && !ownsY) {
        float vy = vyBefore;
        if (xc.exp_low_gravity && vy != 0.f) {
            vy += exp::LowGravityLift(xc.exp_low_gravity, kGravity, dt);
            SetVy(vy);
        }
        float cap = 0.f;
        if (xc.exp_wall_jump && g_wallAt >= 0.0 && Now() - g_wallAt < 0.1 && g_forwardHeld) cap = kWallSlide;
        uint32_t pflags = 0;
        uint8_t* pl = game::Player();
        if (xc.exp_glide && g_jumpHeld && pl && game::ReadU32(pl + game::kPlayerFlags, pflags) && (pflags & 4))
            cap = cap > 0.f ? std::min(cap, kGlideFall) : kGlideFall;
        if (cap > 0.f && vy < -cap) {
            SetVy(-cap);
            d.y = std::max(d.y, -cap * dt);
        }
    }
    if (xon && xc.exp_bunny_hop && g_hopActive && airborne && g_dash == DashState::None && g_exp == Exp::None &&
        g_forwardHeld) {
        const float horiz = std::sqrt(d.x * d.x + d.z * d.z), want = g_hopSpeed * dt;
        if (horiz < want) {
            const float ux = horiz > 1e-5f ? d.x / horiz : fx, uz = horiz > 1e-5f ? d.z / horiz : fz;
            d.x = ux * want;
            d.z = uz * want;
        }
    }

    CollisionFlags* r = h->orig(self, edx, ret, &d, minDist, elapsedTime, filters, obstacles);
    const uint8_t bits = r ? r->bits : 0;

    if (g_dash != DashState::None) {
        const bool done = g_dashTime >= g_dashLimit || (g_dash == DashState::Ground && g_dashReleased && g_dashTime >= kDashMinTime);
        if (bits & eCOLLISION_SIDES) EndDash("wall");
        else if (g_dash == DashState::Ground && !(bits & eCOLLISION_DOWN) && AirTime() > 0.f) {
            // Jumped or ran off a ledge mid-dash: the speed carries (dash-jump).
            g_dashJump = true;
            EndDash("jump");
        } else if (done) EndDash(g_dashTime >= g_dashLimit ? "full" : "released");
    } else if (g_dashJump && (bits & eCOLLISION_SIDES)) {
        g_dashJump = false;
    }

    // Experimental: wall contact, landing and take-off.
    const bool ground = (bits & eCOLLISION_DOWN) != 0;
    if (xon) {
        const float horiz = std::sqrt(d.x * d.x + d.z * d.z) / dt;
        if (!ground && (bits & eCOLLISION_SIDES)) {
            g_hopActive = false;
            float nx = 0.f, nz = 0.f;
            if (xc.exp_wall_jump && exp::WallAway(d.x, d.z, fx, fz, nx, nz)) {
                g_wallAt = Now();
                g_wallNX = nx;
                g_wallNZ = nz;
            }
        }
        if (!ground) g_lastAirSpeed = horiz;
        if (ground && !g_prevGround) {
            g_landAt = Now();
            g_landSpeed = g_lastAirSpeed;
            g_hopActive = false;
            g_wallJumps = 0;
            g_wallAt = -1.0;
            if (g_exp == Exp::WallKick) g_exp = Exp::None;
            if (Pounding()) {
                g_exp = Exp::None;
                g_poundLandAt = Now();
                game::Vec3 feet{};
                if (game::GetPos(feet)) {
                    game::SpawnPresentSparkle(feet, 2);
                    game::PlaySound("Jumper_Action", &feet, 1.0f);
                }
                ExpLog("pound");
            }
        }
        if (!ground && g_prevGround && vyBefore > 0.5f) {
            // Took off with a jump.
            if (xc.exp_ground_pound && g_poundLandAt >= 0.0 && Now() - g_poundLandAt <= 0.25) {
                SetVy(game::JumpForce() * 1.4f);
                g_poundLandAt = -1.0;
                ExpLog("pound jump");
            }
            if (xc.exp_bunny_hop && g_landAt >= 0.0 && Now() - g_landAt <= exp::kHopWindow && g_landSpeed > 0.5f) {
                g_hopSpeed = exp::NextHopSpeed(xc.exp_bunny_hop, g_landSpeed, game::MoveSpeed());
                g_hopActive = g_hopSpeed > 0.f;
                ++g_hopChain;
                ExpLog("hop %d at %.1f m/s (x%.2f run)", g_hopChain, double(g_hopSpeed), double(g_hopSpeed / game::MoveSpeed()));
            } else {
                g_hopChain = 0;
            }
        }
    }
    g_prevGround = ground;
    return r;
}

// PhysX is built without RTTI, so the controller vtables are found by the shape of their accessors
// (PxController.h declaration order; see the old santa-patcher swingfix.cpp).
struct Section { uint8_t* start; size_t size; };
bool GetSection(const char* name, Section& out) {
    auto* base = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
        if (!strncmp(reinterpret_cast<const char*>(sec->Name), name, 8)) {
            out = { base + sec->VirtualAddress, sec->Misc.VirtualSize };
            return true;
        }
    }
    return false;
}
bool IsGetter(const uint8_t* c, uint32_t* off = nullptr) {   // mov eax,[ecx+X]; ret
    if (c[0] == 0x8B && c[1] == 0x41 && c[3] == 0xC3) { if (off) *off = c[2]; return true; }
    if (c[0] == 0x8B && c[1] == 0x81 && c[6] == 0xC3) { if (off) memcpy(off, c + 2, 4); return true; }
    return false;
}
bool IsFloatGetter(const uint8_t* c) {                       // fld dword [ecx+X]; ret
    return (c[0] == 0xD9 && c[1] == 0x41 && c[3] == 0xC3) || (c[0] == 0xD9 && c[1] == 0x81 && c[6] == 0xC3);
}
bool IsSetter(const uint8_t* c, uint32_t off) {              // mov eax,[esp+4]; mov [ecx+X],eax; ret 4
    if (memcmp(c, "\x8B\x44\x24\x04", 4)) return false;
    if (c[4] == 0x89 && c[5] == 0x41) return c[6] == off && !memcmp(c + 7, "\xC2\x04\x00", 3);
    if (c[4] == 0x89 && c[5] == 0x81) { uint32_t o; memcpy(&o, c + 6, 4); return o == off && !memcmp(c + 10, "\xC2\x04\x00", 3); }
    return false;
}
bool IsThisAdjustJmp(const uint8_t* c) { return c[0] == 0x83 && c[1] == 0xC1 && c[3] == 0xE9; }

void** FindCctVtable(bool capsule, int& matches) {
    matches = 0;
    Section text{}, rdata{};
    if (!GetSection(".text", text) || !GetSection(".rdata", rdata)) return nullptr;
    auto inText = [&](const void* p) {
        const uintptr_t a = reinterpret_cast<uintptr_t>(p), s = reinterpret_cast<uintptr_t>(text.start);
        return a >= s && a - s < text.size && text.size - (a - s) >= 16;
    };
    void** found = nullptr;
    constexpr int kSlots = 32;
    for (size_t i = 0; i + kSlots * 4 <= rdata.size; i += 4) {
        void** v = reinterpret_cast<void**>(rdata.start + i);
        bool all = true;
        for (int s = 0; s < kSlots && all; ++s) all = inText(v[s]);
        if (!all) continue;
        auto C = [&](int s) { return static_cast<const uint8_t*>(v[s]); };
        uint32_t ud = 0;
        if (!IsGetter(C(0)) || !IsGetter(C(20), &ud) || !IsSetter(C(21), ud) || !IsThisAdjustJmp(C(22))) continue;
        const bool shape = capsule ? IsFloatGetter(C(26)) && !IsFloatGetter(C(27)) && IsFloatGetter(C(28)) && IsGetter(C(30))
                                   : IsFloatGetter(C(26)) && IsFloatGetter(C(27)) && IsFloatGetter(C(28));
        if (!shape) continue;
        ++matches;
        found = v;
    }
    return matches == 1 ? found : nullptr;
}

// ---- stomp (enemy hit test) ----------------------------------------------------------------------------
uint8_t* g_graceElem = nullptr;
double g_graceUntil = 0.0;
uint32_t g_stomps = 0;

} // namespace

extern "C" void* g_scitOrigHitTest = nullptr;

// After a real hit: 1 turns it into a stomp (no damage), 0 lets the game hurt Santa.
extern "C" int __stdcall ScitStompDecide(uint8_t* type, const float* enemyPos) {
    const auto& c = Cfg();
    if (!c.gameplay_enabled || !c.stomp_kills || !Playing()) return 0;
    uint32_t tflags = 0;
    if (!game::ReadU32(type + game::kTypeFlags, tflags) || !(tflags & (1u << 28))) return 0;   // hazards still hurt
    uint8_t* elem = reinterpret_cast<uint8_t*>(const_cast<float*>(enemyPos)) - game::kElemPos;
    if (elem == g_graceElem && Now() < g_graceUntil) return 1;   // just bounced off it

    // Falling, feet above the creature's collision sphere centre.
    game::Vec3 vel{}, feet{};
    float yoff = 0.f, ey = 0.f;
    if (AirTime() <= 0.f || !game::GetVelocity(vel) || vel.y > -0.5f || !game::GetPos(feet)) return 0;
    game::ReadF(type + game::kTypeSphereYOff, yoff);
    if (!game::ReadF(enemyPos + 1, ey) || feet.y < ey + yoff) return 0;

    uint32_t ef = 0;
    if (!game::ReadU32(elem + game::kElemFlags, ef) || !game::WriteU32(elem + game::kElemFlags, ef | 1u)) return 0;
    float mul = g_jumpHeld ? 1.25f : 1.0f;
    if (ExpOn() && c.exp_super_bounce && g_jumpPressAt >= 0.0 && Now() - g_jumpPressAt <= 0.15) mul = 1.6f;
    if (Pounding()) { g_exp = Exp::None; mul = std::max(mul, 1.4f); ExpLog("pound landed on a creature"); }
    if (mul >= 1.6f) ExpLog("super bounce");
    vel.y = game::JumpForce() * mul;
    game::SetVelocity(vel);
    game::AllowDoubleJumpAgain();
    g_airDashUsed = false;
    g_dashJump = false;
    g_graceElem = elem;
    g_graceUntil = Now() + kStompGrace;
    const game::Vec3 at{ enemyPos[0], ey + yoff, enemyPos[2] };
    game::SpawnPresentSparkle(at, 0);
    game::PlaySound("Jumper_Action", &feet, 1.0f);
    if (++g_stomps <= 20) Log(LogLevel::Info, "stomp: creature defeated");
    return 1;
}

extern "C" __declspec(naked) void ScitStompThunk() {
    __asm {
        // [esp] ret, [esp+4] santaCenter*, [esp+8] enemyPos*; ecx = element type; xmm3 = radius
        push ecx
        push dword ptr [esp + 12]
        push dword ptr [esp + 12]
        call dword ptr [g_scitOrigHitTest]   // thiscall, ret 8
        pop ecx
        test al, al
        jz done
        push eax
        // An LTCG caller may keep values in xmm6/7 (HitTest only clobbers xmm0-5): preserve them.
        sub esp, 32
        movdqu xmmword ptr [esp], xmm6
        movdqu xmmword ptr [esp + 16], xmm7
        push dword ptr [esp + 44]            // enemyPos
        push ecx                             // type
        call ScitStompDecide
        movdqu xmm6, xmmword ptr [esp]
        movdqu xmm7, xmmword ptr [esp + 16]
        add esp, 32
        test eax, eax
        pop eax
        jz done
        xor eax, eax                         // stomp: "no hit"
    done:
        ret 8
    }
}

namespace {
bool PatchCall(uint32_t callRva, uint32_t targetRva, void* thunk) {
    uint8_t* call = game::Rva<uint8_t>(callRva);
    int32_t rel = 0;
    memcpy(&rel, call + 1, 4);
    if (call[0] != 0xE8 || call + 5 + rel != game::Rva<uint8_t>(targetRva)) return false;
    const int32_t newRel = int32_t(static_cast<uint8_t*>(thunk) - (call + 5));
    DWORD old = 0;
    if (!VirtualProtect(call + 1, 4, PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy(call + 1, &newRel, 4);
    VirtualProtect(call + 1, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), call, 5);
    return true;
}
} // namespace

void Install() {
    if (!game::Ready()) return;
    if (!game::CallsReady()) {
        Log(LogLevel::Warn, "Game functions differ from the known build: dash, bounce kills and gift finder disabled");
        return;
    }
    for (bool capsule : { true, false }) {
        int matches = 0;
        void** vtbl = FindCctVtable(capsule, matches);
        const char* name = capsule ? "capsule" : "box";
        if (!vtbl) { Log(LogLevel::Warn, "%s controller vtable not identified (%d candidates)", name, matches); continue; }
        Hooked& h = g_hooked[g_numHooked];
        h.vtbl = vtbl;
        h.orig = reinterpret_cast<MoveFn>(vtbl[kSlotMove]);
        h.getState = reinterpret_cast<GetStateFn>(vtbl[kSlotGetState]);
        if (game::PatchPointer(&vtbl[kSlotMove], reinterpret_cast<void*>(&HookMove))) {
            ++g_numHooked;
            Log(LogLevel::Info, "%s controller move hooked (dash, physics steps)", name);
        }
    }
    g_scitOrigHitTest = game::Rva(game::kRvaHitTest);
    if (PatchCall(game::kRvaHitTestCall, game::kRvaHitTest, reinterpret_cast<void*>(&ScitStompThunk)))
        Log(LogLevel::Info, "Enemy hit test hooked (bounce kills)");
    else
        Log(LogLevel::Warn, "Enemy hit test call differs: bounce kills unavailable");
}

void OnPad(const XINPUT_GAMEPAD& raw) { g_pad = raw.wButtons; g_padState = raw; }
XINPUT_GAMEPAD PadRaw() { return g_padState; }

void OnSchemeInput(uint32_t* out) {
    if (!out) return;
    const auto& c = Cfg();
    const bool focused = GameFocused();
    const WORD pad = g_pad.load();
    const bool dashHeld = (pad & XINPUT_GAMEPAD_RIGHT_SHOULDER) || (focused && KeyDown(VK_LSHIFT));
    const bool finderHeld = (pad & XINPUT_GAMEPAD_LEFT_SHOULDER) || (focused && KeyDown(VK_TAB));
    g_jumpHeld = (pad & XINPUT_GAMEPAD_A) || (focused && KeyDown(VK_SPACE));
    if (g_jumpHeld && !g_jumpHeldPrev) g_jumpPressAt = Now();
    g_jumpHeldPrev = g_jumpHeld;
    const bool poundHeld = (pad & XINPUT_GAMEPAD_B) || (focused && KeyDown(VK_LCONTROL));
    // 3D analog movement rewrites the game's tank input first (dash and dash-jump then read its "forward").
    analog::Frame();
    analog::FixOutput(out);
    travel::Update();
    if (!g_forceForward) g_forwardHeld = (out[0] & 2) != 0;

    static double lastStep = 0.0;
    const double now = Now();
    const float dt = float(std::fmin(0.1, std::fmax(0.0, now - lastStep)));
    lastStep = now;

    if (!Playing()) {
        ResetMoves();
        g_poundHeldPrev = poundHeld;
        g_dashHeldPrev = dashHeld;
        g_finderHeldPrev = finderHeld;
        FinderUpdate();
        return;
    }

    // Gift finder
    if (c.gameplay_enabled && c.gift_finder && finderHeld && !g_finderHeldPrev) FinderPress();
    g_finderHeldPrev = finderHeld;
    FinderUpdate();

    // Dash
    const bool airborne = AirTime() > 0.f;
    if (!airborne && g_wasAirborne) { g_airDashUsed = false; g_dashJump = false; }
    g_wasAirborne = airborne;
    if (g_cooldown > 0.f) g_cooldown -= dt;
    const bool on = c.gameplay_enabled && c.dash_enabled;
    if (!on) ResetDash();
    // Experimental: ground pound (air only; it outranks the dash).
    if (!ExpOn()) ResetExp();
    else if (Cfg().exp_ground_pound && poundHeld && !g_poundHeldPrev && airborne && AirTime() > 0.1f && !Pounding()) {
        if (g_dash != DashState::None) EndDash("pound");
        g_dashJump = false;
        g_hopActive = false;
        g_exp = Exp::PoundHover;
        g_expTime = 0.f;
        game::Vec3 feet{};
        if (game::GetPos(feet)) game::PlaySound("Player_Jump_2nd", &feet, 0.8f);
        ExpLog("pound start");
    }
    g_poundHeldPrev = poundHeld;
    if (on && dashHeld && !g_dashHeldPrev && g_dash == DashState::None && g_cooldown <= 0.f && !Pounding()) {
        if (!airborne) StartDash(true);
        else if (!g_airDashUsed) StartDash(false);
    }
    if (g_dash == DashState::Ground && !dashHeld) g_dashReleased = true;
    g_dashHeldPrev = dashHeld;

    // A ground dash runs Santa's own run (animation, footsteps): report "forward" to the game.
    g_forceForward = g_dash == DashState::Ground;
    if (g_forceForward) out[0] = (out[0] | 2u) & ~4u;
}

bool TryWallJump() {
    const auto& c = Cfg();
    if (!ExpOn() || !c.exp_wall_jump || !Playing() || Pounding()) return false;
    if (AirTime() <= 0.05f || g_wallAt < 0.0 || Now() - g_wallAt > 0.15 || g_wallJumps >= 3) return false;
    uint8_t* pl = game::Player();
    if (!pl) return false;
    if (g_dash != DashState::None) EndDash("wall jump");
    g_dashJump = false;
    g_hopActive = false;
    const game::Vec3 v{ g_wallNX * kKickOut, game::JumpForce() * 0.95f, g_wallNZ * kKickOut };
    if (!game::SetVelocity(v)) return false;
    game::WriteF(pl + game::kPlayerYaw, exp::YawFacing(g_wallNX, g_wallNZ));
    game::WriteF(pl + game::kPlayerYawVel, 0.f);
    game::AllowDoubleJumpAgain();
    g_exp = Exp::WallKick;
    g_expTime = 0.f;
    g_kickX = g_wallNX;
    g_kickZ = g_wallNZ;
    g_wallAt = -1.0;
    ++g_wallJumps;
    game::Vec3 feet{};
    if (game::GetPos(feet)) {
        game::SpawnPresentSparkle(feet, 1);
        game::PlaySound("Player_Jump_2nd", &feet, 0.8f);
    }
    ExpLog("wall jump %d", g_wallJumps);
    return true;
}

uint32_t PhysicsSteps() { return g_steps.load(); }
bool StepCounterLive() { return g_numHooked > 0; }
FinderView Finder() {
    // Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=finder shows a sample finder.
    static const int preview = [] {
        char buf[32]{};
        return GetEnvironmentVariableA("SCIT_UI_PREVIEW", buf, sizeof buf) && strstr(buf, "finder") ? 1 : 0;
    }();
    if (preview) {
        FinderView v;
        v.visible = true;
        v.fade = 1.f;
        v.angle_deg = 35.f;
        v.distance = 27.f;
        v.height = 4.f;
        v.hidden = true;
        v.left = 9;
        v.variant = 2;
        return v;
    }
    return g_view;
}
DashView Dash() { return { g_dash != DashState::None, !g_airDashUsed }; }

} // namespace scit::gameplay::moves
