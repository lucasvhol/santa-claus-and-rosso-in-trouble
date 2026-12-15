// See fun.hpp.
#include "gameplay/fun.hpp"

#include "audio/music_player.hpp"
#include "core/config.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/adventure_math.hpp"
#include "gameplay/coop.hpp"

#include <windows.h>

#include <algorithm>
#include <cstring>

namespace scit::gameplay::fun {
namespace {
double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) / double(f.QuadPart);
}
adv::Combo g_combo;
int g_found = -1;
bool g_on = false;
constexpr double kHide = 0.35;
} // namespace

void Frame(const core::ModConfig& c, bool inLevel, int found) {
    const bool together = coop::Active() && coop::TeamNow().rules.team && coop::TeamNow().rules.combo;   // v18: both players' presents count
    g_on = (c.present_combo || together) && inLevel;
    if (!g_on) { g_found = -1; g_combo = {}; return; }
    const int got = g_found >= 0 ? found - g_found : 0;   // fewer: a respawn or a new level
    g_found = found;
    if (got < 0) g_combo = {};
    if (got <= 0) return;
    g_combo.Add(std::min(got, 3), Now());
    if (g_combo.count < 2) return;
    game::Vec3 feet{};
    if (!game::GetPos(feet)) return;
    const int n = g_combo.count;
    game::SpawnPresentSparkle({ feet.x, feet.y + 1.2f, feet.z }, n >= 10 ? 2 : n >= 5 ? 1 : 0);
    audio::music::ArmPitch(adv::ComboPitch(n));
    game::PlaySound("Present_Collected", &feet, 0.7f);
    const bool pitched = audio::music::DisarmPitch();
    static bool logged = false;
    if (!logged) {
        logged = true;
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "fun", "present combo: the jingle %s", pitched ? "climbs" : "keeps its pitch");
    }
}

View Get() {
    static const bool preview = [] {
        char buf[32]{};
        return GetEnvironmentVariableA("SCIT_UI_PREVIEW", buf, sizeof buf) && strstr(buf, "combo");
    }();
    if (preview) return { true, 10, adv::ComboCall(10), 0.5f, 1.f };
    View v;
    if (!g_on || g_combo.count < 2) return v;
    const double age = Now() - g_combo.last;
    if (age > adv::kComboWindow) return v;
    v.show = true;
    v.count = g_combo.count;
    v.call = adv::ComboCall(v.count);
    v.age = float(age);
    v.fade = float(std::min(1.0, (adv::kComboWindow - age) / kHide));
    return v;
}

} // namespace scit::gameplay::fun
