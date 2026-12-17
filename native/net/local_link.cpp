// See local_link.hpp.
#include "net/local_link.hpp"
#include "diagnostics/logger.hpp"

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <chrono>
#include <cstring>
#include <deque>
#include <map>
#include <random>

namespace scit::net::local {
namespace {

using diagnostics::LogLevel;
constexpr char kMagic[4] = { 'S', 'C', 'L', 'K' };
constexpr uint8_t kBeacon = 0, kData = 1;
constexpr double kBeaconEvery = 1.0, kForgetAfter = 3.0;

double Clock() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

void PutU64(std::string& s, uint64_t v) { s.append(reinterpret_cast<const char*>(&v), 8); }
void PutStr(std::string& s, const std::string& v) {
    const uint8_t n = uint8_t(std::min<size_t>(v.size(), 200));
    s += char(n);
    s.append(v, 0, n);
}

} // namespace

struct Endpoint {
    SOCKET sock = INVALID_SOCKET;
    int slot = -1;
    uint64_t id = 0;
    std::string name, coop;
    double lastBeacon = -1e9;
    struct Peer { Friend f; uint16_t port = 0; double seen = 0; };
    std::map<uint64_t, Peer> peers;
    std::vector<Friend> list;
    std::deque<Received> inbox[2];
};

namespace {

bool g_wsa = false;
Endpoint* g_default = nullptr;
bool g_tried = false;

void SendTo(Endpoint* e, uint16_t port, const std::string& pkt) {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    sendto(e->sock, pkt.data(), int(pkt.size()), 0, reinterpret_cast<sockaddr*>(&a), sizeof a);
}

void Beacon(Endpoint* e) {
    std::string p(kMagic, 4);
    p += char(kBeacon);
    PutU64(p, e->id);
    PutStr(p, e->name);
    PutStr(p, e->coop);
    for (int k = 0; k < kPorts; ++k)
        if (k != e->slot) SendTo(e, uint16_t(kFirstPort + k), p);
}

// Read everything waiting; beacons update the peers, data goes to the inbox of its channel.
void Pump(Endpoint* e) {
    if (!e || e->sock == INVALID_SOCKET) return;
    const double now = Clock();
    if (now - e->lastBeacon >= kBeaconEvery) { e->lastBeacon = now; Beacon(e); }
    char buf[2048];
    for (int n = 0; n < 256; ++n) {
        sockaddr_in from{};
        int fl = sizeof from;
        const int got = recvfrom(e->sock, buf, sizeof buf, 0, reinterpret_cast<sockaddr*>(&from), &fl);
        if (got < 0) break;   // WSAEWOULDBLOCK (or a port-unreachable echo): nothing more now
        if (got < 13 || std::memcmp(buf, kMagic, 4) != 0) continue;
        uint64_t id = 0;
        std::memcpy(&id, buf + 5, 8);
        if (id == e->id) continue;
        const uint16_t port = ntohs(from.sin_port);
        auto& peer = e->peers[id];
        peer.f.id = id;
        peer.port = port;
        peer.seen = now;
        if (buf[4] == kBeacon) {
            size_t at = 13;
            auto str = [&](std::string& out) {
                if (at >= size_t(got)) return;
                const size_t len = uint8_t(buf[at++]);
                if (at + len > size_t(got)) { at = size_t(got); return; }
                out.assign(buf + at, len);
                at += len;
            };
            std::string nm, co;
            str(nm);
            str(co);
            peer.f.name = nm;
            peer.f.coop = co;
        } else if (buf[4] == kData && got >= 14) {
            const int ch = buf[13] & 1;
            if (e->inbox[ch].size() < 512) e->inbox[ch].push_back({ std::string(buf + 14, size_t(got) - 14), id, true });
        }
    }
    for (auto it = e->peers.begin(); it != e->peers.end();)
        it = now - it->second.seen > kForgetAfter ? e->peers.erase(it) : std::next(it);
}

} // namespace

Endpoint* OpenEndpoint() {
    if (!g_wsa) {
        WSADATA w{};
        if (WSAStartup(MAKEWORD(2, 2), &w) != 0) return nullptr;
        g_wsa = true;
    }
    auto* e = new Endpoint;
    for (int k = 0; k < kPorts && e->slot < 0; ++k) {
        SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (s == INVALID_SOCKET) break;
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_port = htons(uint16_t(kFirstPort + k));
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        BOOL excl = TRUE;
        setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&excl), sizeof excl);
        if (bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a) == 0) {
            int buf = 1 << 20;   // localhost UDP drops only when the buffer overflows: keep it large
            setsockopt(s, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<const char*>(&buf), sizeof buf);
            u_long nb = 1;
            ioctlsocket(s, FIONBIO, &nb);
            // Windows reports "port unreachable" of an earlier sendto as an error on recvfrom: turn that off.
            BOOL off = FALSE;
            DWORD ret = 0;
            WSAIoctl(s, _WSAIOW(IOC_VENDOR, 12) /* SIO_UDP_CONNRESET */, &off, sizeof off, nullptr, 0, &ret, nullptr, nullptr);
            e->sock = s;
            e->slot = k;
        } else {
            closesocket(s);
        }
    }
    if (e->slot < 0) { delete e; return nullptr; }
    std::random_device rd;
    e->id = ((uint64_t(rd()) << 32) | rd()) | 1ull;
    e->name = "Santa " + std::to_string(e->slot + 1);
    return e;
}

void CloseEndpoint(Endpoint* e) {
    if (!e) return;
    if (e->sock != INVALID_SOCKET) closesocket(e->sock);
    delete e;
}

uint64_t IdOf(Endpoint* e) { return e ? e->id : 0; }
void SetPresence(Endpoint* e, const std::string& coop) {
    if (!e || e->coop == coop) return;
    e->coop = coop;
    e->lastBeacon = -1e9;   // tell the others right away (an invite)
}
const std::vector<Friend>& FriendsOf(Endpoint* e, double) {
    static const std::vector<Friend> none;
    if (!e) return none;
    Pump(e);
    e->list.clear();
    for (const auto& [id, p] : e->peers) e->list.push_back(p.f);
    return e->list;
}
bool SendFrom(Endpoint* e, uint64_t to, const std::string& data, int channel) {
    if (!e || data.size() > 1900) return false;
    Pump(e);
    const auto it = e->peers.find(to);
    if (it == e->peers.end()) {
        // Not heard from yet: try every other port (the id inside tells the receiver who it's for).
        for (int k = 0; k < kPorts; ++k)
            if (k != e->slot) {
                std::string p(kMagic, 4);
                p += char(kData);
                PutU64(p, e->id);
                p += char(channel & 1);
                p += data;
                SendTo(e, uint16_t(kFirstPort + k), p);
            }
        return true;
    }
    std::string p(kMagic, 4);
    p += char(kData);
    PutU64(p, e->id);
    p += char(channel & 1);
    p += data;
    SendTo(e, it->second.port, p);
    return true;
}
void ReceiveAt(Endpoint* e, int channel, std::vector<Received>& out) {
    if (!e) return;
    Pump(e);
    auto& q = e->inbox[channel & 1];
    for (int n = 0; n < 64 && !q.empty(); ++n) {
        out.push_back(std::move(q.front()));
        q.pop_front();
    }
}

// ---- the copy's own endpoint ----
bool Init() {
    if (!g_tried) {
        g_tried = true;
        g_default = OpenEndpoint();
        if (g_default)
            diagnostics::Logger::Instance().Log(LogLevel::Info, "coop", "local co-op: this copy is %s (UDP 127.0.0.1:%d)",
                                                g_default->name.c_str(), kFirstPort + g_default->slot);
        else
            diagnostics::Logger::Instance().Log(LogLevel::Warn, "coop", "local co-op: no free port in %d-%d", kFirstPort, kFirstPort + kPorts - 1);
    }
    return g_default != nullptr;
}
bool Available() { return g_default != nullptr; }
Endpoint* Default() { return g_default; }
int Slot() { return g_default ? g_default->slot : -1; }
uint64_t MyId() { return IdOf(g_default); }
std::string MyName() { return g_default ? g_default->name : std::string(); }
const std::vector<Friend>& FriendsInGame(double now) { return FriendsOf(g_default, now); }
std::string NameOf(uint64_t id) {
    if (!g_default) return std::string();
    const auto it = g_default->peers.find(id);
    return it != g_default->peers.end() ? it->second.f.name : std::string("Santa");
}
void SetRichPresence(const char* key, const char* value) {
    if (key && std::strcmp(key, "scit_coop") == 0) SetPresence(g_default, value ? value : "");
}
bool Send(uint64_t to, const std::string& data, bool, int channel) { return SendFrom(g_default, to, data, channel); }
void Receive(int channel, std::vector<Received>& out) { ReceiveAt(g_default, channel, out); }
void Accept(uint64_t) {}
void Close(uint64_t) {}

} // namespace scit::net::local
