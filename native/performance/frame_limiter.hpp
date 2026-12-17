#pragma once

#include "core/config.hpp"
#include "performance/pacer.hpp"

#include <array>
#include <cstdint>

namespace scit::performance {

struct FrameTelemetry {
    double last_frame_ms = 0.0;
    double avg_fps = 0.0;
    double p95_frame_ms = 0.0;
    static constexpr size_t kHistorySize = 120;
    std::array<float, kHistorySize> history_ms{};
    size_t history_head = 0;
};

class FrameLimiter {
public:
    static FrameLimiter& Instance();

    void Initialize();
    void Shutdown();

    void OnFrameEnd(const core::ModConfig& cfg);
    const FrameTelemetry& GetTelemetry() const { return telemetry_; }

    static double ComputeTargetIntervalSeconds(int fps_limit, bool allow_unverified);

private:
    FrameLimiter() = default;

    int64_t freq_ = 0;
    int64_t last_present_qpc_ = 0;
    int64_t start_qpc_ = 0;
    Pacer pacer_;
    void* timer_ = nullptr;   // a precise Windows timer; null on systems without it (then Sleep(1))
    bool timer_period_set_ = false;
    FrameTelemetry telemetry_{};
};

} // namespace scit::performance
