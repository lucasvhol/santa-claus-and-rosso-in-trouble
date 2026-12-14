// scit-random.exe: builds one Random chapter for the mod, in its own process so the game (a 32-bit
// process without large-address support) keeps all of its memory and stays smooth.
//
//   scit-random.exe <game dir> <seed (hex)> <staging dir> [recent file]
//
// Reads the game's archives (never changes them) and writes into <staging dir>:
//   levels\601..604.{dat,lmd,txt}, textures\lmaps_60N_PP.dds, and last of all chapter.txt (the "ready"
//   marker: seed, the level descriptions, each level's exit stand for "Skip this Random level").
// The mod (native/gameplay/random_chapter.cpp) starts it at the main menu and moves the files into
// bin_win32 when the player picks Random. Sections listed in [recent file] (one chapter per line,
// comma-separated, as chapter.txt's "sections" line) are only used again when nothing else fits.
#include "random/levelgen.hpp"
#include "random/pak_index.hpp"
#include "random/relight.hpp"

#include <Windows.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace {
std::wstring Widen(const char* s) {
    const int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
    std::wstring w(size_t(n > 0 ? n - 1 : 0), L'\0');
    if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s, -1, w.data(), n);
    return w;
}

bool WriteFileAtomic(const std::wstring& path, const std::string& data) {
    const std::wstring tmp = path + L".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f.write(data.data(), std::streamsize(data.size()))) return false;
    }
    return MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
}

FILE* g_log = nullptr;
void Log(const char* fmt, const std::string& a = std::string()) {
    if (!g_log) return;
    fprintf(g_log, fmt, a.c_str());
    fputc('\n', g_log);
    fflush(g_log);
}
} // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: scit-random <game dir> <seed hex> <staging dir> [recent file]\n");
        return 2;
    }
    // Background work: below the game in every way (idle CPU priority, low disk and memory priority).
    SetPriorityClass(GetCurrentProcess(), PROCESS_MODE_BACKGROUND_BEGIN);
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    const std::wstring gameDir = argv[1], staging = argv[3];
    const uint32_t seed0 = uint32_t(wcstoul(argv[2], nullptr, 16));
    CreateDirectoryW(staging.c_str(), nullptr);
    CreateDirectoryW((staging + L"\\levels").c_str(), nullptr);
    CreateDirectoryW((staging + L"\\textures").c_str(), nullptr);
    DeleteFileW((staging + L"\\chapter.txt").c_str());
    g_log = _wfopen((staging + L"\\build.log").c_str(), L"w");
    const auto t0 = std::chrono::steady_clock::now();
    auto ms = [&] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); };

    scit::random::GameData g;
    std::string err;
    if (!g.Open(gameDir, err)) { Log("game data: %s", err); return 1; }
    const levelgen::ReadFn read = [&g](const std::string& path, std::string& out) { return g.Read(path, out); };

    std::set<std::string> avoid;
    if (argc > 4) {
        std::ifstream in(argv[4]);
        for (std::string line; std::getline(in, line);) {
            std::stringstream ss(line);
            for (std::string s; std::getline(ss, s, ',');) if (!s.empty()) avoid.insert(s);
        }
    }

    levelgen::Library lib;
    if (!lib.Load(read, err)) { Log("library: %s", err); return 1; }
    char buf[512];
    snprintf(buf, sizeof buf, "library loaded in %.0f ms", ms());
    Log("%s", buf);

    levelgen::Chapter ch;
    uint32_t seed = seed0;
    bool built = false;
    for (int tries = 0; tries < 8 && !built; ++tries, ++seed) {
        built = levelgen::BuildChapter(lib, seed, ch, err, &avoid);
        if (!built) Log("seed failed: %s", err);
    }
    if (!built) return 1;
    --seed;
    ch.heldBack = int(avoid.size());
    snprintf(buf, sizeof buf, "chapter built in %.0f ms", ms());
    Log("%s", buf);

    scit::random::Relighter relight;
    // A few threads only: the game keeps its cores; a chapter takes about half a minute this way.
    relight.threads = int(std::clamp(std::thread::hardware_concurrency() / 4, 1u, 4u));
    std::vector<scit::random::RelightReport> rr;
    if (!relight.Load(read, err) || !relight.Apply(ch, rr, err)) { Log("relight: %s", err); return 1; }
    snprintf(buf, sizeof buf, "relit in %.0f ms", ms());
    Log("%s", buf);

    auto pathOf = [&](const std::string& rel) {
        std::wstring w = staging + L"\\" + Widen(rel.c_str());
        std::replace(w.begin(), w.end(), L'/', L'\\');
        return w;
    };
    for (auto& [path, data] : ch.files)
        if (!WriteFileAtomic(pathOf(path), data)) { Log("could not write %s", path); return 1; }
    for (auto& [path, data] : ch.pages)
        if (!WriteFileAtomic(pathOf(path), data)) { Log("could not write %s", path); return 1; }

    // chapter.txt, last: the ready marker the mod waits for.
    std::string txt;
    snprintf(buf, sizeof buf, "seed %08X\n", seed);
    txt += buf;
    std::string sections;
    for (auto& l : ch.levels)
        for (auto& s : l.sections) sections += (sections.empty() ? "" : ",") + s;
    txt += "sections " + sections + "\n";
    for (size_t i = 0; i < ch.levels.size(); ++i) {
        const auto& l = ch.levels[i];
        float stand[3];
        char base[32];
        snprintf(base, sizeof base, "levels/%03d.dat", l.number);
        if (levelgen::ExitStand(lib, ch.files[base], stand)) {
            snprintf(buf, sizeof buf, "exit %d %.2f %.2f %.2f\n", l.number, double(stand[0]), double(stand[1]), double(stand[2]));
            txt += buf;
        }
        if (i < rr.size()) {
            snprintf(buf, sizeof buf, "relit %d %d of %d pieces, %d pages, %d tiles swapped, %.0f ms\n", l.number, rr[i].changed, rr[i].pieces,
                     rr[i].pages, l.tilesSwapped, rr[i].ms);
            txt += buf;
        }
    }
    snprintf(buf, sizeof buf, "time %.0f ms\n", ms());
    txt += buf;
    txt += levelgen::Describe(ch);
    if (!WriteFileAtomic(staging + L"\\chapter.txt", txt)) { Log("could not write chapter.txt"); return 1; }
    Log("%s", "ready");
    if (g_log) fclose(g_log);
    return 0;
}
