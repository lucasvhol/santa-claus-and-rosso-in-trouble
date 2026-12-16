#pragma once
// v17: the focus grid of a menu window. The game keeps a small grid position (x, y words at +0x14 / +0x16)
// on every element and moves the controller focus by exactly one step, and only if a visible element stands
// on the next step. Its own FocusInit (0x480FB0) numbers EVERY element of the window's name table from top to
// bottom, also hidden ones, frames and labels: fine for the game's windows (they name little else than their
// buttons), but the Mod Options window names everything it changes, so the next step was almost never a
// button and the controller was stuck. The mod numbers the grid itself after every change of the rows:
// the buttons on screen 0, 1, 2, ... and everything else -1, which the game leaves out.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace scit::menu::grid {

constexpr uint32_t kNone = 0xFFFFFFFFu;                       // x = y = -1
inline uint32_t Pos(int row) { return uint32_t(uint16_t(row)) << 16; }   // x = 0 (low word), y = row

// One position per element; `order` = the buttons on screen from top to bottom (element indexes).
inline std::vector<uint32_t> Positions(int elements, const std::vector<int>& order) {
    std::vector<uint32_t> p(size_t(elements), kNone);
    for (size_t k = 0; k < order.size(); ++k)
        if (order[k] >= 0 && order[k] < elements) p[size_t(order[k])] = Pos(int(k));
    return p;
}

// v31: takes element `gone` out of the game's own numbering and closes the gap. pos: the x, y words of each named element
// (null = not there); focus: the window's. False when it was out already.
inline bool Drop(int16_t* const* pos, int n, int gone, int16_t* focus) {
    if (gone < 0 || gone >= n || !pos[gone] || pos[gone][1] < 0) return false;
    const int16_t row = pos[gone][1];
    pos[gone][0] = pos[gone][1] = -1;
    for (int i = 0; i < n; ++i) if (pos[i] && pos[i][1] > row) --pos[i][1];
    if (focus && focus[1] > row) --focus[1];
    return true;
}

// Which button keeps the focus when the rows change: the same one, else the last one above it, else the first.
inline int Keep(const std::vector<int>& order, int focused) {
    if (order.empty()) return -1;
    if (std::find(order.begin(), order.end(), focused) != order.end()) return focused;
    int best = -1;
    for (int e : order) if (e < focused && e > best) best = e;
    return best >= 0 ? best : order.front();
}

} // namespace scit::menu::grid
