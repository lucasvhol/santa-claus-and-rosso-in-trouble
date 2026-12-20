#pragma once
// v73: the creatures' own attacks in the platform game (they began in Blizzard, shooter.cpp): things on the ground that
// ask for his feet. A troll off its path slams the ground and a ring of snow runs out (jump it); a snowman or a yeti
// calls icicles down where he stands and a raven lets one fall (leave the mark); a hedgehog leaves spines where it
// rolls; a little yeti's landing sends a small ring out. A hit is a creature's hit: a heart in Adventure, a throw back
// otherwise. Off unless "Own attacks" is on and creatures fight; never in Blizzard or in co-op.
// v74: a yeti also rolls a snowball along the ground (jump it, or break it with a dash or a swing), a walking snowman
// throws three in a row, the big troll and the bears set the ground alight. Stopping one with the swing or the dash gives
// a second without harm and the air dash back. Nothing starts while he rides a moving platform or stands on something
// narrow, and no more large ones run at once than creatures may attack at once.
#include "shooter/shooter.hpp"

namespace scit::gameplay::hazards {

void Frame(bool newLevel, bool paused, double dt);   // game thread, in a level, after creature_ai::Frame
void Leave();
bool HasViews();
inline bool rendered = false; // render thread only, reset before each world pass
inline bool Room(bool fair, int active, int attackers) {
    return fair && active < (attackers == 0 ? 3 : attackers);
}
int Views(shooter::ZoneView* out, int most);         // render thread: what to draw

} // namespace scit::gameplay::hazards
