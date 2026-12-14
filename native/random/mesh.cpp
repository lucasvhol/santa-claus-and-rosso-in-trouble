#include "random/mesh.hpp"
#include <cstring>

namespace scit::random {
namespace {
template <class T> bool Get(const std::string& s, size_t p, T& v) {
    if (p + sizeof(T) > s.size()) return false;
    memcpy(&v, s.data() + p, sizeof(T));
    return true;
}
// The 8 bytes after the format's first byte: the same in every mesh.
const uint8_t kFormatTail[8] = { 0x21, 0x80, 0x01, 0x0C, 0x20, 0x00, 0x00, 0x00 };
} // namespace

int MeshPartForLightmapPart(const std::string& res, int part) {
    static const struct { const char* name; int order[3]; } kOrder[] = {
        { "house04.crf", { 1, 0, 2 } },
        { "mushroom_ice.crf", { 1, 0, 2 } },
        { "grass_to_snow_full_t_a.crf", { 0, 2, 1 } },
        { "grass_to_snow_full_t_b.crf", { 2, 1, 0 } },
        { "grass_to_snow_length.crf", { 2, 0, 1 } },
    };
    if (part >= 0 && part < 3)
        for (const auto& o : kOrder)
            if (res == o.name) return o.order[part];
    return part;
}

bool ParseMesh(const std::string& d, Mesh& out, std::string& why) {
    out = Mesh{};
    if (d.size() < 0x3C || memcmp(d.data(), "fknc", 4) != 0) { why = "not a mesh"; return false; }
    uint32_t parts = 0;
    Get(d, 0x18, parts);
    Get(d, 0x1C, out.bmin);
    Get(d, 0x28, out.bmax);
    if (parts == 0 || parts > 64) { why = "bad part count"; return false; }
    size_t p = 0x34;
    for (uint32_t k = 0; k < parts; ++k) {
        // The next part starts within a few hundred bytes (after the previous part's bounds + materials).
        size_t at = std::string::npos;
        for (size_t q = p; q + 8 <= d.size() && q < p + 512; ++q) {
            uint32_t nv = 0, nt = 0;
            Get(d, q, nv);
            Get(d, q + 4, nt);
            if (nv == 0 || nv > 200000 || nt == 0 || nt > 400000) continue;
            const size_t f = q + 8 + size_t(nt) * 6;
            if (f + 9 > d.size() || memcmp(d.data() + f + 1, kFormatTail, 8) != 0) continue;
            at = q;
            break;
        }
        if (at == std::string::npos) { why = "part " + std::to_string(k) + " not found"; return false; }
        uint32_t nv = 0, nt = 0;
        Get(d, at, nv);
        Get(d, at + 4, nt);
        size_t q = at + 8;
        MeshPart mp;
        mp.index.resize(size_t(nt) * 3);
        memcpy(mp.index.data(), d.data() + q, mp.index.size() * 2);
        q += size_t(nt) * 6;
        const uint8_t fmt = uint8_t(d[q]);
        q += 9;
        if (fmt != 2) { out.skinned = true; why = "skinned"; return false; }
        if (q + size_t(nv) * 40 + 8 > d.size()) { why = "cut short"; return false; }
        mp.pos.resize(nv);
        mp.normal.resize(nv);
        for (uint32_t i = 0; i < nv; ++i) {
            const size_t v = q + size_t(i) * 32;
            Get(d, v, mp.pos[i]);
            const auto* n = reinterpret_cast<const uint8_t*>(d.data() + v + 12);
            mp.normal[i] = { (n[0] - 128) / 127.f, (n[1] - 128) / 127.f, (n[2] - 128) / 127.f };
        }
        q += size_t(nv) * 32 + 8;
        mp.lu.resize(nv);
        mp.lv.resize(nv);
        for (uint32_t i = 0; i < nv; ++i) {
            Get(d, q + size_t(i) * 8, mp.lu[i]);
            Get(d, q + size_t(i) * 8 + 4, mp.lv[i]);
        }
        q += size_t(nv) * 8;
        for (uint16_t ix : mp.index)
            if (ix >= nv) { why = "index out of range"; return false; }
        out.parts.push_back(std::move(mp));
        p = q;
    }
    return true;
}

} // namespace scit::random
