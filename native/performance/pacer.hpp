#pragma once

// v43: when the next picture may start. Pure arithmetic in milliseconds, so the tests can run it.
// The limiter before v43 kept a fixed grid. Next to vsync (a screen a little slower than the limit) it fell behind that grid, and
// after two pictures' worth it started over with a full wait right after the screen's refresh: that picture missed the next refresh.
#include <algorithm>

namespace scit::performance {

// The time between pictures. With vsync on a screen that runs at about the limit, the screen sets the pace; the limiter is only a
// cap a little above it, so the two never argue about the same few microseconds.
inline double PaceMs(double limitMs, int screenHz, bool vsync) {
    if (limitMs <= 0.0) return 0.0;
    const double hz = double(screenHz), limit = 1000.0 / limitMs;
    return vsync && hz > limit * 0.98 && hz < limit * 1.02 ? limitMs * 0.97 : limitMs;
}

class Pacer {
public:
    // A picture was shown at `now`. Returns when the next one may start (<= now: at once).
    // A late picture may be caught up by half a picture at most, and is never followed by an extra wait.
    double Next(double now, double paceMs) {
        target_ = started_ ? std::max(target_ + paceMs, now - paceMs * 0.5) : now;
        if (target_ > now + paceMs) target_ = now + paceMs;
        started_ = true;
        return target_;
    }
    void Reset() { started_ = false; }

private:
    double target_ = 0.0;
    bool started_ = false;
};

// Finds the pictures that took much longer than usual.
class HitchMeter {
public:
    bool Feed(double ms) {
        if (count_ < 30) {   // learns what is usual first
            usual_ += (std::min(ms, 50.0) - usual_) / double(++count_);
            return false;
        }
        const bool hitch = ms > usual_ * 1.6 && ms > usual_ + 4.0;
        usual_ += (std::min(ms, usual_ * 1.6) - usual_) * 0.02;
        return hitch;
    }
    double Usual() const { return usual_; }
    void Reset() { count_ = 0; usual_ = 0.0; }

private:
    double usual_ = 0.0;
    int count_ = 0;
};

} // namespace scit::performance
