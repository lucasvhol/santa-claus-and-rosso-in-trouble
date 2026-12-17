#include "performance/hitches.hpp"

#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "menu/native_menu.hpp"
#include "performance/pacer.hpp"

#include <windows.h>
#include <intrin.h>

#include <algorithm>
#include <atomic>

namespace scit::performance::hitches {
namespace {

constexpr int kMaxLines = 60;

std::atomic<int> g_made[3];
int g_hz = 0;
bool g_vsync = false;
HitchMeter g_meter;
int g_lines = 0;
int g_skip = 0;              // pictures left to ignore after a load or a pause
void* g_level = nullptr;
double g_total = 0.0, g_worst = 0.0;
int g_frames = 0, g_by[4] = {};
uint64_t g_cycles = 0, g_tsc = 0, g_reads = 0, g_readBytes = 0;

bool Foreground() {
    DWORD pid = 0;
    if (const HWND w = GetForegroundWindow()) GetWindowThreadProcessId(w, &pid);
    return pid == GetCurrentProcessId();
}

} // namespace

void Created(Made what) { ++g_made[int(what)]; }

void ScreenSet(int hz, bool vsync) {
    if (hz != g_hz || vsync != g_vsync)
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "frames", "screen %d Hz, vsync %s", hz, vsync ? "on" : "off");
    g_hz = hz;
    g_vsync = vsync;
}
int ScreenHz() { return g_hz; }
bool Vsync() { return g_vsync; }

void Summary() {
    if (g_frames > 600) {
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "frames",
            "%.0f s played at %.1f pictures a second, %d stutters (game %d, mod %d, screen %d, limiter %d), the longest %.0f ms",
            g_total / 1000.0, g_frames * 1000.0 / g_total, g_by[0] + g_by[1] + g_by[2] + g_by[3], g_by[0], g_by[1], g_by[2], g_by[3], g_worst);
    }
    g_total = g_worst = 0.0;
    g_frames = 0;
    for (int& n : g_by) n = 0;
}

void Frame(double game, double modBefore, double modAfter, double screen, double limiter) {
    const double mod = modBefore + modAfter;
    // What this thread and the disk did since the last picture.
    ULONG64 cycles = 0;
    QueryThreadCycleTime(GetCurrentThread(), &cycles);
    const uint64_t tsc = __rdtsc();
    IO_COUNTERS io{};
    GetProcessIoCounters(GetCurrentProcess(), &io);
    const double busy = g_tsc && tsc > g_tsc ? double(cycles - g_cycles) / double(tsc - g_tsc) : 0.0;
    const unsigned reads = unsigned(io.ReadOperationCount - g_reads), kb = unsigned((io.ReadTransferCount - g_readBytes) / 1024);
    g_cycles = cycles; g_tsc = tsc; g_reads = io.ReadOperationCount; g_readBytes = io.ReadTransferCount;
    int made[3];
    for (int i = 0; i < 3; ++i) made[i] = g_made[i].exchange(0);
    const double logMs = diagnostics::Logger::Instance().TakeWriteMs();

    const bool inLevel = game::Ready() && game::InLevel();
    void* level = inLevel ? game::Level() : nullptr;
    if (level != g_level) {
        Summary();
        g_level = level;
        g_meter.Reset();
        g_skip = 200;
    }
    if (!inLevel) return;
    if (game::Paused() || menu::IsOpen()) { g_skip = std::max(g_skip, 30); return; }
    const double parts[4] = { game, mod, screen, limiter };
    const double ms = game + mod + screen + limiter;
    if (g_skip > 0) { --g_skip; return; }
    const double usual = g_meter.Usual();
    const bool hitch = g_meter.Feed(ms);
    ++g_frames;
    g_total += ms;
    if (!hitch || !Foreground()) return;
    g_worst = std::max(g_worst, ms);
    int most = 0;
    for (int i = 1; i < 4; ++i) if (parts[i] > parts[most]) most = i;
    ++g_by[most];
    if (++g_lines > kMaxLines) return;
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "frames",
        "stutter: %.1f ms (usually %.1f): game %.1f, mod %.1f + %.1f, screen %.1f, limiter %.1f; thread busy %.0f%%, log %.1f ms, %u reads (%u KB), new: %d textures, %d buffers, %d shaders",
        ms, usual, game, modBefore, modAfter, screen, limiter, busy * 100.0, logMs, reads, kb, made[0], made[1], made[2]);
}

} // namespace scit::performance::hitches
