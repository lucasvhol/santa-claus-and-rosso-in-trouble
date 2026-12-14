// See steam_link.hpp. Signatures from Valve's steam_api_flat.h (all __cdecl; 64-bit ids returned in edx:eax).
#include "net/steam_link.hpp"
#include "diagnostics/logger.hpp"

#include <windows.h>

#include <cstdio>
#include <cstring>

namespace scit::net::steam {
namespace {

using diagnostics::LogLevel;
void Log(const char* fmt, const char* a = "") { diagnostics::Logger::Instance().Log(LogLevel::Info, "coop", fmt, a); }

// SteamNetworkingIdentity: int type, int size, then a 128-byte union (8-aligned): 136 bytes.
struct alignas(8) Identity { int32_t type; int32_t size; uint8_t data[128]; };
// The start of SteamNetworkingMessage_t (only these two fields are read; the sender is in our own header).
struct MessageHead { void* data; int32_t size; };

using GetIfaceFn = void*(__cdecl*)();
using GetFriendCountFn = int(__cdecl*)(void*, int);
using GetFriendByIndexFn = uint64_t(__cdecl*)(void*, int, int);
using GetFriendNameFn = const char*(__cdecl*)(void*, uint64_t);
using GetFriendGameFn = bool(__cdecl*)(void*, uint64_t, void*);
using GetPersonaNameFn = const char*(__cdecl*)(void*);
using GetRichFn = const char*(__cdecl*)(void*, uint64_t, const char*);
using RequestRichFn = void(__cdecl*)(void*, uint64_t);
using SetRichFn = bool(__cdecl*)(void*, const char*, const char*);
using GetSteamIdFn = uint64_t(__cdecl*)(void*);
using GetAppIdFn = uint32_t(__cdecl*)(void*);
using SetId64Fn = void(__cdecl*)(Identity*, uint64_t);
using SendFn = int(__cdecl*)(void*, const Identity*, const void*, uint32_t, int, int);
using ReceiveFn = int(__cdecl*)(void*, int, void**, int);
using SessionFn = bool(__cdecl*)(void*, const Identity*);
using ReleaseFn = void(__cdecl*)(void*);
using InitRelayFn = void(__cdecl*)(void*);

struct Api {
    void *friends = nullptr, *user = nullptr, *utils = nullptr, *msgs = nullptr, *netUtils = nullptr;
    GetFriendCountFn friendCount = nullptr;
    GetFriendByIndexFn friendByIndex = nullptr;
    GetFriendNameFn friendName = nullptr;
    GetFriendGameFn friendGame = nullptr;
    GetPersonaNameFn personaName = nullptr;
    GetRichFn getRich = nullptr;
    RequestRichFn requestRich = nullptr;
    SetRichFn setRich = nullptr;
    GetSteamIdFn steamId = nullptr;
    GetAppIdFn appId = nullptr;
    SetId64Fn setId64 = nullptr;
    SendFn send = nullptr;
    ReceiveFn receive = nullptr;
    SessionFn accept = nullptr, close = nullptr;
    ReleaseFn release = nullptr;
    InitRelayFn initRelay = nullptr;
};
Api g;
bool g_tried = false, g_ok = false;
uint32_t g_app = 0;
uint64_t g_me = 0;
std::vector<Friend> g_friends;
double g_friendsAt = -10.0;

template <class F> bool Load(HMODULE m, const char* name, F& out) {
    out = reinterpret_cast<F>(GetProcAddress(m, name));
    if (!out) Log("Steam: %s missing", name);
    return out != nullptr;
}

Identity Id(uint64_t id) {
    Identity i{};
    __try { g.setId64(&i, id); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return i;
}

bool InGame(uint64_t id) {
    alignas(8) uint8_t info[64] = {};   // FriendGameInfo_t: CGameID first (app id in its low 24 bits)
    bool playing = false;
    __try { playing = g.friendGame(g.friends, id, info); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    uint64_t game = 0;
    std::memcpy(&game, info, sizeof game);
    return playing && uint32_t(game & 0xFFFFFF) == g_app;
}

// SEH-guarded calls (no C++ objects in these frames).
int SafeFriendCount() { __try { return g.friendCount(g.friends, 4 /* k_EFriendFlagImmediate */); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; } }
uint64_t SafeFriendByIndex(int i) { __try { return g.friendByIndex(g.friends, i, 4); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; } }
const char* SafeName(uint64_t id) { __try { return g.friendName(g.friends, id); } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; } }
const char* SafePersona() { __try { return g.personaName(g.friends); } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; } }
const char* SafeRich(uint64_t id) {
    __try {
        g.requestRich(g.friends, id);   // keeps their rich presence coming (it is shared within a game anyway)
        return g.getRich(g.friends, id, "scit_coop");
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
int SafeReceive(int channel, void** msgs, int max) { __try { return g.receive(g.msgs, channel, msgs, max); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; } }
bool SafeMessage(void* m, const char*& data, int& size) {
    __try {
        const auto* h = static_cast<const MessageHead*>(m);
        data = static_cast<const char*>(h->data);
        size = h->size;
        return data && size > 0 && size < 4096;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
int SafeSend(uint64_t to, const void* data, uint32_t size, int flags, int channel) {
    const Identity id = Id(to);
    __try { return g.send(g.msgs, &id, data, size, flags, channel); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
void SafeRelease(void* m) { __try { g.release(m); } __except (EXCEPTION_EXECUTE_HANDLER) {} }

} // namespace

bool Init() {
    if (g_tried) return g_ok;
    g_tried = true;
    HMODULE m = GetModuleHandleW(L"steam_api.dll");
    if (!m) { Log("Steam: steam_api.dll not loaded: co-op off"); return false; }
    GetIfaceFn friendsV = nullptr, userV = nullptr, utilsV = nullptr, msgsV = nullptr, netUtilsV = nullptr;
    bool ok = Load(m, "SteamAPI_SteamFriends_v017", friendsV) && Load(m, "SteamAPI_SteamUser_v023", userV) &&
              Load(m, "SteamAPI_SteamUtils_v010", utilsV) && Load(m, "SteamAPI_SteamNetworkingMessages_SteamAPI_v002", msgsV) &&
              Load(m, "SteamAPI_SteamNetworkingUtils_SteamAPI_v004", netUtilsV) &&
              Load(m, "SteamAPI_ISteamFriends_GetFriendCount", g.friendCount) &&
              Load(m, "SteamAPI_ISteamFriends_GetFriendByIndex", g.friendByIndex) &&
              Load(m, "SteamAPI_ISteamFriends_GetFriendPersonaName", g.friendName) &&
              Load(m, "SteamAPI_ISteamFriends_GetFriendGamePlayed", g.friendGame) &&
              Load(m, "SteamAPI_ISteamFriends_GetPersonaName", g.personaName) &&
              Load(m, "SteamAPI_ISteamFriends_GetFriendRichPresence", g.getRich) &&
              Load(m, "SteamAPI_ISteamFriends_RequestFriendRichPresence", g.requestRich) &&
              Load(m, "SteamAPI_ISteamFriends_SetRichPresence", g.setRich) &&
              Load(m, "SteamAPI_ISteamUser_GetSteamID", g.steamId) && Load(m, "SteamAPI_ISteamUtils_GetAppID", g.appId) &&
              Load(m, "SteamAPI_SteamNetworkingIdentity_SetSteamID64", g.setId64) &&
              Load(m, "SteamAPI_ISteamNetworkingMessages_SendMessageToUser", g.send) &&
              Load(m, "SteamAPI_ISteamNetworkingMessages_ReceiveMessagesOnChannel", g.receive) &&
              Load(m, "SteamAPI_ISteamNetworkingMessages_AcceptSessionWithUser", g.accept) &&
              Load(m, "SteamAPI_ISteamNetworkingMessages_CloseSessionWithUser", g.close) &&
              Load(m, "SteamAPI_SteamNetworkingMessage_t_Release", g.release) &&
              Load(m, "SteamAPI_ISteamNetworkingUtils_InitRelayNetworkAccess", g.initRelay);
    if (!ok) return false;
    __try {
        g.friends = friendsV();
        g.user = userV();
        g.utils = utilsV();
        g.msgs = msgsV();
        g.netUtils = netUtilsV();
        if (g.friends && g.user && g.utils && g.msgs) {
            g_app = g.appId(g.utils);
            g_me = g.steamId(g.user);
            if (g.netUtils) g.initRelay(g.netUtils);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { Log("Steam: interfaces failed"); return false; }
    if (!g.friends || !g.user || !g.utils || !g.msgs || !g_me || !g_app) { Log("Steam: not running or not signed in: co-op off"); return false; }
    g_ok = true;
    char b[32];
    std::snprintf(b, sizeof b, "app %u", unsigned(g_app));
    Log("Steam ready (%s): co-op available", b);
    return true;
}

bool Available() { return g_ok; }
uint64_t MyId() { return g_me; }

std::string MyName() {
    if (!g_ok) return {};
    const char* n = SafePersona();
    return n ? std::string(n) : std::string();
}

std::string NameOf(uint64_t id) {
    if (!g_ok || !id) return {};
    const char* n = SafeName(id);
    return n ? std::string(n) : std::string();
}

const std::vector<Friend>& FriendsInGame(double now) {
    if (!g_ok || now - g_friendsAt < 1.0) return g_friends;
    g_friendsAt = now;
    std::vector<Friend> out;
    const int n = SafeFriendCount();
    for (int i = 0; i < n && i < 2000; ++i) {
        const uint64_t id = SafeFriendByIndex(i);
        if (!id || !InGame(id)) continue;
        Friend f;
        f.id = id;
        f.name = NameOf(id);
        const char* rp = SafeRich(id);
        f.coop = rp ? rp : "";
        out.push_back(std::move(f));
    }
    g_friends.swap(out);
    return g_friends;
}

void SetRichPresence(const char* key, const char* value) {
    if (!g_ok) return;
    __try { g.setRich(g.friends, key, value); } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

bool Send(uint64_t to, const std::string& data, bool reliable, int channel) {
    if (!g_ok || !to) return false;
    // k_nSteamNetworkingSend_Reliable 8, _AutoRestartBrokenSession 32 (unreliable is 0).
    return SafeSend(to, data.data(), uint32_t(data.size()), (reliable ? 8 : 0) | 32, channel) == 1;   // k_EResultOK
}

void Receive(int channel, std::vector<Received>& out) {
    if (!g_ok) return;
    void* msgs[64] = {};
    const int n = SafeReceive(channel, msgs, 64);
    for (int i = 0; i < n && i < 64; ++i) {
        const char* data = nullptr;
        int size = 0;
        if (msgs[i] && SafeMessage(msgs[i], data, size)) out.push_back({ std::string(data, size_t(size)) });
        if (msgs[i]) SafeRelease(msgs[i]);
    }
}

void Accept(uint64_t from) {
    if (!g_ok || !from) return;
    const Identity id = Id(from);
    __try { g.accept(g.msgs, &id); } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

void Close(uint64_t with) {
    if (!g_ok || !with) return;
    const Identity id = Id(with);
    __try { g.close(g.msgs, &id); } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

} // namespace scit::net::steam
