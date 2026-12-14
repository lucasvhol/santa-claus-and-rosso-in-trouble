#include "game/scene_ray.hpp"

#include "diagnostics/logger.hpp"
#include "game/game_api.hpp"

#include <windows.h>

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace scit::game::ray {
namespace {

struct V3 { float x, y, z; };
// PhysX 4.1 PxRaycastHit (PxLocationHit + u, v), padded to 64 bytes on 32-bit (the game indexes hits with shl 6).
struct RaycastHit {
    void* actor; void* shape; uint32_t faceIndex;
    uint16_t flags; uint16_t pad;
    float position[3]; float normal[3]; float distance; float u, v;
    uint32_t padTo16Bytes[3];
};
static_assert(sizeof(RaycastHit) == 64, "PxRaycastHit is 64 bytes on 32-bit PhysX");
struct HitCallback {
    virtual bool processTouches(const RaycastHit*, uint32_t) { return false; }
    virtual void finalizeQuery() {}
    virtual ~HitCallback() {}
    RaycastHit block{};
    bool hasBlock = false;
    RaycastHit* touches = nullptr;
    uint32_t maxNbTouches = 0, nbTouches = 0;
};
static_assert(offsetof(HitCallback, hasBlock) == 0x44, "hasBlock must follow a 64-byte block");
struct QueryFilterData { uint32_t word[4]; uint16_t flags; uint16_t pad; };
constexpr uint32_t kHitDefault = 0x403;   // ePOSITION | eNORMAL | eFACE_INDEX
constexpr uint16_t kQueryStatic = 1;      // PxQueryFlag::eSTATIC
constexpr uint32_t kRvaRaycastBufferVtbl = 0x24DA38;

using GetSceneFn = void*(__fastcall*)(void* self, void* edx);
using RaycastFn = bool(__fastcall*)(void* scene, void* edx, const V3* origin, const V3* dir, float distance, HitCallback* hit,
                                    uint32_t hitFlags, const QueryFilterData* filter, void* filterCall, void* cache);

HitCallback g_hit;   // global: the SEH-guarded caller holds no objects to unwind
int g_state = 0;     // 0 not confirmed, 1 works, -1 off
int g_tries = 0;

bool InPhysX(const void* p) {
    static uintptr_t base = 0, size = 0;
    if (!base) {
        const HMODULE m = GetModuleHandleW(L"PhysX_32.dll");
        if (!m) return false;
        __try {
            auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(m);
            auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(reinterpret_cast<const uint8_t*>(m) + dos->e_lfanew);
            size = nt->OptionalHeader.SizeOfImage;
            base = reinterpret_cast<uintptr_t>(m);
        } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    }
    const uintptr_t a = reinterpret_cast<uintptr_t>(p);
    return a > base && a - base < size;
}

int CastRaw(void* controller, const V3& origin, const V3& dir, float maxDist, Hit& out) {
    __try {
        void** vt = *reinterpret_cast<void***>(controller);
        void* scene = reinterpret_cast<GetSceneFn>(vt[19])(controller, nullptr);
        if (!scene) return -1;
        void** svt = *reinterpret_cast<void***>(scene);
        if (!InPhysX(svt[86]) || !InPhysX(svt[87]) || svt[86] == svt[87]) return -1;
        *reinterpret_cast<void**>(&g_hit) = game::Rva(kRvaRaycastBufferVtbl);
        g_hit.hasBlock = false;
        g_hit.touches = nullptr;
        g_hit.maxNbTouches = 0;
        g_hit.nbTouches = 0;
        g_hit.block.distance = 3.4e38f;
        const QueryFilterData filter{ { 0, 0, 0, 0 }, kQueryStatic, 0 };
        const bool any = reinterpret_cast<RaycastFn>(svt[86])(scene, nullptr, &origin, &dir, maxDist, &g_hit, kHitDefault, &filter,
                                                              nullptr, nullptr);
        if (!any || !g_hit.hasBlock || !(g_hit.block.distance >= 0.f && g_hit.block.distance <= maxDist)) return 0;
        out.dist = g_hit.block.distance;
        out.nx = g_hit.block.normal[0];
        out.ny = g_hit.block.normal[1];
        out.nz = g_hit.block.normal[2];
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}

void TurnOff(const char* why) {
    if (g_state < 0) return;
    g_state = -1;
    diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Warn, "ray",
        "scene rays unavailable (%s): ledge grab, wall run and slope slides are off", why);
}

} // namespace

int Cast(void* controller, float x, float y, float z, float dx, float dy, float dz, float maxDist, Hit& hit) {
    if (g_state < 0 || !controller) return -1;
    const float len = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (len < 1e-5f) return 0;
    const int r = CastRaw(controller, V3{ x, y, z }, V3{ dx / len, dy / len, dz / len }, maxDist, hit);
    if (r < 0) TurnOff("PhysX query failed");
    return r;
}

void Confirm(void* controller, float feetX, float feetY, float feetZ, bool grounded) {
    if (g_state != 0 || !grounded || !controller) return;
    Hit h;
    const int r = CastRaw(controller, V3{ feetX, feetY + 0.2f, feetZ }, V3{ 0.f, -1.f, 0.f }, 3.f, h);
    if (r < 0) { TurnOff("the scene's functions aren't PhysX's"); return; }
    if (r == 1 && h.dist < 0.6f) {
        g_state = 1;
        diagnostics::Logger::Instance().Log(diagnostics::LogLevel::Info, "ray", "works (floor %.2f m under the ray start)", double(h.dist));
    } else if (++g_tries >= 60) {
        TurnOff("the floor ray never found the floor");
    }
}

bool Usable() { return g_state == 1; }

} // namespace scit::game::ray
