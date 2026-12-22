// The Definitive edition's Play, Levels and Characters screens (included in overlay_renderer.cpp): what definitive_play.inc says, drawn over
// the window's empty buttons in the game's font and the window's colours.
namespace {
struct PlayLook { D3DCOLOR top, bottom, bar; };
// By card: the snowy night of the HD game, the red of the first box, Rosso's spring day.
constexpr PlayLook kPlayLooks[3] = { { 0xff3568ab, 0xff0d2147, 0xff3f74b8 }, { 0xffb4483a, 0xff4b1613, 0xffb23a2c }, { 0xff63b9ec, 0xffc5ecf6, 0xff5d9a2f } };
}

void OverlayRenderer::DrawPlay(IDirect3DDevice9* device, const menu::PlayDraw& d, const core::ModConfig& cfg) {
    const float W = d.sx * play_w_, H = d.sy * play_h_, ox = d.ox * play_w_, oy = d.oy * play_h_;   // pixels per template unit
    const float u = H;
    const D3DCOLOR kInk = 0xff5c4d45, kSoft = 0xff86756a, kOlive = 0xff8d9b2c, kOliveDeep = 0xff5f6c12, kRim = 0xff8f7a66, kRed = 0xffaf2130,
                   kGold = 0xffffd66e, kCream = 0xfffffbe8;
    const auto fit = [&](float px, float room, const std::string& s) { const float w = GameMeasure(px, s); return w > room && w > 0.f ? px * room / w : px; };
    const auto left = [&](float px, float x, float cy, const std::string& s, D3DCOLOR c) { GameText(px, x, cy - GameH(px) * 0.5f, s, c); };
    const auto middle = [&](float px, float cx, float cy, const std::string& s, D3DCOLOR c) { left(px, cx - GameMeasure(px, s) * 0.5f, cy, s, c); };
    const auto place = [&](const menu::UnitBox& b) { return menu::UnitBox{ std::round(ox + b.x * W), std::round(oy + b.y * H), std::round(b.w * W), std::round(b.h * H) }; };
    // A card's edge: quiet, or candy red with gold inside it for the one that is chosen now.
    const auto edge = [&](const menu::UnitBox& b, bool on, float r) {
        if (on) {
            Shadow(b.x, b.y + 4.f * u, b.w, b.h, r, 14.f * u, 110);
            RoundRect(b.x - 5.f * u, b.y - 5.f * u, b.w + 10.f * u, b.h + 10.f * u, r + 5.f * u, 0xffc9303f, 0xff8e1623);
            RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, r + 2.f * u, 0xffffe49a, 0xffe0a53c);
        } else {
            Shadow(b.x, b.y + 3.f * u, b.w, b.h, r, 8.f * u, 60);
            RoundRect(b.x - 2.f * u, b.y - 2.f * u, b.w + 4.f * u, b.h + 4.f * u, r + 2.f * u, kRim);
        }
    };
    const auto bar = [&](float x, float y, float w, float h, int done, int total, D3DCOLOR c) {
        RoundRect(x, y, w, h, h * 0.5f, 0xffd8c7ad);
        if (done > 0 && total > 0) RoundRect(x, y, std::max(h, w * float(std::min(done, total)) / float(total)), h, h * 0.5f, c);
    };

    // A card's painted place: a day in spring (look 2), else a snowy night in the look's colours. floor: where he stands.
    const auto scene = [&](const menu::UnitBox& b, int i, float floor, float r) {
            const PlayLook& look = kPlayLooks[i];
            const float sun = b.w < 200.f * u ? 0.2f : 0.82f;   // a small card has its check mark on the right
            RoundRect(b.x, b.y, b.w, b.h, r, look.top, look.bottom);
            if (i == 2) {   // the sun and two green hills
                Circle(b.x + b.w * sun, b.y + 40.f * u, 24.f * u, 0x55fff6c0);
                Circle(b.x + b.w * sun, b.y + 40.f * u, 16.f * u, 0xfffff0a8);
                RoundRect(b.x + 8.f * u, floor - 46.f * u, b.w * 0.62f, 70.f * u, 34.f * u, 0xff86c04a, 0xff5d9a2f);
                RoundRect(b.x + b.w * 0.36f, floor - 32.f * u, b.w * 0.62f, 60.f * u, 28.f * u, 0xff74b23c, 0xff4f8a28);
            } else {        // snow in the air, and on the ground
                for (int n = 0; n < 26; ++n) {
                    const float fx = float((n * 73 + i * 31) % 97) / 97.f, fy = float((n * 41 + i * 17) % 89) / 89.f;
                    Circle(b.x + 12.f * u + fx * (b.w - 24.f * u), b.y + 10.f * u + fy * (floor - b.y - 30.f * u), (1.2f + float(n % 3) * 0.7f) * u, i ? 0x99ffe9dd : 0xaae6f2ff);
                }
                RoundRect(b.x + 6.f * u, floor - 30.f * u, b.w - 12.f * u, 60.f * u, 28.f * u, i ? 0xfffff1ea : 0xfff2f8ff, i ? 0xffe3bfb2 : 0xffb9cfe8);
            }
    };
    // The hero on it, `side` units large; what is wider than the card is cut off (there is nothing of him there).
    const auto hero = [&](const menu::UnitBox& b, int who, float floor, float side, bool runs, bool here) {
        RoundRect(b.x + b.w * 0.5f - side * 0.22f, floor - 21.f * u, side * 0.44f, 14.f * u, 7.f * u, 0x44202028);   // his shadow
        IDirect3DTexture9* t = rendering::portraits::Get(device, who, runs, cfg);
        if (!t) return;
        const float w = std::min(side, b.w), cut = (1.f - w / side) * 0.5f, px = b.x + (b.w - w) * 0.5f, py = floor - side + 14.f * u;
        const D3DCOLOR c = here ? 0xffffffff : 0x66ffffff;
        UseTex(t);
        QuadRaw(px, py, px + w, py + side, cut, 0, 1.f - cut, 1, c, c);
        UseTex(atlas_);
    };

    if (d.screen == 3) {   // Characters: the one looked at runs, the others stand
        for (int i = 0; i < menu::kCast; ++i) {
            const auto& k = d.cast[i];
            const auto b = place(menu::CastBox(i));
            const int look = i == 0 ? 1 : i < 3 ? 0 : 2;
            const float foot = 50.f * u, r = 12.f * u, floor = b.y + b.h - foot;
            edge(b, k.focused, r);
            scene(b, look, floor, r);
            hero(b, i, floor, 170.f * u, k.focused && k.here, k.here);
            RoundRect(b.x, floor, b.w, foot, r, k.chosen ? kOlive : 0xfffffaec, k.chosen ? kOliveDeep : 0xffeddcc2);
            Rect(b.x, floor, b.w, r, k.chosen ? kOlive : 0xfffffaec);
            Rect(b.x, floor, b.w, 3.f * u, k.focused ? kRed : k.chosen ? kOliveDeep : kPlayLooks[look].bar);
            const float mid = b.x + b.w * 0.5f, room = b.w - 14.f * u;
            middle(fit(21.f * u, room, k.name), mid, k.line.empty() ? floor + foot * 0.53f : floor + 19.f * u, k.name, k.chosen ? kCream : k.focused ? 0xff8e2a20 : kInk);
            if (!k.line.empty()) middle(fit(14.f * u, room, k.line), mid, floor + 37.f * u, k.line, k.chosen ? 0xffe9efb4 : kSoft);
            if (k.chosen) {
                Circle(b.x + b.w - 20.f * u, b.y + 20.f * u, 14.f * u, 0xfffffaec);
                SkinSpriteH(skin::kCheck, b.x + b.w - 31.f * u, b.y + 9.f * u, 22.f * u);
            }
            UseTex(atlas_);
        }
        return;
    }
    if (d.screen == 1) {
        for (int i = 0; i < menu::kCards; ++i) {
            const auto& k = d.card[i];
            const auto b = place(menu::CardBox(i));
            const PlayLook& look = kPlayLooks[i];
            const float foot = 66.f * u, r = 12.f * u, floor = b.y + b.h - foot;
            edge(b, k.focused, r);
            // A picture of one of its levels; until there is one, its hero standing on a painted card.
            IDirect3DTexture9* t = k.picture.empty() ? nullptr : rendering::level_pictures::Get(device, k.picture);
            if (t) {
                const float cut = (1.f - (b.w / (floor - b.y)) * (9.f / 16.f)) * 0.5f;
                const D3DCOLOR c = k.focused ? 0xffffffff : 0xffe4e4e4;
                UseTex(t);
                const float high = floor + r - b.y, wide = 1.f - 2.f * cut;
                const int round = int(r);
                for (int y = 0; y < round; ++y) {   // the card's round corners, a line at a time
                    const float up = r - float(y) - 0.5f, in = r - std::sqrt(std::max(0.f, r * r - up * up)), v = float(y) / high;
                    QuadRaw(b.x + in, b.y + float(y), b.x + b.w - in, b.y + float(y + 1), cut + wide * in / b.w, v, 1.f - cut - wide * in / b.w, v + 1.f / high, c, c);
                }
                QuadRaw(b.x, b.y + float(round), b.x + b.w, floor + r, cut, float(round) / high, 1.f - cut, 1, c, c);
                UseTex(atlas_);
            } else {
                scene(b, i, floor, r);
                if (k.picture.empty()) hero(b, i == 1 ? rendering::portraits::kSanta2002 : i == 2 ? rendering::portraits::kRosso + std::clamp(cfg.rosso_look, 0, 1) : cfg.santa_look == 2 ? rendering::portraits::kSantaPlus : rendering::portraits::kSantaHD,
                                            floor, 208.f * u, false, k.here);
            }
            RoundRect(b.x, floor, b.w, foot, r, 0xfffffaec, 0xffeddcc2);
            Rect(b.x, floor, b.w, r, 0xfffffaec);
            Rect(b.x, floor, b.w, 3.f * u, k.focused ? kRed : look.bar);
            const float mid = b.x + b.w * 0.5f, room = b.w - 24.f * u;
            middle(fit(26.f * u, room, k.name), mid, floor + 20.f * u, k.name, k.focused ? 0xff8e2a20 : kInk);
            middle(fit(16.f * u, room, k.line), mid, floor + 41.f * u, k.line, kSoft);
            if (k.here) bar(b.x + 24.f * u, b.y + b.h - 13.f * u, b.w - 48.f * u, 6.f * u, k.done, k.total, look.bar);
        }
        return;
    }

    for (int i = 0; i < d.chapters; ++i) {
        const auto& k = d.chapter[i];
        const auto b = place(menu::ChapterBox(i));
        const float r = 14.f * u, cy = b.y + b.h * 0.5f;
        if (k.chosen) Tri(b.x + b.w - 1.f, cy - 11.f * u, b.x + b.w + 11.f * u, cy, b.x + b.w - 1.f, cy + 11.f * u, k.focused ? 0xffb02533 : kOliveDeep);
        edge(b, k.focused, r);
        if (k.chosen) RoundRect(b.x, b.y, b.w, b.h, r, kOlive, kOliveDeep);
        else RoundRect(b.x, b.y, b.w, b.h, r, 0xfffffaec, 0xffeddcc2);
        const bool all = k.done >= k.total && k.total > 0;
        const std::string count = std::to_string(k.done) + "/" + std::to_string(k.total);
        const float right = b.x + b.w - 14.f * u, px = 17.f * u, cw = all ? 22.f * u : GameMeasure(px, count);
        if (all && k.chosen) Circle(right - 11.f * u, cy, 14.f * u, 0xfffffaec);   // green on green would not show
        if (all) SkinSpriteH(skin::kCheck, right - 22.f * u, cy - 11.f * u, 22.f * u);
        else left(px, right - cw, cy, count, k.chosen ? 0xffe9efb4 : kSoft);
        UseTex(atlas_);
        const float x = b.x + 16.f * u, room = right - cw - 10.f * u - x;
        left(fit(23.f * u, room, k.name), x, cy, k.name, k.chosen ? kCream : k.focused ? 0xff8e2a20 : kInk);
        UseTex(atlas_);
    }
    const PlayLook& look = kPlayLooks[std::clamp(d.game, 0, 2)];
    for (int i = 0; i < d.levels; ++i) {
        const auto& k = d.level[i];
        const auto b = place(menu::LevelBox(i));
        const float strip = 34.f * u, cy = b.y + b.h - strip * 0.5f;
        edge(b, k.focused, 5.f * u);
        if (IDirect3DTexture9* t = rendering::level_pictures::Get(device, k.picture)) {
            const float cut = (1.f - (b.w / b.h) * (9.f / 16.f)) * 0.5f;   // the picture is a little wider than the card
            UseTex(t);
            const D3DCOLOR c = k.focused ? 0xffffffff : 0xffe4e4e4;
            QuadRaw(b.x, b.y, b.x + b.w, b.y + b.h, cut, 0, 1.f - cut, 1, c, c);
            UseTex(atlas_);
        } else {   // not played yet: the game's colours and the level's number
            RectV(b.x, b.y, b.w, b.h, look.top, look.bottom);
            middle(84.f * u, b.x + b.w * 0.5f, b.y + (b.h - strip) * 0.5f, std::to_string(k.number), 0x55ffffff);
        }
        RectV(b.x, b.y + b.h - strip - 22.f * u, b.w, 22.f * u, 0x00140c08, 0xb0140c08);
        Rect(b.x, b.y + b.h - strip, b.w, strip, 0xb0140c08);
        float right = b.x + b.w - 10.f * u;
        if (k.done) {
            SkinSpriteH(skin::kCheck, right - 20.f * u, cy - 10.f * u, 20.f * u);
            right -= 26.f * u;
            const float px = 17.f * u, w = GameMeasure(px, k.line);
            left(px, right - w, cy, k.line, kGold);
            right -= w + 8.f * u;
        }
        const float x = b.x + 12.f * u;
        left(fit(22.f * u, right - x, k.name), x, cy, k.name, k.focused ? 0xffffe9a6 : kCream);
        UseTex(atlas_);
    }
}
