#include "rendering/shader_ahead.hpp"
#include "diagnostics/logger.hpp"

#include <cstring>
#include <fstream>
#include <map>
#include <mutex>
#include <vector>

namespace scit::rendering::shader_ahead {
namespace {

constexpr uint32_t kMagic = 0x31485353;                 // "SSH1"
constexpr size_t kMostCode = 64 * 1024, kMostShaders = 1024;

using Code = std::vector<DWORD>;
std::recursive_mutex g_lock;                            // the game may load from a second thread
std::map<Code, IUnknown*> g_made;                       // one reference each
std::wstring g_file;
IDirect3DDevice9* g_device = nullptr;
size_t g_used = 0, g_new = 0;

bool IsPixel(DWORD version) { return (version >> 16) == 0xFFFF; }

void Remember(const Code& code) {
    if (g_file.empty() || g_made.size() > kMostShaders) return;
    const bool fresh = GetFileAttributesW(g_file.c_str()) == INVALID_FILE_ATTRIBUTES;
    std::ofstream out(g_file, std::ios::binary | std::ios::app);
    if (fresh) out.write(reinterpret_cast<const char*>(&kMagic), 4);
    const uint32_t n = uint32_t(code.size());
    out.write(reinterpret_cast<const char*>(&n), 4);
    out.write(reinterpret_cast<const char*>(code.data()), std::streamsize(n) * 4);
}

template <class T, class F> HRESULT Make(IDirect3DDevice9* device, const DWORD* code, T** out, F&& make) {
    const std::lock_guard<std::recursive_mutex> hold(g_lock);
    const size_t n = out && device == g_device ? CodeLength(code, kMostCode) : 0;
    if (!n) return make(code, out);
    Code key(code, code + n);
    const auto it = g_made.find(key);
    if (it != g_made.end()) {
        *out = static_cast<T*>(it->second);
        (*out)->AddRef();
        ++g_used;
        return D3D_OK;
    }
    const HRESULT hr = make(code, out);
    if (SUCCEEDED(hr) && *out) {
        (*out)->AddRef();
        Remember(key);
        g_made.emplace(std::move(key), *out);
        ++g_new;
    }
    return hr;
}

} // namespace

size_t CodeLength(const DWORD* code, size_t most) {
    if (!code || most < 2 || ((code[0] >> 16) != 0xFFFF && (code[0] >> 16) != 0xFFFE)) return 0;
    const DWORD major = (code[0] >> 8) & 0xFF;
    if (major < 2 || major > 3) return 0;               // shader model 1 doesn't say how long its instructions are
    for (size_t i = 1; i < most;) {
        const DWORD t = code[i];
        if (t == 0x0000FFFF) return i + 1;
        if ((t & 0xFFFF) == 0xFFFE) i += 1 + ((t >> 16) & 0x7FFF);   // a comment
        else i += 1 + ((t >> 24) & 0x0F);
    }
    return 0;
}

void Load(IDirect3DDevice9* device, const std::wstring& folder) {
    const std::lock_guard<std::recursive_mutex> hold(g_lock);
    Release();
    g_device = device;
    g_file = folder + L"\\scit-shaders.bin";
    std::ifstream in(g_file, std::ios::binary);
    if (!in) return;
    std::vector<char> d((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    uint32_t magic = 0;
    size_t at = 4, bad = 0;
    if (d.size() >= 4) memcpy(&magic, d.data(), 4);
    bool good = magic == kMagic;
    while (good && at < d.size() && g_made.size() < kMostShaders) {
        uint32_t n = 0;
        if (at + 4 > d.size()) { good = false; break; }
        memcpy(&n, d.data() + at, 4);
        at += 4;
        if (n < 2 || n > kMostCode || at + size_t(n) * 4 > d.size()) { good = false; break; }
        Code code(n);
        memcpy(code.data(), d.data() + at, size_t(n) * 4);
        at += size_t(n) * 4;
        if (CodeLength(code.data(), n) != n) { good = false; break; }
        if (g_made.count(code)) continue;
        IUnknown* made = nullptr;
        const HRESULT hr = IsPixel(code[0]) ? device->CreatePixelShader(code.data(), reinterpret_cast<IDirect3DPixelShader9**>(&made))
                                            : device->CreateVertexShader(code.data(), reinterpret_cast<IDirect3DVertexShader9**>(&made));
        if (SUCCEEDED(hr) && made) g_made.emplace(std::move(code), made);
        else ++bad;
    }
    if (!good) DeleteFileW(g_file.c_str());             // damaged: it is written again from what the game makes
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "shaders", "%zu made ahead%s%s", g_made.size(),
                                        bad ? ", some refused" : "", good ? "" : "; the file was damaged and starts over");
}

void Release() {
    const std::lock_guard<std::recursive_mutex> hold(g_lock);
    if (g_device) diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "shaders", "%zu of the game's were ready, %zu were new", g_used, g_new);
    for (auto& m : g_made) m.second->Release();
    g_made.clear();
    g_device = nullptr;
    g_used = g_new = 0;
}

HRESULT Vertex(IDirect3DDevice9* device, const DWORD* code, IDirect3DVertexShader9** out) {
    return Make(device, code, out, [&](const DWORD* c, IDirect3DVertexShader9** o) { return device->CreateVertexShader(c, o); });
}
HRESULT Pixel(IDirect3DDevice9* device, const DWORD* code, IDirect3DPixelShader9** out) {
    return Make(device, code, out, [&](const DWORD* c, IDirect3DPixelShader9** o) { return device->CreatePixelShader(c, o); });
}

} // namespace scit::rendering::shader_ahead
