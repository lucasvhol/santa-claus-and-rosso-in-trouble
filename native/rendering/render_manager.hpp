#pragma once

#include "core/config.hpp"

#include <d3d9.h>

#include <string>
#include <vector>

namespace scit::rendering {

struct GpuCapabilities {
    std::string adapter_description = "Unknown";
    uint32_t max_anisotropy = 1;
    std::vector<int> supported_msaa_samples;
};

class RenderManager {
public:
    static RenderManager& Instance();

    void ProbeCapabilities(IDirect3D9* d3d9, UINT adapter, D3DDEVTYPE dev_type, D3DFORMAT bb_format, BOOL windowed);
    const GpuCapabilities& GetCapabilities() const { return caps_; }

    void ApplyGraphicsPresentParams(D3DPRESENT_PARAMETERS* pp, const core::ModConfig& cfg);
    bool ShouldOverrideSamplerAnisotropy(const core::ModConfig& cfg, D3DSAMPLERSTATETYPE type) const;
    static bool AdjustProjectionMatrix(D3DMATRIX& mat, const core::ModConfig& cfg, float backbuffer_aspect);

private:
    RenderManager() = default;
    GpuCapabilities caps_;
};

} // namespace scit::rendering
