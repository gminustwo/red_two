#include "Engine/Reflection.hpp"
#include "Sdk/OS.hpp"

#include "Engine/HeightWater.hpp"
#include "Engine/Math.hpp"
#include "Engine/MaterialStages.hpp"
#include "Engine/ModelBody.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/TextureCache.hpp"
#include "Engine/Vec.hpp"
#include "Game/Game.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"


ReflectionMaterials* lbl_800961E8;

static GXColor lbl_80095460 = {230, 177, 124, 180};

// How far the eye is from the middle of what it looks at.
const f32 kEyeDistance = 1000.0f;

void fn_7FD31344() {
    u32 size;
    ReflectionMaterials* materials = static_cast<ReflectionMaterials*>(HeapAlloc(sizeof(ReflectionMaterials), 0));
    MemClear(materials, sizeof(ReflectionMaterials));
    materials->mDecal.mKind = 29;
    materials->mDecal.mFlags = 0x24002;
    materials->mDecal.mColor.r = 255;
    materials->mDecal.mColor.g = 255;
    materials->mDecal.mColor.b = 255;
    materials->mDecal.mColor.a = 255;
    size = fn_80034A10(256, 4, 1, 0, 0);
    materials->mRampPixels = static_cast<u8*>(HeapAlloc(size, 0));
    u32 n = 0;
    for (u32 left = 0; left < 256; left += 8) {
        for (u32 row = 0; row < 4; row++) {
            for (u32 x = 0; x < 8; x++) materials->mRampPixels[n++] = left + x;
        }
    }
    DCFlushRange(materials->mRampPixels, size);
    fn_80034C34(&materials->mRamp, materials->mRampPixels, 256, 4, 1, 0, 0, 0);
    fn_80034ED0(&materials->mRamp, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    lbl_800961E8 = materials;
}

Reflection* fn_7FD3156C(u16 size, ModelBody* body) {
    u32 bytes;
    Reflection* reflection = static_cast<Reflection*>(HeapAlloc(sizeof(Reflection), 0));
    MemClear(reflection, sizeof(Reflection));
    bytes = fn_80034A10(size, size, 5, 0, 0);
    reflection->mSize = size;
    reflection->mPixels = HeapAlloc(bytes, 0);
    MemClear(reflection->mPixels, bytes);
    DCFlushRange(reflection->mPixels, bytes);
    fn_80034C34(&reflection->mTexture, reflection->mPixels, size, size, 5, 0, 0, 0);
    fn_80034ED0(&reflection->mTexture, 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    reflection->mBody = body;
    return reflection;
}

void fn_7FD31660(Reflection* reflection) {
    fn_7FD40994(&reflection->mTexture);
    HeapFree(reflection->mPixels);
    HeapFree(reflection);
}

void fn_7FD316A0(Reflection* reflection, const Vec3* pos, u8 alpha, f32 radius, f32 strength) {
    reflection->mColor.r = (lbl_80095460.r + 255) >> 1;
    reflection->mColor.g = (lbl_80095460.g + 255) >> 1;
    reflection->mColor.b = (lbl_80095460.b + 255) >> 1;
    reflection->mColor.a = strength * alpha;
    if (reflection->mColor.a) fn_7FD3477C(lbl_80096200, pos, reflection, radius);
}

f32 fn_7FD31738(const Vec3* center, Vec3* pos, f32* size, Vec3* normal, u8* through, f32 radius) {
    f32 eyeHeight, height, floor, strength;
    floor = lbl_80095FC8;
    if (center->y + radius < floor) return 0.0f;
    *through = center->y - radius < floor ? true : false;
    Vec3 eye = *fn_7FD33C50(lbl_80096200);
    eyeHeight = eye.y - floor;
    height = center->y - floor;
    // Where the line from the eye to the thing's mirror image goes through the floor.
    *pos = *center;
    pos->y = floor;
    eye.y = floor;
    Vec3 way;
    VecSub(&way, pos, &eye);
    strength = eyeHeight / (eyeHeight + height);
    VecAddScaled(pos, &eye, &way, strength);
    *size = 4.0f * radius;
    radius = 40.0f + radius;                // from here on it is gone
    if (height < radius && CameraSeesPoint(*size, pos, &gGame.mCamera)) {
        VecSub(normal, center, pos);
        fn_7FC90D50(normal);
        if (fn_7FC90A9C(normal) < 0.5f) *normal = lbl_7FDCA040;
        if (center->y < pos->y) VecNeg(normal, normal);
        strength = height / radius - 0.9f;
        strength = 1.0f - FClamp(10.0f * strength, 0.0f, 1.0f);
        const f32 above = FAbs(eyeHeight);
        if (above < 7.2f) strength *= above / 7.2f;
        return strength;
    }
    return 0.0f;
}

void fn_7FD319A0(Reflection* reflection, ModelBody* body) { reflection->mBody = body; }

void fn_7FD319A8(Reflection* reflection, const Mtx34* place, const ObjectSphere* sphere, u32, const Vec3* normal, f32 radius,
                 u8 cut) {
    Vec3 eye, up;
    Mtx34 modelView, view, fromEye;
    Mtx44 projection;
    ModelBody* body = reflection->mBody;
    reflection->mRadius = 1.01f * radius;
    fn_7FC90E7C(&up, normal);
    VecSubScaled(&eye, &sphere->mCenter, normal, kEyeDistance);
    fn_7FC90BA4(&view, &eye, &up, &sphere->mCenter);
    fn_7FC90610(&modelView, &view, place);
    const f32 floor = lbl_80095FC8;
    Vec3 camera = *fn_7FD33C50(lbl_80096200);
    Vec3 mirrored;
    f32 y = camera.y - floor;
    y = camera.y - 2.0f * y;
    mirrored.x = camera.x;
    mirrored.y = y;
    mirrored.z = camera.z;
    // The same way, but from the camera's mirror image.
    fromEye = view;
    fromEye.m[0][3] = -VecDot(reinterpret_cast<const Vec3*>(view.m[0]), &mirrored);
    fromEye.m[1][3] = -VecDot(reinterpret_cast<const Vec3*>(view.m[1]), &mirrored);
    fromEye.m[2][3] = -VecDot(reinterpret_cast<const Vec3*>(view.m[2]), &mirrored);
    const f32 dist = fn_7FC90B08(&sphere->mCenter, &mirrored);
    const f32 fovY = 2.0f * fn_7FC8DE10(dist / fn_7FC8E954(dist * dist + reflection->mRadius * reflection->mRadius));
    fn_7FD31EC4(reflection, &view, &fromEye, 57.29578f * fovY);
    fn_80037A9C(0.0f, 32.0f, reflection->mSize, reflection->mSize, 0.0f, 1.0f);
    fn_80037AC0(1, 33, reflection->mSize - 2, reflection->mSize - 2);
    fn_80037B70(0, 0);
    fn_8002FF74(&projection, reflection->mRadius, -reflection->mRadius, -reflection->mRadius, reflection->mRadius,
                kEyeDistance - reflection->mRadius, kEyeDistance + reflection->mRadius);
    fn_8003761C(&projection, 1);
    fn_7FD2F3D4(&view);
    fn_800371B0(1, 0);
    fn_800370B8(1);
    if (cut) lbl_80096208->mReflection = reflection;
    const u32 old = fn_7FD2CF18(0);
    fn_7FD25E08(body, &modelView, false, 0xD2, 0.0f, nullptr, 0, 2, 0.0f);
    lbl_80096208->mReflection = nullptr;
    fn_7FD2CF18(old);
    fn_8003351C(0, 32, reflection->mSize, reflection->mSize);
    fn_80033620(reflection->mSize, reflection->mSize, 5, 0);
    fn_8003395C(0, nullptr, 0, nullptr);
    fn_80033D10(reflection->mPixels, 1);
    fn_800370B8(0);
    fn_800371B0(0, 0);
    fn_7FD40914(&reflection->mTexture);
}

void fn_7FD31D2C(const Reflection* reflection, TevStages* stages) {
    s32 stage, coord, map;
    stage = stages->mStage;
    map = stages->mMap;
    fn_80035284(&lbl_800961E8->mRamp, map);
    coord = fn_7FD2A980(stages, kCoord3, kFromPos, 0, false, 97);
    fn_80037898(&reflection->mHeight, 97, 0);
    fn_80036AEC(stage, coord, map, kNoLight);
    fn_80036468(stage, kColorZero, kColorZero, kColorZero, kColorPrev);
    fn_800364E8(stage, kAZero, kATexture, kAPrev, kAZero);
    fn_7FD2A940(stages, 1, 0, 1);
}

void fn_7FD31DF8(Mtx34* m, f32 fovY, f32 aspect, f32 scaleS, f32 scaleT, f32 moveS, f32 moveT) {
    fovY = 0.5f * fovY;
    const f32 cot = 1.0f / fn_80053800(0.017453292f * fovY);
    m->m[0][0] = scaleS * (cot / aspect);
    m->m[0][1] = 0.0f;
    m->m[0][2] = -moveS;
    m->m[0][3] = 0.0f;
    m->m[1][0] = 0.0f;
    m->m[1][1] = cot * scaleT;
    m->m[1][2] = -moveT;
    m->m[1][3] = 0.0f;
    m->m[2][0] = 0.0f;
    m->m[2][1] = 0.0f;
    m->m[2][2] = -1.0f;
    m->m[2][3] = 0.0f;
}

void fn_7FD31EC4(Reflection* reflection, const Mtx34* view, const Mtx34* fromEye, f32 fovY) {
    f32 low, high, range;
    Mtx34 projection, fromCamera, toWorld, ramp;
    fn_7FC90610(&fromCamera, fromEye, fn_7FD33C48(lbl_80096200));
    fn_7FD31DF8(&projection, -fovY, 1.0f, -0.5f, 0.5f, 0.5f, 0.5f);
    fn_7FC90610(&reflection->mMatrix, &projection, &fromCamera);
    // 0 at the floor, 1 a little above it.
    low = lbl_80095FC8;
    high = 0.1f + low;
    range = high - low;
    MemClear(&ramp, sizeof(ramp));
    ramp.m[0][1] = 1.0f / range;
    ramp.m[0][3] = -low / range;
    ramp.m[2][3] = 1.0f;
    fn_7FC9025C(&toWorld, view);
    fn_7FC90610(&reflection->mHeight, &ramp, &toWorld);
}
