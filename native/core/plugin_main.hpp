#pragma once

#include "core/aob_scanner.hpp"
#include "core/config.hpp"
#include "core/version_detect.hpp"

#include <windows.h>
#include <string>
#include <vector>

namespace scit::core {

class PluginMain {
public:
    static PluginMain& Instance();

    void EnsureInitialized(HMODULE self_module);
    void Shutdown();

    ModConfig& GetConfig() { return config_; }
    const ModConfig& GetConfig() const { return config_; }
    const BuildInfo& GetBuildInfo() const { return build_info_; }
    const std::vector<SignatureResult>& GetSignatureResults() const { return signatures_; }

    bool IsPassThroughMode() const { return pass_through_; }
    bool IsOverlayAllowed() const;
    bool SaveConfig() const;
    bool ExportDiagnostics() const;
    std::wstring GetBaseDirectory() const { return base_dir_; }

private:
    PluginMain() = default;

    bool initialized_ = false;
    bool pass_through_ = true;
    std::wstring base_dir_;
    std::wstring config_path_;
    ModConfig config_;
    WindowMode file_window_mode_ = WindowMode::Vanilla;   // v15: as in the toml (coop_local forces Windowed)
    BuildInfo build_info_;
    std::vector<SignatureResult> signatures_;
};

} // namespace scit::core
