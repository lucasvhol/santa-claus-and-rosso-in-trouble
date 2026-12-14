#include "core/version_detect.hpp"

#include <windows.h>
#include <bcrypt.h>
#include <tlhelp32.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <fstream>

namespace scit::core {

namespace {

std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    if (len <= 0) return {};
    std::string out(static_cast<size_t>(len), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), len, nullptr, nullptr);
    return out;
}

std::string BytesToHex(const uint8_t* bytes, size_t len) {
    static constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.reserve(len * 2);
    for (size_t i = 0; i < len; ++i) {
        out.push_back(kHex[(bytes[i] >> 4) & 0xF]);
        out.push_back(kHex[bytes[i] & 0xF]);
    }
    return out;
}

} // namespace

std::string ComputeBufferSha256(const uint8_t* data, size_t size) {
    if (!data || size == 0) return {};

    BCRYPT_ALG_HANDLE hAlg = nullptr;
    BCRYPT_HASH_HANDLE hHash = nullptr;
    if (BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) {
        return {};
    }

    std::string result;
    DWORD hashLen = 0, cbData = 0;
    if (BCryptGetProperty(hAlg, BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&hashLen), sizeof(hashLen), &cbData, 0) == 0 &&
        BCryptCreateHash(hAlg, &hHash, nullptr, 0, nullptr, 0, 0) == 0) {
        if (BCryptHashData(hHash, const_cast<PUCHAR>(data), static_cast<ULONG>(size), 0) == 0) {
            std::vector<uint8_t> digest(hashLen);
            if (BCryptFinishHash(hHash, digest.data(), hashLen, 0) == 0) {
                result = BytesToHex(digest.data(), digest.size());
            }
        }
        BCryptDestroyHash(hHash);
    }
    BCryptCloseAlgorithmProvider(hAlg, 0);
    return result;
}

std::string ComputeFileSha256(const std::wstring& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return {};
    const auto endPos = file.tellg();
    if (endPos <= 0) return {};
    std::vector<uint8_t> buf(static_cast<size_t>(endPos));
    file.seekg(0, std::ios::beg);
    if (!file.read(reinterpret_cast<char*>(buf.data()), endPos)) return {};
    return ComputeBufferSha256(buf.data(), buf.size());
}

BuildInfo InspectPeBuffer(const uint8_t* data, size_t size, const std::string& label) {
    BuildInfo info;
    info.exe_path = label;
    if (!data || size < sizeof(IMAGE_DOS_HEADER)) return info;

    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(data);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return info;
    if (dos->e_lfanew <= 0 || static_cast<size_t>(dos->e_lfanew) + sizeof(IMAGE_NT_HEADERS32) > size) return info;

    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(data + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return info;
    if (nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386) return info;
    if (nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) return info;

    info.is_valid_pe32 = true;
    info.timestamp = nt->FileHeader.TimeDateStamp;
    info.entry_point_rva = nt->OptionalHeader.AddressOfEntryPoint;
    info.image_size = nt->OptionalHeader.SizeOfImage;
    info.module_base = reinterpret_cast<uintptr_t>(data);

    const auto* sec = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        char nameBuf[9] = {};
        std::memcpy(nameBuf, sec[i].Name, 8);
        PeSectionInfo s;
        s.name = nameBuf;
        s.va = info.module_base + sec[i].VirtualAddress;
        s.virtual_size = sec[i].Misc.VirtualSize;
        s.characteristics = sec[i].Characteristics;
        info.sections.push_back(std::move(s));
    }

    info.sha256 = ComputeBufferSha256(data, size);
    if (info.sha256 == kKnownExeSha256_20230706 && info.timestamp == kKnownTimestamp_20230706) {
        info.is_known_game_build = true;
        info.build_label = "Steam HD (2023-07-06)";
    } else {
        info.build_label = "Unknown PE32";
    }
    return info;
}

BuildInfo DetectCurrentProcessBuild() {
    BuildInfo info;
    HMODULE hMod = GetModuleHandleW(nullptr);
    if (!hMod) return info;

    wchar_t pathBuf[MAX_PATH] = {};
    DWORD pathLen = GetModuleFileNameW(hMod, pathBuf, MAX_PATH);
    std::wstring exePathW(pathBuf, pathLen);
    info.exe_path = WideToUtf8(exePathW);
    info.module_base = reinterpret_cast<uintptr_t>(hMod);

    const auto* base = reinterpret_cast<const uint8_t*>(hMod);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return info;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386) return info;

    info.is_valid_pe32 = true;
    info.timestamp = nt->FileHeader.TimeDateStamp;
    info.entry_point_rva = nt->OptionalHeader.AddressOfEntryPoint;
    info.image_size = nt->OptionalHeader.SizeOfImage;

    const auto* sec = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        char nameBuf[9] = {};
        std::memcpy(nameBuf, sec[i].Name, 8);
        PeSectionInfo s;
        s.name = nameBuf;
        s.va = info.module_base + sec[i].VirtualAddress;
        s.virtual_size = sec[i].Misc.VirtualSize;
        s.characteristics = sec[i].Characteristics;
        info.sections.push_back(std::move(s));
    }

    info.sha256 = ComputeFileSha256(exePathW);
    if (info.sha256 == kKnownExeSha256_20230706 && info.timestamp == kKnownTimestamp_20230706) {
        info.is_known_game_build = true;
        info.build_label = "Steam HD (2023-07-06)";
    } else {
        std::string fname = info.exe_path;
        auto pos = fname.find_last_of("\\/");
        if (pos != std::string::npos) fname = fname.substr(pos + 1);
        info.build_label = "Unknown (" + fname + ")";
    }

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (snap != INVALID_HANDLE_VALUE) {
        MODULEENTRY32W me{};
        me.dwSize = sizeof(me);
        if (Module32FirstW(snap, &me)) {
            do {
                LoadedModuleInfo lm;
                lm.name = WideToUtf8(me.szModule);
                lm.base = reinterpret_cast<uintptr_t>(me.modBaseAddr);
                lm.size = me.modBaseSize;
                info.modules.push_back(std::move(lm));
            } while (Module32NextW(snap, &me));
        }
        CloseHandle(snap);
    }

    return info;
}

} // namespace scit::core
