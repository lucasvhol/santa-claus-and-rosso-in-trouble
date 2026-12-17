#include "gameplay/strafe.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"

namespace scit::gameplay::strafe {
namespace {

constexpr uint32_t kRvaTurn = 0x885C0;                           // cdecl (3 x 3 matrix*, axis, radians)
constexpr uint32_t kRvaGroundCall = 0x285C8, kRvaAirCall = 0x28446;
// The key table: one counter a key, > 0 while held (DirectInput codes at 0x686CC0).
constexpr uint32_t kKeyA = 0x34, kKeyD = 0x40, kKeyCtrl = 0x130, kKeyAlt = 0x138;   // with Ctrl or Alt the game ignores its keys
constexpr uint32_t kForward = 2u, kBack = 4u;

bool g_installed = false, g_hidden = false, g_logged = false;
int32_t g_a = 0, g_d = 0;
int g_x = 0;
Plan g_plan;

using PFN_Turn = void*(__cdecl*)(void* out, int axis, float radians);
void* __cdecl HookTurn(void* out, int axis, float radians) {
    if (g_plan.on) radians -= g_plan.turn * 0.017453292f;        // the game passes minus the yaw
    return reinterpret_cast<PFN_Turn>(game::Rva(kRvaTurn))(out, axis, radians);
}

bool On() {
    const auto& c = core::PluginMain::Instance().GetConfig();
    return g_installed && c.gameplay_enabled && c.key_strafe && !c.free_move;
}

} // namespace

void Install() {
    if (!game::Ready()) return;
    g_installed = game::PatchCall(kRvaGroundCall, kRvaTurn, reinterpret_cast<void*>(&HookTurn)) &&
                  game::PatchCall(kRvaAirCall, kRvaTurn, reinterpret_cast<void*>(&HookTurn));
    diagnostics::Logger::Instance().Log(g_installed ? diagnostics::LogLevel::Info : diagnostics::LogLevel::Warn, "strafe",
                                        g_installed ? "sidestep hooked" : "sidestep off (the game's code differs)");
}

void Before(uint8_t* keys) {
    g_x = 0;
    g_hidden = false;
    if (!On() || !keys || !game::InLevel()) return;
    int32_t ctrl = 0, alt = 0;
    if (!game::ReadI32(keys + kKeyA, g_a) || !game::ReadI32(keys + kKeyD, g_d)) return;
    game::ReadI32(keys + kKeyCtrl, ctrl);
    game::ReadI32(keys + kKeyAlt, alt);
    if (ctrl <= 0 && alt <= 0) g_x = (g_d > 0 ? 1 : 0) - (g_a > 0 ? 1 : 0);
    game::WriteI32(keys + kKeyA, 0);
    game::WriteI32(keys + kKeyD, 0);
    g_hidden = true;
}

void After(uint8_t* keys) {
    if (!g_hidden) return;
    game::WriteI32(keys + kKeyA, g_a);
    game::WriteI32(keys + kKeyD, g_d);
    g_hidden = false;
}

void Finish(uint32_t* out, bool can) {
    g_plan = {};
    if (!out || !can || !g_x || !On()) return;
    g_plan = Make(g_x, int((out[0] & kForward) != 0) - int((out[0] & kBack) != 0));
    out[0] &= ~(kForward | kBack);
    out[0] |= g_plan.forward ? kForward : kBack;
    if (!g_logged) {
        g_logged = true;
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "strafe", "sidestep used");
    }
}

bool Active() { return g_plan.on; }
float Travel() { return g_plan.travel; }

} // namespace scit::gameplay::strafe
