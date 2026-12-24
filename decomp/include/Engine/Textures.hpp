#pragma once

#include "Game/HudSprite.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// Textures from picture files.

GXTexObj* TextureLoad(const char* name, s32 wrap);          // the file's pixels behind it, in one piece of memory
void* FileLoad(const char* name, u32* size);                // a whole file; size may be null
void fn_7FD2C894(GXTexObj* texture, const ImageHeader* image, const void* pixels, s32 wrap);
void TextureFree(GXTexObj* texture);
