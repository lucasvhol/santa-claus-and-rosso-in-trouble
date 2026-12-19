// See paint.hpp.
#include "shooter/paint.hpp"

#include <algorithm>
#include <cmath>

namespace scit::shooter::paint {
namespace {

constexpr float kTwoPi = 6.2831853f;

uint32_t Hash(uint32_t x, uint32_t y, uint32_t s) {
    uint32_t h = x * 0x8DA6B343u ^ y * 0xD8163841u ^ s * 0xCB1AB31Fu;
    h ^= h >> 13; h *= 0x5BD1E995u; h ^= h >> 15;
    return h;
}
float Rand(int x, int y, uint32_t s) { return float(Hash(uint32_t(x), uint32_t(y), s) & 0xFFFF) / 65535.f; }
// Smooth noise that repeats every `px` by `py` cells. 0 .. 1.
float Noise(float x, float y, int px, int py, uint32_t s) {
    const int x0 = int(std::floor(x)), y0 = int(std::floor(y));
    const float fx = x - float(x0), fy = y - float(y0), ux = fx * fx * (3 - 2 * fx), uy = fy * fy * (3 - 2 * fy);
    const auto at = [&](int i, int j) { return Rand(((i % px) + px) % px, ((j % py) + py) % py, s); };
    const float a = at(x0, y0), b = at(x0 + 1, y0), c = at(x0, y0 + 1), d = at(x0 + 1, y0 + 1);
    return (a + (b - a) * ux) * (1 - uy) + (c + (d - c) * ux) * uy;
}
// Several sizes of it on top of each other; u, v in 0 .. 1, `cx` by `cy` cells at the coarsest.
float Cloud(float u, float v, int cx, int cy, int octaves, uint32_t s) {
    float sum = 0.f, amp = 0.5f, total = 0.f;
    for (int o = 0; o < octaves; ++o) {
        sum += Noise(u * float(cx << o), v * float(cy << o), cx << o, cy << o, s + uint32_t(o) * 17u) * amp;
        total += amp;
        amp *= 0.5f;
    }
    return sum / total;
}
uint32_t Grey(float v, float tintR = 1.f, float tintG = 1.f, float tintB = 1.f) {   // v: 0.5 = no change
    const auto ch = [&](float k) { return uint32_t(std::clamp(v * k * 255.f + 0.5f, 0.f, 255.f)); };
    return 0xFF000000u | ch(tintR) << 16 | ch(tintG) << 8 | ch(tintB);
}

} // namespace

void Make(Mat m, std::vector<uint32_t>& out) {
    out.assign(size_t(kSize) * kSize, 0xFF808080u);
    for (int y = 0; y < kSize; ++y)
        for (int x = 0; x < kSize; ++x) {
            const float u = (float(x) + 0.5f) / kSize, v = (float(y) + 0.5f) / kSize;
            uint32_t& px = out[size_t(y) * kSize + x];
            switch (m) {
            case kWood: {   // the grain runs along u: long streaks, a few darker pores, a slow change of tone
                const float streak = Cloud(u, v, 2, 40, 3, 11), tone = Cloud(u, v, 2, 3, 2, 12);
                const float wave = 0.5f + 0.5f * std::sin((v * 14.f + Cloud(u, v, 3, 6, 2, 13) * 2.2f) * kTwoPi);
                const float pore = Noise(u * 64.f, v * 256.f, 64, 256, 14) > 0.93f ? -0.10f : 0.f;
                (void)pore;   // v80: clean, as a new toy: a calm wide grain, no pores
                px = Grey(0.47f + 0.045f * streak + 0.03f * tone + 0.025f * wave, 1.04f, 1.f, 0.93f);
                break;
            }
            case kBrick: {  // four rows of two bricks, every other row half a brick on; mortar lighter and a little lower
                const float rows = 4.f, row = std::floor(v * rows), bu = u * 2.f + (int(row) & 1 ? 0.5f : 0.f), fu = bu - std::floor(bu), fv = v * rows - row;
                const float edge = std::min({ fu, 1.f - fu }) * 0.5f * 4.f, edgeV = std::min(fv, 1.f - fv);
                const float joint = std::min(edge / 0.07f, edgeV / 0.11f);
                const int id = int(std::floor(bu)) % 2 + int(row) * 2;
                const float own = Rand(id, 7, 21) * 0.07f - 0.035f, grit = Cloud(u, v, 24, 24, 3, 22) * 0.03f - 0.015f;   // v80: clean bricks
                if (joint < 1.f) px = Grey(0.60f + 0.10f * joint + grit * 0.5f, 1.f, 0.99f, 0.95f);
                else px = Grey(0.47f + own + grit + 0.05f * std::min(1.f, (joint - 1.f) * 0.6f), 1.03f, 0.98f, 0.96f);
                break;
            }
            case kWool: {   // knitting: rows of little V stitches
                const float cols = 8.f, rws = 8.f, cu = u * cols, cv = v * rws, fu = cu - std::floor(cu), fv = cv - std::floor(cv);
                const float arm = std::fabs(fu - 0.5f) * 2.f;                        // 0 in the middle of a stitch, 1 at its side
                const float line = std::fabs(fv - (0.25f + 0.5f * arm));             // the two arms of the V go up to the sides
                const float yarn = std::clamp(1.f - line / 0.26f, 0.f, 1.f), fuzz = Cloud(u, v, 32, 32, 2, 31) * 0.10f - 0.05f;
                px = Grey(0.36f + 0.24f * yarn * yarn * (3.f - 2.f * yarn) + fuzz - 0.06f * (1.f - arm) * (fv < 0.2f ? 1.f : 0.f));
                break;
            }
            case kFur: {    // short thick fur: many small soft tufts, lighter tips
                const float tuft = Cloud(u, v, 14, 14, 3, 41), fine = Noise(u * 96.f, v * 48.f, 96, 48, 42);
                px = Grey(0.40f + 0.20f * tuft + 0.10f * fine, 1.f, 1.f, 1.02f);
                break;
            }
            case kMetal: {  // brushed along u, with a few fine scratches
                const float brush = Noise(u * 4.f, v * 128.f, 4, 128, 51) * 0.5f + Noise(u * 8.f, v * 256.f, 8, 256, 52) * 0.5f;
                const float scratch = Noise(u * 32.f + v * 6.f, v * 20.f, 32, 20, 53) > 0.965f ? 0.10f : 0.f;
                (void)scratch;   // v80: clean: a fine even brushing and nothing else
                px = Grey(0.47f + 0.035f * brush + 0.02f * Cloud(u, v, 5, 5, 3, 54), 1.02f, 1.f, 0.97f);   // v79: the dark patches were hard-edged blots; a soft, faint tarnish now
                break;
            }
            case kLacquer: {  // thick toy paint: nearly even, a slow change, and small chips where it has been knocked
                const float slow = Cloud(u, v, 3, 3, 3, 61), chip = Cloud(u, v, 28, 28, 2, 62), brush = Noise(u * 6.f, v * 96.f, 6, 96, 63);
                // v79: the chips were many and dark (a fifth down over a third of the surface: it read as camouflage in
                // the game). Few and shallow now, with a light edge; and a fine orange-peel in the coat itself.
                const float worn = chip > 0.80f ? -0.07f * std::min(1.f, (chip - 0.80f) / 0.03f) : 0.f;
                const float peel = Noise(u * 96.f, v * 96.f, 96, 96, 64) * 0.5f + Noise(u * 48.f, v * 48.f, 48, 48, 65) * 0.5f;
                (void)worn; (void)brush; (void)peel;   // v80: clean: one even coat with the faintest slow change
                px = Grey(0.50f + 0.015f * slow);
                break;
            }
            case kIce: {    // clear with milky veils, fine cracks and trapped bubbles
                const float veil = Cloud(u, v, 4, 4, 4, 71);
                const float crackA = std::fabs(Cloud(u, v, 6, 6, 3, 72) - 0.5f), crackB = std::fabs(Cloud(u, v, 5, 7, 3, 73) - 0.5f);
                const float crack = std::clamp(1.f - std::min(crackA, crackB) / 0.012f, 0.f, 1.f);
                const float bubble = Noise(u * 48.f, v * 48.f, 48, 48, 74) > 0.95f ? 0.12f : 0.f;
                px = Grey(0.42f + 0.16f * veil + 0.22f * crack + bubble, 0.96f, 1.f, 1.04f);
                break;
            }
            case kCloth: {  // v65: the red of his coat: a soft felt, fine threads one way, a nap that catches the light in patches
                const float thread = std::sin((v * 46.f + 0.35f * std::sin(u * 6.28318f * 3.f)) * 6.28318f) * 0.5f + 0.5f;
                const float cross = std::sin(u * 52.f * 6.28318f) * 0.5f + 0.5f;
                px = Grey(0.43f + 0.045f * thread + 0.025f * cross * thread + 0.10f * Cloud(u, v, 4, 4, 3, 95) + 0.035f * Noise(u * 128.f, v * 128.f, 128, 128, 96), 1.f, 0.99f, 0.98f);
                break;
            }
            case kGlove: {  // v64: a white knitted glove: fine ribs, soft, the stitches only just seen
                const float n = 6.f, cu = u * n, fu = cu - std::floor(cu), rib = std::sin(fu * 3.14159f);
                const float st = std::sin((v * 12.f + 0.5f * std::floor(cu)) * 6.28318f) * 0.5f + 0.5f;
                px = Grey(0.40f + 0.13f * rib + 0.035f * st * rib + 0.07f * Cloud(u, v, 5, 5, 3, 91) + 0.03f * Noise(u * 64.f, v * 64.f, 64, 64, 92), 1.f, 0.995f, 0.97f);
                break;
            }
            case kSack: {   // coarse cloth: threads over and under
                const float n = 20.f, cu = u * n, cv = v * n, fu = cu - std::floor(cu), fv = cv - std::floor(cv);
                const bool over = (int(std::floor(cu)) + int(std::floor(cv))) & 1;
                const float thread = over ? std::sin(fu * 3.14159f) : std::sin(fv * 3.14159f);
                px = Grey(0.36f + 0.18f * thread + 0.10f * Cloud(u, v, 6, 6, 3, 81) + 0.06f * Noise(cu * 4.f, cv * 4.f, 80, 80, 82), 1.02f, 1.f, 0.95f);
                break;
            }
            default: break;
            }
            if (m != kPlain) {
                // Use and weather on everything: darker patches where hands and soot have been, a few bright nicks.
                const float grime = Cloud(u, v, 3, 3, 4, 91), speck = Noise(u * 40.f, v * 40.f, 40, 40, 92), nick = Noise(u * 56.f + v * 9.f, v * 30.f, 56, 30, 93);
                // v80: the weapons are clean (the look of a new toy): none of it on paint, metal, wood and brick, and
                // only a little on cloth, fur and wool.
                const bool hard = m == kMetal || m == kLacquer || m == kWood || m == kBrick || m == kIce;
                float k = hard ? 1.f : 0.93f + 0.10f * grime;
                (void)speck; (void)nick;
                const auto ch = [&](int shift) { return uint32_t(std::clamp(float((px >> shift) & 255) * k, 0.f, 255.f)) << shift; };
                px = 0xFF000000u | ch(16) | ch(8) | ch(0);
            }
        }
}

} // namespace scit::shooter::paint
