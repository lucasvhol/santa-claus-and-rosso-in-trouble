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
    std::string tag;   // the pages' name suffix (lmaps_601_00_<tag>), empty: plain names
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
        else if (key == "tag") ss >> out.tag;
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

// ---- the lightmap page names ----------------------------------------------------------------------
// Renderer vtable 0x64EBEC, slot +0x50 (0x51E560): create a texture by name (thiscall, 8 arguments, the
// first a std::string). The name is the bare page name the level loader builds ("lmaps_%s_%.2d", 0x691E34).
constexpr uint32_t kRvaRendererCreateSlot = 0x24EC3C;   // 0x64EC3C - 0x400000
constexpr uint32_t kRvaRendererCreate = 0x11E560;
struct MsvcString {                 // std::string, MSVC x86 release layout
    union { char buf[16]; char* ptr; };
    uint32_t size, cap;
    const char* c_str() const { return cap >= 16 ? ptr : buf; }
};
using CreateByNameFn = uint32_t(__fastcall*)(void*, void*, MsvcString*, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
CreateByNameFn g_realCreate = nullptr;
char g_tag[4] = {};                 // the installed chapter's page tag (2 characters), read by the hook
bool g_hooked = false;

bool IsRandomPage(const char* n, uint32_t len) {
    // lmaps_60N_PP, N 1-4, PP two digits
    return len == 12 && strncmp(n, "lmaps_60", 8) == 0 && n[8] >= '1' && n[8] <= '4' && n[9] == '_' && n[10] >= '0' && n[10] <= '9' &&
           n[11] >= '0' && n[11] <= '9';
}

uint32_t __fastcall CreateByNameHook(void* self, void* edx, MsvcString* name, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5,
                                     uint32_t a6, uint32_t a7, uint32_t a8) {
    if (name && g_tag[0] && name->size == 12 && IsRandomPage(name->c_str(), name->size)) {
        MsvcString tagged{};
        memcpy(tagged.buf, name->c_str(), 12);
        tagged.buf[12] = '_';
        tagged.buf[13] = g_tag[0];
        tagged.buf[14] = g_tag[1];
        tagged.buf[15] = 0;
        tagged.size = 15;
        tagged.cap = 15;
        return g_realCreate(self, edx, &tagged, a2, a3, a4, a5, a6, a7, a8);
    }
    return g_realCreate(self, edx, name, a2, a3, a4, a5, a6, a7, a8);
}

void SetTag(const std::string& t) {
    g_tag[0] = t.size() == 2 ? t[0] : 0;
    g_tag[1] = t.size() == 2 ? t[1] : 0;
}

// A tag no page of this game session has had: names the renderer may still hold are never reused.
std::vector<std::string> g_usedTags;
std::string NewTag(const std::string& avoid) {
    static uint32_t n = GetTickCount() * 2654435761u;
    static const char kDigits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
    for (;;) {
        ++n;
        std::string t{ kDigits[(n >> 8) % 36], kDigits[n % 36] };
        if (t == avoid) continue;
        bool used = false;
        for (auto& u : g_usedTags) used |= u == t;
        if (!used) { g_usedTags.push_back(t); return t; }
    }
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
    if (!CreateProcessW(Builder().c_str(), cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW | IDLE_PRIORITY_CLASS, nullptr,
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
bool InstallStaged() {
    Info info;
    if (!ReadInfo(Staging() + L"\\chapter.txt", info)) return false;
    DeleteAll(TexDir(), L"lmaps_60?_*.dds");   // pages of the last chapter (it may have had more)
    const int levels = MoveAll(Staging() + L"\\levels", LevelsDir(), L"60?.*");
    // Each chapter's pages get their own names (see CreateByNameHook): lmaps_601_00_<tag>.dds.
    if (g_hooked) info.tag = NewTag(g_current.tag);
    if (!info.tag.empty()) {
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW((Staging() + L"\\textures\\lmaps_60?_??.dds").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            const std::wstring wt(info.tag.begin(), info.tag.end());
            do {
                std::wstring nm = fd.cFileName;   // lmaps_601_00.dds
                if (nm.size() != 16) continue;
                MoveFileExW((Staging() + L"\\textures\\" + nm).c_str(),
                            (Staging() + L"\\textures\\" + nm.substr(0, 12) + L"_" + wt + L".dds").c_str(), MOVEFILE_REPLACE_EXISTING);
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
        std::ofstream(Staging() + L"\\chapter.txt", std::ios::app) << "tag " << info.tag << "\n";
    }
    const int pages = MoveAll(Staging() + L"\\textures", TexDir(), L"lmaps_60?_*.dds");
    if (!MoveFileExW((Staging() + L"\\chapter.txt").c_str(), CurrentInfoPath().c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED)) return false;
    g_ready = false;
    g_current = info;
    SetTag(info.tag);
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

void Install() {
    if (!game::CallsReady()) { Log("unknown game build: Random chapter pages keep plain names"); return; }
    void** slot = game::Rva<void*>(kRvaRendererCreateSlot);
    if (*slot != game::Rva<void>(kRvaRendererCreate)) { Log("renderer table differs: Random chapter pages keep plain names"); return; }
    g_realCreate = reinterpret_cast<CreateByNameFn>(*slot);
    g_hooked = game::PatchPointer(slot, reinterpret_cast<void*>(&CreateByNameHook));
    Log(g_hooked ? "lightmap page names hooked (renderer +0x50)" : "could not hook the renderer: Random chapter pages keep plain names");
}

void Frame(double now) {
    g_lastNow = now;
    if (!g_init) {
        g_init = true;
        ReadInfo(CurrentInfoPath(), g_current);
        SetTag(g_current.tag);
        if (!g_current.tag.empty()) g_usedTags.push_back(g_current.tag);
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
    if (g_ready && InstallStaged()) {
        if (!g_proc) { g_fails = 0; Launch(g_lastNow); }   // the one after, while this one plays
        return true;
    }
    if (haveCurrent) {
        Log("the new chapter isn't ready yet: chapter %08X again", g_current.seed);
        Notify("The new Random chapter isn't ready yet - replaying the last one", 5.0);
        return true;
    }
    if (g_noBuilder) Notify("Random chapter: scit-random.exe is missing (reinstall the mod)", 6.0);
    else if (g_proc) Notify("Preparing the Random chapter... about half a minute, then pick Random again", 6.0);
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

bool ExitOf(int level, float out[3]) {
    if (level < 1 || level > 4 || !g_current.exitKnown[level]) return false;
    for (int k = 0; k < 3; ++k) out[k] = g_current.exit[level][k];
    return true;
}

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
    if (preview) return "Preparing the Random chapter... about half a minute, then pick Random again";
    return now < g_noticeUntil ? g_notice : std::string();
}

} // namespace scit::gameplay::random_chapter
