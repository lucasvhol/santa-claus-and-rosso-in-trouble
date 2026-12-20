#pragma once
// Pure helpers of the game modes (unit-tested; no game access).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace scit::gameplay::modemath {

enum Rank { kS = 0, kA, kB, kC, kD };
inline const char* RankLetter(int r) {
    static const char* k[] = { "S", "A", "B", "C", "D" };
    return r >= 0 && r <= 4 ? k[r] : "-";
}

// Share found / defeated (0..1): S all, A >= 90 %, B >= 75 %, C >= 50 %, D below.
inline int RankFromShare(float share) {
    if (share >= 0.999f) return kS;
    if (share >= 0.90f) return kA;
    if (share >= 0.75f) return kB;
    if (share >= 0.50f) return kC;
    return kD;
}
// Hunt + Slay: the average share, but S needs both complete.
inline int RankFromBoth(float presents, float creatures) {
    const int r = RankFromShare((presents + creatures) * 0.5f);
    return r == kS && (presents < 0.999f || creatures < 0.999f) ? kA : r;
}
// A missing objective should not supply half the score for free.
inline int MixedRank(int found,int gifts,int defeated,int enemies){
    auto share=[](int count,int total){return std::clamp(float(count)/float(total),0.f,1.f);};
    if(gifts<=0)return enemies>0?RankFromShare(share(defeated,enemies)):kS;
    if(enemies<=0)return RankFromShare(share(found,gifts));
    return RankFromBoth(share(found,gifts),share(defeated,enemies));
}
// Time Attack: S at or under the target, A <= 1.2x, B <= 1.5x, C <= 2x, D slower.
inline int RankFromTime(double t, double target) {
    if (target <= 0.0) return kD;
    const double k = t / target;
    if (k <= 1.0) return kS;
    if (k <= 1.2) return kA;
    if (k <= 1.5) return kB;
    if (k <= 2.0) return kC;
    return kD;
}

struct P { float x, y, z; };
inline float Dist(const P& a, const P& b) {
    const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}
// The level's route: from the start through every checkpoint (always the nearest next) to the nearest exit.
inline float RouteLength(const P& start, std::vector<P> checkpoints, const std::vector<P>& exits) {
    float len = 0.f;
    P at = start;
    while (!checkpoints.empty()) {
        size_t best = 0;
        for (size_t i = 1; i < checkpoints.size(); ++i)
            if (Dist(at, checkpoints[i]) < Dist(at, checkpoints[best])) best = i;
        len += Dist(at, checkpoints[best]);
        at = checkpoints[best];
        checkpoints.erase(checkpoints.begin() + std::ptrdiff_t(best));
    }
    if (!exits.empty()) {
        float e = Dist(at, exits[0]);
        for (const P& x : exits) e = std::min(e, Dist(at, x));
        len += e;
    }
    return len;
}
// Target time for a route (s): the route winds about 1.5x the straight lines, run at 80 % of the Speedrunner
// style's speed (7.8 m/s), plus 5 s; x the player's factor.
constexpr float kRouteWinding = 1.5f, kRefSpeed = 7.8f * 0.8f, kTargetBase = 5.f;
inline double TargetTime(float route, float factor) {
    return (double(route) * kRouteWinding / kRefSpeed + kTargetBase) * double(factor);
}

inline std::string FormatTime(double t) {
    if (t < 0.0) t = 0.0;
    const int tenths = int(t * 10.0 + 0.5);
    char b[32];
    std::snprintf(b, sizeof b, "%d:%02d.%d", tenths / 600, (tenths / 10) % 60, tenths % 10);
    return b;
}

// Records: better = lower rank index; same rank -> faster.
inline bool Better(int rank, double t, int bestRank, double bestTime) {
    if (bestRank < 0) return true;
    if (rank != bestRank) return rank < bestRank;
    return t < bestTime;
}

} // namespace scit::gameplay::modemath
