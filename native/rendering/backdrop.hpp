#pragma once
// What lies round a level, for a view that can look anywhere (Blizzard). The game was made for a camera that looks
// down at Santa from one side, and it shows where that camera never looked:
//  - its sky is a ring 11 degrees up and down with a flat lid and no floor (sky_01.crf): plain dark overhead, black
//    nothing below. Here a whole ball is drawn in its place, with the game's own picture, colours and sun glow;
//  - its fog is black: everything fades into a void. Here the fog takes a dark tone of the level's sky and the ball
//    shows the same tone below the mountains, so walls sink into mist. All through the game's own settings
//    (the world's environment block, applied by the game's own function);
//  - its snow falls only in the 14 m layer the camera is in and the two below it, so how much is overhead changes
//    with Santa's height. Here: the layer above, his own, and the one below;
//  - platforms, houses and mushrooms have no undersides. Here the level's lit pieces are drawn from both sides.
// v85, for what the levels leave hanging in the air:
//  - the mist lies just under the level's route (from its file: spawn, checkpoints, exit, presents), not at a height
//    of its own; a few soft, drifting sheets show where it begins;
//  - houses, trees and mushrooms with nothing under them stand on bases (stone, snowy rock, a stem) that go down
//    into the mist; the ones far from the route can be hidden instead;
//  - the baked light has a floor: the lightmaps' black corners (made for a camera that never saw them) are lifted.
// Only while Blizzard runs; with the settings off, or outside it, the game is as it was (what was changed is put
// back). Game thread, which is the render thread.
#include <d3d9.h>
#include <vector>

namespace scit::rendering::backdrop {

void Install();        // once, with the other hooks
void GameFrame();      // once a picture, before the game draws its world

// From the d3d9 wrapper.
void OnVertexShader(const DWORD* code, IDirect3DVertexShader9* made);
void OnSetVertexShader(IDirect3DVertexShader9* shader);
void OnRenderState(D3DRENDERSTATETYPE state, DWORD value);
void OnVertexConstants(UINT start, const float* data, UINT count);   // v85: everything the game sets
bool PatchPixel(const DWORD* code, std::vector<DWORD>& out);         // v85: true: create `out` in its place
bool DrawSky(IDirect3DDevice9* dev);       // true: the whole sky was drawn in place of the game's
void BeforeAnyDraw(IDirect3DDevice9* dev); // v85: first, at every draw of any kind (the bases and sheets go in before the interface)
// Flush while the level colour and depth are still bound, including before a multisample resolve.
void BeforeTargetChange(IDirect3DDevice9* dev, IDirect3DSurface9* next, bool depth);
void BeforeCopy(IDirect3DDevice9* dev, IDirect3DSurface9* source);
void FinishWorld(IDirect3DDevice9* dev);
bool SkipDraw();                           // v85: true: a hidden prop, leave the draw out
void NoteDraw(D3DPRIMITIVETYPE type, INT base, UINT minIndex, UINT vertices, UINT startIndex, UINT primitives);   // v94: the coming indexed draw
bool BeforeDraw(IDirect3DDevice9* dev);    // true: call AfterDraw after the draw
void AfterDraw(IDirect3DDevice9* dev);
void OnPresent();                          // v85: the picture is done
void OnReset();                            // v85: before the device is reset
void OnDeviceGone();

} // namespace scit::rendering::backdrop
