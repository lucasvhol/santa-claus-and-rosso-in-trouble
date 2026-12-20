#pragma once
// Gameplay options, all live:
//  - Jump buffer: a jump pressed in the air after the double jump is spent is re-issued on the landing
//    frame (keyboard: the game's key table in the control-scheme hook; pad: the XInput state).
//  - Ledge jump time (coyote time), air control and Santa speed (turbo): written into the live character
//    settings (character.txt values, restored when switched off). Turbo scales run speed, jump momentum and
//    air force by k, turning by sqrt(k); jump height is untouched.
//  - Infinite lives: the session's life counter is kept at its starting value.
//  - Restart level key: restarts the current level through the game's own level-select command.
//  - Presents left / level timer: shown on the HUD.
#include "core/config.hpp"

#include <windows.h>
#include <cstdint>

namespace scit::gameplay {

struct QolRuntimeState {
    bool jump_buffer_active = false;       // a jump is waiting for the landing
    double practice_elapsed_sec = 0.0;     // level timer
    bool practice_timer_running = false;
    uint32_t quick_restarts_triggered = 0;
    bool engine_character_hooks_bound = false;
    bool in_level = false;
    bool presents_valid = false;
    int presents_total = 0;
    int presents_collected = 0;
    uint32_t jumps_buffered = 0;
};

class GameplayQol {
public:
    static GameplayQol& Instance();

    // Startup (known build only): hooks the control schemes' GetInput.
    void InstallHooks();

    // Once per frame (Present, game thread).
    void UpdateFrame(const core::ModConfig& cfg, double dt_sec);
    // XInput hook: raw-to-game pad buttons (after remapping); may add / clear A for the jump buffer.
    void PressJump(bool pad);        // v23: the game's own jump, as if its button was pressed on that device
    void FilterPad(WORD& buttons);

    void OnLevelRestart();
    void ResetPracticeTimer();
    void TogglePracticeTimer();
    const QolRuntimeState& GetState() const { return state_; }
    float VanillaRunSpeed() const;   // m/s, 0 until a level's character settings were read

private:
    GameplayQol() = default;
    void ApplyCharacterSettings(const core::ModConfig& cfg);

    QolRuntimeState state_{};
    bool prev_restart_down_ = false;
    double next_present_count_ = 0.0;
    int last_episode_ = -1, last_level_ = -1;
    void* last_level_ptr_ = nullptr;
    // Character settings we changed and their original values.
    uint8_t* settings_ = nullptr;
    bool written_ = false;
    float last_speed_logged_ = 0.f;
};

// v66: the pause menu, as if its key had been pressed (taken up when the game next asks for that key).
void RequestPause();

} // namespace scit::gameplay
