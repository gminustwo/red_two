#pragma once

#include "Engine/Material.hpp"
#include "Engine/ModelPackage.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// The pictures of models on shiny floors and on water, which all are at the water's height (lbl_80095FC8). A model that is
// near it is drawn from below into a texture, which is laid over the floor.

struct Reflection {
    u16 mSize;              // of the texture, in pixels
    GXTexObj mTexture;      // +0x04
    void* mPixels;          // +0x24
    f32 mRadius;            // +0x28: of what it shows
    Mtx34 mMatrix;          // +0x2C: from the camera's space to the texture
    Mtx34 mHeight;          // +0x5C: from the camera's space to the ramp: what is below the floor is left out
    ModelBody* mBody;       // +0x8C
    GXColor mColor;         // +0x90
};
CHECK_OFFSETOF(Reflection, mHeight, 0x5C);
CHECK_SIZEOF(Reflection, 0x94);

struct ReflectionMaterials {
    u8* mRampPixels;        // from black to white
    GXTexObj mRamp;         // +0x04
    Material mDecal;        // +0x24
};
CHECK_SIZEOF(ReflectionMaterials, 0x134);

extern ReflectionMaterials* lbl_800961E8;

void fn_7FD31344();                                             // makes the materials
Reflection* fn_7FD3156C(u16 size, ModelBody* body);
void fn_7FD31660(Reflection* reflection);                       // deletes it
void fn_7FD316A0(Reflection* reflection, const Vec3* pos, u8 alpha, f32 radius, f32 strength);      // onto the floor
// How strong the reflection of something is, 0 for none; and where on the floor it is seen, how large, from which side, and
// whether the thing reaches through the floor.
f32 fn_7FD31738(const Vec3* center, Vec3* pos, f32* size, Vec3* normal, u8* through, f32 radius);
void fn_7FD319A0(Reflection* reflection, ModelBody* body);
void fn_7FD319A8(Reflection* reflection, const Mtx34* place, const ObjectSphere* sphere, u32 every, const Vec3* normal, f32 radius,
                 u8 cut);                                       // draws the model; every: not used. cut: at the floor
void fn_7FD31D2C(const Reflection* reflection, TevStages* stages);      // the ramp as one more stage
void fn_7FD31DF8(Mtx34* m, f32 fovY, f32 aspect, f32 scaleS, f32 scaleT, f32 moveS, f32 moveT);     // MTXLightPerspective, in degrees
void fn_7FD31EC4(Reflection* reflection, const Mtx34* view, const Mtx34* fromEye, f32 fovY);
