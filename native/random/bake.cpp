#include "random/bake.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <regex>

namespace scit::random::bake {
namespace {
V3 Sub(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
V3 Plus(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
V3 Mul(V3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
V3 Norm(V3 a) { const float l = std::sqrt(Dot(a, a)); return l > 1e-12f ? Mul(a, 1.f / l) : V3{ 0, 1, 0 }; }
V3 Min3(V3 a, V3 b) { return { std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z) }; }
V3 Max3(V3 a, V3 b) { return { std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z) }; }
float Axis(V3 v, int a) { return a == 0 ? v.x : (a == 1 ? v.y : v.z); }

uint32_t Hash(uint32_t x) {
    x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; x ^= x >> 16;
    return x;
}

// RGB565 green <-> 0..255 (6 bits).
int G6(uint16_t c) { return (c >> 5) & 63; }
int Expand6(int g) { return (g << 2) | (g >> 4); }
} // namespace

// ---- pages ---------------------------------------------------------------------------------------
uint8_t Page::At(int x, int y) const {
    x = std::clamp(x, 0, w - 1);
    y = std::clamp(y, 0, h - 1);
    return g[size_t(y) * size_t(w) + size_t(x)];
}

bool DecodePage(const std::string& d, Page& out) {
    if (d.size() < 128 || memcmp(d.data(), "DDS ", 4) != 0 || memcmp(d.data() + 84, "DXT1", 4) != 0) return false;
    uint32_t h = 0, w = 0;
    memcpy(&h, d.data() + 12, 4);
    memcpy(&w, d.data() + 16, 4);
    if (!w || !h || (w & 3) || (h & 3) || w > 8192 || h > 8192 || d.size() < 128 + size_t(w) * h / 2) return false;
    out.w = int(w);
    out.h = int(h);
    out.g.assign(size_t(w) * h, 0);
    const auto* p = reinterpret_cast<const uint8_t*>(d.data()) + 128;
    for (uint32_t by = 0; by < h; by += 4)
        for (uint32_t bx = 0; bx < w; bx += 4, p += 8) {
            uint16_t c0, c1;
            uint32_t bits;
            memcpy(&c0, p, 2);
            memcpy(&c1, p + 2, 2);
            memcpy(&bits, p + 4, 4);
            const int g0 = Expand6(G6(c0)), g1 = Expand6(G6(c1));
            int pal[4];
            if (c0 > c1) pal[0] = g0, pal[1] = g1, pal[2] = (2 * g0 + g1) / 3, pal[3] = (g0 + 2 * g1) / 3;
            else pal[0] = g0, pal[1] = g1, pal[2] = (g0 + g1) / 2, pal[3] = 0;
            for (int j = 0; j < 4; ++j)
                for (int i = 0; i < 4; ++i)
                    out.g[size_t(by + j) * w + bx + i] = uint8_t(pal[(bits >> (2 * (4 * j + i))) & 3]);
        }
    return true;
}

std::string EncodePage(const Page& p) {
    std::string d(128 + size_t(p.w) * p.h / 2, '\0');
    auto put = [&](size_t off, uint32_t v) { memcpy(d.data() + off, &v, 4); };
    memcpy(d.data(), "DDS ", 4);
    put(4, 124);
    put(8, 0x1 | 0x2 | 0x4 | 0x1000 | 0x80000);   // caps, height, width, pixelformat, linear size
    put(12, uint32_t(p.h));
    put(16, uint32_t(p.w));
    put(20, uint32_t(p.w) * p.h / 2);
    put(76, 32);
    put(80, 0x4);   // fourcc
    memcpy(d.data() + 84, "DXT1", 4);
    put(108, 0x1000);
    auto* o = reinterpret_cast<uint8_t*>(d.data()) + 128;
    for (int by = 0; by < p.h; by += 4)
        for (int bx = 0; bx < p.w; bx += 4, o += 8) {
            int v[16], lo = 255, hi = 0;
            for (int j = 0; j < 4; ++j)
                for (int i = 0; i < 4; ++i) {
                    v[4 * j + i] = p.At(bx + i, by + j);
                    lo = std::min(lo, v[4 * j + i]);
                    hi = std::max(hi, v[4 * j + i]);
                }
            // Endpoints: the 6-bit greens around the block's range (c0 > c1: the 4-colour mode).
            int g0 = std::min(63, (hi * 63 + 254) / 255), g1 = std::max(0, (lo * 63) / 255);
            if (g0 == g1) { if (g0 < 63) ++g0; else --g1; }
            uint16_t c0 = uint16_t(g0 << 5), c1 = uint16_t(g1 << 5);
            const int e0 = Expand6(g0), e1 = Expand6(g1);
            const int pal[4] = { e0, e1, (2 * e0 + e1) / 3, (e0 + 2 * e1) / 3 };
            uint32_t bits = 0;
            for (int k = 0; k < 16; ++k) {
                int best = 0, bd = 1 << 30;
                for (int c = 0; c < 4; ++c) {
                    const int dd = std::abs(pal[c] - v[k]);
                    if (dd < bd) { bd = dd; best = c; }
                }
                bits |= uint32_t(best) << (2 * k);
            }
            memcpy(o, &c0, 2);
            memcpy(o + 2, &c1, 2);
            memcpy(o + 4, &bits, 4);
        }
    return d;
}

// ---- flags -----------------------------------------------------------------------------------------
std::unordered_map<uint32_t, LightFlags> ParseLightFlags(const std::string& text) {
    std::unordered_map<uint32_t, LightFlags> out;
    static const std::regex head(R"(Element\s*\(\s*(\d+)\s*,)");
    static const std::regex voff(R"(VerticalOffset\s+(-?[0-9.]+))");
    auto it = std::sregex_iterator(text.begin(), text.end(), head);
    std::vector<std::pair<uint32_t, size_t>> starts;
    for (; it != std::sregex_iterator(); ++it) starts.push_back({ uint32_t(std::stoul((*it)[1])), size_t(it->position()) });
    for (size_t i = 0; i < starts.size(); ++i) {
        const size_t a = starts[i].second, b = i + 1 < starts.size() ? starts[i + 1].second : text.size();
        const std::string body = text.substr(a, b - a);
        LightFlags f;
        f.castsAo = body.find("IgnoreAOCasting") == std::string::npos;
        f.receivesAo = body.find("IgnoreAOReceive") == std::string::npos;
        f.setStatic = body.find("SetStatic") != std::string::npos;
        std::smatch m;
        if (std::regex_search(body, m, voff)) f.yOffset = std::stof(m[1]);
        out[starts[i].first] = f;
    }
    return out;
}

bool Casts(const std::string& cls, const LightFlags* f) {
    if (f && !f->castsAo) return false;
    if (cls == "SelfRotating" || cls == "SelfMoving" || cls == "Mover" || cls == "Dynamic") return false;
    const bool soft = cls == "Bonus" || cls == "Extralife" || cls == "Savepoint" || cls == "Bullet" || cls.rfind("Enemy", 0) == 0;
    return !soft || (f && f->setStatic);
}

// ---- placement -------------------------------------------------------------------------------------
V3 PlaceDir(const Placement& p, V3 n) {
    for (int k = 0; k < (p.turns & 3); ++k) n = { n.z, n.y, -n.x };
    return n;
}
V3 Place(const Placement& p, V3 v) {
    v = PlaceDir(p, Mul(v, p.scale));
    return { v.x + p.at.x, v.y + p.at.y + p.yOffset, v.z + p.at.z };
}

// ---- scene -----------------------------------------------------------------------------------------
void Scene::Add(const Mesh& m, const Placement& p) {
    for (const MeshPart& part : m.parts) {
        std::vector<V3> w(part.pos.size());
        for (size_t i = 0; i < w.size(); ++i) w[i] = Place(p, part.pos[i]);
        for (size_t t = 0; t + 2 < part.index.size(); t += 3) {
            const V3 a = w[part.index[t]], b = w[part.index[t + 1]], c = w[part.index[t + 2]];
            tri_.push_back({ a, Sub(b, a), Sub(c, a) });
        }
    }
}

int Scene::BuildNode(int first, int count, int depth) {
    Node n;
    n.lo = { 1e30f, 1e30f, 1e30f };
    n.hi = { -1e30f, -1e30f, -1e30f };
    for (int i = first; i < first + count; ++i) { n.lo = Min3(n.lo, lo_[i]); n.hi = Max3(n.hi, hi_[i]); }
    const int id = int(node_.size());
    node_.push_back(n);
    if (count <= 4 || depth > 40) {
        node_[id].first = first;
        node_[id].count = count;
        return id;
    }
    V3 clo{ 1e30f, 1e30f, 1e30f }, chi{ -1e30f, -1e30f, -1e30f };
    for (int i = first; i < first + count; ++i) { clo = Min3(clo, mid_[i]); chi = Max3(chi, mid_[i]); }
    const V3 ext = Sub(chi, clo);
    const int axis = ext.x > ext.y && ext.x > ext.z ? 0 : (ext.y > ext.z ? 1 : 2);
    const int half = count / 2;
    // Median split on the widest axis of the triangle centres (keeps the per-triangle arrays in step).
    std::vector<int> order(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) order[size_t(i)] = first + i;
    std::nth_element(order.begin(), order.begin() + half, order.end(),
                     [&](int a, int b) { return Axis(mid_[a], axis) < Axis(mid_[b], axis); });
    std::vector<Tri> t2; std::vector<V3> l2, h2, m2;
    for (int i : order) { t2.push_back(tri_[i]); l2.push_back(lo_[i]); h2.push_back(hi_[i]); m2.push_back(mid_[i]); }
    for (int i = 0; i < count; ++i) {
        tri_[size_t(first + i)] = t2[size_t(i)]; lo_[size_t(first + i)] = l2[size_t(i)];
        hi_[size_t(first + i)] = h2[size_t(i)]; mid_[size_t(first + i)] = m2[size_t(i)];
    }
    const int l = BuildNode(first, half, depth + 1);
    const int r = BuildNode(first + half, count - half, depth + 1);
    node_[id].left = l;
    node_[id].right = r;
    return id;
}

void Scene::Build() {
    node_.clear();
    lo_.resize(tri_.size()); hi_.resize(tri_.size()); mid_.resize(tri_.size());
    for (size_t i = 0; i < tri_.size(); ++i) {
        const Tri& t = tri_[i];
        const V3 b = Plus(t.a, t.e1), c = Plus(t.a, t.e2);
        lo_[i] = Min3(t.a, Min3(b, c));
        hi_[i] = Max3(t.a, Max3(b, c));
        mid_[i] = Mul(Plus(lo_[i], hi_[i]), 0.5f);
    }
    if (!tri_.empty()) BuildNode(0, int(tri_.size()), 0);
    lo_.clear(); hi_.clear(); mid_.clear();
    lo_.shrink_to_fit(); hi_.shrink_to_fit(); mid_.shrink_to_fit();
}

bool Scene::Occluded(V3 o, V3 d, float maxT, float* tOut) const {
    if (node_.empty()) return false;
    const V3 inv{ 1.f / (std::fabs(d.x) > 1e-12f ? d.x : 1e-12f), 1.f / (std::fabs(d.y) > 1e-12f ? d.y : 1e-12f),
                  1.f / (std::fabs(d.z) > 1e-12f ? d.z : 1e-12f) };
    int stack[96];
    int sp = 0;
    stack[sp++] = 0;
    while (sp) {
        const Node& n = node_[size_t(stack[--sp])];
        float t0 = 0.f, t1 = maxT;
        for (int a = 0; a < 3; ++a) {
            float ta = (Axis(n.lo, a) - Axis(o, a)) * Axis(inv, a), tb = (Axis(n.hi, a) - Axis(o, a)) * Axis(inv, a);
            if (ta > tb) std::swap(ta, tb);
            t0 = std::max(t0, ta);
            t1 = std::min(t1, tb);
        }
        if (t0 > t1) continue;
        if (n.left < 0) {
            for (int i = n.first; i < n.first + n.count; ++i) {
                const Tri& t = tri_[size_t(i)];
                const V3 p = Cross(d, t.e2);
                const float det = Dot(t.e1, p);
                if (std::fabs(det) < 1e-10f) continue;
                const float inv_det = 1.f / det;
                const V3 s = Sub(o, t.a);
                const float u = Dot(s, p) * inv_det;
                if (u < 0.f || u > 1.f) continue;
                const V3 q = Cross(s, t.e1);
                const float v = Dot(d, q) * inv_det;
                if (v < 0.f || u + v > 1.f) continue;
                const float tt = Dot(t.e2, q) * inv_det;
                if (tt > 1e-4f && tt < maxT) {
                    if (tOut) *tOut = tt;
                    return true;
                }
            }
        } else if (sp + 2 <= 96) {
            stack[sp++] = n.left;
            stack[sp++] = n.right;
        }
    }
    return false;
}

namespace {
// Stratified cosine-weighted directions around n, rotated per seed.
template <class F> void ForRays(V3 n, int rays, uint32_t seed, F&& fn) {
    n = Norm(n);
    const float sgn = n.z >= 0.f ? 1.f : -1.f;   // tangent frame from the normal alone (Duff et al.)
    const float a = -1.f / (sgn + n.z), b = n.x * n.y * a;
    const V3 tx{ 1.f + sgn * n.x * n.x * a, sgn * b, -sgn * n.x };
    const V3 ty{ b, sgn + n.y * n.y * a, -n.y };
    const int sq = std::max(1, int(std::sqrt(float(rays)) + 0.5f));
    const float rot = float(Hash(seed) & 0xFFFF) / 65536.f;
    int cast = 0;
    for (int i = 0; i < sq; ++i)
        for (int j = 0; j < sq; ++j, ++cast) {
            const uint32_t h = Hash(seed * 977u + uint32_t(cast));
            const float r1 = (float(i) + float(h & 0xFF) / 256.f) / float(sq);
            const float r2 = std::fmod((float(j) + float((h >> 8) & 0xFF) / 256.f) / float(sq) + rot, 1.f);
            const float r = std::sqrt(r1), ph = 6.2831853f * r2;
            const float x = r * std::cos(ph), y = r * std::sin(ph), z = std::sqrt(std::max(0.f, 1.f - r1));
            fn(V3{ tx.x * x + ty.x * y + n.x * z, tx.y * x + ty.y * y + n.y * z, tx.z * x + ty.z * y + n.z * z });
        }
}
} // namespace

float Scene::Ao(V3 pos, V3 n, float dist, int rays, uint32_t seed, bool falloff) const {
    const V3 o = Plus(pos, Mul(Norm(n), 0.03f));
    float open = 0.f;
    int cast = 0;
    ForRays(n, rays, seed, [&](V3 d) {
        float t = 0.f;
        ++cast;
        if (!Occluded(o, d, dist, &t)) open += 1.f;
        else if (falloff) open += t / dist;
    });
    return cast ? open / float(cast) : 1.f;
}

float Scene::AoTurned(V3 pos, V3 ln, int turns, float dist, int rays, uint32_t seed) const {
    Placement p;
    p.turns = turns;
    const V3 o = Plus(pos, Mul(Norm(PlaceDir(p, ln)), 0.03f));
    float open = 0.f;
    int cast = 0;
    ForRays(ln, rays, seed, [&](V3 d) {
        ++cast;
        if (!Occluded(o, PlaceDir(p, d), dist)) open += 1.f;
    });
    return cast ? open / float(cast) : 1.f;
}

// ---- samples ---------------------------------------------------------------------------------------
void SampleRect(const MeshPart& part, const Placement& pl, float x0, float y0, float w, float h, int step,
                std::vector<Sample>& out) {
    step = std::max(1, step);
    const int nx = std::max(1, int(w + 0.5f)), ny = std::max(1, int(h + 0.5f));
    std::vector<char> done(size_t(nx) * ny, 0);
    for (size_t t = 0; t + 2 < part.index.size(); t += 3) {
        const int i0 = part.index[t], i1 = part.index[t + 1], i2 = part.index[t + 2];
        // Triangle in rectangle texel space.
        const float ax = part.lu[i0] * w, ay = part.lv[i0] * h, bx = part.lu[i1] * w, by = part.lv[i1] * h;
        const float cx = part.lu[i2] * w, cy = part.lv[i2] * h;
        const float den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy);
        if (std::fabs(den) < 1e-9f) continue;
        const int lx = std::max(0, int(std::floor(std::min({ ax, bx, cx })))), hx = std::min(nx - 1, int(std::ceil(std::max({ ax, bx, cx }))));
        const int ly = std::max(0, int(std::floor(std::min({ ay, by, cy })))), hy = std::min(ny - 1, int(std::ceil(std::max({ ay, by, cy }))));
        for (int y = ly - ly % step; y <= hy; y += step)
            for (int x = lx - lx % step; x <= hx; x += step) {
                if (x < 0 || y < 0 || done[size_t(y) * nx + x]) continue;
                const float px = float(x) + 0.5f, py = float(y) + 0.5f;
                const float w0 = ((by - cy) * (px - cx) + (cx - bx) * (py - cy)) / den;
                const float w1 = ((cy - ay) * (px - cx) + (ax - cx) * (py - cy)) / den;
                const float w2 = 1.f - w0 - w1;
                if (w0 < -1e-3f || w1 < -1e-3f || w2 < -1e-3f) continue;
                done[size_t(y) * nx + x] = 1;
                const V3 lp = Plus(Plus(Mul(part.pos[i0], w0), Mul(part.pos[i1], w1)), Mul(part.pos[i2], w2));
                const V3 ln = Plus(Plus(Mul(part.normal[i0], w0), Mul(part.normal[i1], w1)), Mul(part.normal[i2], w2));
                Sample s;
                s.tx = int(std::floor(x0)) + x;
                s.ty = int(std::floor(y0)) + y;
                s.pos = Place(pl, lp);
                s.n = Norm(PlaceDir(pl, ln));
                s.ln = Norm(ln);
                out.push_back(s);
            }
    }
}

} // namespace scit::random::bake
