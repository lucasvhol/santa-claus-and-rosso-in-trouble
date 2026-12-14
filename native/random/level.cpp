// Ported from the author's earlier santa-patcher project (patcher/level.cpp), v9 Random chapter.
#include "random/level.hpp"
#include <cstring>

namespace level {
namespace {
template <class T> bool Get(const std::string& s, size_t& p, T& v) {
    if (p + sizeof(T) > s.size()) return false;
    memcpy(&v, s.data() + p, sizeof(T));
    p += sizeof(T);
    return true;
}
template <class T> void Put(std::string& s, const T& v) { s.append(reinterpret_cast<const char*>(&v), sizeof(T)); }
bool GetVec(const std::string& s, size_t& p, Vec3& v) { return Get(s, p, v.x) && Get(s, p, v.y) && Get(s, p, v.z); }
void PutVec(std::string& s, const Vec3& v) { Put(s, v.x); Put(s, v.y); Put(s, v.z); }
}  // namespace

bool Decompress(const uint8_t* s, size_t len, size_t rawSize, std::string& out) {
    out.assign(rawSize, '\0');
    if (!len) return rawSize == 0;
    uint8_t* o = reinterpret_cast<uint8_t*>(out.data());
    size_t ip = 0, op = 0;
    const int lvl = (s[0] >> 5) + 1;
    if (lvl != 1 && lvl != 2) return false;
    uint32_t ctrl = s[ip++] & 31;
    for (;;) {
        if (ctrl >= 32) {
            size_t n = (ctrl >> 5) - 1;
            size_t ofs = (ctrl & 31) << 8;
            if (lvl == 1) {
                if (n == 6) { if (ip >= len) return false; n += s[ip++]; }
                if (ip >= len) return false;
                ofs += s[ip++];
            } else {
                if (n == 6) {
                    uint8_t c;
                    do { if (ip >= len) return false; c = s[ip++]; n += c; } while (c == 255);
                }
                if (ip >= len) return false;
                const uint8_t c = s[ip++];
                ofs += c;
                if (c == 255 && (ctrl & 31) == 31) {
                    if (ip + 2 > len) return false;
                    ofs = (size_t(s[ip]) << 8) + s[ip + 1] + 8191;
                    ip += 2;
                }
            }
            n += 3;
            if (ofs + 1 > op || op + n > rawSize) return false;
            for (size_t i = 0; i < n; ++i, ++op) o[op] = o[op - ofs - 1];
        } else {
            const size_t n = ctrl + 1;
            if (ip + n > len || op + n > rawSize) return false;
            memcpy(o + op, s + ip, n);
            ip += n; op += n;
        }
        if (ip >= len) break;
        ctrl = s[ip++];
    }
    return op == rawSize;
}

std::string StoreLiteral(const std::string& raw) {
    std::string out;
    out.reserve(raw.size() + raw.size() / 32 + 1);
    for (size_t p = 0; p < raw.size(); p += 32) {
        const size_t n = raw.size() - p < 32 ? raw.size() - p : 32;
        out.push_back(char(n - 1));
        out.append(raw, p, n);
    }
    return out;
}

bool ParseBody(const std::string& raw, Level& lv, std::string& err) {
    size_t p = 0;
    uint32_t count = 0;
    if (!Get(raw, p, count) || count > 100000) { err = "bad record count"; return false; }
    lv.records.clear();
    lv.records.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        Record r;
        if (!Get(raw, p, r.kind)) { err = "records end early"; return false; }
        if (r.kind == 1) {
            if (!Get(raw, p, r.element) || (lv.version >= 3 && !Get(raw, p, r.index)) || !GetVec(raw, p, r.a) || !GetVec(raw, p, r.b) ||
                !Get(raw, p, r.rotation) || !Get(raw, p, r.path)) { err = "record cut short"; return false; }
        } else if (r.kind != 0) {
            err = "unknown record kind " + std::to_string(r.kind) + " at record " + std::to_string(i);
            return false;
        }
        lv.records.push_back(r);
    }
    uint32_t paths = 0;
    if (!Get(raw, p, paths) || paths > 10000) { err = "bad path count"; return false; }
    lv.paths.clear();
    for (uint32_t i = 0; i < paths; ++i) {
        Path w;
        uint16_t n = 0;
        if (!Get(raw, p, w.id) || !Get(raw, p, n)) { err = "bad path header"; return false; }
        w.points.resize(n);
        for (auto& v : w.points) if (!GetVec(raw, p, v)) { err = "path cut short"; return false; }
        lv.paths.push_back(std::move(w));
    }
    lv.extra = raw.substr(p);
    return true;
}

std::string WriteBody(const Level& lv) {
    std::string s;
    s.reserve(8 + lv.records.size() * 38);
    Put(s, uint32_t(lv.records.size()));
    for (auto& r : lv.records) {
        Put(s, r.kind);
        if (r.kind != 1) continue;
        Put(s, r.element); if (lv.version >= 3) Put(s, r.index); PutVec(s, r.a); PutVec(s, r.b); Put(s, r.rotation); Put(s, r.path);
    }
    Put(s, uint32_t(lv.paths.size()));
    for (auto& w : lv.paths) {
        Put(s, w.id);
        Put(s, uint16_t(w.points.size()));
        for (auto& v : w.points) PutVec(s, v);
    }
    s += lv.extra;
    return s;
}

bool Unpack(const std::string& f, std::string& raw, Level* parsed, std::string& err) {
    if (f.size() < 13 + 24 || memcmp(f.data(), "lvlx", 4) != 0) { err = "not a lvlx file"; return false; }
    uint32_t rawSize = 0, comp = 0;
    memcpy(&rawSize, f.data() + 5, 4);
    memcpy(&comp, f.data() + 9, 4);
    if (13 + size_t(comp) + 24 != f.size()) { err = "unexpected .dat layout"; return false; }
    if (!Decompress(reinterpret_cast<const uint8_t*>(f.data()) + 13, comp, rawSize, raw)) { err = "decompression failed"; return false; }
    if (!parsed) return true;
    parsed->version = uint8_t(f[4]);
    memcpy(parsed->trailer, f.data() + 13 + comp, 24);
    return ParseBody(raw, *parsed, err);
}

bool ParseLightmap(const std::string& s, Lightmap& lm, std::string& err) {
    size_t p = 0;
    uint32_t n = 0;
    if (!Get(s, p, n) || size_t(n) * 28 + 8 > s.size()) { err = "bad lightmap count"; return false; }
    lm.entries.resize(n);
    for (auto& e : lm.entries)
        if (!Get(s, p, e.record) || !Get(s, p, e.part) || !Get(s, p, e.x) || !Get(s, p, e.y) || !Get(s, p, e.w) ||
            !Get(s, p, e.h) || !Get(s, p, e.page)) { err = "lightmap entry cut short"; return false; }
    uint32_t pages = 0;
    if (!Get(s, p, pages) || pages > 256) { err = "bad lightmap page count"; return false; }
    lm.pages.clear();
    for (uint32_t i = 0; i < pages; ++i) {
        uint32_t len = 0;
        if (!Get(s, p, len) || len > 256 || p + len > s.size()) { err = "bad lightmap page name"; return false; }
        lm.pages.push_back(s.substr(p, len));
        p += len;
    }
    if (p != s.size()) { err = "data after the lightmap page list"; return false; }
    for (auto& e : lm.entries) if (e.page >= pages) { err = "lightmap entry on a missing page"; return false; }
    return true;
}

std::string WriteLightmap(const Lightmap& lm) {
    std::string s;
    Put(s, uint32_t(lm.entries.size()));
    for (auto& e : lm.entries) { Put(s, e.record); Put(s, e.part); Put(s, e.x); Put(s, e.y); Put(s, e.w); Put(s, e.h); Put(s, e.page); }
    Put(s, uint32_t(lm.pages.size()));
    for (auto& n : lm.pages) { Put(s, uint32_t(n.size())); s += n; }
    return s;
}

std::string Pack(const Level& lv) {
    const std::string raw = WriteBody(lv), comp = StoreLiteral(raw);
    std::string f = "lvlx";
    f.push_back(char(lv.version));
    Put(f, uint32_t(raw.size()));
    Put(f, uint32_t(comp.size()));
    f += comp;
    f.append(reinterpret_cast<const char*>(lv.trailer), 24);
    return f;
}

}  // namespace level
