#include "core/presets.hpp"

#include <cmath>

namespace scit::core::presets {
namespace {

struct Style {
    const wchar_t* name;
    const wchar_t* blurb;
    // assists
    float speed; int bufferMs; int coyoteMs; float air; bool lives;
    // camera
    float fov, dist, height, smooth;
    // Santa (v21: the numbers of ModConfig::santa_dash / santa_ledge / santa_sack)
    bool anims, analog; int dash, ledge, sack;
    bool stomp; int finder; bool travel;   // finder: 0 off, 1 hidden first, 2 nearest
    // extra moves
    int hop; bool wall, pound, superBounce, glide; int lowGravity; bool slide, wallRun;
    bool pit;   // v17.1 pit rescue
};

const Style kStyles[] = {
    //  speed  buf  coy  air   lives  fov   dist  hgt  smooth  anims  3D    dash ledge sack  stomp fnd trav   hop wall  pound  super  glide lowg slide  wrun   pit
    { L"Classic", L"The original game, 1:1",
        1.00f,   0,   0, 1.00f, false, 100.f, 1.0f, 1.f, 0.00f, false, false, 0, 0, 0,   false, 0, false,  0, false, false, false, false, 0, false, false, false },
    { L"Classic + looks", L"Plays exactly like the original, with the new animations",
        1.00f,   0,   0, 1.00f, false, 100.f, 1.0f, 1.f, 0.00f, true,  false, 0, 0, 0,   false, 0, false,  0, false, false, false, false, 0, false, false, false },
    { L"Classic + 3D", L"The original game with the new animations and 3D movement",
        1.00f,   0,   0, 1.00f, false, 100.f, 1.0f, 1.f, 0.00f, true,  true,  0, 0, 0,   false, 0, false,  0, false, false, false, false, 0, false, false, false },
    { L"Recommended", L"Forgiving jumps, a long dash, bounce kills and the gift finder",
        1.15f, 120, 150, 1.25f, false, 100.f, 1.0f, 1.f, 0.33f, true,  true,  2, 0, 0,   true,  1, true,   0, false, false, false, false, 0, false, false, false },
    { L"Speedrunner", L"Bunny hops, wall runs, slides and a long dash",
        1.30f, 160, 200, 1.50f, false, 110.f, 1.1f, 1.f, 0.33f, true,  true,  2, 0, 0,   false, 0, true,   2, true,  false, false, false, 0, true,  true,  false },
    { L"Adventurer", L"Short dash + sprint, every ledge move, wide sack swings, pit rescue",
        1.15f, 120, 150, 1.25f, false, 100.f, 1.0f, 1.f, 0.33f, true,  true,  1, 2, 2,   true,  1, true,   0, false, true,  false, false, 0, false, false, true },
};
constexpr int kCount = int(sizeof kStyles / sizeof kStyles[0]);

bool Eq(float a, float b) { return std::fabs(a - b) < 0.005f; }

} // namespace

int Fight(int i) { return i == kAdventure ? 2 : 1; }   // v24: Fierce

// v37: the creatures' numbers at once: 0 as they come, 1 hard, 2 brutal.
void SetCreatureLevel(ModConfig& c, int l) {
    static constexpr float speed[] = { 1.f, 1.25f, 1.5f };
    static constexpr int attackers[] = { 1, 2, 0 };   // 0 = all
    l = l < 0 ? 0 : l > 2 ? 2 : l;
    c.creature_fight = l ? 2 : Fight(Base(c));
    c.creature_speed = speed[l];
    c.creature_attackers = attackers[l];
    c.creature_tough = l == 2 ? 1 : 0;
    c.creature_knock = c.creature_quick = c.creature_rush = l;
    c.creature_damage = l == 2 ? 2 : 1;
}
int CreatureLevel(const ModConfig& c) {
    for (int l = 0; l < 3; ++l) {
        ModConfig x = c;
        SetCreatureLevel(x, l);
        if ((l == 0 || c.creature_fight == 2) && Eq(x.creature_speed, c.creature_speed) && x.creature_attackers == c.creature_attackers && x.creature_tough == c.creature_tough &&
            x.creature_knock == c.creature_knock && x.creature_quick == c.creature_quick && x.creature_rush == c.creature_rush && x.creature_damage == c.creature_damage) return l;
    }
    return -1;
}

static bool FightsHere(const ModConfig& c) { return c.creature_fight != 0 && (c.creature_where == 1 || c.game_mode == 4); }
void SetDifficulty(ModConfig& c, int d) {
    SetCreatureLevel(c, d - 1);
    if (d <= 0) {
        if (c.game_mode == 4) c.creature_fight = 0;
        else c.creature_where = 0;           // Adventure keeps its own
        return;
    }
    if (c.creature_fight == 0) c.creature_fight = 1;
    if (c.game_mode != 4) c.creature_where = 1;
}
int Difficulty(const ModConfig& c) {
    const int l = CreatureLevel(c);
    return FightsHere(c) ? (l < 0 ? -1 : l + 1) : l == 0 ? 0 : -1;
}

int Count() { return kCount; }
const wchar_t* Name(int i) { return i >= 0 && i < kCount ? kStyles[i].name : L"Custom"; }
const wchar_t* Blurb(int i) { return i >= 0 && i < kCount ? kStyles[i].blurb : L"Your own mix"; }

std::string FileName(int i) {
    std::string s;
    for (const wchar_t* p = Name(i); *p; ++p) s += char(*p);   // plain ASCII names
    return s;
}
int Find(const std::string& fileName) {
    for (int i = 0; i < kCount; ++i) if (FileName(i) == fileName) return i;
    return fileName == "Classic +" ? kClassicPlus : fileName == "Adventure" ? kAdventure : -1;   // their names before v33
}

void Apply(ModConfig& c, int i) {
    if (i < 0 || i >= kCount) return;
    const Style& s = kStyles[i];
    c.preset = FileName(i);
    c.santa_speed = s.speed;
    c.jump_buffering = s.bufferMs > 0;
    if (s.bufferMs > 0) c.jump_buffer_ms = s.bufferMs;
    c.coyote_time_override = s.coyoteMs > 0;
    if (s.coyoteMs > 0) c.coyote_time_ms = s.coyoteMs;
    c.air_control_scale = s.air;
    c.infinite_lives = s.lives;
    c.fov_degrees = s.fov;
    c.camera_distance = s.dist;
    c.camera_height = s.height;
    c.camera_smoothing = s.smooth;
    c.santa_anims = s.anims ? 1 : 0;
    c.feet_ground = i != 0;   // v22.1
    c.free_move = s.analog;
    c.key_strafe = false;
    c.santa_dash = s.dash;
    c.santa_dash_style = 0;
    c.santa_ledge = s.ledge;
    c.santa_sack = s.sack;
    c.stomp_kills = s.stomp;
    c.gift_finder = s.finder > 0;
    c.gift_finder_mode = s.finder == 2 ? 1 : 0;
    c.checkpoint_travel = s.travel;
    c.pit_rescue = s.pit;
    c.exp_bunny_hop = s.hop;
    c.exp_wall_jump = s.wall;
    c.exp_ground_pound = s.pound;
    c.exp_super_bounce = s.superBounce;
    c.exp_glide = s.glide;
    c.exp_low_gravity = s.lowGravity;
    c.exp_slide = s.slide;
    c.exp_wall_run = s.wallRun;
    c.creature_fight = Fight(i);
    c.creature_reach = 3;
    c.creature_where = 0;   // v20: their own behaviour outside the Adventure mode
    c.creature_speed = 1.f;
    c.creature_sight = c.creature_attackers = 1;
    c.creature_tough = 0;
    c.creature_knock = c.creature_quick = c.creature_rush = 0;
    c.creature_damage = 1;
    c.ranks = i > kClassicPlus;   // v37: the original game has none
    if (i <= kClassicPlus) {   // the original game in everything else too
        c.music_source = 0;
        c.suit_colour = 0;
        if (i == 0) c.chapter_tone = false;   // v29: Classic is the original look too; the others leave it. Not a difference: older files and new ones start with Own
        c.present_combo = false;
        c.coop_style = 0;      // v18: Standard co-op
    }
    if (i == 0) c.game_mode = 0;   // Present Hunt: the game's own goal
}

std::vector<const wchar_t*> Differences(const ModConfig& c, int i) {
    std::vector<const wchar_t*> d;
    if (i < 0 || i >= kCount) return d;
    const Style& s = kStyles[i];
    const auto is = [&d](bool same, const wchar_t* what) { if (!same) d.push_back(what); };
    is(c.santa_anims == (s.anims ? 1 : 0), L"Animations");
    is(c.feet_ground == (i != 0), L"Feet on the ground");
    is(c.free_move == s.analog && (c.free_move || !c.key_strafe), L"Movement");
    is(Eq(c.santa_speed, s.speed), L"Speed");
    is(c.santa_dash == s.dash, L"Dash");
    is(c.santa_dash == 0 || c.santa_dash_style == 0, L"Dash style");
    is(c.santa_ledge == s.ledge, L"Ledges");
    is(c.santa_sack == s.sack, L"Sack");
    is(c.exp_bunny_hop == s.hop && c.exp_wall_jump == s.wall && c.exp_ground_pound == s.pound && c.exp_super_bounce == s.superBounce &&
       c.exp_glide == s.glide && c.exp_low_gravity == s.lowGravity && c.exp_slide == s.slide && c.exp_wall_run == s.wallRun, L"Extra moves");
    is(c.stomp_kills == s.stomp, L"Bounce kills");
    is(c.creature_fight == Fight(i) && c.creature_reach == 3 && c.creature_where == 0 && Eq(c.creature_speed, 1.f) && c.creature_sight == 1 && c.creature_attackers == 1 && c.creature_tough == 0 &&
       c.creature_knock == 0 && c.creature_quick == 0 && c.creature_rush == 0 && c.creature_damage == 1, L"Creatures");
    is(c.ranks == (i > kClassicPlus), L"Ranks");
    is(c.gift_finder == (s.finder > 0) && (s.finder == 0 || c.gift_finder_mode == (s.finder == 2 ? 1 : 0)), L"Gift finder");
    is(c.checkpoint_travel == s.travel, L"Checkpoint travel");
    is(c.pit_rescue == s.pit, L"Pit rescue");
    is(c.jump_buffering == (s.bufferMs > 0) && (s.bufferMs == 0 || c.jump_buffer_ms == s.bufferMs), L"Jump buffer");
    is(c.coyote_time_override == (s.coyoteMs > 0) && (s.coyoteMs == 0 || c.coyote_time_ms == s.coyoteMs), L"Ledge jump time");
    is(Eq(c.air_control_scale, s.air), L"Air control");
    is(c.infinite_lives == s.lives, L"Infinite lives");
    is(Eq(c.fov_degrees, s.fov) && Eq(c.camera_distance, s.dist) && Eq(c.camera_height, s.height) && Eq(c.camera_smoothing, s.smooth), L"Camera");
    if (i <= kClassicPlus) {
        is(c.suit_colour == 0, L"Suit colour");
        is(!c.present_combo, L"Present combo");
        is(c.coop_style == 0, L"Co-op style");
    }
    return d;
}

int Detect(const ModConfig& c) {
    for (int i = 0; i < kCount; ++i) if (Differences(c, i).empty()) return i;
    return -1;
}
int Nearest(const ModConfig& c) {
    int best = 0;
    size_t least = ~size_t(0);
    for (int i = 0; i < kCount; ++i) {
        const size_t n = Differences(c, i).size();
        if (n < least) { least = n; best = i; }
    }
    return best;
}
int Base(const ModConfig& c) {
    const int exact = Detect(c);
    if (exact >= 0) return exact;
    const int picked = Find(c.preset);
    return picked >= 0 ? picked : Nearest(c);
}


void CopyStyle(ModConfig& to, const ModConfig& from) {
    to.preset = from.preset;
    to.santa_speed = from.santa_speed;
    to.jump_buffering = from.jump_buffering; to.jump_buffer_ms = from.jump_buffer_ms;
    to.coyote_time_override = from.coyote_time_override; to.coyote_time_ms = from.coyote_time_ms;
    to.air_control_scale = from.air_control_scale;
    to.infinite_lives = from.infinite_lives;
    to.fov_degrees = from.fov_degrees;
    to.camera_distance = from.camera_distance; to.camera_height = from.camera_height; to.camera_smoothing = from.camera_smoothing;
    to.santa_anims = from.santa_anims; to.feet_ground = from.feet_ground;
    to.free_move = from.free_move;
    to.key_strafe = from.key_strafe;
    to.santa_dash = from.santa_dash; to.santa_dash_style = from.santa_dash_style;
    to.santa_ledge = from.santa_ledge; to.santa_sack = from.santa_sack;
    to.stomp_kills = from.stomp_kills;
    to.gift_finder = from.gift_finder; to.gift_finder_mode = from.gift_finder_mode;
    to.checkpoint_travel = from.checkpoint_travel; to.pit_rescue = from.pit_rescue;
    to.exp_bunny_hop = from.exp_bunny_hop; to.exp_wall_jump = from.exp_wall_jump; to.exp_ground_pound = from.exp_ground_pound;
    to.exp_super_bounce = from.exp_super_bounce; to.exp_glide = from.exp_glide; to.exp_low_gravity = from.exp_low_gravity;
    to.exp_slide = from.exp_slide; to.exp_wall_run = from.exp_wall_run;
    to.creature_fight = from.creature_fight; to.creature_reach = from.creature_reach; to.creature_where = from.creature_where;
    to.creature_speed = from.creature_speed; to.creature_sight = from.creature_sight; to.creature_attackers = from.creature_attackers;
    to.creature_tough = from.creature_tough;
    to.creature_knock = from.creature_knock; to.creature_quick = from.creature_quick; to.creature_damage = from.creature_damage;
    to.creature_rush = from.creature_rush;
    to.ranks = from.ranks;
    to.game_mode = from.game_mode;
    to.suit_colour = from.suit_colour; to.present_combo = from.present_combo;
    to.music_source = from.music_source; to.chapter_tone = from.chapter_tone; to.coop_style = from.coop_style;
}

bool Changed(const ModConfig& c) { return !Differences(c, Base(c)).empty(); }

// Presets are resets: every gameplay and camera setting is set, so Classic is exactly the original game.
// HUD items, the restart key, display, controls and audio are left alone.
// Stepping through the list passes Classic, which also resets the mode, the suit, the soundtrack and the co-op style:
// those come back on the next step (until the menu is closed, and unless they were changed meanwhile).
void Chooser::Begin(const ModConfig& c, const ModConfig* file) {
    before_ = c;
    if (file && Changed(*file)) { mine = *file; has = true; }
    Keep(c);
}
void Chooser::Keep(const ModConfig& c) { if (Changed(c)) { mine = c; has = true; } }
void Chooser::Pick(ModConfig& c, int i) {
    Keep(c);
    const int was = Base(c);
    if (was > kClassicPlus) before_ = c;
    else {
        if (c.game_mode) before_.game_mode = c.game_mode;
        if (c.suit_colour) before_.suit_colour = c.suit_colour;
        if (was != 0 || c.chapter_tone) before_.chapter_tone = c.chapter_tone;   // Classic turns it off by itself
        if (c.present_combo) before_.present_combo = true;
        if (c.music_source) before_.music_source = c.music_source;
        if (c.coop_style) before_.coop_style = c.coop_style;
    }
    if (i >= kCount) { if (has) CopyStyle(c, mine); return; }
    Apply(c, i);
    if (i > 0) { c.game_mode = before_.game_mode; c.chapter_tone = before_.chapter_tone; }
    if (i > kClassicPlus) {
        c.suit_colour = before_.suit_colour;
        c.present_combo = before_.present_combo;
        c.music_source = before_.music_source;
        c.coop_style = before_.coop_style;
    }
}
void Chooser::Step(ModConfig& c, int dir) {
    Keep(c);
    const int n = kCount + (has ? 1 : 0), at = Changed(c) ? kCount : Base(c);
    Pick(c, ((at + dir) % n + n) % n);
}

void NormalizeMasters(ModConfig& c) {
    c.gameplay_enabled = c.jump_buffering || c.coyote_time_override || std::fabs(c.air_control_scale - 1.f) > 0.01f ||
                         std::fabs(c.santa_speed - 1.f) > 0.01f || c.present_tracker || c.quick_restart_enabled ||
                         c.stomp_kills || c.gift_finder || c.checkpoint_travel || c.free_move || c.key_strafe ||
                         c.pit_rescue || c.practice_mode || c.infinite_lives || c.AnyMove();
    c.camera_enabled = std::fabs(c.fov_degrees - 100.f) > 0.1f || std::fabs(c.camera_distance - 1.f) > 0.01f ||
                       std::fabs(c.camera_height - 1.f) > 0.01f || c.camera_smoothing > 0.01f;
    c.controls_enabled = std::fabs(c.left_stick_deadzone - 0.15f) > 0.001f || std::fabs(c.right_stick_deadzone - 0.15f) > 0.001f ||
                         std::fabs(c.right_stick_sensitivity - 1.f) > 0.01f || c.invert_camera_x || c.invert_camera_y ||
                         std::fabs(c.mouse_sensitivity - 1.f) > 0.01f || std::fabs(c.rumble_scale - 1.f) > 0.01f ||
                         !c.key_remaps.empty() || !c.gamepad_button_remaps.empty();
}

} // namespace scit::core::presets
