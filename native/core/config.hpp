#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace scit::core {

enum class WindowMode {
    Vanilla = 0,
    Exclusive = 1,
    Windowed = 2,
    Borderless = 3,
};

enum class VSyncMode {
    Vanilla = 0,
    On = 1,
    Off = 2,
};

enum class FramePacingMode {
    Hybrid = 0,
    Sleep = 1,
    None = 2,
};

struct ModConfig {
    // [General]
    int schema_version = 2;
    bool enabled = true;

    // [Display]
    WindowMode window_mode = WindowMode::Vanilla;
    int monitor_index = 0;
    int width = 0;
    int height = 0;
    int refresh_rate = 0;
    VSyncMode vsync = VSyncMode::Vanilla;
    bool high_dpi_aware = false;

    // [Graphics]
    int msaa_samples = -1; // -1 = vanilla
    int anisotropy = -1;   // -1 = vanilla

    // [Performance]
    int fps_limit = 0; // 0 = disabled, [30..150] safe range
    FramePacingMode frame_pacing = FramePacingMode::Hybrid;
    bool show_fps_counter = false;
    int hud_corner = 2;            // mod HUD pills: 0 top left, 1 top right, 2 bottom left, 3 bottom right
    bool show_frametime_graph = false;

    // [Camera]
    bool camera_enabled = false;
    float fov_degrees = 100.0f; // Vanilla global.txt CameraFOV = 100
    bool ultrawide_aspect_fix = false;
    bool camera_recenter_enabled = false;
    std::string camera_recenter_key = "R";
    float camera_smoothing = 0.0f; // 0.0 = vanilla (rigid follow), up to 1.0 = strong smoothing
    float camera_distance = 1.0f;  // x the original (0, 3, -7) offset distance
    float camera_height = 1.0f;    // x the original 3 m camera height

    // [Controls]
    bool controls_enabled = false;
    float mouse_sensitivity = 1.0f;
    float left_stick_deadzone = 0.15f;
    float right_stick_deadzone = 0.15f;
    float right_stick_sensitivity = 1.0f;
    bool invert_camera_x = false;
    bool invert_camera_y = false;
    float rumble_scale = 1.0f;
    std::vector<std::pair<int, int>> key_remaps;
    std::vector<std::pair<uint16_t, uint16_t>> gamepad_button_remaps;

    // [Gameplay] (All configurable; gameplay-altering ones trigger leaderboard guard)
    bool gameplay_enabled = false;
    bool jump_buffering = false;
    int jump_buffer_ms = 120;
    bool coyote_time_override = false;
    int coyote_time_ms = 100; // Vanilla character.txt = 0.1s (100ms)
    float air_control_scale = 1.0f;
    float santa_speed = 1.0f;      // Santa-only turbo: run, turn, jump momentum (jump height unchanged)
    bool dash_enabled = false;     // RB / Left Shift: Mega Man X style dash, dash-jump, one air dash
    bool stomp_kills = false;      // landing on a creature defeats it and bounces Santa
    bool gift_finder = false;      // LB / Tab: arrow + distance to an uncollected present
    int gift_finder_mode = 0;      // 0 hidden first (lonely presents away from the trails), 1 nearest
    bool checkpoint_travel = false; // Y / E at a reached checkpoint (or the level start): travel between them
    bool adventure_moves = false;  // v19.2: the Adventure mode's movement, dash, ledges and sack in every mode
    // v19.4: the parts of that set, each with its own switch (only looked at while it is on).
    bool adv_analog = true, adv_dash = true, adv_ledge = true, adv_sack = true;
    // v20 creatures (Creatures page).
    int creature_ai = 1;           // 0 their own paths, 1 aggressive in Adventure, 2 in every mode
    float creature_speed = 1.0f;   // 1 .. 1.75 x, every mode
    int creature_sight = 1;        // 0 near, 1 normal, 2 far
    int creature_attackers = 1;    // at once: 1, 2, 0 = all
    int creature_tough = 0;        // more hits to defeat one, 0 .. 2
    bool free_move = false;        // 3D analog movement: the stick points where Santa runs, relative to the camera
    // Experimental moves (Experimental page). Nothing below runs unless `experimental` is on.
    bool experimental = false;
    int exp_bunny_hop = 0;         // 0 off, 1 keep speed, 2 build speed
    bool exp_wall_jump = false;    // wall jump + wall slide
    bool exp_ground_pound = false; // B / Left Ctrl in the air
    bool exp_super_bounce = false; // bounce kills: a timed jump bounces higher
    bool exp_glide = false;        // hold jump while falling after the double jump
    int exp_low_gravity = 0;       // 0 off, 1 moon (0.6x), 2 floaty (0.8x)
    bool exp_ledge_grab = false;   // grab ledges in the air, climb / vault (scene rays)
    bool exp_slide = false;        // B / Left Ctrl on the ground: belly slide, faster down slopes, long jump
    bool exp_wall_run = false;     // run along a wall in the air for a moment
    bool move_anims = true;        // the moves play their own clips (Off: Santa's stock clips)
    bool exp_sack_attack = false;  // X / F: sack swipes on the ground, a spin in the air (defeat creatures)
    bool pit_rescue = false;       // v17.1: back on the last safe ground instead of dying in a pit
    bool santa_anims = false;      // v19 Fun: Enhanced animations for Santa's own run, jump, idle... (off = the game's)
    int suit_colour = 0;           // v17.1 Fun: 0 original, 1 green, 2 blue, 3 gold, 4 rainbow
    bool present_combo = false;    // v17.1 Fun: presents in quick succession count up, with sparkles and jingles
    // Game mode (Quick setup): 0 Present Hunt (the game), 1 Creature Slayer, 2 Hunt + Slay, 3 Time Attack,
    // 4 Adventure (v17.1).
    int game_mode = 0;
    float ta_target_factor = 1.0f; // Time Attack: x the computed target times (file only)
    // v9 Random chapter: what "Random" in the chapter select plays (false: a new chapter, true: the last one again).
    bool random_replay = false;
    bool coop_loopback = false;    // v11: co-op with your own echo (developer test, not in the menu)
    bool menu_tour = false;        // v16: photograph every Mod Options screen once (developer check)
    bool coop_open = true;         // v16: friends may join me through Steam while I play alone
    // v18 the co-op style (the leader's count for both) and the Team rules, each with its own switch.
    int coop_style = 0;            // 0 Standard, 1 Team
    int coop_bubble = 1;           // a fall puts Santa in a bubble: 0 off, 1 limited, 2 unlimited
    int coop_bubble_limit = 3;     // limited: per level, both together (file only)
    bool coop_bounce = true, coop_twins = true, coop_exit = true, coop_combo = true, coop_rank = true;
    void ResetTeamRules() { coop_bubble = 1; coop_bubble_limit = 3; coop_bounce = coop_twins = coop_exit = coop_combo = coop_rank = true; }
    bool coop_local = false;       // v15: co-op between two copies of the game on this PC (developer test)
    float coop_partner_hue = 120.f; // v14: the partner Santa's suit, degrees from red (120 green, 240 blue)
    bool ta_ghost = true;          // v10: Time Attack shows the level's best run as a ghost marker
    bool AnyExperimental() const {
        return experimental && (exp_bunny_hop || exp_wall_jump || exp_ground_pound || exp_super_bounce || exp_glide ||
                                exp_low_gravity || exp_ledge_grab || exp_slide || exp_wall_run || exp_sack_attack);
    }
    bool present_tracker = false;
    bool lock_cues = true;         // v19.1 Adventure: the marker, ring and warning of the lock-on
    bool quick_restart_enabled = false;
    std::string quick_restart_key = "F5";
    bool practice_mode = false;
    bool infinite_lives = false;

    // [Audio]
    float fx_volume = -1.0f;
    float music_volume = -1.0f;
    float interface_volume = -1.0f;
    float ambient_volume = -1.0f;
    float voices_volume = -1.0f;
    int music_source = 0;          // 0 game OST, 1 classic, 2 classic + game, 3 Christmas MIDI, 4 everything, 5 custom
    bool music_shuffle = true;     // random order (never the same track twice in a row)

    // [Interface]
    std::string overlay_hotkey = "F10";
    bool overlay_start_open = false;
    bool show_f10_hint = true;

    // [Compatibility]
    std::string dxvk_chain_dll;
    bool pause_on_focus_loss = false;
    bool confine_cursor = false;
    bool block_background_cpu_spin = false;

    // [Diagnostics]
    std::string log_level = "info";
    uint32_t max_log_bytes = 1048576;
    bool crash_diagnostics = true;

    // [Experimental]
    bool allow_unverified_fps = false;
};

// v19.4: which Adventure moves are in force: all of them in the Adventure mode, elsewhere the ones switched on.
struct AdvParts {
    bool analog = false, dash = false, ledge = false, sack = false;
    bool Any() const { return analog || dash || ledge || sack; }
};
inline AdvParts PartsOf(const ModConfig& c, bool adventureMode) {
    if (adventureMode) return { true, true, true, true };
    if (!c.adventure_moves) return {};
    return { c.adv_analog, c.adv_dash, c.adv_ledge, c.adv_sack };
}

// v19.2: the moves in force. The Adventure parts stand in for the player's own dash, ledge and sack switches,
// which stay as they are in the file.
struct ActiveMoves {
    bool gameplay_enabled = false, dash_enabled = false, experimental = false;
    int exp_bunny_hop = 0, exp_low_gravity = 0;
    bool exp_wall_jump = false, exp_ground_pound = false, exp_super_bounce = false, exp_glide = false;
    bool exp_ledge_grab = false, exp_slide = false, exp_wall_run = false, exp_sack_attack = false;
};
inline ActiveMoves ResolveMoves(const ModConfig& c, const AdvParts& adv) {
    ActiveMoves m;
    if (c.gameplay_enabled && c.experimental)
        m = { true, false, true, c.exp_bunny_hop, c.exp_low_gravity, c.exp_wall_jump, c.exp_ground_pound, c.exp_super_bounce,
              c.exp_glide, c.exp_ledge_grab, c.exp_slide, c.exp_wall_run, c.exp_sack_attack };
    m.gameplay_enabled = c.gameplay_enabled || adv.Any();
    m.dash_enabled = (c.gameplay_enabled && c.dash_enabled) || adv.dash;
    if (adv.ledge) m.experimental = m.exp_ledge_grab = true;
    if (adv.sack) m.experimental = m.exp_sack_attack = true;
    return m;
}

struct ConfigLoadResult {
    ModConfig config;
    bool loaded_from_file = false;
    bool had_parse_errors = false;
    std::vector<std::string> warnings;
};

ConfigLoadResult ParseConfigToml(const std::string& text);
ConfigLoadResult LoadConfigFile(const std::wstring& path);
bool SaveConfigFileAtomic(const std::wstring& path, const ModConfig& cfg);
std::string SerializeConfigToml(const ModConfig& cfg);

const char* WindowModeToString(WindowMode m);
WindowMode ParseWindowMode(const std::string& s, bool* ok = nullptr);
const char* VSyncModeToString(VSyncMode v);
VSyncMode ParseVSyncMode(const std::string& s, bool* ok = nullptr);
const char* FramePacingToString(FramePacingMode p);
FramePacingMode ParseFramePacing(const std::string& s, bool* ok = nullptr);

} // namespace scit::core
