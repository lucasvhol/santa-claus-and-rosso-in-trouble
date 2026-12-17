#pragma once

#include "core/config.hpp"

#include <windows.h>
#include <unknwn.h>
#include <xinput.h>

#include <cstdint>

namespace scit::input {

bool DeviceHookLive();   // v37: the game's keyboard reads have reached the mod's hook

class ControllerHooks {
public:
    static bool Install(uintptr_t game_module_base);

    // Pure helper exposed for unit testing
    static void ProcessXInputState(XINPUT_STATE& state, const core::ModConfig& cfg, bool overlay_open);
    static void ProcessXInputVibration(XINPUT_VIBRATION& vib, const core::ModConfig& cfg);
    static bool PollRawPad(XINPUT_STATE& state);   // pad 0, untouched by the mod (travel list while paused)
    static void ProcessKeyboardState(uint8_t keys[256], const core::ModConfig& cfg, bool overlay_open);
};

} // namespace scit::input
