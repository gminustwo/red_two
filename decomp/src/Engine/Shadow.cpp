#include "Engine/Shadow.hpp"

#include "Engine/TevColors.hpp"
#include "Engine/TextureCache.hpp"
#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelBody.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Game.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"


// How far the sun is from the middle of what it lights.
const f32 kSunDistance = 1000.0f;

void SharedMaterialsInit() {
    u32 size;
    SharedMaterials* materials = static_cast<SharedMaterials*>(HeapAlloc(sizeof(SharedMaterials), 0));
    MemClear(materials, sizeof(SharedMaterials));
    materials->mShadow.mKind = 1;
    materials->mShadow.mFlags = 0x20002;
    materials->mShadow.mColor.r = 255;
    materials->mShadow.mColor.g = 255;
    materials->mShadow.mColor.b = 255;
    materials->mShadow.mColor.a = 255;
    materials->mDecal.mKind = 28;
    materials->mDecal.mFlags = 0x4002;
    materials->mDecal.mColor.r = 255;
    materials->mDecal.mColor.g = 255;
    materials->mDecal.mColor.b = 255;
    materials->mDecal.mColor.a = 255;
    size = fn_80034A10(256, 4, 1, 0, 0);
    materials->mRampPixels = static_cast<u8*>(HeapAlloc(size, 0));
    u32 n = 0;
    for (u32 left = 0; left < 256; left += 8) {
        for (u32 row = 0; row < 4; row++) {
            for (u32 x = left; x < left + 8; x++) materials->mRampPixels[n++] = x > 255 ? 255 : x;
        }
    }
    DCFlushRange(materials->mRampPixels, size);
    fn_80034C34(&materials->mRamp, materials->mRampPixels, 256, 4, 1, 0, 0, 0);
    lbl_80096218 = materials;
}

Shadow* ShadowNew(u16 size, ModelBody* body) {
    u32 bytes;
    Shadow* shadow = static_cast<Shadow*>(HeapAlloc(sizeof(Shadow), 0));
    MemClear(shadow, sizeof(Shadow));
    bytes = fn_80034A10(size, size, 1, 0, 0);
    shadow->mSize = size;
    shadow->mPixels = HeapAlloc(bytes, 0);
    MemSet(shadow->mPixels, 255, bytes);
    DCFlushRange(shadow->mPixels, bytes);
    fn_80034C34(&shadow->mTexture, shadow->mPixels, size, size, 1, 0, 0, 0);
    fn_80034ED0(&shadow->mTexture, 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    shadow->mBody = body;
    shadow->mDrawFlags = 0xCA;
    shadow->mKeepsDepth = true;
    return shadow;
}

void ShadowDelete(Shadow* shadow) {
    fn_7FD40994(&shadow->mTexture);
    HeapFree(shadow->mPixels);
    HeapFree(shadow);
}

void ShadowSetModel(Shadow* shadow, ModelBody* body) {
    if (body != shadow->mBody) shadow->mIsNew = true;
    shadow->mBody = body;
}

void ShadowDraw(Shadow* shadow, const Mtx34* place, const ObjectSphere* sphere, s32 every, s32 detail, f32 radius, f32 strength) {
    Vec3 z, x, side, eye, y;
    Mtx34 modelView, view, turn;
    Mtx44 projection;
    const Vec3* toSun = &lbl_800961A0->mToSun;
    ModelBody* body = shadow->mBody;
    shadow->mStrength = u8(255.0f * strength);
    fn_7FC8FCBC(place, &x, &y, &z);
    fn_7FC90D50(&z);
    fn_7FC8FC40(&side, &y, &z);
    fn_7FC8F8B4(&y, &z, &side);
    fn_7FC8FC40(&x, &y, &z);
    fn_7FC8FD88(&turn, &x, &y, &z);
    turn.m[0][3] = place->m[0][3];
    turn.m[1][3] = place->m[1][3];
    turn.m[2][3] = place->m[2][3];
    shadow->mRadius = 1.01f * radius;
    fn_7FC90E7C(&y, toSun);
    VecSubScaled(&eye, &sphere->mCenter, toSun, kSunDistance);
    fn_7FC90BA4(&view, &eye, &y, &sphere->mCenter);
    fn_7FC90610(&modelView, &view, &turn);
    ShadowSetMatrices(shadow, &view);
    if (ShadowNeedsDraw(shadow, &turn, every)) {
        fn_80037A9C(0.0f, 32.0f, shadow->mSize, shadow->mSize, 0.0f, 1.0f);
        fn_80037AC0(1, 33, shadow->mSize - 2, shadow->mSize - 2);
        fn_80037B70(0, 0);
        fn_8002FF74(&projection, shadow->mRadius, -shadow->mRadius, -shadow->mRadius, shadow->mRadius,
                    kSunDistance - shadow->mRadius, kSunDistance + shadow->mRadius);
        fn_8003761C(&projection, 1);
        const Material* material = &lbl_80096218->mShadow;
        fn_7FD34A78();
        fn_7FD34F94(material, &material->mColor, 0, nullptr, 0, 0, 0.0f);
        fn_80037078(0);
        fn_800333A4(1);
        u32 flags = shadow->mDrawFlags;
        switch (detail) {
            case 1: flags |= 0x10; break;
            case 2: flags |= 0x20; break;
            case 3: flags |= 0x200; break;
        }
        fn_7FD25E08(body, &modelView, false, flags, 0.0f, nullptr, 0, 1, 0.0f);
        fn_7FD34C0C();
        fn_80037078(1);
        fn_8003351C(0, 32, shadow->mSize, shadow->mSize);
        fn_80033620(shadow->mSize, shadow->mSize, 17, 0);
        fn_8003395C(0, nullptr, 0, nullptr);
        fn_80033D10(shadow->mPixels, 1);
        fn_7FD40914(&shadow->mTexture);
    }
}

void fn_7FD3CBEC(const Shadow* shadow, TevStages* stages, s32 color, s32 out) {
    s32 first, coord, second, third, depthCoord, rampMap, map;
    first = stages->mStage;
    second = first + 1;
    rampMap = stages->mMap;
    map = rampMap + 1;
    fn_80035284(&lbl_80096218->mRamp, rampMap);
    fn_80035284(const_cast<GXTexObj*>(&shadow->mTexture), map);
    depthCoord = fn_7FD2A980(stages, 0, 0, 0, 0, 0x4F);
    coord = fn_7FD2A980(stages, 0, 0, 0, 0, 0x52);
    fn_80037898(&shadow->mDepth, 0x4F, 0);
    fn_80037898(&shadow->mMatrices[0], 0x52, 0);
    fn_80036AEC(first, depthCoord, rampMap, 0);
    fn_80036AEC(second, coord, map, 1);
    if (shadow->mStrength >= 254) {
        fn_80036468(first, 15, 15, 15, color);
        fn_80036468(second, 8, 1, 0, 10);
        fn_8003656C(second, 8, 0, 0, 1, out);
        gTevColorOpSet[second] = 1;
        fn_800364E8(first, 7, 7, 7, 4);
        fn_800364E8(second, 7, 7, 7, 0);
        fn_7FD2A940(stages, 2, 0, 2);
    } else {
        third = first + 2;
        fn_80036AEC(third, 255, 255, 1);
        fn_80036468(first, 15, 15, 15, color);
        fn_80036468(second, 8, 1, 0, 15);
        fn_8003656C(second, 8, 0, 0, 1, 3);
        gTevColorOpSet[second] = 1;
        fn_80036848(third, 30);
        fn_80036468(third, 0, 6, 14, 10);
        if (out != 0) {
            fn_8003656C(third, 0, 0, 0, 1, out);
            gTevColorOpSet[third] = 1;
        }
        fn_800364E8(first, 7, 7, 7, 4);
        fn_800364E8(second, 7, 7, 7, 0);
        fn_800364E8(third, 7, 7, 7, 0);
        fn_7FD2CA50(2, shadow->mStrength);
        fn_7FD2A940(stages, 3, 0, 2);
    }
}

void ShadowSetMatrices(Shadow* shadow, const Mtx34* view) {
    f32 near, far;
    Mtx34 scale, depth, fromCamera;
    fn_7FC90610(&fromCamera, view, fn_7FD33C48(lbl_80096200));
    for (s32 i = 0; i < 2; i++) {
        const f32 radius = shadow->mRadius * (i == 0 ? 1.0f : 0.98f);
        fn_8002FE1C(&scale, -radius, radius, -radius, radius, 0.5f, 0.5f, 0.5f, 0.5f);
        fn_7FC90610(&shadow->mMatrices[i], &scale, &fromCamera);
    }
    if (shadow->mKeepsDepth) {
        near = kSunDistance - shadow->mRadius;
        far = kSunDistance + shadow->mRadius;
        const f32 range = far - near;
        MemClear(&depth, sizeof(depth));
        depth.m[0][2] = -1.0f / range;
        depth.m[0][3] = -near / range;
        depth.m[2][3] = 1.0f;
        fn_7FC90610(&shadow->mDepth, &depth, &fromCamera);
    }
}

// The original's parentheses are misplaced: fabs of the comparison's result.
#ifdef __MWERKS__
#define FABS(x) __fabs(x)
#else
#define FABS(x) __builtin_fabs(x)
#endif


static inline f32 Apart(const Vec3* a, const Vec3* b, f32 most) { return FABS(fn_7FC90B08(a, b) > most); }

static inline u32 SizeOf(const Shadow* shadow) { return shadow->mSize; }
static inline ModelBody* BodyOf(const Shadow* shadow) { return shadow->mBody; }
static inline bool* MovedFlagOf(ModelBody* body) { return &body->x185_; }

bool ShadowNeedsDraw(Shadow* shadow, const Mtx34* place, s32 every) {
    bool draw = true;
    const u32 number = u32(shadow) >> 6 & 0xF;
    if (!shadow->mIsNew) {
        bool* moves = MovedFlagOf(BodyOf(shadow));
        if (*moves) {
            *moves = false;
            if (SizeOf(shadow) <= 64 && (gGame.mFrame & 0xF) != number) draw = false;
        } else {
            draw = false;
        }
        for (s32 i = 0; i < 3; i++) {
            Vec3 axis;
            fn_7FC90F54(&axis, i, place);
            if (!draw && Apart(&axis, &shadow->mAxes[i], 0.0001f)) draw = true;
            shadow->mAxes[i] = axis;
        }
        if (every > 1) {
            const u32 phase = (gGame.mFrame + number) % every;
            if (phase != 0) draw = false;
        }
    } else {
        shadow->mIsNew = false;
    }
    return draw;
}
