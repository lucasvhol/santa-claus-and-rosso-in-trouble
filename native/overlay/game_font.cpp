#include "overlay/game_font.hpp"
#include "overlay/hud_art.hpp"

#include "diagnostics/logger.hpp"
#include "menu/menu_files.hpp"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstring>

namespace scit::overlay::gamefont {
namespace {

std::atomic<int> g_state{ 0 };   // 0 not loaded, 2 ready, 3 failed
Font g_font;
skin::Image g_atlas;

uint16_t U16(const std::string& d, size_t o) { return uint16_t(uint8_t(d[o]) | uint8_t(d[o + 1]) << 8); }
int16_t I16(const std::string& d, size_t o) { return int16_t(U16(d, o)); }

// The codepoints the mod's panels use: printable ASCII and a few typographic marks.
std::vector<uint32_t> WantedCodepoints() {
    std::vector<uint32_t> cps;
    for (uint32_t c = 0x21; c < 0x7F; ++c) cps.push_back(c);
    for (uint32_t c : { 0x2018u, 0x2019u, 0x201Cu, 0x201Du, 0x2013u, 0x2014u, 0x2026u, 0x2022u, 0xB7u, 0xD7u }) cps.push_back(c);
    return cps;
}

} // namespace

const Glyph* Font::Find(uint32_t cp) const {
    if (cp < first || cp > last || cp - first >= index.size()) return nullptr;
    const uint16_t i = index[cp - first];
    return i < glyphs.size() ? &glyphs[i] : nullptr;
}

int Font::Kern(const Glyph& g, uint32_t next) const {
    for (const auto& [cp, adj] : g.kern) {
        if (cp == next) return adj;
    }
    return 0;
}

bool ParseJff(const std::string& d, Font& out, size_t* end) {
    if (d.size() < 0x24 || memcmp(d.data(), "ffdj", 4) != 0) return false;
    Font f;
    f.size = U16(d, 0x12);
    f.space = U16(d, 0x16);
    f.ascent = U16(d, 0x18);
    f.descent = U16(d, 0x1A);
    f.first = U16(d, 0x1E);
    f.last = U16(d, 0x20);
    const uint32_t count = U16(d, 0x22);
    if (f.size < 4 || f.size > 256 || f.first == 0 || f.last < f.first || count == 0 || count > 20000) return false;
    size_t pos = 0x24;
    f.glyphs.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        if (pos + 36 > d.size()) return false;
        Glyph g;
        g.x0 = U16(d, pos); g.y0 = U16(d, pos + 2); g.x1 = U16(d, pos + 4); g.y1 = U16(d, pos + 6);
        g.a = I16(d, pos + 8); g.b = I16(d, pos + 10); g.c = I16(d, pos + 12);
        g.h = U16(d, pos + 14); g.yoff = I16(d, pos + 16);
        g.channel = 2;
        for (int b = 0; b < 4; ++b) {
            if (uint8_t(d[pos + 24 + b]) == 0xFF) g.channel = b;
        }
        const uint16_t k = U16(d, pos + 28);
        if (g.x1 < g.x0 || g.y1 < g.y0 || pos + 36 + size_t(k) * 4 > d.size()) return false;
        for (uint16_t j = 0; j < k; ++j) g.kern.emplace_back(U16(d, pos + 36 + j * 4), I16(d, pos + 38 + j * 4));
        f.glyphs.push_back(std::move(g));
        pos += 36 + size_t(k) * 4;
    }
    const size_t entries = size_t(f.last - f.first + 1);
    if (pos + entries * 2 > d.size()) return false;
    f.index.resize(entries);
    for (size_t i = 0; i < entries; ++i) f.index[i] = U16(d, pos + i * 2);
    if (end) *end = pos + entries * 2;
    out = std::move(f);
    return true;
}

bool ParseJffSize(const std::string& d, int size, Font& out) {
    if (d.size() < 0x24) return false;
    const std::string head = d.substr(0, 0x10);
    std::string rest = d;
    for (int i = 0; i < 8; ++i) {
        Font f;
        size_t end = 0;
        if (!ParseJff(rest, f, &end)) return false;
        if (f.size == size) { out = std::move(f); return true; }
        rest = head + rest.substr(end);
    }
    return false;
}

skin::Image BuildAtlas(Font& font, const std::vector<uint8_t>& rgba, uint32_t w, uint32_t h) {
    // Shelf-pack the wanted glyphs with 2 px padding (mips stay clean) into a 512-wide atlas.
    constexpr uint32_t kW = 512, kPad = 2;
    struct Place { Glyph* g; uint32_t x, y; };
    std::vector<Place> places;
    uint32_t x = kPad, y = kPad, rowH = 0;
    for (uint32_t cp : WantedCodepoints()) {
        const Glyph* cg = font.Find(cp);
        if (!cg) continue;
        Glyph* g = const_cast<Glyph*>(cg);
        const uint32_t gw = g->x1 - g->x0, gh = g->y1 - g->y0;
        if (x + gw + kPad > kW) { x = kPad; y += rowH + kPad; rowH = 0; }
        places.push_back({ g, x, y });
        x += gw + kPad;
        rowH = std::max(rowH, gh);
    }
    uint32_t outH = 16;
    while (outH < y + rowH + kPad) outH *= 2;
    std::vector<uint8_t> out(size_t(kW) * outH * 4, 0);
    for (size_t i = 0; i < out.size(); i += 4) out[i] = out[i + 1] = out[i + 2] = 255;   // white, alpha = coverage
    // Memory byte (B G R A) -> DecodeDds' RGBA index.
    static const int kRgbaIndex[4] = { 2, 1, 0, 3 };
    for (const auto& p : places) {
        const Glyph& g = *p.g;
        const int src = kRgbaIndex[g.channel & 3];
        for (uint32_t yy = g.y0; yy < g.y1 && yy < h; ++yy) {
            for (uint32_t xx = g.x0; xx < g.x1 && xx < w; ++xx) {
                out[(size_t(p.y + yy - g.y0) * kW + (p.x + xx - g.x0)) * 4 + 3] = rgba[(size_t(yy) * w + xx) * 4 + src];
            }
        }
        p.g->u0 = float(p.x) / kW;
        p.g->v0 = float(p.y) / outH;
        p.g->u1 = float(p.x + (g.x1 - g.x0)) / kW;
        p.g->v1 = float(p.y + (g.y1 - g.y0)) / outH;
    }
    return skin::BuildMips(out, kW, outH);
}

void Load(const std::wstring& dataPak, const std::wstring& texturePak) {
    auto& log = diagnostics::Logger::Instance();
    std::string jff, dds;
    std::vector<uint8_t> rgba;
    uint32_t w = 0, h = 0;
    Font font;
    if (!menu::PakReadFile(dataPak, "ui/FntInika.jff", jff) || !ParseJff(jff, font)) {
        log.Log(diagnostics::LogLevel::Warn, "font", "ui/FntInika.jff missing or unreadable; using the bundled Inika");
        g_state = 3;
        return;
    }
    if (!menu::PakReadFile(texturePak, "textures/ui/FntInika_dc_dm_00.dds", dds) || !skin::DecodeDds(dds, rgba, w, h)) {
        log.Log(diagnostics::LogLevel::Warn, "font", "FntInika_dc_dm_00.dds missing or unreadable; using the bundled Inika");
        g_state = 3;
        return;
    }
    {
        Font big;   // v25: the size of the game's own counters
        if (ParseJffSize(jff, 50, big)) hudart::SetDigits(big, rgba, w, h);
    }
    g_atlas = BuildAtlas(font, rgba, w, h);
    g_font = std::move(font);
    log.Log(diagnostics::LogLevel::Info, "font", "game font loaded (%zu glyphs, %d px, atlas %ux%u)", g_font.glyphs.size(),
            g_font.size, g_atlas.w, g_atlas.h);
    g_state = 2;
}

const Font* LoadedFont() { return g_state.load() == 2 ? &g_font : nullptr; }
const skin::Image* LoadedAtlas() { return g_state.load() == 2 && !g_atlas.levels.empty() ? &g_atlas : nullptr; }
void ReleaseCpuAtlas() {
    g_atlas.levels.clear();
    g_atlas.levels.shrink_to_fit();
}

} // namespace scit::overlay::gamefont
