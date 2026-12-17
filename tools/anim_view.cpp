// Offline animation viewer: the real Santa (skinned, textured, read from the installed game) playing a generated clip
// over a floor that passes at the speed he travels, so a sliding boot shows at once. Never starts the game.
//
//   scit_anim_view <game dir> sheet <out.bmp> <clip> [cols]      contact sheet: rows = views, columns = phases
//   scit_anim_view <game dir> gif   <out.gif> <clip[,clip...]> [view yaw] [cycles]
//   scit_anim_view <game dir> feet  <clip>                       numbers: slide, reach, boots crossing the floor
// Clips: jump  oldjump  arc  go:<m/s>  back:<m/s>  stand:<StandClip>  move:<MoveClip>  old:<l|r>  side:<angle>[:<m/s>]  run  ready  (angle: travel from the facing, + = to his right)
#include "anim/anim_data.hpp"
#include "anim/foot_fit_math.hpp"
#include "menu/menu_files.hpp"
#include "overlay/game_skin.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

using namespace santa_anim;
namespace {
constexpr float kPi = 3.14159265f, kScale = 1.5f;   // character.txt VisualScaling
constexpr float kSole = -0.007f;                   // the boots' soles in the idle pose

struct Vert { float p[3], n[3], u, v; float w[4]; uint8_t b[4]; };
struct Model { std::vector<Vert> v; std::vector<uint32_t> ix; std::vector<std::array<float, 16>> inv; };
struct Assets {
    std::vector<Bone> bones;
    Clip idle, walk, jump, fall;
    Model model;
    std::vector<uint8_t> tex;
    uint32_t tw = 0, th = 0;
};
template <class T> T At(const std::string& d, size_t p) { T v{}; if (p + sizeof v <= d.size()) memcpy(&v, d.data() + p, sizeof v); return v; }

bool LoadModel(const std::string& d, Model& m) {
    static const uint8_t tail[8] = { 0x21, 0x80, 0x01, 0x0C, 0x20, 0, 0, 0 };
    size_t p = 0x34;
    for (uint32_t k = 0; k < At<uint32_t>(d, 0x18); ++k) {
        bool found = false;
        for (size_t q = p; q < p + 512; ++q) {
            const uint32_t nv = At<uint32_t>(d, q), nt = At<uint32_t>(d, q + 4);
            if (!nv || nv > 60000 || !nt || nt > 60000) continue;
            const size_t f = q + 8 + size_t(nt) * 6;
            if (f + 9 > d.size() || memcmp(d.data() + f + 1, tail, 8) != 0) continue;
            const uint32_t base = uint32_t(m.v.size());
            for (uint32_t i = 0; i < nt * 3; ++i) m.ix.push_back(base + At<uint16_t>(d, q + 8 + i * 2));
            const size_t verts = f + 9, skin = verts + size_t(nv) * 40 + 8 + 8;
            for (uint32_t i = 0; i < nv; ++i) {
                Vert v{};
                const size_t o = verts + size_t(i) * 32, s = skin + size_t(i) * 8;
                for (int a = 0; a < 3; ++a) { v.p[a] = At<float>(d, o + a * 4); v.n[a] = (At<uint8_t>(d, o + 12 + a) - 128) / 127.f; }
                v.u = At<int16_t>(d, o + 20);
                v.v = At<int16_t>(d, o + 22);
                for (int a = 0; a < 4; ++a) { v.w[a] = At<uint8_t>(d, s + a) / 255.f; v.b[a] = At<uint8_t>(d, s + 4 + a); }
                m.v.push_back(v);
            }
            p = skin + size_t(nv) * 8;
            found = true;
            break;
        }
        if (!found) return false;
    }
    const uint32_t dir = At<uint32_t>(d, 8), n = At<uint32_t>(d, 16);
    for (uint32_t i = 0; i < n; ++i) {
        if (At<uint32_t>(d, dir + i * 32) != 0xB8FA7643) continue;
        const uint32_t sk = At<uint32_t>(d, dir + i * 32 + 8), nb = At<uint32_t>(d, sk + 4);
        for (uint32_t b = 0; b < nb; ++b) m.inv.push_back(At<std::array<float, 16>>(d, sk + 8 + size_t(b) * 64));
    }
    return !m.inv.empty();
}
bool Load(const std::wstring& dir, Assets& a) {
    std::string d, err;
    const std::wstring pak = dir + L"\\data_assets_win32.pak", tpak = dir + L"\\data_textures_win32.pak";
    if (!scit::menu::PakReadFile(pak, "assets/santa_claus_01.crf", d) || !ReadSkeleton(d, a.bones, err) || !LoadModel(d, a.model)) return false;
    if (!scit::menu::PakReadFile(pak, "assets/santa_claus_idle_loop_01.caf", d) || !Decode(d, a.idle, err)) return false;
    if (!scit::menu::PakReadFile(pak, "assets/santa_claus_walk_loop_01.caf", d) || !Decode(d, a.walk, err)) return false;
    if (!scit::menu::PakReadFile(pak, "assets/santa_claus_jump_loop_01.caf", d) || !Decode(d, a.jump, err)) return false;
    if (!scit::menu::PakReadFile(pak, "assets/santa_claus_falling_loop_01.caf", d) || !Decode(d, a.fall, err)) return false;
    if (scit::menu::PakReadFile(tpak, "textures/santa_claus_01_c.dds", d)) scit::overlay::skin::DecodeDds(d, a.tex, a.tw, a.th);
    if (getenv("BOOTS") && scit::menu::PakReadFile(pak, "assets/santa_claus_01.crf", d))   // v22.2: BOOTS=1, the polished boots
        printf("boots: %zu pixels polished\n", scit::anim::skin::PolishBoots(a.tex, a.tw, a.th, d));
    float lo = 1e9f, hi = -1e9f;
    for (const Vert& v : a.model.v) { lo = std::min({ lo, v.u, v.v }); hi = std::max({ hi, v.u, v.v }); }
    printf("model: %zu vertices, %zu triangles, uv %.0f..%.0f, texture %ux%u\n", a.model.v.size(), a.model.ix.size() / 3, lo, hi, a.tw, a.th);
    return true;
}

struct Shot { std::vector<Clip> parts; int jump = 0; Clip clip; std::string name; float angle = 0.f, mps = 4.5f, rate = 1.f; bool still = false; };   // travel
bool MakeShot(const Assets& a, const std::string& spec, Shot& s) {
    s.name = spec;
    const size_t c = spec.find(':');
    const std::string kind = spec.substr(0, c), rest = c == std::string::npos ? "" : spec.substr(c + 1);
    if (kind == "old") {
        s.angle = rest == "l" ? -90.f : 90.f;
        s.clip = MakeSidestep(a.walk, rest == "l" ? -1 : 1, a.idle, a.bones);
        s.rate = s.mps / (StanceSpeed(s.clip, a.bones) * kScale);
    } else if (kind == "side") {
        s.angle = float(atof(rest.c_str()));
        const size_t c2 = rest.find(':');
        if (c2 != std::string::npos) s.mps = float(atof(rest.c_str() + c2 + 1));
        const SideGait g = s.mps < 2.2f ? WalkSideGait() : RunSideGait();
        s.clip = MakeSideGait(a.walk, a.idle, a.bones, s.angle, g);
        s.rate = s.mps / g.speed;
    } else if (kind == "go" || kind == "back") {   // v19: go:<m/s>, back:<m/s>
        s.mps = float(atof(rest.c_str()));
        s.angle = kind == "go" ? 0.f : 180.f;
        const SideGait g = kind == "back" ? (s.mps < 2.6f ? BackWalk() : BackRun()) : s.mps < 2.6f ? AheadWalk() : s.mps < 4.7f ? AheadJog() : s.mps < 8.f ? AheadRun() : AheadSprint();
        s.clip = MakeSideGait(a.walk, a.idle, a.bones, s.angle, g);
        s.rate = s.mps / g.speed;
    } else if (kind == "step") {                   // v22: step:<m/s>, the new footwork
        s.mps = float(atof(rest.c_str()));
        const SideGait g = s.mps < 2.6f ? StepWalk() : s.mps < 4.7f ? StepJog() : s.mps < 8.f ? StepRun() : StepSprint();
        s.clip = MakeSideGait(a.walk, a.idle, a.bones, 0.f, g);
        s.rate = s.mps / g.speed;
    } else if (kind == "turn") {                   // turn:l / turn:r
        s.clip = MakeTurnSteps(a.idle, a.bones, rest != "l");
        s.mps = 0.f;
    } else if (kind == "stop") {                   // stop:l / stop:r, the boot ahead
        s.clip = MakeStop(a.idle, a.bones, rest == "l");
        s.mps = 0.f;
    } else if (kind == "stand") {                  // stand:<StandClip>
        s.clip = MakeStand(a.idle, a.bones, atoi(rest.c_str()));
        s.mps = 0.f;
    } else if (kind == "move") {                   // move:<MoveClip>
        const int mv = atoi(rest.c_str());
        s.clip = NeedsWalk(mv) ? MakeFromWalk(mv, a.walk, a.idle, a.bones) : MakeMove(mv, a.idle, a.bones);
        s.mps = 0.f;
    } else if (kind == "dash") {                   // v23: the run, the dash along the ground, the sprint
        s.jump = 3;
        s.parts = { MakeSideGait(a.walk, a.idle, a.bones, 0.f, StepRun()), MakeGlide(a.idle, a.bones, 0.f), MakeSideGait(a.walk, a.idle, a.bones, 0.f, StepSprint()) };
        s.clip = s.parts[0];
        s.clip.duration = 1.6f;
        s.mps = 8.f;
    } else if (kind.rfind("ledge", 0) == 0) {   // ledge0 .. ledge5: LedgeClip
        s.clip = MakeLedge(a.walk, a.idle, a.bones, atoi(kind.c_str() + 5));
        s.mps = 0.f;
    } else if (kind == "arc") {
        s.clip = MakeJump(a.walk, a.idle, a.bones);
        s.mps = 0.f;
    } else if (kind == "jump" || kind == "oldjump") {   // a whole jump: stands, jumps, lands (2 s; gif or sheet)
        s.jump = kind == "jump" ? 1 : 2;
        if (s.jump == 1) s.parts = { MakeStand(a.idle, a.bones, kStBreathe), MakeJump(a.walk, a.idle, a.bones), MakeStand(a.idle, a.bones, kStLand) };
        else s.parts = { a.idle, a.jump, a.fall };
        s.clip.duration = 2.f;
        s.mps = 0.f;
    } else if (kind == "run") {
        s.mps = 6.f;
        s.clip = a.walk;
    } else if (kind == "ready") {
        s.clip = MakeMove(rest == "guard" ? kMvGuard : kMvReady, a.idle, a.bones);
        s.still = true;
        s.mps = 0.f;
    } else if (kind == "idle") {
        s.clip = a.idle;
        s.mps = 0.f;
    } else return false;
    return true;
}

// v22.1: GROUND=slope:<degrees>:<direction, 0 ahead, 90 to his right> or GROUND=step:<left cm>:<right cm> fits his feet to it.
// NOFIT=1 draws the ground and leaves the feet alone.
struct Floor { bool on = false, steps = false; float n[3] = { 0, 1, 0 }, up[2] = {}; };
const Floor& TheFloor() {
    static const Floor f = [] {
        Floor o;
        const char* e = getenv("GROUND");
        float a = 0, b = 0;
        if (e && sscanf_s(e, "slope:%f:%f", &a, &b) == 2) {
            o.on = true;
            const float s = std::sin(a * kPi / 180), r = b * kPi / 180;
            o.n[0] = s * std::sin(r); o.n[1] = std::cos(a * kPi / 180); o.n[2] = s * std::cos(r);
        } else if (e && sscanf_s(e, "step:%f:%f", &a, &b) == 2) { o.on = o.steps = true; o.up[0] = a / 150.f; o.up[1] = b / 150.f; }
        return o;
    }();
    return f;
}
namespace ff = scit::anim::footfit;
// The pose as the shader gets it, fitted to the floor.
std::vector<scit::anim::skin::Bone34> Fitted(const Model& mo, const std::vector<Vec4>& pos, const std::vector<Vec4>& rot) {
    std::vector<scit::anim::skin::Bone34> m(mo.inv.size());
    std::vector<std::array<float, 16>> inv = mo.inv;
    for (size_t i = 0; i < m.size(); ++i) {
        const Vec4& q = rot[i];
        for (int j = 0; j < 4; ++j) {
            const float* r = &inv[i][size_t(j) * 4];
            const float cx = q[1] * r[2] - q[2] * r[1] + q[3] * r[0], cy = q[2] * r[0] - q[0] * r[2] + q[3] * r[1], cz = q[0] * r[1] - q[1] * r[0] + q[3] * r[2];
            m[i].r[0][j] = r[0] + 2 * (q[1] * cz - q[2] * cy) + (j == 3 ? pos[i][0] : 0.f);
            m[i].r[1][j] = r[1] + 2 * (q[2] * cx - q[0] * cz) + (j == 3 ? pos[i][1] : 0.f);
            m[i].r[2][j] = r[2] + 2 * (q[0] * cy - q[1] * cx) + (j == 3 ? pos[i][2] : 0.f);
        }
    }
    const Floor& f = TheFloor();
    if (!f.on || getenv("NOFIT")) return m;
    const ff::Bind bind = ff::BindPositions(inv);
    ff::Ground g[2];
    for (int s = 0; s < 2; ++s) {
        const ff::Leg leg = ff::LegOf(m, bind, s);
        if (f.steps) g[s].up = f.up[s];
        else { g[s].n = { f.n[0], f.n[1], f.n[2] }; g[s].up = -(f.n[0] * leg.ankle[0] + f.n[2] * leg.ankle[2]) / f.n[1]; }
    }
    ff::Fit(m, bind, g);
    return m;
}

struct Image { int w, h; std::vector<uint8_t> rgb; std::vector<float> z; };
struct View { float yaw, pitch; };

// One picture of the clip at `phase`; `moved` = how far he has travelled (model units).
void Draw(const Assets& a, const Shot& s, float phase, float moved, View view, Image& im, int ox, int oy, int W, int H) {
    std::vector<Vec4> pos, rot;
    if (s.jump == 3) {
        const float t = phase * s.clip.duration, at = 0.62f, len = 0.28f;
        const auto loop = [&](const Clip& c, float from) { const float q = from / c.duration; return q - std::floor(q); };
        const float left = PlantPhase(a.walk, a.bones, false);
        const auto go = [&](float time, std::vector<Vec4>& p, std::vector<Vec4>& r) {
            if (time < at) JointPose(s.parts[0], a.bones, loop(s.parts[0], time), p, r);
            else if (time < at + len) JointPose(s.parts[1], a.bones, std::min(0.999f, (time - at) / len), p, r);
            else JointPose(s.parts[2], a.bones, loop(s.parts[2], time - at - len + left * s.parts[2].duration), p, r);
        };
        go(t, pos, rot);
    } else if (s.jump) {
        const float t = phase * 2.f - 0.3f, v0 = 5.5f, g = 9.2f, air = 2.f * v0 / g;
        if (t < 0.f) JointPose(s.parts[0], a.bones, 0.f, pos, rot);
        else if (t < air) {
            const float k = (v0 - g * t) / v0;   // 1 .. -1
            if (s.jump == 1) JointPose(s.parts[1], a.bones, std::clamp(0.5f - 0.5f * k, 0.f, 0.999f), pos, rot);
            else { const Clip& c = s.parts[k > 0.f ? 1 : 2]; const float q = t / c.duration; JointPose(c, a.bones, q - std::floor(q), pos, rot); }
            for (Vec4& p : pos) p[1] += (v0 * t - 0.5f * g * t * t) / kScale * 0.2f;   // (drawn lower to stay in the picture)
        } else if (s.jump == 1 && t < air + 0.26f) JointPose(s.parts[2], a.bones, (t - air) / 0.26f, pos, rot);
        else JointPose(s.parts[0], a.bones, 0.f, pos, rot);
    } else
    JointPose(s.clip, a.bones, s.still ? 0.999f : phase, pos, rot);
    const float cy = std::cos(view.yaw * kPi / 180), sy = std::sin(view.yaw * kPi / 180), cp = std::cos(view.pitch * kPi / 180), sp = std::sin(view.pitch * kPi / 180);
    static const bool legs = getenv("LEGS") != nullptr;   // only the legs, closer
    const float dist = 4.6f, focal = float(H) * (legs ? 4.6f : 2.35f), eye = legs ? 0.30f : 0.68f;
    auto cam = [&](const float* p, float* o) {   // camera behind (+Z) at yaw 0, looking at the middle of the body
        const float x = p[0] * cy - p[2] * sy, z = p[0] * sy + p[2] * cy, y = p[1] - eye;
        const float zz = z * cp + y * sp, yy = y * cp - z * sp, d = dist - zz;
        o[0] = float(ox) + float(W) * 0.5f - x / d * focal;   // (left-handed: his right, -X, is on the right from behind)
        o[1] = float(oy) + float(H) * 0.5f - yy / d * focal;
        o[2] = d;
    };
    // Floor: checks fixed to the world, so they pass under him as he travels.
    const float ta = s.angle * kPi / 180, tx = -std::sin(ta), tz = -std::cos(ta);   // his right is -X, ahead is -Z
    for (int py = 0; py < H; ++py)
        for (int px = 0; px < W; ++px) {
            uint8_t* o = &im.rgb[(size_t(oy + py) * im.w + ox + px) * 3];
            o[0] = 120; o[1] = 138; o[2] = 160;
            const float rx = -(float(px) - W * 0.5f) / focal, ry = -(float(py) - H * 0.5f) / focal;
            // The ray in model space.
            const float yy = ry, zz = -1.f, y = yy * cp + zz * sp, z = -yy * sp + zz * cp;
            const float dx = rx * cy + z * sy, dz = -rx * sy + z * cy, ey = dist * sp + eye, ez = dist * cp;
            if (y > -1e-4f && !TheFloor().on) continue;
            if (TheFloor().on) {
                const Floor& fl = TheFloor();
                for (int half = 0; half < 2; ++half) {
                    const float den = fl.n[0] * dx + fl.n[1] * y + fl.n[2] * dz, d0 = fl.n[0] * ez * sy + fl.n[1] * (ey - fl.up[half]) + fl.n[2] * ez * cy;
                    const float t = -d0 / den, X = ez * sy + dx * t, Z = ez * cy + dz * t;
                    if (t <= 0.f || t > 14.f || (fl.steps && (half == 0) != (X > 0.f))) { if (!fl.steps) break; continue; }
                    const bool dark = (int(std::floor((X + tx * moved) * 4)) + int(std::floor((Z + tz * moved) * 4))) & 1;
                    o[0] = dark ? 200 : 226; o[1] = dark ? 208 : 232; o[2] = dark ? 222 : 240;
                    const size_t at = size_t(oy + py) * im.w + ox + px;
                    if (t * 1.f < im.z[at]) im.z[at] = t;
                    if (!fl.steps) break;
                }
                continue;
            }
            const float t = ey / -y, x = ez * sy + dx * t + tx * moved, zw = ez * cy + dz * t + tz * moved;
            if (t > 14.f) continue;
            const bool dark = (int(std::floor(x * 4)) + int(std::floor(zw * 4))) & 1;
            const bool mark = int(std::floor(x * 4)) % 8 == 0;
            o[0] = dark ? 200 : 226; o[1] = dark ? 208 : 232; o[2] = mark ? 170 : dark ? 222 : 240;
        }
    std::vector<std::array<float, 8>> out(a.model.v.size());
    const auto bone = Fitted(a.model, pos, rot);
    for (size_t i = 0; i < a.model.v.size(); ++i) {
        const Vert& v = a.model.v[i];
        float p[3] = {}, n[3] = {};
        for (int k = 0; k < 4; ++k) {
            if (v.w[k] <= 0.f || v.b[k] >= a.bones.size()) continue;
            const auto& m = bone[v.b[k]];
            for (int c = 0; c < 3; ++c) {
                p[c] += v.w[k] * (m.r[c][0] * v.p[0] + m.r[c][1] * v.p[1] + m.r[c][2] * v.p[2] + m.r[c][3]);
                n[c] += v.w[k] * (m.r[c][0] * v.n[0] + m.r[c][1] * v.n[1] + m.r[c][2] * v.n[2]);
            }
        }
        float o[3];
        cam(p, o);
        const float light = std::clamp(0.62f + 0.38f * (n[0] * 0.35f + n[1] * 0.75f + n[2] * 0.45f), 0.25f, 1.1f);
        out[i] = { o[0], o[1], o[2], v.u, v.v, light, p[1], 0.f };
    }
    for (size_t t = 0; t + 2 < a.model.ix.size(); t += 3) {
        const auto &A = out[a.model.ix[t]], &B = out[a.model.ix[t + 1]], &C = out[a.model.ix[t + 2]];
        const float area = (B[0] - A[0]) * (C[1] - A[1]) - (B[1] - A[1]) * (C[0] - A[0]);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(ox, int(std::floor(std::min({ A[0], B[0], C[0] })))), x1 = std::min(ox + W - 1, int(std::ceil(std::max({ A[0], B[0], C[0] }))));
        const int y0 = std::max(oy, int(std::floor(std::min({ A[1], B[1], C[1] })))), y1 = std::min(oy + H - 1, int(std::ceil(std::max({ A[1], B[1], C[1] }))));
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const float fx = float(x) + 0.5f, fy = float(y) + 0.5f;
                const float wb = ((fx - A[0]) * (C[1] - A[1]) - (fy - A[1]) * (C[0] - A[0])) / area;
                const float wc = ((B[0] - A[0]) * (fy - A[1]) - (B[1] - A[1]) * (fx - A[0])) / area, wa = 1 - wb - wc;
                if (wa < 0 || wb < 0 || wc < 0) continue;
                const float z = wa * A[2] + wb * B[2] + wc * C[2];
                float& zb = im.z[size_t(y) * im.w + x];
                if (z >= zb) continue;
                zb = z;
                uint8_t* o = &im.rgb[(size_t(y) * im.w + x) * 3];
                const float light = wa * A[5] + wb * B[5] + wc * C[5];
                float rgb[3] = { 200, 60, 50 };
                if (a.tw) {
                    const float u = (wa * A[3] + wb * B[3] + wc * C[3]) / 65534.f + 0.5f, v = (wa * A[4] + wb * B[4] + wc * C[4]) / 65534.f + 0.5f;
                    const int tx2 = int((u - std::floor(u)) * float(a.tw)) % int(a.tw), ty2 = int((v - std::floor(v)) * float(a.th)) % int(a.th);
                    const uint8_t* q = &a.tex[(size_t(ty2) * a.tw + size_t(tx2)) * 4];
                    for (int k = 0; k < 3; ++k) rgb[k] = q[k];
                }
                for (int k = 0; k < 3; ++k) o[k] = uint8_t(std::clamp(rgb[k] * light * 1.15f, 0.f, 255.f));
            }
    }
}

void WriteBmp(const std::wstring& out, const Image& im) {
    const int row = (im.w * 3 + 3) & ~3;
    std::string d(54 + size_t(row) * im.h, '\0');
    auto put = [&](size_t o, uint32_t v) { memcpy(d.data() + o, &v, 4); };
    d[0] = 'B'; d[1] = 'M';
    put(2, uint32_t(d.size())); put(10, 54); put(14, 40); put(18, uint32_t(im.w)); put(22, uint32_t(im.h));
    d[26] = 1; d[28] = 24;
    for (int y = 0; y < im.h; ++y)
        for (int x = 0; x < im.w; ++x)
            for (int k = 0; k < 3; ++k) d[54 + size_t(im.h - 1 - y) * row + size_t(x) * 3 + k] = char(im.rgb[(size_t(y) * im.w + x) * 3 + 2 - k]);
    std::ofstream(out, std::ios::binary).write(d.data(), std::streamsize(d.size()));
}

// A plain animated GIF: a fixed 6 x 7 x 6 palette, ordered dither, LZW.
struct Gif {
    std::ofstream f;
    void U16(int v) { f.put(char(v & 255)); f.put(char(v >> 8)); }
    Gif(const std::wstring& p, int w, int h) : f(p, std::ios::binary) {
        f << "GIF89a";
        U16(w); U16(h);
        f.put('\xF7'); f.put(0); f.put(0);
        for (int i = 0; i < 256; ++i) {
            const int r = i / 42, g = (i / 6) % 7, b = i % 6;
            f.put(char(i < 252 ? r * 51 : 0)); f.put(char(i < 252 ? g * 255 / 6 : 0)); f.put(char(i < 252 ? b * 51 : 0));
        }
        f.write("\x21\xFF\x0BNETSCAPE2.0\x03\x01\x00\x00\x00", 19);
    }
    void Frame(const Image& im, int centis) {
        f.write("\x21\xF9\x04\x04", 4); U16(centis); f.put(0); f.put(0);
        f.put(0x2C); U16(0); U16(0); U16(im.w); U16(im.h); f.put(0); f.put(8);
        static const int bayer[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
        std::string block;
        uint32_t acc = 0;
        int bits = 0;
        auto flush = [&] { f.put(char(block.size())); f.write(block.data(), std::streamsize(block.size())); block.clear(); };
        auto code = [&](int c, int n) {
            acc |= uint32_t(c) << bits;
            bits += n;
            while (bits >= 8) { block += char(acc & 255); acc >>= 8; bits -= 8; if (block.size() == 255) flush(); }
        };
        std::vector<int16_t> next(4096 * 256, -1);
        int size = 9, used = 258, cur = -1;
        code(256, 9);
        for (int i = 0; i < im.w * im.h; ++i) {
            const float t = (float(bayer[(i / im.w % 4) * 4 + i % im.w % 4]) + 0.5f) / 16.f;
            const uint8_t* p = &im.rgb[size_t(i) * 3];
            const int r = std::min(5, int(p[0] / 51.f + t)), g = std::min(6, int(p[1] / 42.5f + t)), b = std::min(5, int(p[2] / 51.f + t));
            const int px = r * 42 + g * 6 + b;
            if (cur < 0) { cur = px; continue; }
            int16_t& n = next[size_t(cur) * 256 + size_t(px)];
            if (n >= 0) { cur = n; continue; }
            code(cur, size);
            if (used < 4096) {
                n = int16_t(used++);
                if (used > (1 << size) && size < 12) ++size;
            } else {
                code(256, size);
                std::fill(next.begin(), next.end(), int16_t(-1));
                size = 9;
                used = 258;
            }
            cur = px;
        }
        code(cur, size);
        code(257, size);
        if (bits) block += char(acc & 255);
        if (!block.empty()) flush();
        f.put(0);
    }
    ~Gif() { f.put(0x3B); }
};

// Numbers: what a viewer would notice. Uses the boots' real vertices, not only the joints.
int Feet(const Assets& a, const Shot& s) {
    const int n = 120;
    const float units = s.mps / kScale / std::max(0.01f, s.rate);   // ground speed at rate 1, model units a second
    const float ta = s.angle * kPi / 180, dx = -std::sin(ta), dz = -std::cos(ta);
    printf("%s: %.2f s a cycle at %.1f m/s = %.1f steps a second\n", s.name.c_str(), double(s.clip.duration / s.rate), double(s.mps), double(2 * s.rate / s.clip.duration));
    {   // where the face points (the eyes' bone from the head's), + = to his right
        float lo = 1e9f, hi = -1e9f;
        for (int j = 0; j < 24; ++j) {
            const auto q = JointPositions(s.clip, a.bones, s.still ? 0.999f : float(j) / 24.f);
            size_t h = 0, e = 0;
            for (size_t i = 0; i < a.bones.size(); ++i) { if (a.bones[i].name == "Bip01Head") h = i; if (a.bones[i].name == "KnochenAugen") e = i; }
            const float d = std::atan2(-(q[e][0] - q[h][0]), -(q[e][2] - q[h][2])) * 180.f / kPi;
            lo = std::min(lo, d);
            hi = std::max(hi, d);
        }
        printf("  face %+.0f..%+.0f degrees\n", double(lo), double(hi));
    }
    for (int side = 0; side < 2; ++side) {
        std::vector<int> vi;
        for (size_t i = 0; i < a.model.v.size(); ++i) {
            float w = 0;
            for (int k = 0; k < 4; ++k) {
                const std::string& nm = a.bones[std::min(size_t(a.model.v[i].b[k]), a.bones.size() - 1)].name;
                if (nm.rfind(side ? "Bip01RFoot" : "Bip01LFoot", 0) == 0 || nm.rfind(side ? "Bip01RToe" : "Bip01LToe", 0) == 0) w += a.model.v[i].w[k];
            }
            if (w > 0.6f) vi.push_back(int(i));
        }
        std::vector<std::vector<std::array<float, 3>>> p(n);
        for (int j = 0; j < n; ++j) {
            std::vector<Vec4> pos, rot;
            JointPose(s.clip, a.bones, float(j) / n, pos, rot);
            for (int i : vi) {
                const Vert& v = a.model.v[size_t(i)];
                std::array<float, 3> o{};
                for (int k = 0; k < 4; ++k) {
                    if (v.w[k] <= 0) continue;
                    const auto& m = a.model.inv[v.b[k]];
                    float r[3];
                    for (int c = 0; c < 3; ++c) r[c] = v.p[0] * m[c] + v.p[1] * m[4 + c] + v.p[2] * m[8 + c] + m[12 + c];
                    const Vec4& q = rot[v.b[k]];
                    const float cx = q[1] * r[2] - q[2] * r[1] + q[3] * r[0], cy = q[2] * r[0] - q[0] * r[2] + q[3] * r[1], cz = q[0] * r[1] - q[1] * r[0] + q[3] * r[2];
                    o[0] += v.w[k] * (r[0] + 2 * (q[1] * cz - q[2] * cy) + pos[v.b[k]][0]);
                    o[1] += v.w[k] * (r[1] + 2 * (q[2] * cx - q[0] * cz) + pos[v.b[k]][1]);
                    o[2] += v.w[k] * (r[2] + 2 * (q[0] * cy - q[1] * cx) + pos[v.b[k]][2]);
                }
                p[size_t(j)].push_back(o);
            }
        }
        if (getenv("DETAIL")) {   // the leg's joints: along the way (with the floor taken out), height, hip-ankle distance
            auto at = [&](const char* nm) { for (size_t i = 0; i < a.bones.size(); ++i) if (a.bones[i].name == std::string(side ? "Bip01R" : "Bip01L") + nm) return i; return size_t(0); };
            for (int j = 0; j < n; j += 4) {
                const auto q = JointPositions(s.clip, a.bones, float(j) / n);
                const Vec4 &H = q[at("Thigh")], &A = q[at("Foot")], &B = q[at("Toe0")];
                const float gone = float(j) / n * s.clip.duration * units;
                printf("    %.2f  hip %+.3f,%.3f  ankle %+.3f,%.3f  ball %+.3f,%.3f (floor %+.3f)  leg %.3f\n", double(j) / n, double(H[0] * dx + H[2] * dz), double(H[1]),
                       double(A[0] * dx + A[2] * dz), double(A[1]), double(B[0] * dx + B[2] * dz), double(B[1]), double(B[0] * dx + B[2] * dz + gone),
                       double(std::sqrt((H[0] - A[0]) * (H[0] - A[0]) + (H[1] - A[1]) * (H[1] - A[1]) + (H[2] - A[2]) * (H[2] - A[2]))));
            }
        }
        // Planted = a vertex within 6 mm of the floor in two neighbouring frames; it should move with the floor.
        const float dt = s.clip.duration / n;
        float slideSum = 0, low = 1e9f;
        int planted = 0;
        for (int j = 0; j < n; ++j) {
            const auto &A = p[size_t(j)], &B = p[size_t((j + 1) % n)];
            float best = 1e9f, lj = 1e9f;
            for (size_t i = 0; i < A.size(); ++i) {
                low = std::min(low, A[i][1]);
                lj = std::min(lj, A[i][1]);
                if (A[i][1] > kSole + 0.006f || B[i][1] > kSole + 0.006f) continue;
                const float vx = (B[i][0] - A[i][0]) / dt + dx * units, vz = (B[i][2] - A[i][2]) / dt + dz * units;
                best = std::min(best, std::sqrt(vx * vx + vz * vz));
            }
            if (getenv("DETAIL") && j % 4 == 0) printf("    %.2f lowest %+.3f%s", double(j) / n, double(lj - kSole), best < 1e8f ? "" : "\n");
            if (getenv("DETAIL") && j % 4 == 0 && best < 1e8f) printf("  slide %.2f\n", double(best * kScale * s.rate));
            if (best < 1e8f) { ++planted; slideSum += best; }
        }
        printf("  %s boot: on the floor %2d%% of the cycle, sliding at %.2f m/s there (he moves at %.1f), lowest point %+.3f\n", side ? "right" : "left ",
               planted * 100 / n, planted ? double(slideSum / planted * kScale * s.rate) : 0.0, double(s.mps), double(low - kSole));
    }
    return 0;
}
} // namespace

int main(int argc, char** argv) {
    auto W = [](const char* s) { return std::wstring(s, s + strlen(s)); };
    if (argc < 4) { fprintf(stderr, "usage: see the top of tools/anim_view.cpp\n"); return 2; }
    Assets a;
    if (!Load(W(argv[1]), a)) { fprintf(stderr, "can't read Santa from %s\n", argv[1]); return 1; }
    const std::string cmd = argv[2];
    std::vector<Shot> shots;
    const std::string specs = cmd == "feet" ? argv[3] : argc > 4 ? argv[4] : "";
    for (size_t p = 0; p <= specs.size();) {
        const size_t e = std::min(specs.find(',', p), specs.size());
        Shot s;
        if (!MakeShot(a, specs.substr(p, e - p), s)) { fprintf(stderr, "unknown clip\n"); return 2; }
        shots.push_back(std::move(s));
        p = e + 1;
    }
    if (cmd == "joints") {   // joints <anything> <clip>: every bone's place at the start of the clip
        const auto p = JointPositions(shots[0].clip, a.bones, 0.f);
        for (size_t i = 0; i < a.bones.size(); ++i) printf("%2d <%2d %-22s %+.3f %+.3f %+.3f\n", int(i), a.bones[i].parent, a.bones[i].name.c_str(), double(p[i][0]), double(p[i][1]), double(p[i][2]));
        return 0;
    }
    if (cmd == "feet") { for (const Shot& s : shots) Feet(a, s); return 0; }
    const int cw = getenv("CELL") ? atoi(getenv("CELL")) : 250, ch = cw * 116 / 100;
    auto blank = [](int w, int h) { Image im; im.w = w; im.h = h; im.rgb.assign(size_t(w) * h * 3, 0); im.z.assign(size_t(w) * h, 1e9f); return im; };
    if (cmd == "sheet") {
        const int cols = argc > 5 ? atoi(argv[5]) : 8;
        static const View views[] = { { 0, 18 }, { 180, 8 }, { 90, 8 } };   // the game's camera, from the front, from a side
        const int rows = getenv("LEGS") ? 1 : 3;
        const View side[] = { { getenv("YAW") ? float(atof(getenv("YAW"))) : 90.f, getenv("YAW") ? 18.f : 5.f } };
        Image im = blank(cw * cols, ch * rows * int(shots.size()));
        for (size_t k = 0; k < shots.size(); ++k)
            for (int r = 0; r < rows; ++r)
                for (int c = 0; c < cols; ++c) {
                    const float ph = float(c) / cols, t = ph * shots[k].clip.duration / shots[k].rate;
                    Draw(a, shots[k], ph, t * shots[k].mps / kScale, rows == 1 ? side[0] : views[r], im, c * cw, (int(k) * rows + r) * ch, cw, ch);
                }
        WriteBmp(W(argv[3]), im);
    } else if (cmd == "gif") {
        const float yaw = argc > 5 ? float(atof(argv[5])) : 0.f, seconds = argc > 6 ? float(atof(argv[6])) : 2.f;
        Gif g(W(argv[3]), cw * int(shots.size()), ch);
        for (int f = 0; f < int(seconds * 33.3f); ++f) {
            Image im = blank(cw * int(shots.size()), ch);
            const float t = float(f) * 0.03f;
            for (size_t k = 0; k < shots.size(); ++k) {
                const float ph = t * shots[k].rate / shots[k].clip.duration;
                Draw(a, shots[k], std::min(ph - std::floor(ph), 0.9999f), t * shots[k].mps / kScale, { yaw, yaw == 0.f ? 18.f : 8.f }, im, int(k) * cw, 0, cw, ch);
            }
            g.Frame(im, 3);
        }
    } else return 2;
    return 0;
}
