#pragma once
// v11 online co-op, the Steam side: Valve's flat API from the game's own steam_api.dll (already loaded and
// initialised by the game), polled from the frame: no lobbies.
//  - friends: the Steam friends playing this game right now, with their "scit_coop" rich presence (how an
//    invite is seen: the inviter's presence names who is invited);
//  - messages: ISteamNetworkingMessages (Steam's relay, NAT traversal, no ports to open). A session with a
//    friend is accepted on our side as soon as we have sent them something, or (v34) when Steam asks.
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
    bool in_game = true;  // v16: playing this game now (else only online)
};
// Friends in this game, refreshed at most once a second.
const std::vector<Friend>& FriendsInGame(double now);
std::string NameOf(uint64_t id);

void SetRichPresence(const char* key, const char* value);   // value "" clears it

// ---- v16: real Steam invites ----
// The connect string Steam hands to whoever joins me: "+scit_join <my id>". While it is set (rich presence
// "connect"), friends see "Join Game" on me in Steam, and Steam's invites carry it.
std::string ConnectString();
// Steam's own friend picker in the overlay, with my connect string. False if the overlay is off.
bool OverlayAvailable();
bool OpenInviteOverlay();
// A Steam invite to one friend (a chat message with "Join"; it starts the game for them if needed).
bool InviteToGame(uint64_t id);
// Online friends, those in this game first (refreshed at most once a second).
const std::vector<Friend>& OnlineFriends(double now);
// Someone to join: a friend's "Join Game" / an accepted invite while running (Steam callback 337), or the
// command line this game was started with by an invite. Each request is handed out once.
bool TakeJoinRequest(uint64_t& host);
// "+scit_join <id>" anywhere in text (a command line or connect string): the id, else 0.
uint64_t ParseJoin(const std::string& text);

bool Send(uint64_t to, const std::string& data, bool reliable, int channel);
struct Received { std::string data; uint64_t from = 0; bool is_friend = false; };   // v34: from = who Steam says sent it (0: unknown)
bool Wrote(double within);          // v46: a friend's game asked to connect in the last `within` seconds
void Receive(int channel, std::vector<Received>& out);      // appends; at most 64 per call
void Accept(uint64_t from);
void Close(uint64_t with);

} // namespace scit::net::steam
