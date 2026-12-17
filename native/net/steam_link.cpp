// See steam_link.hpp. Signatures from Valve's steam_api_flat.h (all __cdecl; 64-bit ids returned in edx:eax).
#include "net/steam_link.hpp"
#include "diagnostics/logger.hpp"

#include <windows.h>

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstring>

namespace scit::net::steam {
namespace {

using diagnostics::LogLevel;
void Log(const char* fmt, const char* a = "") { diagnostics::Logger::Instance().Log(LogLevel::Info, "coop", fmt, a); }

// SteamNetworkingIdentity: int type, int size, then a 128-byte union (8-aligned): 136 bytes.
struct alignas(8) Identity { int32_t type; int32_t size; uint8_t data[128]; };
// The start of SteamNetworkingMessage_t. v34: the sender is read from here (what Steam vouches for), not only from
// our own header. Valve packs the identity (pack 1), so it follows the connection handle directly.
#pragma pack(push, 1)
struct MessageHead { void* data; int32_t size; uint32_t conn; int32_t peerType; int32_t peerSize; uint64_t peerId; };
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(MessageHead, peerId) == 20);
constexpr int32_t kIdentitySteamId = 16;   // k_ESteamNetworkingIdentityType_SteamID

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
// v16
using OverlayConnectFn = void(__cdecl*)(void*, const char*);
using InviteFn = bool(__cdecl*)(void*, uint64_t, const char*);
using PersonaStateFn = int(__cdecl*)(void*, uint64_t);
using OverlayEnabledFn = bool(__cdecl*)(void*);
using LaunchCmdFn = int(__cdecl*)(void*, char*, int);
using RegisterFn = void(__cdecl*)(void*, int);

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
    // v16 (each optional: a missing one only hides its button)
    void* apps = nullptr;
    OverlayConnectFn overlayInvite = nullptr;
    InviteFn invite = nullptr;
    PersonaStateFn personaState = nullptr;
    OverlayEnabledFn overlayEnabled = nullptr;
    LaunchCmdFn launchCmd = nullptr;
    RegisterFn registerCb = nullptr, unregisterCb = nullptr;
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
bool SafeMessage(void* m, const char*& data, int& size, uint64_t& from) {
    __try {
        const auto* h = static_cast<const MessageHead*>(m);
        data = static_cast<const char*>(h->data);
        size = h->size;
        from = h->peerType == kIdentitySteamId ? h->peerId : 0;
        return data && size > 0 && size < 4096;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
int SafeSend(uint64_t to, const void* data, uint32_t size, int flags, int channel) {
    const Identity id = Id(to);
    __try { return g.send(g.msgs, &id, data, size, flags, channel); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
void SafeRelease(void* m) { __try { g.release(m); } __except (EXCEPTION_EXECUTE_HANDLER) {} }

// ---- v16: Steam callbacks (dispatched by the game's own SteamAPI_RunCallbacks) ----
// Laid out like the SDK's CCallbackBase (same compiler, same declarations, so the same vtable).
class CallbackBase {
public:
    virtual void Run(void* param) = 0;
    virtual void Run(void* param, bool ioFailure, uint64_t call) = 0;
    virtual int GetCallbackSizeBytes() = 0;
    uint8_t flags = 0;
    int id = 0;
};
std::vector<uint64_t> g_joins;   // join requests not handed out yet
bool g_loggedCallback = false;
void QueueJoin(uint64_t host, const char* how) {
    if (!host || host == g_me) return;
    for (uint64_t h : g_joins) if (h == host) return;
    g_joins.push_back(host);
    char b[64];
    std::snprintf(b, sizeof b, "%llu", static_cast<unsigned long long>(host));
    diagnostics::Logger::Instance().Log(LogLevel::Info, "coop", "Steam: join %s (%s)", b, how);
}
void ReadLaunchCommandLine(const char* how);

// GameRichPresenceJoinRequested_t (337): CSteamID friend, char connect[256].
class JoinRequested final : public CallbackBase {
public:
    void Run(void* param) override {
        if (!param) return;
        if (!g_loggedCallback) { g_loggedCallback = true; Log("Steam: callbacks arrive%s", ""); }
        char connect[257] = {};
        uint64_t from = 0;
        if (!Copy(param, from, connect)) return;
        const uint64_t host = ParseJoin(connect);
        QueueJoin(host ? host : from, "Join Game / invite accepted");
    }
    static bool Copy(void* param, uint64_t& from, char* connect) {
        __try {
            std::memcpy(&from, param, 8);
            std::memcpy(connect, static_cast<const char*>(param) + 8, 256);
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
    void Run(void* param, bool, uint64_t) override { Run(param); }
    int GetCallbackSizeBytes() override { return 8 + 256; }
};
// NewUrlLaunchParameters_t (1014): started again by an invite while running: read the new command line.
class NewLaunch final : public CallbackBase {
public:
    void Run(void*) override { ReadLaunchCommandLine("new launch parameters"); }
    void Run(void* param, bool, uint64_t) override { Run(param); }
    int GetCallbackSizeBytes() override { return 1; }
};
// v34: SteamNetworkingMessagesSessionRequest_t (1251): someone I haven't written to yet sends me something ("Join
// Game" on me). Until I accept, nothing of theirs arrives. Only friends are let through; the core then decides
// (and tells a friend why not). Its one field is the SteamNetworkingIdentity.
bool IsFriend(uint64_t id);
void AcceptId(uint64_t id);
ULONGLONG g_wroteAt = 0;
class SessionRequest final : public CallbackBase {
public:
    void Run(void* param) override {
        uint64_t from = 0;
        if (!param || !Copy(param, from)) return;
        const bool ok = from && IsFriend(from);
        Log(ok ? "Steam: a friend's game asks to connect: accepted%s" : "Steam: a connection from someone who isn't a friend: ignored%s", "");
        if (ok) { AcceptId(from); g_wroteAt = GetTickCount64(); }
    }
    static bool Copy(void* param, uint64_t& from) {
        __try {
            int32_t type = 0;
            std::memcpy(&type, param, 4);
            if (type == kIdentitySteamId) std::memcpy(&from, static_cast<const char*>(param) + 8, 8);
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
    void Run(void* param, bool, uint64_t) override { Run(param); }
    int GetCallbackSizeBytes() override { return int(sizeof(Identity)); }
};
SessionRequest g_cbSession;
JoinRequested g_cbJoin;
NewLaunch g_cbLaunch;

bool IsFriend(uint64_t id) {
    const int n = SafeFriendCount();
    for (int i = 0; i < n && i < 2000; ++i) if (SafeFriendByIndex(i) == id) return true;
    return false;
}
void AcceptId(uint64_t id) {
    const Identity who = Id(id);
    __try { g.accept(g.msgs, &who); } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

bool SafeLaunchCmd(char* buf, int n) {
    __try { g.launchCmd(g.apps, buf, n); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void ReadLaunchCommandLine(const char* how) {
    if (!g.launchCmd || !g.apps) return;
    char buf[512] = {};
    if (!SafeLaunchCmd(buf, int(sizeof buf - 1))) return;
    if (const uint64_t host = ParseJoin(buf)) QueueJoin(host, how);
}

// Started by an invite: Steam puts the connect string on the command line.
void ReadStartCommandLine() {
    char cl[1024] = {};
    WideCharToMultiByte(CP_UTF8, 0, GetCommandLineW(), -1, cl, int(sizeof cl - 1), nullptr, nullptr);
    if (const uint64_t host = ParseJoin(cl)) QueueJoin(host, "started by an invite");
    ReadLaunchCommandLine("started by an invite");
}

template <class F> void LoadOptional(HMODULE m, const char* name, F& out) {
    out = reinterpret_cast<F>(GetProcAddress(m, name));
    if (!out) Log("Steam: %s missing (its button stays hidden)", name);
}

} // namespace

uint64_t ParseJoin(const std::string& text) {
    const size_t at = text.find("+scit_join");
    if (at == std::string::npos) return 0;
    size_t p = at + 10;
    while (p < text.size() && (text[p] == ' ' || text[p] == '=' || text[p] == '"')) ++p;
    uint64_t v = 0;
    int digits = 0;
    while (p < text.size() && text[p] >= '0' && text[p] <= '9' && digits < 20) {
        v = v * 10 + uint64_t(text[p] - '0');
        ++p;
        ++digits;
    }
    return digits >= 1 ? v : 0;
}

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
    // v16: invites.
    GetIfaceFn appsV = nullptr;
    LoadOptional(m, "SteamAPI_SteamApps_v008", appsV);
    LoadOptional(m, "SteamAPI_ISteamFriends_ActivateGameOverlayInviteDialogConnectString", g.overlayInvite);
    LoadOptional(m, "SteamAPI_ISteamFriends_InviteUserToGame", g.invite);
    LoadOptional(m, "SteamAPI_ISteamFriends_GetFriendPersonaState", g.personaState);
    LoadOptional(m, "SteamAPI_ISteamUtils_IsOverlayEnabled", g.overlayEnabled);
    LoadOptional(m, "SteamAPI_ISteamApps_GetLaunchCommandLine", g.launchCmd);
    LoadOptional(m, "SteamAPI_RegisterCallback", g.registerCb);
    LoadOptional(m, "SteamAPI_UnregisterCallback", g.unregisterCb);
    __try {
        if (appsV) g.apps = appsV();
        if (g.registerCb) {
            g.registerCb(static_cast<CallbackBase*>(&g_cbJoin), 337);
            g.registerCb(static_cast<CallbackBase*>(&g_cbLaunch), 1014);
            g.registerCb(static_cast<CallbackBase*>(&g_cbSession), 1251);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { Log("Steam: registering the invite callbacks failed%s", ""); }
    ReadStartCommandLine();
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

bool Wrote(double within) { return g_wroteAt && double(GetTickCount64() - g_wroteAt) < within * 1000.0; }

void Receive(int channel, std::vector<Received>& out) {
    if (!g_ok) return;
    void* msgs[64] = {};
    const int n = SafeReceive(channel, msgs, 64);
    for (int i = 0; i < n && i < 64; ++i) {
        const char* data = nullptr;
        int size = 0;
        uint64_t from = 0;
        if (msgs[i] && SafeMessage(msgs[i], data, size, from)) {
            static uint64_t s_last = 0;   // a partner sends 20 a second: look the list up only for someone new
            static bool s_friend = false;
            if (from != s_last) { s_last = from; s_friend = IsFriend(from); }
            out.push_back({ std::string(data, size_t(size)), from, s_friend });
        }
        if (msgs[i]) SafeRelease(msgs[i]);
    }
}

void Accept(uint64_t from) {
    if (!g_ok || !from) return;
    AcceptId(from);
}

void Close(uint64_t with) {
    if (!g_ok || !with) return;
    const Identity id = Id(with);
    __try { g.close(g.msgs, &id); } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

} // namespace scit::net::steam

namespace scit::net::steam {

std::string ConnectString() { return g_ok ? "+scit_join " + std::to_string(g_me) : std::string(); }

bool OverlayAvailable() {
    if (!g_ok || !g.overlayInvite) return false;
    if (!g.overlayEnabled) return true;
    __try { return g.overlayEnabled(g.utils); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

namespace {
bool SafeOverlay(const char* connect) {
    __try { g.overlayInvite(g.friends, connect); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool SafeInvite(uint64_t id, const char* connect) {
    __try { return g.invite(g.friends, id, connect); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
int SafePersonaState(uint64_t id) {
    __try { return g.personaState(g.friends, id); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
std::vector<Friend> g_online;
double g_onlineAt = -10.0;
} // namespace

bool OpenInviteOverlay() {
    if (!OverlayAvailable()) return false;
    const std::string c = ConnectString();
    const bool ok = SafeOverlay(c.c_str());
    Log(ok ? "Steam: invite overlay opened%s" : "Steam: the invite overlay failed%s", "");
    return ok;
}

bool InviteToGame(uint64_t id) {
    if (!g_ok || !g.invite || !id) return false;
    const std::string c = ConnectString();
    const bool ok = SafeInvite(id, c.c_str());
    Log(ok ? "Steam: invite sent%s" : "Steam: the invite was refused%s", "");
    return ok;
}

const std::vector<Friend>& OnlineFriends(double now) {
    if (!g_ok || now - g_onlineAt < 1.0) return g_online;
    g_onlineAt = now;
    std::vector<Friend> playing, online;
    const int n = SafeFriendCount();
    for (int i = 0; i < n && i < 2000; ++i) {
        const uint64_t id = SafeFriendByIndex(i);
        if (!id) continue;
        Friend f;
        f.id = id;
        f.in_game = InGame(id);
        if (!f.in_game && (!g.personaState || SafePersonaState(id) == 0)) continue;   // 0: offline
        f.name = NameOf(id);
        if (f.in_game) {
            const char* rp = SafeRich(id);
            f.coop = rp ? rp : "";
        }
        (f.in_game ? playing : online).push_back(std::move(f));
    }
    auto byName = [](const Friend& a, const Friend& b) { return _stricmp(a.name.c_str(), b.name.c_str()) < 0; };
    std::sort(playing.begin(), playing.end(), byName);
    std::sort(online.begin(), online.end(), byName);
    playing.insert(playing.end(), online.begin(), online.end());
    g_online.swap(playing);
    return g_online;
}

bool TakeJoinRequest(uint64_t& host) {
    if (g_joins.empty()) return false;
    host = g_joins.front();
    g_joins.erase(g_joins.begin());
    return true;
}

} // namespace scit::net::steam
