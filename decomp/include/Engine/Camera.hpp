#pragma once

#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "types.h"

// What the world is seen through; CameraSetup (0x7FC14CEC) fills it in.
struct Camera {
    Placement mPlace;
    Mtx34 mView;            // +0x044: from the camera to the world
    Mtx34 mWorld;           // +0x074: from the world to the camera
    Mtx44 xa4_;             // +0x0A4: these two are made from the projection and mPlace
    Mtx44 xe4_;
    f32 mNear;              // +0x124
    f32 mFar;               // +0x128
    f32 mAspect;            // +0x12C
    f32 mFovX;              // +0x130: degrees
    f32 mFovY;              // +0x134
    Vec3 mPoints[5];        // +0x138: the camera, then the corners of the far plane
    Vec3 mPlanes[5];        // +0x174: of what it sees, pointing out
    f32 mPlaneDists[5];     // +0x1B0: a point is outside where its dot product with the normal is larger
};
CHECK_OFFSETOF(Camera, mNear, 0x124);
CHECK_OFFSETOF(Camera, mPlanes, 0x174);
CHECK_SIZEOF(Camera, 0x1C4);

void CameraSetup(Camera* camera, f32 aspect, f32 fovY, const Placement* place);
void CameraProjection(const Camera* camera, Mtx44* projection, Mtx44* inverse);
