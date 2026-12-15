#pragma once
// v18 the Team style of co-op: what the rules (crates/coop/src/team.rs) look like in the game. The bubble that
// carries a fallen Santa after his partner, bouncing off the partner's head, twin presents that wait for both,
// and the exit that waits for both. Every one has a switch on the Co-op style page; the leader's count.
// Game thread only.
#include <string>

#include "game/game_api.hpp"

namespace scit::gameplay::team {

bool On();                    // playing together, Team style
bool Down();                  // in a bubble
bool Protected();             // just out of one

// Santa is about to die. true: a bubble takes him. `safe`: solid ground; `jump`: put him there now (a pit).
bool BubbleAllowed();
bool Fell(const game::Vec3& safe, bool jump, const char* why);

// Once per game update while playing. true: in a bubble (no moves, no walking).
bool Frame(bool airborne);
// Inside Santa's controller move: the way to the bubble's place.
void BubbleStep(const game::Vec3& feet, float dt, float& dx, float& dy, float& dz);
// Inside Santa's controller move: no step further into the closed exit.
void GateStep(const game::Vec3& feet, float& dx, float& dz);
// The game's pickup test found Santa touching this element: true = not now (a twin that waits, or in a bubble).
bool HoldPickup(uint8_t* elem);

// What the co-op core asks for.
void OnUnbubble(const game::Vec3& at, float yaw);
void OnDie();
void OnRespawn();
void OnBounced();

struct View {
    bool show = false;                    // in a level together, Team style
    bool preview = false;
    std::string partner;
    bool down = false, partner_down = false;
    game::Vec3 me{}, other{};             // the bubbles' places (feet)
    int left = 255;                       // bubbles left (255: no limit / no bubbles)
    float hold = 0.f;                     // giving up, 0..1
    bool exit_waits = false;              // I'm near the exit and it's closed
    struct Twin { bool show = false; bool open = false; game::Vec3 at{}; } twin[3];
    bool twin_waits = false;              // touched one alone just now
};
View Get();

} // namespace scit::gameplay::team
