#pragma once

#include "Engine/Material.hpp"
#include "Engine/ModelTextures.hpp"
#include "types.h"

// (0x7FD4124C to 0x7FD416C7) Finding, changing and comparing materials.

Material* fn_7FD4124C(ModelTextures* textures, const char* name);
GXTexObj* fn_7FD412CC(Material* material, s32 texture);
void fn_7FD412E0(Material* material, s32 role, s32 texture, const GXTexObj* object);    // one more texture
void fn_7FD41318(Material* material, s32 role, s32 texture, const GXTexObj* object);
void fn_7FD41380(Material* material, s32 role, s32 texture);
void fn_7FD41394(Material* material, s32 count);                // of textures
void fn_7FD4139C(const Mtx34* matrix, u8 second);               // a texture matrix for kind 32's pictures, a guess
void fn_7FD413DC(Material* material, u32 set, u32 clear);       // its flags
void fn_7FD413FC(Material* material, f32 x2c);
bool fn_7FD41410(const Material* a, const Material* b);         // whether they look about the same
