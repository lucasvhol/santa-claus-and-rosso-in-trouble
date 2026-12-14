#include "random/tiles.hpp"
#include <array>
#include <cmath>

namespace tiles {
namespace {
// World direction of each side bit.
const int kDx[4] = { 1, 0, -1, 0 }, kDz[4] = { 0, 1, 0, -1 };

int64_t Key(float x, float z) {
    return (int64_t(std::lround(x * 2.f)) << 32) ^ uint32_t(int32_t(std::lround(z * 2.f)));
}
// Ground continuity: other floor tiles (Rectform) only; walls and pillars beside a tile are not ground.
bool SolidClass(const std::string& cls) { return cls == "Rectform"; }
// A 3 m x 3 m floor tile that the game never turns at random.
bool Candidate(const levelwalk::ElementInfo& e) {
    return e.cls == "Rectform" && !e.randomRotation && e.hasVisual && std::fabs(2.f * e.visual.hx - 3.f) < 0.15f &&
           std::fabs(2.f * e.visual.hz - 3.f) < 0.15f;
}
} // namespace

// One quarter turn takes +z to +x (the game's sense): local side s faces world side s - 1.
uint8_t ToWorld(uint8_t local, int turns) {
    const int k = turns & 3;
    return uint8_t(((local >> k) | (local << (4 - k))) & 15);
}
uint8_t ToLocal(uint8_t world, int turns) {
    const int k = turns & 3;
    return uint8_t(((world << k) | (world >> (4 - k))) & 15);
}

void Occupancy::Build(const level::Level& lv, const levelwalk::Elements& el) {
    at.clear();
    for (size_t i = 0; i < lv.records.size(); ++i) {
        const level::Record& r = lv.records[i];
        if (r.kind == 1 && SolidClass(el.Get(r.element).cls)) at[Key(r.a.x, r.a.z)].push_back(int(i));
    }
}

uint8_t Occupancy::WorldNeighbours(const level::Level& lv, size_t i) const {
    const level::Record& r = lv.records[i];
    uint8_t m = 0;
    for (int s = 0; s < 4; ++s) {
        auto it = at.find(Key(r.a.x + 3.f * float(kDx[s]), r.a.z + 3.f * float(kDz[s])));
        if (it == at.end()) continue;
        for (int j : it->second)
            if (std::fabs(lv.records[size_t(j)].a.y - r.a.y) < 0.6f) { m |= uint8_t(1 << s); break; }
    }
    return m;
}

void Kits::Learn(const std::map<int, const level::Level*>& sources, const levelwalk::Elements& el,
                 const std::function<bool(int, int)>& lit) {
    tile.clear(); affinity.clear(); donor.clear(); localNeighbours.clear();
    std::unordered_map<uint32_t, std::array<int, 4>> sideSeen;
    std::unordered_map<uint32_t, int> seen;
    for (auto& [n, lv] : sources) {
        Occupancy occ;
        occ.Build(*lv, el);
        auto& local = localNeighbours[n];
        local.assign(lv->records.size(), 0);
        for (size_t i = 0; i < lv->records.size(); ++i) {
            const level::Record& r = lv->records[i];
            if (r.kind != 1 || !Candidate(el.Get(r.element))) continue;
            const uint8_t w = occ.WorldNeighbours(*lv, i);
            local[i] = ToLocal(w, r.rotation);
            ++seen[r.element];
            auto& ss = sideSeen[r.element];
            for (int s = 0; s < 4; ++s) ss[size_t(s)] += (local[i] >> s) & 1;
            for (int s = 0; s < 4; ++s) {
                if (!((w >> s) & 1)) continue;
                auto it = occ.at.find(Key(r.a.x + 3.f * float(kDx[s]), r.a.z + 3.f * float(kDz[s])));
                if (it == occ.at.end()) continue;
                for (int j : it->second) {
                    const level::Record& o = lv->records[size_t(j)];
                    if (std::fabs(o.a.y - r.a.y) < 0.6f && Candidate(el.Get(o.element))) ++affinity[{ r.element, o.element }];
                }
            }
        }
    }
    for (auto& [e, n] : seen) {
        if (n < 5) continue;
        const auto& ss = sideSeen[e];
        uint8_t mask = 0;
        bool clean = true;
        for (int s = 0; s < 4; ++s) {
            const float f = float(ss[size_t(s)]) / float(n);
            if (f >= 0.7f) mask |= uint8_t(1 << s);
            else if (f > 0.15f) clean = false;
        }
        if (clean) tile[e] = { mask, n };
    }
    // Donors: a lit placement whose neighbours are exactly its open sides (lit the way it usually is).
    for (auto& [n, lv] : sources) {
        const auto& local = localNeighbours[n];
        for (size_t i = 0; i < lv->records.size(); ++i) {
            const level::Record& r = lv->records[i];
            auto t = tile.find(r.element);
            if (r.kind != 1 || t == tile.end() || donor.count(r.element) || local[i] != t->second.mask || !lit(n, int(i))) continue;
            donor[r.element] = { n, int(i) };
        }
    }
}

bool Kits::Replacement(uint32_t element, uint8_t worldMask, const levelwalk::Elements& el, uint32_t& outElement,
                       int& outTurns) const {
    const std::string& body = el.Get(element).physic;
    int best = 0;
    for (auto& [c, t] : tile) {
        if (el.Get(c).physic != body || !donor.count(c)) continue;
        int score = 1;   // any member of the same kit fits; the ones seen next to it in the originals first
        auto a = affinity.find({ element, c });
        if (a != affinity.end()) score += a->second;
        a = affinity.find({ c, element });
        if (a != affinity.end()) score += a->second;
        if (c == element) score += 1000000;   // the same tile turned, when that fits
        if (score <= best) continue;
        for (int k = 0; k < 4; ++k)
            if (ToWorld(t.mask, k) == worldMask) {
                best = score;
                outElement = c;
                outTurns = k;
                break;
            }
    }
    return best > 0;
}

} // namespace tiles
