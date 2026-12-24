#pragma once

#include "Sdk/GX.hpp"
#include "types.h"

struct ImageHash;               // see ImageBanks.hpp

// Texture objects of the images that materials name.

struct ImageFilter {
    f32 mBias;                  // of the level of detail
    u8 mClampBias;
    s32 mAnisotropy;
};
CHECK_SIZEOF(ImageFilter, 0xC);

// "shading_InitializeImage". A black and pink checker takes the place of an image that isn't there. filters: two of them,
// null for the usual ones. The second is for wrap 5, a guess.
void fn_7FD2C54C(const ImageHash* image, GXTexObj* texture, GXTlutObj* palette, u16 width, u16 height, u8 format, u32 levels,
                 const ImageFilter* filters, s32 kind, s32 wrapS, s32 wrapT);
