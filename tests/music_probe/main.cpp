// Developer check (not in ctest; needs the game folder): opens the player's soundtrack files with the game's own
// fmod.dll exactly as the mod's music player does (148-byte FMOD_CREATESOUNDEXINFO, ignoresetfilesystem = 1),
// on a silent output. Prints the FMOD result and length of each file.
#include <windows.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {
using PFN_Create = int(__stdcall*)(void** system);
using PFN_SetOutput = int(__stdcall*)(void* system, int output);
using PFN_Init = int(__stdcall*)(void* system, int maxch, unsigned flags, void* extra);
using PFN_CreateStream = int(__stdcall*)(void* system, const char* name, unsigned mode, void* exinfo, void** sound);
using PFN_GetLength = int(__stdcall*)(void* sound, unsigned* len, unsigned unit);
using PFN_Release = int(__stdcall*)(void* p);

std::wstring FindGameDir() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring dir = exe;
    for (int up = 0; up < 6; ++up) {
        dir = dir.substr(0, dir.find_last_of(L"\\/"));
        if (GetFileAttributesW((dir + L"\\fmod.dll").c_str()) != INVALID_FILE_ATTRIBUTES) return dir;
    }
    return {};
}
} // namespace

int main() {
    const std::wstring game = FindGameDir();
    if (game.empty()) { std::printf("game folder (fmod.dll) not found\n"); return 1; }
    HMODULE fmod = LoadLibraryW((game + L"\\fmod.dll").c_str());
    if (!fmod) { std::printf("could not load fmod.dll\n"); return 1; }
    auto create = reinterpret_cast<PFN_Create>(GetProcAddress(fmod, "FMOD_System_Create"));
    auto setOutput = reinterpret_cast<PFN_SetOutput>(GetProcAddress(fmod, "FMOD_System_SetOutput"));
    auto init = reinterpret_cast<PFN_Init>(GetProcAddress(fmod, "FMOD_System_Init"));
    auto createStream = reinterpret_cast<PFN_CreateStream>(GetProcAddress(fmod,
        "?createStream@System@FMOD@@QAG?AW4FMOD_RESULT@@PBDIPAUFMOD_CREATESOUNDEXINFO@@PAPAVSound@2@@Z"));
    auto getLength = reinterpret_cast<PFN_GetLength>(GetProcAddress(fmod, "FMOD_Sound_GetLength"));
    auto release = reinterpret_cast<PFN_Release>(GetProcAddress(fmod, "FMOD_Sound_Release"));
    if (!create || !setOutput || !init || !createStream || !getLength || !release) { std::printf("missing exports\n"); return 1; }
    void* sys = nullptr;
    int r = create(&sys);
    if (r == 0) r = setOutput(sys, 2);   // FMOD_OUTPUTTYPE_NOSOUND
    if (r == 0) r = init(sys, 32, 0, nullptr);
    if (r != 0) { std::printf("FMOD init failed: %d\n", r); return 1; }

    int failures = 0, files = 0;
    for (const wchar_t* sub : { L"classic", L"midi", L"custom" }) {
        const std::wstring dir = game + L"\\scit-music\\" + sub;
        WIN32_FIND_DATAW fd{};
        HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) continue;
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            const std::wstring path = dir + L"\\" + fd.cFileName;
            char utf8[1024]{};
            WideCharToMultiByte(CP_UTF8, 0, path.c_str(), -1, utf8, sizeof utf8, nullptr, nullptr);
            uint8_t ex[148]{};
            *reinterpret_cast<int*>(ex) = 148;
            *reinterpret_cast<int*>(ex + 128) = 1;   // ignoresetfilesystem
            void* snd = nullptr;
            r = createStream(sys, utf8, 0x8 | 0x80 | 0x4000 | 0x1, ex, &snd);
            unsigned ms = 0;
            if (r == 0 && snd) getLength(snd, &ms, 1);
            std::printf("%-8ls %-70ls result %2d  %u:%02u\n", sub, fd.cFileName, r, ms / 60000, (ms / 1000) % 60);
            if (r != 0) ++failures;
            ++files;
            if (snd) release(snd);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    std::printf("%d files, %d failed\n", files, failures);
    return failures ? 2 : 0;
}
