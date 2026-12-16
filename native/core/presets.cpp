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
    // moves
    bool dash, stomp; int finder; bool travel;   // finder: 0 off, 1 hidden first, 2 nearest
    // experimental
    int hop; bool wall, pound, superBounce, glide; int lowGravity; bool ledge, slide, wallRun, sack;
    bool pit;   // v17.1 pit rescue
};

//                     speed  buf  coy  air   lives  fov   dist  hgt  smooth dash  stomp fnd trav  hop wall  pound super glide lowg ledge slide wrun sack  pit
const Style kStyles[] = {
    { L"Classic", L"The original game, 1:1",
                       1.00f,   0,   0, 1.00f, false, 100.f, 1.0f, 1.f, 0.00f, false, false, 0, false, 0, false, false, false, false, 0, false, false, false, false, false },
    { L"Recommended", L"Forgiving jumps, dash, finder",
                       1.15f, 120, 150, 1.25f, false, 100.f, 1.0f, 1.f, 0.33f, true,  true,  1, true,  0, false, false, false, false, 0, false, false, false, false, false },
    { L"Turbo", L"Recommended, faster, wider view",
                       1.30f, 160, 200, 1.25f, false, 110.f, 1.1f, 1.f, 0.33f, true,  true,  1, true,  0, false, false, false, false, 0, false, false, false, false, false },
    { L"Explorer", L"Relaxed: lives, glide, ledges",
                       1.00f, 200, 250, 1.50f, true,  100.f, 1.0f, 1.f, 0.66f, false, false, 1, true,  0, false, false, false, true,  0, true,  false, false, false, true },
    { L"Acrobat", L"Wall jumps, ledges, pound, sack",
                       1.00f, 120, 150, 1.25f, false, 100.f, 1.0f, 1.f, 0.33f, false, true,  0, false, 0, true,  true,  true,  false, 0, true,  true,  false, true, false },
    { L"Speedrunner", L"Hops, wall runs, slides, dash",
                       1.30f, 160, 200, 1.50f, false, 110.f, 1.1f, 1.f, 0.33f, true,  false, 0, true,  2, true,  false, false, false, 0, false, true,  true, false, false },
    { L"Moon", L"Low gravity, glide, super bounce",
                       1.00f, 120, 150, 1.50f, true,  100.f, 1.0f, 1.f, 0.33f, false, true,  1, false, 0, false, false, true,  true,  1, false, false, false, false, true },
    { L"Adventure", L"Dash, ledges, pound, pit rescue",
                       1.15f, 120, 150, 1.25f, false, 100.f, 1.0f, 1.f, 0.33f, true,  true,  1, true,  0, false, true,  false, false, 0, true,  false, false, false, true },
};
constexpr int kCount = int(sizeof kStyles / sizeof kStyles[0]);

bool Eq(float a, float b) { return std::fabs(a - b) < 0.005f; }

} // namespace

int Count() { return kCount; }
const wchar_t* Name(int i) { return i >= 0 && i < kCount ? kStyles[i].name : L"Custom"; }
const wchar_t* Blurb(int i) { return i >= 0 && i < kCount ? kStyles[i].blurb : L"Your own mix"; }

void Apply(ModConfig& c, int i) {
    if (i < 0 || i >= kCount) return;
    const Style& s = kStyles[i];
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
    c.dash_enabled = s.dash;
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
    c.exp_ledge_grab = s.ledge;
    c.exp_slide = s.slide;
    c.exp_wall_run = s.wallRun;
    c.exp_sack_attack = s.sack;
    c.experimental = s.hop || s.wall || s.pound || s.superBounce || s.glide || s.lowGravity || s.ledge || s.slide || s.wallRun || s.sack;
    c.santa_anims = i != 0;   // v19; not part of what makes a style (see Detect)
    c.adv_analog = c.adv_dash = c.adv_ledge = c.adv_sack = true;   // v19.4: the whole set again
    c.creature_ai = 1;   // v20: their own behaviour outside the Adventure mode
    c.creature_speed = 1.f;
    c.creature_sight = c.creature_attackers = 1;
    c.creature_tough = 0;
    // Classic is the original game in every way: tank controls, the game's soundtrack.
    if (i == 0) {
        c.free_move = false;
        c.adventure_moves = false;
        c.music_source = 0;
        c.game_mode = 0;   // Present Hunt: the game's own goal
        c.suit_colour = 0;
        c.present_combo = false;
        c.coop_style = 0;   // v18: Standard co-op
    }
}

int Detect(const ModConfig& c) {
    for (int i = 0; i < kCount; ++i) {
        const Style& s = kStyles[i];
        const bool exp = c.experimental;
        const bool match =
            Eq(c.santa_speed, s.speed) && c.jump_buffering == (s.bufferMs > 0) && (s.bufferMs == 0 || c.jump_buffer_ms == s.bufferMs) &&
            c.coyote_time_override == (s.coyoteMs > 0) && (s.coyoteMs == 0 || c.coyote_time_ms == s.coyoteMs) &&
            Eq(c.air_control_scale, s.air) && c.infinite_lives == s.lives && Eq(c.fov_degrees, s.fov) &&
            Eq(c.camera_distance, s.dist) && Eq(c.camera_height, s.height) && Eq(c.camera_smoothing, s.smooth) &&
            c.dash_enabled == s.dash && c.stomp_kills == s.stomp && c.gift_finder == (s.finder > 0) &&
            (s.finder == 0 || c.gift_finder_mode == (s.finder == 2 ? 1 : 0)) && c.checkpoint_travel == s.travel && c.pit_rescue == s.pit &&
            (exp ? c.exp_bunny_hop : 0) == s.hop && (exp && c.exp_wall_jump) == s.wall && (exp && c.exp_ground_pound) == s.pound &&
            (exp && c.exp_super_bounce) == s.superBounce && (exp && c.exp_glide) == s.glide &&
            (exp ? c.exp_low_gravity : 0) == s.lowGravity && (exp && c.exp_ledge_grab) == s.ledge && (exp && c.exp_slide) == s.slide &&
            (exp && c.exp_wall_run) == s.wallRun && (exp && c.exp_sack_attack) == s.sack &&
            c.creature_ai != 2 && Eq(c.creature_speed, 1.f) && c.creature_tough == 0 &&   // v20
            (i != 0 || (!c.free_move && c.game_mode == 0 && c.suit_colour == 0 && !c.present_combo && c.coop_style == 0 &&
                        (c.adventure_moves || !c.santa_anims)));   // v19.2: "Classic + Adventure moves" comes with the animations
        if (match) return i;
    }
    return -1;
}

} // namespace scit::core::presets
