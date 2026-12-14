// See world_camera.hpp.
#include "rendering/world_camera.hpp"
#include "core/config.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace scit::rendering::world_camera {
namespace {

struct Mat { float m[16]; };   // row-vector convention: clip = p * M
struct Cand { Mat mat; int reg; const float* src; };
constexpr int kMaxCands = 256;
Cand g_cands[kMaxCands];
int g_numCands = 0;

bool g_wanted = false;
bool g_haveView = false;
Mat g_view{}, g_viewInv{};
float g_fov = 0.f;               // radians, from the camera
float g_aspect = 0.f;            // of the last Project call

// v11.1: the game's own view x projection of this frame, recognised by what it does to the camera's eye
// and target (the target lands on screen at the camera's distance, the eye at depth 0), whatever its form.
bool g_haveVP = false;
Mat g_vp{};
int g_vpReg = -1, g_vpLayout = -1;
double g_vpFrames = 0;
bool g_loggedVP = false, g_loggedNoVP = false;
int g_framesNoVP = 0;
// v11.5: where the game keeps that matrix (the upload's source, if not on the stack): read every frame, so
// it is there even when no effect uploads it.
const float* g_vpSrc = nullptr;
int g_vpSrcLayout = 0;
bool OnStack(const void* p) {
    const auto* tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    return p >= tib->StackLimit && p < tib->StackBase;
}
bool ReadMat(const float* src, Mat& m) {
    __try { memcpy(m.m, src, sizeof m.m); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    for (float f : m.m) if (!std::isfinite(f)) return false;
    return true;
}

bool g_calibrated = false;
Mat g_proj{};                    // measured projection
float g_calFov = 0.f, g_calAspect = 0.f;
int g_framesWithout = 0;
bool g_loggedCal = false, g_loggedFallback = false, g_loggedCam = false;

void Log(const char* fmt, double a = 0, double b = 0, double c = 0, double d = 0) {
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "camera", fmt, a, b, c, d);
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
Mat Transposed(const Mat& a) {
    Mat r{};
    for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) r.m[i * 4 + j] = a.m[j * 4 + i];
    return r;
}

// The look-at view (left-handed, y up) and its inverse.
bool BuildView(const game::Vec3& eye, const game::Vec3& at) {
    float zx = at.x - eye.x, zy = at.y - eye.y, zz = at.z - eye.z;
    const float zl = std::sqrt(zx * zx + zy * zy + zz * zz);
    if (!(zl > 0.05f) || !std::isfinite(zl)) return false;
    zx /= zl; zy /= zl; zz /= zl;
    float xx = zz, xy = 0.f, xz = -zx;   // up x z, up = (0, 1, 0)
    const float xl = std::sqrt(xx * xx + xz * xz);
    if (xl < 1e-4f) return false;        // looking straight up or down
    xx /= xl; xz /= xl;
    const float yx = zy * xz - zz * xy, yy = zz * xx - zx * xz, yz = zx * xy - zy * xx;   // z x x
    const float ex = eye.x, ey = eye.y, ez = eye.z;
    g_view = Mat{ { xx, yx, zx, 0, xy, yy, zy, 0, xz, yz, zz, 0, -(xx * ex + xy * ey + xz * ez), -(yx * ex + yy * ey + yz * ez),
                    -(zx * ex + zy * ey + zz * ez), 1 } };
    g_viewInv = Mat{ { xx, xy, xz, 0, yx, yy, yz, 0, zx, zy, zz, 0, ex, ey, ez, 1 } };
    return true;
}

// A projection's shape: x and y scaled on their own, w from z alone (perspective).
bool LooksLikeProjection(const Mat& q) {
    auto nearZero = [](float v) { return std::fabs(v) < 0.02f; };
    const float* m = q.m;
    return nearZero(m[1]) && nearZero(m[3]) && nearZero(m[4]) && nearZero(m[7]) && nearZero(m[12]) && nearZero(m[13]) && std::fabs(m[15]) < 0.02f &&
           std::fabs(std::fabs(m[11]) - 1.f) < 0.02f && std::fabs(m[0]) > 0.2f && std::fabs(m[0]) < 5.f && std::fabs(m[5]) > 0.2f &&
           std::fabs(m[5]) < 5.f && nearZero(m[8] * 0.1f) && nearZero(m[9] * 0.1f);
}

Mat FallbackProjection() {
    // The camera's field of view, taken as horizontal (CameraFOV 100: as vertical it would be far wider
    // than the game looks).
    const float aspect = g_aspect > 0.1f ? g_aspect : 16.f / 9.f;
    const float sx = 1.f / std::tan(std::fmax(0.2f, g_fov) * 0.5f);
    return Mat{ { sx, 0, 0, 0, 0, sx * aspect, 0, 0, 0, 0, 1, 1, 0, 0, -0.1f, 0 } };
}

} // namespace

void SetWanted(bool wanted) { g_wanted = wanted; }

void OnSetVertexShaderConstantF(UINT start, const float* data, UINT count) {
    if (!data || !g_wanted || count < 4 || start >= 64) return;
    for (UINT k = 0; k + 4 <= count && k < 16; k += 4) {
        if (g_numCands >= kMaxCands) return;
        __try {
            bool dup = false;
            for (int i = 0; i < g_numCands && !dup; ++i)
                dup = g_cands[i].reg == int(start + k) && !memcmp(g_cands[i].mat.m, data + k * 4, sizeof(Mat));
            if (!dup) {
                memcpy(g_cands[g_numCands].mat.m, data + k * 4, sizeof(Mat));
                g_cands[g_numCands].reg = int(start + k);
                g_cands[g_numCands].src = data + k * 4;
                ++g_numCands;
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) { return; }
    }
}

void OnSetTransform(D3DTRANSFORMSTATETYPE, const D3DMATRIX*) {}

void OnFrameEnd(const core::ModConfig&) {
    const int cands = g_numCands;
    g_numCands = 0;
    g_haveView = false;
    if (!g_wanted || !game::InLevel()) return;
    auto* world = static_cast<uint8_t*>(game::World());
    void* camV = nullptr;
    if (!world || !game::ReadPtr(world + game::kWorldCamera, camV) || !camV) return;
    auto* cam = static_cast<uint8_t*>(camV);
    game::Vec3 eye{}, at{};
    float fov = 0.f;
    if (!game::ReadF(cam + 0x28, eye.x) || !game::ReadF(cam + 0x2C, eye.y) || !game::ReadF(cam + 0x30, eye.z) || !game::ReadF(cam + 0x34, at.x) ||
        !game::ReadF(cam + 0x38, at.y) || !game::ReadF(cam + 0x3C, at.z) || !game::ReadF(cam + 0x24, fov) || !std::isfinite(eye.x + eye.y + eye.z + at.x + at.y + at.z))
        return;
    if (!BuildView(eye, at)) return;
    g_haveView = true;
    {   // the game's own matrix, if one of this frame's uploads is it
        game::Vec3 santa{};
        const bool haveSanta = game::GetPos(santa);
        static int diagFrames = 0;
        const bool diag = ++diagFrames == 240;   // once, 4 s in: every candidate, for the log
        if (diag) Log("camera candidates this frame: %.0f (dist %.1f)", cands, double(std::sqrt((at.x - eye.x) * (at.x - eye.x) + (at.y - eye.y) * (at.y - eye.y) + (at.z - eye.z) * (at.z - eye.z))));
        const float dist = std::sqrt((at.x - eye.x) * (at.x - eye.x) + (at.y - eye.y) * (at.y - eye.y) + (at.z - eye.z) * (at.z - eye.z));
        bool found = false;
        // The register used last frame first: one camera, not whichever object fits this frame.
        for (int pass = (g_vpReg >= 0 && !diag ? 0 : 1); pass < 2 && !found; ++pass)
        for (int i = 0; i < cands && !found; ++i)
            for (int layout = 0; layout < 2 && !found; ++layout) {
                if (pass == 0 && (g_cands[i].reg != g_vpReg || layout != g_vpLayout)) continue;
                const Mat r = layout ? Transposed(g_cands[i].mat) : g_cands[i].mat;
                auto clip = [&](const game::Vec3& p, float c[4]) {
                    const float v[4] = { p.x, p.y, p.z, 1.f };
                    for (int j = 0; j < 4; ++j) { c[j] = 0.f; for (int k = 0; k < 4; ++k) c[j] += v[k] * r.m[k * 4 + j]; }
                };
                float ct[4], ce[4];
                clip(at, ct);
                clip(eye, ce);
                if (!std::isfinite(ct[0] + ct[1] + ct[3] + ce[3])) continue;
                // (a) the camera object's target on screen at its distance, its eye at depth 0;
                const bool byCamera = std::fabs(ct[3] - dist) <= 0.15f * dist + 0.3f && std::fabs(ce[3]) <= 0.3f + 0.05f * dist &&
                                      std::fabs(ct[0] / ct[3]) <= 1.2f && std::fabs(ct[1] / ct[3]) <= 1.2f;
                // (b) as v10: Santa on screen at about the camera distance, a point above him higher up.
                bool bySanta = false;
                if (!byCamera && haveSanta) {
                    float cm[4], cu[4];
                    clip({ santa.x, santa.y + 1.f, santa.z }, cm);
                    clip({ santa.x, santa.y + 3.f, santa.z }, cu);
                    bySanta = std::isfinite(cm[0] + cm[1] + cm[3] + cu[1] + cu[3]) && cm[3] > 3.f && cm[3] < 25.f && cu[3] > 0.5f &&
                              std::fabs(cm[0] / cm[3]) < 0.9f && std::fabs(cm[1] / cm[3]) < 0.95f && cu[1] / cu[3] > cm[1] / cm[3] + 0.02f;
                }
                if (diag && pass == 1) {
                    char b[200];
                    std::snprintf(b, sizeof b, "  c%d %s: target w %.2f ndc %.2f %.2f, eye w %.2f -> %s", g_cands[i].reg, layout ? "cols" : "rows",
                                  double(ct[3]), double(ct[0] / ct[3]), double(ct[1] / ct[3]), double(ce[3]),
                                  byCamera ? "camera" : (bySanta ? "santa" : "no"));
                    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "camera", "%s", b);
                }
                if (!byCamera && !bySanta) continue;
                if (diag && pass == 1) continue;   // the dump lists every candidate
                g_vp = r;
                g_haveVP = true;
                if (g_cands[i].src != g_vpSrc && !OnStack(g_cands[i].src)) {
                    g_vpSrc = g_cands[i].src;
                    g_vpSrcLayout = layout;
                    Log("the game keeps its camera matrix at a fixed place: read every frame from now on");
                }
                // v11.3: the game uploads this matrix only for some effects (the gift finder's sparkles...):
                // keep its projection part (view^-1 x it), so the camera object's view carries on without it.
                {
                    const Mat q = Mul(g_viewInv, r);
                    // No shape test: whatever fixed difference there is between the camera object and the
                    // camera the game draws with is kept in q too. Measured again each time it is seen.
                    bool sane = true;
                    for (float f : q.m) sane = sane && std::isfinite(f);
                    if (sane) {
                        const bool first = !g_loggedCal;
                        g_proj = q;
                        g_calibrated = true;
                        g_calFov = fov;
                        g_calAspect = g_aspect;
                        g_framesWithout = 0;
                        g_loggedCal = true;
                        if (first)
                            Log("projection taken from the game's camera matrix (test %.0f): x %.3f, y %.3f, w from z %.3f", byCamera ? 1.0 : 2.0,
                                double(q.m[0]), double(q.m[5]), double(q.m[11]));
                    }
                }
                g_framesNoVP = 0;
                found = true;
                if (!g_loggedVP || g_cands[i].reg != g_vpReg || layout != g_vpLayout) {
                    g_vpReg = g_cands[i].reg;
                    g_vpLayout = layout;
                    if (!g_loggedVP) Log("using the game's camera matrix (c%.0f, layout %.0f)", g_vpReg, layout);
                    g_loggedVP = true;
                }
            }
        if (!found && g_vpSrc) {   // not uploaded this frame: read it where the game keeps it
            Mat m{};
            if (ReadMat(g_vpSrc, m)) {
                const Mat r = g_vpSrcLayout ? Transposed(m) : m;
                float c[4];
                const float v[4] = { santa.x, santa.y + 1.f, santa.z, 1.f };
                for (int j = 0; j < 4; ++j) { c[j] = 0.f; for (int k = 0; k < 4; ++k) c[j] += v[k] * r.m[k * 4 + j]; }
                if (!haveSanta || (c[3] > 1.f && c[3] < 60.f)) { g_vp = r; g_haveVP = true; g_framesNoVP = 0; found = true; }
            }
        }
        if (!found && ++g_framesNoVP > 30) g_haveVP = false;   // a moment without it keeps the last one
        if (!found && g_framesNoVP == 300 && !g_loggedNoVP) {
            g_loggedNoVP = true;
            Log("no upload looks like the game's camera matrix (%.0f this frame): using the camera object", cands);
        }
    }
    g_fov = fov;
    if (!g_loggedCam) {
        g_loggedCam = true;
        Log("camera object: eye %.1f %.1f %.1f, %.1f m to its target", eye.x, eye.y, eye.z,
            std::sqrt((at.x - eye.x) * (at.x - eye.x) + (at.y - eye.y) * (at.y - eye.y) + (at.z - eye.z) * (at.z - eye.z)));
    }
    // The field of view or the screen changed: measure again.
    // Not measured yet: the game uploads its camera matrix for effects, so show one present sparkle at
    // Santa's feet (at most 3 a level, 2 s apart) instead of waiting for one.
    {
        static void* nudgeLevel = nullptr;
        static int nudges = 0;
        static ULONGLONG nudgeAt = 0;
        void* lvl = game::Level();
        if (lvl != nudgeLevel) { nudgeLevel = lvl; nudges = 0; nudgeAt = GetTickCount64() + 1500; }
        game::Vec3 feet{};
        if (!g_haveVP && !g_vpSrc && nudges < 3 && GetTickCount64() >= nudgeAt && game::GetPos(feet)) {
            ++nudges;
            nudgeAt = GetTickCount64() + 2000;
            game::SpawnPresentSparkle({ feet.x, feet.y + 0.5f, feet.z }, 0);
            Log("camera not measured yet: a sparkle to see it (%.0f of 3)", nudges);
        }
    }
    if (g_calibrated && (std::fabs(fov - g_calFov) > 1e-4f || std::fabs(g_aspect - g_calAspect) > 1e-3f)) g_calibrated = false;
    if (g_calibrated) return;
    for (int i = 0; i < cands && !g_calibrated; ++i)
        for (int layout = 0; layout < 2 && !g_calibrated; ++layout) {
            const Mat r = layout ? Transposed(g_cands[i].mat) : g_cands[i].mat;
            const Mat q = Mul(g_viewInv, r);
            if (!LooksLikeProjection(q)) continue;
            g_proj = q;
            g_calibrated = true;
            g_calFov = fov;
            g_calAspect = g_aspect;
            g_framesWithout = 0;
            if (!g_loggedCal) {
                g_loggedCal = true;
                Log("projection measured at c%.0f: x scale %.3f, y scale %.3f (camera FOV %.1f deg)", g_cands[i].reg, q.m[0], q.m[5],
                    double(fov) * 57.29578);
            }
        }
    if (!g_calibrated && ++g_framesWithout == 180 && !g_loggedFallback) {
        g_loggedFallback = true;
        Log("projection not found among %.0f shader matrices: using the camera's field of view", cands);
    }
}

bool MeasureProjection(const float eye[3], const float target[3], const float uploaded[16], float projOut[16]) {
    const Mat sv = g_view, si = g_viewInv;
    bool ok = false;
    if (BuildView({ eye[0], eye[1], eye[2] }, { target[0], target[1], target[2] })) {
        Mat m{};
        memcpy(m.m, uploaded, sizeof m.m);
        for (int layout = 0; layout < 2 && !ok; ++layout) {
            const Mat q = Mul(g_viewInv, layout ? Transposed(m) : m);
            if (LooksLikeProjection(q)) { memcpy(projOut, q.m, sizeof q.m); ok = true; }
        }
    }
    g_view = sv;
    g_viewInv = si;
    return ok;
}

bool Ready() { return g_haveVP; }

bool Project(const game::Vec3& p, float W, float H, float& x, float& y, bool* onScreen) {
    if (H > 0.f) g_aspect = W / H;
    if (!Ready()) return false;
    const Mat vp = g_haveVP ? g_vp : Mul(g_view, g_calibrated ? g_proj : FallbackProjection());
    const float v[4] = { p.x, p.y, p.z, 1.f };
    float c[4];
    for (int j = 0; j < 4; ++j) {
        c[j] = 0.f;
        for (int i = 0; i < 4; ++i) c[j] += v[i] * vp.m[i * 4 + j];
    }
    if (!std::isfinite(c[0] + c[1] + c[3]) || c[3] < 0.05f) return false;
    const float nx = c[0] / c[3], ny = c[1] / c[3];
    x = (nx * 0.5f + 0.5f) * W;
    y = (1.f - (ny * 0.5f + 0.5f)) * H;
    if (onScreen) *onScreen = nx >= -1.f && nx <= 1.f && ny >= -1.f && ny <= 1.f;
    return true;
}

} // namespace scit::rendering::world_camera
