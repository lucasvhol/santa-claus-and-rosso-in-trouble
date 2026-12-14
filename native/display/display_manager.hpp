#pragma once

#include "core/config.hpp"

#include <d3d9.h>
#include <windows.h>

#include <atomic>
#include <string>
#include <vector>

namespace scit::display {

struct MonitorInfo {
    int index = 0;
    std::string device_name;
    RECT bounds{};
    RECT work_area{};
    bool is_primary = false;
    int current_width = 0;
    int current_height = 0;
    int current_refresh_hz = 0;
    std::vector<int> supported_refresh_rates;
};

struct SavedWindowState {
    bool valid = false;
    HWND hwnd = nullptr;
    LONG_PTR style = 0;
    LONG_PTR ex_style = 0;
    RECT rect{};
};

class DisplayManager {
public:
    static DisplayManager& Instance();

    void RefreshMonitors();
    const std::vector<MonitorInfo>& GetMonitors() const { return monitors_; }

    void ApplyDpiAwareness(const core::ModConfig& cfg);
    void ApplyPresentParameters(
        D3DPRESENT_PARAMETERS* pp,
        HWND focus_hwnd,
        IDirect3D9* d3d9,
        UINT adapter,
        const core::ModConfig& cfg);

    void ApplyWindowStyleForMode(HWND hwnd, const core::ModConfig& cfg);
    void RestoreWindowStyle();
    void UpdateCursorConfinement(HWND hwnd, bool confine, bool overlay_open);

    int SelectCompatibleRefreshRate(int monitor_idx, int width, int height, int requested_hz) const;

    // Live screen changes (window mode, size, monitor, vsync): the next Present reports a lost device and
    // the following TestCooperativeLevel "not reset", so the game runs its own recovery (0x4D8B54 ->
    // 0x4D9F00: release, Reset, recreate) and our Reset wrapper applies the new settings.
    void RequestLiveReset() { reset_requested_ = true; }
    bool TakeResetRequest() { return reset_requested_.exchange(false); }

private:
    DisplayManager() = default;

    std::vector<MonitorInfo> monitors_;
    SavedWindowState saved_;
    std::atomic<bool> reset_requested_{false};
};

} // namespace scit::display
