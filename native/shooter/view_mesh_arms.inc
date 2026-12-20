// v65 Blizzard: Santa's arms, built anew every frame (included by view_mesh.cpp).
//
// Until v64 an arm was one stiff piece that belonged to the weapon: his sleeve, stretched until it left the picture.
// A hand far out on a fore-end then had a long thin stick behind it, and whatever the weapon did the "arm" did too.
// Now only the glove belongs to the weapon. Behind it the arm has an upper part and a forearm of fixed lengths, a
// shoulder that stays where his body is, and an elbow that is worked out from those: the hand reaches the weapon and
// the rest follows as an arm can. The sleeve is red cloth with folds at the elbow and a full fur cuff at the wrist.
namespace arm2 {

struct V3 { float x, y, z; };
inline V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
inline V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
inline V3 operator*(V3 a, float k) { return { a.x * k, a.y * k, a.z * k }; }
inline float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 Cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
inline float Len(V3 a) { return std::sqrt(Dot(a, a)); }
inline V3 Unit(V3 a) { const float l = Len(a); return l > 1e-7f ? a * (1.f / l) : V3{ 0.f, 0.f, 1.f }; }

// In the picture's own space (x right, y up, z ahead; the eye at the origin). His shoulders are below and behind what
// is seen; the left one is nearer the middle, because that arm reaches across under the weapon.
constexpr V3 kShoulder[2] = { { 0.300f, -0.430f, -0.060f }, { -0.170f, -0.470f, 0.020f } };
constexpr float kUpper = 0.330f, kFore = 0.345f;   // the lengths of the two parts
// Where the elbow would rather be, seen from the wrist, besides straight behind the hand: down and back.
constexpr V3 kPole[2] = { { 0.20f, -0.62f, -0.76f }, { -0.22f, -0.78f, -0.58f } };
constexpr float kPoleShare[2] = { 0.25f, 0.55f };

struct Solved { V3 wrist, elbow, shoulder; };
// `wrist`: where the sleeve begins. `back`: the way the hand itself points back along its arm.
inline Solved Solve(int side, V3 wrist, V3 back) {
    Solved s;
    s.wrist = wrist;
    V3 sh = kShoulder[side];
    const float most = (kUpper + kFore) * 0.985f;
    V3 n = sh - wrist;
    float d = Len(n);
    n = Unit(n);
    if (d > most) { d = most; sh = wrist + n * d; }          // a hand held far out takes the shoulder with it
    if (d < 0.08f) { d = 0.08f; sh = wrist + n * d; }
    s.shoulder = sh;
    const float a = (kFore * kFore - kUpper * kUpper + d * d) / (2.f * d), r = std::sqrt(std::max(0.f, kFore * kFore - a * a));
    const V3 mid = wrist + n * a;
    const V3 want = wrist + Unit(Unit(back) * (1.f - kPoleShare[side]) + Unit(kPole[side]) * kPoleShare[side]) * kFore;
    V3 off = want - mid;
    off = off - n * Dot(off, n);
    if (Len(off) < 1e-5f) off = V3{ 0.f, -1.f, 0.f } - n * Dot(V3{ 0.f, -1.f, 0.f }, n);
    s.elbow = mid + Unit(off) * r;
    return s;
}

inline uint32_t Tint(uint32_t c, float k) {
    const auto ch = [&](int shift) { return uint32_t(std::clamp(float((c >> shift) & 255) * k, 0.f, 255.f)) << shift; };
    return 0xFF000000u | ch(16) | ch(8) | ch(0);
}
inline float Hash(int a, int b) {
    uint32_t h = uint32_t(a) * 374761393u + uint32_t(b) * 668265263u + 0x9E3779B9u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return float((h ^ (h >> 16)) & 0xFFFF) / 65535.f;
}

// A skin over rings of corners: the corners' normals from the skin itself, so folds and tufts catch the light.
struct Skin {
    int rings = 0, around = 0;
    std::vector<V3> p;
    std::vector<float> shade, v;
    void Put(Part& to, uint32_t colour, float uTimes) const {
        const uint16_t base = uint16_t(to.v.size());
        for (int i = 0; i < rings; ++i)
            for (int j = 0; j <= around; ++j) {
                const int jj = j % around, i0 = std::max(0, i - 1), i1 = std::min(rings - 1, i + 1);
                const V3 along = p[size_t(i1 * around + jj)] - p[size_t(i0 * around + jj)];
                const V3 round = p[size_t(i * around + (jj + 1) % around)] - p[size_t(i * around + (jj + around - 1) % around)];
                const V3 n = Unit(Cross(round, along));
                const V3 q = p[size_t(i * around + jj)];
                Vtx o{};
                o.p[0] = q.x; o.p[1] = q.y; o.p[2] = q.z;
                o.n[0] = n.x; o.n[1] = n.y; o.n[2] = n.z;
                o.c = Tint(colour, shade[size_t(i * around + jj)]);
                o.u = float(j) / float(around) * uTimes;
                o.v = v[size_t(i)];
                to.v.push_back(o);
            }
        for (int i = 0; i + 1 < rings; ++i)
            for (int j = 0; j < around; ++j) {
                const uint16_t a = uint16_t(base + i * (around + 1) + j), b = uint16_t(a + 1), c = uint16_t(a + around + 1), d = uint16_t(c + 1);
                to.ix.push_back(a); to.ix.push_back(c); to.ix.push_back(b);
                to.ix.push_back(b); to.ix.push_back(c); to.ix.push_back(d);
            }
    }
};

// The sleeve from the wrist over the elbow to the shoulder, and the fur cuff around its end at the wrist.
// `r`: how thick the glove is where the sleeve begins.
inline void Make(int side, V3 wrist, V3 back, float r, Part& sleeve, Part& cuff, float compression) {
    const Solved s = Solve(side, wrist, back);
    const V3 fore = Unit(s.elbow - s.wrist), upper = Unit(s.shoulder - s.elbow);
    const V3 inner = Len(upper - fore) > 1e-4f ? Unit(upper - fore) : V3{ 0.f, -1.f, 0.f };             // the side of the elbow the arm folds toward
    const float bend = std::acos(std::clamp(Dot(fore, upper), -1.f, 1.f));   // 0 straight
    // The line through the middle: straight along the forearm, round the elbow, straight up the upper arm.
    constexpr int kA = 9, kB = 9, kC = 5, kRings = kA + kB + kC, kAround = 18;
    constexpr float kRound = 0.30f;                  // this much of each part belongs to the elbow's curve
    V3 mid[kRings];
    float along[kRings];
    const V3 ea = s.elbow - fore * (kFore * kRound), eb = s.elbow + upper * (kUpper * kRound);
    for (int i = 0; i < kA; ++i) mid[i] = s.wrist + (ea - s.wrist) * (float(i) / float(kA));
    for (int i = 0; i < kB; ++i) {
        const float t = float(i) / float(kB), u = 1.f - t;
        mid[kA + i] = ea * (u * u) + s.elbow * (2.f * u * t) + eb * (t * t);
    }
    for (int i = 0; i < kC; ++i) mid[kA + kB + i] = eb + (s.shoulder - eb) * (float(i) / float(kC - 1));
    along[0] = 0.f;
    for (int i = 1; i < kRings; ++i) along[i] = along[i - 1] + Len(mid[i] - mid[i - 1]);
    const float atElbow = along[kA + kB / 2], whole = along[kRings - 1];
    const float r0 = std::max(r * 1.22f, 0.036f);    // the sleeve at the wrist, a little wider than the glove it ends on
    Skin sk;
    sk.rings = kRings; sk.around = kAround;
    sk.p.resize(size_t(kRings * kAround)); sk.shade.resize(sk.p.size()); sk.v.resize(size_t(kRings));
    V3 side1 = Cross(fore, V3{ 0.f, 1.f, 0.f });
    if (Len(side1) < 0.05f) side1 = Cross(fore, V3{ 1.f, 0.f, 0.f });
    side1 = Unit(side1);
    for (int i = 0; i < kRings; ++i) {
        const V3 t = Unit(mid[std::min(kRings - 1, i + 1)] - mid[std::max(0, i - 1)]);
        side1 = Unit(side1 - t * Dot(side1, t));     // carried along the line, so the skin does not twist
        const V3 side2 = Cross(t, side1);
        const float sAt = along[i], k = sAt / whole;
        // Wider toward the elbow and the shoulder, as his coat is.
        const float wide = r0 * (1.f + 0.55f * std::min(1.f, sAt / std::max(0.05f, atElbow)) + 0.30f * std::max(0.f, (sAt - atElbow) / std::max(0.05f, whole - atElbow)));
        const float near = std::exp(-(sAt - atElbow) * (sAt - atElbow) / (0.085f * 0.085f));   // 1 at the elbow
        sk.v[size_t(i)] = sAt * 16.f;
        for (int j = 0; j < kAround; ++j) {
            const float th = float(j) / float(kAround) * 2.f * kPi;
            const V3 out = side1 * std::cos(th) + side2 * std::sin(th);
            const float in = Dot(out, inner);       // 1 on the inside of the bend
            // Folds: cloth gathers on the inside of the elbow in creases across the arm, and is pulled smooth over its
            // point; the more the arm is bent, the deeper. Along the forearm it lies in long soft waves and hangs a
            // little under its own weight.
            const float crease = 0.5f + 0.5f * std::cos((sAt - atElbow) / 0.030f * 2.f * kPi);
            const float fold = near * std::min(1.f, bend / 1.1f) * std::max(0.f, in) * (0.10f + 0.16f * crease);
            const float point = near * std::max(0.f, -in) * 0.06f;
            const float wave = 0.022f * std::sin(sAt * 38.f + th * 2.f + float(side) * 1.7f) + 0.014f * std::sin(sAt * 71.f - th * 3.f);
            const float hang = 0.10f * std::max(0.f, -out.y) * std::sin(std::min(1.f, k * 2.2f) * kPi * 0.5f);
            const float rr = wide * (1.f - fold + point + wave + hang);
            sk.p[size_t(i * kAround + j)] = mid[i] + out * rr;
            sk.shade[size_t(i * kAround + j)] = std::clamp(1.f - 2.2f * fold + 0.6f * wave + 0.25f * point, 0.45f, 1.08f) * (i == 0 ? 0.6f : i == 1 ? 0.82f : 1.f);
        }
    }
    sk.Put(sleeve, 0xFFB22A1Du, 4.f);

    // The cuff: a thick roll of white fur around the sleeve's end, a little uneven all over, as fur is.
    constexpr int kProfile = 9, kCuffAround = 36;
    Skin cf;
    cf.rings = kProfile; cf.around = kCuffAround;
    cf.p.resize(size_t(kProfile * kCuffAround)); cf.shade.resize(cf.p.size()); cf.v.resize(size_t(kProfile));
    V3 c1 = Cross(fore, V3{ 0.f, 1.f, 0.f });
    if (Len(c1) < 0.05f) c1 = Cross(fore, V3{ 1.f, 0.f, 0.f });
    c1 = Unit(c1);
    const V3 c2 = Cross(fore, c1);
    const float half = r0 * (0.95f-.12f*compression), thick = r0 * (.52f+.065f*compression);   // along the arm, and out from the sleeve
    for (int i = 0; i < kProfile; ++i) {
        const float a = float(i) / float(kProfile - 1) * kPi;         // from the hand's side over the top to the arm's side
        const float z = -std::cos(a) * half + half * 0.55f, up = std::pow(std::max(0.f, std::sin(a)), 0.55f);
        cf.v[size_t(i)] = float(i) / float(kProfile - 1) * 1.1f;
        for (int j = 0; j < kCuffAround; ++j) {
            const float th = float(j) / float(kCuffAround) * 2.f * kPi;
            const V3 out = c1 * std::cos(th) + c2 * std::sin(th);
            const float tuft = (.065f*std::cos(9*th+.33f*std::sin(a*2)) +
                                .028f*std::cos(5*th+side) + (Hash(i*7+side,j)-.5f)*.086f)*up;
            const float rr = r0 * 0.86f + thick * (up + tuft);
            cf.p[size_t(i * kCuffAround + j)] = s.wrist + fore * (z + (Hash(j, i + 40) - 0.5f) * half * 0.14f * up) + out * rr;
            cf.shade[size_t(i * kCuffAround + j)] = std::clamp(0.70f + 0.30f * up + 1.1f * tuft, 0.55f, 1.06f);
        }
    }
    cf.Put(cuff, 0xFFF2F1EEu, 4.f);
}

} // namespace arm2
