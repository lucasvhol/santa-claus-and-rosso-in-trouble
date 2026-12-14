#pragma once

#include "core/version_detect.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace scit::core {

struct SignatureSpec {
    std::string name;
    std::string section; // e.g. ".text", or "" for all sections
    std::string pattern; // e.g. "F3 0F 10 05 ?? ?? ?? ?? F3 0F 10 4D 08"
    int32_t offset = 0;  // relative adjustment to matched address
    std::vector<uint8_t> expected_bytes; // optional sanity check at resolved address
};

struct SignatureResult {
    std::string name;
    bool found = false;
    bool unique = false;
    bool validated = false;
    size_t match_count = 0;
    uintptr_t address = 0;
    uintptr_t rva = 0;
};

class AobScanner {
public:
    static std::optional<std::vector<std::optional<uint8_t>>> ParsePattern(const std::string& pattern);
    static std::vector<uintptr_t> ScanRange(const uint8_t* base, size_t size, const std::string& pattern);
    static SignatureResult ScanModule(const BuildInfo& build, const SignatureSpec& spec);
};

std::vector<SignatureSpec> GetKnownGameSignatures();

} // namespace scit::core
