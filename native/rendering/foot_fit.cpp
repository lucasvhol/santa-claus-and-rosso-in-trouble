// See foot_fit.hpp.
#include "rendering/foot_fit.hpp"

#include "anim/foot_fit_math.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/scene_ray.hpp"
#include "menu/menu_files.hpp"
#include "rendering/partner_santa.hpp"

#include <windows.h>

#include <cmath>
#include <string>
#include <vector>

namespace scit::rendering::foot_fit {
namespace {

namespace ff = anim::footfit;
namespace sk = anim::skin;
using diagnostics::LogLevel;
constexpr float kScale = 1.5f;             // character.txt VisualScaling
constexpr float kRad = 0.01745329f;

template <class... A> void Log(const char* f, A... a) { diagnostics::Logger::Instance().Log(LogLevel::Info, "feet", f, a...); }

ff::Bind g_bind;
int g_bindState = 0;                       // 0 not read, 1 ready, -1 unreadable
bool Ready() {
    if (g_bindState) return g_bindState > 0;
    g_bindState = -1;
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe;
    dir = dir.substr(0, dir.find_last_of(L"\\/"));
    std::string crf, why;
    std::vector<std::array<float, 16>> inverse;
    if (!menu::PakReadFile(dir + L"\\data_assets_win32.pak", "assets/santa_claus_01.crf", crf) || !sk::ReadBindMatrices(crf, inverse, why) || inverse.size() != 48) {
        Log("Santa's skeleton is unreadable: his feet stay as the game has them");
        return false;
    }
    g_bind = ff::BindPositions(inverse);
    g_bindState = 1;
    return true;
}

// Where the boots were in the last picture, as drawn by the game (model units, from his feet).
struct Boot { ff::V ankle, ball; };
Boot g_boot[2] = { { { 0.136f, 0.111f, 0.037f }, { 0.151f, 0.007f, -0.052f } }, { { -0.133f, 0.111f, 0.037f }, { -0.185f, 0.007f, -0.037f } } };
ff::Follow g_follow;
float g_weight = 0.f;
float g_rest = 0.f;                        // how high the rays find a flat floor under him (the controller's skin)
double g_stepAt = -10.0;
float g_facing = 180.f;                    // degrees from his yaw to the model's
bool g_logged = false, g_loggedOdd = false, g_loggedFit = false;

double Now() { return double(GetTickCount64()) / 1000.0; }
// Model axes -> the level's, for his yaw now.
ff::V ToLevel(ff::V p, float yaw) {
    const float a = (yaw + g_facing) * kRad, c = std::cos(a), s = std::sin(a);
    return { c * p[0] + s * p[2], p[1], -s * p[0] + c * p[2] };
}
ff::V ToModel(ff::V p, float yaw) {
    const float a = (yaw + g_facing) * kRad, c = std::cos(a), s = std::sin(a);
    return { c * p[0] - s * p[2], p[1], s * p[0] + c * p[2] };
}

// ---- one draw ----
std::vector<float> g_regs;
const float* g_old = nullptr;
UINT g_start = 0, g_count = 0;

} // namespace

void Step(void* controller, const game::Vec3& feet, float speed, bool on, bool level, float dt) {
    const bool want = core::PluginMain::Instance().GetConfig().feet_ground && on && game::ray::Usable() && Ready();
    g_weight = std::clamp(g_weight + (want ? dt / 0.12f : -dt / 0.08f), 0.f, 1.f);
    g_stepAt = Now();
    if (g_weight <= 0.f) { g_follow = {}; return; }
    float yaw = 0.f;
    uint8_t* pl = game::Player();
    if (!pl || !game::ReadF(pl + game::kPlayerYaw, yaw)) return;
    ff::Ground to[2];
    if (want && !level) {
        ff::Probe probe[2][2];
        ff::V at[2][3];
        for (int s = 0; s < 2; ++s) {
            const ff::V ankle = ToLevel(g_boot[s].ankle * kScale, yaw), ball = ToLevel(g_boot[s].ball * kScale, yaw);
            ff::V toe = ball - ankle;
            toe[1] = 0.f;
            at[s][0] = ankle - ff::Norm(toe) * 0.06f;   // the heel
            at[s][1] = ball;
            at[s][2] = ankle;
            for (int k = 0; k < 2; ++k) {
                game::ray::Hit h;
                const int r = game::ray::Cast(controller, feet.x + at[s][k][0], feet.y + 0.45f, feet.z + at[s][k][2], 0.f, -1.f, 0.f, 0.85f, h);
                if (r < 0) return;
                ff::Probe& p = probe[s][k];
                p.hit = r > 0;
                p.up = 0.45f - h.dist - g_rest;
                p.n = { h.nx, h.ny, h.nz };
            }
        }
        // On an even floor the rays say how high he floats over it: that counts as no difference.
        const bool flat = ff::Even(probe);
        if (flat && std::fabs(probe[0][0].up + g_rest) < 0.06f) g_rest += (probe[0][0].up) * (1.f - std::exp(-dt / 0.1f));
        for (int s = 0; s < 2; ++s) {
            to[s] = flat ? ff::Ground{} : ff::Choose(probe[s][0], probe[s][1], at[s][0], at[s][1], at[s][2]);
            if (to[s].n[1] > 0.9985f) to[s].up *= 1.f - 0.65f * ff::Ease(3.5f, 8.f, speed);   // running over steps: calmer
            to[s].n = ToModel(to[s].n, yaw);
        }
        if (!g_loggedFit && !flat && speed < 0.5f) {
            g_loggedFit = true;
            Log("standing on uneven ground: left %+.2f m, right %+.2f m, floor at %+.3f m", double(to[0].up), double(to[1].up), double(g_rest));
        }
    }
    g_follow.Step(to, dt);
}

void BeforeDraw(IDirect3DDevice9* dev, UINT numVertices, UINT primCount) {
    g_old = nullptr;
    const auto& cfg=core::PluginMain::Instance().GetConfig();
    const bool plus=cfg.plusSuit && !cfg.fpsShell;
    if (!partner_santa::IsSantaDraw(numVertices, primCount) || (!cfg.feet_ground && !plus) || !game::InLevel() || !Ready()) return;
    partner_santa::BoneBlock b;
    if (!partner_santa::Bones(b)) return;
    const int per = sk::RegsPerBone(b.layout);
    const UINT n = b.count / UINT(per);
    std::vector<sk::Bone34> m(n);
    for (UINT i = 0; i < n; ++i) sk::ReadBone(b.layout, b.regs + size_t(i) * size_t(per) * 4, m[i]);
    const bool ok = ff::IsSkeleton(m, g_bind);
    if (!ok) {
        if (!g_loggedOdd) { g_loggedOdd = true; Log("a draw of Santa with other bones (%u at c%u): left as it is", n, b.start); }
        return;
    }
    const float s = ff::ScaleOf(m[ff::kPelvis]);
    for (int k = 0; k < 2; ++k) {
        const ff::Leg leg = ff::LegOf(m, g_bind, k);
        g_boot[k] = { leg.ankle * (1.f / s), leg.ball * (1.f / s) };
    }
    if (b.facingKnown) g_facing = b.facing;
    if (!g_logged) {
        g_logged = true;
        Log("bones understood (%u at c%u, scale %.2f); the model faces %.0f degrees from his yaw%s", n, b.start, double(s), double(g_facing), b.facingKnown ? "" : " (assumed)");
    }
    const float w = g_weight * g_weight * (3.f - 2.f * g_weight);
    const bool fit=cfg.feet_ground && w>.001f && (Now()-g_stepAt<=.5 || game::Paused()) && !g_follow.Flat();
    if(!fit && !plus)return;
    ff::Ground g[2];
    for (int k = 0; k < 2; ++k) {
        const ff::Ground& f = g_follow.now[k];
        g[k] = { f.up / kScale * s * w, ff::Norm(ff::V{ f.n[0] * w, f.n[1], f.n[2] * w }) };
    }
    if(fit)ff::Fit(m, g_bind, g);
    if(plus)ff::Tailor(m,g_bind);
    g_regs.assign(b.regs, b.regs + size_t(b.count) * 4);
    for (UINT i = 0; i < n; ++i) sk::WriteBone(b.layout, m[i], g_regs.data() + size_t(i) * size_t(per) * 4);
    if (FAILED(dev->SetVertexShaderConstantF(b.start, g_regs.data(), b.count))) return;
    g_old = b.regs;
    g_start = b.start;
    g_count = b.count;
}

void AfterDraw(IDirect3DDevice9* dev) {
    if (g_old) dev->SetVertexShaderConstantF(g_start, g_old, g_count);
    g_old = nullptr;
}

} // namespace scit::rendering::foot_fit
