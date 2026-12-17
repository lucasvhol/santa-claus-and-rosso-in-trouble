#include "performance/frame_limiter.hpp"

#include <windows.h>
#include <mmsystem.h>

#include "performance/hitches.hpp"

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
    start_qpc_ = now.QuadPart;
    // Windows 10 1803 and later; Sleep(1) can take up to 15 ms when Windows ignores the request for a finer timer.
    if (!timer_) timer_ = CreateWaitableTimerExW(nullptr, nullptr, 0x2 /* CREATE_WAITABLE_TIMER_HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
    if (timeBeginPeriod(1) == TIMERR_NOERROR) {
        timer_period_set_ = true;
    }
}

void FrameLimiter::Shutdown() {
    if (timer_) { CloseHandle(timer_); timer_ = nullptr; }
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

    const double paceMs = PaceMs(ComputeTargetIntervalSeconds(cfg.fps_limit, cfg.allow_unverified_fps) * 1000.0, hitches::ScreenHz(), hitches::Vsync());
    if (paceMs > 0.0 && cfg.frame_pacing != core::FramePacingMode::None) {
        const double toMs = 1000.0 / static_cast<double>(freq_);
        const double until = pacer_.Next(static_cast<double>(now.QuadPart - start_qpc_) * toMs, paceMs);
        const double spinMs = cfg.frame_pacing == core::FramePacingMode::Hybrid ? (timer_ ? 1.0 : 2.0) : 0.0;
        for (;;) {
            const double left = until - static_cast<double>(now.QuadPart - start_qpc_) * toMs;
            if (left <= 0.0) break;
            if (left > spinMs + 0.1) {
                LARGE_INTEGER due{};
                due.QuadPart = -static_cast<LONGLONG>((left - spinMs) * 10000.0);   // 100 ns units, from now
                if (timer_ && SetWaitableTimer(timer_, &due, 0, nullptr, nullptr, FALSE)) WaitForSingleObject(timer_, 100);
                else Sleep(1);
                if (spinMs == 0.0) { QueryPerformanceCounter(&now); break; }
            } else {
                YieldProcessor();
            }
            QueryPerformanceCounter(&now);
        }
    } else {
        pacer_.Reset();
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
