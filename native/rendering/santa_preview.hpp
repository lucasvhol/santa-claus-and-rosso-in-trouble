#pragma once
#include "menu/native_menu.hpp"
#include "core/config.hpp"
#include <d3d9.h>
namespace scit::rendering {
void WarmPreview();   // starts reading what the preview needs, on a thread of its own
bool PreviewFrame(IDirect3DDevice9*,IDirect3DTexture9*&,const menu::SantaView&,const core::ModConfig&);
}
