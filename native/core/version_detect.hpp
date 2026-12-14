#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace scit::core {

struct PeSectionInfo {
    std::string name;
    uintptr_t va = 0;
    uint32_t virtual_size = 0;
    uint32_t characteristics = 0;
};

struct LoadedModuleInfo {
    std::string name;
    uintptr_t base = 0;
    uint32_t size = 0;
};

struct BuildInfo {
    bool is_valid_pe32 = false;
    bool is_known_game_build = false;
    std::string build_label = "unknown";
    std::string exe_path;
    std::string sha256;
    uintptr_t module_base = 0;
    uint32_t image_size = 0;
    uint32_t timestamp = 0;
    uint32_t entry_point_rva = 0;
    std::vector<PeSectionInfo> sections;
    std::vector<LoadedModuleInfo> modules;
};

inline constexpr const char* kKnownExeSha256_20230706 =
    "d530f6661d004cfad35792063423ba7ebd527c985ed20bfa287a3e93499ea6e9";
inline constexpr uint32_t kKnownTimestamp_20230706 = 1688678198u;

BuildInfo DetectCurrentProcessBuild();
BuildInfo InspectPeBuffer(const uint8_t* data, size_t size, const std::string& label = "");
std::string ComputeFileSha256(const std::wstring& path);
std::string ComputeBufferSha256(const uint8_t* data, size_t size);

} // namespace scit::core
