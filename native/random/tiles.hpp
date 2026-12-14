#pragma once
// Random chapter: floor tile kits, learned from the 20 chapter levels.
//
// Ground is laid in 3 m tiles (Snow_Full_A, Snow_Full_T, Snow_Full_Corner_A, Pavement_length_A,
// Pavement_End_A, ...). Every tile type has fixed open sides, the sides the designers always put another
// piece against (measured per side: open at 70-100 %, closed at 0-15 %; a tile with any side in between,
// such as Ice_Full (ice floes, 63-66 %), is not a kit tile and never swapped). Where a
// generated level cuts ground at a section edge, a tile loses a neighbour it had in its own level; the
// tile is swapped for the member of its kit whose open sides are the ones that still have neighbours,
// the way the designers end a field (a T becomes a corner, a length becomes an end).
#include "random/level.hpp"
#include "random/levelwalk.hpp"
#include <cstdint>
#include <functional>
#include <map>
#include <unordered_map>
#include <vector>

namespace tiles {

// Sides: bit 0 = +x, 1 = +z, 2 = -x, 3 = -z. Local = in the tile's own frame (before its rotation).
uint8_t ToWorld(uint8_t local, int turns);
uint8_t ToLocal(uint8_t world, int turns);

// Floor tiles (Rectform) by position (0.5 m grid) for neighbour tests.
struct Occupancy {
    std::unordered_map<int64_t, std::vector<int>> at;
    void Build(const level::Level& lv, const levelwalk::Elements& el);
    // Sides of record i (world) with a floor tile 3 m away at the same height (within 0.6 m).
    uint8_t WorldNeighbours(const level::Level& lv, size_t i) const;
};

struct Tile {
    uint8_t mask = 0;   // open sides, local
    int seen = 0;
};

struct Kits {
    std::unordered_map<uint32_t, Tile> tile;                  // clean 3 m kit tiles
    std::map<std::pair<uint32_t, uint32_t>, int> affinity;    // how often two tiles sit side by side
    std::unordered_map<uint32_t, std::pair<int, int>> donor;  // element -> (level, record): lit, typical
    std::map<int, std::vector<uint8_t>> localNeighbours;      // per source level, per record (kit tiles)
    // From the source levels (number -> level); lit(n, r) says whether the record has lightmap entries.
    void Learn(const std::map<int, const level::Level*>& sources, const levelwalk::Elements& el,
               const std::function<bool(int, int)>& lit);
    bool IsTile(uint32_t element) const { return tile.count(element) != 0; }
    // The kit member (same physics body, seen next to `element` in the originals, with a donor) whose open
    // sides turned `turns` are exactly `worldMask`; false if none. Picks the most frequent neighbour.
    bool Replacement(uint32_t element, uint8_t worldMask, const levelwalk::Elements& el, uint32_t& outElement,
                     int& outTurns) const;
};

} // namespace tiles
