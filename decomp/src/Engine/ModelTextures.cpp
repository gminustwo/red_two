#include "Engine/ModelTextures.hpp"

static inline bool ClampS(u32 flags) { return flags & kMaterialClampS ? true : false; }
static inline bool ClampT(u32 flags) { return flags & kMaterialClampT ? true : false; }

void ModelTexturesInit(ModelTextures* textures, const ImageFilter* filters) {
    s32 i;
    MaterialTextures* set;
    Material* material = textures->mMaterials;
    for (i = 0; i < textures->mNumMaterials; material++, i++) {
        const u32 flags = material->mFlags;
        set = reinterpret_cast<MaterialTextures*>(&material->mNumTextures);
        const s32 wrapS = ClampS(flags) ? 0 : 1;
        const s32 wrapT = ClampT(flags) ? 0 : 1;
        for (s32 k = 0; k < set->mNumTextures; k++) {
            s32 role;
            for (role = 0; role < Material::kNumRoles; role++) {
                if (set->mRoles[role].mTexture == k) break;
            }
            // Until then the image's name is where the texture object will be
            MaterialTexture* const texture = &set->mTextures[k];
            fn_7FD2C54C(reinterpret_cast<const ImageHash*>(&texture->mTexture), &texture->mTexture, &texture->mPalette,
                        texture->mWidth, texture->mHeight, texture->mFormat,
                        texture->x04_, filters, role, wrapS, wrapT);
        }
    }
}
