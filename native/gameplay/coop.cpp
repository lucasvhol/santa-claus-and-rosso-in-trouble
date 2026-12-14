// See coop.hpp.
#include "gameplay/coop.hpp"
#include "core/config.hpp"
#include "core/version_detect.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "gameplay/coop_proto.hpp"
#include "gameplay/random_chapter.hpp"
#include "menu/native_menu.hpp"
#include "net/steam_link.hpp"
#include "random/hard_version.hpp"
#include "rendering/world_camera.hpp"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <deque>
#include <set>
#include <vector>

namespace scit::gameplay::coop {
namespace {

namespace cp = coopproto;
namespace steam = net::steam;
using diagnostics::LogLevel;

void Log(const char* fmt, ...) {
    char b[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    diagnostics::Logger::Instance().Log(LogLevel::Info, "coop", "%s", b);
}

constexpr int kChanPresence = 0, kChanEvents = 1;
constexpr uint64_t kEchoId = 1;           // the loopback partner
constexpr double kTimeout = 12.0;         // no word from the partner this long: gone
constexpr double kDrawDelay = 0.12;       // the partner is drawn this far in the past (smooth between samples)

enum class State { Idle, Inviting, Joining, Connected };
State g_state = State::Idle;
uint64_t g_partner = 0;
bool g_leader = false;
std::string g_partnerName;
double g_lastHeard = 0, g_lastHello = -10, g_lastPresence = -10, g_now = 0;
bool g_loopback = false, g_loopbackWas = false;
uint32_t g_seq = 0;
cp::SeqFilter g_seqIn;
cp::Trail g_trail;
cp::Message g_partnerLast;                // their last presence
bool g_havePartnerPos = false;

std::string g_notice;
double g_noticeUntil = 0;
void Notify(const std::string& t, double secs = 5.0) { g_notice = t; g_noticeUntil = g_now + secs; Log("notice: %s", t.c_str()); }

// Loopback: what we send comes back after a second, as the partner.
struct Echo { double at; cp::Message m; };
std::deque<Echo> g_echo;

// ---- names: the game font has Latin letters only ----
std::string Plain(const std::string& utf8) {
    std::string out;
    for (size_t i = 0; i < utf8.size() && out.size() < 20; ++i) {
        const unsigned char ch = static_cast<unsigned char>(utf8[i]);
        if (ch >= 0x20 && ch < 0x7F) out += char(ch);
        else if (ch >= 0xC0) out += '?';   // the start of a multi-byte letter
    }
    return out.empty() ? std::string("Friend") : out;
}
std::wstring Wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }

// ---- this game's state ----
cp::Where Here(bool& inLevel) {
    cp::Where w;
    int e = 0, l = 0;
    inLevel = game::InLevel() && game::SessionLevel(e, l);
    if (inLevel) {
        w.episode = int16_t(e);
        w.level = int16_t(l);
        w.hard = uint8_t(e == random_chapter::kEpisode ? random_chapter::CurrentHard() : 0);
    }
    return w;
}

uint32_t GameStamp() { return core::kKnownTimestamp_20230706; }

cp::Message Base(cp::Kind k) {
    cp::Message m;
    m.kind = k;
    m.sender = g_loopback ? kEchoId : steam::MyId();
    return m;
}

void SendMsg(const cp::Message& m, bool reliable) {
    if (g_loopback) {
        cp::Message e = m;
        if (e.kind == cp::Kind::Presence) e.x += 2.0f;   // beside you, so you can see it
        g_echo.push_back({ g_now + 1.0, e });
        return;
    }
    steam::Send(g_partner, cp::Encode(m), reliable, reliable ? kChanEvents : kChanPresence);
}

void SendHello(bool reply) {
    cp::Message m = Base(cp::Kind::Hello);
    m.gameStamp = GameStamp();
    m.hardVersion = uint32_t(scit::random::kHardVersion);
    m.leader = g_leader;
    m.reply = reply;
    SendMsg(m, true);
}

void SetPresence(const std::string& v) { if (!g_loopback) steam::SetRichPresence("scit_coop", v.c_str()); }

void Reset(const char* why) {
    if (g_state != State::Idle) Log("session ended: %s", why);
    if (g_partner && !g_loopback) steam::Close(g_partner);
    g_state = State::Idle;
    g_partner = 0;
    g_leader = false;
    g_partnerName.clear();
    g_trail.Clear();
    g_seqIn = cp::SeqFilter{};
    g_havePartnerPos = false;
    g_echo.clear();
    SetPresence("");
}

// ---- the level: presents and checkpoints by element index (the same level file on both PCs) ----
struct Tracked { uint8_t* elem; uint32_t behaviour; bool had; game::Vec3 pos; int order; };
void* g_levelPtr = nullptr;
cp::Where g_levelWhere;
std::vector<Tracked> g_tracked;           // presents and checkpoints
std::vector<uint32_t> g_index;            // element index of each tracked one
bool g_haveStart = false;
game::Vec3 g_start{};
int g_myFurthest = -1;                    // the furthest checkpoint (route order) that set my respawn

void ScanLevel() {
    g_tracked.clear();
    g_index.clear();
    uint32_t i = 0;
    game::ForEachElement([&](const game::Element& e) {
        if (e.behaviour == game::kBehaviourPresent || e.behaviour == game::kBehaviourSavepoint) {
            g_tracked.push_back({ e.elem, e.behaviour, (e.flags & 1) != 0, e.pos, -1 });
            g_index.push_back(i);
        }
        ++i;
        return true;
    });
    std::vector<cp::V3> cps;
    std::vector<size_t> which;
    for (size_t k = 0; k < g_tracked.size(); ++k)
        if (g_tracked[k].behaviour == game::kBehaviourSavepoint) { cps.push_back({ g_tracked[k].pos.x, g_tracked[k].pos.y, g_tracked[k].pos.z }); which.push_back(k); }
    const auto order = cp::CheckpointOrder({ g_start.x, g_start.y, g_start.z }, cps);
    for (size_t k = 0; k < which.size(); ++k) g_tracked[which[k]].order = order[k];
    g_myFurthest = -1;
    for (const Tracked& t : g_tracked)
        if (t.behaviour == game::kBehaviourSavepoint && t.had) g_myFurthest = std::max(g_myFurthest, t.order);
}

Tracked* FindTracked(uint32_t index, size_t* slot = nullptr) {
    for (size_t k = 0; k < g_index.size(); ++k)
        if (g_index[k] == index) { if (slot) *slot = k; return &g_tracked[k]; }
    return nullptr;
}

float Dist(const game::Vec3& a, float x, float y, float z) {
    const float dx = a.x - x, dy = a.y - y, dz = a.z - z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// The partner's element: by index, checked by where it is; else the nearest of that kind within reach
// (in case the game added elements of its own on one side, e.g. a creature's shots).
Tracked* Match(const cp::Message& m, uint32_t behaviour, float reach, const float* elemPos) {
    Tracked* t = FindTracked(m.index);
    const float px = elemPos ? elemPos[0] : m.x, py = elemPos ? elemPos[1] : m.y, pz = elemPos ? elemPos[2] : m.z;
    if (t && t->behaviour == behaviour && Dist(t->pos, px, py, pz) <= reach) return t;
    Tracked* best = nullptr;
    float bd = reach;
    for (Tracked& c : g_tracked) {
        if (c.behaviour != behaviour) continue;
        const float d = Dist(c.pos, px, py, pz);
        if (d <= bd) { bd = d; best = &c; }
    }
    return best;
}

// My own pickups and checkpoints, sent to the partner.
void WatchLevel(const cp::Where& here) {
    if (g_tracked.empty()) return;
    for (size_t k = 0; k < g_tracked.size(); ++k) {
        Tracked& t = g_tracked[k];
        uint32_t flags = 0;
        if (!game::ReadU32(t.elem + game::kElemFlags, flags)) continue;
        const bool now = (flags & 1) != 0;
        if (now && !t.had) {
            if (t.behaviour == game::kBehaviourPresent) {
                cp::Message m = Base(cp::Kind::Present);
                m.where = here;
                m.index = g_index[k];
                m.x = t.pos.x; m.y = t.pos.y; m.z = t.pos.z;
                SendMsg(m, true);
                Log("present #%u picked up: sent", m.index);
            } else {
                cp::Message m = Base(cp::Kind::Checkpoint);
                m.where = here;
                m.index = g_index[k];
                game::Vec3 feet{};
                game::GetPos(feet);
                float yaw = 0.f;
                if (uint8_t* pl = game::Player()) game::ReadF(pl + game::kPlayerYaw, yaw);
                m.x = feet.x; m.y = feet.y; m.z = feet.z; m.yaw = yaw;
                SendMsg(m, true);
                g_myFurthest = std::max(g_myFurthest, t.order);
                Log("checkpoint #%u (route place %d) reached: sent", m.index, t.order);
            }
        }
        t.had = now;
    }
}

void ApplyPresent(const cp::Message& m) {
    Tracked* t = Match(m, game::kBehaviourPresent, 1.5f, nullptr);   // a present's message carries its own place
    if (!t) {
        Log("partner's present #%u: not this level's (ignored)", m.index);
        return;
    }
    if (t->had) { Log("partner's present #%u: taken here already", m.index); return; }
    const bool counted = game::CollectPresentForPartner(t->elem);
    if (!counted) {   // the fallback: at least gone
        uint32_t flags = 0;
        if (game::ReadU32(t->elem + game::kElemFlags, flags)) game::WriteU32(t->elem + game::kElemFlags, flags | 1u);
    }
    t->had = true;
    game::SpawnPresentSparkle(t->pos, 0);
    game::PlaySound("Present_Collected", &t->pos, 0.6f);
    Log("partner's present #%u collected here (%s)", m.index, counted ? "counted" : "not counted: the game's counter wasn't reachable");
}

void ApplyCheckpoint(const cp::Message& m) {
    // A checkpoint's message carries where the partner stood: within its reach (12 m is generous).
    Tracked* t = Match(m, game::kBehaviourSavepoint, 12.f, nullptr);
    if (!t) {
        Log("partner's checkpoint #%u: not this level's (ignored)", m.index);
        return;
    }
    // Respawn first, so checkpoint travel takes the new respawn point as this checkpoint's place.
    const bool moves = cp::MovesRespawn(t->order, g_myFurthest);
    if (moves && game::SetRespawn({ m.x, m.y, m.z }, m.yaw)) g_myFurthest = t->order;
    if (!t->had) {
        uint32_t flags = 0;
        if (game::ReadU32(t->elem + game::kElemFlags, flags)) game::WriteU32(t->elem + game::kElemFlags, flags | 1u);
        t->had = true;
        game::PlaySound("Waypoint_Reached", &t->pos, 0.5f);
    }
    Log("partner's checkpoint #%u (route place %d, mine %d): %s", m.index, t->order, g_myFurthest,
        moves ? "my respawn moves there" : "behind mine, respawn kept");
    if (moves) Notify(g_partnerName + " reached a checkpoint - you'll come back there", 4.0);
}

// ---- level sync: the partner follows the leader from the menus ----
double g_lastFollow = -100, g_lastElsewhere = -100;
bool InMenus() {
    auto* desk = static_cast<uint8_t*>(game::Desk());
    uint32_t mode = 0, sub = 6;
    if (!desk || !game::ReadU32(desk + game::kDeskMode, mode) || mode != 1) return false;
    game::ReadU32(desk + game::kDeskSubScreen, sub);
    return !menu::IsOpen() && (game::WindowVisible(game::kDeskMainMenu) || sub != 6);
}
void Follow(const cp::Where& here, bool inLevel) {
    if (g_leader || !g_havePartnerPos || !g_partnerLast.inLevel) return;
    const cp::Where& lead = g_partnerLast.where;
    if (inLevel && here == lead) return;
    if (inLevel) {
        if (g_now - g_lastElsewhere > 20.0) {
            g_lastElsewhere = g_now;
            char b[128];
            std::snprintf(b, sizeof b, "%s is in level %d-%d - quit to the menu to join", g_partnerName.c_str(), lead.episode, lead.level);
            Notify(b, 6.0);
        }
        return;
    }
    if (!InMenus() || g_now - g_lastFollow < 6.0) return;
    g_lastFollow = g_now;
    if (lead.episode == random_chapter::kEpisode) {
        if (!lead.hard) { Log("leader is in a Random level: can't follow"); return; }
        if (!random_chapter::StartHard(lead.hard)) { Log("Hard chapter %d not ready here yet", lead.hard); return; }
    }
    if (lead.episode < 1 || lead.episode > 6 || lead.level < 1 || lead.level > 9) return;
    const bool ok = menu::StartLevel(lead.episode, lead.level);
    Log("following %s into level %d-%d%s: %s", g_partnerName.c_str(), lead.episode, lead.level, lead.hard ? " (Hard)" : "", ok ? "started" : "failed");
}

// ---- receiving ----
void Handle(const cp::Message& m) {
    if (m.kind == cp::Kind::Hello) {
        if (g_state == State::Idle || m.sender != g_partner) return;   // invites are seen through rich presence
        cp::Message mine = Base(cp::Kind::Hello);
        mine.gameStamp = GameStamp();
        mine.hardVersion = uint32_t(scit::random::kHardVersion);
        std::string why;
        if (!cp::Compatible(mine, m, why)) {
            Notify("Can't play with " + g_partnerName + ": " + why, 8.0);
            cp::Message bye = Base(cp::Kind::Bye);
            SendMsg(bye, true);
            Reset(why.c_str());
            return;
        }
        g_lastHeard = g_now;
        if (g_state != State::Connected) {
            g_state = State::Connected;
            SetPresence("with:" + std::to_string(g_partner));
            Notify("Playing together with " + g_partnerName + (g_leader ? " - you lead" : " - they lead"), 6.0);
            Log("connected to %s (%s)", g_partnerName.c_str(), g_leader ? "leader" : "partner");
            if (!m.reply) SendHello(true);
        }
        return;
    }
    if (g_state != State::Connected || m.sender != g_partner) return;
    g_lastHeard = g_now;
    bool inLevel = false;
    const cp::Where here = Here(inLevel);
    switch (m.kind) {
    case cp::Kind::Presence:
        if (!g_seqIn.Accept(m.seq)) return;
        if (!g_havePartnerPos || m.where != g_partnerLast.where || m.inLevel != g_partnerLast.inLevel) g_trail.Clear();
        g_partnerLast = m;
        g_havePartnerPos = true;
        if (m.inLevel) g_trail.Add(g_now, m.x, m.y, m.z);
        break;
    case cp::Kind::Present:
        if (inLevel && m.where == here) ApplyPresent(m);
        break;
    case cp::Kind::Checkpoint:
        if (inLevel && m.where == here) ApplyCheckpoint(m);
        break;
    case cp::Kind::Bye:
        Notify(g_partnerName + " left the game together", 6.0);
        Reset("the partner left");
        break;
    default: break;
    }
}

void Pump() {
    if (g_loopback) {
        while (!g_echo.empty() && g_echo.front().at <= g_now) {
            cp::Message m = g_echo.front().m;
            g_echo.pop_front();
            if (m.kind == cp::Kind::Hello) continue;
            Handle(m);
        }
        return;
    }
    std::vector<steam::Received> in;
    steam::Receive(kChanEvents, in);
    steam::Receive(kChanPresence, in);
    for (const auto& r : in) {
        cp::Message m;
        if (cp::Decode(r.data, m) && m.sender != steam::MyId()) Handle(m);
    }
}

bool g_available = false;

} // namespace

// v12: co-op is set aside for now (the user's call); the code stays. Nothing of it runs (no Steam
// networking, no rich presence) and the Mod Options window has no Co-op page.
constexpr bool kCoopEnabled = false;

void Frame(const core::ModConfig& c, double now) {
    g_now = now;
    if (!kCoopEnabled) return;
    if (!game::CallsReady()) return;
    // Loopback (developer test): on / off with the setting.
    g_loopback = c.coop_loopback;
    if (g_loopback != g_loopbackWas) {
        Reset("loopback switched");
        g_loopbackWas = g_loopback;
        if (g_loopback) {
            g_state = State::Connected;
            g_partner = kEchoId;
            g_partnerName = "Echo";
            g_leader = true;
            g_lastHeard = now;
            Log("loopback on: playing with your own echo");
        }
    }
    if (!g_loopback && !g_available) {
        static bool tried = false;
        if (!tried) { tried = true; g_available = steam::Init(); }
        if (!g_available) return;
    }
    Pump();

    // Handshake: Hellos every second until both sides have one.
    if ((g_state == State::Inviting || g_state == State::Joining) && now - g_lastHello > 1.0) {
        g_lastHello = now;
        if (g_state == State::Joining) steam::Accept(g_partner);
        SendHello(false);
    }
    if (g_state == State::Connected && !g_loopback && now - g_lastHeard > kTimeout) {
        Notify("Lost the connection to " + g_partnerName, 8.0);
        Reset("timeout");
    }
    if (g_state == State::Connected && g_loopback) g_lastHeard = now;

    bool inLevel = false;
    const cp::Where here = Here(inLevel);
    // A new level (or the same one started again): read its presents and checkpoints.
    void* lvl = game::Level();
    if (!inLevel) { g_levelPtr = nullptr; g_tracked.clear(); g_index.clear(); g_haveStart = false; }
    else if (lvl != g_levelPtr || here != g_levelWhere) {
        game::Vec3 feet{};
        if (game::GetPos(feet)) {
            g_levelPtr = lvl;
            g_levelWhere = here;
            g_start = feet;
            g_haveStart = true;
            ScanLevel();
            Log("level %d-%d%s: %zu presents and checkpoints tracked", here.episode, here.level, here.hard ? " (Hard)" : "", g_tracked.size());
        }
    }
    if (g_state != State::Connected) return;

    if (inLevel && g_haveStart) WatchLevel(here);
    // Presence, 20 a second.
    if (now - g_lastPresence >= 0.05) {
        g_lastPresence = now;
        cp::Message m = Base(cp::Kind::Presence);
        m.seq = ++g_seq;
        m.where = here;
        m.inLevel = inLevel;
        game::Vec3 feet{};
        if (inLevel && game::GetPos(feet)) { m.x = feet.x; m.y = feet.y; m.z = feet.z; }
        if (uint8_t* pl = game::Player()) {
            game::ReadF(pl + game::kPlayerYaw, m.yaw);
            float air = 0.f;
            m.airborne = game::ReadF(pl + game::kPlayerAirTime, air) && air > 0.f;
        }
        SendMsg(m, false);
    }
    Follow(here, inLevel);
    if (Get().show) rendering::world_camera::SetWanted(true);
}

bool Available() { return g_available || g_loopback; }
bool Active() { return g_state == State::Connected; }

std::wstring StatusText() {
    if (!Available()) return L"Steam not available";
    switch (g_state) {
    case State::Inviting: return L"Inviting " + Wide(g_partnerName) + L"...";
    case State::Joining: return L"Joining " + Wide(g_partnerName) + L"...";
    case State::Connected: return L"Playing with " + Wide(g_partnerName) + (g_leader ? L" (you lead)" : L"");
    default: return L"Not playing together";
    }
}

namespace {
const std::vector<steam::Friend>& Friends() {
    static const std::vector<steam::Friend> none;
    return g_available && !g_loopback ? steam::FriendsInGame(g_now) : none;
}
bool InvitesMe(const steam::Friend& f) { return f.coop == "invite:" + std::to_string(steam::MyId()); }
} // namespace

int FriendCount() { return g_state == State::Connected ? 0 : std::min(5, int(Friends().size())); }
std::wstring FriendName(int i) {
    const auto& f = Friends();
    return i >= 0 && size_t(i) < f.size() ? Wide(Plain(f[size_t(i)].name)) : std::wstring();
}
std::wstring FriendAction(int i) {
    const auto& fs = Friends();
    if (i < 0 || size_t(i) >= fs.size()) return L"";
    const steam::Friend& f = fs[size_t(i)];
    if (g_partner == f.id && g_state == State::Inviting) return L"Invited - waiting";
    if (g_partner == f.id && g_state == State::Joining) return L"Joining...";
    if (InvitesMe(f)) return L"Wants to play - Join";
    if (f.coop.rfind("with:", 0) == 0) return L"Playing with someone";
    return L"Invite";
}
void PickFriend(int i) {
    const auto& fs = Friends();
    if (i < 0 || size_t(i) >= fs.size() || g_state == State::Connected) return;
    const steam::Friend f = fs[size_t(i)];
    if (g_partner == f.id && g_state != State::Idle) return;   // already on it
    Reset("a new choice");
    g_partner = f.id;
    g_partnerName = Plain(f.name);
    g_lastHello = -10;
    if (InvitesMe(f)) {
        g_state = State::Joining;
        g_leader = false;
        steam::Accept(f.id);
        SetPresence("joining:" + std::to_string(f.id));
        Log("joining %s", g_partnerName.c_str());
    } else {
        g_state = State::Inviting;
        g_leader = true;
        SetPresence("invite:" + std::to_string(f.id));
        Log("inviting %s", g_partnerName.c_str());
    }
}
bool CanLeave() { return g_state != State::Idle && !g_loopback; }
void Leave() {
    if (g_state == State::Connected) SendMsg(Base(cp::Kind::Bye), true);
    Reset("left");
}

bool CanGoToPartner() {
    bool inLevel = false;
    const cp::Where here = Here(inLevel);
    return Active() && inLevel && g_havePartnerPos && g_partnerLast.inLevel && g_partnerLast.where == here;
}
void GoToPartner() {
    if (!CanGoToPartner()) return;
    const game::Vec3 to{ g_partnerLast.x, g_partnerLast.y + 1.0f, g_partnerLast.z };
    Log("travel to %s: %s", g_partnerName.c_str(), game::Teleport(to) ? "done" : "failed");
}

View Get() {
    View v;
    bool inLevel = false;
    const cp::Where here = Here(inLevel);
    if (!Active() || !inLevel || !g_havePartnerPos || !g_partnerLast.inLevel || g_partnerLast.where != here) return v;
    if (!g_trail.At(g_now - kDrawDelay, v.x, v.y, v.z)) return v;
    v.show = true;
    v.name = g_partnerName;
    game::Vec3 me{};
    if (game::GetPos(me)) v.distance = Dist(me, v.x, v.y, v.z);
    return v;
}

std::string Notice(double now) { return now < g_noticeUntil ? g_notice : std::string(); }

} // namespace scit::gameplay::coop
