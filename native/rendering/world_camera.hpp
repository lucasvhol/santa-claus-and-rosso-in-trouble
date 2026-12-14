#pragma once
// v10: where the game's camera is and how it projects, so the overlay can draw things at places in the
// world (the Time Attack ghost). v10.1: the view comes from the game's camera object every frame (eye at
// cam+0x28, target at cam+0x34: the look-at 0x4765E0 that Camera::Update ends with), so it never jumps.
// The projection is measured once from the frame's vertex shader constants: a matrix the game uploads for
// geometry already in world space is view x projection, so (view)^-1 x it is the projection alone (the
// test that finds it is that this product has a projection's shape). Until then (and as a fallback) the
// camera's own field of view is used. v10 guessed the whole camera from shader constants by where Santa
// showed on screen and lost it whenever the camera lagged behind him (unsteady marker). Render thread.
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

// For tests: from a look-at camera (eye, target) and an uploaded matrix (either layout), the projection
// alone (row-vector, 16 floats) if the matrix is that camera's view x a projection.
bool MeasureProjection(const float eye[3], const float target[3], const float uploaded[16], float projOut[16]);

} // namespace scit::rendering::world_camera
