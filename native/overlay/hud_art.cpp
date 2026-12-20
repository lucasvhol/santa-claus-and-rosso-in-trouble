#include "overlay/hud_art.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace scit::overlay::hudart {
namespace {

constexpr int kW = 1024, kH = 512;
constexpr std::string_view kChars = "0123456789:./";
struct C4 { float r = 0, g = 0, b = 0, a = 0; };   // 0..1, straight alpha
struct Cover { int w = 0, h = 0; float x = 0, y = 0, advance = 0; std::vector<float> a; };   // a digit with a 2 px border

std::array<Cover, kChars.size()> g_cover;
bool g_haveDigits = false;
std::array<std::array<Digit, kChars.size()>, kStyles> g_digits{};
std::array<Sprite, kIcons> g_icons{};
skin::Image g_image;
std::atomic<bool> g_ready{ false };

float Smooth(float a, float b, float x) { const float t = std::clamp((x - a) / (b - a), 0.f, 1.f); return t * t * (3.f - 2.f * t); }
C4 Mix(C4 a, C4 b, float t) { return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t }; }
C4 Rgb(int r, int g, int b, float a = 1.f) { return { float(r) / 255.f, float(g) / 255.f, float(b) / 255.f, a }; }
C4 Over(C4 top, C4 under) {
    const float a = top.a + under.a * (1.f - top.a);
    if (a <= 0.f) return {};
    const float k = under.a * (1.f - top.a);
    return { (top.r * top.a + under.r * k) / a, (top.g * top.a + under.g * k) / a, (top.b * top.a + under.b * k) / a, a };
}

struct Canvas {
    std::vector<uint8_t> px = std::vector<uint8_t>(size_t(kW) * kH * 4, 0);
    int x = 2, y = 2, row = 0;
    bool Place(int w, int h, int& ox, int& oy) {
        if (x + w + 2 > kW) { x = 2; y += row + 2; row = 0; }
        if (y + h + 2 > kH) return false;
        ox = x; oy = y;
        x += w + 2;
        row = std::max(row, h);
        return true;
    }
    void Put(int px_, int py, C4 c) {
        uint8_t* p = &px[(size_t(py) * kW + px_) * 4];
        const float v[4] = { c.r, c.g, c.b, c.a };
        for (int i = 0; i < 4; ++i) p[i] = uint8_t(std::clamp(v[i], 0.f, 1.f) * 255.f + 0.5f);
    }
};
Sprite SpriteAt(int x, int y, int w, int h) { return { float(x) / kW, float(y) / kH, float(x + w) / kW, float(y + h) / kH, float(w), float(h) }; }

// Puts the game's warm white glow under a picture: its outline grown and blurred by `r` pixels.
void Glow(std::vector<C4>& im, int w, int h, float r) {
    const std::vector<C4> src = im;
    const int n = int(std::ceil(r));
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            float best = 0.f;
            for (int dy = -n; dy <= n; ++dy)
                for (int dx = -n; dx <= n; ++dx) {
                    const int sx = x + dx, sy = y + dy;
                    if (sx < 0 || sy < 0 || sx >= w || sy >= h) continue;
                    const float d = std::sqrt(float(dx * dx + dy * dy)) / r;
                    if (d < 1.f) best = std::max(best, src[size_t(sy) * w + sx].a * (1.f - d) * (1.f - d * 0.4f));
                }
            im[size_t(y) * w + x] = Over(src[size_t(y) * w + x], Rgb(255, 250, 232, best * 0.85f));
        }
}

// ---- the heart ----
struct P { float x, y; };
const std::vector<P>& Outline() {   // x -1..1, y down, about -0.9..1
    static const std::vector<P> o = [] {
        std::vector<P> v;
        for (int i = 0; i < 160; ++i) {
            const float t = float(i) / 160.f * 6.2831853f, s = std::sin(t);
            v.push_back({ s * s * s, -(13.f * std::cos(t) - 5.f * std::cos(2 * t) - 2.f * std::cos(3 * t) - std::cos(4 * t)) / 16.f + 0.06f });
        }
        return v;
    }();
    return o;
}
float Inside(float x, float y) {   // distance to the edge, positive inside
    const auto& o = Outline();
    float best = 1e9f;
    bool in = false;
    for (size_t i = 0, j = o.size() - 1; i < o.size(); j = i++) {
        const float ex = o[j].x - o[i].x, ey = o[j].y - o[i].y, wx = x - o[i].x, wy = y - o[i].y;
        const float k = std::clamp((wx * ex + wy * ey) / std::max(1e-9f, ex * ex + ey * ey), 0.f, 1.f);
        const float dx = wx - ex * k, dy = wy - ey * k;
        best = std::min(best, dx * dx + dy * dy);
        if ((o[i].y > y) != (o[j].y > y) && x < (o[j].x - o[i].x) * (y - o[i].y) / (o[j].y - o[i].y) + o[i].x) in = !in;
    }
    return (in ? 1.f : -1.f) * std::sqrt(best);
}
float TopOf(float x) {   // the heart's upper edge at x
    static const std::vector<float> t = [] {
        std::vector<float> v(201, 1.f);
        for (int i = 0; i <= 200; ++i)
            for (float y = -1.1f; y < 0.6f; y += 0.01f) if (Inside(float(i) / 100.f - 1.f, y) > 0.f) { v[size_t(i)] = y; break; }
        return v;
    }();
    return t[size_t(std::clamp(int(x * 100.f + 100.5f), 0, 200))];
}
enum class Fill { Red, Lost };
C4 HeartColour(float x, float y, float in, Fill fill, bool snow) {
    const C4 line = fill == Fill::Red ? Rgb(62, 10, 12) : Rgb(34, 28, 44);
    C4 c;
    if (fill == Fill::Red) {
        c = Mix(Rgb(124, 10, 18), Rgb(212, 32, 30), Smooth(0.02f, 0.36f, in));
        c = Mix(c, Rgb(246, 96, 70), 0.75f * Smooth(0.75f, 0.f, std::hypot(x + 0.42f, y + 0.22f)) * Smooth(0.05f, 0.3f, in));   // lit from the left
        c = Mix(c, Rgb(104, 6, 22), 0.5f * Smooth(0.2f, 1.1f, x * 0.55f + y * 0.75f));
        c = Mix(c, Rgb(255, 120, 92), 0.07f * std::sin(x * 21.f + y * 13.f) * std::sin(y * 9.f - x * 5.f));                      // brush marks
        const float u = (x + 0.50f) * 0.82f - (y + 0.12f) * -0.57f, v = (x + 0.50f) * -0.57f + (y + 0.12f) * 0.82f;
        c = Mix(c, Rgb(255, 236, 222), 0.9f * Smooth(1.f, 0.55f, std::sqrt(u * u / 0.012f + v * v / 0.035f)));                  // the shine
    } else {
        c = Mix(Rgb(44, 38, 58, 0.82f), Rgb(84, 76, 104, 0.82f), Smooth(0.f, 0.5f, in));
    }
    float below = 1.f, side = 0.f;   // the snow lies over the dark line and a little above it
    if (snow) {
        side = Smooth(0.93f, 0.80f, std::fabs(x));
        const float deep = 0.27f + 0.07f * std::sin(x * 8.f + 0.9f) + 0.045f * std::sin(x * 19.f + 0.4f);
        below = y - TopOf(x) - deep * side * (0.62f + 0.38f * Smooth(0.f, 0.22f, std::fabs(x)));
        c = Mix(c, Rgb(84, 6, 20), 0.6f * Smooth(0.10f, 0.f, below) * Smooth(-0.02f, 0.f, below) * side);   // its shadow
    }
    c = Mix(line, c, Smooth(0.045f, 0.075f, in));
    c.a *= Smooth(-0.012f, 0.012f, in);
    if (snow && side > 0.f) {
        const float above = y - TopOf(x) + 0.055f * side;
        C4 s = Mix(Rgb(253, 254, 255), Rgb(150, 184, 226), Smooth(-0.13f, 0.f, below));
        s = Mix(s, Rgb(92, 112, 156), Smooth(0.03f, 0.f, above) * 0.8f);   // a thin edge, as on the painted art
        s.a = Smooth(0.012f, -0.012f, below) * Smooth(-0.012f, 0.012f, above) * Smooth(0.f, 0.2f, side);
        c = Over(s, c);
    }
    return c;
}
// Same supersampling, feathered coverage and halo as the life counter.
C4 ShieldColour(float x,float y) {
    const float u=std::abs(x);
    const float top=y+.99f-.26f*u+.09f*u*u;
    const float side=.916f-u-.055f*(y+.8f)-.59f*std::pow(std::max(0.f,y+.31f),2.35f);
    const float depth=std::min(top,side/std::sqrt(1.f+2.f*std::pow(std::max(0.f,y+.31f),2.7f)));
    if(depth<-.018f) return {};
    const float light=Smooth(.8f,-.9f,x*.75f+y*.65f);
    C4 paint=Mix(Rgb(7,49,51),Rgb(35,168,133),light);
    paint=Mix(paint,Rgb(149,238,195),.32f*Smooth(.57f,0.f,std::hypot(x+.36f,y+.42f)));
    const float v=std::abs(y+.083f);
    const float star=std::min(std::min(u,v)+.19f*std::max(u,v)-.102f,
                              std::abs(u-v)*.707f+.16f*(u+v)-.091f);
    paint=Mix(paint,Rgb(255,245,195),Smooth(.015f,-.012f,star));
    const C4 rim=Mix(Rgb(169,91,16),Rgb(255,235,130),light);
    C4 c=Mix(Rgb(54,31,24),rim,Smooth(.035f,.078f,depth));
    c=Mix(c,Rgb(255,252,214),.83f*Smooth(.039f,0.f,std::abs(depth-.097f)));
    c=Mix(c,Rgb(98,50,19),Smooth(.144f,.203f,depth));
    c=Mix(c,paint,Smooth(.195f,.238f,depth));
    c.a=Smooth(-.016f,.016f,depth);
    return c;
}

std::vector<C4> PaintCounter(Icon kind) {
    constexpr int N = kIconSize, kS = 3;
    std::vector<C4> im(size_t(N) * N);
    const float half = N * 0.5f, unit = N * 0.38f;
    const int have = kind >= kNext0 && kind <= kNext3 ? kind - kNext0 : -1;
    for (int py = 0; py < N; ++py)
        for (int px = 0; px < N; ++px) {
            C4 sum;
            for (int k = 0; k < kS * kS; ++k) {
                float x = (float(px) + (float(k % kS) + 0.5f) / kS - half) / unit, y = (float(py) + (float(k / kS) + 0.5f) / kS - half) / unit;
                C4 c;
                const float cy = -0.10f;   // where the quarters meet
                if (kind == kShield) c=ShieldColour(x,y);
                else if (kind == kPiece) {      // four quarters, a little apart
                    constexpr float gap = 0.09f;
                    const float qx = x < 0.f ? -1.f : 1.f, qy = y < cy ? -1.f : 1.f;
                    const float ox = (x - qx * gap) , oy = (y - qy * gap);
                    const float edge = std::min(qx * ox, qy * (oy - cy)), in = std::min(Inside(ox, oy), edge);
                    c = HeartColour(ox, oy, in, Fill::Red, false);
                } else if (have >= 0) {    // quarters found, clockwise from the top left
                    const int q = y < cy ? (x < 0.f ? 0 : 1) : (x < 0.f ? 3 : 2);
                    const float in = Inside(x, y), cross = std::min(std::fabs(x), std::fabs(y - cy));
                    c = HeartColour(x, y, in, q < have ? Fill::Red : Fill::Lost, false);
                    c = Mix(c, Rgb(226, 178, 78, c.a), Smooth(0.035f, 0.015f, cross) * 0.9f);
                    const float a = c.a;
                    c = Mix(Rgb(226, 178, 78), c, Smooth(0.05f, 0.085f, in));   // a gold edge: still growing
                    c.a = std::max(a, Smooth(-0.012f, 0.012f, in) * Smooth(0.085f, 0.05f, in));
                } else {
                    c = HeartColour(x, y, Inside(x, y), kind == kHeart ? Fill::Red : Fill::Lost, kind == kHeart);
                }
                sum.r += c.r * c.a; sum.g += c.g * c.a; sum.b += c.b * c.a; sum.a += c.a;
            }
            if (sum.a > 0.f) im[size_t(py) * N + px] = { sum.r / sum.a, sum.g / sum.a, sum.b / sum.a, sum.a / float(kS * kS) };
        }
    Glow(im, N, N, kind == kHeartLost ? 7.f : 12.f);
    return im;
}

} // namespace

void SetDigits(const gamefont::Font& font, const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h) {
    static const int kRgbaIndex[4] = { 2, 1, 0, 3 };   // memory byte (B G R A) -> DecodeDds' order
    for (size_t i = 0; i < kChars.size(); ++i) {
        const gamefont::Glyph* g = font.Find(uint32_t(kChars[i]));
        if (!g || g->x1 > w || g->y1 > h) return;
        Cover& c = g_cover[i];
        c.w = g->x1 - g->x0 + 4;
        c.h = g->y1 - g->y0 + 4;
        c.x = float(g->a) - 2.f;
        c.y = float(font.ascent + g->yoff) - 2.f;
        c.advance = float(g->Advance());
        c.a.assign(size_t(c.w) * c.h, 0.f);
        for (int y = 0; y < c.h - 4; ++y)
            for (int x = 0; x < c.w - 4; ++x)
                c.a[size_t(y + 2) * c.w + x + 2] = float(rgba[(size_t(g->y0 + y) * w + g->x0 + x) * 4 + kRgbaIndex[g->channel & 3]]) / 255.f;
    }
    g_haveDigits = true;
}

bool Build(const std::vector<uint8_t>& ui, uint32_t w, uint32_t h) {
    Canvas cv;
    if (!g_haveDigits) return false;
    struct Shade { C4 dark, light, edge; };
    static const Shade kShade[kStyles] = {
        { Rgb(48, 66, 16), Rgb(98, 124, 52), Rgb(182, 178, 172) },
        { Rgb(66, 55, 52), Rgb(116, 104, 98), Rgb(184, 176, 172) },
        { Rgb(116, 14, 12), Rgb(214, 66, 48), Rgb(232, 206, 196) },
        { Rgb(140, 92, 10), Rgb(240, 196, 84), Rgb(250, 238, 204) },
    };
    for (int s = 0; s < kStyles; ++s)
        for (size_t i = 0; i < kChars.size(); ++i) {
            const Cover& c = g_cover[i];
            int ox = 0, oy = 0;
            if (!cv.Place(c.w, c.h, ox, oy)) return false;
            for (int y = 0; y < c.h; ++y)
                for (int x = 0; x < c.w; ++x) {
                    const float a = c.a[size_t(y) * c.w + x];
                    float grown = a, inner = a;
                    for (int dy = -1; dy <= 1; ++dy)
                        for (int dx = -1; dx <= 1; ++dx) {
                            const int nx = x + dx, ny = y + dy;
                            const float n = nx < 0 || ny < 0 || nx >= c.w || ny >= c.h ? 0.f : c.a[size_t(ny) * c.w + nx];
                            grown = std::max(grown, n * (dx && dy ? 0.7f : 1.f));
                        }
                    // Measured on the game's own digits: darkest along the diagonal x + y = 34, light in both corners.
                    const float u = float(x - 2 + y - 2), t = u < 34.f ? Smooth(34.f, 6.f, u) : Smooth(34.f, 60.f, u);
                    const C4 body = Mix(kShade[s].dark, kShade[s].light, t);
                    C4 out = Mix(kShade[s].edge, body, Smooth(0.55f, 1.f, inner));
                    out.a = grown;
                    cv.Put(ox + x, oy + y, out);
                }
            g_digits[size_t(s)][i] = { SpriteAt(ox, oy, c.w, c.h), c.x, c.y, c.advance };
        }
    skin::UvRect r{};
    if (!skin::SpriteUv(skin::kDangerSign, r)) return false;
    {
        constexpr int kPad = 14;
        const int sx = int(std::min(r.u0, r.u1) * float(w) + 0.5f), sy = int(std::min(r.v0, r.v1) * float(h) + 0.5f), sw = int(r.w), sh = int(r.h);
        const int dw = sw + 2 * kPad, dh = sh + 2 * kPad;
        std::vector<C4> im(size_t(dw) * dh);
        for (int y = 0; y < sh; ++y)
            for (int x = 0; x < sw; ++x) {
                const uint8_t* p = &ui[(size_t(sy + y) * w + sx + x) * 4];
                im[size_t(y + kPad) * dw + x + kPad] = Rgb(p[0], p[1], p[2], float(p[3]) / 255.f);
            }
        Glow(im, dw, dh, 13.f);
        int ox = 0, oy = 0;
        if (!cv.Place(dw, dh, ox, oy)) return false;
        for (int y = 0; y < dh; ++y) for (int x = 0; x < dw; ++x) cv.Put(ox + x, oy + y, im[size_t(y) * dw + x]);
        g_icons[kDanger] = SpriteAt(ox, oy, dw, dh);
    }
    for (int i = kHeart; i < kIcons; ++i) {
        const std::vector<C4> im = PaintCounter(Icon(i));
        int ox = 0, oy = 0;
        if (!cv.Place(kIconSize, kIconSize, ox, oy)) return false;
        for (int y = 0; y < kIconSize; ++y) for (int x = 0; x < kIconSize; ++x) cv.Put(ox + x, oy + y, im[size_t(y) * kIconSize + x]);
        g_icons[size_t(i)] = SpriteAt(ox, oy, kIconSize, kIconSize);
    }
    g_image = skin::BuildMips(cv.px, kW, kH);
    for (Cover& c : g_cover) c.a = {};
    g_ready = true;
    return true;
}

const skin::Image* Loaded() { return g_ready && !g_image.levels.empty() ? &g_image : nullptr; }
void ReleaseCpuCopy() { if (g_ready) { g_image.levels.clear(); g_image.levels.shrink_to_fit(); } }

bool IconOf(Icon i, Sprite& out) {
    if (!g_ready || i < 0 || i >= kIcons) return false;
    out = g_icons[size_t(i)];
    return true;
}
bool DigitOf(Style s, char c, Digit& out) {
    const size_t i = kChars.find(c);
    if (!g_ready || i == std::string_view::npos || s < 0 || s >= kStyles) return false;
    out = g_digits[size_t(s)][i];
    return true;
}
float Measure(std::string_view text) {
    float w = 0.f;
    Digit d;
    for (char c : text) if (DigitOf(kGreen, c, d)) w += d.advance;
    return w;
}

} // namespace scit::overlay::hudart
