// See level_pictures.hpp.
#include "rendering/level_pictures.hpp"
#include "core/config.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"
#include "menu/native_menu.hpp"

#include <wincodec.h>

#include <algorithm>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <thread>
#include <vector>

namespace scit::rendering::level_pictures {
namespace {

constexpr UINT kW = 640, kH = 360;
constexpr float kTakeAt = 2.6f;    // s after he stands in the level: sooner, the far parts are not there yet
struct Entry { IDirect3DTexture9* tex = nullptr; bool looked = false; };
std::map<std::string, Entry> g_have;
IDirect3DSurface9 *g_wide = nullptr, *g_small = nullptr;
std::string g_level;               // the one played now, when it still needs its picture
double g_since = 0, g_lastLoad = 0;

// v98: reading and writing the files is a thread's work. On the game's own it cost 100 ms a picture, and Windows' COM was
// started and ended there each time.
struct Pixels { UINT w = 0, h = 0; std::vector<uint8_t> px; };
struct Job { std::string key; Pixels save; };      // save empty: read it
std::mutex g_lock;
std::condition_variable g_more;
std::deque<Job> g_jobs;
std::map<std::string, Pixels> g_read;              // read, not yet a texture (w 0: there is none)
std::vector<std::string> g_saved;
bool g_take = false, g_taken = false;

double Now() { return double(GetTickCount64()) * .001; }
void Log(const char* f, const char* a) { diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "pictures", f, a); }
std::wstring Dir() { return core::PluginMain::Instance().GetBaseDirectory() + L"\\santa-rosso-pictures"; }
std::wstring File(const std::string& key) { return Dir() + L"\\" + std::wstring(key.begin(), key.end()) + L".jpg"; }

bool WrittenAt(const std::wstring& path, FILETIME& t) {
    WIN32_FILE_ATTRIBUTE_DATA d{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &d)) return false;
    t = d.ftLastWriteTime;
    return true;
}

struct Com { HRESULT r = CoInitializeEx(nullptr, COINIT_MULTITHREADED); ~Com() { if (SUCCEEDED(r)) CoUninitialize(); } };
template <class T> struct Ref { T* p = nullptr; ~Ref() { if (p) p->Release(); } T** operator&() { return &p; } T* operator->() const { return p; } };

bool Save(const std::wstring& path, const uint8_t* bgrx, UINT pitch) {
    Ref<IWICImagingFactory> f; Ref<IWICStream> s; Ref<IWICBitmapEncoder> e; Ref<IWICBitmapFrameEncode> fr; Ref<IPropertyBag2> bag;
    std::vector<uint8_t> rgb(size_t(kW) * kH * 3);
    for (UINT y = 0; y < kH; ++y) for (UINT x = 0; x < kW; ++x) memcpy(&rgb[(size_t(y) * kW + x) * 3], bgrx + size_t(y) * pitch + x * 4, 3);
    // A night level is too dark at the size of a card: up to 1.9 times as bright there.
    uint64_t sum = 0;
    for (uint8_t v : rgb) sum += v;
    const float gain = std::clamp(88.f * float(rgb.size()) / float(std::max<uint64_t>(1, sum)), 1.f, 1.9f);
    if (gain > 1.f) for (uint8_t& v : rgb) v = uint8_t(std::min(255.f, float(v) * gain));
    WICPixelFormatGUID fmt = GUID_WICPixelFormat24bppBGR;
    PROPBAG2 what{}; what.pstrName = const_cast<LPOLESTR>(L"ImageQuality");
    VARIANT q{}; q.vt = VT_R4; q.fltVal = 0.92f;
    return SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) && SUCCEEDED(f->CreateStream(&s)) &&
           SUCCEEDED(s->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) && SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, &e)) &&
           SUCCEEDED(e->Initialize(s.p, WICBitmapEncoderNoCache)) && SUCCEEDED(e->CreateNewFrame(&fr, &bag)) && SUCCEEDED(bag->Write(1, &what, &q)) &&
           SUCCEEDED(fr->Initialize(bag.p)) && SUCCEEDED(fr->SetSize(kW, kH)) && SUCCEEDED(fr->SetPixelFormat(&fmt)) && fmt == GUID_WICPixelFormat24bppBGR &&
           SUCCEEDED(fr->WritePixels(kH, kW * 3, UINT(rgb.size()), rgb.data())) && SUCCEEDED(fr->Commit()) && SUCCEEDED(e->Commit());
}
Pixels Read(const std::wstring& path) {
    Pixels out;
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return out;
    Ref<IWICImagingFactory> f; Ref<IWICBitmapDecoder> d; Ref<IWICBitmapFrameDecode> fr; Ref<IWICFormatConverter> c;
    UINT w = 0, h = 0;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) ||
        FAILED(f->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) || FAILED(d->GetFrame(0, &fr)) ||
        FAILED(fr->GetSize(&w, &h)) || !w || !h || w > 2048 || h > 2048 || FAILED(f->CreateFormatConverter(&c)) ||
        FAILED(c->Initialize(fr.p, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom))) return out;
    out.px.resize(size_t(w) * h * 4);
    if (FAILED(c->CopyPixels(nullptr, w * 4, UINT(out.px.size()), out.px.data()))) return out;
    out.w = w; out.h = h;
    return out;
}
IDirect3DTexture9* Upload(IDirect3DDevice9* dev, const Pixels& p) {
    if (!p.w) return nullptr;
    IDirect3DTexture9* t = nullptr;
    D3DLOCKED_RECT r{};
    if (FAILED(dev->CreateTexture(p.w, p.h, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &t, nullptr))) return nullptr;
    if (FAILED(t->LockRect(0, &r, nullptr, 0))) { t->Release(); return nullptr; }
    for (UINT y = 0; y < p.h; ++y) memcpy(static_cast<BYTE*>(r.pBits) + size_t(y) * UINT(r.Pitch), &p.px[size_t(y) * p.w * 4], size_t(p.w) * 4);
    t->UnlockRect(0);
    return t;
}
void Work() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    Com com;
    for (;;) {
        Job j;
        {
            std::unique_lock<std::mutex> l(g_lock);
            g_more.wait(l, [] { return !g_jobs.empty(); });
            j = std::move(g_jobs.front());
            g_jobs.pop_front();
        }
        const std::wstring path = File(j.key);
        if (j.save.w) {
            CreateDirectoryW(Dir().c_str(), nullptr);
            const std::wstring part = path + L".part";   // a game that ends here leaves no half picture
            const bool ok = Save(part, j.save.px.data(), j.save.w * 4) && MoveFileExW(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
            Log(ok ? "a picture of %s for the Levels screen" : "the picture of %s could not be written", j.key.c_str());
            std::lock_guard<std::mutex> l(g_lock);
            g_saved.push_back(j.key);
        } else {
            Pixels p = Read(path);
            std::lock_guard<std::mutex> l(g_lock);
            g_read[j.key] = std::move(p);
        }
    }
}
void Ask(Job j) {
    static bool s_started = false;
    if (!s_started) { s_started = true; std::thread(Work).detach(); }
    { std::lock_guard<std::mutex> l(g_lock); g_jobs.push_back(std::move(j)); }
    g_more.notify_one();
}
void Drop() {
    if (g_wide) { g_wide->Release(); g_wide = nullptr; }
    if (g_small) { g_small->Release(); g_small = nullptr; }
}

} // namespace

std::string Key(int game, int chapter, int level) {
    if (game == 7) return "santa2002-" + std::to_string((chapter - 1) * 4 + level);
    if (game == 6) return "rosso-" + std::to_string(70 + chapter) + "-" + std::to_string(level);
    return "santa-" + std::to_string(chapter) + "-" + std::to_string(level);
}

bool Have(const std::string& key, bool fresh) {
    FILETIME made{}, mod{};
    if (!WrittenAt(File(key), made)) return false;
    return !fresh || !WrittenAt(core::PluginMain::Instance().GetBaseDirectory() + L"\\d3d9.dll", mod) || CompareFileTime(&made, &mod) >= 0;
}

// The frame's middle, 16:9, first to twice the size and then to the picture's: evenly small also from 4K.
void OnHud(IDirect3DDevice9* dev) {
    if (!g_take) return;
    g_take = false;
    IDirect3DSurface9* rt = nullptr;
    D3DSURFACE_DESC d{};
    if (SUCCEEDED(dev->GetRenderTarget(0, &rt)) && rt && SUCCEEDED(rt->GetDesc(&d)) && d.Width >= kW && d.Height >= kH) {
        const UINT w = std::min(d.Width, d.Height * 16 / 9), h = std::min(d.Height, d.Width * 9 / 16);
        const RECT from{ LONG((d.Width - w) / 2), LONG((d.Height - h) / 2), LONG((d.Width + w) / 2), LONG((d.Height + h) / 2) };
        if (!g_wide) dev->CreateRenderTarget(kW * 2, kH * 2, D3DFMT_X8R8G8B8, D3DMULTISAMPLE_NONE, 0, FALSE, &g_wide, nullptr);
        if (!g_small) dev->CreateRenderTarget(kW, kH, D3DFMT_X8R8G8B8, D3DMULTISAMPLE_NONE, 0, TRUE, &g_small, nullptr);
        g_taken = g_wide && g_small && SUCCEEDED(dev->StretchRect(rt, d.MultiSampleType == D3DMULTISAMPLE_NONE ? &from : nullptr, g_wide, nullptr, D3DTEXF_LINEAR)) &&
                  SUCCEEDED(dev->StretchRect(g_wide, nullptr, g_small, nullptr, D3DTEXF_LINEAR));
    }
    if (rt) rt->Release();
}

void OnFrame(IDirect3DDevice9*) {
    std::vector<std::string> fresh;
    { std::lock_guard<std::mutex> l(g_lock); fresh.swap(g_saved); }
    for (const auto& k : fresh) {
        auto& e = g_have[k];
        if (e.tex) e.tex->Release();
        e = {};
    }
    if (g_taken) {
        g_taken = false;
        menu::HideCaption(false);
        D3DLOCKED_RECT r{};
        if (SUCCEEDED(g_small->LockRect(&r, nullptr, D3DLOCK_READONLY))) {
            Job j{ g_level, { kW, kH, std::vector<uint8_t>(size_t(kW) * kH * 4) } };
            for (UINT y = 0; y < kH; ++y) memcpy(&j.save.px[size_t(y) * kW * 4], static_cast<const uint8_t*>(r.pBits) + size_t(y) * UINT(r.Pitch), size_t(kW) * 4);
            g_small->UnlockRect();
            Ask(std::move(j));
        }
        Drop();
        g_since = 0;
        return;
    }
    static std::string last;
    int game = 0, chapter = 0, level = 0;
    const std::string now = menu::PlayedLevel(game, chapter, level) ? Key(game, chapter, level) : std::string();
    if (now != last) {
        last = now;
        if (g_take) menu::HideCaption(false);
        g_take = false;
        g_since = 0;
        if (!now.empty() && !Have(now, true)) { g_level = now; g_since = Now(); }
    }
    if (!g_since) return;
    if (game::Paused() || menu::IsOpen() || !game::Player()) {
        if (g_take) { g_take = false; menu::HideCaption(false); }
        g_since = std::max(g_since, Now() - kTakeAt + 0.5); return; }
    if (Now() - g_since >= kTakeAt) { g_take = true; menu::HideCaption(true); }
}

IDirect3DTexture9* Get(IDirect3DDevice9* dev, const std::string& key) {
    Entry& e = g_have[key];
    if (!e.looked) {
        e.looked = true;
        Ask({ key, {} });
    }
    if (!e.tex && Now() != g_lastLoad) {   // one a frame
        Pixels p;
        {
            std::lock_guard<std::mutex> l(g_lock);
            if (const auto it = g_read.find(key); it != g_read.end()) { p = std::move(it->second); g_read.erase(it); }
        }
        if (p.w) { g_lastLoad = Now(); e.tex = Upload(dev, p); }
    }
    return e.tex;
}

void Release() {
    for (auto& [k, e] : g_have) if (e.tex) e.tex->Release();
    g_have.clear();
    Drop();
    g_take = g_taken = false;
}

} // namespace scit::rendering::level_pictures
