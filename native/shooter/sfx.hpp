#pragma once
// v67 Blizzard: plays the mode's own sounds (sfx_synth.hpp) through XAudio2, beside the game's own sound system: a few
// voices that are handed round, so shots overlap. Everything is made at the first sound and failure is silent: no
// sound of the mode is ever worth a crash.
#include "shooter/sfx_synth.hpp"

namespace scit::shooter::sfx {

// volume 0 .. 1 on top of the sound's own level and its group's row in Mod Options; pitch 1 = as made.
void Play(Id id, float volume = 1.f, float pitch = 1.f);
// Everything made ahead (the level's first picture), so the first shot does not wait for it.
void Prepare();
// How many sounds were started, and whether the device is there (for the log and the tests).
int Started();
bool Ready();
void Shutdown();

} // namespace scit::shooter::sfx
