#include "shooter/baked.hpp"
#include "shooter/sfx.hpp"

#include "audio/audio_config.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"

#include <windows.h>
#include <xaudio2.h>

#include <array>
#include <cstdio>

namespace scit::shooter::sfx {
namespace {

constexpr int kVoices = 14;
IXAudio2* g_engine = nullptr;
IXAudio2MasteringVoice* g_master = nullptr;
std::array<IXAudio2SourceVoice*, kVoices> g_voice{};
std::array<std::vector<int16_t>, size_t(Id::Count)> g_pcm, g_soft;
int g_state = 0;        // 0 not tried, 1 there, -1 not to be had
int g_next = 0, g_started = 0;

void Log(const char* text, long code = 0) {
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "blizzard", "sound: %s (0x%08lX)", text, static_cast<unsigned long>(code));
}

bool InitDevice() {   // (by itself: no objects that would need unwinding beside the __try)
    __try {
        const HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);   // may already be, in either manner: both are fine
        (void)co;
        HRESULT hr = XAudio2Create(&g_engine, 0, XAUDIO2_DEFAULT_PROCESSOR);
        if (FAILED(hr) || !g_engine) { Log("no XAudio2", hr); return false; }
        hr = g_engine->CreateMasteringVoice(&g_master);
        if (FAILED(hr) || !g_master) { Log("no output device", hr); g_engine->Release(); g_engine = nullptr; return false; }
        WAVEFORMATEX wf{};
        wf.wFormatTag = WAVE_FORMAT_PCM;
        wf.nChannels = 1;
        wf.nSamplesPerSec = kRate;
        wf.wBitsPerSample = 16;
        wf.nBlockAlign = 2;
        wf.nAvgBytesPerSec = kRate * 2;
        int made = 0;
        for (IXAudio2SourceVoice*& v : g_voice) {
            hr = g_engine->CreateSourceVoice(&v, &wf, 0, 4.f);
            if (SUCCEEDED(hr) && v) ++made; else v = nullptr;
        }
        if (!made) { Log("no voices", hr); return false; }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { Log("XAudio2 failed with an exception"); return false; }
}
bool Init() {
    if (g_state) return g_state > 0;
    g_state = -1;
    if (!InitDevice()) return false;
    for (int i = 0; i < int(Id::Count); ++i)
        if (!baked::resource(700+i).array(g_pcm[size_t(i)])) g_pcm[size_t(i)] = Make(Id(i));
    for(int i=0;i<=16;++i)
        if(!baked::resource(800+i).array(g_soft[i])) g_soft[i]=Refined(Id(i));
    g_state = 1;
    Log("the mode's own sounds are ready");
    {
        const auto& m = audio::AudioMixer::Instance();
        char b[160];
        std::snprintf(b, sizeof b, "sound: the game's volumes now: effects %.2f, music %.2f (x the mod's: %.2f, %.2f)", double(m.GameVolume(1)), double(m.GameVolume(3)),
                      double(m.Effective(1)), double(m.Effective(3)));
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "blizzard", "%s", b);
    }
    return true;
}
bool Free(IXAudio2SourceVoice* v) {
    XAUDIO2_VOICE_STATE st{};
    __try { v->GetState(&st, XAUDIO2_VOICE_NOSAMPLESPLAYED); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    return st.BuffersQueued == 0;
}

float GroupVolume(Id id) {
    const core::ModConfig& c = core::PluginMain::Instance().GetConfig();
    // v68: under the game's own Sound volume (and the mod's FX volume on top of it), like every other effect.
    const float all = std::clamp(c.blizzard_snd_all, 0.f, 1.f) * std::clamp(audio::AudioMixer::Instance().Effective(1), 0.f, 1.f);
    switch (GroupOf(id)) {
    case Group::Hits: return all * std::clamp(c.blizzard_snd_hits, 0.f, 1.f);
    case Group::Pickups: return all * std::clamp(c.blizzard_snd_pickups, 0.f, 1.f);
    default: return all * std::clamp(c.blizzard_snd_weapons, 0.f, 1.f);
    }
}

bool Start(IXAudio2SourceVoice* v, const std::vector<int16_t>& pcm, float volume, float pitch) {
    __try {
        v->Stop(0);
        v->FlushSourceBuffers();
        XAUDIO2_BUFFER b{};
        b.Flags = XAUDIO2_END_OF_STREAM;
        b.AudioBytes = UINT32(pcm.size() * sizeof(int16_t));
        b.pAudioData = reinterpret_cast<const BYTE*>(pcm.data());
        if (FAILED(v->SubmitSourceBuffer(&b))) return false;
        v->SetVolume(volume);
        v->SetFrequencyRatio(pitch);
        return SUCCEEDED(v->Start(0));
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

} // namespace

void Prepare() { Init(); }
bool Ready() { return g_state > 0; }
int Started() { return g_started; }

void Play(Id id, float volume, float pitch) {
    if (int(id) < 0 || id >= Id::Count || !Init()) return;
    const float vol = std::clamp(volume, 0.f, 1.5f) * GroupVolume(id);
    if (vol <= 0.004f) return;
    const std::vector<int16_t>& pcm = (int(id)<=16 && core::PluginMain::Instance().GetConfig().blizzard_tone ? g_soft : g_pcm)[size_t(id)];
    if(id==Id::Swing && pitch>1.4f && core::PluginMain::Instance().GetConfig().blizzard_tone) pitch=1.04f;
    if (pcm.empty()) return;
    // The next voice in turn that is free; all busy: the next in turn anyway (the oldest sound is cut).
    IXAudio2SourceVoice* use = nullptr;
    for (int k = 0; k < kVoices && !use; ++k) {
        IXAudio2SourceVoice* v = g_voice[size_t((g_next + k) % kVoices)];
        if (!v) continue;
        if (Free(v)) { use = v; g_next = (g_next + k + 1) % kVoices; }
    }
    if (!use) {
        for (int k = 0; k < kVoices && !use; ++k) use = g_voice[size_t((g_next + k) % kVoices)];
        g_next = (g_next + 1) % kVoices;
    }
    if (use && Start(use, pcm, vol, std::clamp(pitch, 0.5f, 2.f))) ++g_started;
}

void Shutdown() {
    if (g_state <= 0) return;
    __try {
        for (IXAudio2SourceVoice*& v : g_voice) if (v) { v->DestroyVoice(); v = nullptr; }
        if (g_master) { g_master->DestroyVoice(); g_master = nullptr; }
        if (g_engine) { g_engine->Release(); g_engine = nullptr; }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    g_state = 0;
}

} // namespace scit::shooter::sfx
