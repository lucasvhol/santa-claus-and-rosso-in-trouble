// See viewmodel.hpp.
#include "menu/native_menu.hpp"
#include "shooter/sfx.hpp"
#include "shooter/viewmodel.hpp"

#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "rendering/partner_santa.hpp"
#include "menu/menu_files.hpp"
#include "overlay/game_skin.hpp"
#include "shooter/paint.hpp"
#include "shooter/santa_arms.hpp"
#include "rendering/world_camera.hpp"
#include "shooter/shooter.hpp"

#include <cmath>
#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace scit::shooter::view {
namespace {

constexpr DWORD kFvf = D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_TEX1;
static_assert(sizeof(vm::Vtx) == 36, "the weapon's corners are handed to the device as they are");

IDirect3DStateBlock9* g_state = nullptr;
IDirect3DSurface9* g_depth = nullptr;
UINT g_depthW = 0, g_depthH = 0;
bool g_failed = false, g_logged = false;
vm::Drawn g_drawn;
int g_hidden = 0, g_kept = 0;
bool g_loggedHide = false;

IDirect3DTexture9* g_tex[paint::kMats] = {};
bool g_texTried[paint::kMats] = {};
bool g_prepared = false;
// Santa's model and picture, read once from the game's own files.
arms::Arm g_right, g_left, g_under;
std::vector<uint8_t> g_santa;      // RGBA
uint32_t g_santaW = 0, g_santaH = 0;
int g_armsState = 0;               // 0 not tried, 1 there, -1 not to be had

void Log(const char* text);
std::wstring GameDir() {
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring p(exe);
    for (int up = 0; up < 4; ++up) {   // beside the game, or a tool in the mod's build folder
        const size_t cut = p.find_last_of(L"\\/");
        if (cut == std::wstring::npos) break;
        p = p.substr(0, cut);
        if (GetFileAttributesW((p + L"\\data_assets_win32.pak").c_str()) != INVALID_FILE_ATTRIBUTES) return p;
    }
    return {};
}
void LoadArmsOnce() {
    if (g_armsState) return;
    g_armsState = -1;
    const std::wstring dir = GameDir();
    std::string crf, dds, err, noteR, noteL;
    arms::Model model;
    if (dir.empty() || !menu::PakReadFile(dir + L"\\data_assets_win32.pak", "assets/santa_claus_01.crf", crf) || !arms::Read(crf, model, err)) {
        Log(("Santa's model can't be read: the plain arms stay. " + err).c_str());
        return;
    }
    if (!menu::PakReadFile(dir + L"\\data_textures_win32.pak", "textures/santa_claus_01_c.dds", dds) || !overlay::skin::DecodeDds(dds, g_santa, g_santaW, g_santaH) || !g_santaW) {
        Log("Santa's picture can't be read: the plain arms stay");
        return;
    }
    if (!arms::Cut(model, 0, vm::RightPose(), g_santa, g_santaW, g_santaH, g_right, noteR) || !arms::Cut(model, 1, vm::LeftPose(), g_santa, g_santaW, g_santaH, g_left, noteL)) {
        Log(("Santa's arms can't be cut from his model: " + noteR + " " + noteL).c_str());
        return;
    }
    std::string noteU;
    const bool under = arms::Cut(model, 1, vm::UnderPose(), g_santa, g_santaW, g_santaH, g_under, noteU);
    vm::UseArms(&g_right, &g_left, under ? &g_under : nullptr);
    g_armsState = 1;
    Log(noteR.c_str());
    Log(noteL.c_str());
}

// A picture for a surface, with its smaller copies made here (a plain box filter).
IDirect3DTexture9* Texture(IDirect3DDevice9* dev, int mat) {
    if (g_tex[mat] || g_texTried[mat]) return g_tex[mat];
    g_texTried[mat] = true;
    std::vector<uint32_t> px;
    UINT w = paint::kSize, h = paint::kSize;
    if (mat == paint::kSanta) {
        if (g_santa.empty()) return nullptr;
        w = g_santaW; h = g_santaH;
        px.resize(size_t(w) * h);
        for (size_t i = 0; i < px.size(); ++i) px[i] = 0xFF000000u | uint32_t(g_santa[i * 4]) << 16 | uint32_t(g_santa[i * 4 + 1]) << 8 | g_santa[i * 4 + 2];
        std::vector<uint8_t>().swap(g_santa);
    } else paint::Make(paint::Mat(mat), px);
    IDirect3DTexture9* t = nullptr;
    if (FAILED(dev->CreateTexture(w, h, 0, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &t, nullptr)) || !t) return nullptr;
    const DWORD levels = t->GetLevelCount();
    for (DWORD l = 0; l < levels; ++l) {
        D3DLOCKED_RECT r{};
        if (SUCCEEDED(t->LockRect(l, &r, nullptr, 0))) {
            for (UINT y = 0; y < h; ++y) std::memcpy(static_cast<uint8_t*>(r.pBits) + size_t(y) * r.Pitch, px.data() + size_t(y) * w, size_t(w) * 4);
            t->UnlockRect(l);
        }
        if (w == 1 && h == 1) break;
        const UINT nw = std::max(1u, w / 2), nh = std::max(1u, h / 2);
        std::vector<uint32_t> half(size_t(nw) * nh);
        for (UINT y = 0; y < nh; ++y)
            for (UINT x = 0; x < nw; ++x) {
                uint32_t sum[4] = {};
                for (int k = 0; k < 4; ++k) {
                    const uint32_t c = px[size_t(std::min(h - 1, y * 2 + (k >> 1))) * w + std::min(w - 1, x * 2 + (k & 1))];
                    sum[0] += c >> 24; sum[1] += (c >> 16) & 255; sum[2] += (c >> 8) & 255; sum[3] += c & 255;
                }
                half[size_t(y) * nw + x] = (sum[0] / 4) << 24 | (sum[1] / 4) << 16 | (sum[2] / 4) << 8 | (sum[3] / 4);
            }
        px.swap(half);
        w = nw; h = nh;
    }
    return g_tex[mat] = t;
}

void Log(const char* text) { diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "blizzard", "%s", text); }

D3DMATRIX Projection(float aspect, float fovY = vm::kFovY, float zn = vm::kNear, float zf = vm::kFar) {
    D3DMATRIX m{};
    const float f = 1.f / std::tan(fovY * 0.5f * math::kDeg);
    m._11 = f / aspect;
    m._22 = f;
    m._33 = zf / (zf - zn);
    m._34 = 1.f;
    m._43 = -zn * zf / (zf - zn);
    return m;
}
vm::Drawn g_world;   // v62: what lies in the world
vm::Drawn g_world2;  // v79: and a second lot when the first is full (a lot holds 60000 corners: a big fight needed more)
D3DMATRIX Identity() {
    D3DMATRIX m{};
    m._11 = m._22 = m._33 = m._44 = 1.f;
    return m;
}

// A depth buffer of our own, as large as the picture: the game's may be gone, smaller, or in use for something else.
bool Depth(IDirect3DDevice9* dev, const D3DSURFACE_DESC& back) {
    if (g_depth && (g_depthW != back.Width || g_depthH != back.Height)) { g_depth->Release(); g_depth = nullptr; }
    if (g_depth) return true;
    for (D3DFORMAT f : { D3DFMT_D24S8, D3DFMT_D24X8, D3DFMT_D16 })
        if (SUCCEEDED(dev->CreateDepthStencilSurface(back.Width, back.Height, f, back.MultiSampleType, back.MultiSampleQuality, TRUE, &g_depth, nullptr)) && g_depth) {
            g_depthW = back.Width;
            g_depthH = back.Height;
            return true;
        }
    g_depth = nullptr;
    return false;
}

} // namespace

bool LoadArms() { LoadArmsOnce(); return g_armsState == 1; }
const std::vector<uint8_t>& SantaPicture(uint32_t& w, uint32_t& h) { w = g_santaW; h = g_santaH; return g_santa; }

void OnDeviceLost() {
    if (g_state) { g_state->Release(); g_state = nullptr; }
    if (g_depth) { g_depth->Release(); g_depth = nullptr; }
    // The pictures are managed ones: they come through a reset by themselves.
}

bool HideDraw(IDirect3DDevice9* dev, UINT numVertices, UINT primCount) {
    if (!shooter::Active() || !rendering::partner_santa::IsSantaDraw(numVertices, primCount)) return false;
    // The main pass has his colour texture (2048 x 2048) at one of the stages; the shadow pass draws him without it.
    bool colour = false;
    for (DWORD s = 0; s < 4 && !colour; ++s) {
        IDirect3DBaseTexture9* t = nullptr;
        if (FAILED(dev->GetTexture(s, &t)) || !t) continue;
        IDirect3DTexture9* t2 = nullptr;
        if (SUCCEEDED(t->QueryInterface(__uuidof(IDirect3DTexture9), reinterpret_cast<void**>(&t2))) && t2) {
            D3DSURFACE_DESC d{};
            t2->GetLevelDesc(0, &d);
            t2->Release();
            colour = d.Width == 2048 && d.Height == 2048;
        }
        t->Release();
    }
    ++(colour ? g_hidden : g_kept);
    if (!g_loggedHide && g_hidden + g_kept >= 600) {
        g_loggedHide = true;
        char b[160];
        std::snprintf(b, sizeof b, "Santa's own model: %d draws left out, %d kept (his shadow) in the first pictures", g_hidden, g_kept);
        Log(b);
    }
    return colour;
}

// The part of the picture the panel shows, in the picture's own measure (-1 .. 1): the lower right, where the weapon
// is held; the lower left for the left hand; the lower middle for a weapon held in the middle.
struct Crop { float x0, x1, y0, y1; };
Crop PanelCrop() {
    const vm::Look l = shooter::WeaponLook();
    if (l.centre) return { -0.46f, 0.46f, -1.f, -0.04f };
    return l.left ? Crop{ -1.f, -0.08f, -1.f, -0.04f } : Crop{ 0.08f, 1.f, -1.f, -0.04f };
}
bool PanelRect(float W, float H, Panel& p) {
    if (menu::BlizzardPage() <= 0 || !shooter::Active() || H < 1.f) return false;
    const Crop c = PanelCrop();
    const float edge = W * 0.5f + 0.472f * H, margin = 0.022f * H;
    p.w = std::floor(std::clamp(W - edge - 2.f * margin, 0.30f * H, 0.52f * H));   // a narrow screen: it reaches over the window's edge
    p.h = std::floor(p.w * ((c.y1 - c.y0) * H) / ((c.x1 - c.x0) * W));
    p.x = std::floor(W - margin - p.w);
    p.y = std::floor(H * 0.60f - p.h * 0.5f);
    return true;
}

void Draw(IDirect3DDevice9* dev) {
    if (!dev || g_failed || !(shooter::Active() || shooter::Preview())) return;
    const Hud hud = shooter::GetHud();
    if (!hud.show) return;
    const vm::Anim anim = shooter::WeaponAnim();
    // v61: everything is made in the level's first picture, while the weapon is still down. Each model and each surface
    // used to be made when it was first shown, and every new weapon stopped the picture for 40 to 70 ms.
    LoadArmsOnce();
    (void)shooter::WeaponLook();   // v82: sets the weapon style first, so the right set is made ahead (v81 made the other one,
                                   // and each Festive weapon then stopped the picture when it was first seen in a level)
    vm::Prepare();                 // ... and a style chosen later in the menu is made on a second thread
    if (!g_prepared) {
        g_prepared = true;
        const ULONGLONG t0 = GetTickCount64();
        for (int g = 0; g < int(math::Gun::Count); ++g) vm::Weapon(math::Gun(g));
        for (int m = 0; m < paint::kMats; ++m) Texture(dev, m);
        char b[120];
        std::snprintf(b, sizeof b, "all weapons and surfaces made ahead in %llu ms", GetTickCount64() - t0);
        Log(b);
        sfx::Prepare();   // v67: and its sounds
    }
    // v62: first what lies in the world (the level's weapon, boxes of ammo), through the world's own lens; then the
    // weapon in his hand over it, through its own.
    static shooter::Item items[160];   // v72: with what flies and lies in a fight
    const int count = hud.menu ? 0 : shooter::Items(items, 160);   // v66: nothing of the world over a menu
    g_world.v.clear();
    g_world2.v.clear(); g_world2.ix.clear(); g_world2.batches.clear();
    bool second = false;
    const float worldFov = std::clamp(hud.fov, 5.f, 120.f), tanHalf = std::tan(worldFov * 0.5f * math::kDeg);
    D3DVIEWPORT9 seenVp{};
    dev->GetViewport(&seenVp);
    const float pw = float(seenVp.Width ? seenVp.Width : 1), ph = float(seenVp.Height ? seenVp.Height : 1);
    for (int i = 0; i < count; ++i) {
        shooter::Item it = items[i];
        if (!second && g_world.v.size() > 40000) { vm::Finish(g_world); second = true; }   // v79: the rest goes into the second lot
        vm::Drawn& world = second ? g_world2 : g_world;
        const bool gun = it.gun != math::Gun::Count;
        const float bob = 0.10f * std::sin(it.age * 2.2f);
        float size = it.fx ? it.size : gun ? 2.4f : 3.0f;
        // v63: where the game's own camera puts this place on the picture, and how large a metre is there: the item is
        // drawn exactly there, whatever the game's lens is. (Without the camera: by the mode's own count of the view.)
        float sx = 0.f, sy = 0.f, tx = 0.f, ty = 0.f;
        if (rendering::world_camera::Project({ it.world.x, it.world.y, it.world.z }, pw, ph, sx, sy) &&
            rendering::world_camera::Project({ it.world.x, it.world.y + 1.f, it.world.z }, pw, ph, tx, ty)) {
            it.at.x = (sx - pw * 0.5f) / (ph * 0.5f) * it.at.z * tanHalf;
            it.at.y = -(sy - ph * 0.5f) / (ph * 0.5f) * it.at.z * tanHalf;
            const float mine = ph * 0.5f / (it.at.z * tanHalf), theirs = std::hypot(tx - sx, ty - sy);
            if (theirs > 0.5f) size *= std::clamp(theirs / mine, 0.3f, 3.f);
        }
        const vm::M34 upright = vm::Mul(vm::RotX(-it.pitch), vm::RotY(-it.yaw));          // the world's "up" in the picture
        const vm::M34 at = vm::Mul(vm::Move(it.at.x, it.at.y, it.at.z), vm::Mul(upright, vm::Mul(vm::Move(0.f, bob, 0.f), vm::Mul(vm::RotY(it.age * 70.f), vm::Scale(size, size, size)))));
        if (it.fx) {   // v72: a thing of a fight: where it is, as large as it is, no bobbing and no light of its own
            vm::BuildFx(it.fx, vm::Mul(vm::Move(it.at.x, it.at.y, it.at.z), vm::Mul(upright, vm::Scale(size, size, size))), it.age, world, it.turn);
            continue;
        }
        const float pulse = 0.75f + 0.25f * std::sin(it.age * 3.f);
        const int g8 = int((gun ? 110.f : 70.f) * pulse);
        const float centre[3] = { it.at.x, it.at.y + bob * 0.5f, it.at.z + 0.3f };
        const uint32_t warm = 0xFF000000u | uint32_t(g8) << 16 | uint32_t(g8 * 4 / 5) << 8 | uint32_t(g8 / 3);
        vm::BuildGlow(centre, gun ? 1.3f : 0.45f, warm, world);
        if (gun) {   // a beam of light over it, seen from far
            const float up[3] = { upright.r[0][1], upright.r[1][1], upright.r[2][1] };
            const float foot[3] = { it.at.x - up[0] * 0.6f, it.at.y - up[1] * 0.6f, it.at.z - up[2] * 0.6f };
            vm::BuildBeam(foot, up, 16.f, 0.9f + 0.012f * it.at.z, warm, world);
            vm::BuildLoose(it.gun, at, world);
        } else vm::BuildBox(it.kind, at, world);
    }
    vm::Finish(second ? g_world2 : g_world);
    const bool weapon = shooter::WeaponShown() && anim.raise > 0.001f;
    if (weapon) vm::Build(shooter::CurrentGun(), anim, shooter::WeaponLook(), g_drawn);
    else { g_drawn.v.clear(); g_drawn.ix.clear(); g_drawn.batches.clear(); }
    if (g_drawn.ix.empty() && g_world.ix.empty()) return;

    IDirect3DSurface9* back = nullptr;
    if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back)) || !back) return;
    D3DSURFACE_DESC desc{};
    back->GetDesc(&desc);
    if (!g_state && FAILED(dev->CreateStateBlock(D3DSBT_ALL, &g_state))) g_state = nullptr;
    if (!g_state || !Depth(dev, desc)) {
        g_failed = true;
        shooter::WorldFailed();
        Log("the weapon can't be drawn on this device (no state block or depth buffer)");
        back->Release();
        return;
    }
    g_state->Capture();
    IDirect3DSurface9 *prevRt = nullptr, *prevDs = nullptr;
    dev->GetRenderTarget(0, &prevRt);
    dev->GetDepthStencilSurface(&prevDs);
    dev->SetRenderTarget(0, back);
    dev->SetDepthStencilSurface(g_depth);
    D3DVIEWPORT9 vp{ 0, 0, desc.Width, desc.Height, 0.f, 1.f };
    Panel panel{};
    const bool inPanel = PanelRect(float(desc.Width), float(desc.Height), panel);   // v67: beside the settings window, not over it
    dev->SetViewport(&vp);
    dev->Clear(0, nullptr, D3DCLEAR_ZBUFFER, 0, 1.f, 0);
    if (inPanel) {
        // A night sky over snow behind it, as in a level.
        const LONG px = LONG(panel.x), py = LONG(panel.y), pw = LONG(panel.w), ph = LONG(panel.h), sky = ph * 46 / 100;
        const D3DRECT top{ px, py, px + pw, py + sky }, low{ px, py + sky, px + pw, py + ph };
        dev->Clear(1, &top, D3DCLEAR_TARGET, D3DCOLOR_XRGB(30, 48, 96), 1.f, 0);
        dev->Clear(1, &low, D3DCLEAR_TARGET, D3DCOLOR_XRGB(206, 216, 234), 1.f, 0);
        vp = D3DVIEWPORT9{ DWORD(px), DWORD(py), DWORD(pw), DWORD(ph), 0.f, 1.f };
        dev->SetViewport(&vp);
    }

    dev->SetVertexShader(nullptr);
    dev->SetPixelShader(nullptr);
    dev->SetFVF(kFvf);
    const D3DMATRIX id = Identity();
    D3DMATRIX proj = Projection(float(desc.Width) / float(desc.Height ? desc.Height : 1), shooter::WeaponLook().fovY);   // the weapon's own lens (v65: the player's)
    if (inPanel) {   // the same picture, of which the panel shows one part
        const Crop c = PanelCrop();
        proj._11 *= 2.f / (c.x1 - c.x0); proj._31 = -(c.x0 + c.x1) / (c.x1 - c.x0);
        proj._22 *= 2.f / (c.y1 - c.y0); proj._32 = -(c.y0 + c.y1) / (c.y1 - c.y0);
    }
    dev->SetTransform(D3DTS_WORLD, &id);
    dev->SetTransform(D3DTS_VIEW, &id);
    dev->SetTransform(D3DTS_PROJECTION, &proj);
    dev->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
    dev->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
    dev->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
    dev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    dev->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
    dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
    dev->SetRenderState(D3DRS_CLIPPING, TRUE);
    dev->SetRenderState(D3DRS_CLIPPLANEENABLE, 0);
    dev->SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
    dev->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);
    dev->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
    dev->SetRenderState(D3DRS_STENCILENABLE, FALSE);
    dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    dev->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);
    dev->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
    dev->SetRenderState(D3DRS_COLORWRITEENABLE, 0x0F);
    dev->SetRenderState(D3DRS_MULTISAMPLEANTIALIAS, TRUE);
    dev->SetRenderState(D3DRS_DEPTHBIAS, 0);
    dev->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS, 0);
    // One light from above and a little behind the eye, and enough light from everywhere that no side goes black.
    dev->SetRenderState(D3DRS_LIGHTING, TRUE);
    dev->SetRenderState(D3DRS_NORMALIZENORMALS, TRUE);
    dev->SetRenderState(D3DRS_SPECULARENABLE, TRUE);
    dev->SetRenderState(D3DRS_LOCALVIEWER, TRUE);
    dev->SetRenderState(D3DRS_COLORVERTEX, TRUE);
    dev->SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_COLOR1);
    dev->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE, D3DMCS_COLOR1);
    dev->SetRenderState(D3DRS_SPECULARMATERIALSOURCE, D3DMCS_MATERIAL);
    dev->SetRenderState(D3DRS_EMISSIVEMATERIALSOURCE, D3DMCS_MATERIAL);
    dev->SetRenderState(D3DRS_AMBIENT, D3DCOLOR_XRGB(74, 78, 88));    // the snow's light from everywhere, a little cold
    D3DLIGHT9 light{};
    light.Type = D3DLIGHT_DIRECTIONAL;
    light.Diffuse = { 0.82f, 0.78f, 0.70f, 1.f };                         // the sun: warm
    light.Specular = { 1.f, 0.97f, 0.9f, 1.f };
    light.Direction = { 0.33f, -0.72f, 0.61f };                           // the way the light travels
    dev->SetLight(0, &light);
    dev->LightEnable(0, TRUE);
    D3DLIGHT9 rim{};                                                      // a cold edge of light from behind and the left
    rim.Type = D3DLIGHT_DIRECTIONAL;
    rim.Diffuse = { 0.16f, 0.20f, 0.28f, 1.f };
    rim.Specular = { 0.25f, 0.3f, 0.4f, 1.f };
    rim.Direction = { 0.75f, 0.25f, -0.6f };
    dev->SetLight(1, &rim);
    dev->LightEnable(1, TRUE);
    for (DWORD i = 2; i < 8; ++i) dev->LightEnable(i, FALSE);
    for (DWORD st = 1; st < 8; ++st) dev->SetTexture(st, nullptr);
    // The surface's picture times the lit colour, times two (paint.hpp), and the highlight on top.
    dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE2X);
    dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
    dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
    dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
    dev->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
    dev->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
    dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    dev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
    dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_ANISOTROPIC);
    dev->SetSamplerState(0, D3DSAMP_MAXANISOTROPY, 8);
    dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
    dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);
    dev->SetSamplerState(0, D3DSAMP_SRGBTEXTURE, FALSE);
    dev->SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, 0);
    dev->SetSamplerState(0, D3DSAMP_MAXMIPLEVEL, 0);

    const bool scene = SUCCEEDED(dev->BeginScene());
    UINT nv = 0, lit = 0, glow = 0;
    HRESULT hr = D3D_OK;
    const auto pass = [&](const vm::Drawn& drawn) {
        nv = UINT(drawn.v.size());
        for (const vm::Drawn::Batch& b : drawn.batches) {
            if (b.glow) {   // the flash: its own colour, added to the picture
                dev->SetRenderState(D3DRS_LIGHTING, FALSE);
                dev->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
                dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
                dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
                dev->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
                dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ONE);
                dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
                dev->SetTexture(0, nullptr);
                dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
                glow += UINT(b.count / 3);
            } else {
                dev->SetRenderState(D3DRS_LIGHTING, TRUE);
                dev->SetRenderState(D3DRS_SPECULARENABLE, TRUE);
                dev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
                dev->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
                const paint::Gloss g = paint::kGloss[b.mat];
                D3DMATERIAL9 mat{};
                mat.Diffuse = mat.Ambient = { 1.f, 1.f, 1.f, 1.f };
                mat.Specular = { g.strength, g.strength, g.strength, 1.f };
                mat.Power = g.power;
                dev->SetMaterial(&mat);
                IDirect3DTexture9* t = Texture(dev, b.mat);
                dev->SetTexture(0, t);
                dev->SetTextureStageState(0, D3DTSS_COLOROP, t ? D3DTOP_MODULATE2X : D3DTOP_SELECTARG2);
                lit += UINT(b.count / 3);
            }
            const HRESULT r = dev->DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST, 0, nv, UINT(b.count / 3), drawn.ix.data() + b.first, D3DFMT_INDEX16, drawn.v.data(), sizeof(vm::Vtx));
            if (FAILED(r)) hr = r;
        }
    };
    const float aspect = float(desc.Width) / float(desc.Height ? desc.Height : 1);
    if (!g_world.ix.empty()) {
        const D3DMATRIX far_ = Projection(aspect, std::clamp(hud.fov, 5.f, 120.f), 0.2f, 120.f);
        dev->SetTransform(D3DTS_PROJECTION, &far_);
        pass(g_world);
        if (!g_world2.ix.empty()) pass(g_world2);
        dev->Clear(0, nullptr, D3DCLEAR_ZBUFFER, 0, 1.f, 0);
        dev->SetTransform(D3DTS_PROJECTION, &proj);
    }
    if (!g_drawn.ix.empty()) {
        // v62: the flash lights the weapon and his hands for the moment it lasts: warm, or cold for the icicle rifle.
        if (vm::FlashOn(shooter::CurrentGun(), anim))
            dev->SetRenderState(D3DRS_AMBIENT, shooter::CurrentGun() == math::Gun::Icicle ? D3DCOLOR_XRGB(120, 150, 190) : D3DCOLOR_XRGB(190, 150, 96));
        pass(g_drawn);
    }
    if (scene) dev->EndScene();
    if (!g_logged) {
        g_logged = true;
        char b[200];
        std::snprintf(b, sizeof b, "weapon drawn: %u corners, %u triangles, picture %ux%u, result %08lx%s", nv, lit + glow, desc.Width, desc.Height,
                      static_cast<unsigned long>(hr), scene ? "" : " (inside the game's scene)");
        Log(b);
    }

    dev->SetRenderTarget(0, prevRt);
    dev->SetDepthStencilSurface(prevDs);
    g_state->Apply();
    if (prevRt) prevRt->Release();
    if (prevDs) prevDs->Release();
    back->Release();
}

bool MuzzleOnScreen(float W, float H, float& x, float& y) {
    if (!(shooter::Active() || shooter::Preview()) || H <= 0.f) return false;
    float p[3];
    vm::Muzzle(shooter::CurrentGun(), shooter::WeaponAnim(), shooter::WeaponLook(), p);
    if (p[2] < vm::kNear) return false;
    const float f = 1.f / std::tan(shooter::WeaponLook().fovY * 0.5f * math::kDeg);
    x = (0.5f + 0.5f * p[0] * f / p[2] * H / W) * W;
    y = (0.5f - 0.5f * p[1] * f / p[2]) * H;
    return true;
}

} // namespace scit::shooter::view
