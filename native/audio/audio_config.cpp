#include "audio/audio_config.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "hooks/hook_manager.hpp"

#include <windows.h>

#include <algorithm>
#include <cstring>

namespace scit::audio {
namespace {

constexpr const char* kFmodDll = "fmod.dll";
constexpr const char* kCreateGroup = "?createChannelGroup@System@FMOD@@QAG?AW4FMOD_RESULT@@PBDPAPAVChannelGroup@2@@Z";
constexpr const char* kSetVolume = "?setVolume@ChannelControl@FMOD@@QAG?AW4FMOD_RESULT@@M@Z";

using PFN_CreateGroup = int(__stdcall*)(void* system, const char* name, void** out_group);
using PFN_SetVolume = int(__stdcall*)(void* control, float volume);

uintptr_t g_origCreate = 0;
uintptr_t g_origSetVolume = 0;
void* volatile g_groups[AudioMixer::kCategories] = {};
void* volatile g_playlist = nullptr;   // the music player's group (0x514A90 creates it as "playlist")
float g_gameVolume[AudioMixer::kCategories] = { 1.f, 1.f, 1.f, 1.f, 1.f };

int CategoryOf(const char* name) {
    if (!name) return -1;
    if (!strcmp(name, "2D")) return 0;
    if (!strcmp(name, "001")) return 1;
    if (!_stricmp(name, "ambient")) return 2;
    if (!_stricmp(name, "music")) return 3;
    if (!_stricmp(name, "voices")) return 4;
    return -1;
}

float ConfigVolume(const core::ModConfig& c, int cat) {
    if (cat == 3 && c.music_mute) return 0.f;
    const float v = cat == 0 ? c.interface_volume : cat == 1 ? c.fx_volume : cat == 2 ? c.ambient_volume
                  : cat == 3 ? c.music_volume : c.voices_volume;
    return v < 0.f ? 1.f : std::clamp(v, 0.f, 1.f);
}

// Like the game's own category volumes, the mod's are squared (a perceptual curve).
float Scale(int cat) {
    const float v = ConfigVolume(core::PluginMain::Instance().GetConfig(), cat);
    return v * v;
}

float Mixed(int cat){
    const auto& c=core::PluginMain::Instance().GetConfig();
    return (c.unifiedAudio?1.f:g_gameVolume[cat])*Scale(cat);
}

int __stdcall HookCreateGroup(void* system, const char* name, void** out_group) {
    const int r = reinterpret_cast<PFN_CreateGroup>(g_origCreate)(system, name, out_group);
    if (r == 0 && name && out_group && !_stricmp(name, "playlist")) g_playlist = *out_group;
    const int cat = CategoryOf(name);
    if (r == 0 && cat >= 0 && out_group && *out_group) {
        g_groups[cat] = *out_group;
        if (Scale(cat) < 0.999f) reinterpret_cast<PFN_SetVolume>(g_origSetVolume)(*out_group, Mixed(cat));
    }
    return r;
}

int __stdcall HookSetVolume(void* control, float volume) {
    for (int i = 0; i < AudioMixer::kCategories; ++i) {
        if (control && control == g_groups[i]) {
            g_gameVolume[i] = volume;
            volume = Mixed(i);
            break;
        }
    }
    return reinterpret_cast<PFN_SetVolume>(g_origSetVolume)(control, volume);
}

// The exe's import slot for `func` from fmod.dll, if it already points into fmod.dll.
bool ImportBound(const char* func) {
    const auto exe = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
    const HMODULE fmod = GetModuleHandleA(kFmodDll);
    if (!exe || !fmod) return false;
    const auto* fdos = reinterpret_cast<const IMAGE_DOS_HEADER*>(fmod);
    const auto* fnt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(reinterpret_cast<const uint8_t*>(fmod) + fdos->e_lfanew);
    const uintptr_t lo = reinterpret_cast<uintptr_t>(fmod), hi = lo + fnt->OptionalHeader.SizeOfImage;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(exe);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(exe + dos->e_lfanew);
    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return false;
    for (auto* d = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(exe + dir.VirtualAddress); d->Name; ++d) {
        if (_stricmp(reinterpret_cast<const char*>(exe + d->Name), kFmodDll) != 0 || !d->OriginalFirstThunk) continue;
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

AudioMixer& AudioMixer::Instance() {
    static AudioMixer inst;
    return inst;
}

void AudioMixer::InstallEarly() {
    if (installed_ || !ImportBound(kCreateGroup) || !ImportBound(kSetVolume)) return;
    auto& hm = hooks::HookManager::Instance();
    const uintptr_t exe = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    // setVolume first: the create hook calls through g_origSetVolume.
    if (!hm.InstallIatHook("fmod_set_volume", "audio", exe, kFmodDll, kSetVolume,
                           reinterpret_cast<uintptr_t>(&HookSetVolume), &g_origSetVolume)) return;
    if (!hm.InstallIatHook("fmod_create_group", "audio", exe, kFmodDll, kCreateGroup,
                           reinterpret_cast<uintptr_t>(&HookCreateGroup), &g_origCreate)) return;
    installed_ = true;
}

void AudioMixer::InstallLate() {
    auto& log = diagnostics::Logger::Instance();
    const bool early = installed_;
    InstallEarly();
    int captured = 0;
    for (auto* g : g_groups) captured += g ? 1 : 0;
    log.Log(installed_ ? diagnostics::LogLevel::Info : diagnostics::LogLevel::Warn, "audio",
            "FMOD volume hooks: %s (%s), %d of %d category groups known",
            installed_ ? "installed" : "NOT installed", early ? "before the game started" : "late",
            captured, kCategories);
}

void AudioMixer::Apply(const core::ModConfig& cfg) {
    (void)cfg;
    if (!installed_) return;
    for (int i = 0; i < kCategories; ++i) {
        if (g_groups[i]) reinterpret_cast<PFN_SetVolume>(g_origSetVolume)(g_groups[i], Mixed(i));
    }
}

void* AudioMixer::PlaylistGroup() const { return g_playlist; }

float AudioMixer::GameVolume(int category) const { return category >= 0 && category < kCategories ? g_gameVolume[category] : 1.f; }
float AudioMixer::Effective(int category) const { return category >= 0 && category < kCategories ? Mixed(category) : 1.f; }
bool AudioMixer::GroupCaptured(int category) const {
    return category >= 0 && category < kCategories && g_groups[category] != nullptr;
}

std::array<AudioChannelInfo, 5> GetAudioChannelsSummary() {
    const auto& c = core::PluginMain::Instance().GetConfig();
    auto& m = AudioMixer::Instance();
    return {{
        {"FX", true, m.GroupCaptured(1), ConfigVolume(c, 1)},
        {"Music", true, m.GroupCaptured(3), ConfigVolume(c, 3)},
        {"Interface", true, m.GroupCaptured(0), ConfigVolume(c, 0)},
        {"Ambient", true, m.GroupCaptured(2), ConfigVolume(c, 2)},
        {"Voices", true, m.GroupCaptured(4), ConfigVolume(c, 4)},
    }};
}

} // namespace scit::audio
