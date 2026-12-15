#include "audio/music_player.hpp"

#include "audio/audio_config.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "gameplay/gameplay_qol.hpp"
#include "hooks/hook_manager.hpp"

#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <cwctype>
#include <random>
#include <unordered_set>
#include <vector>

namespace scit::audio::music {
namespace {

using diagnostics::LogLevel;

constexpr const char* kFmodDll = "fmod.dll";
constexpr const char* kStudioDll = "fmodstudio.dll";
constexpr const char* kPlaySound =
    "?playSound@System@FMOD@@QAG?AW4FMOD_RESULT@@PAVSound@2@PAVChannelGroup@2@_NPAPAVChannel@2@@Z";
constexpr const char* kStop = "?stop@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@XZ";
constexpr const char* kStudioUpdate = "?update@System@Studio@FMOD@@QAG?AW4FMOD_RESULT@@XZ";
// Called directly from fmod.dll (exports), not hooked.
constexpr const char* kCreateStream =
    "?createStream@System@FMOD@@QAG?AW4FMOD_RESULT@@PBDIPAUFMOD_CREATESOUNDEXINFO@@PAPAVSound@2@@Z";
constexpr const char* kCreateSound =
    "?createSound@System@FMOD@@QAG?AW4FMOD_RESULT@@PBDIPAUFMOD_CREATESOUNDEXINFO@@PAPAVSound@2@@Z";
constexpr const char* kIsPlaying = "?isPlaying@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@PA_N@Z";
constexpr const char* kSetMode = "?setMode@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@I@Z";
constexpr const char* kSetPitch = "?setPitch@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@M@Z";
constexpr const char* kSoundRelease = "?release@Sound@FMOD@@QAG?AW4FMOD_RESULT@@XZ";

using PFN_PlaySound = int(__stdcall*)(void* system, void* sound, void* group, int paused, void** channel);
using PFN_Stop = int(__stdcall*)(void* control);
using PFN_Update = int(__stdcall*)(void* studio);
using PFN_CreateStream = int(__stdcall*)(void* system, const char* name, unsigned mode, void* exinfo, void** sound);
using PFN_IsPlaying = int(__stdcall*)(void* control, bool* playing);
using PFN_SetMode = int(__stdcall*)(void* control, unsigned mode);
using PFN_Release = int(__stdcall*)(void* sound);
using PFN_SetPitch = int(__stdcall*)(void* control, float pitch);

constexpr unsigned kLoopOff = 0x1, kLoopNormal = 0x2, k2D = 0x8, kCreateStreamFlag = 0x80, kAccurateTime = 0x4000;

// FMOD 1.10 FMOD_CREATESOUNDEXINFO: 148 bytes (fmod.dll 0x100C4496 accepts cbsize 4..0x94);
// ignoresetfilesystem at +128 (after channelorder, channelmask, initialsoundgroup, seek position / type).
struct ExInfo {
    uint8_t bytes[148];
};
static_assert(sizeof(ExInfo) == 148);
constexpr size_t kExIgnoreSetFileSystem = 128;

uintptr_t g_origPlay = 0, g_origStop = 0, g_origUpdate = 0, g_origCreateStream = 0;
PFN_CreateStream g_createStream = nullptr, g_createSound = nullptr;
PFN_IsPlaying g_isPlaying = nullptr;
PFN_SetMode g_setMode = nullptr;
PFN_Release g_release = nullptr;
PFN_SetPitch g_setPitch = nullptr;   // optional
float g_armedPitch = 0.f;
bool g_pitched = false;
bool g_installed = false;

struct Track {
    std::wstring path;   // empty = the game's own track
    bool menu = false;   // a front-end track (classic "Menu")
};

// State, all touched on the game's thread (playSound / stop / update hooks).
void* g_system = nullptr;
std::unordered_set<void*> g_musicStreams;   // the game's own music streams (created from audio/music/)
void* g_group = nullptr;          // the group the game plays its music into (music category or "playlist")
int g_logPlays = 0;
void* g_gameSound = nullptr;     // the game's own music stream (last one it played into the playlist)
void* g_channel = nullptr;       // what plays in the playlist now
void* g_ourSound = nullptr;      // our stream on g_channel (released when replaced)
std::wstring g_current;          // path of the current track ("" = game's)
bool g_currentMenu = false;
bool g_gameStopped = true;       // the game stopped its playlist (between levels, quitting)
bool g_inPlayHook = false;
int g_activeSource = -1;
bool g_activeLevel = false;
bool g_loopFix = false;          // set LOOP_OFF on the next update (the game sets the mode after playSound)
double g_endedAt = -1.0;
size_t g_next = 0;
std::mt19937 g_rng{ 0x5A17A };

double Now() {
    static LARGE_INTEGER f{};
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return double(c.QuadPart) / double(f.QuadPart);
}

std::wstring GameDir() {
    wchar_t buf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring d = buf;
    const size_t s = d.find_last_of(L"\\/");
    return s == std::wstring::npos ? L"." : d.substr(0, s);
}

std::wstring Lower(std::wstring s) {
    for (auto& ch : s) ch = static_cast<wchar_t>(std::towlower(ch));
    return s;
}

bool MusicExt(const std::wstring& name) {
    const std::wstring l = Lower(name);
    for (const wchar_t* e : { L".mp3", L".ogg", L".wav", L".flac", L".mid", L".midi" }) {
        const size_t n = wcslen(e);
        if (l.size() > n && l.compare(l.size() - n, n, e) == 0) return true;
    }
    return false;
}

std::vector<Track> Scan(const wchar_t* sub) {
    std::vector<Track> out;
    const std::wstring dir = MusicFolder() + L"\\" + sub;
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return out;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (!MusicExt(fd.cFileName)) continue;
        Track t;
        t.path = dir + L"\\" + fd.cFileName;
        t.menu = Lower(fd.cFileName).find(L"menu") != std::wstring::npos;
        out.push_back(std::move(t));
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    std::sort(out.begin(), out.end(), [](const Track& a, const Track& b) { return a.path < b.path; });
    return out;
}

struct Library {
    std::vector<Track> classic, midi, custom;
    double scanned = -100.0;
};
Library& Lib() {
    static Library lib;
    // Rescan now and then so files dropped in while the game runs are picked up.
    if (Now() - lib.scanned > 20.0) {
        lib.classic = Scan(L"classic");
        lib.midi = Scan(L"midi");
        lib.custom = Scan(L"custom");
        lib.scanned = Now();
    }
    return lib;
}

// The tracks for a source in the front end (menus) or in a level. Classic "Menu" tracks play only in menus;
// when a source has nothing for the context the game's track is used.
std::vector<Track> TracksFor(int source, bool inLevel) {
    auto& lib = Lib();
    std::vector<Track> out;
    auto addClassic = [&] {
        bool anyMenu = false;
        for (const auto& t : lib.classic) anyMenu |= t.menu;
        for (const auto& t : lib.classic) {
            if (inLevel ? !t.menu : (t.menu || !anyMenu)) out.push_back(t);
        }
    };
    auto addGame = [&] { out.push_back(Track{}); };
    switch (source) {
    case kClassic: addClassic(); break;
    case kClassicAndGame: addClassic(); if (inLevel || out.empty()) addGame(); break;
    case kMidi: out = lib.midi; break;
    case kEverything:
        addClassic();
        if (inLevel || out.empty()) { addGame(); for (const auto& t : lib.midi) out.push_back(t); }
        break;
    case kCustom: out = lib.custom; break;
    default: break;
    }
    if (out.empty()) addGame();
    return out;
}

const char* SourceName(int s) {
    static const char* n[] = { "game OST", "classic OST", "classic + game OST", "Christmas MIDI", "everything", "custom folder" };
    return s >= 0 && s < kSourceCount ? n[s] : "?";
}

std::string Narrow(const std::wstring& w) {
    if (w.empty()) return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(static_cast<size_t>(std::max(n, 1)) - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, s.data(), n, nullptr, nullptr);
    return s;
}

void* OpenTrack(const std::wstring& path) {
    if (!g_system || !g_createStream) return nullptr;
    ExInfo ex{};
    *reinterpret_cast<int*>(ex.bytes) = static_cast<int>(sizeof ex);
    *reinterpret_cast<int*>(ex.bytes + kExIgnoreSetFileSystem) = 1;
    const std::string p = Narrow(path);
    void* snd = nullptr;
    int r = g_createStream(g_system, p.c_str(), k2D | kCreateStreamFlag | kAccurateTime | kLoopOff, &ex, &snd);
    if (r != 0 || !snd) {
        // Some codecs (MIDI) may refuse to stream: load it whole instead (MIDI files are small).
        snd = nullptr;
        r = g_createSound ? g_createSound(g_system, p.c_str(), k2D | kAccurateTime | kLoopOff, &ex, &snd) : -1;
    }
    if (r != 0 || !snd) {
        diagnostics::Logger::Instance().Log(LogLevel::Warn, "music", "could not open %s (FMOD error %d)", p.c_str(), r);
        return nullptr;
    }
    return snd;
}

bool InLevel() { return gameplay::GameplayQol::Instance().GetState().in_level; }

// Picks the next track for the context; never the same one twice in a row when there is a choice.
Track Pick(int source, bool inLevel) {
    auto list = TracksFor(source, inLevel);
    if (list.size() == 1) return list[0];
    const bool shuffle = core::PluginMain::Instance().GetConfig().music_shuffle;
    for (int tries = 0; tries < 8; ++tries) {
        const size_t i = shuffle ? std::uniform_int_distribution<size_t>(0, list.size() - 1)(g_rng) : (g_next++ % list.size());
        if (list[i].path != g_current || tries == 7) return list[i];
    }
    return list[0];
}

// Plays `t` into the playlist group (paused = the game's choice when called from its playSound).
int PlayInto(const Track& t, void* group, int paused, void** outChannel, int source, bool inLevel) {
    void* snd = t.path.empty() ? g_gameSound : OpenTrack(t.path);
    bool ours = !t.path.empty() && snd;
    if (!snd) { snd = g_gameSound; ours = false; }
    if (!snd) return -1;
    void* ch = nullptr;
    const int r = reinterpret_cast<PFN_PlaySound>(g_origPlay)(g_system, snd, group, paused, &ch);
    if (r != 0) {
        if (ours && g_release) g_release(snd);
        return r;
    }
    if (g_ourSound && g_ourSound != snd && g_release) g_release(g_ourSound);   // stops its old channel too
    g_ourSound = ours ? snd : nullptr;
    g_channel = ch;
    g_current = ours ? t.path : std::wstring();
    g_currentMenu = t.menu;
    g_activeSource = source;
    g_activeLevel = inLevel;
    g_endedAt = -1.0;
    // More than one track: let this one end so the next can start. One track: loop it, like the game.
    const size_t n = TracksFor(source, inLevel).size();
    if (g_setMode && ch) g_setMode(ch, n > 1 ? kLoopOff : kLoopNormal);
    g_loopFix = n > 1;   // the game sets its own loop mode right after its playSound
    if (outChannel) *outChannel = ch;
    const std::string name = ours ? Narrow(t.path.substr(t.path.find_last_of(L"\\/") + 1)) : std::string("game track");
    diagnostics::Logger::Instance().Log(LogLevel::Info, "music", "playing %s (%s, %s)", name.c_str(), SourceName(source),
                                        inLevel ? "level" : "menus");
    return 0;
}

bool IsMusicName(const char* name) {
    if (!name) return false;
    std::string l(name);
    for (auto& ch : l) ch = static_cast<char>(ch == '\\' ? '/' : std::tolower(static_cast<unsigned char>(ch)));
    return l.find("audio/music/") != std::string::npos || l.find("/music/") != std::string::npos;
}

// The game creates each music stream once (0x513DF0: createStream(name, 0x4288) through its pak file system).
int __stdcall HookCreateStream(void* system, const char* name, unsigned mode, void* exinfo, void** sound) {
    const int r = reinterpret_cast<PFN_CreateStream>(g_origCreateStream)(system, name, mode, exinfo, sound);
    if (r == 0 && sound && *sound && IsMusicName(name)) {
        g_musicStreams.insert(*sound);
        g_system = system;
        diagnostics::Logger::Instance().Log(LogLevel::Info, "music", "game stream %s", name);
    }
    return r;
}

int __stdcall HookPlaySound(void* system, void* sound, void* group, int paused, void** channel) {
    void* playlist = AudioMixer::Instance().PlaylistGroup();
    // Music: one of the game's music streams (in-level music, 0x514170: played straight into the music category
    // group), or anything played into the playlist group (0x514A90).
    const bool music = sound && !g_inPlayHook && sound != g_ourSound &&
                       (g_musicStreams.count(sound) || (playlist && group == playlist));
    if (!music) {
        const int r = reinterpret_cast<PFN_PlaySound>(g_origPlay)(system, sound, group, paused, channel);
        if (g_armedPitch > 0.f && r == 0 && channel && *channel && g_setPitch) g_pitched |= g_setPitch(*channel, g_armedPitch) == 0;
        return r;
    }
    g_system = system;
    g_group = group;
    if (g_logPlays < 6) {
        ++g_logPlays;
        diagnostics::Logger::Instance().Log(LogLevel::Info, "music", "the game plays its music (%s, %s)",
            SourceName(std::clamp(core::PluginMain::Instance().GetConfig().music_source, 0, kSourceCount - 1)),
            InLevel() ? "level" : "menus");
    }
    if (sound != g_ourSound) g_gameSound = sound;
    g_gameStopped = false;
    const int source = std::clamp(core::PluginMain::Instance().GetConfig().music_source, 0, kSourceCount - 1);
    const bool inLevel = InLevel();
    if (source == kGame) {
        const int r = reinterpret_cast<PFN_PlaySound>(g_origPlay)(system, sound, group, paused, channel);
        if (r == 0 && channel) {
            if (g_ourSound && g_release) { g_release(g_ourSound); g_ourSound = nullptr; }
            g_channel = *channel;
            g_current.clear();
            g_activeSource = source;
            g_activeLevel = inLevel;
            g_loopFix = false;
        }
        return r;
    }
    g_inPlayHook = true;
    const int r = PlayInto(Pick(source, inLevel), group, paused, channel, source, inLevel);
    g_inPlayHook = false;
    return r == 0 ? 0 : reinterpret_cast<PFN_PlaySound>(g_origPlay)(system, sound, group, paused, channel);
}

int __stdcall HookStop(void* control) {
    if (control && (control == AudioMixer::Instance().PlaylistGroup() || control == g_group || control == g_channel)) {
        g_gameStopped = true;
    }
    return reinterpret_cast<PFN_Stop>(g_origStop)(control);
}

bool TrackFits(int source, bool inLevel) {
    for (const auto& t : TracksFor(source, inLevel)) {
        if (t.path == g_current) return true;
    }
    return false;
}

void Tick() {
    void* group = g_group;
    if (!group || !g_system || g_gameStopped || !g_gameSound) return;
    const int source = std::clamp(core::PluginMain::Instance().GetConfig().music_source, 0, kSourceCount - 1);
    const bool inLevel = InLevel();
    if (g_loopFix && g_channel && g_setMode) { g_setMode(g_channel, kLoopOff); g_loopFix = false; }

    bool playing = false;
    if (!g_channel || !g_isPlaying || g_isPlaying(g_channel, &playing) != 0) playing = false;

    // Live switch: another source, or the front end / level changed and the track doesn't belong there.
    const bool switchNow = playing && (source != g_activeSource || (inLevel != g_activeLevel && !TrackFits(source, inLevel)));
    if (switchNow) {
        if (g_channel) reinterpret_cast<PFN_Stop>(g_origStop)(g_channel);
        PlayInto(Pick(source, inLevel), group, 0, nullptr, source, inLevel);
        return;
    }
    g_activeLevel = inLevel;
    if (playing) { g_endedAt = -1.0; return; }
    // Ended on its own: next track (after a short grace in case the game restarts its playlist itself).
    if (g_endedAt < 0.0) { g_endedAt = Now(); return; }
    if (Now() - g_endedAt < 0.25) return;
    PlayInto(Pick(source, inLevel), group, 0, nullptr, source, inLevel);
}

// Once: a level has run for 30 s and the game never created or played a music stream the mod recognised.
void WarnIfNoMusic() {
    static double since = -1.0;
    static bool warned = false;
    if (warned || g_group) return;
    if (!InLevel()) { since = -1.0; return; }
    if (since < 0.0) since = Now();
    if (Now() - since < 30.0) return;
    warned = true;
    diagnostics::Logger::Instance().Log(LogLevel::Warn, "music", "no game music recognised after 30 s in a level (%zu streams seen)",
                                        g_musicStreams.size());
}

int __stdcall HookUpdate(void* studio) {
    const int r = reinterpret_cast<PFN_Update>(g_origUpdate)(studio);
    __try { WarnIfNoMusic(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
    __try { Tick(); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
    return r;
}

// The exe's import slot for `func` from `dll` is already bound into that module.
bool ImportBound(const char* dll, const char* func) {
    const auto exe = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
    const HMODULE mod = GetModuleHandleA(dll);
    if (!exe || !mod) return false;
    const auto* mdos = reinterpret_cast<const IMAGE_DOS_HEADER*>(mod);
    const auto* mnt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(reinterpret_cast<const uint8_t*>(mod) + mdos->e_lfanew);
    const uintptr_t lo = reinterpret_cast<uintptr_t>(mod), hi = lo + mnt->OptionalHeader.SizeOfImage;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(exe);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(exe + dos->e_lfanew);
    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return false;
    for (auto* d = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(exe + dir.VirtualAddress); d->Name; ++d) {
        if (_stricmp(reinterpret_cast<const char*>(exe + d->Name), dll) != 0 || !d->OriginalFirstThunk) continue;
        auto* oft = reinterpret_cast<const IMAGE_THUNK_DATA32*>(exe + d->OriginalFirstThunk);
        auto* ft = reinterpret_cast<const IMAGE_THUNK_DATA32*>(exe + d->FirstThunk);
        for (; oft->u1.AddressOfData; ++oft, ++ft) {
            if (IMAGE_SNAP_BY_ORDINAL32(oft->u1.Ordinal)) continue;
            const auto* ibn = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(exe + oft->u1.AddressOfData);
            if (strcmp(reinterpret_cast<const char*>(ibn->Name), func) != 0) continue;
            return ft->u1.Function >= lo && ft->u1.Function < hi;
        }
    }
    return false;
}

} // namespace

void ArmPitch(float pitch) { g_armedPitch = pitch; g_pitched = false; }
bool DisarmPitch() { g_armedPitch = 0.f; return g_pitched; }

std::wstring MusicFolder() { return GameDir() + L"\\scit-music"; }

int TrackCount(int source) {
    int n = 0;
    for (const auto& t : TracksFor(source, true)) n += t.path.empty() ? 0 : 1;
    for (const auto& t : TracksFor(source, false)) n += (t.path.empty() || !t.menu) ? 0 : 1;
    return n;
}

void InstallEarly() {
    if (g_installed || !ImportBound(kFmodDll, kPlaySound) || !ImportBound(kFmodDll, kCreateStream) || !ImportBound(kFmodDll, kStop) ||
        !ImportBound(kStudioDll, kStudioUpdate)) return;
    const HMODULE fmod = GetModuleHandleA(kFmodDll);
    g_createStream = reinterpret_cast<PFN_CreateStream>(GetProcAddress(fmod, kCreateStream));
    g_createSound = reinterpret_cast<PFN_CreateStream>(GetProcAddress(fmod, kCreateSound));
    g_isPlaying = reinterpret_cast<PFN_IsPlaying>(GetProcAddress(fmod, kIsPlaying));
    g_setMode = reinterpret_cast<PFN_SetMode>(GetProcAddress(fmod, kSetMode));
    g_release = reinterpret_cast<PFN_Release>(GetProcAddress(fmod, kSoundRelease));
    g_setPitch = reinterpret_cast<PFN_SetPitch>(GetProcAddress(fmod, kSetPitch));
    if (!g_createStream || !g_isPlaying || !g_setMode || !g_release) return;
    auto& hm = hooks::HookManager::Instance();
    const uintptr_t exe = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    if (!hm.InstallIatHook("fmod_create_stream", "music", exe, kFmodDll, kCreateStream,
                           reinterpret_cast<uintptr_t>(&HookCreateStream), &g_origCreateStream)) return;
    if (!hm.InstallIatHook("fmod_stop", "music", exe, kFmodDll, kStop, reinterpret_cast<uintptr_t>(&HookStop), &g_origStop)) return;
    if (!hm.InstallIatHook("fmod_play_sound", "music", exe, kFmodDll, kPlaySound,
                           reinterpret_cast<uintptr_t>(&HookPlaySound), &g_origPlay)) return;
    if (!hm.InstallIatHook("fmod_studio_update", "music", exe, kStudioDll, kStudioUpdate,
                           reinterpret_cast<uintptr_t>(&HookUpdate), &g_origUpdate)) return;
    g_installed = true;
}

void InstallLate() {
    const bool early = g_installed;
    InstallEarly();
    auto& lib = Lib();
    diagnostics::Logger::Instance().Log(g_installed ? LogLevel::Info : LogLevel::Warn, "music",
        "soundtrack hooks: %s (%s); %s: %zu classic, %zu MIDI, %zu custom tracks",
        g_installed ? "installed" : "NOT installed", early ? "before the game started" : "late",
        Narrow(MusicFolder()).c_str(), lib.classic.size(), lib.midi.size(), lib.custom.size());
}

} // namespace scit::audio::music
