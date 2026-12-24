#pragma once

#include "Engine/ModelGeometry.hpp"
#include "Engine/Vec.hpp"
#include "types.h"

// (0x7FD28EEC to 0x7FD29758) What the camera sees, in its own space: it looks along -z.

struct FrustumPlane {
    Vec3 mNormal;                       // points inside
    f32 mDistance;                      // a point is inside where its dot product with the normal is at least this
};

struct Frustum {
    enum { kNear, kFar, kSides, kNumPlanes = 6 };

    FrustumPlane mPlanes[kNumPlanes];
    f32 mNear;                          // +0x60
    f32 mFarthest;                      // +0x64: below this z nothing is seen, a bit behind the far plane
    f32 mScaleX;                        // +0x68: these four are the projection's
    f32 mShiftX;
    f32 mScaleY;
    f32 mShiftY;
};
CHECK_SIZEOF(Frustum, 0x78);

bool FrustumSeesSphere(const Frustum* frustum, const Vec3* center, f32 radius);
bool FrustumSidesSeeSphere(const Frustum* frustum, const Vec3* center, f32 radius);    // the near and far planes don't count
bool FrustumSeesBox(const Frustum* frustum, const Vec3* center, const Vec3* axes);     // three axes as long as half the box
bool FrustumSidesSeeBox(const Frustum* frustum, const Vec3* center, const Vec3 (&axes)[3]);
bool FrustumSeesMesh(const Frustum* frustum, const ModelMesh* mesh, const Mtx34* place);     // the near plane doesn't count
void FrustumSet(Frustum* frustum, const Mtx44* projection, f32 near, f32 far);
