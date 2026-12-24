#pragma once

#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "Game/CameraView.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// (7FD3D15C to 7FD3DEAF) A shadow laid on a level floor as one square: the model's outline from the sun in a texture of its own.
// Also what the other shadows need of the ground.

struct FlatShadow {
    Mtx34 mMatrix;                  // from the camera's space to the texture, and back
    Mtx34 mInverse;                 // +0x30
    ModelBody* mBody;               // +0x60
    GXTexObj mTexture;              // +0x64
    void* mPixels;                  // +0x84
    u16 mWidth;                     // +0x88
    u16 mHeight;
    u8 mGray;                       // +0x8C: how light the model is drawn into it
    f32 mRadius;                    // +0x90
};
CHECK_OFFSETOF(FlatShadow, mWidth, 0x88);
CHECK_SIZEOF(FlatShadow, 0x94);

// The ground that a thing's shadow falls on. Returns how far the camera is from the thing, as a part of the farthest it may be;
// 1 for none. size: of the shadow on the ground; strength: fades out over the last tenth.
f32 ShadowFindGround(const ObjectSphere* sphere, RayHit* ground, f32* size, f32* strength, f32 radius);
// Lays it over the ground for this frame. part: how far down the ground was, 0 to 1.
void ShadowOnGround(Shadow* shadow, const Vec3* ground, f32 size, f32 part, f32 strength);

FlatShadow* FlatShadowNew(u16 width, u16 height, s32 format, u8 gray, ModelBody* body);
void FlatShadowDelete(FlatShadow* shadow);
void FlatShadowRender(FlatShadow* shadow, const Mtx34* place);      // the outline of the model
void FlatShadowSetMatrix(FlatShadow* shadow, const Mtx34* view);
bool FlatShadowInSight(const FlatShadow* shadow, f32 height);
void FlatShadowSetMaterial(u8 gray);                                // what the model is drawn with into the texture
void FlatShadowsStart();                                            // sets the graphics chip up for FlatShadowDraw
void FlatShadowDraw(FlatShadow* shadow, f32 height);                // of the floor
