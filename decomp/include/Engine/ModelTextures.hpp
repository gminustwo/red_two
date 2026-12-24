#pragma once

#include "Engine/Material.hpp"
#include "Engine/ShadingImage.hpp"
#include "types.h"

// The .si file of a model: its materials.
struct ModelTextures {
    u32 x00_;
    s32 mNumMaterials;
    Material mMaterials[1];         // +0x08: mNumMaterials of them
};
CHECK_OFFSETOF(ModelTextures, mMaterials, 0x8);

// Makes the texture objects of all materials. filters: see ShadingImage.hpp.
void ModelTexturesInit(ModelTextures* textures, const ImageFilter* filters);
