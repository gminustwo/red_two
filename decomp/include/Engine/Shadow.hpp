#pragma once

#include "Engine/Material.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// (7FD3C644 to 7FD3D15B) The shadow of a model: its outline as the sun sees it, drawn into a texture that is then laid over
// whatever is drawn with it. Behind the model a ramp of depths keeps it from falling on what is nearer to the sun.

// Made once for all shadows.
struct SharedMaterials {
    u8* mRampPixels;
    GXTexObj mRamp;                 // +0x04: 256 x 4, from black to white
    Material mShadow;               // +0x24: what models are drawn with into a shadow
    Material mDecal;                // +0x134: pictures on the ground
};
CHECK_OFFSETOF(SharedMaterials, mDecal, 0x134);
CHECK_SIZEOF(SharedMaterials, 0x244);
extern SharedMaterials* lbl_80096218;

void SharedMaterialsInit();

Shadow* ShadowNew(u16 size, ModelBody* body);               // size: of the texture, in pixels
void ShadowDelete(Shadow* shadow);
void ShadowSetModel(Shadow* shadow, ModelBody* body);
// Draws the outline. every: only in one of so many frames; radius: how much around the sphere's center is in it.
void ShadowDraw(Shadow* shadow, const Mtx34* place, const ObjectSphere* sphere, s32 every, s32 detail, f32 radius, f32 strength);
void ShadowSetMatrices(Shadow* shadow, const Mtx34* view);
bool ShadowNeedsDraw(Shadow* shadow, const Mtx34* place, s32 every);    // whether the model has turned enough
