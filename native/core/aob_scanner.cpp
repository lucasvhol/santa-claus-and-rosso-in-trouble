#include "core/aob_scanner.hpp"

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <sstream>

namespace scit::core {

std::optional<std::vector<std::optional<uint8_t>>> AobScanner::ParsePattern(const std::string& pattern) {
    std::vector<std::optional<uint8_t>> parsed;
    std::istringstream iss(pattern);
    std::string tok;
    while (iss >> tok) {
        if (tok == "?" || tok == "??") {
            parsed.push_back(std::nullopt);
            continue;
        }
        if (tok.size() != 2 ||
            !std::isxdigit(static_cast<unsigned char>(tok[0])) ||
            !std::isxdigit(static_cast<unsigned char>(tok[1]))) {
            return std::nullopt;
        }
        uint8_t val = static_cast<uint8_t>(std::strtoul(tok.c_str(), nullptr, 16));
        parsed.push_back(val);
    }
    if (parsed.empty()) return std::nullopt;
    return parsed;
}

std::vector<uintptr_t> AobScanner::ScanRange(const uint8_t* base, size_t size, const std::string& pattern) {
    std::vector<uintptr_t> matches;
    if (!base || size == 0) return matches;
    auto pat = ParsePattern(pattern);
    if (!pat || pat->size() > size) return matches;

    const size_t patLen = pat->size();
    const size_t limit = size - patLen;
    for (size_t i = 0; i <= limit; ++i) {
        bool ok = true;
        for (size_t j = 0; j < patLen; ++j) {
            if ((*pat)[j].has_value() && base[i + j] != *(*pat)[j]) {
                ok = false;
                break;
            }
        }
        if (ok) {
            matches.push_back(reinterpret_cast<uintptr_t>(base + i));
        }
    }
    return matches;
}

SignatureResult AobScanner::ScanModule(const BuildInfo& build, const SignatureSpec& spec) {
    SignatureResult res;
    res.name = spec.name;
    if (!build.is_valid_pe32) return res;

    std::vector<uintptr_t> allMatches;
    for (const auto& sec : build.sections) {
        if (!spec.section.empty() && sec.name != spec.section) continue;
        if (sec.va == 0 || sec.virtual_size == 0) continue;
        auto found = ScanRange(reinterpret_cast<const uint8_t*>(sec.va), sec.virtual_size, spec.pattern);
        allMatches.insert(allMatches.end(), found.begin(), found.end());
    }

    res.match_count = allMatches.size();
    res.found = !allMatches.empty();
    res.unique = (allMatches.size() == 1);

    if (res.unique) {
        res.address = static_cast<uintptr_t>(static_cast<intptr_t>(allMatches[0]) + spec.offset);
        res.rva = res.address - build.module_base;
        if (spec.expected_bytes.empty()) {
            res.validated = true;
        } else {
            const auto* ptr = reinterpret_cast<const uint8_t*>(res.address);
            res.validated = (std::memcmp(ptr, spec.expected_bytes.data(), spec.expected_bytes.size()) == 0);
        }
    }
    return res;
}

std::vector<SignatureSpec> GetKnownGameSignatures() {
    // Grounded in Phase 0 static analysis of SantaClausInTrouble.exe (2023-07-06)
    return {
        {
            "FrameUpdate_DeltaClamp",
            ".text",
            "F3 0F 10 05 ?? ?? ?? ?? F3 0F 10 4D 08 0F 2F C1 F3 0F 11 85 ?? ?? ?? ?? 77 14",
            0,
            {0xF3, 0x0F, 0x10, 0x05},
        },
        {
            "Direct3DCreate9_Thunk",
            ".text",
            "FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? FF 25 ?? ?? ?? ?? CC",
            0,
            {0xFF, 0x25},
        },
        {
            "WinMain_SteamAPI_Init",
            ".text",
            "6A 00 FF 15 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 84 C0 75 1C",
            0,
            {0x6A, 0x00, 0xFF, 0x15},
        },
    };
}

} // namespace scit::core
