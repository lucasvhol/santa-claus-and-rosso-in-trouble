// See ghost.hpp.
#include "gameplay/ghost.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"

#include <Windows.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <sstream>

namespace scit::gameplay::ghost {
namespace {

void Log(const char* fmt, const char* a = "", double b = 0) {
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "ghost", fmt, a, b);
}

std::wstring Dir() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring d = exe;
    return d.substr(0, d.find_last_of(L"\\/")) + L"\\scit-ghosts";
}
std::wstring PathOf(const std::string& key) { return Dir() + L"\\" + std::wstring(key.begin(), key.end()) + L".ghost"; }

std::string g_key;
Track g_best;          // the ghost shown
Track g_rec;           // this run
bool g_race = false, g_running = false;
double g_time = 0.0;
game::Vec3 g_feet{};

template <class T> void Put(std::string& s, T v) { s.append(reinterpret_cast<const char*>(&v), sizeof v); }
template <class T> bool Get(const std::string& s, size_t& p, T& v) {
    if (p + sizeof v > s.size()) return false;
    memcpy(&v, s.data() + p, sizeof v);
    p += sizeof v;
    return true;
}

} // namespace

bool Track::At(double t, game::Vec3& out) const {
    const size_t n = Count();
    if (!n) return false;
    const double f = std::clamp(t / kInterval, 0.0, double(n - 1));
    const size_t i = size_t(f);
    const size_t j = std::min(i + 1, n - 1);
    const float u = float(f - double(i));
    out.x = xyz[i * 3] + (xyz[j * 3] - xyz[i * 3]) * u;
    out.y = xyz[i * 3 + 1] + (xyz[j * 3 + 1] - xyz[i * 3 + 1]) * u;
    out.z = xyz[i * 3 + 2] + (xyz[j * 3 + 2] - xyz[i * 3 + 2]) * u;
    return true;
}

std::string Encode(const Track& t) {
    std::string s("SCGH", 4);
    Put<uint32_t>(s, 1);
    Put<float>(s, kInterval);
    Put<uint32_t>(s, uint32_t(t.Count()));
    for (float f : t.xyz) Put(s, f);
    return s;
}

bool Decode(const std::string& data, Track& t) {
    t = Track{};
    size_t p = 4;
    uint32_t version = 0, count = 0;
    float interval = 0;
    if (data.size() < 16 || data.compare(0, 4, "SCGH") != 0 || !Get(data, p, version) || version != 1 || !Get(data, p, interval) ||
        std::fabs(interval - kInterval) > 1e-6f || !Get(data, p, count) || count > 20u * 60u * 60u || data.size() - p != size_t(count) * 12)
        return false;
    t.xyz.resize(size_t(count) * 3);
    memcpy(t.xyz.data(), data.data() + p, t.xyz.size() * sizeof(float));
    for (float f : t.xyz) if (!std::isfinite(f)) { t = Track{}; return false; }
    return true;
}

void Begin(const std::string& key, bool race) {
    g_key = key;
    g_race = race;
    g_rec = Track{};
    g_best = Track{};
    g_running = true;
    g_time = 0.0;
    if (!race) return;
    std::ifstream in(PathOf(key), std::ios::binary);
    if (!in) return;
    std::stringstream ss;
    ss << in.rdbuf();
    if (Decode(ss.str(), g_best)) Log("racing the best run of %s (%.1f s)", key.c_str(), g_best.Duration());
}

void Sample(double time, const game::Vec3& feet) {
    if (!g_running) return;
    g_time = time;
    g_feet = feet;
    // Every sample time passed since the last one gets this position (frames are longer than 0.05 s at
    // times; the track stays on its fixed clock).
    while (double(g_rec.Count()) * kInterval <= time && g_rec.Count() < 20u * 60u * 60u) {
        g_rec.xyz.push_back(feet.x);
        g_rec.xyz.push_back(feet.y);
        g_rec.xyz.push_back(feet.z);
    }
}

void End(bool better, bool firstOk) {
    if (!g_running) return;
    g_running = false;
    if (g_rec.Count() < 2 || g_key.empty()) return;
    const std::wstring path = PathOf(g_key), tmp = path + L".tmp";
    if (!better && !(firstOk && GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)) return;
    CreateDirectoryW(Dir().c_str(), nullptr);
    const std::string data = Encode(g_rec);
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out.write(data.data(), std::streamsize(data.size()));
    }
    if (MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) Log("this run is the new ghost of %s (%.1f s)", g_key.c_str(), g_rec.Duration());
}

void Clear() {
    g_running = false;
    g_race = false;
    g_best = Track{};
    g_key.clear();
}

View Get() {
    View v;
    if (!g_race || !g_best.Count() || !g_running) return v;
    game::Vec3 p{};
    if (!g_best.At(g_time, p)) return v;
    v.show = true;
    v.x = p.x; v.y = p.y; v.z = p.z;
    v.finished = g_time > g_best.Duration();
    // Lead: when the ghost passed nearest to where Santa is now, against the clock.
    double bestD = 1e30, when = g_time;
    for (size_t i = 0; i < g_best.Count(); ++i) {
        const float dx = g_best.xyz[i * 3] - g_feet.x, dy = g_best.xyz[i * 3 + 1] - g_feet.y, dz = g_best.xyz[i * 3 + 2] - g_feet.z;
        const double d = double(dx) * dx + double(dy) * dy + double(dz) * dz;
        if (d < bestD) { bestD = d; when = double(i) * kInterval; }
    }
    v.lead = g_time - when;
    return v;
}

} // namespace scit::gameplay::ghost
