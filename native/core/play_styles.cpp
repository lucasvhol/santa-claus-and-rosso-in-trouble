// See play_styles.hpp.
#include "core/play_styles.hpp"
#include "core/presets.hpp"

#include <algorithm>
#include <cwchar>

namespace scit::core::styles {
namespace {

const Play kPlays[] = {
    { L"Original", L"The original game, 1:1. Nothing of the mod changes how it plays.", 0, 0 },
    { L"Original + new look", L"Plays exactly like the original, with Santa's new animations.", presets::kClassicAnims, 0 },
    { L"Original + 3D", L"The original game with the new animations, and Santa runs where the stick points.", presets::kClassicPlus, 0 },
    { L"Recommended", L"The original goal, made smoother: easier jumps, a long dash and the gift finder.", 3, 0 },
    { L"Adventure", L"Hearts, lock-on and creatures that fight back. Every ledge move, the sack and pit rescue.", presets::kAdventure, 4 },
    { L"Time Attack", L"To the exit as fast as you can: bunny hops, wall runs, slides and a long dash.", presets::kSpeedrunner, 3 },
    { L"Nightmare", L"Experimental and very hard: fast creatures hunt Santa. Dodge and parry.", presets::kAdventure, 5 },
};
constexpr int kCount = int(sizeof kPlays / sizeof kPlays[0]);

// What differs from style i, by menu name; nothing = it is that style.
std::vector<const wchar_t*> Other(const ModConfig& c, int i) {
    const Play& p = kPlays[i];
    ModConfig x = c;
    if (i > 1 && presets::Difficulty(c) >= 0) {
        presets::SetCreatureLevel(x, 0);
        x.creature_fight = presets::Fight(p.preset);
        x.creature_where = 0;
    }
    auto d = presets::Differences(x, p.preset);
    if (i > 1) d.erase(std::remove_if(d.begin(), d.end(), [](const wchar_t* w) { return !std::wcscmp(w, L"Animations"); }), d.end());
    if (c.game_mode != p.mode) d.push_back(L"Game mode");
    return d;
}

void SetMode(ModConfig& c, int mode) {   // the difficulty goes along: it is kept in another place in Adventure
    if (c.game_mode == mode) return;
    const int d = presets::Difficulty(c);
    c.game_mode = mode;
    if (mode != 5 && d >= 0) presets::SetDifficulty(c, mode == 4 ? std::max(1, d) : d);
}
void SetMoves(ModConfig& c, int dash, int ledge, int sack, bool stomp, bool pound, bool all) {
    c.santa_dash = dash;
    if (dash) c.santa_dash_style = 0;
    c.santa_ledge = ledge;
    c.santa_sack = sack;
    c.stomp_kills = stomp;
    c.exp_ground_pound = pound;
    c.exp_bunny_hop = all ? 1 : 0;
    c.exp_wall_jump = c.exp_wall_run = c.exp_slide = c.exp_glide = c.exp_super_bounce = all;
    c.exp_low_gravity = 0;
}
void SetHelp(ModConfig& c, int level) {   // 1 as in Recommended, 2 as in Adventure
    c.gift_finder = c.checkpoint_travel = c.jump_buffering = c.coyote_time_override = level > 0;
    c.air_control_scale = level > 0 ? 1.25f : 1.f;
    if (level > 0) {
        c.gift_finder_mode = level == 3 ? 1 : 0;
        c.jump_buffer_ms = level == 3 ? 200 : 120;
        c.coyote_time_ms = level == 3 ? 250 : 150;
    }
    c.pit_rescue = level >= 2;
    c.infinite_lives = level == 3;
}

} // namespace

int Count() { return kCount; }
const Play& At(int i) { return kPlays[std::clamp(i, 0, kCount - 1)]; }
int Now(const ModConfig& c) {
    for (int i = 0; i < kCount; ++i) if (Other(c, i).empty()) return i;
    return -1;
}
std::wstring NameNow(const ModConfig& c) { const int i = Now(c); return i < 0 ? L"My settings" : kPlays[i].name; }
std::wstring About(const ModConfig& c) {
    const int now = Now(c);
    if (now >= 0) return kPlays[now].blurb;
    const auto d = presets::Differences(c, presets::Base(c));
    std::wstring s = std::wstring(L"Your own mix, from ") + presets::Name(presets::Base(c));
    for (size_t i = 0; i < d.size() && i < 3; ++i) s += (i ? L", " : L" with other ") + std::wstring(d[i]);
    if (d.size() > 3) s += L" and " + std::to_wstring(d.size() - 3) + L" more";
    return s + L".";
}

void Chooser::Begin(const ModConfig& c, const ModConfig* file) {
    before_ = c;
    if (file && Now(*file) < 0) { mine = *file; has = true; }
    Keep(c);
}
void Chooser::Keep(const ModConfig& c) { if (Now(c) < 0) { mine = c; has = true; } }
// The Original styles also reset the suit, the present combo and the co-op style, and the first one the chapter colours: those come back
// with the next style that has them. Sound, screen and controls are never touched.
void Chooser::Pick(ModConfig& c, int i) {
    Keep(c);
    const int was = presets::Base(c), music = c.music_source;
    if (was > presets::kClassicPlus) before_ = c;
    else {
        if (c.suit_colour) before_.suit_colour = c.suit_colour;
        if (was != 0 || c.chapter_tone) before_.chapter_tone = c.chapter_tone;
        if (c.present_combo) before_.present_combo = true;
        if (c.coop_style) before_.coop_style = c.coop_style;
    }
    if (i >= kCount) {
        if (has) presets::CopyStyle(c, mine);
    } else {
        const Play& p = At(i);
        presets::Apply(c, p.preset);
        c.game_mode = p.mode;
        if (p.preset > 0) c.chapter_tone = before_.chapter_tone;
        if (p.preset > presets::kClassicPlus) {
            c.suit_colour = before_.suit_colour;
            c.present_combo = before_.present_combo;
            c.coop_style = before_.coop_style;
        }
    }
    c.music_source = music;
}

Question Ask(int i, const ModConfig& now) {
    switch (i) {
    case 0: return { L"What is the goal?", {
        { L"Presents", L"As in the original game: collect the presents and reach the exit.", [](ModConfig& c) { SetMode(c, 0); } },
        { L"Adventure", L"Hearts, lock-on and creatures that fight back. Find the heart pieces.", [](ModConfig& c) { SetMode(c, 4); } },
        { L"Time Attack", L"Reach the exit as fast as you can. Ranks from D to S.", [](ModConfig& c) { SetMode(c, 3); } },
        { L"Nightmare", L"Experimental and very hard: fast creatures hunt Santa.", [](ModConfig& c) { SetMode(c, 5); } } } };
    case 1: return { L"How does Santa move?", {
        { L"As in the original", L"Left and right turn Santa, up runs.", [](ModConfig& c) { c.free_move = c.key_strafe = false; } },
        { L"3D analog", L"Santa runs where the stick points, at any angle and speed.", [](ModConfig& c) { c.free_move = true; c.key_strafe = false; } },
        { L"A/D sidestep", L"For mouse and keyboard: A and D step sideways, the mouse turns Santa.", [](ModConfig& c) { c.free_move = false; c.key_strafe = true; } } } };
    case 2: return { L"Which moves does he have?", {
        { L"The original ones", now.game_mode == 5 ? L"Run and double jump. Nightmare itself adds the sack and a short dash." : L"Run and double jump, nothing else.",
          [](ModConfig& c) { SetMoves(c, 0, 0, 0, false, false, false); } },
        { L"Dash and bounce", L"Also: a long dash (RB / Shift), and jumping on creatures defeats them.", [](ModConfig& c) { SetMoves(c, 2, 0, 0, true, false, false); } },
        { L"Adventure moves", L"Also: ledge climbing, sack swings (X / F) and the ground pound (B / Ctrl).", [](ModConfig& c) { SetMoves(c, 1, 2, 2, true, true, false); } },
        { L"Every move", L"Also: wall jumps and runs, bunny hops, belly slides, gliding and super bounces.", [](ModConfig& c) { SetMoves(c, 1, 2, 2, true, true, true); } } } };
    case 3:
        if (Nightmare(now)) return { L"What does a hit cost?", {
            { L"One heart", L"Creatures take one heart a hit.", [](ModConfig& c) { c.nightmare_hit = 0; } },
            { L"Two hearts", L"Creatures take two hearts a hit.", [](ModConfig& c) { c.nightmare_hit = 1; } },
            { L"Everything", L"True Nightmare: the first hit of a creature is the last.", [](ModConfig& c) { c.nightmare_hit = 2; } } } };
        return { L"How are the creatures?", {
            { L"Calm", L"They keep to their own paths, as in the original game.", [](ModConfig& c) { presets::SetDifficulty(c, 0); } },
            { L"Normal", L"They notice Santa, chase him and strike after a warning.", [](ModConfig& c) { presets::SetDifficulty(c, 1); } },
            { L"Hard", L"Faster and fiercer, two at once. They rush at Santa and can throw him off a ledge.", [](ModConfig& c) { presets::SetDifficulty(c, 2); } },
            { L"Brutal", L"All at once, hardly a warning, and they throw Santa far.", [](ModConfig& c) { presets::SetDifficulty(c, 3); } } } };
    default: return { L"How much help?", {
        { L"None", L"As in the original game.", [](ModConfig& c) { SetHelp(c, 0); } },
        { L"A little", L"Easier jumps, the gift finder (LB / Tab) and travel between checkpoints.", [](ModConfig& c) { SetHelp(c, 1); } },
        { L"More", L"Also: falling into a pit puts Santa back on the last safe ground.", [](ModConfig& c) { SetHelp(c, 2); } },
        { L"All of it", L"Also: infinite lives, even easier jumps, and the finder shows the nearest present.", [](ModConfig& c) { SetHelp(c, 3); } } } };
    }
}
int Answered(const Question& q, const ModConfig& c) {
    const std::string now = SerializeConfigToml(c);
    for (size_t i = 0; i < q.answers.size(); ++i) {
        ModConfig x = c;
        q.answers[i].set(x);
        if (SerializeConfigToml(x) == now) return int(i);
    }
    return -1;
}

} // namespace scit::core::styles
