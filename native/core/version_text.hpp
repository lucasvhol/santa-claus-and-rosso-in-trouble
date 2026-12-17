#pragma once
// v34: the mod's version as the player reads it. Set once, in CMakeLists.txt (SCIT_VERSION).
#include <string>

namespace scit::core {
// "1.0.0-beta.1" -> "1.0.0 beta 1"
inline std::string VersionText(std::string v = SCIT_ENHANCED_VERSION) {
    const size_t dash = v.find('-');
    if (dash == std::string::npos) return v;
    for (size_t i = v.find('.', dash); i != std::string::npos; i = v.find('.', i)) v[i] = ' ';
    v[dash] = ' ';
    return v;
}
} // namespace scit::core
