#pragma once
#include <algorithm>
#include <cmath>

namespace scit::core::weapon_view {
struct Range {
    float low, high, step;
    float Clamp(float v) const { return std::clamp(v,low,high); }
    float Fraction(float v) const { return (Clamp(v)-low)/(high-low); }
    float At(float f) const {
        const float v=low+std::clamp(f,0.f,1.f)*(high-low);
        return Clamp(std::round(v/step)*step);
    }
};
// Only the initial press must be on the rail. Keep following horizontal
// movement even when the pointer leaves that row until the button is up.
inline int Pick(float along,float row) {
    constexpr float margin=12.f/334.f;
    if(along < -margin || along > 1.f+margin) return -1;
    const int i=int(std::round(row));
    return i>=0 && i<8 && std::abs(row-i)<.43f ? i : -1;
}
inline constexpr Range side{-12,12,.1f}, height{-9,9,.1f}, distance{-14,20,.1f}, lens{36,90,.5f};
}
