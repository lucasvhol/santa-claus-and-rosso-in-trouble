// See santa_skin.hpp.
#include "anim/santa_skin.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace scit::anim::skin {
namespace {

constexpr float kDeg = 3.14159265358979f / 180.f;

template <class T> bool Get(const std::string& d, size_t at, T& v) {
    if (at + sizeof v > d.size()) return false;
    std::memcpy(&v, d.data() + at, sizeof v);
    return true;
}
template <class T> void Put(std::string& s, T v) { s.append(reinterpret_cast<const char*>(&v), sizeof v); }

struct Quat { float x, y, z, w; };

Quat FromRotation(const float m[3][3]) {
    Quat q{};
    const float tr = m[0][0] + m[1][1] + m[2][2];
    if (tr > 0.f) {
        const float s = std::sqrt(tr + 1.f) * 2.f;
        q = { (m[2][1] - m[1][2]) / s, (m[0][2] - m[2][0]) / s, (m[1][0] - m[0][1]) / s, 0.25f * s };
    } else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
        const float s = std::sqrt(1.f + m[0][0] - m[1][1] - m[2][2]) * 2.f;
        q = { 0.25f * s, (m[0][1] + m[1][0]) / s, (m[0][2] + m[2][0]) / s, (m[2][1] - m[1][2]) / s };
    } else if (m[1][1] > m[2][2]) {
        const float s = std::sqrt(1.f + m[1][1] - m[0][0] - m[2][2]) * 2.f;
        q = { (m[0][1] + m[1][0]) / s, 0.25f * s, (m[1][2] + m[2][1]) / s, (m[0][2] - m[2][0]) / s };
    } else {
        const float s = std::sqrt(1.f + m[2][2] - m[0][0] - m[1][1]) * 2.f;
        q = { (m[0][2] + m[2][0]) / s, (m[1][2] + m[2][1]) / s, 0.25f * s, (m[1][0] - m[0][1]) / s };
    }
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (n > 0.f) { q.x /= n; q.y /= n; q.z /= n; q.w /= n; }
    if (q.w < 0.f) { q.x = -q.x; q.y = -q.y; q.z = -q.z; q.w = -q.w; }
    return q;
}

void ToRotation(const Quat& q, float m[3][3]) {
    const float x = q.x, y = q.y, z = q.z, w = q.w;
    m[0][0] = 1 - 2 * (y * y + z * z); m[0][1] = 2 * (x * y - z * w);     m[0][2] = 2 * (x * z + y * w);
    m[1][0] = 2 * (x * y + z * w);     m[1][1] = 1 - 2 * (x * x + z * z); m[1][2] = 2 * (y * z - x * w);
    m[2][0] = 2 * (x * z - y * w);     m[2][1] = 2 * (y * z + x * w);     m[2][2] = 1 - 2 * (x * x + y * y);
}

Quat Slerp(Quat a, Quat b, float f) {
    float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (d < 0.f) { b = { -b.x, -b.y, -b.z, -b.w }; d = -d; }
    float wa = 1.f - f, wb = f;
    if (d < 0.9995f) {
        const float th = std::acos(std::min(d, 1.f)), s = std::sin(th);
        wa = std::sin((1.f - f) * th) / s;
        wb = std::sin(f * th) / s;
    }
    Quat q{ a.x * wa + b.x * wb, a.y * wa + b.y * wb, a.z * wa + b.z * wb, a.w * wa + b.w * wb };
    const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (n > 0.f) { q.x /= n; q.y /= n; q.z /= n; q.w /= n; }
    return q;
}

// A bone as scale x rotation + offset.
struct Parts { float scale; Quat q; float t[3]; };
Parts Split(const Bone34& b) {
    Parts p{};
    float n = 0.f;
    for (int c = 0; c < 3; ++c) n += std::sqrt(b.r[0][c] * b.r[0][c] + b.r[1][c] * b.r[1][c] + b.r[2][c] * b.r[2][c]);
    p.scale = n / 3.f;
    float m[3][3];
    const float inv = p.scale > 1e-6f ? 1.f / p.scale : 0.f;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) m[i][j] = b.r[i][j] * inv;
    p.q = FromRotation(m);
    for (int i = 0; i < 3; ++i) p.t[i] = b.r[i][3];
    return p;
}
Bone34 Join(const Parts& p) {
    Bone34 b{};
    float m[3][3];
    ToRotation(p.q, m);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) b.r[i][j] = m[i][j] * p.scale;
        b.r[i][3] = p.t[i];
    }
    return b;
}

int16_t Q16(float v, float k) { return int16_t(std::clamp(std::lround(v * k), -32767L, 32767L)); }

} // namespace

// ---- rigid moves ----
Rigid Identity() { return Rigid{ { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }, { 0, 0, 0 } }; }

Rigid YawMove(const float from[3], float fromYaw, const float to[3], float toYaw) {
    const float th = (toYaw - fromYaw) * kDeg, c = std::cos(th), s = std::sin(th);
    Rigid m{ { { c, 0, s }, { 0, 1, 0 }, { -s, 0, c } }, { 0, 0, 0 } };
    float rf[3];
    ApplyPoint(Rigid{ { { c, 0, s }, { 0, 1, 0 }, { -s, 0, c } }, { 0, 0, 0 } }, from, rf);
    for (int i = 0; i < 3; ++i) m.t[i] = to[i] - rf[i];
    return m;
}

Rigid Inverse(const Rigid& m) {
    Rigid r{};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) r.R[i][j] = m.R[j][i];
    for (int i = 0; i < 3; ++i) r.t[i] = -(r.R[i][0] * m.t[0] + r.R[i][1] * m.t[1] + r.R[i][2] * m.t[2]);
    return r;
}

Rigid Compose(const Rigid& b, const Rigid& a) {
    Rigid r{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) r.R[i][j] = b.R[i][0] * a.R[0][j] + b.R[i][1] * a.R[1][j] + b.R[i][2] * a.R[2][j];
        r.t[i] = b.R[i][0] * a.t[0] + b.R[i][1] * a.t[1] + b.R[i][2] * a.t[2] + b.t[i];
    }
    return r;
}

void ApplyPoint(const Rigid& m, const float p[3], float out[3]) {
    for (int i = 0; i < 3; ++i) out[i] = m.R[i][0] * p[0] + m.R[i][1] * p[1] + m.R[i][2] * p[2] + m.t[i];
}

Bone34 Apply(const Rigid& m, const Bone34& b) {
    Bone34 o{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j) o.r[i][j] = m.R[i][0] * b.r[0][j] + m.R[i][1] * b.r[1][j] + m.R[i][2] * b.r[2][j];
        o.r[i][3] += m.t[i];
    }
    return o;
}

// ---- network pose: u8 version 1, u8 count, then per bone u16 scale (1/16384), i16 quaternion xyzw
// (1/32767), i16 offset xyz (1/4096 m: +-8 m) ----
std::string EncodePose(const std::vector<Bone34>& local) {
    std::string s;
    const size_t n = std::min<size_t>(local.size(), kMaxPoseBones);
    s.reserve(2 + n * 16);
    Put(s, uint8_t(1));
    Put(s, uint8_t(n));
    for (size_t i = 0; i < n; ++i) {
        const Parts p = Split(local[i]);
        Put(s, uint16_t(std::clamp(std::lround(p.scale * 16384.f), 0L, 65535L)));
        for (float v : { p.q.x, p.q.y, p.q.z, p.q.w }) Put(s, Q16(v, 32767.f));
        for (float v : p.t) Put(s, Q16(v, 4096.f));
    }
    return s;
}

bool DecodePose(const std::string& blob, std::vector<Bone34>& local) {
    uint8_t ver = 0, n = 0;
    if (!Get(blob, 0, ver) || !Get(blob, 1, n) || ver != 1 || n == 0 || n > kMaxPoseBones || blob.size() != 2 + size_t(n) * 16) return false;
    local.resize(n);
    size_t at = 2;
    for (uint8_t i = 0; i < n; ++i) {
        uint16_t sc = 0;
        int16_t v[7] = {};
        Get(blob, at, sc);
        for (int k = 0; k < 7; ++k) Get(blob, at + 2 + size_t(k) * 2, v[k]);
        at += 16;
        Parts p{};
        p.scale = sc / 16384.f;
        p.q = { v[0] / 32767.f, v[1] / 32767.f, v[2] / 32767.f, v[3] / 32767.f };
        const float qn = std::sqrt(p.q.x * p.q.x + p.q.y * p.q.y + p.q.z * p.q.z + p.q.w * p.q.w);
        if (qn < 0.5f) return false;
        p.q = { p.q.x / qn, p.q.y / qn, p.q.z / qn, p.q.w / qn };
        for (int k = 0; k < 3; ++k) p.t[k] = v[4 + k] / 4096.f;
        local[i] = Join(p);
    }
    return true;
}

bool BlendPoses(const std::vector<Bone34>& a, const std::vector<Bone34>& b, float f, std::vector<Bone34>& out) {
    if (a.size() != b.size() || a.empty()) return false;
    f = std::clamp(f, 0.f, 1.f);
    out.resize(a.size());
    for (size_t i = 0; i < a.size(); ++i) {
        const Parts pa = Split(a[i]), pb = Split(b[i]);
        Parts p{};
        p.scale = pa.scale + (pb.scale - pa.scale) * f;
        p.q = Slerp(pa.q, pb.q, f);
        for (int k = 0; k < 3; ++k) p.t[k] = pa.t[k] + (pb.t[k] - pa.t[k]) * f;
        out[i] = Join(p);
    }
    return true;
}

// ---- register layouts ----
int RegsPerBone(Layout l) { return l == Layout::R34 ? 3 : l == Layout::None ? 0 : 4; }
const char* LayoutName(Layout l) {
    switch (l) {
    case Layout::R34: return "4x3 (3 registers per bone)";
    case Layout::R44T: return "4x4 columns";
    case Layout::R44: return "4x4 rows";
    default: return "none";
    }
}

Layout DetectLayout(const float* regs, uint32_t count) {
    if (!regs) return Layout::None;
    auto bones = [](uint32_t n) { return n >= 40 && n <= 64; };
    if (count % 4 == 0 && bones(count / 4)) {
        // Every 4th register (0, 0, 0, 1): columns; every 4th register's w 1 and the others' w 0: rows.
        bool cols = true, rows = true;
        for (uint32_t b = 0; b < count / 4; ++b) {
            const float* r = regs + size_t(b) * 16;
            cols &= std::fabs(r[12]) < 1e-4f && std::fabs(r[13]) < 1e-4f && std::fabs(r[14]) < 1e-4f && std::fabs(r[15] - 1.f) < 1e-4f;
            rows &= std::fabs(r[3]) < 1e-4f && std::fabs(r[7]) < 1e-4f && std::fabs(r[11]) < 1e-4f && std::fabs(r[15] - 1.f) < 1e-4f;
        }
        if (cols) return Layout::R44T;
        if (rows) return Layout::R44;
    }
    if (count % 3 == 0 && bones(count / 3)) return Layout::R34;
    return Layout::None;
}

bool ReadBone(Layout l, const float* regs, Bone34& out) {
    switch (l) {
    case Layout::R34:
    case Layout::R44T:
        std::memcpy(out.r, regs, sizeof out.r);
        return true;
    case Layout::R44:   // rows of the row-vector matrix: column-vector form is its transpose
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) out.r[i][j] = regs[j * 4 + i];
            out.r[i][3] = regs[12 + i];
        }
        return true;
    default: return false;
    }
}

void WriteBone(Layout l, const Bone34& b, float* regs) {
    switch (l) {
    case Layout::R34:
        std::memcpy(regs, b.r, sizeof b.r);
        break;
    case Layout::R44T:
        std::memcpy(regs, b.r, sizeof b.r);
        regs[12] = regs[13] = regs[14] = 0.f;
        regs[15] = 1.f;
        break;
    case Layout::R44:
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) regs[j * 4 + i] = b.r[i][j];
            regs[12 + i] = b.r[i][3];
        }
        regs[3] = regs[7] = regs[11] = 0.f;
        regs[15] = 1.f;
        break;
    default: break;
    }
}

// ---- the suit ----
size_t RecolourSuit(std::vector<uint8_t>& rgba, uint32_t w, uint32_t h, float hueShift) {
    // The suit is a deep, strongly saturated red in large areas; the cheeks are small red spots, the nose
    // and the sack brown, the buckle gold. So: red enough (hue, saturation, soft edges), and part of a
    // connected red area of at least 0.5 % of the texture.
    auto ramp = [](float v, float a, float b) { return std::clamp((v - a) / (b - a), 0.f, 1.f); };
    const size_t n = size_t(w) * h;
    if (rgba.size() < n * 4 || n == 0) return 0;
    std::vector<float> k(n, 0.f);
    std::vector<float> hue(n, 0.f);
    for (size_t p = 0; p < n; ++p) {
        const float r = rgba[p * 4] / 255.f, g = rgba[p * 4 + 1] / 255.f, b = rgba[p * 4 + 2] / 255.f;
        const float mx = std::max({ r, g, b }), mn = std::min({ r, g, b }), d = mx - mn;
        if (mx < 0.06f || d <= 0.f || mx != r) continue;
        float hh = 60.f * std::fmod((g - b) / d, 6.f);
        if (hh > 180.f) hh -= 360.f;
        if (hh < -180.f) hh += 360.f;
        hue[p] = hh;
        k[p] = ramp(d / mx, 0.5f, 0.62f) * (1.f - ramp(std::fabs(hh), 20.f, 24.f));
    }
    // Connected areas of k > 0.5 (4-neighbours); small ones (cheeks, specks) are left alone.
    std::vector<int32_t> comp(n, -1);
    std::vector<size_t> size;
    std::vector<size_t> stack;
    for (size_t p = 0; p < n; ++p) {
        if (k[p] <= 0.5f || comp[p] >= 0) continue;
        const int32_t id = int32_t(size.size());
        size.push_back(0);
        stack.push_back(p);
        comp[p] = id;
        while (!stack.empty()) {
            const size_t q = stack.back();
            stack.pop_back();
            ++size[size_t(id)];
            const size_t x = q % w, y = q / w;
            const size_t nb[4] = { x > 0 ? q - 1 : q, x + 1 < w ? q + 1 : q, y > 0 ? q - w : q, y + 1 < h ? q + w : q };
            for (size_t m : nb)
                if (m != q && comp[m] < 0 && k[m] > 0.5f) { comp[m] = id; stack.push_back(m); }
        }
    }
    const size_t big = n / 200;
    // Soft edge pixels (k <= 0.5) follow a big area next to them.
    auto inBig = [&](size_t p) { return comp[p] >= 0 && size[size_t(comp[p])] >= big; };
    size_t changed = 0;
    for (size_t p = 0; p < n; ++p) {
        if (k[p] <= 0.f) continue;
        bool ok = inBig(p);
        if (!ok && comp[p] < 0) {
            const size_t x = p % w, y = p / w;
            for (int dy = -2; dy <= 2 && !ok; ++dy)
                for (int dx = -2; dx <= 2 && !ok; ++dx) {
                    const long xx = long(x) + dx, yy = long(y) + dy;
                    if (xx >= 0 && yy >= 0 && xx < long(w) && yy < long(h)) ok = inBig(size_t(yy) * w + size_t(xx));
                }
        }
        if (!ok) continue;
        uint8_t* px = rgba.data() + p * 4;
        const float r = px[0] / 255.f, g = px[1] / 255.f, b = px[2] / 255.f;
        const float mx = std::max({ r, g, b }), mn = std::min({ r, g, b }), c = mx - mn;
        const float nh = std::fmod(hue[p] + hueShift + 720.f, 360.f);
        const float x = c * (1.f - std::fabs(std::fmod(nh / 60.f, 2.f) - 1.f));
        float rr = 0, gg = 0, bb = 0;
        switch (int(nh / 60.f) % 6) {
        case 0: rr = c; gg = x; break;
        case 1: rr = x; gg = c; break;
        case 2: gg = c; bb = x; break;
        case 3: gg = x; bb = c; break;
        case 4: rr = x; bb = c; break;
        default: rr = c; bb = x; break;
        }
        const float out[3] = { rr + mn, gg + mn, bb + mn }, in[3] = { r, g, b };
        for (int c3 = 0; c3 < 3; ++c3) px[c3] = uint8_t(std::lround((in[c3] + (out[c3] - in[c3]) * k[p]) * 255.f));
        if (k[p] > 0.5f) ++changed;
    }
    return changed;
}

// ---- the mesh ----
bool ParseSkinnedCrf(const std::string& d, std::vector<SkinPart>& parts, std::string& why) {
    static const uint8_t kTail[8] = { 0x21, 0x80, 0x01, 0x0C, 0x20, 0x00, 0x00, 0x00 };
    parts.clear();
    uint32_t magic = 0, count = 0;
    if (!Get(d, 0, magic) || magic != 0x636E6B66 || !Get(d, 0x18, count) || count == 0 || count > 64) { why = "not a mesh"; return false; }
    size_t p = 0x34;
    for (uint32_t k = 0; k < count; ++k) {
        size_t at = std::string::npos;
        for (size_t q = p; q + 8 <= d.size() && q < p + 4096; ++q) {
            uint32_t nv = 0, nt = 0;
            Get(d, q, nv);
            Get(d, q + 4, nt);
            if (nv == 0 || nv > 200000 || nt == 0 || nt > 400000) continue;
            const size_t f = q + 8 + size_t(nt) * 6;
            if (f + 9 > d.size() || std::memcmp(d.data() + f + 1, kTail, 8) != 0) continue;
            at = q;
            break;
        }
        if (at == std::string::npos) { why = "part " + std::to_string(k) + " not found"; return false; }
        SkinPart sp;
        Get(d, at, sp.vertices);
        Get(d, at + 4, sp.triangles);
        size_t q = at + 8 + size_t(sp.triangles) * 6;
        if (uint8_t(d[q]) != 3) { why = "part " + std::to_string(k) + " is not skinned"; return false; }
        q += 9;
        const size_t nv = sp.vertices;
        if (q + nv * 48 + 16 > d.size()) { why = "cut short"; return false; }
        sp.pos.resize(nv);
        for (size_t i = 0; i < nv; ++i) std::memcpy(sp.pos[i].data(), d.data() + q + i * 32, 12);
        q += nv * 32 + 8 + nv * 8;   // vertices, lightmap UV stream
        uint32_t h0 = 0, h1 = 0;
        Get(d, q, h0);
        Get(d, q + 4, h1);
        if (h0 != 12 || h1 != 8) { why = "no skin stream"; return false; }
        q += 8;
        sp.weight.resize(nv);
        sp.bone.resize(nv);
        for (size_t i = 0; i < nv; ++i) {
            std::memcpy(sp.weight[i].data(), d.data() + q + i * 8, 4);
            std::memcpy(sp.bone[i].data(), d.data() + q + i * 8 + 4, 4);
        }
        q += nv * 8;
        parts.push_back(std::move(sp));
        p = q;
    }
    return true;
}

bool ReadBindMatrices(const std::string& d, std::vector<std::array<float, 16>>& out, std::string& why) {
    uint32_t dir = 0, chunks = 0;
    if (!Get(d, 8, dir) || !Get(d, 16, chunks) || chunks > 4096) { why = "no directory"; return false; }
    uint32_t sk = 0;
    for (uint32_t i = 0; i < chunks; ++i) {
        uint32_t type = 0, off = 0;
        if (!Get(d, size_t(dir) + i * 32, type) || !Get(d, size_t(dir) + i * 32 + 8, off)) break;
        if (type == 0xB8FA7643) sk = off;
    }
    uint32_t ver = 0, n = 0;
    if (!sk || !Get(d, sk, ver) || !Get(d, size_t(sk) + 4, n) || ver != 1 || n == 0 || n > 256) { why = "no skeleton"; return false; }
    out.resize(n);
    for (uint32_t i = 0; i < n; ++i) {
        if (size_t(sk) + 8 + size_t(i + 1) * 64 > d.size()) { why = "cut short"; return false; }
        std::memcpy(out[i].data(), d.data() + sk + 8 + size_t(i) * 64, 64);
        out[i][3] = 0.f;   // the parent index lives there
    }
    return true;
}

} // namespace scit::anim::skin
