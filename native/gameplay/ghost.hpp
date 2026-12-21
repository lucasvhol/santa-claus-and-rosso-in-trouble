#pragma once
// v10 ghost runs (Time Attack): Santa's way through a level, sampled every 0.05 s of run time; the best
// run of each level is kept in scit-ghosts\<record key>.ghost (v93: a plan chapter's key ends in its layout version,
// _l<HardVersionOf>, so a ghost is never raced on a changed layout) and, with "Race your best run" on, shown
// as a marker that moves along it while you play (overlay, through the captured camera). This is also
// step 1 of online co-op (docs/COOP.md): a partner is a ghost fed from the network. Game thread only.
#include <string>
#include <vector>

namespace scit::game { struct Vec3; }

namespace scit::gameplay::ghost {

constexpr float kInterval = 0.05f;   // seconds of run time between samples

struct Track {
    std::vector<float> xyz;          // 3 floats per sample
    size_t Count() const { return xyz.size() / 3; }
    double Duration() const { return Count() ? double(Count() - 1) * kInterval : 0.0; }
    // Position at run time t (clamped to the ends); false if empty.
    bool At(double t, game::Vec3& out) const;
};
// File format (little-endian): "SCGH", version 1, interval (float), count (u32), count x (x, y, z).
std::string Encode(const Track& t);
bool Decode(const std::string& data, Track& t);

// From modes.cpp: a level run starts (key: its record key; race: show the saved ghost)...
void Begin(const std::string& key, bool race);
// ...runs (time: the Time Attack clock; recording only while it runs)...
void Sample(double time, const game::Vec3& feet);
// ...and ends at the exit. better: a new best time, so this run becomes the ghost; firstOk: it may also
// become the ghost when the level has none yet (records from before v10 had no ghost).
void End(bool better, bool firstOk);
void Clear();   // left the level

struct View {
    bool show = false;      // a ghost to draw now
    float x = 0, y = 0, z = 0;
    double lead = 0;        // seconds the ghost is ahead (+) or behind (-) at this point of the route
    bool finished = false;  // the ghost has reached the exit already
};
View Get();

} // namespace scit::gameplay::ghost
