#pragma once
// v15 local co-op: the same calls as steam_link, over UDP on this PC (127.0.0.1), for two copies of the game
// side by side. Each copy takes the first free port of 27450-27453; once a second it tells the other ports
// its id, name and "scit_coop" presence, so they show up as "friends in game". Polled from the frame.
#include "net/steam_link.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace scit::net::local {

using Friend = steam::Friend;
using Received = steam::Received;

constexpr uint16_t kFirstPort = 27450;
constexpr int kPorts = 4;

bool Init();          // once (idempotent); false if no port is free
bool Available();
int Slot();           // 0..3: the port taken (copy 1 = 0)
uint64_t MyId();
std::string MyName(); // "Santa 1".."Santa 4"

const std::vector<Friend>& FriendsInGame(double now);   // copies heard from in the last 3 s
std::string NameOf(uint64_t id);

void SetRichPresence(const char* key, const char* value);
bool Send(uint64_t to, const std::string& data, bool reliable, int channel);
void Receive(int channel, std::vector<Received>& out);
void Accept(uint64_t from);
void Close(uint64_t with);

// For the tests: a second endpoint in the same process.
struct Endpoint;
Endpoint* OpenEndpoint();
void CloseEndpoint(Endpoint*);
Endpoint* Default();
uint64_t IdOf(Endpoint*);
void SetPresence(Endpoint*, const std::string& coop);
const std::vector<Friend>& FriendsOf(Endpoint*, double now);
bool SendFrom(Endpoint*, uint64_t to, const std::string& data, int channel);
void ReceiveAt(Endpoint*, int channel, std::vector<Received>& out);

} // namespace scit::net::local
