#include "rendering/render_manager.hpp"

#include <algorithm>
#include <cmath>

namespace scit::rendering {

RenderManager& RenderManager::Instance() {
    static RenderManager inst;
    return inst;
}

void RenderManager::ProbeCapabilities(
    IDirect3D9* d3d9,
    UINT adapter,
    D3DDEVTYPE dev_type,
    D3DFORMAT bb_format,
    BOOL windowed) {
    if (!d3d9) return;
    D3DADAPTER_IDENTIFIER9 ident{};
    if (SUCCEEDED(d3d9->GetAdapterIdentifier(adapter, 0, &ident))) {
        caps_.adapter_description = ident.Description;
    }
    D3DCAPS9 d3dcaps{};
    if (SUCCEEDED(d3d9->GetDeviceCaps(adapter, dev_type, &d3dcaps))) {
        caps_.max_anisotropy = std::max<DWORD>(1, d3dcaps.MaxAnisotropy);
    }

    caps_.supported_msaa_samples.clear();
    caps_.supported_msaa_samples.push_back(0);
    for (int samples : {2, 4, 8, 16}) {
        const auto ms = static_cast<D3DMULTISAMPLE_TYPE>(samples);
        if (SUCCEEDED(d3d9->CheckDeviceMultiSampleType(adapter, dev_type, bb_format, windowed, ms, nullptr))) {
            caps_.supported_msaa_samples.push_back(samples);
        }
    }
}

void RenderManager::ApplyGraphicsPresentParams(D3DPRESENT_PARAMETERS* pp, const core::ModConfig& cfg) {
    if (!pp || cfg.msaa_samples < 0) return;
    if (cfg.msaa_samples == 0) {
        pp->MultiSampleType = D3DMULTISAMPLE_NONE;
        pp->MultiSampleQuality = 0;
        return;
    }
    if (std::find(caps_.supported_msaa_samples.begin(), caps_.supported_msaa_samples.end(), cfg.msaa_samples) !=
        caps_.supported_msaa_samples.end()) {
        pp->MultiSampleType = static_cast<D3DMULTISAMPLE_TYPE>(cfg.msaa_samples);
        pp->MultiSampleQuality = 0;
    }
}

bool RenderManager::ShouldOverrideSamplerAnisotropy(const core::ModConfig& cfg, D3DSAMPLERSTATETYPE type) const {
    if (cfg.anisotropy < 1) return false;
    return type == D3DSAMP_MAXANISOTROPY;
}

bool RenderManager::AdjustProjectionMatrix(D3DMATRIX& mat, const core::ModConfig& cfg, float backbuffer_aspect) {
    if (!cfg.camera_enabled) return false;
    // Only modify perspective projection matrices (_44 == 0, |_34| ~ 1.0); leave ortho UI/shadows untouched.
    if (std::fabs(mat._44) > 0.01f || std::fabs(std::fabs(mat._34) - 1.0f) > 0.05f) {
        return false;
    }
    if (std::fabs(mat._11) < 1e-4f || std::fabs(mat._22) < 1e-4f) {
        return false;
    }

    constexpr float kDegToRad = 3.14159265358979323846f / 180.0f;
    const float vanillaHalf = std::tan((100.0f * 0.5f) * kDegToRad);
    const float targetHalf = std::tan((std::clamp(cfg.fov_degrees, 60.0f, 140.0f) * 0.5f) * kDegToRad);
    const float fovScale = vanillaHalf / std::max(0.05f, targetHalf);

    mat._11 *= fovScale;
    mat._22 *= fovScale;

    if (cfg.ultrawide_aspect_fix && backbuffer_aspect > 1.0f) {
        constexpr float kRefAspect = 16.0f / 9.0f;
        const float currentRatio = mat._22 / mat._11;
        if (std::fabs(currentRatio - backbuffer_aspect) > 0.05f) {
            mat._11 = mat._22 / backbuffer_aspect;
        } else if (backbuffer_aspect > kRefAspect + 0.05f) {
            mat._11 *= (kRefAspect / backbuffer_aspect);
        }
    }
    return true;
}

} // namespace scit::rendering
