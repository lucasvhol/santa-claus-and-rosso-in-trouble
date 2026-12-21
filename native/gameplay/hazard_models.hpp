#pragma once
#include "shooter/shooter.hpp"
#include <algorithm>
#include <cmath>

namespace scit::gameplay::hazards {
// Construct the same physical landmarks as Blizzard from the published collision radii.
template<class Put> void Models(const shooter::ZoneView& z, Put put) {
    const float r = z.radius, k = z.k;
    const auto at = [&](float h, int mesh, float scale, float turn = 0.f) {
        put({z.at.x,z.at.y+h,z.at.z},mesh,scale,k,turn);
    };
    switch (z.kind) {
    case 0: case 4:
        at(.04f,16,r,k);
        at(.06f,15,r*(.15f+.8f*k));
        at(16.f*(1.f-k)*(1.f-k)+.9f,5,z.kind == 0 ? 1.f : .7f);
        break;
    case 1:
        at(.04f,18,r);
        for (int i=0; i<6; ++i) {
            const float a = float(i)*1.047198f + k*1.2f;
            const float distance = r*(i%2 ? .72f : .35f);
            put({z.at.x+distance*std::cos(a),z.at.y,z.at.z+distance*std::sin(a)},
                7,.62f*std::clamp((1.f-k)*5.f,0.f,1.f),4.f*k+float(i),0.f);
        }
        break;
    case 2: {
        // Overlap at the outer edge too, where straight sections separate as the wave turns.
        const int count = std::clamp(int(r*6.283185f/1.5f)+1,10,40);
        const float piece = std::clamp(r*3.141593f/float(count)*(1.f+2.5f/float(count)),.32f,1.f);
        for (int i=0; i<count; ++i) {
            const float angle = float(i)*6.283185f/float(count);
            put({z.at.x+r*std::cos(angle),z.at.y+.05f,z.at.z+r*std::sin(angle)},
                8,piece,r/6.f,-angle/shooter::math::kDeg);
        }
        break;
    }
    case 3: at(.04f,23,r); at(0.f,6,r); break;
    case 6: at(.04f,15,r); at(r,4,r); break;
    case 7: at(.04f,16,r,k); break;
    case 8:   // Raven overhead cue: k<1 blue snowflake swelling, 1..1.8 gold parry glint, >=1.8 icicle warning bauble.
        if (k >= 1.8f) at(0.f, 14, r * 0.95f);
        else if (k >= 1.f) at(0.f, 19, r * 1.45f, k * 3.f);
        else {
            const float sw = 1.f + 0.42f * std::sin(std::clamp((k - 0.65f) / 0.35f, 0.f, 1.f) * 3.14159265f);
            at(0.f, 13, r * sw);
        }
        break;
    case 9:   // Raven dive ground cue: soft frost target ring and growing shadow.
        at(.04f, 16, r * (1.f - 0.22f * std::clamp(k, 0.f, 1.f)), k);
        at(.06f, 15, r * (0.4f + 0.55f * std::clamp(k, 0.f, 1.f)));
        break;
    case 10:  // Subtle wind/feather trail puff behind a swooping raven.
        at(0.f, 20, r, k * 140.f);
        break;
    }
}
} // namespace scit::gameplay::hazards
