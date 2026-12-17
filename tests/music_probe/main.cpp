// Developer check (not in ctest; needs the game folder): opens the player's soundtrack files with the game's own
// fmod.dll exactly as the mod's music player does (148-byte FMOD_CREATESOUNDEXINFO, ignoresetfilesystem = 1),
// on a silent output. Prints the FMOD result and length of each file.
#include "audio/music_player.hpp"
#include "core/plugin_main.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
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
// v36: `music_probe --switch`: the mod's own player on the real FMOD, through menus, levels and soundtracks. The slowest
// frame shows whether a change holds up the game. The "game track" is one of the player's files.
double Clock() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return double(c.QuadPart) / double(f.QuadPart);
}
bool g_level = false;
std::string g_gameFile;
PFN_CreateStream g_create = nullptr;
int __stdcall CreateOrGame(void* sys, const char* name, unsigned mode, void* ex, void** out) {
    if (!std::strstr(name, "playlist01")) return g_create(sys, name, mode, ex, out);
    uint8_t own[148]{};
    *reinterpret_cast<int*>(own) = 148;
    *reinterpret_cast<int*>(own + 128) = 1;
    return g_create(sys, g_gameFile.c_str(), 0x8 | 0x80 | 0x2, own, out);
}
std::map<void*, bool> g_paused;   // every channel played, and whether it is paused now
int(__stdcall* g_realPlay)(void*, void*, void*, int, void**) = nullptr;
int(__stdcall* g_realPause)(void*, int) = nullptr;
int __stdcall PlayNote(void* sys, void* snd, void* group, int paused, void** ch) { const int r = g_realPlay(sys, snd, group, paused & 0xFF, ch); if (!r) g_paused[*ch] = (paused & 0xFF) != 0; return r; }
int __stdcall PauseNote(void* ch, int paused) { g_paused[ch] = (paused & 0xFF) != 0; return g_realPause(ch, paused & 0xFF); }
std::vector<scit::audio::music::Track> Files(const std::wstring& dir) {
    std::vector<scit::audio::music::Track> v;
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return v;
    do if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) v.push_back({ dir + L"\\" + fd.cFileName, std::wstring(fd.cFileName).find(L"Menu") != std::wstring::npos });
    while (FindNextFileW(h, &fd));
    FindClose(h);
    return v;
}
int Switches(HMODULE fmod, const std::wstring& game, void* sys) {
    namespace mu = scit::audio::music;
    auto at = [&](const char* n) { return reinterpret_cast<uintptr_t>(GetProcAddress(fmod, n)); };
    g_create = reinterpret_cast<PFN_CreateStream>(at("?createStream@System@FMOD@@QAG?AW4FMOD_RESULT@@PBDIPAUFMOD_CREATESOUNDEXINFO@@PAPAVSound@2@@Z"));
    // The C++ functions, as in the mod: their bools are one byte, the C ones' four.
    static mu::TestHooks h{ reinterpret_cast<uintptr_t>(&CreateOrGame), at("?playSound@System@FMOD@@QAG?AW4FMOD_RESULT@@PAVSound@2@PAVChannelGroup@2@_NPAPAVChannel@2@@Z"),
                            at("?stop@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@XZ"), at("?isPlaying@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@PA_N@Z"), at("?setMode@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@I@Z"), at("?release@Sound@FMOD@@QAG?AW4FMOD_RESULT@@XZ"), at("?setPaused@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@_N@Z"),
                            at("?getVolume@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@PAM@Z"), at("?setVolume@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@M@Z"), at("?getPosition@Channel@FMOD@@QAG?AW4FMOD_RESULT@@PAII@Z"), at("?setPosition@Channel@FMOD@@QAG?AW4FMOD_RESULT@@II@Z"), at("FMOD_Sound_GetLength"),
                            at("?getOpenState@Sound@FMOD@@QAG?AW4FMOD_RESULT@@PAW4FMOD_OPENSTATE@@PAIPA_N2@Z"), &Clock, [] { return g_level; }, Files(game + L"\\scit-music\\classic"),
                            Files(game + L"\\scit-music\\midi"), true };
    for (uintptr_t f : { h.play, h.stop, h.isPlaying, h.setMode, h.release, h.setPaused, h.getVolume, h.setVolume, h.getPosition, h.setPosition, h.getLength, h.openState })
        if (!f) { std::printf("missing exports\n"); return 1; }
    if (h.classic.size() < 2 || h.midi.empty()) { std::printf("needs files in scit-music\\classic and midi\n"); return 1; }
    char utf8[1024]{};
    WideCharToMultiByte(CP_UTF8, 0, h.classic[0].path.c_str(), -1, utf8, sizeof utf8, nullptr, nullptr);
    g_gameFile = utf8;
    g_realPlay = reinterpret_cast<decltype(g_realPlay)>(h.play);
    g_realPause = reinterpret_cast<decltype(g_realPause)>(h.setPaused);
    h.play = reinterpret_cast<uintptr_t>(&PlayNote);
    h.setPaused = reinterpret_cast<uintptr_t>(&PauseNote);
    auto alive = reinterpret_cast<int(__stdcall*)(void*, bool*)>(h.isPlaying);
    auto where = reinterpret_cast<int(__stdcall*)(void*, unsigned*, unsigned)>(h.getPosition);
    mu::UseForTests(h);
    auto update = reinterpret_cast<int(__stdcall*)(void*)>(GetProcAddress(fmod, "FMOD_System_Update"));
    auto group = reinterpret_cast<int(__stdcall*)(void*, const char*, void**)>(GetProcAddress(fmod, "FMOD_System_CreateChannelGroup"));
    auto pause = reinterpret_cast<int(__stdcall*)(void*, int)>(h.setPaused);
    void *g = nullptr, *sound = nullptr, *ch = nullptr;
    group(sys, "music", &g);
    auto& cfg = scit::core::PluginMain::Instance().GetConfig();
    cfg.music_source = mu::kClassic;
    mu::TestCreate(sys, "x/audio/music/playlist01.mp3", &sound);
    mu::TestPlay(sys, sound, g, &ch);
    pause(ch, 0);
    double worst = 0;
    int bad = 0;
    auto run = [&](const char* what, double seconds) {
        double slow = 0;
        for (const double end = Clock() + seconds; Clock() < end; Sleep(5)) {
            const double t = Clock();
            mu::TestTick();
            update(sys);
            slow = (std::max)(slow, Clock() - t);
        }
        int on = 0;
        unsigned ms = 0;
        for (auto& [c, paused] : g_paused) { bool a = false; if (!paused && alive(c, &a) == 0 && a) { ++on; where(c, &ms, 1); } }
        const bool ok = on == 1 && slow < 0.004;
        bad += !ok;
        worst = (std::max)(worst, slow);
        std::printf("  %-34s slowest frame %6.2f ms, %d heard, at %5.1f s%s\n", what, slow * 1000, on, ms / 1000.0, ok ? "" : "  WRONG");
    };
    run("menu", 2);
    for (int i = 0; i < 3; ++i) {
        g_level = true;
        run("into a level", 2.5);
        g_level = false;
        run("back to the menu", 2.5);
    }
    g_level = true;
    for (int s : { mu::kMidi, mu::kGame, mu::kClassic, mu::kGame, mu::kMidi, mu::kClassic }) {
        cfg.music_source = s;
        run(s == mu::kMidi ? "soundtrack: MIDI" : s == mu::kGame ? "soundtrack: Game" : "soundtrack: Classic", 2.5);
    }
    std::printf("slowest frame of all: %.2f ms, %d wrong\n", worst * 1000, bad);
    return bad ? 2 : 0;
}
} // namespace

int main(int argc, char** argv) {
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

    if (argc > 1 && std::strcmp(argv[1], "--switch") == 0) return Switches(fmod, game, sys);

    // v35: a track goes on from a remembered place, as the music player does it: paused, moved, then on.
    using PFN_Play = int(__stdcall*)(void* system, void* sound, void* group, int paused, void** channel);
    using PFN_Seek = int(__stdcall*)(void* channel, unsigned v, unsigned unit);
    using PFN_Pos = int(__stdcall*)(void* channel, unsigned* v, unsigned unit);
    using PFN_Pause = int(__stdcall*)(void* channel, int paused);
    using PFN_Update = int(__stdcall*)(void* system);
    auto play = reinterpret_cast<PFN_Play>(GetProcAddress(fmod, "?playSound@System@FMOD@@QAG?AW4FMOD_RESULT@@PAVSound@2@PAVChannelGroup@2@_NPAPAVChannel@2@@Z"));
    auto seek = reinterpret_cast<PFN_Seek>(GetProcAddress(fmod, "?setPosition@Channel@FMOD@@QAG?AW4FMOD_RESULT@@II@Z"));
    auto pos = reinterpret_cast<PFN_Pos>(GetProcAddress(fmod, "?getPosition@Channel@FMOD@@QAG?AW4FMOD_RESULT@@PAII@Z"));
    auto pause = reinterpret_cast<PFN_Pause>(GetProcAddress(fmod, "?setPaused@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@_N@Z"));
    auto update = reinterpret_cast<PFN_Update>(GetProcAddress(fmod, "FMOD_System_Update"));
    if (!play || !seek || !pos || !pause || !update) { std::printf("missing exports\n"); return 1; }

    int failures = 0, files = 0;
    for (const wchar_t* sub : { L"classic", L"midi", L"custom", L"carols" }) {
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
            if (r == 0 && snd) {
                void* ch = nullptr;
                const unsigned to = ms * 2 / 3;
                unsigned at = 0, later = 0;
                const DWORD t0 = GetTickCount();
                int e = play(sys, snd, nullptr, 1, &ch);
                if (!e) e = seek(ch, to, 1);
                if (!e) e = pause(ch, 0);
                const DWORD took = GetTickCount() - t0;
                if (!e) e = pos(ch, &at, 1);
                for (int i = 0; i < 25; ++i) { update(sys); Sleep(20); }
                if (!e) e = pos(ch, &later, 1);
                const bool ok = !e && at + 100 >= to && at <= to + 300 && later > at + 250 && later < at + 1200;
                std::printf("         from %u ms: at %u, half a second later %u (%lu ms to start)%s\n", to, at, later, took, ok ? "" : "  WRONG");
                if (!ok) ++failures;
            }
            if (r != 0) ++failures;
            ++files;
            if (snd) release(snd);
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    std::printf("%d files, %d failed\n", files, failures);
    return failures ? 2 : 0;
}
