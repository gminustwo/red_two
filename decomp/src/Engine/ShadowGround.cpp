#include "Engine/FlatShadow.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelFrame.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Game.hpp"
#include "Sdk/MTX.hpp"


const f32 kSunDistance = 15.0f;

f32 ShadowFindGround(const ObjectSphere* sphere, RayHit* ground, f32* size, f32* strength, f32 radius) {
    const f32 dist = fn_7FC90B08(&sphere->mCenter, fn_7FD33C50(lbl_80096200));
    const Vec3* toSun = &lbl_800961A0->mToSun;
    *size = radius * FAbs(1.0f / toSun->y);
    f32 most = FClamp(*size, 5.0f, 100.0f) - 5.0f;
    most = 0.5f + 3.5f * (most / 95.0f);
    most *= 1000.0f;
    if (dist < most) {
        Vec3 from;
        VecAddScaled(&from, &sphere->mCenter, toSun, -50.0f);
        if (fn_7FCACF5C(&from, toSun, 12, ground, nullptr, 0, nullptr, 0, 225.0f) &&
            CameraSeesPoint(*size, &ground->mSpot, &gGame.mCamera)) {
            const f32 part = dist / most;
            const f32 past = part - 0.9f;
            *strength = 1.0f - FClamp(10.0f * past, 0.0f, 1.0f);
            return part;
        }
    }
    return 1.0f;
}

void ShadowOnGround(Shadow* shadow, const Vec3* ground, f32 size, f32 part, f32 strength) {
    f32 shown = 5.0f * (FClamp(part, 0.0f, 1.0f) - 0.8f);
    shown = 1.0f - FClamp(shown, 0.0f, 1.0f);
    shadow->mColor.a = u8(strength * (shown * fn_7FD33C9C(lbl_80096200)));
    fn_7FD34674(lbl_80096200, ground, shadow, size);
}

void FlatShadowSetMatrix(FlatShadow* shadow, const Mtx34* view) {
    Mtx34 m;
    fn_7FC90610(&m, view, fn_7FD33C48(lbl_80096200));
    m.m[2][3] -= kSunDistance * shadow->mRadius - kSunDistance;
    MTXLightFrustum(&shadow->mMatrix, -0.5f, 0.5f, -0.5f, 0.5f, 7.5f, 0.5f, 0.5f, 0.5f, 0.5f);
    fn_7FC90610(&shadow->mMatrix, &shadow->mMatrix, &m);
    fn_7FC9025C(&shadow->mInverse, &shadow->mMatrix);
}

static inline void VecSet(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// Where the ray of the sun through a corner of the texture reaches the height.
bool FlatShadowInSight(const FlatShadow* shadow, f32 height) {
    Vec3 from, to, way, points[2], middle;
    Mtx34 m;
    f32 near = 1.0f;
    f32 far = 2.0f;
    fn_7FC90610(&m, fn_7FD33C48(lbl_80096200), &shadow->mInverse);
    for (u32 i = 0; i < 2; i++) {
        VecSet(&from, i == 0 ? 0.0f : near, i == 0 ? 0.0f : near, near);
        VecSet(&to, i == 0 ? 0.0f : far, i == 0 ? 0.0f : far, far);
        fn_7FC8F9F0(&from, &m, &from);
        fn_7FC8F9F0(&to, &m, &to);
        VecSub(&way, &to, &from);
        VecAddScaled(&points[i], &from, &way, (height - from.y) / way.y);
    }
    VecScaledSum(&middle, &points[0], &points[1], 0.5f);
    VecSub(&way, &points[0], &middle);
    fn_7FC8F9F0(&middle, fn_7FD33C40(lbl_80096200), &middle);
    return fn_7FD27E54(&middle, fn_7FC90A9C(&way));
}

void FlatShadowsStart() {
    fn_7FD33BDC(lbl_80096200);
    fn_8003785C(0);
    fn_8003777C(fn_7FD33C40(lbl_80096200), 0);
    fn_80036F74(1, 4, 5, 0);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_800370F8(1, 7, 0);
    fn_8003477C(0);
    GXColor color = lbl_800961A0->mAmbient;
    color.r >>= 2;
    color.g >>= 2;
    color.b >>= 2;
    color.a = 100;
    fn_800366EC(1, color);
    fn_80032AA4(1);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_80036C8C(1);
    fn_80036AEC(0, 0, 0, 255);
    fn_80036468(0, 15, 15, 15, 2);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 1, 4, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 0, 0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
}

void FlatShadowDraw(FlatShadow* shadow, f32 height) {
    Vec3 from, to, way, points[4], middle;
    Mtx34 m;
    const f32 near = shadow->mRadius;
    const f32 far = 50.0f + near;
    fn_7FC90610(&m, fn_7FD33C48(lbl_80096200), &shadow->mInverse);
    for (u32 i = 0; i < 4; i++) {
        VecSet(&from, i == 0 || i == 3 ? 0.0f : near, i < 2 ? 0.0f : near, near);
        VecSet(&to, i == 0 || i == 3 ? 0.0f : far, i < 2 ? 0.0f : far, far);
        fn_7FC8F9F0(&from, &m, &from);
        fn_7FC8F9F0(&to, &m, &to);
        VecSub(&way, &to, &from);
        VecAddScaled(&points[i], &from, &way, (height - from.y) / way.y);
    }
    VecScaledSum(&middle, &points[0], &points[2], 0.5f);
    VecSub(&way, &points[0], &middle);
    fn_7FC8F9F0(&middle, fn_7FD33C40(lbl_80096200), &middle);
    if (fn_7FD27E54(&middle, fn_7FC90A9C(&way))) {
        fn_80035284(&shadow->mTexture, 0);
        fn_80033130(0x80, 0, 4);
        GXPosition3f32(points[0].x, points[0].y, points[0].z);
        GXTexCoord2u8(0, 0);
        GXPosition3f32(points[1].x, points[1].y, points[1].z);
        GXTexCoord2u8(1, 0);
        GXPosition3f32(points[2].x, points[2].y, points[2].z);
        GXTexCoord2u8(1, 1);
        GXPosition3f32(points[3].x, points[3].y, points[3].z);
        GXTexCoord2u8(0, 1);
    }
}
