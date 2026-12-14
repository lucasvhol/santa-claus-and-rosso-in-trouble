// See world_camera.hpp.
#include "rendering/world_camera.hpp"
#include "core/config.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"

#include <cmath>
#include <cstring>

namespace scit::rendering::world_camera {
namespace {

struct Mat { float m[16]; };
struct Cand { Mat mat; int reg; int count; };
constexpr int kMaxCands = 48;
Cand g_cands[kMaxCands];
int g_numCands = 0;

Mat g_view{}, g_proj{};             // fixed-function camera, if the game ever uses it
bool g_haveView = false, g_haveProj = false;

Mat g_vp{};
bool g_vpRows = true;               // true: clip_j = sum_i p_i * m[i*4+j] (registers are rows)
bool g_ready = false;
int g_lockReg = -1;
bool g_lockRows = true;
int g_lockStreak = 0;
bool g_logged = false, g_confirmed = false;
int g_misses = 0;
game::Vec3 g_lockPos{};
float g_camDist = 1.f, g_camHeight = 1.f;
bool g_wanted = false;

bool ClipOf(const Mat& M, bool rows, const game::Vec3& p, float c[4]) {
    const float v[4] = { p.x, p.y, p.z, 1.f };
    for (int j = 0; j < 4; ++j) {
        float s = 0.f;
        for (int i = 0; i < 4; ++i) s += v[i] * (rows ? M.m[i * 4 + j] : M.m[j * 4 + i]);
        c[j] = s;
    }
    return std::isfinite(c[0]) && std::isfinite(c[1]) && std::isfinite(c[3]);
}

// Santa (feet + 1 m) ahead, near the middle, at about the camera's distance (offset 0 / 3 / -7, times
// the mod's camera options); 2 m above him higher on screen.
bool LooksLikeCamera(const Mat& M, bool rows, const game::Vec3& santa) {
    float a[4], b[4];
    game::Vec3 mid = santa; mid.y += 1.f;
    game::Vec3 up = santa;  up.y += 3.f;
    if (!ClipOf(M, rows, mid, a) || !ClipOf(M, rows, up, b)) return false;
    const float h = 3.f * g_camHeight, d = 7.f * g_camDist;
    const float expected = std::sqrt(h * h + d * d);
    if (a[3] < expected * 0.45f || a[3] > expected * 1.8f + 2.f || b[3] < 0.5f) return false;
    const float ax = a[0] / a[3], ay = a[1] / a[3], by = b[1] / b[3];
    if (std::fabs(ax) > 0.6f || ay < -0.95f || ay > 0.6f) return false;
    return by > ay + 0.02f;
}

void Record(int reg, const float* f) {
    for (int i = 0; i < g_numCands; ++i)
        if (g_cands[i].reg == reg && !memcmp(g_cands[i].mat.m, f, sizeof(Mat))) { ++g_cands[i].count; return; }
    if (g_numCands >= kMaxCands) return;
    Cand& c = g_cands[g_numCands++];
    memcpy(c.mat.m, f, sizeof(Mat));
    c.reg = reg;
    c.count = 1;
}

Mat Mul(const Mat& a, const Mat& b) {
    Mat r{};
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) {
            float s = 0;
            for (int k = 0; k < 4; ++k) s += a.m[i * 4 + k] * b.m[k * 4 + j];
            r.m[i * 4 + j] = s;
        }
    return r;
}

} // namespace

// Several per draw call, thousands per frame: once the camera's register is known, only an upload that
// covers it is looked at.
void SetWanted(bool wanted) { g_wanted = wanted; }

void OnSetVertexShaderConstantF(UINT start, const float* data, UINT count) {
    if (!data || !g_wanted) return;
    if (g_ready && g_lockReg >= 0) {
        const UINT reg = UINT(g_lockReg);
        if (reg >= start && reg + 4 <= start + count && (reg - start) % 4 == 0) {
            __try { Record(g_lockReg, data + (reg - start) * 4); }
            __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
        return;
    }
    if (count >= 4 && start < 64)
        for (UINT k = 0; k + 4 <= count && k < 16; k += 4) {
            __try { Record(int(start + k), data + k * 4); }
            __except (EXCEPTION_EXECUTE_HANDLER) { break; }
        }
}

void OnSetTransform(D3DTRANSFORMSTATETYPE t, const D3DMATRIX* m) {
    if (!m) return;
    if (t == D3DTS_VIEW) { memcpy(g_view.m, m, sizeof(Mat)); g_haveView = true; }
    else if (t == D3DTS_PROJECTION) { memcpy(g_proj.m, m, sizeof(Mat)); g_haveProj = true; }
}

void OnFrameEnd(const core::ModConfig& cfg) {
    if (!g_wanted) { g_ready = false; g_numCands = 0; g_lockStreak = 0; return; }
    g_camDist = cfg.camera_enabled ? cfg.camera_distance : 1.f;
    g_camHeight = cfg.camera_enabled ? cfg.camera_height : 1.f;
    game::Vec3 santa{};
    const bool haveSanta = game::InLevel() && game::GetPos(santa);
    int best = -1;
    bool bestRows = true;
    if (haveSanta) {
        for (int i = 0; i < g_numCands; ++i)
            for (int r = 0; r < 2; ++r) {
                const bool rows = r == 0;
                if (!LooksLikeCamera(g_cands[i].mat, rows, santa)) continue;
                const bool locked = g_cands[i].reg == g_lockReg && rows == g_lockRows;
                const bool bestLocked = best >= 0 && g_cands[best].reg == g_lockReg && bestRows == g_lockRows;
                if (best < 0 || locked || (g_cands[i].count > g_cands[best].count && !bestLocked)) { best = i; bestRows = rows; }
            }
        if (best < 0 && g_haveView && g_haveProj) {
            const Mat vp = Mul(g_view, g_proj);
            if (LooksLikeCamera(vp, true, santa)) { g_vp = vp; g_vpRows = true; g_ready = true; g_misses = 0; }
        }
    }
    if (best >= 0) {
        g_vp = g_cands[best].mat;
        g_vpRows = bestRows;
        if (g_cands[best].reg == g_lockReg && bestRows == g_lockRows) ++g_lockStreak;
        else { g_lockReg = g_cands[best].reg; g_lockRows = bestRows; g_lockStreak = 1; g_lockPos = santa; g_confirmed = false; }
        // Confirmed once it still fits after Santa moved 5 m: the camera follows him, a stray matrix does not.
        const float mx = santa.x - g_lockPos.x, my = santa.y - g_lockPos.y, mz = santa.z - g_lockPos.z;
        if (!g_confirmed && mx * mx + my * my + mz * mz > 25.f) g_confirmed = true;
        g_ready = g_lockStreak >= 30 && g_confirmed;
        g_misses = 0;
        if (g_ready && !g_logged) {
            g_logged = true;
            diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "camera",
                                                "view-projection found at c%d (%s layout, %d draws)", g_lockReg, g_lockRows ? "row" : "column",
                                                g_cands[best].count);
        }
    } else if (++g_misses > 20) {
        g_ready = false;   // menus, loading: no trustworthy camera
    }
    g_numCands = 0;
}

bool Ready() { return g_ready; }

bool Project(const game::Vec3& p, float W, float H, float& x, float& y, bool* onScreen) {
    if (!g_ready) return false;
    float c[4];
    if (!ClipOf(g_vp, g_vpRows, p, c) || c[3] < 0.05f) return false;
    const float nx = c[0] / c[3], ny = c[1] / c[3];
    x = (nx * 0.5f + 0.5f) * W;
    y = (1.f - (ny * 0.5f + 0.5f)) * H;
    if (onScreen) *onScreen = nx >= -1.f && nx <= 1.f && ny >= -1.f && ny <= 1.f;
    return true;
}

} // namespace scit::rendering::world_camera
