#pragma once
// v36: hides the key that closed one of the mod's lists until the GAME has seen it released.
// The mod notices keys with GetAsyncKeyState, the game reads its own DirectInput state, which can lag behind a
// little. Hiding Esc only until GetAsyncKeyState said "up" could end one read too early: the game then saw a fresh
// press and paused or resumed. So the hold follows the game's own reads: up on three of them in a row, and at least
// 0.12 s after closing (a press the game hasn't seen yet).
#include <algorithm>
#include <atomic>

namespace scit::input {

class KeyHold {
public:
    void Begin(double now) { since_ = now; read_ = now; up_ = 0; on_ = true; }
    // The game reads the device; down = one of the keys, before the mod hides it.
    void Read(bool down, double now) {
        if (!on_) return;
        read_ = now;
        up_ = down ? 0 : up_ + 1;
        if (up_ >= 3 && now - since_ >= 0.12) on_ = false;
    }
    // Once a frame: the game doesn't read the device (no pad, window in the background).
    void Frame(bool down, double now) {
        if (on_ && !down && now - read_ > 0.5) on_ = false;
    }
    bool On() const { return on_; }

private:
    std::atomic<bool> on_{ false };
    std::atomic<double> since_{ 0 }, read_{ 0 };
    std::atomic<int> up_{ 0 };
};

} // namespace scit::input
