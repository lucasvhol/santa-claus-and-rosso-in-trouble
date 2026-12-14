#include "performance/frame_limiter.hpp"

#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <vector>

namespace scit::performance {

FrameLimiter& FrameLimiter::Instance() {
    static FrameLimiter inst;
    return inst;
}

void FrameLimiter::Initialize() {
    LARGE_INTEGER f{};
    QueryPerformanceFrequency(&f);
    freq_ = f.QuadPart > 0 ? f.QuadPart : 10000000LL;
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    last_present_qpc_ = now.QuadPart;
    target_next_qpc_ = now.QuadPart;
    if (timeBeginPeriod(1) == TIMERR_NOERROR) {
        timer_period_set_ = true;
    }
}

void FrameLimiter::Shutdown() {
    if (timer_period_set_) {
        timeEndPeriod(1);
        timer_period_set_ = false;
    }
}

double FrameLimiter::ComputeTargetIntervalSeconds(int fps_limit, bool allow_unverified) {
    if (fps_limit <= 0) return 0.0;
    const int clamped = allow_unverified ? std::clamp(fps_limit, 30, 500) : std::clamp(fps_limit, 30, 150);
    return 1.0 / static_cast<double>(clamped);
}

void FrameLimiter::OnFrameEnd(const core::ModConfig& cfg) {
    if (freq_ == 0) Initialize();

    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);

    const double intervalSec = ComputeTargetIntervalSeconds(cfg.fps_limit, cfg.allow_unverified_fps);
    if (intervalSec > 0.0 && cfg.frame_pacing != core::FramePacingMode::None) {
        const int64_t intervalTicks = static_cast<int64_t>(intervalSec * static_cast<double>(freq_));
        if (target_next_qpc_ == 0 || now.QuadPart - target_next_qpc_ > intervalTicks * 2) {
            target_next_qpc_ = now.QuadPart + intervalTicks;
        } else {
            target_next_qpc_ += intervalTicks;
        }

        if (cfg.frame_pacing == core::FramePacingMode::Hybrid) {
            for (;;) {
                QueryPerformanceCounter(&now);
                const int64_t remaining = target_next_qpc_ - now.QuadPart;
                if (remaining <= 0) break;
                const double remMs = (static_cast<double>(remaining) * 1000.0) / static_cast<double>(freq_);
                if (remMs > 2.0) {
                    Sleep(1);
                } else {
                    YieldProcessor();
                }
            }
        } else if (cfg.frame_pacing == core::FramePacingMode::Sleep) {
            const int64_t remaining = target_next_qpc_ - now.QuadPart;
            if (remaining > 0) {
                const DWORD ms = static_cast<DWORD>((remaining * 1000LL) / freq_);
                if (ms > 0) Sleep(ms);
            }
            QueryPerformanceCounter(&now);
        }
    } else {
        target_next_qpc_ = now.QuadPart;
    }

    const double dtMs = (static_cast<double>(now.QuadPart - last_present_qpc_) * 1000.0) / static_cast<double>(freq_);
    last_present_qpc_ = now.QuadPart;

    if (dtMs > 0.0 && dtMs < 1000.0) {
        telemetry_.last_frame_ms = dtMs;
        telemetry_.history_ms[telemetry_.history_head] = static_cast<float>(dtMs);
        telemetry_.history_head = (telemetry_.history_head + 1) % FrameTelemetry::kHistorySize;

        double sum = 0.0;
        std::vector<float> sorted;
        sorted.reserve(FrameTelemetry::kHistorySize);
        for (float v : telemetry_.history_ms) {
            if (v > 0.0f) {
                sum += v;
                sorted.push_back(v);
            }
        }
        if (!sorted.empty()) {
            const double avgMs = sum / static_cast<double>(sorted.size());
            telemetry_.avg_fps = avgMs > 0.0 ? (1000.0 / avgMs) : 0.0;
            std::sort(sorted.begin(), sorted.end());
            const size_t p95Idx = std::min(sorted.size() - 1, (sorted.size() * 95) / 100);
            telemetry_.p95_frame_ms = sorted[p95Idx];
        }
    }
}

} // namespace scit::performance
