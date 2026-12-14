#pragma once
// v11 online co-op: the messages two mods exchange, and the small rules around them. No game or Steam
// calls here (unit-tested). Little-endian, packed by hand:
//   header  "SCCO" u8 protocol u8 kind u64 sender
//   Hello      u32 game stamp, u32 hard version, u8 leader, u8 reply
//   Presence   u32 seq, i16 episode, i16 level, u8 hard chapter, u8 in level, f32 x y z yaw, u8 airborne
//   Present    i16 episode, i16 level, u8 hard, u32 element index, f32 x y z
//   Checkpoint i16 episode, i16 level, u8 hard, u32 element index, f32 x y z yaw (where the partner stood)
//   Bye        (nothing)
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <deque>
#include <string>
#include <vector>

namespace scit::gameplay::coopproto {

constexpr uint8_t kProtocol = 1;
enum class Kind : uint8_t { None = 0, Hello = 1, Presence = 2, Present = 3, Checkpoint = 4, Bye = 5 };

struct Where {                       // a level, the same on both PCs
    int16_t episode = 0, level = 0;  // 0 = not in a level
    uint8_t hard = 0;                // episode 6: the Hard chapter in the slot (0: none)
    bool operator==(const Where& o) const { return episode == o.episode && level == o.level && hard == o.hard; }
    bool operator!=(const Where& o) const { return !(*this == o); }
};

struct Message {
    Kind kind = Kind::None;
    uint64_t sender = 0;
    // Hello
    uint32_t gameStamp = 0, hardVersion = 0;
    bool leader = false, reply = false;
    // Presence / Present / Checkpoint
    uint32_t seq = 0;
    Where where;
    bool inLevel = false, airborne = false;
    uint32_t index = 0;
    float x = 0, y = 0, z = 0, yaw = 0;
};

namespace detail {
template <class T> void Put(std::string& s, T v) { s.append(reinterpret_cast<const char*>(&v), sizeof v); }
template <class T> bool Get(const std::string& s, size_t& at, T& v) {
    if (at + sizeof v > s.size()) return false;
    std::memcpy(&v, s.data() + at, sizeof v);
    at += sizeof v;
    return true;
}
inline void PutWhere(std::string& s, const Where& w) { Put(s, w.episode); Put(s, w.level); Put(s, w.hard); }
inline bool GetWhere(const std::string& s, size_t& at, Where& w) { return Get(s, at, w.episode) && Get(s, at, w.level) && Get(s, at, w.hard); }
} // namespace detail

inline std::string Encode(const Message& m) {
    using namespace detail;
    std::string s = "SCCO";
    Put(s, kProtocol);
    Put(s, uint8_t(m.kind));
    Put(s, m.sender);
    switch (m.kind) {
    case Kind::Hello:
        Put(s, m.gameStamp); Put(s, m.hardVersion); Put(s, uint8_t(m.leader)); Put(s, uint8_t(m.reply));
        break;
    case Kind::Presence:
        Put(s, m.seq); PutWhere(s, m.where); Put(s, uint8_t(m.inLevel));
        Put(s, m.x); Put(s, m.y); Put(s, m.z); Put(s, m.yaw); Put(s, uint8_t(m.airborne));
        break;
    case Kind::Present:
        PutWhere(s, m.where); Put(s, m.index); Put(s, m.x); Put(s, m.y); Put(s, m.z);
        break;
    case Kind::Checkpoint:
        PutWhere(s, m.where); Put(s, m.index); Put(s, m.x); Put(s, m.y); Put(s, m.z); Put(s, m.yaw);
        break;
    default: break;
    }
    return s;
}

inline bool Decode(const std::string& s, Message& m) {
    using namespace detail;
    m = Message{};
    if (s.size() < 14 || s.compare(0, 4, "SCCO") != 0) return false;
    size_t at = 4;
    uint8_t proto = 0, kind = 0, b1 = 0, b2 = 0;
    if (!Get(s, at, proto) || proto != kProtocol || !Get(s, at, kind) || !Get(s, at, m.sender)) return false;
    m.kind = Kind(kind);
    bool ok = false;
    switch (m.kind) {
    case Kind::Hello:
        ok = Get(s, at, m.gameStamp) && Get(s, at, m.hardVersion) && Get(s, at, b1) && Get(s, at, b2);
        m.leader = b1 != 0; m.reply = b2 != 0;
        break;
    case Kind::Presence:
        ok = Get(s, at, m.seq) && GetWhere(s, at, m.where) && Get(s, at, b1) && Get(s, at, m.x) && Get(s, at, m.y) &&
             Get(s, at, m.z) && Get(s, at, m.yaw) && Get(s, at, b2);
        m.inLevel = b1 != 0; m.airborne = b2 != 0;
        break;
    case Kind::Present:
        ok = GetWhere(s, at, m.where) && Get(s, at, m.index) && Get(s, at, m.x) && Get(s, at, m.y) && Get(s, at, m.z);
        break;
    case Kind::Checkpoint:
        ok = GetWhere(s, at, m.where) && Get(s, at, m.index) && Get(s, at, m.x) && Get(s, at, m.y) && Get(s, at, m.z) && Get(s, at, m.yaw);
        break;
    case Kind::Bye: ok = true; break;
    default: ok = false; break;
    }
    if (!ok) { m = Message{}; return false; }
    return std::isfinite(m.x) && std::isfinite(m.y) && std::isfinite(m.z) && std::isfinite(m.yaw);
}

// Both games must be the same build and make the same Hard chapters; why not, for the notice.
inline bool Compatible(const Message& mine, const Message& theirs, std::string& why) {
    if (mine.gameStamp != theirs.gameStamp) { why = "different game version"; return false; }
    if (mine.hardVersion != theirs.hardVersion) { why = "different mod version"; return false; }
    return true;
}

// Presence comes unreliably: an older message than the last one is dropped (sequence numbers wrap).
struct SeqFilter {
    bool any = false;
    uint32_t last = 0;
    bool Accept(uint32_t s) {
        if (any && int32_t(s - last) <= 0) return false;
        any = true;
        last = s;
        return true;
    }
};

// The partner's way, drawn 0.1 s in the past between the two samples around that time.
struct Trail {
    struct P { double t; float x, y, z; };
    std::deque<P> pts;
    void Add(double t, float x, float y, float z) {
        if (!pts.empty() && t <= pts.back().t) return;
        pts.push_back({ t, x, y, z });
        while (pts.size() > 64) pts.pop_front();
    }
    void Clear() { pts.clear(); }
    bool At(double t, float& x, float& y, float& z) const {
        if (pts.empty()) return false;
        if (t <= pts.front().t) { x = pts.front().x; y = pts.front().y; z = pts.front().z; return true; }
        for (size_t i = 1; i < pts.size(); ++i) {
            if (t > pts[i].t) continue;
            const P& a = pts[i - 1];
            const P& b = pts[i];
            const float f = float((t - a.t) / std::max(1e-6, b.t - a.t));
            // A jump of more than 15 m between samples is a teleport (respawn, travel): no sliding through.
            const float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
            if (dx * dx + dy * dy + dz * dz > 225.f) { const P& n = f < 0.5f ? a : b; x = n.x; y = n.y; z = n.z; return true; }
            x = a.x + dx * f; y = a.y + dy * f; z = a.z + dz * f;
            return true;
        }
        x = pts.back().x; y = pts.back().y; z = pts.back().z;
        return true;
    }
};

// Checkpoints in route order: from the level start, the nearest one not taken yet, then the nearest to
// that, ... (as modemath::RouteLength walks them). order[i] = the place of checkpoint i on that walk.
struct V3 { float x, y, z; };
inline std::vector<int> CheckpointOrder(const V3& start, const std::vector<V3>& cps) {
    std::vector<int> order(cps.size(), -1);
    V3 at = start;
    for (int k = 0; k < int(cps.size()); ++k) {
        int best = -1;
        float bd = 0.f;
        for (size_t i = 0; i < cps.size(); ++i) {
            if (order[i] >= 0) continue;
            const float dx = cps[i].x - at.x, dy = cps[i].y - at.y, dz = cps[i].z - at.z, d = dx * dx + dy * dy + dz * dz;
            if (best < 0 || d < bd) { best = int(i); bd = d; }
        }
        order[size_t(best)] = k;
        at = cps[size_t(best)];
    }
    return order;
}
// The partner reached a checkpoint: my respawn moves there only if it is further along than mine.
inline bool MovesRespawn(int partnerOrder, int myFurthestOrder) { return partnerOrder > myFurthestOrder; }

} // namespace scit::gameplay::coopproto
