#pragma once
#include "menu/native_menu.hpp"
#include "core/config.hpp"
#include <d3d9.h>
namespace scit::rendering {
bool PreviewFrame(IDirect3DDevice9*,IDirect3DTexture9*&,const menu::SantaView&,const core::ModConfig&);
}
