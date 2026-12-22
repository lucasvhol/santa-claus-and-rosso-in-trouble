#include "random/hard_themes.hpp"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

// Values are relative to the game's own environment_01.txt (the last line of a key is the one in effect):
//   AmbientLightColor 0  0.10 0.20 0.42  1.55      AmbientLightColor 1  0.05 0.05 0.30  1.45
//   DirectionalLightColor  0.42 0.42 0.10  0.92    DirectionalLightAngles  100 -40
//   FogColor 0 0 0   FogDepthRanges 80 39          SkyColors 0.6 0.6 3.0  0.0 0.0 0.1
//   SkySunColors 2.6 2.5 4.2  0.6 0.5 2.3          SnowFieldSampleDims 10 14 10
// The levels' baked lightmaps carry the shapes; these change the colour of the light, the sky, the fog and
// the snow, so each Hard chapter reads as a different night.
namespace scit::random {
namespace {

HardTheme BuiltIn(int c) {
    HardTheme t;
    switch (c) {
    case 1:
        t.name = L"Moonlit Night";
        t.blurb = L"A cold blue night under a bright moon.";
        t.lines = {
            { "AmbientLightColor 0", "0.08 0.15 0.44\t1.5" },
            { "AmbientLightColor 1", "0.04 0.06 0.30\t1.4" },
            { "DirectionalLightColor", "0.58 0.66 0.86\t1.1" },
            { "DirectionalLightAngles", "140.0\t-35.0" },
            { "FogColor", "0.02 0.03 0.10" },
            { "FogDepthRanges", "75  32" },
            { "SkyColors", "0.30 0.40 1.80\t0.0 0.0 0.06" },
            { "SkySunColors", "1.8 2.0 3.4\t0.4 0.5 1.6" },
        };
        break;
    case 2:
        t.name = L"Blizzard";
        t.blurb = L"Driving snow under a muted gray sky, with clear contrast on spikes and ledges.";
        t.lines = {
            { "AmbientLightColor 0", "0.16 0.19 0.26\t1.40" },
            { "AmbientLightColor 1", "0.10 0.12 0.19\t1.25" },
            { "DirectionalLightColor", "0.52 0.54 0.58\t1.05" },
            { "FogColor", "0.19 0.21 0.25" },
            { "FogDepthRanges", "70  24" },
            { "SkyColors", "0.95 1.00 1.12\t0.32 0.34 0.40" },
            { "SkySunColors", "1.05 1.08 1.18\t0.42 0.44 0.52" },
            { "SnowFieldSampleDims", "6.0  9.0  6.0" },
        };
        break;
    case 3:
        t.name = L"Northern Lights";
        t.blurb = L"Green and violet light from the aurora over the forest.";
        t.lines = {
            { "AmbientLightColor 0", "0.06 0.26 0.30\t1.55" },
            { "AmbientLightColor 1", "0.18 0.06 0.30\t1.4" },
            { "DirectionalLightColor", "0.40 0.58 0.48\t1.1" },
            { "FogColor", "0.0 0.05 0.06" },
            { "FogDepthRanges", "85  40" },
            { "SkyColors", "0.20 1.60 1.10\t0.08 0.0 0.18" },
            { "SkySunColors", "1.0 3.0 2.0\t0.8 0.2 1.8" },
        };
        break;
    case 4:
        t.name = L"Frozen Dusk";
        t.blurb = L"A low sun sets the snow pink and orange.";
        t.lines = {
            { "AmbientLightColor 0", "0.24 0.16 0.30\t1.5" },
            { "AmbientLightColor 1", "0.10 0.06 0.22\t1.4" },
            { "DirectionalLightColor", "0.72 0.48 0.30\t1.2" },
            { "DirectionalLightAngles", "60.0\t-18.0" },
            { "FogColor", "0.20 0.08 0.12" },
            { "FogDepthRanges", "80  35" },
            { "SkyColors", "1.80 0.80 1.20\t0.15 0.05 0.20" },
            { "SkySunColors", "4.0 2.2 1.2\t1.2 0.5 0.6" },
        };
        break;
    default:
        t.name = L"Ember Night";
        t.blurb = L"Red fog and fire light near the volcano.";
        t.lines = {
            { "AmbientLightColor 0", "0.24 0.10 0.10\t1.5" },
            { "AmbientLightColor 1", "0.10 0.04 0.12\t1.4" },
            { "DirectionalLightColor", "0.72 0.40 0.20\t1.2" },
            { "FogColor", "0.16 0.03 0.02" },
            { "FogDepthRanges", "70  30" },
            { "SkyColors", "1.20 0.30 0.15\t0.08 0.0 0.0" },
            { "SkySunColors", "3.5 1.4 0.5\t1.0 0.3 0.1" },
        };
        break;
    }
    return t;
}

HardTheme Homeward(int c, int level) {   // v50: one evening, one night and one morning
    HardTheme t;
    const bool late = level >= 3;
    const auto set = [&t](const char* a0, const char* a1, const char* sun, const char* angles, const char* fog, const char* range, const char* sky, const char* glow) {
        t.lines = { { "AmbientLightColor 0", a0 }, { "AmbientLightColor 1", a1 }, { "DirectionalLightColor", sun }, { "DirectionalLightAngles", angles },
                    { "FogColor", fog }, { "FogDepthRanges", range }, { "SkyColors", sky }, { "SkySunColors", glow } };
    };
    switch (c) {
    case 31:
        t.name = L"Dusk Over Town";
        t.blurb = L"The sun goes down behind the town.";
        if (!late) set("0.22 0.15 0.24\t1.45", "0.11 0.07 0.18\t1.35", "0.78 0.46 0.24\t1.15", "60.0\t-20.0", "0.16 0.08 0.07", "86  38", "1.65 0.75 0.72\t0.16 0.06 0.12", "3.6 2.0 0.9\t1.3 0.6 0.45");
        else set("0.20 0.14 0.32\t1.5", "0.09 0.06 0.24\t1.4", "0.66 0.40 0.40\t1.15", "60.0\t-14.0", "0.14 0.06 0.13", "80  36", "1.30 0.55 1.30\t0.14 0.04 0.16", "3.6 1.6 1.4\t1.0 0.4 0.8");
        break;
    case 32:
        t.name = L"Midnight Below";
        t.blurb = L"Deep blue, with only the moon for company.";
        if (level < 4) set("0.07 0.13 0.42\t1.5", "0.03 0.05 0.28\t1.4", "0.46 0.58 0.86\t1.05", "140.0\t-40.0", "0.01 0.03 0.10", "74  32", "0.22 0.32 1.60\t0.0 0.0 0.05", "1.6 2.0 3.6\t0.3 0.4 1.5");
        else set("0.09 0.16 0.44\t1.5", "0.04 0.07 0.30\t1.4", "0.54 0.62 0.84\t1.05", "140.0\t-35.0", "0.01 0.02 0.07", "95  45", "0.30 0.40 1.95\t0.0 0.0 0.08", "2.0 2.2 3.8\t0.45 0.55 1.8");
        break;
    case 33:
        t.name = L"Whiteout Ridge";
        t.blurb = L"Gray storm sky on the ridges, and clearer air above it.";
        if (level < 4) {
            set("0.16 0.19 0.26\t1.40", "0.10 0.12 0.19\t1.25", "0.52 0.54 0.58\t1.05", "100.0\t-40.0", "0.19 0.21 0.25", "74  25", "0.95 1.00 1.12\t0.32 0.34 0.40", "1.05 1.08 1.18\t0.42 0.44 0.52");
            t.lines.push_back({ "SnowFieldSampleDims", "6.5  9.5  6.5" });
        } else set("0.15 0.18 0.28\t1.42", "0.08 0.10 0.22\t1.30", "0.54 0.56 0.66\t1.05", "120.0\t-30.0", "0.14 0.16 0.22", "95  42", "0.85 0.92 1.20\t0.22 0.24 0.30", "1.9 2.0 2.5\t0.52 0.54 0.80");
        break;
    case 34:
        t.name = L"Silent Workshop";
        t.blurb = L"Northern lights over silent machines.";
        if (!late) set("0.06 0.25 0.28\t1.55", "0.16 0.06 0.30\t1.4", "0.40 0.58 0.50\t1.1", "100.0\t-40.0", "0.0 0.05 0.06", "85  40", "0.20 1.50 1.10\t0.06 0.0 0.18", "1.0 3.0 2.0\t0.8 0.2 1.8");
        else set("0.14 0.18 0.36\t1.55", "0.20 0.06 0.30\t1.4", "0.52 0.46 0.66\t1.1", "100.0\t-40.0", "0.05 0.02 0.09", "85  40", "0.70 0.70 1.80\t0.12 0.0 0.22", "2.2 1.8 3.2\t1.0 0.3 1.8");
        break;
    default:
        t.name = L"First Light";
        t.blurb = L"A dramatic gray storm sky over houses, towers and gears for the final sendoff.";
        if (level == 1) set("0.16 0.19 0.26\t1.40", "0.10 0.12 0.19\t1.25", "0.52 0.54 0.58\t1.05", "100.0\t-40.0", "0.19 0.21 0.25", "74  25", "0.95 1.00 1.12\t0.32 0.34 0.40", "1.05 1.08 1.18\t0.42 0.44 0.52");
        else if (level == 2) set("0.15 0.18 0.24\t1.38", "0.09 0.11 0.17\t1.24", "0.49 0.52 0.58\t1.05", "110.0\t-36.0", "0.16 0.18 0.22", "78  28", "0.84 0.89 1.00\t0.25 0.27 0.33", "0.98 1.02 1.12\t0.36 0.38 0.46");
        else if (level == 3) set("0.16 0.18 0.24\t1.40", "0.09 0.11 0.18\t1.26", "0.54 0.56 0.62\t1.06", "105.0\t-32.0", "0.18 0.20 0.24", "86  34", "0.96 1.00 1.10\t0.30 0.32 0.38", "1.18 1.22 1.32\t0.44 0.46 0.54");
        else set("0.18 0.20 0.25\t1.42", "0.10 0.12 0.19\t1.30", "0.62 0.63 0.66\t1.10", "90.0\t-28.0", "0.20 0.21 0.24", "96  42", "1.12 1.16 1.24\t0.36 0.38 0.42", "1.55 1.58 1.66\t0.54 0.56 0.62");
        if (level <= 2) t.lines.push_back({ "SnowFieldSampleDims", "6.5  9.5  6.5" });
        break;
    }
    return t;
}

std::string Trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

std::wstring Wide(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
    std::wstring w(size_t(n > 0 ? n : 0), L'\0');
    if (n > 0) MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), n);
    return w;
}

// The key of a level-file line, normalised ("AmbientLightColor 0"; "" for comments and blank lines).
std::string LineKey(const std::string& line) {
    std::istringstream in(line);
    std::string key;
    if (!(in >> key) || key.rfind("//", 0) == 0) return {};
    if (key == "AmbientLightColor") {
        std::string idx;
        in >> idx;
        return key + " " + idx;
    }
    return key;
}

} // namespace

HardTheme Theme(int chapter, const std::wstring& game_dir, int level) {
    HardTheme t = chapter > 30 ? Homeward(chapter, level) : BuiltIn(chapter);
    if (game_dir.empty()) return t;
    std::ifstream in(game_dir + L"\\scit-hard-themes.ini");
    if (!in) return t;
    std::string line;
    bool mine = false;
    while (std::getline(in, line)) {
        line = Trim(line);
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        if (line.front() == '[') {
            mine = line.size() > 2 && std::atoi(line.c_str() + 1) == chapter;
            continue;
        }
        const size_t eq = line.find('=');
        if (!mine || eq == std::string::npos) continue;
        const std::string key = Trim(line.substr(0, eq)), value = Trim(line.substr(eq + 1));
        if (key == "name") { t.name = Wide(value); continue; }
        if (key == "blurb") { t.blurb = Wide(value); continue; }
        auto it = std::find_if(t.lines.begin(), t.lines.end(), [&](const auto& l) { return l.first == key; });
        if (it != t.lines.end()) it->second = value;
        else t.lines.push_back({ key, value });
    }
    return t;
}

std::string ApplyTheme(const std::string& level_txt, const HardTheme& t) {
    std::string out;
    std::istringstream in(level_txt);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const std::string key = LineKey(line);
        const bool replaced = !key.empty() && std::any_of(t.lines.begin(), t.lines.end(), [&](const auto& l) { return l.first == key; });
        if (!replaced) out += line + "\r\n";
    }
    out += "\r\n// scit-hd-enhanced Hard chapter look\r\n";
    for (const auto& [key, value] : t.lines) out += key + "\t" + value + "\r\n";
    return out;
}

} // namespace scit::random
