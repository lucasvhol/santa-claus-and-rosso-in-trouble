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
        t.blurb = L"Thick snow and white fog: you see less of what is ahead.";
        t.lines = {
            { "AmbientLightColor 0", "0.22 0.26 0.36\t1.6" },
            { "AmbientLightColor 1", "0.16 0.18 0.26\t1.4" },
            { "DirectionalLightColor", "0.42 0.44 0.48\t0.9" },
            { "FogColor", "0.50 0.55 0.62" },
            { "FogDepthRanges", "52  14" },
            { "SkyColors", "1.10 1.20 1.50\t0.45 0.50 0.60" },
            { "SkySunColors", "1.0 1.0 1.2\t0.6 0.6 0.8" },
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

HardTheme Theme(int chapter, const std::wstring& game_dir) {
    HardTheme t = BuiltIn(chapter);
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
