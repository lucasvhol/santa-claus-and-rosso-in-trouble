#pragma once
// v11 online co-op, the Steam side: Valve's flat API from the game's own steam_api.dll (already loaded and
// initialised by the game), polled from the frame: no lobbies, no Steam callbacks.
//  - friends: the Steam friends playing this game right now, with their "scit_coop" rich presence (how an
//    invite is seen: the inviter's presence names who is invited);
//  - messages: ISteamNetworkingMessages (Steam's relay, NAT traversal, no ports to open). A session with a
//    friend is accepted on our side as soon as we have sent them something, so both sides send a Hello.
// Not available (and co-op hidden) if any export is missing or Steam isn't running.
#include <cstdint>
#include <string>
#include <vector>

namespace scit::net::steam {

bool Init();          // once (idempotent); false if co-op can't work here
bool Available();
uint64_t MyId();
std::string MyName();

struct Friend {
    uint64_t id = 0;
    std::string name;     // UTF-8
    std::string coop;     // their "scit_coop" rich presence ("" if none)
};
// Friends in this game, refreshed at most once a second.
const std::vector<Friend>& FriendsInGame(double now);
std::string NameOf(uint64_t id);

void SetRichPresence(const char* key, const char* value);   // value "" clears it

bool Send(uint64_t to, const std::string& data, bool reliable, int channel);
struct Received { std::string data; };
void Receive(int channel, std::vector<Received>& out);      // appends; at most 64 per call
void Accept(uint64_t from);
void Close(uint64_t with);

} // namespace scit::net::steam
