#include "gameplay/camera_control.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/analog_move.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/ride.hpp"
#include "night/night.hpp"
#include "shooter/shooter.hpp"
#include "menu/native_menu.hpp"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <cstring>

namespace scit::gameplay {
namespace {

using diagnostics::LogLevel;

constexpr uint32_t kRvaCameraCall = 0x53B2E;     // E8 rel32 -> Camera::Update, its only caller
constexpr uint32_t kRvaCameraUpdate = 0x241A0;   // thiscall Camera::Update(player, ?, world) ret 0xC, dt in xmm1
constexpr uint32_t kCamFovRadians = 0x24;

bool Near(float a, float b) { return std::fabs(a - b) < 0.01f; }

double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}

// ---- smooth follow ----------------------------------------------------------------------------------
float g_smooth[4] = {};      // x, y, z, yaw the camera is given
bool g_haveSmooth = false;
double g_lastTime = 0.0;
uint8_t* g_swapPlayer = nullptr;
float g_real[5] = {};        // x, y, z, yaw, air time put back after the update

float WrapDeg(float a) {
    while (a > 180.f) a -= 360.f;
    while (a < -180.f) a += 360.f;
    return a;
}

} // namespace

extern "C" void* g_scitCameraUpdate = nullptr;

extern "C" void __cdecl ScitCameraBefore() {
    g_swapPlayer = nullptr;
    const auto& cfg = core::PluginMain::Instance().GetConfig();
    uint8_t* pl = game::Player();
    float p[4] = {}, air = 0.f, death = -1.f;
    if (!pl || !game::ReadF(pl + game::kPlayerPos, p[0]) || !game::ReadF(pl + game::kPlayerPos + 4, p[1]) ||
        !game::ReadF(pl + game::kPlayerPos + 8, p[2]) || !game::ReadF(pl + game::kPlayerYaw, p[3]) ||
        !game::ReadF(pl + game::kPlayerAirTime, air)) {
        g_haveSmooth = false;
        return;
    }
    // 3D analog movement: the camera looks along the mod's camera yaw, not Santa's facing.
    float camYaw = p[3];
    const bool analogCam = analog::CameraYaw(camYaw);
    const bool smoothing = cfg.camera_smoothing > 0.01f;
    memcpy(g_real, p, sizeof p);
    const bool riding = ride::Active();          // v42: on a moving platform it follows him where he is drawn
    if (riding) {
        const ride::V3 o = ride::Offset();
        p[0] += float(o.x);
        p[1] += float(o.y);
        p[2] += float(o.z);
    }
    float out[4] = { p[0], p[1], p[2], camYaw };
    float outAir = air;

    if (smoothing) {
        game::ReadF(pl + game::kPlayerDeath, death);
        // Santa moves only in the game's fixed physics steps (60 Hz), but the camera updates every drawn frame.
        // A camera that glided between steps made Santa jitter on screen at 144 fps, so the smoothing advances
        // exactly with his steps: no step this frame, no camera movement.
        const double now = Now();
        float dt = float(now - g_lastTime);
        g_lastTime = now;
        if (!(dt > 0.f && dt < 0.1f)) dt = 1.f / 60.f;
        static uint32_t lastSteps = 0;
        const uint32_t steps = moves::PhysicsSteps();
        const uint32_t newSteps = steps - lastSteps;
        lastSteps = steps;
        if (moves::StepCounterLive() && !riding) dt = float(newSteps > 6 ? 6 : newSteps) / 60.f;

        const float dx = p[0] - g_smooth[0], dy = p[1] - g_smooth[1], dz = p[2] - g_smooth[2];
        // Respawn, teleport, level start or dying: snap instead of gliding across the level.
        if (!g_haveSmooth || dx * dx + dy * dy + dz * dz > 9.f || death >= 0.f || menu::IsOpen()) {
            memcpy(g_smooth, out, sizeof g_smooth);
            g_haveSmooth = true;
        } else {
            // Light 0.33 -> 12/s, Medium 0.66 -> 7/s, Strong 1.0 -> 4/s.
            const float rate = 15.f - 11.f * std::fmin(1.f, cfg.camera_smoothing);
            const float k = dt > 0.f ? 1.f - std::exp(-rate * dt) : 0.f;
            const float ky = dt > 0.f ? 1.f - std::exp(-rate * 0.6f * dt) : 0.f;   // a little softer vertically (jumps)
            g_smooth[0] += dx * k;
            g_smooth[1] += dy * ky;
            g_smooth[2] += dz * k;
            // The analog camera yaw is already smooth (the player turns it); Santa's own yaw gets smoothed.
            g_smooth[3] = analogCam ? camYaw : WrapDeg(g_smooth[3] + WrapDeg(camYaw - g_smooth[3]) * k);
            memcpy(out, g_smooth, sizeof out);
            outAir = 0.f;   // no pitch swing in long jumps
        }
    } else {
        g_haveSmooth = false;
        if (!analogCam && !riding) return;
    }

    g_real[4] = air;
    g_swapPlayer = pl;
    game::WriteF(pl + game::kPlayerPos, out[0]);
    game::WriteF(pl + game::kPlayerPos + 4, out[1]);
    game::WriteF(pl + game::kPlayerPos + 8, out[2]);
    game::WriteF(pl + game::kPlayerYaw, out[3]);
    game::WriteF(pl + game::kPlayerAirTime, outAir);
}

extern "C" void __cdecl ScitCameraAfter() {
    uint8_t* pl = g_swapPlayer;
    if (pl) {
        g_swapPlayer = nullptr;
        game::WriteF(pl + game::kPlayerPos, g_real[0]);
        game::WriteF(pl + game::kPlayerPos + 4, g_real[1]);
        game::WriteF(pl + game::kPlayerPos + 8, g_real[2]);
        game::WriteF(pl + game::kPlayerYaw, g_real[3]);
        game::WriteF(pl + game::kPlayerAirTime, g_real[4]);
    }
    if (shooter::Active()) {   // v54 Blizzard: the eye at his head
        auto* world = static_cast<uint8_t*>(game::World());
        void* cam = nullptr;
        if (world && game::ReadPtr(world + game::kWorldCamera, cam) && cam) shooter::Camera(static_cast<uint8_t*>(cam));
    }
    if (night::Active()) {   // v60 Long Night: high above him
        auto* world = static_cast<uint8_t*>(game::World());
        void* cam = nullptr;
        if (world && game::ReadPtr(world + game::kWorldCamera, cam) && cam) night::Camera(static_cast<uint8_t*>(cam));
    }
}

extern "C" __declspec(naked) void ScitCameraThunk() {
    __asm {
        // ECX is the camera, XMM1 is dt, three stack arguments (callee pops them).
        push ecx
        sub esp, 16
        movdqu xmmword ptr [esp], xmm1
        call ScitCameraBefore
        movdqu xmm1, xmmword ptr [esp]
        add esp, 16
        pop ecx
        push dword ptr [esp + 12]
        push dword ptr [esp + 12]
        push dword ptr [esp + 12]
        call dword ptr [g_scitCameraUpdate]
        push eax
        call ScitCameraAfter
        pop eax
        ret 12
    }
}

CameraControl& CameraControl::Instance() {
    static CameraControl inst;
    return inst;
}

void CameraControl::InstallHook() {
    auto& log = diagnostics::Logger::Instance();
    if (!game::Ready()) return;
    uint8_t* call = game::Rva<uint8_t>(kRvaCameraCall);
    int32_t rel = 0;
    memcpy(&rel, call + 1, 4);
    if (call[0] != 0xE8 || call + 5 + rel != game::Rva<uint8_t>(kRvaCameraUpdate)) {
        log.Log(LogLevel::Warn, "camera", "Camera call site differs: smooth follow unavailable");
        return;
    }
    g_scitCameraUpdate = game::Rva(kRvaCameraUpdate);
    const int32_t newRel = int32_t(reinterpret_cast<uint8_t*>(&ScitCameraThunk) - (call + 5));
    DWORD old = 0;
    if (!VirtualProtect(call + 1, 4, PAGE_EXECUTE_READWRITE, &old)) return;
    memcpy(call + 1, &newRel, 4);
    VirtualProtect(call + 1, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), call, 5);
    log.Log(LogLevel::Info, "camera", "Camera update hooked (smooth follow)");
}

// Finds CameraFOV and CameraPositionOffset in a settings object: at their known offsets, else by value.
bool CameraControl::Locate(unsigned char* s) {
    float v[0x80];
    for (int i = 0; i < 0x80; ++i) if (!game::ReadF(s + i * 4, v[i])) return false;
    fov_at_ = offset_at_ = -1;
    auto offsetLooksRight = [&](int i) { return Near(v[i], 0.f) && v[i + 1] > 0.5f && v[i + 1] < 20.f && v[i + 2] < -0.5f && v[i + 2] > -40.f; };
    if (v[0xF8 / 4] > 20.f && v[0xF8 / 4] < 170.f) fov_at_ = 0xF8;
    if (offsetLooksRight(0x9C / 4)) offset_at_ = 0x9C;
    for (int i = 0; i < 0x80 - 2; ++i) {
        if (fov_at_ < 0 && Near(v[i], 100.f)) fov_at_ = i * 4;
        if (offset_at_ < 0 && Near(v[i], 0.f) && Near(v[i + 1], 3.f) && Near(v[i + 2], -7.f)) offset_at_ = i * 4;
    }
    auto& log = diagnostics::Logger::Instance();
    if (fov_at_ < 0 || offset_at_ < 0) {
        log.Log(LogLevel::Warn, "camera", "Camera settings %p not recognised; dump:", static_cast<void*>(s));
        for (int r = 0; r < 0x80; r += 8) {
            char line[160];
            int n = snprintf(line, sizeof line, "  +%03X:", r * 4);
            for (int k = 0; k < 8; ++k) n += snprintf(line + n, sizeof line - size_t(n), " %8.3f", v[r + k]);
            log.Log(LogLevel::Warn, "camera", "%s", line);
        }
        return false;
    }
    vanilla_fov_ = v[fov_at_ / 4];
    for (int k = 0; k < 3; ++k) vanilla_offset_[k] = v[offset_at_ / 4 + k];
    log.Log(LogLevel::Info, "camera", "Camera settings found (FOV %.1f at +0x%X, offset %.2f %.2f %.2f at +0x%X): live camera on",
            vanilla_fov_, fov_at_, vanilla_offset_[0], vanilla_offset_[1], vanilla_offset_[2], offset_at_);
    return true;
}

void CameraControl::UpdateFrame(const core::ModConfig& cfg) {
    if (!game::Ready()) return;
    auto* world = static_cast<uint8_t*>(game::World());
    void *camV = nullptr, *sV = nullptr;
    if (!world || !game::ReadPtr(world + game::kWorldCamera, camV) || !camV ||
        !game::ReadPtr(static_cast<uint8_t*>(camV) + 0x1C, sV) || !sV) return;
    auto* cam = static_cast<uint8_t*>(camV);
    auto* s = static_cast<uint8_t*>(sV);
    if (s != settings_) {
        if (s == rejected_) return;
        written_ = false;
        settings_ = nullptr;
        if (!Locate(s)) { rejected_ = s; return; }
        settings_ = s;
    }
    const bool changed = std::fabs(cfg.fov_degrees - 100.f) > 0.1f || std::fabs(cfg.camera_distance - 1.f) > 0.01f ||
                         std::fabs(cfg.camera_height - 1.f) > 0.01f;
    if (!changed && !written_ && !shooter::Active()) return;
    // The menu's "100" is the game's own value, whatever global.txt says.
    const float fov = shooter::Fov(std::fabs(cfg.fov_degrees - 100.f) > 0.1f ? cfg.fov_degrees : vanilla_fov_);   // v62: the scope
    const float off[3] = { vanilla_offset_[0], vanilla_offset_[1] * cfg.camera_height, vanilla_offset_[2] * cfg.camera_distance };
    float cur = 0.f;
    if (game::ReadF(s + fov_at_, cur) && std::fabs(cur - fov) > 0.01f) game::WriteF(s + fov_at_, fov);
    if (game::ReadF(cam + kCamFovRadians, cur) && std::fabs(cur - fov * 0.017453292f) > 0.0001f)
        game::WriteF(cam + kCamFovRadians, fov * 0.017453292f);
    for (int k = 0; k < 3; ++k) {
        if (game::ReadF(s + offset_at_ + 4 * k, cur) && std::fabs(cur - off[k]) > 0.001f) game::WriteF(s + offset_at_ + 4 * k, off[k]);
    }
    written_ = changed;
}

} // namespace scit::gameplay
