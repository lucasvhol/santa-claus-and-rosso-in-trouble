#pragma once
// v45: the game makes a shader the moment something is first drawn with it, in the middle of play, and waits for the driver
// (20 ms seen when the first creature fell). The mod keeps the ones it has seen in scit-shaders.bin and makes them when the game starts.
#include <d3d9.h>
#include <string>

namespace scit::rendering::shader_ahead {

void Load(IDirect3DDevice9* device, const std::wstring& folder);   // right after the device is made
void Release();                                                     // before it goes away
HRESULT Vertex(IDirect3DDevice9* device, const DWORD* code, IDirect3DVertexShader9** out);
HRESULT Pixel(IDirect3DDevice9* device, const DWORD* code, IDirect3DPixelShader9** out);

// The length of a shader's code in DWORDs, its end mark included; 0 = not a shader. `most` = DWORDs that may be read.
size_t CodeLength(const DWORD* code, size_t most);

} // namespace scit::rendering::shader_ahead
