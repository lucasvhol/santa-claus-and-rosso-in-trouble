// See menu_tour.hpp.
#include "menu/menu_tour.hpp"
#include "core/plugin_main.hpp"
#include "diagnostics/logger.hpp"

#include <wincodec.h>
#include <windows.h>

#include <vector>

namespace scit::menu::tour {
namespace {

std::wstring g_want;

void Log(const char* fmt, const wchar_t* a) {
    char b[300];
    WideCharToMultiByte(CP_UTF8, 0, a, -1, b, sizeof b, nullptr, nullptr);
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "tour", fmt, b);
}

bool SavePng(const std::wstring& path, const uint8_t* bgrx, UINT w, UINT h, UINT pitch) {
    const HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IWICImagingFactory* f = nullptr;
    IWICStream* s = nullptr;
    IWICBitmapEncoder* enc = nullptr;
    IWICBitmapFrameEncode* fr = nullptr;
    bool ok = SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))) &&
              SUCCEEDED(f->CreateStream(&s)) && SUCCEEDED(s->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) &&
              SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatPng, nullptr, &enc)) && SUCCEEDED(enc->Initialize(s, WICBitmapEncoderNoCache)) &&
              SUCCEEDED(enc->CreateNewFrame(&fr, nullptr)) && SUCCEEDED(fr->Initialize(nullptr)) && SUCCEEDED(fr->SetSize(w, h));
    if (ok) {
        WICPixelFormatGUID fmt = GUID_WICPixelFormat32bppBGR;
        ok = SUCCEEDED(fr->SetPixelFormat(&fmt));
        if (ok && fmt != GUID_WICPixelFormat32bppBGR) {   // the encoder wants 24-bit: repack
            std::vector<uint8_t> rgb(size_t(w) * 3 * h);
            for (UINT y = 0; y < h; ++y)
                for (UINT x = 0; x < w; ++x)
                    for (int k = 0; k < 3; ++k) rgb[(size_t(y) * w + x) * 3 + k] = bgrx[size_t(y) * pitch + x * 4 + k];
            ok = SUCCEEDED(fr->WritePixels(h, w * 3, UINT(rgb.size()), rgb.data()));
        } else if (ok) {
            ok = SUCCEEDED(fr->WritePixels(h, pitch, pitch * h, const_cast<BYTE*>(bgrx)));
        }
        ok = ok && SUCCEEDED(fr->Commit()) && SUCCEEDED(enc->Commit());
    }
    if (fr) fr->Release();
    if (enc) enc->Release();
    if (s) s->Release();
    if (f) f->Release();
    if (SUCCEEDED(co)) CoUninitialize();
    return ok;
}

} // namespace

void Request(const std::wstring& name) { g_want = name; }
bool Pending() { return !g_want.empty(); }

void Capture(IDirect3DDevice9* dev) {
    if (g_want.empty() || !dev) return;
    const std::wstring name = g_want;
    g_want.clear();
    IDirect3DSurface9 *bb = nullptr, *plain = nullptr, *sys = nullptr;
    D3DSURFACE_DESC d{};
    bool ok = SUCCEEDED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) && SUCCEEDED(bb->GetDesc(&d)) &&
              (d.Format == D3DFMT_X8R8G8B8 || d.Format == D3DFMT_A8R8G8B8);
    // A multisampled back buffer can't be read directly: resolve it into a plain render target first.
    if (ok) ok = SUCCEEDED(dev->CreateRenderTarget(d.Width, d.Height, d.Format, D3DMULTISAMPLE_NONE, 0, FALSE, &plain, nullptr)) &&
                 SUCCEEDED(dev->StretchRect(bb, nullptr, plain, nullptr, D3DTEXF_NONE)) &&
                 SUCCEEDED(dev->CreateOffscreenPlainSurface(d.Width, d.Height, d.Format, D3DPOOL_SYSTEMMEM, &sys, nullptr)) &&
                 SUCCEEDED(dev->GetRenderTargetData(plain, sys));
    if (ok) {
        const std::wstring dir = core::PluginMain::Instance().GetBaseDirectory() + L"\\scit-shots";
        CreateDirectoryW(dir.c_str(), nullptr);
        const std::wstring path = dir + L"\\" + name + L".png";
        D3DLOCKED_RECT lr{};
        ok = SUCCEEDED(sys->LockRect(&lr, nullptr, D3DLOCK_READONLY));
        if (ok) {
            ok = SavePng(path, static_cast<const uint8_t*>(lr.pBits), d.Width, d.Height, UINT(lr.Pitch));
            sys->UnlockRect();
        }
        Log(ok ? "saved %s" : "couldn't write %s", path.c_str());
    } else {
        Log("couldn't read the back buffer for %s", name.c_str());
    }
    if (sys) sys->Release();
    if (plain) plain->Release();
    if (bb) bb->Release();
}

} // namespace scit::menu::tour
