#pragma once
// Ambient occlusion for the Random chapter's relighting.
//
// The game's lightmaps (textures/lmaps_NNN_PP.dds, DXT1, light in the green channel) hold baked ambient
// occlusion: soft darkening where pieces meet or cover each other (sun shadows are drawn live). A piece
// moved into a generated level keeps the occlusion of its old neighbours, so pieces whose neighbourhood
// changed are rebaked here: rays from each lightmap texel (found through the mesh's lightmap UVs) against
// the level's static triangles.
#include "random/mesh.hpp"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace scit::random::bake {

// ---- lightmap pages ------------------------------------------------------------------------------
struct Page {
    int w = 0, h = 0;
    std::vector<uint8_t> g;   // green, row-major
    uint8_t At(int x, int y) const;
};
bool DecodePage(const std::string& dds, Page& out);   // DXT1 DDS (the game's pages: no mipmaps)
std::string EncodePage(const Page& p);                // DXT1 DDS, green only, no mipmaps

// ---- element lighting flags (settings/elements.txt) ----------------------------------------------
struct LightFlags {
    bool castsAo = true;      // no IgnoreAOCasting
    bool receivesAo = true;   // no IgnoreAOReceive
    float yOffset = 0.f;      // VerticalOffset
    bool setStatic = false;   // SetStatic: scenery even in a creature class (BuildWall_FirePlace), so it casts
};
std::unordered_map<uint32_t, LightFlags> ParseLightFlags(const std::string& elementsText);
// Whether a piece of this element class occludes in the game's bake (measured with scit_level_tool
// bakegate against the shipped lightmaps): static scenery does; pickups, creatures and everything that
// moves (SelfRotating, SelfMoving, Mover, Dynamic) do not, except creature-class pieces marked SetStatic
// (BuildWall_FirePlace); IgnoreAOCasting pieces never do. f may be null (no flags known).
bool Casts(const std::string& elementClass, const LightFlags* f);

// ---- placement -------------------------------------------------------------------------------------
// A piece's mesh in a level: mesh units x scale, then quarter turns about y (one turn takes +z to +x,
// as the level files use them), then lifted by the element's VerticalOffset and moved to its position.
struct Placement {
    int turns = 0;
    float scale = 1.f, yOffset = 0.f;
    V3 at;
};
V3 Place(const Placement& p, V3 v);
V3 PlaceDir(const Placement& p, V3 n);

// ---- scene -----------------------------------------------------------------------------------------
class Scene {
public:
    void Add(const Mesh& m, const Placement& p);
    void Build();
    size_t Triangles() const { return tri_.size(); }
    // Any triangle hit on o + t d, 0 < t < maxT; the hit distance in t.
    bool Occluded(V3 o, V3 d, float maxT, float* t = nullptr) const;
    // Unoccluded share of cosine-weighted rays from pos (normal n) within dist. falloff: a hit at t
    // counts (1 - t / dist) instead of 1. Deterministic for a given seed.
    float Ao(V3 pos, V3 n, float dist, int rays, uint32_t seed, bool falloff) const;
    // The same, with the rays laid out around the piece's own (mesh-space) normal and turned with its
    // placement: a piece baked in two levels gets the same rays relative to itself, so it bakes the same
    // wherever its surroundings are the same.
    float AoTurned(V3 pos, V3 localNormal, int turns, float dist, int rays, uint32_t seed) const;

private:
    struct Tri { V3 a, e1, e2; };
    struct Node { V3 lo, hi; int left = -1, right = -1, first = 0, count = 0; };
    int BuildNode(int first, int count, int depth);
    std::vector<Tri> tri_;
    std::vector<V3> lo_, hi_, mid_;   // per triangle, for the build
    std::vector<Node> node_;
};

// ---- texel samples ---------------------------------------------------------------------------------
struct Sample {
    int tx = 0, ty = 0;   // page texel
    V3 pos, n;            // world
    V3 ln;                // mesh-space normal (before the placement's turns)
};
// The texels of one lightmap rectangle (page texels x0, y0, w, h) that one mesh part covers, every
// `step` texels, with their world position and normal.
void SampleRect(const MeshPart& part, const Placement& pl, float x0, float y0, float w, float h, int step,
                std::vector<Sample>& out);

} // namespace scit::random::bake
