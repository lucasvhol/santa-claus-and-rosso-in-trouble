#pragma once
// Per-category volume on top of the game's own mix.
//
// The game's sound system (0x4C3DA0) creates one FMOD ChannelGroup per sound category, named
// "2D" (Interface, id 0), "001" (FX, 1), "ambient" (2), "music" (3), "voices" (4), and sets each group's
// volume as category volume squared (0x513590). The mod hooks the exe's imports of
// FMOD::System::createChannelGroup (to learn the groups) and FMOD::ChannelControl::setVolume (to scale
// them), so the mod's volumes multiply the game's and change live.
#include "core/config.hpp"

#include <array>
#include <string>

namespace scit::audio {

struct AudioChannelInfo {
    std::string name;
    bool present_in_config_table = true;
    bool live_hook_verified = false;   // the game's channel group for this category was captured
    float configured_volume = 1.0f;
};

class AudioMixer {
public:
    static AudioMixer& Instance();

    // DllMain: hooks the imports if the loader has already bound them to fmod.dll (no logging).
    void InstallEarly();
    // Plugin init: installs (if InstallEarly couldn't) and logs the state.
    void InstallLate();
    // Re-applies the volumes after a settings change.
    void Apply(const core::ModConfig& cfg);
    bool GroupCaptured(int category) const;
    // v68: what the game last gave a category (its own slider, squared; 1 until it has set one), and that times the
    // mod's own volume for it: what a sound of that category is played at.
    float GameVolume(int category) const;
    float Effective(int category) const;
    // The game's music channel group ("playlist"), once created (null before the first music plays).
    void* PlaylistGroup() const;

    static constexpr int kCategories = 5;   // Interface, FX, Ambient, Music, Voices (the game's ids)

private:
    AudioMixer() = default;
    bool installed_ = false;
};

std::array<AudioChannelInfo, 5> GetAudioChannelsSummary();

} // namespace scit::audio
