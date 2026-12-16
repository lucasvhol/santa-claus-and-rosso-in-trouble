#pragma once
// Random chapter relighting: every generated level gets its own lightmap pages.
//
// The pages hold baked ambient occlusion (bake.hpp). A piece keeps the texels it was shipped with, copied
// as whole DXT1 blocks (byte-identical) to the new pages, unless its surroundings changed: something that
// stood within reach of it in its source level is not in the generated level at the same place, or
// something new is. Those pieces are baked twice with the same rays, in the source level and in the
// generated level, and get original + (after - before), so a shadow from a piece that is gone fades out,
// a new neighbour darkens what it covers, and everything else stays exactly as the game's artists baked it.
#include "random/levelgen.hpp"
#include <memory>
#include <string>

namespace scit::random {

struct RelightReport {
    int pieces = 0, changed = 0, entries = 0, pages = 0;
    double bakedTexels = 0, ms = 0;
};

class Relighter {
public:
    Relighter();
    ~Relighter();
    // Element table, lighting flags; meshes and source levels are read when first needed.
    bool Load(const levelgen::ReadFn& read, std::string& err);
    // Replaces the chapter's copied pages and lifts with relit pages of its own (ch.pages); per level
    // reports in order of ch.levels. False (chapter untouched) if anything is missing.
    bool Apply(levelgen::Chapter& ch, std::vector<RelightReport>& out, std::string& err);

    // Bake settings (calibrated with scit_level_tool bakegate on the 20 chapter levels).
    float distance = 12.f;
    int rays = 20;     // v9.2: 48 -> 20 and step 4 -> 8 (half on small pieces): about 6 times less work,
    int step = 8;      // the same look (scit_level_tool viewpair against the old settings)
    bool fresh = false;   // v27: the level's own light everywhere, nothing kept of the donors' (levels from plans)
    int threads = 0;   // 0: all hardware threads (up to 8)

    struct Impl;

private:
    std::unique_ptr<Impl> impl_;
};

} // namespace scit::random
