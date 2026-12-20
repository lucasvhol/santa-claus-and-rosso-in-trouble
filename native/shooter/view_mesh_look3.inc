// v81, "Festive": the weapons as Christmas things first and weapons second, the opposite of the plain second look
// ("Minimal", view_mesh_look2.inc): round, turned and wound shapes, rich ornament, a drawn dark rim (Model::ink).
// His hands, the mouth, the clip and the parts that move are where the second look has them, so every animation holds.
namespace look3 {
using namespace look2;

// A round rod along a bent line in the weapon's upright plane (x = 0): the line is given by a few points (y, z, how
// thick), rounded off between them, and the rod's corners go round it as they go along it, so bands of two colours wind
// round it as on a candy cane (`red` of every `of` corners are the first colour; the same colour twice: plain).
struct Bend { float y, z, r; };
void Wound(Maker& m, const Bend* in, int count, uint32_t a, uint32_t b, int red = 3, int of = 6, float once = 0.085f, int seg = 24, bool capA = true, bool capB = true) {
    std::vector<Bend> p;
    constexpr int kSub = 6;
    for (int i = 0; i + 1 < count; ++i) {
        const Bend& p0 = in[std::max(0, i - 1)], & p1 = in[i], & p2 = in[i + 1], & p3 = in[std::min(count - 1, i + 2)];
        for (int n = 0; n < kSub; ++n) {
            const float t = float(n) / float(kSub), t2 = t * t, t3 = t2 * t;
            const auto cr = [&](float q0, float q1, float q2, float q3) { return 0.5f * (2.f * q1 + (q2 - q0) * t + (2.f * q0 - 5.f * q1 + 4.f * q2 - q3) * t2 + (3.f * q1 - q0 - 3.f * q2 + q3) * t3); };
            p.push_back({ cr(p0.y, p1.y, p2.y, p3.y), cr(p0.z, p1.z, p2.z, p3.z), p1.r + (p2.r - p1.r) * t });
        }
    }
    p.push_back(in[count - 1]);
    const int n = int(p.size());
    std::vector<float> run(size_t(n), 0.f), ty(size_t(n), 0.f), tz(size_t(n), 0.f);
    for (int i = 1; i < n; ++i) run[size_t(i)] = run[size_t(i - 1)] + std::sqrt((p[i].y - p[i - 1].y) * (p[i].y - p[i - 1].y) + (p[i].z - p[i - 1].z) * (p[i].z - p[i - 1].z));
    for (int i = 0; i < n; ++i) {
        const Bend& u = p[size_t(std::max(0, i - 1))], & v = p[size_t(std::min(n - 1, i + 1))];
        const float dy = v.y - u.y, dz = v.z - u.z, l = std::max(1e-6f, std::sqrt(dy * dy + dz * dz));
        ty[size_t(i)] = dy / l; tz[size_t(i)] = dz / l;
    }
    const float wind = a == b ? 0.f : 2.f * kPi / once;
    const auto corner = [&](int i, int s, float out[3], float nrm[3]) {
        const float th = 2.f * kPi * float(s) / float(seg) + wind * run[size_t(i)], c = std::cos(th), sn = std::sin(th);
        nrm[0] = c; nrm[1] = sn * tz[size_t(i)]; nrm[2] = -sn * ty[size_t(i)];
        out[0] = p[size_t(i)].r * nrm[0]; out[1] = p[size_t(i)].y + p[size_t(i)].r * nrm[1]; out[2] = p[size_t(i)].z + p[size_t(i)].r * nrm[2];
    };
    for (int i = 0; i + 1 < n; ++i)
        for (int s = 0; s < seg; ++s) {
            const uint32_t col = s % of < red ? a : b;
            float q[4][3], nn[4][3];
            corner(i, s, q[0], nn[0]); corner(i, s + 1, q[1], nn[1]); corner(i + 1, s + 1, q[2], nn[2]); corner(i + 1, s, q[3], nn[3]);
            const uint16_t a0 = m.Add(q[0], nn[0], col), a1 = m.Add(q[1], nn[1], col), a2 = m.Add(q[2], nn[2], col), a3 = m.Add(q[3], nn[3], col);
            m.Quad(a0, a1, a2, a3);
        }
    if (capA) m.Ball(0.f, p[0].y, p[0].z, p[0].r, p[0].r, p[0].r, b, 14, 8);
    if (capB) m.Ball(0.f, p[size_t(n - 1)].y, p[size_t(n - 1)].z, p[size_t(n - 1)].r, p[size_t(n - 1)].r, p[size_t(n - 1)].r, b, 14, 8);
}
// A sprig of holly on a weapon's left side (the side he sees): two leaves and two berries, big enough to read.
void Holly(Maker& lac, float x, float y, float z, float size = 1.f) {
    for (float dz : { -0.016f, 0.016f }) lac.Ball(x, y, z + dz * size, 0.0016f * size, 0.0068f * size, 0.0135f * size, 0xFF1F8A44, 12, 8);
    for (float dz : { -0.0035f, 0.0035f }) lac.Ball(x - 0.0012f * size, y + (dz > 0.f ? 0.0024f : -0.0018f) * size, z + dz * size, 0.0038f * size, 0.0038f * size, 0.0038f * size, 0xFFD2281E, 10, 8);
}
// A ribbon tied in a bow, lying across the top of something at (y, z).
void Bow(Maker& lac, float y, float z, uint32_t c, uint32_t dark, float size = 1.f) {
    for (float side : { -1.f, 1.f }) {
        lac.Ball(side * 0.0165f * size, y + 0.0040f * size, z, 0.0140f * size, 0.0075f * size, 0.0058f * size, c, 14, 8);
        lac.Ball(side * 0.0100f * size, y - 0.0030f * size, z - 0.0100f * size, 0.0040f * size, 0.0030f * size, 0.0130f * size, dark, 10, 6);
    }
    lac.Ball(0.f, y + 0.0030f * size, z, 0.0060f * size, 0.0058f * size, 0.0060f * size, dark, 12, 8);
}

// Silent Night. The threaded barrel stays fixed under the cycling slide.
Model Pistol() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed=mo.parts[0];
    mo.parts[1].id=kSlide;
    mo.ink=true;
    constexpr float lean=-13.f, by=.033f;
    constexpr uint32_t kFoil=0xffbc823a,kFoilL=0xffffd784,kRedD=0xff173c33,kRed=0xff633123,kPaper=0xff995330;
    constexpr uint32_t pine=0xff20634d, dark=0xff102829, ivory=0xffffedd0;
    const Kit k{mo};
    Maker met=k(paint::kMetal), lac=k(paint::kLacquer);
    Maker sl=k(paint::kLacquer,kSlide), sm=k(paint::kMetal,kSlide);
    constexpr uint32_t berry=0xffb52330, garnet=0xff761321;
    sl.RBox(0,by,.028f,.013f,.015f,.087f,.004f,berry);
    sl.RBox(0,.047f,.028f,.009f,.0015f,.083f,.001f,garnet);
    for(float side:{-1.f,1.f}){
        sl.RBox(side*.0129f,by,.031f,.0006f,.0085f,.047f,.0005f,garnet);
        for(float y:{.024f,.042f}) sm.RBox(side*.0132f,y,.037f,.0005f,.00055f,.059f,.0004f,kFoilL);
        for(int j=0;j<3;++j){
            Maker inlay{sm.part,Mul(Move(side*.0137f,by,.009f+.019f*j),RotY(90))};
            inlay.Star(0,0,0,j==1?.006f:.0036f,.0018f,4,ivory,kFoil);
        }
    }
    sm.RBox(0,.020f,.028f,.0132f,.001f,.086f,.0007f,kFoil);
    sm.RBox(0,by,-.059f,.010f,.012f,.001f,.001f,kFoil);
    sl.RBox(0,by,-.060f,.0087f,.0107f,.0007f,.0006f,pine);
    sm.Star(0,by,-.061f,.006f,.0024f,6,kFoilL,kFoil);
    sm.RBox(.007f,.044f,.054f,.0063f,.0043f,.017f,.002f,dark);
    sm.RBox(.007f,.044f,.054f,.005f,.0045f,.014f,.002f,kFoil);
    sm.RBox(.013f,.036f,.032f,.001f,.002f,.009f,.001f,dark);
    for(float side:{-1.f,1.f}) {
        for(int i=0;i<7;++i) {
            Maker groove{sm.part,Mul(Move(side*.01345f,by,-.049f+.004f*i),RotX(-16))};
            groove.RBox(0,0,0,.00075f,.009f,.001f,.0005f,dark);
        }
        met.RBox(side*.012f,.014f,-.008f,.002f,.003f,.014f,.001f,kFoil);
        sm.RBox(.006f*side,.050f,-.048f,.003f,.003f,.004f,.001f,dark);
        sm.Ball(.006f*side,.051f,-.052f,.0015f,.0015f,.001f,ivory);
        for(int j=0;j<3;++j) {
            Maker line{sm.part,Mul(Move(side*.0132f,by,.086f),RotX(j*60.f))};
            line.RBox(0,0,0,.0004f,.007f,.0006f,.0003f,kFoilL);
        }
    }
    sm.RBox(0,.050f,.104f,.0018f,.003f,.004f,.001f,kFoilL);
    met.Bar(0,by,.074f,.136f,.008f,.008f,dark,24);
    met.Bar(0,by,.119f,.132f,.010f,.012f,kFoil,24);
    lac.Bar(0,by,.131f,.253f,.014f,.014f,kRedD,32);
    for(float z:{.133f,.141f,.237f,.249f})
        met.Ring(0,by,z,.014f,.0011f,kFoilL,32);
    for(int i=0;i<5;++i){
        float z=.151f+i*.017f;
        lac.Bar(0,by,z,z+.003f,.0142f,.0142f,i%2?ivory:berry,32);
    }
    met.Ring(0,by,.253f,.009f,.004f,dark,32);
    met.Bar(0,by,.253f,.2535f,.006f,.006f,0xff090c0b);
    lac.RBox(0.f, 0.0100f, 0.030f, 0.0108f, 0.0092f, 0.0620f, 0.0080f, kRedD, 0.003f);
    lac.RBox(0.f, 0.0125f, -0.039f, 0.0095f, 0.0075f, 0.0220f, 0.0040f, kRedD, 0.003f);        // the tang over his hand
    lac.RBox(0,.006f,-.006f,.010f,.009f,.024f,.006f,kRedD);
    // Closed bow joins the front strap to the dust cover. The trigger pivots under the frame.
    lac.RBox(0,-.011f,.063f,.005f,.015f,.003f,.002f,kRedD);
    lac.RBox(0,-.024f,.036f,.005f,.003f,.029f,.0025f,kRedD);
    met.RBox(0,-.026f,.037f,.0048f,.001f,.026f,.0008f,kFoil);
    Maker trigger{met.part,Mul(Move(0,-.005f,.048f),RotY(90))};
    trigger.Ring(0,0,0,.011f,.0021f,kFoilL,18,8,-69.f,48.f);
    met.RBox(0,0,.037f,.004f,.005f,.004f,.002f,kFoil);
    {
        const M34 at = RotX(lean);
        Maker g = k(paint::kWood, kFixed, at), m = k(paint::kMetal, kFixed, at);
        g.RBox(0.f, -0.052f, 0.f, 0.0120f, 0.0560f, 0.0200f, 0.0105f, kRed, 0.003f);
        m.RBox(0.f, -0.110f, 0.f, 0.0130f, 0.0040f, 0.0212f, 0.0036f, kFoil, 0.003f);           // a gold foot
        for (float side : { -1.f, 1.f }) {
            g.Ball(side * 0.0118f, -0.058f, 0.f, 0.0024f, 0.0330f, 0.0125f, kPaper, 16, 10);       // a cream oval on each cheek
            Maker st{ m.part, Mul(at, Mul(Move(side * 0.0146f, -0.058f, 0.f), RotY(-side * 90.f))) };
            st.Star(0.f, 0.f, 0.f, 0.0100f, 0.0044f, 5, kFoilL, kFoil, kPi * 0.5f);
        }
    }
    // The magazine in the grip: its plate is seen; in a reload all of it.
    { Maker mg = k(paint::kMetal, kClip, RotX(lean)); mg.RBox(0.f, -0.064f, 0.001f, 0.0080f, 0.0520f, 0.0150f, 0.0040f, kAg, 0.004f); mg.RBox(0.f, -0.1175f, 0.002f, 0.0122f, 0.0035f, 0.0205f, 0.0030f, kFoilL, 0.004f); }
    RightArm(fixed, lean);
    LeftArm(fixed, -0.072f, 0.004f, 2);
    Flash(mo.parts[2], 5, .32f);
    mo.muzzle[2]=.258f; mo.muzzle[1]=by; mo.muzzle[0]=0;
    mo.hold[0] = -0.012f; mo.hold[1] = 0.004f; mo.hold[2] = 0.010f;
    mo.turn = 4.f; mo.flash = .35f; mo.lift = 4.f; mo.back = .018f;
    mo.port[0] = 0.014f; mo.port[1] = 0.042f; mo.port[2] = 0.060f;
    mo.clip[0] = 0.f; mo.clip[1] = -0.120f; mo.clip[2] = -0.020f;
    mo.slideBack = 0.040f;
    Finish(mo);
    return mo;
}

Model Knife() { Model mo = MakeSack(true); mo.ink = true; return mo; }

// The Tinsel SMG: a garland reel. A turned green body, a handguard of crimped gold tinsel, a short red bell of a mouth,
// a round drum for a magazine wound with tinsel, a turned stock with candy bands and a big red bow where it joins.
Model Smg() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kSlide;
    mo.ink = true;
    const float lean = -14.f;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), plain = k(paint::kPlain);
    static constexpr Maker::Turned kBody[] = { { -0.104f, 0.0110f, kGD, 0.f }, { -0.098f, 0.0150f, kG, 0.f }, { -0.060f, 0.0165f, kG, 0.f }, { 0.040f, 0.0172f, kG, 0.f },
                                               { 0.140f, 0.0165f, kG, 0.f }, { 0.160f, 0.0150f, kGD, 0.f }, { 0.166f, 0.0120f, kGD, 0.f } };
    lac.Lathe(0.f, 0.0340f, kBody, 7, 36);
    lac.RBox(0.f, 0.0140f, 0.040f, 0.0118f, 0.0130f, 0.0900f, 0.0090f, kGD, 0.003f);
    met.RBox(0.f, 0.0020f, 0.030f, 0.0112f, 0.0080f, 0.0520f, 0.0060f, kStD, 0.003f);
    met.RBox(0.f, 0.0020f, 0.104f, 0.0108f, 0.0110f, 0.0170f, 0.0050f, kStD, 0.003f);
    for (float z : { -0.070f, 0.120f }) met.Ring(0.f, 0.0340f, z, 0.0170f, 0.0018f, kAu, 36, 8);
    met.Bar(0.f, 0.0290f, 0.165f, 0.330f, 0.0060f, 0.0060f, kSt, 14);
    {   // the tinsel: ridges of gold, each crimped
        Maker::Turned t[13];
        for (int i = 0; i < 13; ++i) t[i] = { 0.172f + 0.0108f * float(i), i % 2 ? 0.0190f : 0.0152f, i % 2 ? kAu : kAuD, 0.10f };
        met.Lathe(0.f, 0.0270f, t, 13, 48, 16, true, true);
    }
    for (float z : { 0.165f, 0.301f }) lac.Bar(0.f, 0.0270f, z, z + 0.008f, 0.0196f, 0.0196f, kR, 32);
    static constexpr Maker::Turned kBell[] = { { 0.309f, 0.0100f, kR, 0.f }, { 0.330f, 0.0104f, kR, 0.f }, { 0.352f, 0.0135f, kR, 0.f }, { 0.368f, 0.0185f, kR, 0.f }, { 0.376f, 0.0202f, kAu, 0.f }, { 0.380f, 0.0198f, kAu, 0.f } };
    lac.Lathe(0.f, 0.0290f, kBell, 6, 36, 0, true, false);
    static constexpr Maker::Turned kMouth[] = { { 0.372f, 0.0170f, kBk, 0.f }, { 0.3725f, 0.0001f, kBk, 0.f } };
    plain.Lathe(0.f, 0.0290f, kMouth, 2, 20, 0, false, false);
    met.RBox(0.f, 0.0470f, 0.352f, 0.0016f, 0.0050f, 0.0016f, 0.0008f, kAu, 0.003f);           // sights: a ring on a post, a bead
    met.Ring(0.f, 0.0590f, 0.352f, 0.0078f, 0.0018f, kAu, 20, 8);
    met.Ball(0.f, 0.0540f, -0.060f, 0.0040f, 0.0050f, 0.0040f, kAu, 10, 8);
    {
        const M34 back = Mul(Move(0.f, 0.0300f, -0.110f), RotX(-4.f));
        Maker st{ lac.part, back };
        static constexpr Maker::Turned kStock[] = { { -0.226f, 0.0140f, kR, 0.f }, { -0.218f, 0.0186f, kR, 0.f }, { -0.204f, 0.0192f, kGD, 0.f }, { -0.100f, 0.0150f, kGD, 0.f }, { -0.010f, 0.0112f, kGD, 0.f }, { 0.014f, 0.0100f, kGD, 0.f } };
        st.Lathe(0.f, -0.004f, kStock, 6, 32);
        for (int j=0; j<5; ++j)
            st.Ring(0,-.004f,-.19f+.016f*float(j),.0188f-.0006f*float(j),.0022f,
                    j%2 ? 0xffffeccc : 0xffefba55,24);
        for (int i = 0; i < 3; ++i) st.Bar(0.f, -0.004f, -0.158f + 0.014f * float(i), -0.146f + 0.014f * float(i), 0.0180f - 0.0006f * float(i), 0.0175f - 0.0006f * float(i), i == 1 ? 0xFFF4F0E8 : kR, 32, false, false);
    }
    Maker ribbon = k(paint::kLacquer, kDetail);
    Bow(ribbon, 0.0520f, -0.098f, kR, kRD, 1.15f);
    Holly(lac, -0.0176f, 0.0340f, 0.030f);
    Guard(mo, 0.045f, kAu);
    GripOf(k, lean, 0.0114f, 0.108f, 0.0195f, paint::kLacquer, kR, kAu);
    {   // the drum: a reel on its side under the well, tinsel round its rim and rings on its faces
        const M34 at = Mul(Move(0.f, -0.0440f, 0.110f), RotY(90.f));
        Maker dm = k(paint::kLacquer, kClip, at), dt = k(paint::kMetal, kClip, at);
        static constexpr Maker::Turned kDrum[] = { { -0.0150f, 0.0290f, kRD, 0.f }, { -0.0128f, 0.0385f, kR, 0.f }, { 0.0128f, 0.0385f, kR, 0.f }, { 0.0150f, 0.0290f, kRD, 0.f } };
        dm.Lathe(0.f, 0.f, kDrum, 4, 44);
        static constexpr Maker::Turned kRim[] = { { -0.0080f, 0.0392f, kAu, 0.05f }, { 0.f, 0.0408f, kAuD, 0.07f }, { 0.0080f, 0.0392f, kAu, 0.05f } };
        dt.Lathe(0.f, 0.f, kRim, 3, 60, 20, false, false);
        for (float face : { -1.f, 1.f }) {
            for (float r : { 0.0120f, 0.0220f }) dt.Ring(0.f, 0.f, face * 0.0152f, r, 0.0016f, kAu, 32, 6);
            dt.Ball(0.f, 0.f, face * 0.0150f, 0.0060f, 0.0060f, 0.0040f, kAu, 12, 8);
        }
        Maker neck = k(paint::kMetal, kClip);
        neck.RBox(0.f, -0.0080f, 0.106f, 0.0085f, 0.0080f, 0.0125f, 0.0040f, kStD, 0.003f);
    }
    RightArm(fixed, lean);
    LeftArm(fixed, 0.010f, 0.236f);
    Maker b = k(paint::kMetal, kSlide);                                                        // the cocking knob, on his side
    b.RBox(-0.0120f, 0.0480f, 0.288f, 0.0050f, 0.0022f, 0.0030f, 0.0012f, kAg, 0.03f);
    b.Ball(-0.0190f, 0.0480f, 0.288f, 0.0065f, 0.0065f, 0.0065f, kR, 12, 8);
    Snow(k, kFixed, 0.0512f, 0.040f, 0.0055f, 0.0850f);
    Flash(mo.parts[2], 5, 0.85f);
    mo.muzzle[1] = 0.029f; mo.muzzle[2] = 0.380f;
    mo.hold[0] = 0.022f; mo.hold[1] = -0.030f; mo.hold[2] = 0.030f;
    mo.turn = 5.f; mo.flash = 0.85f; mo.lift = 2.2f; mo.back = 0.014f;
    mo.port[0] = 0.014f; mo.port[1] = 0.034f; mo.port[2] = 0.070f;
    mo.clip[0] = 0.f; mo.clip[1] = -0.085f; mo.clip[2] = 0.125f;
    mo.slideBack = 0.060f;
    Finish(mo);
    return mo;
}

// The Candy Cane Rifle: one thick cane from its crook (the stock's end) over the receiver to the handguard, red and
// white wound all along it; a red receiver under it, a green magazine, the barrel's gold mouth beyond the cane.
Model Rifle() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kSlide;
    mo.ink = true;
    const float lean = -17.f;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), plain = k(paint::kPlain);
    lac.RBox(0.f, 0.0200f, 0.070f, 0.0116f, 0.0150f, 0.1350f, 0.0090f, kR, 0.003f);            // the receiver
    met.RBox(0.f, 0.0050f, 0.030f, 0.0105f, 0.0060f, 0.0600f, 0.0050f, kStD, 0.003f);
    for (float side : { -1.f, 1.f }) met.RBox(side * 0.0116f, 0.0130f, 0.070f, 0.0009f, 0.0024f, 0.1150f, 0.0008f, kAu, 0.004f);
    {
        constexpr float cy = -0.052f, cz = -0.300f, R = 0.034f;
        std::vector<Bend> p;
        for (int n = 10; n >= 0; --n) { const float f = 1.30f * kPi * float(n) / 10.f; p.push_back({ cy + R * std::cos(f), cz - R * std::sin(f), 0.0128f }); }   // the crook
        p.push_back({ -0.0020f, -0.220f, 0.0148f });
        p.push_back({ 0.0180f, -0.130f, 0.0150f });
        p.push_back({ 0.0340f, -0.060f, 0.0135f });
        p.push_back({ 0.0400f, -0.020f, 0.0125f });
        p.push_back({ 0.0400f, 0.090f, 0.0125f });
        p.push_back({ 0.0400f, 0.170f, 0.0125f });
        p.push_back({ 0.0300f, 0.215f, 0.0148f });
        p.push_back({ 0.0290f, 0.300f, 0.0150f });
        p.push_back({ 0.0290f, 0.385f, 0.0148f });
        p.push_back({ 0.0320f, 0.420f, 0.0115f });
        p.push_back({ 0.0330f, 0.460f, 0.0085f });
        Wound(lac, p.data(), int(p.size()), kR, 0xFFF6F1E6, 3, 6, 0.090f, 24);
    }
    met.Bar(0.f, 0.0330f, 0.455f, 0.668f, 0.0058f, 0.0054f, kSt, 14);                          // the barrel beyond the cane
    static constexpr Maker::Turned kEnd[] = { { 0.660f, 0.0056f, kAu, 0.f }, { 0.672f, 0.0074f, kAu, 0.f }, { 0.688f, 0.0082f, kAu, 0.f }, { 0.698f, 0.0110f, kAuD, 0.f }, { 0.702f, 0.0108f, kAuD, 0.f } };
    met.Lathe(0.f, 0.0330f, kEnd, 5, 24, 0, true, false);
    plain.Bar(0.f, 0.0330f, 0.6990f, 0.6994f, 0.0062f, 0.0062f, kBk, 12);
    met.RBox(0.f, 0.0470f, 0.606f, 0.0030f, 0.0120f, 0.0050f, 0.0018f, kAu, 0.003f);           // the front sight: a post and a ring
    met.Ring(0.f, 0.0640f, 0.606f, 0.0062f, 0.0016f, kAu, 18, 8);
    met.Ball(0.f, 0.0225f, 0.612f, 0.0068f, 0.0072f, 0.0068f, kAu, 14, 10);                    // a bell under it
    met.Ball(0.f, 0.0150f, 0.612f, 0.0024f, 0.0024f, 0.0024f, kAuD, 8, 6);
    met.Ball(0.f, 0.0560f, 0.150f, 0.0040f, 0.0048f, 0.0040f, kAu, 10, 8);                     // the back sight: a bead
    plain.Box(-0.0118f, 0.0300f, 0.085f, 0.0004f, 0.0030f, 0.0500f, kBk);                      // the slot the handle runs in
    Maker ribbon = k(paint::kLacquer, kDetail);
    Bow(ribbon, 0.0560f, -0.020f, 0xFF1F8A44, 0xFF146030, 1.1f);
    Holly(lac, -0.0124f, 0.0170f, 0.020f);
    Guard(mo, 0.045f, kAu);
    GripOf(k, lean, 0.0114f, 0.104f, 0.0180f, paint::kLacquer, kG, kAu);
    Curved(k, 0.0080f, 0.112f, 0.150f, 6.f, 36.f, 0.0086f, 0.0160f, kG, kAu);
    RightArm(fixed, lean);
    LeftArm(fixed, 0.012f, 0.292f, 1, 0.0235f);
    Maker b = k(paint::kMetal, kSlide);                                                        // the handle, on his side
    b.RBox(-0.0150f, 0.0300f, 0.110f, 0.0055f, 0.0026f, 0.0036f, 0.0012f, kAu, 0.03f);
    b.Ball(-0.0215f, 0.0300f, 0.110f, 0.0055f, 0.0055f, 0.0062f, kAu, 12, 8);
    Flash(mo.parts[2], 6, 1.1f);
    mo.muzzle[1] = 0.033f; mo.muzzle[2] = 0.702f;
    mo.hold[0] = 0.034f; mo.hold[1] = -0.040f; mo.hold[2] = 0.040f;
    mo.turn = 7.f; mo.lift = 3.f; mo.back = 0.020f; mo.flash = 1.1f;
    mo.port[0] = 0.014f; mo.port[1] = 0.038f; mo.port[2] = 0.080f;
    mo.clip[0] = 0.f; mo.clip[1] = -0.100f; mo.clip[2] = 0.160f;
    mo.slideBack = 0.050f;
    Finish(mo);
    return mo;
}

// The Chimney Shotgun: the barrel is a brick chimney with a stone cap, a clay pot and snow on it; the receiver is the
// fireplace under its mantel; the pump is a stocking's red leg between two white cuffs, a small stocking hanging from it.
Model Shotgun() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    Part& pump = mo.parts[1];
    pump.id = kSlide;
    mo.ink = true;
    const float lean = -14.f;
    constexpr uint32_t kBrickC = 0xFFB0523A, kStone = 0xFFA8A297, kClay = 0xFFB5603A, kClayD = 0xFF8E4628;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), plain = k(paint::kPlain), brick = k(paint::kBrick), lac = k(paint::kLacquer), fur = k(paint::kFur), wood = k(paint::kWood);
    brick.RBox(0.f, 0.0280f, 0.060f, 0.0122f, 0.0210f, 0.1150f, 0.0050f, kBrickC, 0.004f);     // the fireplace
    met.RBox(0.f, 0.0505f, 0.060f, 0.0140f, 0.0032f, 0.1200f, 0.0026f, kStone, 0.004f);        // its mantel
    plain.Box(0.f, 0.0062f, 0.090f, 0.0080f, 0.0006f, 0.0400f, kBk);
    plain.Box(0.0124f, 0.0340f, 0.085f, 0.0004f, 0.0060f, 0.0260f, kBk);
    for (float side : { -1.f, 1.f }) met.RBox(side * 0.0122f, 0.0125f, 0.060f, 0.0009f, 0.0024f, 0.1060f, 0.0008f, kAu, 0.004f);
    met.RBox(-0.0128f, 0.0285f, 0.012f, 0.0006f, 0.0075f, 0.0220f, 0.0005f, kStD, 0.03f);      // three spare shells in a holder
    for (int n = 0; n < 3; ++n) {
        const float z = -0.002f + 0.014f * float(n);
        lac.Ball(-0.0156f, 0.0270f, z, 0.0040f, 0.0100f, 0.0040f, kR, 12, 8);
        met.Ball(-0.0156f, 0.0365f, z, 0.0042f, 0.0026f, 0.0042f, kAu, 12, 6);
    }
    Holly(lac, -0.0130f, 0.0330f, 0.125f);
    brick.RBox(0.f, 0.0490f, 0.420f, 0.0118f, 0.0108f, 0.2450f, 0.0030f, kBrickC, 0.004f);     // the chimney
    met.RBox(0.f, 0.0490f, 0.668f, 0.0152f, 0.0140f, 0.0050f, 0.0022f, kStone, 0.003f);        // its cap
    static constexpr Maker::Turned kPot[] = { { 0.672f, 0.0088f, kClayD, 0.f }, { 0.678f, 0.0080f, kClay, 0.f }, { 0.694f, 0.0086f, kClay, 0.f }, { 0.698f, 0.0102f, kClay, 0.f }, { 0.702f, 0.0100f, kClayD, 0.f } };
    lac.Lathe(0.f, 0.0490f, kPot, 5, 24, 0, false, false);
    plain.Bar(0.f, 0.0490f, 0.6990f, 0.6994f, 0.0072f, 0.0072f, kBk, 14);
    fur.RBox(0.f, 0.0606f, 0.420f, 0.0085f, 0.0020f, 0.2300f, 0.0018f, kSn, 0.006f);           // snow along its top
    fur.Ball(0.f, 0.0640f, 0.668f, 0.0125f, 0.0045f, 0.0062f, kSn, 14, 8);
    fur.Ball(0.f, 0.0548f, 0.060f, 0.0105f, 0.0036f, 0.0900f, kSn, 16, 8);                     // ... and on the mantel
    met.Bar(0.f, 0.0210f, 0.175f, 0.604f, 0.0080f, 0.0080f, kSt, 16);                          // the tube under it
    met.Bar(0.f, 0.0210f, 0.604f, 0.616f, 0.0092f, 0.0078f, kAu, 16);
    met.RBox(0.f, 0.0310f, 0.586f, 0.0040f, 0.0130f, 0.0055f, 0.0018f, kStD, 0.003f);
    met.Ball(0.f, 0.0660f, 0.640f, 0.0022f, 0.0030f, 0.0022f, kAu, 8, 6);                      // sights: a bead, a ring
    met.RBox(0.f, 0.0560f, -0.020f, 0.0040f, 0.0030f, 0.0060f, 0.0012f, kStD, 0.03f);
    met.Ring(0.f, 0.0640f, -0.020f, 0.0058f, 0.0016f, kAu, 16, 8);
    {
        const M34 back = Mul(Move(0.f, 0.0260f, -0.052f), RotX(-8.f));
        Maker st = k(paint::kWood, kFixed, back), band = k(paint::kLacquer, kFixed, back), bp = k(paint::kMetal, kFixed, back);
        st.RBox(0.f, -0.006f, -0.135f, 0.0112f, 0.0220f, 0.1350f, 0.0100f, kW, 0.004f);
        st.RBox(0.f, -0.016f, -0.215f, 0.0112f, 0.0300f, 0.0550f, 0.0100f, kW, 0.004f);
        for (int j=0; j<3; ++j) {
            const float z = -.045f-.052f*float(j);
            band.RBox(0,-.006f,z,.0122f,.023f,.004f,.003f,0xff246349);
            bp.Ball(-.012f,-.004f,z,.002f,.003f,.003f,0xffffcc61);
        }
        bp.RBox(0.f, -0.016f, -0.273f, 0.0118f, 0.0320f, 0.0040f, 0.0030f, kStD, 0.004f);
        band.RBox(0.f, -0.006f, -0.088f, 0.0127f, 0.0234f, 0.0062f, 0.0020f, kR, 0.003f);
        band.RBox(0.f, -0.006f, -0.100f, 0.0127f, 0.0234f, 0.0062f, 0.0020f, 0xFFF4F0E8, 0.003f);
        band.RBox(0.f, -0.006f, -0.112f, 0.0127f, 0.0234f, 0.0062f, 0.0020f, kR, 0.003f);
    }
    Guard(mo, 0.045f, kAu);
    GripOf(k, lean, 0.0114f, 0.106f, 0.0190f, paint::kWood, kWD, kAu);
    RightArm(fixed, lean);
    {   // the pump: a stocking's leg, with a small stocking hanging from its front
        Maker pl = k(paint::kLacquer, kSlide), pf = k(paint::kFur, kSlide), pm = k(paint::kMetal, kSlide);
        static constexpr Maker::Turned kLeg[] = { { 0.372f, 0.0140f, kRD, 0.f }, { 0.380f, 0.0152f, kR, 0.f }, { 0.480f, 0.0152f, kR, 0.f }, { 0.488f, 0.0140f, kRD, 0.f } };
        pl.Lathe(0.f, 0.0210f, kLeg, 4, 32, 0, false, false);
        for (float z : { 0.360f, 0.484f }) { const Maker::Turned cuff[] = { { z, 0.0130f, kSn, 0.04f }, { z + 0.004f, 0.0172f, kSn, 0.05f }, { z + 0.012f, 0.0172f, kSn, 0.05f }, { z + 0.016f, 0.0130f, kSn, 0.04f } }; pf.Lathe(0.f, 0.0210f, cuff, 4, 36, 9); }
        for (float side : { -1.f, 1.f }) pm.RBox(side * 0.0092f, 0.0210f, 0.270f, 0.0012f, 0.0035f, 0.0920f, 0.0008f, kAg, 0.03f);
        Maker sock = k(paint::kLacquer,kDetail);
        sock.Ball(0.f, -0.0130f, 0.5080f, 0.0070f, 0.0150f, 0.0070f, kR, 14, 10);                 // the small stocking: leg, foot, cuff, toe
        sock.Ball(0.f, -0.0270f, 0.5140f, 0.0068f, 0.0062f, 0.0125f, kR, 14, 10);
        pf.Ball(0.f, 0.0010f, 0.5080f, 0.0086f, 0.0044f, 0.0086f, kSn, 12, 8);
        k(paint::kFur,kDetail).Ball(0.f, -0.0270f, 0.5250f, 0.0050f, 0.0048f, 0.0048f, kSn, 10, 8);
    }
    LeftArm(pump, 0.004f, 0.430f);
    Flash(mo.parts[2], 8, 1.7f);
    mo.muzzle[1] = 0.049f; mo.muzzle[2] = 0.704f;
    mo.hold[0] = 0.020f; mo.hold[1] = -0.040f; mo.hold[2] = 0.040f;
    mo.turn = 7.f; mo.flash = 1.7f; mo.lift = 9.f; mo.back = 0.060f;
    mo.port[0] = 0.014f; mo.port[1] = 0.036f; mo.port[2] = 0.085f;
    mo.clip[0] = 0.f; mo.clip[1] = -0.012f; mo.clip[2] = 0.095f;
    mo.slideBack = 0.085f;
    Finish(mo);
    return mo;
}

// The Icicle Rifle: the barrel is one long icicle out of a collar of frost; the scope carries a snow globe at its
// front; the stock is a sled: warm wood on a red iron runner that curls up behind his shoulder.
Model Icicle() {
    Model mo;
    mo.parts.reserve(96);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kSlide;
    mo.ink = true;
    const float lean = -9.f;
    constexpr uint32_t kIce = 0xFFB4DCF0, kIceDeep = 0xFF6EA8CC, kFrost = 0xFFE2ECF2, kGlass = 0xFFD6ECF8;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), plain = k(paint::kPlain), ice = k(paint::kIce), frost = k(paint::kFur), wood = k(paint::kWood);
    wood.RBox(0.f, 0.0100f, 0.170f, 0.0146f, 0.0170f, 0.1200f, 0.0110f, kW, 0.004f);           // the sled's boards: front
    wood.RBox(0.f, 0.0120f, 0.000f, 0.0134f, 0.0140f, 0.0600f, 0.0090f, kW, 0.004f);           // ... under the action
    wood.RBox(0.f, 0.0120f, -0.230f, 0.0128f, 0.0200f, 0.1700f, 0.0110f, kW, 0.004f);          // ... the back, above the hole
    wood.RBox(0.f, 0.0350f, -0.215f, 0.0112f, 0.0070f, 0.0750f, 0.0060f, kWD, 0.004f);         // a rest for his cheek
    { Maker br = k(paint::kWood, kFixed, Mul(Move(0.f, -0.0960f, -0.020f), RotX(-7.5f))); br.RBox(0.f, 0.f, -0.172f, 0.0118f, 0.0160f, 0.1720f, 0.0100f, kW, 0.004f); }
    wood.RBox(0.f, -0.0200f, -0.388f, 0.0128f, 0.0560f, 0.0160f, 0.0090f, kW, 0.004f);
    for (float side : { -1.f, 1.f }) met.RBox(side * 0.0144f, 0.0110f, 0.170f, 0.0009f, 0.0024f, 0.1000f, 0.0008f, kAu, 0.004f);
    {   // the runner: red iron under the boards, curling up and over behind
        static constexpr Bend kRun[] = { { -0.1120f, -0.040f, 0.0048f }, { -0.1240f, -0.200f, 0.0048f }, { -0.1360f, -0.360f, 0.0048f }, { -0.1340f, -0.405f, 0.0048f },
                                         { -0.1180f, -0.434f, 0.0048f }, { -0.0900f, -0.446f, 0.0048f }, { -0.0620f, -0.438f, 0.0046f }, { -0.0480f, -0.420f, 0.0044f } };
        Wound(lac, kRun, 8, kR, kR, 3, 6, 0.085f, 14);
        for (float z : { -0.120f, -0.300f }) met.Bar(0.f, -0.1180f - 0.075f * (-z - 0.120f), z - 0.004f, z + 0.004f, 0.0062f, 0.0062f, kAu, 12);   // its two clamps
    }
    for (int n = 0; n < 3; ++n) {   // a snowflake let into his side of the boards
        Maker arm{ lac.part, Mul(Move(-0.0131f, 0.0120f, -0.235f), RotX(60.f * float(n))) };
        arm.RBox(0.f, 0.f, 0.f, 0.0008f, 0.0017f, 0.0150f, 0.0006f, 0xFFF4F8FF, 0.004f);
        for (float e : { -1.f, 1.f }) arm.RBox(0.f, 0.f, e * 0.0100f, 0.0008f, 0.0046f, 0.0014f, 0.0006f, 0xFFF4F8FF, 0.004f);
    }
    GripOf(k, lean, 0.0124f, 0.104f, 0.0185f, paint::kWood, kWD, kAu);
    met.Bar(0.f, 0.0400f, -0.070f, 0.210f, 0.0146f, 0.0146f, kSt, 24);                         // the action
    met.Bar(0.f, 0.0400f, -0.088f, -0.070f, 0.0120f, 0.0146f, kStD, 20, true, false);
    plain.Box(-0.0148f, 0.0420f, 0.040f, 0.0004f, 0.0050f, 0.0300f, kBk);
    {   // the icicle: thick at its root, rippled, to a point
        Maker::Turned t[26];
        for (int i = 0; i < 26; ++i) {
            const float u = float(i) / 25.f;
            t[i] = { 0.205f + 0.650f * u, 0.0128f * (1.f - 0.90f * u * (0.6f + 0.4f * u)) + (i % 2 ? 0.0010f : -0.0004f) * (1.f - u), i % 3 == 0 ? kIceDeep : kIce, 0.f };
        }
        ice.Lathe(0.f, 0.0400f, t, 26, 20, 0, false, true);
        static constexpr Maker::Turned kCollar[] = { { 0.196f, 0.0150f, kFrost, 0.05f }, { 0.204f, 0.0196f, kFrost, 0.12f }, { 0.220f, 0.0176f, kFrost, 0.14f }, { 0.240f, 0.0130f, kFrost, 0.10f } };
        frost.Lathe(0.f, 0.0400f, kCollar, 4, 44, 9);
        met.Bar(0.f, 0.0400f, 0.188f, 0.198f, 0.0158f, 0.0158f, kAu, 24);
    }
    // The scope: a gold tube; at its front a snow globe on a red foot.
    constexpr float sy = 0.0930f;
    met.Bar(0.f, sy, -0.060f, 0.196f, 0.0124f, 0.0124f, kAu, 24);
    met.Bar(0.f, sy, -0.096f, -0.060f, 0.0150f, 0.0124f, kAuD, 24, true, false);
    met.Bar(0.f, sy, -0.122f, -0.094f, 0.0158f, 0.0158f, kAu, 24);
    met.Ring(0,sy,-.121f,.0154f,.0022f,0xffffdf89,32);
    for (float z : {-.095f,-.073f,-.05f}) lac.Ring(0,sy,z,.0145f,.0026f,0xff44729a,24);
    ice.Ball(0.f, sy, -0.1215f, 0.0134f, 0.0134f, 0.0040f, kFrost, 14, 8);
    static constexpr Maker::Turned kFoot[] = { { 0.190f, 0.0128f, kRD, 0.f }, { 0.200f, 0.0190f, kR, 0.f }, { 0.212f, 0.0236f, kR, 0.f }, { 0.220f, 0.0240f, kAu, 0.f }, { 0.226f, 0.0226f, kAu, 0.f } };
    lac.Lathe(0.f, sy, kFoot, 5, 32, 0, true, false);
    ice.Ball(0.f, sy, 0.2500f, 0.0290f, 0.0290f, 0.0290f, kGlass, 24, 16);                     // the globe
    for (int n = 0; n < 12; ++n) {   // snow against its glass
        const float a = float(n) * 2.4f, h = -0.6f + 0.13f * float(n % 7), r = 0.0292f * std::sqrt(std::max(0.05f, 1.f - h * h));
        k(paint::kFur,kDetail).Ball(std::cos(a) * r, sy + h * 0.0292f, 0.2500f + std::sin(a) * r, 0.0026f, 0.0026f, 0.0026f, 0xFFFFFFFF, 8, 6);
    }
    frost.Ball(0.f, sy - 0.0230f, 0.2500f, 0.0180f, 0.0070f, 0.0180f, 0xFFFFFFFF, 14, 8);      // ... and lying in it
    met.Bar(0.f, sy + 0.0130f, 0.057f, 0.073f, 0.0064f, 0.0064f, kR, 14);                      // its two knobs
    met.RBox(0.f, sy + 0.0180f, 0.065f, 0.0058f, 0.0060f, 0.0058f, 0.0030f, kR, 0.003f);
    met.RBox(-0.0170f, sy, 0.065f, 0.0060f, 0.0058f, 0.0058f, 0.0030f, kR, 0.003f);
    for (float rz : { -0.010f, 0.140f }) {
        met.Bar(0.f, sy, rz - 0.008f, rz + 0.008f, 0.0148f, 0.0148f, kR, 24);
        met.RBox(0.f, 0.0660f, rz, 0.0060f, 0.0140f, 0.0075f, 0.0030f, kStD, 0.003f);
    }
    { Maker mg = k(paint::kMetal, kClip); mg.RBox(0.f, -0.0100f, 0.086f, 0.0095f, 0.0150f, 0.0230f, 0.0050f, kStD, 0.004f); }
    Guard(mo, 0.045f, kAu);
    RightArm(fixed, lean);
    LeftArm(fixed, -0.005f, 0.215f, 1, 0.0255f);
    Maker b = k(paint::kMetal, kSlide);                                                        // the bolt's handle, on his side
    b.RBox(-0.0200f, 0.0370f, -0.030f, 0.0080f, 0.0028f, 0.0030f, 0.0014f, kAg, 0.03f);
    b.Ball(-0.0300f, 0.0330f, -0.030f, 0.0078f, 0.0078f, 0.0078f, kR, 12, 8);
    Flash(mo.parts[2], 4, 0.9f);
    for (Vtx& v : mo.parts[2].v) v.c = v.c == 0xFFFFFFFF ? v.c : v.c == kFlashA ? 0xFFD8F2FF : 0xFF8CCBF0;   // a cold flash
    mo.muzzle[1] = 0.040f; mo.muzzle[2] = 0.860f;
    mo.hold[0] = 0.034f; mo.hold[1] = -0.046f; mo.hold[2] = -0.020f;
    mo.turn = 5.5f; mo.lift = 6.f; mo.back = 0.055f; mo.flash = 0.9f;
    mo.clip[0] = 0.f; mo.clip[1] = -0.040f; mo.clip[2] = 0.086f;
    mo.slideBack = 0.060f; mo.slideTurn = -35.f; mo.slideAxis[0] = 0.f; mo.slideAxis[1] = 0.040f;
    Finish(mo);
    return mo;
}

// The Bauble Launcher: a nutcracker lying along it. His red coat with gold braid and buttons is the tube, his head
// its front with the mouth wide open for the shot: white teeth round it, eyes and a nose above, a white moustache,
// white hair behind, and a tall black hat with a gold band and a red plume standing on top.
Model Bauble() {
    Model mo;
    mo.parts.reserve(64);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kHammer;
    mo.ink = true;
    const float lean = -18.f;
    constexpr uint32_t kCoat = 0xFFC8281E, kTrousers = 0xFF24448E, kFace = 0xFFF0C8A0, kHat = 0xFF1C1E26, kBraid = 0xFFE8B43A, kTooth = 0xFFFAF6EC;
    constexpr float ty = 0.040f, ring = 0.0370f, ball = 0.0215f;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), glass = k(paint::kIce), wood = k(paint::kWood), plain = k(paint::kPlain), fur = k(paint::kFur);
    lac.RBox(0.f, 0.028f, 0.020f, 0.0220f, 0.0240f, 0.070f, 0.0110f, kTrousers, 0.004f);       // the body: his trousers' blue
    for (float side : { -1.f, 1.f }) met.RBox(side * 0.0220f, 0.0280f, 0.020f, 0.0010f, 0.0030f, 0.0600f, 0.0009f, kBraid, 0.004f);
    static constexpr Maker::Turned kTube[] = {
        { 0.086f, 0.0360f, kBraid, 0.f }, { 0.090f, 0.0418f, kBraid, 0.f }, { 0.108f, 0.0418f, kBraid, 0.f }, { 0.110f, 0.0400f, kCoat, 0.f }, { 0.264f, 0.0400f, kCoat, 0.f },
        { 0.280f, 0.0405f, kFace, 0.f }, { 0.388f, 0.0405f, kFace, 0.f }, { 0.392f, 0.0420f, kCoat, 0.f }, { 0.404f, 0.0432f, kCoat, 0.f }, { 0.408f, 0.0410f, kCoat, 0.f } };
    lac.Lathe(0.f, ty, kTube, 10, 40, 0, true, false);
    static constexpr Maker::Turned kCollar[] = { { 0.258f, 0.0400f, 0xFFFFFFFF, 0.02f }, { 0.264f, 0.0440f, 0xFFFFFFFF, 0.05f }, { 0.276f, 0.0440f, 0xFFFFFFFF, 0.05f }, { 0.282f, 0.0405f, 0xFFFFFFFF, 0.02f } };
    fur.Lathe(0.f, ty, kCollar, 4, 44, 11, false, false);
    for (float z : { 0.135f, 0.180f, 0.225f }) {   // braid across his chest and a button on each
        met.Ring(0.f, ty, z, 0.0402f, 0.0020f, kBraid, 20, 8, 40.f, 140.f);
        met.Ball(0.f, ty + 0.0410f, z, 0.0058f, 0.0036f, 0.0058f, kBraid, 12, 8);
    }
    for (float side : { -1.f, 1.f }) met.Ball(side * 0.0370f, ty + 0.0200f, 0.128f, 0.0100f, 0.0070f, 0.0170f, kBraid, 14, 10);   // epaulettes
    plain.Bar(0.f, ty, 0.3980f, 0.3985f, 0.0370f, 0.0370f, 0xFF14161C, 24);                    // the mouth
    for (int n = 0; n < 12; ++n) {   // his teeth round it
        const float a = 2.f * kPi * (float(n) + 0.5f) / 12.f;
        k(paint::kLacquer,n >= 6 ? kDetail : kFixed).Ball(std::cos(a) * 0.0350f, ty + std::sin(a) * 0.0350f, 0.4020f, 0.0058f, 0.0058f, 0.0052f, kTooth, 10, 8);
    }
    glass.Ball(0.f, ty, 0.392f, 0.0280f, 0.0280f, 0.0180f, 0xFFD2281E, 16, 10);                // the next bauble, seen in it
    for (float side : { -1.f, 1.f }) {   // eyes with black pupils and brows, on top of his head near the front
        lac.Ball(side * 0.0150f, ty + 0.0380f, 0.372f, 0.0085f, 0.0075f, 0.0085f, 0xFFFFFFFF, 14, 10);
        lac.Ball(side * 0.0150f, ty + 0.0420f, 0.378f, 0.0042f, 0.0042f, 0.0042f, 0xFF14161C, 10, 8);
        lac.Ball(side * 0.0160f, ty + 0.0440f, 0.360f, 0.0090f, 0.0030f, 0.0036f, 0xFF14161C, 10, 6);
        fur.Ball(side * 0.0200f, ty + 0.0260f, 0.400f, 0.0170f, 0.0070f, 0.0075f, 0xFFFFFFFF, 14, 8);   // his moustache
    }
    lac.Ball(0.f, ty + 0.0390f, 0.394f, 0.0075f, 0.0075f, 0.0085f, 0xFFE8A888, 12, 10);        // his nose
    fur.Ring(0.f, ty, 0.288f, 0.0400f, 0.0075f, 0xFFFFFFFF, 28, 10, 150.f, 390.f);             // his hair, low round the back of his head
    {   // his hat, standing on his head
        Maker hat{ lac.part, Mul(Move(0.f, ty + 0.0370f, 0.322f), RotX(90.f)) }, hm{ met.part, hat.at };
        static constexpr Maker::Turned kHatT[] = { { -0.004f, 0.0250f, kHat, 0.f }, { 0.000f, 0.0262f, kHat, 0.f }, { 0.052f, 0.0286f, kHat, 0.f }, { 0.056f, 0.0270f, kHat, 0.f } };
        hat.Lathe(0.f, 0.f, kHatT, 4, 32);
        hm.Bar(0.f, 0.f, 0.004f, 0.014f, 0.0270f, 0.0272f, kBraid, 32, false, false);
        hat.Ball(0.f, -0.0240f, 0.050f, 0.0060f, 0.0060f, 0.0150f, kCoat, 12, 10);            // a plume at its front
    }
    met.RBox(0.f, 0.086f, 0.100f, 0.0060f, 0.0050f, 0.0040f, 0.0012f, kSteel, 0.03f);
    wood.RBox(0.f, 0.026f, -0.090f, 0.0130f, 0.0160f, 0.045f, 0.0100f, kWood, 0.004f);         // a short stock
    met.RBox(0.f, 0.026f, -0.137f, 0.0140f, 0.0180f, 0.0040f, 0.0030f, kBraid, 0.004f);
    met.RBox(0,.026f,-.091f,.0142f,.0174f,.012f,.006f,0xffba2629);
    for (float side : {-1.f,1.f}) met.Ball(side*.014f,.027f,-.091f,.002f,.005f,.005f,kBraid);
    Guard(mo, 0.045f, kBraid);
    Grip(mo, lean, kWood, kDarkWood, kBraid);
    RightArm(fixed, lean);
    LeftArm(fixed, -0.006f, 0.290f, 1, 0.034f);
    // The drum under the tube: six baubles, each its own colour, round an axle; it turns one on with every shot.
    Maker d = k(paint::kMetal, kHammer), dg = k(paint::kIce, kHammer);
    d.Bar(0.f, 0.f, -0.030f, 0.030f, 0.0100f, 0.0100f, kGun, 16);
    d.Bar(0.f, 0.f, -0.034f, -0.028f, ring, ring, kBraid, 24);
    d.Ring(0.f, 0.f, 0.026f, ring, 0.0030f, kBraid, 24, 8);
    for (int i = 0; i < 6; ++i) {
        const float a = float(i) * 1.0472f;
        static constexpr uint32_t kSix[6] = { 0xFFD2281E, 0xFF2A58A8, 0xFFE8B43A, 0xFF8A3CB4, 0xFF1F8A44, 0xFFD0DCE8 };
        dg.Ball(std::cos(a) * ring, std::sin(a) * ring, 0.f, ball, ball, 0.0220f, kSix[i], 16, 12);
        d.Ball(std::cos(a) * ring, std::sin(a) * ring, 0.022f, 0.0050f, 0.0050f, 0.0040f, kBraid, 10, 6);
    }
    Flash(mo.parts[2], 6, 1.3f);
    mo.muzzle[1] = 0.040f; mo.muzzle[2] = 0.430f;
    mo.hold[0] = 0.034f; mo.hold[1] = -0.062f; mo.hold[2] = 0.050f;
    mo.turn = 6.f; mo.lift = 9.f; mo.back = 0.055f; mo.flash = 1.3f;
    mo.slim[0] = 0.92f; mo.slim[1] = 1.f;
    return mo;
}

// The Star Cannon: a brass telescope in three draws of night-blue enamel sown with gold stars; its mouth opens into a
// five-pointed star, the tree's star turns in it and four small ones go round with it.
Model Star() {
    Model mo;
    mo.parts.reserve(64);
    mo.parts.resize(3);
    Part& fixed = mo.parts[0];
    mo.parts[1].id = kHammer;
    mo.ink = true;
    const float lean = -18.f;
    constexpr uint32_t kNight = 0xFF24367E, kNightDeep = 0xFF182452, kStarGold = 0xFFE8B43A, kPale = 0xFFFFF0C0, kBr = 0xFFD9A93A, kBrD = 0xFFA8842F;
    constexpr float ty = 0.042f, star = 0.054f;
    const Kit k{ mo };
    Maker met = k(paint::kMetal), lac = k(paint::kLacquer), wood = k(paint::kWood), plain = k(paint::kPlain);
    lac.RBox(0.f, 0.030f, 0.030f, 0.0260f, 0.0280f, 0.090f, 0.0120f, kNightDeep, 0.004f);      // the body
    met.RBox(0.f, 0.060f, 0.030f, 0.0180f, 0.0030f, 0.080f, 0.0026f, kBr, 0.004f);
    for (float side : { -1.f, 1.f })
        for (int n = 0; n < 3; ++n) {
            Maker st{ met.part, Mul(Move(side * 0.0268f, 0.0340f, -0.030f + 0.060f * float(n)), RotY(-side * 90.f)) };
            st.Star(0.f, 0.f, 0.f, 0.0115f - 0.0025f * float(n % 2), 0.0048f, 5, kPale, kStarGold, kPi * 0.5f);
        }
    static constexpr float kDraw[4] = { 0.110f, 0.215f, 0.325f, 0.428f }, kWide[3] = { 0.0420f, 0.0470f, 0.0520f };
    for (int n = 0; n < 3; ++n) {
        const Maker::Turned t[] = { { kDraw[n], kWide[n], kNight, 0.f }, { kDraw[n + 1], kWide[n], kNight, 0.f } };
        lac.Lathe(0.f, ty, t, 2, 44, 0, n == 0, false);
        const float r = kWide[n] + 0.0030f, z = kDraw[n] - 0.004f;                              // a brass collar where each draw begins
        const Maker::Turned c[] = { { z, r - 0.0020f, kBrD, 0.f }, { z + 0.003f, r, kBr, 0.f }, { z + 0.008f, r + 0.0012f, kPale, 0.f }, { z + 0.013f, r, kBr, 0.f }, { z + 0.016f, r - 0.0020f, kBrD, 0.f } };
        met.Lathe(0.f, ty, c, 5, 44, 0, false, false);
        for (int j = 0; j < 5; ++j) {   // stars sown on the enamel: up his side and over the top
            const float a = (95.f + 38.f * float(j) + 17.f * float(n)) * kPi / 180.f, zz = kDraw[n] + 0.030f + 0.0135f * float((j * 3 + n) % 5);
            Maker st{ met.part, Mul(Move(std::cos(a) * (kWide[n] + 0.0006f), ty + std::sin(a) * (kWide[n] + 0.0006f), zz), Mul(RotZ(a * 180.f / kPi - 180.f), RotY(90.f))) };
            st.Star(0.f, 0.f, 0.f, 0.0085f - 0.0018f * float(j % 3), 0.0036f, 5, kPale, kStarGold, kPi * 0.5f);
        }
    }
    static constexpr Maker::Turned kMouth[] = { { 0.424f, 0.0535f, kBrD, 0.f }, { 0.432f, 0.0570f, kBr, 0.05f }, { 0.444f, 0.0630f, kStarGold, 0.15f }, { 0.452f, 0.0660f, kPale, 0.19f } };
    met.Lathe(0.f, ty, kMouth, 4, 60, 5, false, false);
    plain.Bar(0.f, ty, 0.4400f, 0.4405f, 0.0500f, 0.0500f, 0xFF14161C, 24);
    {   // rings of light between the draws
        Maker lit{ On(mo, kFixed, paint::kPlain, true), M34{} };
        for (int n = 1; n < 3; ++n) lit.Bar(0.f, ty, kDraw[n] + 0.014f, kDraw[n] + 0.019f, kWide[n] + 0.0006f, kWide[n] + 0.0006f, 0xFFFFE08A, 44);
    }
    static constexpr Maker::Turned kEye[] = { { -0.150f, 0.0110f, kBrD, 0.f }, { -0.146f, 0.0150f, kBr, 0.f }, { -0.132f, 0.0150f, kBr, 0.f }, { -0.128f, 0.0120f, kBrD, 0.f } };
    wood.RBox(0.f, 0.030f, -0.095f, 0.0140f, 0.0180f, 0.040f, 0.0100f, kDarkWood, 0.004f);     // a short stock, with the eyepiece behind
    met.Lathe(0.f, 0.030f, kEye, 4, 28);
    for (float z : {-.077f,-.116f}) met.RBox(0,.03f,z,.015f,.019f,.004f,.003f,kBr);
    met.RBox(0,.03f,-.096f,.0146f,.0185f,.015f,.009f,0xff244282);
    Guard(mo, 0.045f, kBr);
    Grip(mo, lean, kDarkWood, kWood, kBr);
    RightArm(fixed, lean);
    LeftArm(fixed, -0.010f, 0.280f, 1, 0.034f);
    // The star in the mouth: both sides, thick in the middle, with a lit heart; four small ones round it.
    Maker s = k(paint::kMetal, kHammer);
    for (float turn : { 0.f, 180.f }) {
        s.at = RotY(turn);
        s.Star(0.f, 0.f, -0.004f, star, star * 0.41f, 5, 0xFFF2D890, kStarGold, 1.5708f);
        for (int n = 0; n < 4; ++n) { const float a = float(n) * 1.5708f + 0.6f; s.Star(std::cos(a) * 0.058f, std::sin(a) * 0.058f, turn > 0.f ? 0.012f : -0.020f, 0.0115f, 0.0048f, 5, kPale, kStarGold, a); }
    }
    s.at = M34{};
    s.Ball(0.f, 0.f, 0.f, 0.0140f, 0.0140f, 0.0080f, 0xFFF2D890, 12, 8);
    { Maker heart{ On(mo, kHammer, paint::kPlain, true), M34{} }; heart.Ball(0.f, 0.f, 0.f, 0.0150f, 0.0150f, 0.0090f, 0xFFFFF2B8, 10, 8); }
    Flash(mo.parts[2], 5, 1.9f);
    mo.muzzle[1] = 0.042f; mo.muzzle[2] = 0.460f;
    mo.hold[0] = 0.036f; mo.hold[1] = -0.068f; mo.hold[2] = 0.050f;
    mo.turn = 6.f; mo.lift = 12.f; mo.back = 0.075f; mo.flash = 1.9f;
    mo.slim[0] = 0.92f; mo.slim[1] = 1.f;
    return mo;
}

} // namespace look3

// Workshop shells. Locations are in grip space, before hand and camera transforms.
namespace workshop {
void Shape(Model& model, math::Gun gun) {
    constexpr uint32_t cranberry=0xffb92d38, pine=0xff126451, cream=0xffffedc8,
        honey=0xffdf9844, gold=0xffffc759, navy=0xff293563, cherry=0xff792931,
        snow=0xffebf7ff, sky=0xff74bede;
    Kit kit{model};
    Maker wood=kit(paint::kWood), coat=kit(paint::kLacquer), brass=kit(paint::kMetal),
          wool=kit(paint::kWool), glass=kit(paint::kIce), moving=kit(paint::kMetal,kTrim);
    const auto badge = [&](float y,float z,float r,uint32_t base) {
        brass.Bar(0,y,z,z+.009f,r,r,gold,24);
        coat.Bar(0,y,z-.002f,z,r*.85f,r*.85f,base,24);
        brass.Ring(0,y,z-.002f,r*.86f,r*.055f,honey,32,6);
        for(int j=0;j<10;++j)
            brass.Ball(r*.765f*std::cos(j*.628319f), y+r*.765f*std::sin(j*.628319f), z-.002f,
                       r*.042f,r*.042f,r*.042f,cream,8,4);
        brass.Star(0,y,z-.0023f,r*.71f,r*.33f,5,cream,gold,1.57f);
    };
    const auto scallop = [&](float x,float y,float z,float step,int count) {
        for (int i=0;i<count;++i)
            wool.Ball(x,y+.002f*std::sin(float(i)*2),z+step*i,.010f,.008f,.013f,snow,10,6);
    };
    switch(gun) {
    case math::Gun::Sack: break;
    case math::Gun::Pistol: break;
    case math::Gun::Smg:
        wood.RBox(0,.026f,.013f,.031f,.036f,.072f,.022f,honey);
        coat.RBox(0,.032f,.012f,.033f,.027f,.066f,.017f,pine);
        // Scalloped clockwork housing and a moving enamel dial.
        for(int j=0;j<10;++j) {
            const float a=j*.6283185f;
            coat.Ball(.027f*std::cos(a),.032f+.027f*std::sin(a),-.049f,.009f,.009f,.014f,j%2 ? pine : 0xff388464);
            moving.Ball(.019f*std::cos(a),.032f+.019f*std::sin(a),-.068f,.002f,.002f,.002f,cream,7,4);
        }
        badge(.032f,-.064f,.023f,cranberry);
        moving.Bar(0,.032f,-.087f,-.061f,.005f,.005f,gold);
        for (float side : {-1.f,1.f}) {
            moving.Ring(side*.014f,.032f,-.087f,.012f,.004f,gold,18,6);
            Maker gear=kit(paint::kMetal,kFixed,Mul(Move(side*.034f,.033f,.011f),RotY(90)));
            gear.Ring(0,0,0,.019f,.004f,gold);
            for(int n=0;n<10;++n) gear.Ball(.021f*std::cos(n*.628f),.021f*std::sin(n*.628f),0,.005f,.005f,.004f,honey,8,4);
        }
        break;
    case math::Gun::Rifle:
        // Recessed enamel side panels and a rolled edge around the striped upper cover.
        for (float side : {-1.f,1.f}) {
            brass.RBox(side*.0134f,.023f,.112f,.0015f,.012f,.080f,.0014f,navy);
            coat.RBox(side*.0149f,.021f,.112f,.0012f,.007f,.073f,.0011f,cherry);
            brass.Bar(side*.013f,.034f,.030f,.193f,.0017f,.0017f,gold,12);
            for(float z : {.047f,.119f,.175f})
                brass.Ball(side*.016f,.020f,z,.0016f,.0025f,.0025f,gold,10,6);
            wood.RBox(side*.012f,.018f,.296f,.007f,.013f,.080f,.006f,cherry);
            for(int j=0;j<5;++j)
                brass.RBox(side*.0187f,.022f,.240f+.027f*j,.001f,.003f,.009f,.001f,0xff48202a);
            brass.Bar(side*.018f,.014f,.222f,.370f,.0013f,.0013f,honey,10);
        }
        for(float z : {.213f,.376f}) {
            brass.Bar(0,.023f,z-.005f,z+.005f,.023f,.022f,navy,24);
            brass.Ring(0,.023f,z,.0225f,.0014f,gold,24,6);
        }
        wood.RBox(0,.016f,-.052f,.023f,.026f,.089f,.016f,cherry);
        coat.RBox(0,.026f,-.052f,.024f,.012f,.086f,.011f,pine);
        for(float side : {-1.f,1.f}) {
            Maker runner=kit(paint::kMetal,kFixed,Mul(Move(side*.021f,.009f,-.139f),RotY(90)));
            runner.Ring(0,0,0,.027f,.005f,gold,24,6,0,290);
            runner.RBox(-.075f,-.027f,0,.076f,.004f,.005f,.003f,gold);
            moving.Ball(side*.029f,.005f,-.120f,.011f,.013f,.011f,gold);
            moving.Ball(side*.029f,-.008f,-.120f,.004f,.004f,.004f,cherry);
        }
        // Painted parcel tied down on the sleigh bed.
        coat.RBox(0,.048f,-.096f,.020f,.013f,.024f,.005f,cranberry);
        brass.RBox(0,.048f,-.096f,.004f,.014f,.025f,.003f,gold);
        brass.RBox(0,.048f,-.096f,.021f,.014f,.004f,.003f,gold);
        look3::Bow(coat,.062f,-.096f,cream,honey,.68f);
        badge(.018f,-.149f,.019f,pine);
        break;
    case math::Gun::Shotgun:
        wood.RBox(0,.036f,.012f,.034f,.037f,.063f,.009f,cherry);
        for(float side : {-1.f,1.f}) {
            for(int row=0;row<3;++row) for(int j=0;j<3;++j)
                coat.RBox(side*.033f,.017f+.019f*row,-.025f+.039f*j,.005f,.0085f,.018f,.003f,
                          (j+row)%2 ? 0xffb94732 : 0xffda6942);
            scallop(side*.030f,.082f,-.047f,.020f,7);
        }
        wood.RBox(0,.074f,.012f,.044f,.008f,.073f,.006f,honey);
        coat.RBox(0,.032f,-.052f,.026f,.024f,.005f,.005f,0xff382331);
        for(int n=-2;n<=2;++n)
            moving.Ball(.008f*n,.026f,-.059f,.005f,.014f-.003f*std::abs(n),.003f,0xffff9c32);
        break;
    case math::Gun::Icicle:
        coat.RBox(0,.026f,-.022f,.026f,.021f,.088f,.014f,navy);
        for(float side : {-1.f,1.f}) {
            scallop(side*.022f,.044f,-.087f,.019f,8);
            for(int n=0;n<5;++n) {
                Maker crystal=kit(paint::kIce,kFixed,Mul(Move(side*.023f,.026f,-.081f+.034f*n),RotX(68)));
                crystal.Bar(0,0,0,.052f-.006f*n,.010f,.0005f,n%2?sky:snow,6);
            }
        }
        glass.Ball(0,.093f,-.101f,.025f,.025f,.030f,0xff407699,24,12);
        brass.Ring(0,.093f,-.127f,.020f,.003f,cream,24);
        // A little snowbound fir framed by the scope. Flakes move independently.
        wool.Ball(0,.084f,-.131f,.015f,.005f,.0025f,snow);
        for(int j=0;j<3;++j) {
            Maker fir=kit(paint::kLacquer,kFixed,Mul(Move(-.003f,.086f+j*.0045f,-.132f),RotX(90)));
            fir.Bar(0,0,0,.010f,.008f-j*.0015f,.0002f,pine,7);
        }
        brass.Star(-.003f,.105f,-.133f,.0035f,.0017f,5,cream,gold);
        for(int n=0;n<9;++n) {
            const float r=.009f+.001f*n;
            moving.Ball(r*std::cos(n*2.4f),.093f+r*std::sin(n*2.4f),-.135f,.0012f,.0012f,.001f,snow,6,4);
        }
        break;
    case math::Gun::Bauble:
        coat.RBox(0,.034f,-.056f,.034f,.039f,.050f,.016f,cranberry);
        wool.RBox(0,.065f,-.056f,.037f,.009f,.053f,.007f,navy);
        for(float side : {-1.f,1.f}) {
            brass.Ball(side*.034f,.056f,-.045f,.018f,.009f,.038f,gold);
            for(int n=0;n<4;++n)
                wool.Ball(side*.042f,.044f,-.069f+.016f*n,.005f,.014f,.006f,cream,8,5);
        }
        // Ribboned crown and a working miniature ornament wheel.
        for(int j=-2;j<=2;++j) {
            const float h=.009f+.003f*(2-std::abs(j));
            Maker tooth=kit(paint::kMetal,kFixed,Mul(Move(j*.013f,.071f,-.064f),RotX(90)));
            tooth.Bar(0,0,0,h,.009f,.003f,gold,6);
            tooth.Ball(0,0,h,.004f,.004f,.004f,j%2 ? cranberry : pine);
        }
        for(int j=0;j<6;++j) {
            const float a=j*1.0472f;
            moving.Ball(.019f*std::cos(a),.041f+.019f*std::sin(a),-.119f,.006f,.006f,.006f,
                        j%3==0 ? sky : j%3==1 ? cranberry : pine);
        }
        badge(.041f,-.115f,.026f,navy);
        moving.Star(0,.041f,-.118f,.014f,.008f,8,cream,gold);
        break;
    case math::Gun::Star:
        coat.Ball(0,.041f,-.014f,.049f,.052f,.077f,navy,24,14);
        for(int j=0;j<2;++j) {
            Maker orbit=kit(paint::kMetal,kTrim,Mul(Move(0,.041f,-.014f),RotY(j?42.f:-42.f)));
            orbit.Ring(0,0,0,.062f,.003f,gold,36,6);
            orbit.Ball(.062f,0,0,.009f,.009f,.009f,j?sky:cranberry);
        }
        for (int n=0;n<12;++n) {
            const float a=n*.523599f;
            moving.Star(.034f*std::cos(a),.041f+.034f*std::sin(a),-.072f,.006f,.002f,4,cream,gold,a);
            moving.Ball(.034f*std::cos(a),.041f+.034f*std::sin(a),-.069f,.003f,.003f,.009f,gold,8,5);
        }
        moving.Ring(0,.041f,-.070f,.034f,.0017f,gold,32,5);
        badge(.044f,-.100f,.029f,navy);
        break;
    default: break;
    }
}
} // namespace workshop
