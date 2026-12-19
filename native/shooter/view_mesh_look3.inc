// v81, "Festive": the weapons as Christmas things first and weapons second, the opposite of the plain second look
// ("Minimal", view_mesh_look2.inc): round, turned and wound shapes, rich ornament, a drawn dark rim (Model::ink).
// His hands, the mouth, the clip and the parts that move are where the second look has them, so every animation holds.
namespace look3 {
using namespace look2;

// The Cracker Pistol: a party cracker with a grip. A red sleeve with a gold foil band slides on a cream tube; each end
// is tied with a green ribbon and opens into a crimped paper frill. The shot leaves by the front frill.
Model Pistol() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kSlide;
    mo.ink = true;
    const float lean = -13.f;
    constexpr float by = 0.0330f;   // the cracker's middle line
    constexpr uint32_t kPaper = 0xFFF6EFE0, kPaperD = 0xFFE2D6BE, kFoil = 0xFFE8B43A, kFoilL = 0xFFF6D46A, kRib = 0xFF1F8A44, kRibD = 0xFF146030, kRed = 0xFFD2281E, kRedD = 0xFFA81C16;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), plain = k(paint::kPlain);
    // The tube inside, and the two ends: tied in, then opening into a frill.
    {
        static constexpr Maker::Turned kTube[] = { { -0.060f, 0.0135f, kPaper, 0.f }, { 0.128f, 0.0135f, kPaper, 0.f } };
        lac.Lathe(0.f, by, kTube, 2, 28, 0, false, false);
        static constexpr Maker::Turned kFront[] = {
            { 0.118f, 0.0150f, kPaper, 0.f }, { 0.128f, 0.0128f, kPaper, 0.f }, { 0.136f, 0.0082f, kPaper, 0.02f }, { 0.142f, 0.0074f, kPaper, 0.03f },
            { 0.150f, 0.0100f, kPaper, 0.06f }, { 0.160f, 0.0150f, kPaperD, 0.10f }, { 0.170f, 0.0192f, kRed, 0.13f }, { 0.176f, 0.0206f, kRed, 0.14f } };
        lac.Lathe(0.f, by, kFront, 8, 40, 10, false, false);
        static constexpr Maker::Turned kBack[] = {
            { -0.094f, 0.0140f, kRed, 0.14f }, { -0.091f, 0.0132f, kPaperD, 0.13f }, { -0.086f, 0.0112f, kPaper, 0.10f }, { -0.080f, 0.0088f, kPaper, 0.06f },   // smaller than the front one: it is the one nearest his eye
            { -0.074f, 0.0072f, kPaper, 0.03f }, { -0.068f, 0.0080f, kPaper, 0.02f }, { -0.060f, 0.0126f, kPaper, 0.f }, { -0.052f, 0.0150f, kPaper, 0.f } };
        lac.Lathe(0.f, by, kBack, 8, 40, 10, false, false);
        // Inside the front frill: dark, the mouth.
        static constexpr Maker::Turned kMouth[] = { { 0.150f, 0.0068f, 0xFF14161C, 0.f }, { 0.1505f, 0.0001f, 0xFF14161C, 0.f } };
        plain.Lathe(0.f, by, kMouth, 2, 16, 0, false, false);
        // The ribbons that tie it, each with a bow on top.
        for (float z : { 0.142f, -0.074f }) {
            lac.Ring(0.f, by, z, 0.0084f, 0.0026f, kRib, 24, 10);
            for (float side : { -1.f, 1.f }) {
                lac.Ball(side * 0.0115f, by + 0.0125f, z, 0.0100f, 0.0058f, 0.0040f, kRib, 14, 8);
                lac.Ball(side * 0.0070f, by + 0.0020f, z + 0.0020f, 0.0030f, 0.0100f, 0.0024f, kRibD, 10, 6);
            }
            lac.Ball(0.f, by + 0.0110f, z, 0.0048f, 0.0046f, 0.0048f, kRibD, 12, 8);
        }
    }
    // The frame under it and the grip: round, red, with a gold ring for a guard and a gold trigger.
    lac.RBox(0.f, 0.0100f, 0.030f, 0.0108f, 0.0092f, 0.0620f, 0.0080f, kRedD, 0.003f);
    lac.RBox(0.f, 0.0135f, -0.050f, 0.0095f, 0.0055f, 0.0110f, 0.0050f, kRedD, 0.003f);        // the tang over his hand
    { Maker g{ met.part, Mul(Move(0.f, -0.0085f, 0.046f), RotY(90.f)) }; g.Ring(0.f, 0.f, 0.f, 0.0205f, 0.0034f, kFoil, 28, 10, 170.f, 370.f); }
    { Maker t = k(paint::kMetal, kFixed, Mul(Move(0.f, -0.006f, 0.044f), RotX(-14.f))); t.RBox(0.f, -0.008f, 0.f, 0.0026f, 0.0105f, 0.0032f, 0.0022f, kFoilL, 0.003f); }
    {
        const M34 at = RotX(lean);
        Maker g = k(paint::kLacquer, kFixed, at), m = k(paint::kMetal, kFixed, at);
        g.RBox(0.f, -0.052f, 0.f, 0.0120f, 0.0560f, 0.0200f, 0.0105f, kRed, 0.003f);
        m.RBox(0.f, -0.110f, 0.f, 0.0130f, 0.0040f, 0.0212f, 0.0036f, kFoil, 0.003f);           // a gold foot
        for (float side : { -1.f, 1.f }) {
            g.Ball(side * 0.0118f, -0.058f, 0.f, 0.0024f, 0.0330f, 0.0125f, kPaper, 16, 10);       // a cream oval on each cheek
            Maker st{ m.part, Mul(at, Mul(Move(side * 0.0146f, -0.058f, 0.f), RotY(-side * 90.f))) };
            st.Star(0.f, 0.f, 0.f, 0.0100f, 0.0044f, 5, kFoilL, kFoil, kPi * 0.5f);
        }
    }
    met.Ball(0.f, 0.0245f, -0.0600f, 0.0036f, 0.0060f, 0.0040f, kFoil, 10, 8);                  // the hammer: a gold bead
    // The magazine in the grip: its plate is seen; in a reload all of it.
    { Maker mg = k(paint::kMetal, kClip, RotX(lean)); mg.RBox(0.f, -0.064f, 0.001f, 0.0080f, 0.0520f, 0.0150f, 0.0040f, kAg, 0.004f); mg.RBox(0.f, -0.1175f, 0.002f, 0.0122f, 0.0035f, 0.0205f, 0.0030f, kFoilL, 0.004f); }
    RightArm(fixed, lean);
    LeftArm(fixed, -0.072f, 0.004f, 2);
    // The sleeve: red, a wide gold foil band with a row of green lozenges, a thin gold line near each end. It slides.
    {
        Maker sl = k(paint::kLacquer, kSlide), sm = k(paint::kMetal, kSlide);
        static constexpr Maker::Turned kSleeve[] = {
            { -0.050f, 0.0150f, kRedD, 0.f }, { -0.046f, 0.0176f, kRed, 0.f }, { -0.036f, 0.0182f, kRed, 0.f }, { 0.000f, 0.0186f, kRed, 0.f }, { 0.050f, 0.0186f, kRed, 0.f },
            { 0.100f, 0.0182f, kRed, 0.f }, { 0.112f, 0.0176f, kRedD, 0.f }, { 0.116f, 0.0150f, kRedD, 0.f } };
        sl.Lathe(0.f, by, kSleeve, 8, 40);
        static constexpr Maker::Turned kBand[] = { { 0.012f, 0.0186f, kFoil, 0.f }, { 0.014f, 0.0194f, kFoilL, 0.f }, { 0.052f, 0.0194f, kFoil, 0.f }, { 0.054f, 0.0186f, kFoil, 0.f } };
        sm.Lathe(0.f, by, kBand, 4, 40, 0, false, false);
        for (float z : { -0.030f, 0.096f }) sm.Ring(0.f, by, z, 0.0182f, 0.0011f, kFoilL, 40, 6);
        for (int n = 0; n < 8; ++n) {   // lozenges round the foil band
            const float a = 2.f * kPi * (float(n) + 0.5f) / 8.f;
            Maker lz{ sl.part, Mul(Move(std::cos(a) * 0.0194f, by + std::sin(a) * 0.0194f, 0.033f), RotZ(a / kPi * 180.f)) };
            lz.Ball(0.f, 0.f, 0.f, 0.0012f, 0.0032f, 0.0090f, n % 2 ? kRib : kRedD, 8, 6);
        }
        sm.Ball(0.f, by + 0.0196f, 0.104f, 0.0016f, 0.0034f, 0.0030f, kFoilL, 8, 6);            // sights: a bead, two beads
        for (float side : { -1.f, 1.f }) sm.Ball(side * 0.0050f, by + 0.0190f, -0.040f, 0.0018f, 0.0032f, 0.0026f, kFoilL, 8, 6);
        Maker sn = k(paint::kFur, kSlide);
        sn.Ball(0.f, by + 0.0180f, 0.074f, 0.0090f, 0.0030f, 0.0200f, kSn, 14, 6);
    }
    Flash(mo.parts[2], 6, 0.9f);
    mo.muzzle[0] = 0.f; mo.muzzle[1] = by; mo.muzzle[2] = 0.182f;
    mo.hold[0] = -0.012f; mo.hold[1] = 0.004f; mo.hold[2] = 0.010f;
    mo.turn = 4.f; mo.flash = 0.9f; mo.lift = 7.f; mo.back = 0.030f;
    mo.port[0] = 0.014f; mo.port[1] = 0.042f; mo.port[2] = 0.060f;
    mo.clip[0] = 0.f; mo.clip[1] = -0.120f; mo.clip[2] = -0.020f;
    mo.slideBack = 0.040f;
    Finish(mo);
    return mo;
}

} // namespace look3
