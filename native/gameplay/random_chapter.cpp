// v9 Random chapter, the game side. See random_chapter.hpp.
#include "gameplay/random_chapter.hpp"
#include "core/config.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/modes.hpp"
#include "menu/native_menu.hpp"

#include <Windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace scit::gameplay::random_chapter {
namespace {

using diagnostics::LogLevel;

void Log(const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(LogLevel::Info, "random", "%s", buf);
}

std::wstring GameDir() {
    wchar_t exe[MAX_PATH]{};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring d = exe;
    return d.substr(0, d.find_last_of(L"\\/"));
}
std::wstring Bin() { return GameDir() + L"\\bin_win32"; }
std::wstring Staging() { return Bin() + L"\\random_next"; }
std::wstring LevelsDir() { return Bin() + L"\\levels"; }
std::wstring TexDir() { return Bin() + L"\\textures"; }
std::wstring CurrentInfoPath() { return LevelsDir() + L"\\random_chapter.txt"; }
std::wstring RecentPath() { return LevelsDir() + L"\\random_recent.txt"; }
std::wstring Builder() { return GameDir() + L"\\scit-random.exe"; }
bool Exists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

// chapter.txt, as scit-random.exe writes it.
struct Info {
    uint32_t seed = 0;
    std::string sections;
    float exit[5][3] = {};
    bool exitKnown[5] = {};
};
bool ReadInfo(const std::wstring& path, Info& out) {
    std::ifstream in(path);
    if (!in) return false;
    out = Info{};
    for (std::string line; std::getline(in, line);) {
        std::istringstream ss(line);
        std::string key;
        ss >> key;
        if (key == "seed") ss >> std::hex >> out.seed;
        else if (key == "sections") ss >> out.sections;
        else if (key == "exit") {
            int n = 0;
            float x = 0, y = 0, z = 0;
            if (ss >> n >> x >> y >> z && n >= 601 && n <= 604) {
                out.exit[n - 600][0] = x; out.exit[n - 600][1] = y; out.exit[n - 600][2] = z;
                out.exitKnown[n - 600] = true;
            }
        }
    }
    return out.seed != 0;
}

bool g_init = false;
HANDLE g_proc = nullptr;
double g_procStart = 0.0, g_retryAt = 0.0, g_lastNow = 0.0;
int g_fails = 0;
bool g_ready = false;        // a chapter waits in random_next
bool g_noBuilder = false;
Info g_current;              // the chapter in bin_win32\levels
std::string g_notice;
double g_noticeUntil = 0.0;
bool g_skipPending = false;

void Notify(const std::string& text, double seconds) {
    g_notice = text;
    g_noticeUntil = g_lastNow + seconds;
}

std::string LastLogLine() {
    std::ifstream in(Staging() + L"\\build.log");
    std::string line, last;
    while (std::getline(in, line)) if (!line.empty()) last = line;
    return last;
}

void Launch(double now) {
    if (!Exists(Builder())) {
        if (!g_noBuilder) Log("scit-random.exe is missing next to the game: the Random chapter can't be built");
        g_noBuilder = true;
        return;
    }
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    const uint32_t seed = uint32_t(t.QuadPart ^ (t.QuadPart >> 32) ^ GetTickCount() ^ 0x5A17u) | 1u;
    CreateDirectoryW(Bin().c_str(), nullptr);
    CreateDirectoryW(Staging().c_str(), nullptr);
    wchar_t seedHex[16];
    swprintf_s(seedHex, L"%08X", seed);
    std::wstring cmd = L"\"" + Builder() + L"\" \"" + GameDir() + L"\" " + seedHex + L" \"" + Staging() + L"\" \"" + RecentPath() + L"\"";
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(Builder().c_str(), cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, nullptr,
                        GameDir().c_str(), &si, &pi)) {
        ++g_fails;
        g_retryAt = now + 30.0 * g_fails;
        Log("could not start scit-random.exe (error %lu)", GetLastError());
        return;
    }
    CloseHandle(pi.hThread);
    g_proc = pi.hProcess;
    g_procStart = now;
    Log("building the next chapter in the background (seed %08X)", seed);
}

void Watch(double now) {
    if (!g_proc) return;
    if (WaitForSingleObject(g_proc, 0) != WAIT_OBJECT_0) return;
    DWORD code = 1;
    GetExitCodeProcess(g_proc, &code);
    CloseHandle(g_proc);
    g_proc = nullptr;
    Info info;
    g_ready = code == 0 && ReadInfo(Staging() + L"\\chapter.txt", info);
    if (g_ready) {
        g_fails = 0;
        Log("next chapter ready (seed %08X, %.0f s)", info.seed, now - g_procStart);
    } else {
        ++g_fails;
        g_retryAt = now + 30.0 * g_fails;
        Log("building the chapter failed (exit %lu): %s", code, LastLogLine().c_str());
    }
}

int MoveAll(const std::wstring& fromDir, const std::wstring& toDir, const wchar_t* pattern) {
    CreateDirectoryW(toDir.c_str(), nullptr);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((fromDir + L"\\" + pattern).c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    int n = 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        const std::wstring name = fd.cFileName;
        if (name.size() > 4 && name.compare(name.size() - 4, 4, L".tmp") == 0) continue;
        if (MoveFileExW((fromDir + L"\\" + name).c_str(), (toDir + L"\\" + name).c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) ++n;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return n;
}
void DeleteAll(const std::wstring& dir, const wchar_t* pattern) {
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((dir + L"\\" + pattern).c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do DeleteFileW((dir + L"\\" + fd.cFileName).c_str()); while (FindNextFileW(h, &fd));
    FindClose(h);
}

// The staged chapter into bin_win32 (the levels and their own lightmap pages).
bool Install() {
    Info info;
    if (!ReadInfo(Staging() + L"\\chapter.txt", info)) return false;
    DeleteAll(TexDir(), L"lmaps_60?_*.dds");   // pages of the last chapter (it may have had more)
    const int levels = MoveAll(Staging() + L"\\levels", LevelsDir(), L"60?.*");
    const int pages = MoveAll(Staging() + L"\\textures", TexDir(), L"lmaps_60?_*.dds");
    if (!MoveFileExW((Staging() + L"\\chapter.txt").c_str(), CurrentInfoPath().c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) return false;
    g_ready = false;
    g_current = info;
    // Variety: this chapter's sections join the recent ones (the last two chapters), which the next
    // builds only use again when nothing else fits.
    std::vector<std::string> recent;
    {
        std::ifstream in(RecentPath());
        for (std::string l; std::getline(in, l);) if (!l.empty()) recent.push_back(l);
    }
    recent.push_back(info.sections);
    while (recent.size() > 2) recent.erase(recent.begin());
    {
        std::ofstream out(RecentPath(), std::ios::trunc);
        for (auto& l : recent) out << l << "\n";
    }
    Log("chapter %08X in place: %d level files, %d lightmap pages", info.seed, levels, pages);
    return levels >= 12;
}

} // namespace

void Frame(double now) {
    g_lastNow = now;
    if (!g_init) {
        g_init = true;
        ReadInfo(CurrentInfoPath(), g_current);
        Info staged;
        g_ready = ReadInfo(Staging() + L"\\chapter.txt", staged);
        if (g_current.seed) Log("chapter on disk: %08X; next chapter %s", g_current.seed, g_ready ? "ready" : "to be built");
    }
    Watch(now);
    if (!g_proc && !g_ready && !g_noBuilder && g_fails < 3 && now >= g_retryAt) Launch(now);
    // "Skip this Random level": once the menu has closed and the game runs again.
    if (g_skipPending && !menu::IsOpen() && game::InLevel() && game::Paused()) menu::ContinueGame();
    if (g_skipPending && !menu::IsOpen() && game::InLevel() && !game::Paused()) {
        g_skipPending = false;
        int level = 0;
        if (InRandomLevel(&level) && g_current.exitKnown[level]) {
            const game::Vec3 at{ g_current.exit[level][0], g_current.exit[level][1] + 1.0f, g_current.exit[level][2] };
            modes::VoidRun();
            const bool ok = game::Teleport(at);
            Log("level %d skipped: Santa put on the exit (%.1f %.1f %.1f)%s", 600 + level, double(at.x), double(at.y), double(at.z),
                ok ? "" : " - teleport failed");
        }
    }
}

bool Start() {
    const bool haveCurrent = g_current.seed != 0 && Exists(LevelsDir() + L"\\601.dat");
    if (core::PluginMain::Instance().GetConfig().random_replay && haveCurrent) {
        Log("replaying chapter %08X", g_current.seed);
        return true;
    }
    if (g_ready && Install()) {
        if (!g_proc) { g_fails = 0; Launch(g_lastNow); }   // the one after, while this one plays
        return true;
    }
    if (haveCurrent) {
        Log("the new chapter isn't ready yet: chapter %08X again", g_current.seed);
        Notify("The new Random chapter isn't ready yet - replaying the last one", 5.0);
        return true;
    }
    if (g_noBuilder) Notify("Random chapter: scit-random.exe is missing (reinstall the mod)", 6.0);
    else if (g_proc) Notify("Preparing the Random chapter... about a minute, then pick Random again", 6.0);
    else Notify("The Random chapter could not be built (see scit-enhanced.log)", 6.0);
    return false;
}

bool InRandomLevel(int* level) {
    int e = 0, l = 0;
    if (!game::InLevel() || !game::SessionLevel(e, l) || e != kEpisode || l < 1 || l > 4) return false;
    if (level) *level = l;
    return true;
}

uint32_t Seed() { return g_current.seed; }

std::wstring Status() {
    wchar_t b[96];
    if (g_noBuilder) return L"scit-random.exe missing";
    if (g_ready) return L"Ready";
    if (g_proc) { swprintf_s(b, L"Preparing  %.0f s", g_lastNow - g_procStart); return b; }
    if (g_fails >= 3) return L"Failed (see the log)";
    return L"Waiting";
}

std::wstring CurrentText() {
    if (!g_current.seed) return L"None yet";
    wchar_t b[48];
    swprintf_s(b, L"Seed %08X", g_current.seed);
    return b;
}

bool CanSkip() {
    int level = 0;
    return InRandomLevel(&level) && g_current.exitKnown[level];
}
void RequestSkip() { g_skipPending = true; }

std::string Notice(double now) {
    // Developer preview (d3d9_harness --ui-shot): SCIT_UI_PREVIEW=randomnotice.
    static const bool preview = [] {
        char buf[32]{};
        return GetEnvironmentVariableA("SCIT_UI_PREVIEW", buf, sizeof buf) && strstr(buf, "randomnotice");
    }();
    if (preview) return "Preparing the Random chapter... about a minute, then pick Random again";
    return now < g_noticeUntil ? g_notice : std::string();
}

} // namespace scit::gameplay::random_chapter
