#pragma once

#include <windows.h>

#include <cstdint>
#include <mutex>
#include <string>

namespace scit::input {

// One frame's worth of overlay input. Edge-triggered fields are cleared by
// ConsumeFrameInput(); held/positional fields persist.
struct InputState {
    // Mouse, in window client coordinates (map with client_w/client_h).
    int mouse_x = -1;
    int mouse_y = -1;
    int client_w = 0;
    int client_h = 0;
    bool mouse_down = false;
    bool mouse_clicked = false;
    bool mouse_moved = false;
    int wheel_steps = 0; // + = up, - = down

    // Navigation presses since the last frame (keyboard and gamepad feed the same events)
    int key_up = 0;
    int key_down = 0;
    int key_left = 0;
    int key_right = 0;
    int key_enter = 0;
    int key_tab_next = 0;
    int key_tab_prev = 0;
    bool from_gamepad = false; // last navigation event came from a pad

    bool app_focused = true;
};

class InputManager {
public:
    static InputManager& Instance();

    void AttachWindow(HWND hwnd, const std::string& hotkey_name, bool start_open);
    void DetachWindow();

    bool IsOverlayOpen() const { return overlay_open_; }
    void SetOverlayOpen(bool open);
    void ToggleOverlay();
    void PollHotkeyAsync();

    // Called from the XInput hook with the *raw* pad state, before it is
    // filtered for the game. Drives menu navigation and the Back+Start chord.
    void FeedGamepad(DWORD user_index, WORD buttons);
    // True while the game must not see pad input (menu open, or buttons that
    // closed the menu are still held).
    bool ShouldBlockGamepad() const { return overlay_open_ || pad_block_until_release_; }

    InputState ConsumeFrameInput();
    UINT GetHotkeyVk() const { return hotkey_vk_; }
    HWND GetWindow() const { return hwnd_; }
    static UINT ParseHotkeyName(const std::string& name);
    static const char* HotkeyDisplayName(UINT vk);

private:
    InputManager() = default;
    static LRESULT CALLBACK WndProcHook(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    bool IsGameForeground() const;

    HWND hwnd_ = nullptr;
    WNDPROC orig_wndproc_ = nullptr;
    UINT hotkey_vk_ = VK_F10;
    volatile bool overlay_open_ = false;
    InputState state_{};
    mutable std::mutex mutex_;

    // Gamepad edge/repeat tracking
    WORD pad_prev_[4]{};
    ULONGLONG pad_repeat_at_[4]{};
    bool pad_block_until_release_ = false;
};

} // namespace scit::input
