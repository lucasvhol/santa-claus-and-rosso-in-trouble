#include "core/instance.hpp"
#include "core/plugin_main.hpp"
#include "audio/audio_config.hpp"
#include "audio/music_player.hpp"
#include "core/leaderboard_guard.hpp"
#include "anim/anim_player.hpp"
#include "game/game_api.hpp"
#include "gameplay/camera_control.hpp"
#include "gameplay/gameplay_qol.hpp"
#include "gameplay/moves.hpp"
#include "gameplay/ride.hpp"
#include "gameplay/strafe.hpp"
#include "gameplay/travel.hpp"
#include "gameplay/random_chapter.hpp"
#include "menu/menu_files.hpp"
#include "menu/native_menu.hpp"
#include "diagnostics/logger.hpp"
#include "display/display_manager.hpp"
#include "hooks/hook_manager.hpp"
#include "input/controller_hooks.hpp"
#include "input/input_manager.hpp"
#include "overlay/overlay_renderer.hpp"
#include "performance/frame_limiter.hpp"
#include "performance/hitches.hpp"
#include "rendering/world_camera.hpp"

#include <sstream>

namespace scit::core {

PluginMain& PluginMain::Instance() {
    static PluginMain inst;
    return inst;
}

void PluginMain::EnsureInitialized(HMODULE self_module) {
    if (initialized_) return;
    initialized_ = true;

    wchar_t modPath[MAX_PATH] = {};
    if (self_module && GetModuleFileNameW(self_module, modPath, MAX_PATH) > 0) {
        std::wstring full(modPath);
        auto pos = full.find_last_of(L"\\/");
        base_dir_ = (pos != std::wstring::npos) ? full.substr(0, pos) : L".";
    } else {
        base_dir_ = L".";
    }

    config_path_ = base_dir_ + L"\\scit-enhanced.toml";
    auto cfgRes = LoadConfigFile(config_path_);
    config_ = cfgRes.config;

    instance::Detect();   // v15: a second copy beside the first (local co-op) gets its own log and saves
    file_window_mode_ = config_.window_mode;
    if (config_.coop_local) config_.window_mode = WindowMode::Windowed;   // two windows side by side

    const auto logLevel = diagnostics::ParseLogLevel(config_.log_level);
    diagnostics::Logger::Instance().Init(base_dir_ + (instance::Index() ? L"\\scit-enhanced.2.log" : L"\\scit-enhanced.log"), logLevel,
                                         config_.max_log_bytes);
    auto& log = diagnostics::Logger::Instance();

    log.Log(diagnostics::LogLevel::Info, "core", "SCIT HD Enhanced %s initializing", SCIT_ENHANCED_VERSION);
    for (const auto& w : cfgRes.warnings) {
        log.Log(diagnostics::LogLevel::Warn, "config", "%s", w.c_str());
    }

    build_info_ = DetectCurrentProcessBuild();
    log.Log(
        diagnostics::LogLevel::Info,
        "version",
        "Exe=%s | PE32=%d | Known=%d | Timestamp=%u | SHA256=%s",
        build_info_.build_label.c_str(),
        build_info_.is_valid_pe32 ? 1 : 0,
        build_info_.is_known_game_build ? 1 : 0,
        build_info_.timestamp,
        build_info_.sha256.c_str());

    if (!config_.enabled) {
        pass_through_ = true;
        log.Log(diagnostics::LogLevel::Info, "core", "Disabled via config; entering safe pass-through mode.");
        return;
    }

    if (build_info_.is_known_game_build) {
        pass_through_ = false;
        for (const auto& spec : GetKnownGameSignatures()) {
            auto res = AobScanner::ScanModule(build_info_, spec);
            log.Log(
                res.validated ? diagnostics::LogLevel::Info : diagnostics::LogLevel::Warn,
                "aob",
                "Signature %s: found=%d unique=%d validated=%d rva=0x%X",
                res.name.c_str(),
                res.found ? 1 : 0,
                res.unique ? 1 : 0,
                res.validated ? 1 : 0,
                static_cast<unsigned>(res.rva));
            signatures_.push_back(std::move(res));
        }
        input::ControllerHooks::Install(build_info_.module_base);
        instance::InstallSaveRedirect(build_info_.module_base);

        // Native "Mod Options" window + live gameplay / audio features.
        game::Init(build_info_.module_base, true);
        std::wstring gameDir = L".";
        {
            wchar_t exe[MAX_PATH] = {};
            if (GetModuleFileNameW(nullptr, exe, MAX_PATH) > 0) {
                std::wstring e(exe);
                const auto slash = e.find_last_of(L"\\/");
                if (slash != std::wstring::npos) gameDir = e.substr(0, slash);
            }
        }
        const auto menuFiles = menu::EnsureMenuFiles(gameDir);
        menu::Install(menuFiles.ok && menuFiles.native_window);
        gameplay::GameplayQol::Instance().InstallHooks();
        gameplay::CameraControl::Instance().InstallHook();
        gameplay::moves::Install();
        gameplay::ride::Install();
        gameplay::strafe::Install();
        rendering::world_camera::Install();
        anim::Install();
        gameplay::travel::Install();
        gameplay::random_chapter::Install();
    } else {
        pass_through_ = true;
        log.Log(diagnostics::LogLevel::Warn, "version", "Unknown executable build; engine hooks disabled (safe pass-through).");
    }

    audio::AudioMixer::Instance().InstallLate();
    audio::music::InstallLate();
    audio::AudioMixer::Instance().Apply(config_);

    display::DisplayManager::Instance().ApplyDpiAwareness(config_);
    display::DisplayManager::Instance().RefreshMonitors();
    performance::FrameLimiter::Instance().Initialize();

    const auto lb = EvaluateLeaderboardCompatibility(config_);
    log.Log(diagnostics::LogLevel::Info, "leaderboard", "Status: %s", lb.summary.c_str());
}

bool PluginMain::IsOverlayAllowed() const {
    if (!config_.enabled) return false;
    if (!pass_through_) return true;
    // Allow overlay in synthetic d3d9_harness for validation
    return build_info_.exe_path.find("d3d9_harness") != std::string::npos;
}

bool PluginMain::SaveConfig() const {
    if (config_path_.empty()) return false;
    if (instance::Index() != 0) return true;   // v15: the second copy never writes the toml
    ModConfig saved = config_;
    if (saved.coop_local) saved.window_mode = file_window_mode_;   // the forced window isn't the user's choice
    return SaveConfigFileAtomic(config_path_, saved);
}

bool PluginMain::ExportDiagnostics() const {
    std::ostringstream ss;
    ss << "Version: " << SCIT_ENHANCED_VERSION << "\n";
    ss << "Build: " << build_info_.build_label << " | SHA256: " << build_info_.sha256 << "\n";
    ss << "PassThrough: " << (pass_through_ ? "Yes" : "No") << "\n";
    ss << "Modules: " << build_info_.modules.size() << "\n";
    ss << "Hooks: " << hooks::HookManager::Instance().GetSnapshot().size() << "\n";
    return diagnostics::Logger::Instance().ExportDiagnosticReport(base_dir_ + L"\\scit-enhanced-diag.txt", ss.str());
}

void PluginMain::Shutdown() {
    if (!initialized_) return;
    performance::hitches::Summary();
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "core", "Shutting down SCIT HD Enhanced.");
    overlay::OverlayRenderer::Instance().Shutdown();
    input::InputManager::Instance().DetachWindow();
    display::DisplayManager::Instance().RestoreWindowStyle();
    performance::FrameLimiter::Instance().Shutdown();
    hooks::HookManager::Instance().ShutdownAll();
    diagnostics::Logger::Instance().Shutdown();
    initialized_ = false;
}

} // namespace scit::core
