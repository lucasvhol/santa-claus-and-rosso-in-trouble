#pragma once
// v10: the game's camera (view x projection), found among the vertex shader constants it uploads, so the
// overlay can draw things at places in the world (the Time Attack ghost). Ported from santa-patcher's
// world.cpp. The game draws with shaders and never names its camera matrix: every 4-register block of a
// frame is a candidate, and the one that puts Santa ahead of the camera, near the middle of the screen,
// at the camera's distance (and keeps doing so after he has moved 5 m) is the camera. Render thread.
#include <d3d9.h>

namespace scit::core { struct ModConfig; }
namespace scit::game { struct Vec3; }

namespace scit::rendering::world_camera {

// Off unless something needs the camera (the capture looks at every shader upload of the frame).
void SetWanted(bool wanted);
void OnSetVertexShaderConstantF(UINT start, const float* data, UINT count);
void OnSetTransform(D3DTRANSFORMSTATETYPE type, const D3DMATRIX* m);
void OnFrameEnd(const core::ModConfig& cfg);   // once per frame, before Present

bool Ready();
// World point -> back-buffer pixel (W x H). False when unknown or behind the camera.
bool Project(const game::Vec3& p, float W, float H, float& x, float& y, bool* onScreen = nullptr);

} // namespace scit::rendering::world_camera
