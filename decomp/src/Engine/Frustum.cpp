#include "Engine/Frustum.hpp"

#include "Engine/Math.hpp"

// All but FrustumSet were paired-single assembly.

static inline f32 AlongNormal(const FrustumPlane* plane, const Vec3* v) {
    return (v->x * plane->mNormal.x + v->y * plane->mNormal.y) + v->z * plane->mNormal.z;
}

static inline bool SphereInside(const FrustumPlane* plane, const Vec3* center, f32 radius) {
    return !(AlongNormal(plane, center) < plane->mDistance - radius);
}

static inline bool BoxInside(const FrustumPlane* plane, const Vec3* center, const Vec3* axes) {
    const f32 reach = FAbs(AlongNormal(plane, &axes[0])) + FAbs(AlongNormal(plane, &axes[1])) +
                      FAbs(AlongNormal(plane, &axes[2]));
    return !(AlongNormal(plane, center) < plane->mDistance - reach);
}

bool FrustumSeesSphere(const Frustum* frustum, const Vec3* center, f32 radius) {
    for (int i = 0; i < Frustum::kNumPlanes; i++) {
        if (!SphereInside(&frustum->mPlanes[i], center, radius)) return false;
    }
    return true;
}

bool FrustumSidesSeeSphere(const Frustum* frustum, const Vec3* center, f32 radius) {
    if (center->z < frustum->mFarthest) return false;
    for (int i = Frustum::kSides; i < Frustum::kNumPlanes; i++) {
        if (!SphereInside(&frustum->mPlanes[i], center, radius)) return false;
    }
    return true;
}

bool FrustumSeesBox(const Frustum* frustum, const Vec3* center, const Vec3* axes) {
    for (int i = 0; i < Frustum::kNumPlanes; i++) {
        if (!BoxInside(&frustum->mPlanes[i], center, axes)) return false;
    }
    return true;
}

bool FrustumSidesSeeBox(const Frustum* frustum, const Vec3* center, const Vec3 (&axes)[3]) {
    if (center->z < frustum->mFarthest) return false;
    for (int i = Frustum::kSides; i < Frustum::kNumPlanes; i++) {
        if (!BoxInside(&frustum->mPlanes[i], center, axes)) return false;
    }
    return true;
}

bool FrustumSeesMesh(const Frustum* frustum, const ModelMesh* mesh, const Mtx34* place) {
    const ModelMeshBounds* const bounds = mesh->mBounds;
    if (!bounds) return true;
    Vec3 sphere, middle, axes[3];
    fn_7FC8F9F0(&sphere, place, &bounds->mSphere.mCenter);
    fn_7FC8F9F0(&middle, place, &bounds->mMiddle);
    for (int i = 0; i < 3; i++) fn_7FC8FBEC(&axes[i], place, &bounds->mAxes[i]);
    const f32 x = bounds->mSphere.mRadius * place->m[0][0];
    const f32 y = bounds->mSphere.mRadius * place->m[1][0];
    const f32 z = bounds->mSphere.mRadius * place->m[2][0];
    // The radius once the model has stretched it, from two of the chip's guesses that nothing makes more exact.
    const f32 radius = ROUGH_INVERSE(FRootEstimate(MulAdd(z, z, MulAdd(y, y, x * x))));
    if (!FrustumSidesSeeSphere(frustum, &sphere, 1.01f * radius)) return false;
    return FrustumSidesSeeBox(frustum, &middle, axes);
}

static const f32 lbl_7FDD8790[4][2] = {{-1.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, -1.0f}, {-1.0f, -1.0f}};

void FrustumSet(Frustum* frustum, const Mtx44* projection, f32 near, f32 far) {
    frustum->mScaleX = projection->m[0][0];
    frustum->mShiftX = projection->m[0][2];
    frustum->mScaleY = projection->m[1][1];
    frustum->mShiftY = projection->m[1][2];
    frustum->mNear = near;
    frustum->mFarthest = -1.05f * far;

    u32 i;
    Vec3 corners[4];                                        // of the picture, 1 in front of the camera
    for (i = 0; i < 4; i++) {
        corners[i].x = (frustum->mShiftX + lbl_7FDD8790[i][0]) / frustum->mScaleX;
        corners[i].y = (frustum->mShiftY + lbl_7FDD8790[i][1]) / frustum->mScaleY;
        corners[i].z = -1.0f;
    }
    frustum->mPlanes[Frustum::kNear].mNormal.x = 0.0f;
    frustum->mPlanes[Frustum::kNear].mNormal.y = 0.0f;
    frustum->mPlanes[Frustum::kNear].mNormal.z = -1.0f;
    frustum->mPlanes[Frustum::kNear].mDistance = near;
    frustum->mPlanes[Frustum::kFar].mNormal.x = 0.0f;
    frustum->mPlanes[Frustum::kFar].mNormal.y = 0.0f;
    frustum->mPlanes[Frustum::kFar].mNormal.z = 1.0f;
    frustum->mPlanes[Frustum::kFar].mDistance = -far;
    for (i = 0; i < 4; i++) {
        fn_7FC8FC40(&frustum->mPlanes[Frustum::kSides + i].mNormal, &corners[i], &corners[(i + 1) & 3]);
        fn_7FC90D50(&frustum->mPlanes[Frustum::kSides + i].mNormal);
        frustum->mPlanes[Frustum::kSides + i].mDistance = 0.0f;
    }
}
