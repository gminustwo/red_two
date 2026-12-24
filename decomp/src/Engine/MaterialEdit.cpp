#include "Engine/MaterialEdit.hpp"

#include "Engine/Colors.hpp"
#include "Engine/Math.hpp"
#include "System/Memory.hpp"
#include "System/Str.hpp"

Material* fn_7FD4124C(ModelTextures* textures, const char* name) {
    u32 i;
    Material* material = textures->mMaterials;          // a mistake of the game: it never goes on to the next one
    for (i = 0; i < u32(textures->mNumMaterials); i++) {
        if (StrCompareNoCase(reinterpret_cast<const char*>(material), name) == 0) return material;
    }
    return nullptr;
}

GXTexObj* fn_7FD412CC(Material* material, s32 texture) { return &material->mTextures[texture].mTexture; }

void fn_7FD412E0(Material* material, s32 role, s32 texture, const GXTexObj* object) {
    fn_7FD41318(material, role, texture, object);
    material->mNumTextures++;
}

void fn_7FD41318(Material* material, s32 role, s32 texture, const GXTexObj* object) {
    GXTexObj* to = &material->mTextures[texture].mTexture;
    MemCopy(to, object, sizeof(GXTexObj));
    fn_7FD41380(material, role, texture);
}

void fn_7FD41380(Material* material, s32 role, s32 texture) { material->mRoles[role].mTexture = s8(texture); }

void fn_7FD41394(Material* material, s32 count) { material->mNumTextures = count; }

void fn_7FD4139C(const Mtx34* matrix, u8 second) {
    if (second) {
        fn_80037898(matrix, 33, 1);
    } else {
        fn_80037898(matrix, 36, 1);
    }
}

void fn_7FD413DC(Material* material, u32 set, u32 clear) {
    RenderState* state = lbl_80096208;
    material->mFlags = (material->mFlags | set) & ~clear;
    state->mMaterial = nullptr;
}

void fn_7FD413FC(Material* material, f32 x2c) {
    RenderState* state = lbl_80096208;
    material->x2c_ = x2c;
    state->mMaterial = nullptr;
}

static inline const MaterialTextures* TexturesOf(const Material* material) {
    return reinterpret_cast<const MaterialTextures*>(&material->mNumTextures);
}


bool fn_7FD41410(const Material* a, const Material* b) {
    if (a == b) return true;
    if (a->mKind != b->mKind) return false;
    if (s32(a->mFlags) != s32(b->mFlags)) return false;
    if (ColorDistance(&a->mColor, &b->mColor) > 32) return false;
    if (ColorDistance(&a->mShine, &b->mShine) > 32) return false;
    if (FAbs(a->mShininess - b->mShininess) > 0.1f) return false;
    if (FAbs(a->mShineStrength - b->mShineStrength) > 0.1f) return false;
    if (FAbs(a->x28_ - b->x28_) > 0.05f) return false;
    if (a->x2c_ != b->x2c_) return false;
    const MaterialTextures* const texturesA = TexturesOf(a);
    const MaterialTextures* const texturesB = TexturesOf(b);
    if (texturesA->mNumTextures != texturesB->mNumTextures) return false;
    for (u32 i = 0; i < u32(texturesA->mNumTextures); i++) {
        const GXTexObj* const textureA = &texturesA->mTextures[i].mTexture;
        const GXTexObj* const textureB = &texturesB->mTextures[i].mTexture;
        const void* const pixels = fn_80035074(textureA);
        if (pixels != fn_80035074(textureB)) return false;
    }
    for (u32 i = 0; i < Material::kNumRoles; i++) {
        const MaterialRole* const roleA = &texturesA->mRoles[i];
        const MaterialRole* const roleB = &texturesB->mRoles[i];
        if (roleA->x01_ != roleB->x01_ || roleA->mTexture != roleB->mTexture) return false;
    }
    return true;
}
