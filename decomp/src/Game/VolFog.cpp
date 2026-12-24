#include "Game/VolFog.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Material.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Renderer.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiObjects.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/HudSprite.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/Loading.hpp"
#include "Game/MissionTables.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/SoundPool.hpp"
#include "Game/Weather.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"

extern const u32 gVolFogTable[];
extern const GXColor lbl_80093B88;      // white

// What lights the level
extern u32 lbl_800961A8;                // the lights that are on, a bit each

struct VolFogRecord : LevelObject {
    u8 x80_[8];
    s32 mColor[4];                      // +0x88
};
CHECK_OFFSETOF(VolFogRecord, mColor, 0x88);

GXTexObj gFogRimTexture;
GXTexObj gFogPuffTexture;
ImageHeader* gFogRimImage;
u32 gNumVolFogs;
ImageHeader* gFogPuffImage;
bool gFogPuffsLoaded;

void FogPuffInit(FogPuff* puff, const GXColor* color) {
    f32 cosine;
    const f32 angle = 6.2831853f / 4095.0f * s32(Random() & 0xFFF);
    f32 radius = 5.0f + 2.0f / 4095.0f * s32(Random() & 0xFFF);
    const f32 sine = fn_7FC8E518(&cosine, angle);
    puff->mPos.x = cosine * radius;
    puff->mPos.y = sine * radius;
    puff->mPos.z = -200.0f;
    radius = 50.0f + 20.0f / 4095.0f * s32(Random() & 0xFFF);
    puff->mWay.x = cosine * radius;
    puff->mWay.y = sine * radius;
    puff->mWay.z = 5.0f;
    VecSub(&puff->mWay, &puff->mWay, &puff->mPos);
    puff->mLength = fn_7FC90D50(&puff->mWay);
    puff->mDone = 0.0f;
    puff->mAngle = 6.2831853f / 4095.0f * s32(Random() & 0xFFF);
    puff->mWidth = 5.0f + 10.0f / 255.0f * s32(Random() & 0xFF);
    puff->mHeight = puff->mWidth * (1.0f + (0.25f / 255.0f * s32(Random() & 0xFF) - 0.125f));
    puff->mColor = *color;
    puff->mAlpha = 0.0f;
}

bool FogPuffUpdate(FogPuff* puff, f32 alpha) {
    VecAddScaled(&puff->mPos, &puff->mPos, &puff->mWay, 300.0f * gObjectDelta);
    puff->mDone += 300.0f * gObjectDelta;
    if (puff->mDone >= puff->mLength) return false;
    puff->mWidth *= 1.08f;
    puff->mHeight *= 1.08f;
    const f32 part = puff->mDone / puff->mLength;
    if (part < 0.1f)
        puff->mAlpha = 10.0f * part;
    else if (part > 0.75f)
        puff->mAlpha = 4.0f * (part - 0.75f);
    else
        puff->mAlpha = 1.0f;
    puff->mColor.a = 255.0f * puff->mAlpha * alpha;
    return true;
}

void FogPuffsSetUpDraw(GXTexObj* texture) {
    fn_7FD33BDC(lbl_80096200);
    fn_8003785C(0x3C);
    fn_80036468(0, 15, 15, 15, 2);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 1, 4, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0, 0, 255);
    fn_800327D4(0, 1, 4, 0x3C, 0, 0x7D);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(1, 3, 0);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 0, 0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80035284(texture, 0);
}

void FogPuffDraw(const FogPuff* puff) {
    f32 cosine;
    const f32 sine = fn_7FC8E518(&cosine, puff->mAngle);
    fn_800366EC(1, puff->mColor);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    GXPosition3f32(puff->mPos.x + -puff->mWidth * cosine - -puff->mHeight * sine,
                   puff->mPos.y + -puff->mWidth * sine + -puff->mHeight * cosine, puff->mPos.z);
    GXTexCoord2u8(0, 1);
    GXPosition3f32(puff->mPos.x + puff->mWidth * cosine - -puff->mHeight * sine,
                   puff->mPos.y + puff->mWidth * sine + -puff->mHeight * cosine, puff->mPos.z);
    GXTexCoord2u8(1, 1);
    GXPosition3f32(puff->mPos.x + puff->mWidth * cosine - puff->mHeight * sine,
                   puff->mPos.y + puff->mWidth * sine + puff->mHeight * cosine, puff->mPos.z);
    GXTexCoord2u8(1, 0);
    GXPosition3f32(puff->mPos.x + -puff->mWidth * cosine - puff->mHeight * sine,
                   puff->mPos.y + -puff->mWidth * sine + puff->mHeight * cosine, puff->mPos.z);
    GXTexCoord2u8(0, 0);
}

void FogPuffsAdd(FogPuffs* puffs, const GXColor* color) {
    const u16 i = IndexListTake(puffs->mUsed);
    if (i != IndexList::kNone) FogPuffInit(&puffs->mPuffs[i], color);
}

void FogPuffsUpdate(FogPuffs* puffs, f32 alpha) {
    u16 i = IndexListFirst(puffs->mUsed);
    while (i != IndexList::kNone) {
        const u16 next = IndexListNext(puffs->mUsed, i);
        if (!FogPuffUpdate(&puffs->mPuffs[i], alpha)) IndexListGive(puffs->mUsed, i);
        i = next;
    }
}

void FogPuffsDraw(FogPuffs* puffs) {
    FogPuffsSetUpDraw(&gFogPuffTexture);
    for (u16 i = IndexListFirst(puffs->mUsed); i != IndexList::kNone; i = IndexListNext(puffs->mUsed, i))
        FogPuffDraw(&puffs->mPuffs[i]);
}

FogPuffs* FogPuffsInit(FogPuffs* puffs) {
    puffs->mUsed = IndexListNew(FogPuffs::kMostPuffs);
    return puffs;
}

FogPuffs* FogPuffsDelete(FogPuffs* puffs, s16 how) {
    if (puffs) {
        IndexListDelete(puffs->mUsed);
        if (how > 0) MemDelete(puffs);
    }
    return puffs;
}

void FogPuffsLoad() {
    if (gFogPuffsLoaded) return;
    const char* name;
    switch (gGame.mMission) {
    case kMissionIson: name = "sfx/clouds/fluffy02"; break;
    default: name = "sfx/clouds/fluffy01"; break;
    }
    gFogPuffImage = static_cast<ImageHeader*>(fn_7FD59D30(name, 0, 0, 1, 0, nullptr, 0));
    LoadingWait();
    fn_80034C34(&gFogPuffTexture, gFogPuffImage + 1, gFogPuffImage->mWidth, gFogPuffImage->mHeight, 1, 0, 0, 0);
    gFogPuffsLoaded = true;
}

void FogPuffsUnload() {
    if (!gFogPuffsLoaded) return;
    fn_7FD34584(lbl_80096200, &gFogPuffTexture);
    HeapFree(gFogPuffImage);
    gFogPuffsLoaded = false;
}

Mtx34 gFogRimMatrix = {{{0.5f, 0.0f, 0.0f, 0.5f}, {0.0f, -0.5f, 0.0f, 0.5f}, {0.0f, 0.0f, 0.0f, 1.0f}}};

struct NewMove {
    u8 x00_[0x1C];
};
struct NewVolFog : NewMove, NewAi, FogPuffs {
#ifdef __MWERKS__
    virtual ~NewVolFog();
    virtual void Destroy();
#else
    const u32* mFogTable;
#endif
    u8 x1170_[0xD4];

    NewVolFog() {
#ifndef __MWERKS__
        mFogTable = gVolFogTable;
#endif
        SET_TABLE(gVolFogTable + 2);
    }
};
CHECK_SIZEOF(NewVolFog, sizeof(VolFog));

VolFog* VolFogNew() { return reinterpret_cast<VolFog*>(new NewVolFog); }

WObject* VolFogObjectDelete(WObject* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCD0FC);
        WObjectDelete(object, 0);
        if (how > 0) WObjectFree(object);
    }
    return object;
}

static inline f32 Largest(const Vec3* v) { return v->x > v->y ? (v->x > v->z ? v->x : v->z) : (v->y > v->z ? v->y : v->z); }

bool VolFogInit(VolFog* fog, const LevelObject* record) {
    fog->AddKind(0x34);
    fog->AddKind(0x36);
    fn_7FC22824(&fog->mPlace, record);
    fog->Init(fog, record);
    AiMoveInit(fog, fog, record);
    fog->mModel = ModelNew(record->mModel, 0);
    ModelPoseFor(static_cast<WObject*>(fog), fog->mModel);
    ModelSetFlags(fog->mModel, kDrawAlways | kDrawBestDetail, 0);
    const s32* const color = static_cast<const VolFogRecord*>(record)->mColor;
    fog->mColor.r = color[0];
    fog->mColor.g = color[1];
    fog->mColor.b = color[2];
    fog->mColor.a = color[3];
    fog->mStretch = *reinterpret_cast<const Vec3*>(record->x28_);
    ObjectSphere sphere;
    if (ModelLocalSphere(fog->mModel, &sphere))
        VecScale(&fog->mRadii, &fog->mStretch, sphere.mRadius);
    else
        fog->mRadii = fog->mStretch;
    fog->mLargest = Largest(&fog->mRadii);
    for (u32 i = 0; i < VolFog::kNumPictures; i++) {
        fog->mPixels[i] = HeapAlloc(VolFog::kWidth * VolFog::kHeight, 0);
        DCInvalidateRange(reinterpret_cast<u32>(fog->mPixels[i]), VolFog::kWidth * VolFog::kHeight);
        fn_80034C34(&fog->mPictures[i], fog->mPixels[i], VolFog::kWidth, VolFog::kHeight, 1, 0, 0, 0);
    }
    fog->mNextPuff = 0.0f;
    fog->mInside = false;
    fog->mSoundWait = 0.0f;
    return true;
}

static inline void Delete(VolFog* fog) {
    VolFogFace* const face = reinterpret_cast<VolFogFace*>(fog);
    if (face) face->Delete(1);
}

void VolFogDestroy(VolFog* fog) {
    ModelDelete(fog->mModel);
    for (u32 i = 0; i < VolFog::kNumPictures; i++) {
        fn_7FD34584(lbl_80096200, &fog->mPictures[i]);
        HeapFree(fog->mPixels[i]);
    }
    AiMoveDestroy(fog);
    fog->Close();
    Delete(fog);
}

struct VolFogParts {
    u8 x00_[0x1C];
    struct {
        u8 x00_[0x80];
        const u32* mTable;
    } mObject;
};
static inline void ObjectClose(VolFog* fog) {
    VolFogParts* const parts = reinterpret_cast<VolFogParts*>(fog);
    if (&parts->mObject) {
        parts->mObject.mTable = lbl_7FDCD0FC;
        WObjectDelete(reinterpret_cast<WObject*>(&parts->mObject), 0);
    }
}
static inline void PuffsClose(FogPuffs* puffs) {
    if (puffs) IndexListDelete(puffs->mUsed);
}

VolFog* VolFogDelete(VolFog* fog, s16 how) {
    if (fog) {
        fog->mFogTable = gVolFogTable;
        SetTable(fog, 0x9C, gVolFogTable + 2);
        PuffsClose(&fog->mPuffs);
        ObjectClose(fog);
        if (how > 0) WObjectFree(fog);
    }
    return fog;
}

// 1 on the ellipsoid, less in it
static inline f32 Depth(const Vec3* pos, const Vec3* radii) {
    return pos->x * pos->x / (radii->x * radii->x) + pos->y * pos->y / (radii->y * radii->y) +
           pos->z * pos->z / (radii->z * radii->z);
}

static inline bool Holds(const Vec3* pos, const Vec3* radii) { return Depth(pos, radii) <= 1.0f; }

void VolFogUpdate(VolFog* fog) {
    fog->UpdateObject();
    AiMoveUpdate(fog, gObjectDelta);
    PlacementMatrix(&fog->mPlace, &fog->mToWorld);
    fn_7FC9025C(&fog->mFromWorld, &fog->mToWorld);

    f32 strength;
    Vec3 pos;
    Vec3 way;
    VecSub(&way, &fog->mPlace.mPos, &gObjectCamera->mPlace.mPos);
    fn_7FC90D50(&way);
    const f32 ahead = VecDot(&way, &gObjectCamera->mPlace.mAxis.z);
    f32 alpha;
    if (ahead > 0.0) {
        if (ahead < 0.17365f)
            alpha = 1.0f / 0.17365f * ahead;
        else
            alpha = 1.0f;
    } else
        alpha = 0.0f;
    fn_7FC8F9F0(&pos, &fog->mFromWorld, &gObjectCamera->mPlace.mPos);
    const f32 depth = Depth(&pos, &fog->mRadii);
    if (depth >= 0.945f && depth <= 1.35f && 0.0f != alpha) {       // near the surface
        if (depth < 1.0f)
            strength = (depth - 0.945f) / (1.0f - 0.945f);
        else
            strength = 1.0f - (depth - 1.0f) / (1.35f - 1.0f);
        fog->mNextPuff -= gObjectDelta;
        if (fog->mNextPuff <= 0.0f) {
            FogPuffsAdd(&fog->mPuffs, &fog->mColor);
            if (0.0f != strength)
                fog->mNextPuff = FMin(1.0f / (240.0f * strength), 0.1f);
            else
                fog->mNextPuff = 0.1f;
        }
        alpha *= 0.5f + 0.5f * strength;
    } else
        fog->mNextPuff = 0.0f;
    FogPuffsUpdate(&fog->mPuffs, alpha);
}

void VolFogUpdateAsleep(VolFog* fog) { reinterpret_cast<VolFogFace*>(fog)->Update(); }

void VolFogDrawObjects(const Mtx34* fromWorld, const Vec3* pos, const Vec3* radii) {
    fn_800333A4(2);
    fn_800370F8(1, 3, 1);
    KindWalk walk;
    for (ObjectId id = ObjectsFirst(0x35, &walk); id != kNoObject; id = ObjectsNext(&walk)) {
        WObject* const object = ObjectById(id);
        const ObjectSphere* const sphere = object->mTable->GetSphere(object);
        if (!sphere) continue;
        Vec3 nearest;
        VecSub(&nearest, pos, &sphere->mCenter);
        fn_7FC90D50(&nearest);
        VecAddScaled(&nearest, &sphere->mCenter, &nearest, sphere->mRadius);
        fn_7FC8F9F0(&nearest, fromWorld, &nearest);
        if (Depth(&nearest, radii) <= 1.0f) object->mTable->Draw(object, 3);
    }
}

static inline void FullScreenVertices() {
    fn_80033130(0x80, 1, 4);
    GXPosition2s8(-1, -1);
    GXTexCoord2u8(0, 1);
    GXPosition2s8(1, -1);
    GXTexCoord2u8(1, 1);
    GXPosition2s8(1, 1);
    GXTexCoord2u8(1, 0);
    GXPosition2s8(-1, 1);
    GXTexCoord2u8(0, 0);
}

void VolFogFillScreen() {
    Mtx44 m;
    fn_8002FF74(&m, 1.0f, -0.9917012f, -1.0f, 0.99376935f, 0.0f, 1.0f);
    fn_8003761C(&m, 1);
    fn_8003785C(0x3C);
    fn_80036468(0, 15, 15, 15, 8);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 7, 7, 6);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0, 0, 255);
    fn_800327D4(0, 1, 4, 0x3C, 0, 0x7D);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(0, 4, 5, 0);
    fn_800370F8(0, 7, 0);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_80032340(1, 9, 0, 1, 0);
    fn_80032340(1, 13, 1, 0, 0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    FullScreenVertices();
}

static inline void ColorSum(GXColor* out, const GXColor* a, const GXColor* b) {
    const s32 red = a->r + b->r;
    const s32 green = a->g + b->g;
    const s32 blue = a->b + b->b;
    out->r = red > 255 ? 255 : u8(red);
    out->g = green > 255 ? 255 : u8(green);
    out->b = blue > 255 ? 255 : u8(blue);
    out->a = 255;
}

static inline void ColorMix(GXColor* out, const GXColor* a, const GXColor* b, f32 part) {
    out->r = a->r + part * (f32(b->r) - f32(a->r));
    out->g = a->g + part * (f32(b->g) - f32(a->g));
    out->b = a->b + part * (f32(b->b) - f32(a->b));
    out->a = a->a + part * (f32(b->a) - f32(a->a));
}

const Mtx34 kFogHalfScreen = {{{0.5f, 0.0f, 0.503125f, 0.0f}, {0.0f, -0.5f, 0.49583334f, 0.0f}, {0.0f, 0.0f, 1.0f, 0.0f}}};
const Vec3 kFogEnds[6] = {{-1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, -1.0f, 0.0f},
                          {0.0f, 1.0f, 0.0f},  {0.0f, 0.0f, -1.0f}, {0.0f, 0.0f, 1.0f}};

// Without the row for z
static inline void ScreenMatrix(Mtx34* out, const Camera* camera) {
    for (u32 i = 0; i < 4; i++) {
        out->m[0][i] = camera->xa4_.m[0][i];
        out->m[1][i] = camera->xa4_.m[1][i];
        out->m[2][i] = camera->xa4_.m[3][i];
    }
}

void VolFogSetUpDraw(VolFog* fog, const Mtx34* place, const Mtx34* fromWorld, u8 inside) {
    Mtx34 m;
    GXColor first;
    Vec3 toSun;
    Vec3 sun;
    Vec3 side;
    Vec3 pos;
    Vec3 ahead;
    GXColor second;
    f32 value;
    first.a = 255;
    fn_7FC8F9F0(&pos, fromWorld, &gObjectCamera->mPlace.mPos);
    fn_7FC8FBEC(&ahead, fromWorld, &gObjectCamera->mPlace.mAxis.z);
    fn_7FC90D50(&ahead);
    if (inside) {
        sun = lbl_800961A0->mToSun;
        fn_7FC8FBEC(&sun, fromWorld, &sun);
        VecNeg(&toSun, &sun);
        fn_7FC90D50(&toSun);
        const f32 along = VecDot(&toSun, &pos);
        fn_7FC8F7C4(&side, &pos, &toSun);
        const f32 rest = (fog->mRadii.x * fog->mRadii.x) * (toSun.z * (toSun.z * (fog->mRadii.y * fog->mRadii.y)) + toSun.y * (toSun.y * (fog->mRadii.z * fog->mRadii.z)) - side.z * (side.z * (toSun.y * toSun.y)) +
                              toSun.z * side.y * (2.0f * toSun.y * side.z - toSun.z * side.y)) +
                         (fog->mRadii.y * fog->mRadii.y) * (toSun.x * (toSun.x * (fog->mRadii.z * fog->mRadii.z)) - side.z * (side.z * (toSun.x * toSun.x)) +
                              toSun.z * side.x * (2.0f * toSun.x * side.z - toSun.z * side.x)) -
                         (fog->mRadii.z * fog->mRadii.z) * (side.x * (side.x * (toSun.y * toSun.y)) + (side.y * (side.y * (toSun.x * toSun.x)) -
                              side.y * (side.x * (2.0f * toSun.x * toSun.y))));
        value = toSun.x * (toSun.x * (fog->mRadii.z * (fog->mRadii.z * (fog->mRadii.y * fog->mRadii.y)))) +
                           (fog->mRadii.x * fog->mRadii.x) * (toSun.z * (toSun.z * (fog->mRadii.y * fog->mRadii.y)) + toSun.y * (toSun.y * (fog->mRadii.z * fog->mRadii.z)));
        if (rest >= 0.0f && 0.0f != value) {
            // how far the surface is on the way to the sun
            value = (fog->mRadii.z * (fog->mRadii.x * fog->mRadii.y) * fn_7FC8E954(rest) -
                             fog->mRadii.x * fog->mRadii.x * (side.z * (toSun.z * (fog->mRadii.y * fog->mRadii.y)) +
                                                    side.y * (toSun.y * (fog->mRadii.z * fog->mRadii.z))) -
                             side.x * (toSun.x * (fog->mRadii.z * (fog->mRadii.z * (fog->mRadii.y * fog->mRadii.y))))) / value;
            if (0.0f != value) {
                value = along / FAbs(value);
                const f32 facing = VecDot(&lbl_800961A0->mToSun, &gObjectCamera->mPlace.mAxis.z);
                value *= facing < 0.0f ? -1.0f : 1.0f;
                first.a = 255.0f * (1.0f - FClamp(0.5f * (1.0f + value), 0.0f, 1.0f) * FAbs(facing));
            }
        }
    }
    value = pos.x * pos.x / (fog->mRadii.x * fog->mRadii.x) + pos.y * pos.y / (fog->mRadii.y * fog->mRadii.y) +
            pos.z * pos.z / (fog->mRadii.z * fog->mRadii.z);
    Vec3 out;
    fn_7FC90DE4(&out, &pos);
    const f32 edge = FClamp(1.02f * value, 0.95f, 1.0f);
    const f32 facing = FClamp(VecDot(&ahead, &out), 0.0f, 1.0f);
    value = 1.0f - 20.0f * (edge - 0.95f) * facing;
    second.a = fog->mColor.a * value;
    fn_800366EC(2, second);
    fn_80036468(0, 15, 15, 15, 10);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 4, 2, 7);
    fn_8003662C(0, 0, 0, 2, 1, 0);
    ScreenMatrix(&m, gObjectCamera);
    fn_7FC90610(&m, &kFogHalfScreen, &m);
    fn_80036AEC(0, 0, 0, 0);
    fn_800327D4(0, 0, 0, 0, 0, 0x40);
    fn_80037898(&m, 0x40, 0);
    fn_800366EC(1, first);
    fn_80036920(1, 0, 1);
    fn_80036468(1, 10, 0, 3, 15);
    fn_8003656C(1, 0, 0, 0, 1, 0);
    fn_800364E8(1, 7, 0, 4, 7);
    fn_8003662C(1, 0, 0, 0, 1, 0);
    fn_80036AEC(1, 1, 1, 1);
    fn_800327D4(1, 1, 4, 0x3C, 0, 0x7D);
    if (!inside) {
        fn_80036468(2, 15, 15, 15, 0);
        fn_8003656C(2, 0, 0, 0, 1, 0);
        fn_800364E8(2, 7, 4, 0, 7);
        fn_8003662C(2, 0, 0, 0, 1, 0);
        Mtx34 view;
        Vec3 look;
        Vec3 right;
        Vec3 up;
        VecSub(&look, &fog->mPlace.mPos, &gObjectCamera->mPlace.mPos);
        fn_7FC90D50(&look);
        fn_7FC8FC40(&right, &look, &fog->mPlace.mAxis.y);
        fn_7FC90D50(&right);
        fn_7FC8FC40(&up, &right, &look);
        fn_7FC8FD64(&view, &right, 0);
        fn_7FC8FD64(&view, &up, 1);
        fn_7FC8FD64(&view, &look, 2);
        fn_7FC8FD64(&view, &gObjectCamera->mPlace.mPos, 3);
        fn_7FC9025C(&view, &view);
        Vec3 ends[6];
        Vec3 seen[6];
        Vec3 size;
        Mtx34 toView;
        fn_7FC90610(&toView, &view, place);
        size.x = fog->mRadii.x / fog->mStretch.x;
        size.y = fog->mRadii.y / fog->mStretch.y;
        size.z = fog->mRadii.z / fog->mStretch.z;
        for (u32 i = 0; i < 6; i++) VecMul(&ends[i], &kFogEnds[i], &size);
        fn_7FC8FAD4(seen, &toView, ends, 6);
        f32 minX, minY, minZ, maxX, maxY, maxZ;
        minX = minY = minZ = 1e37f;
        maxX = maxY = maxZ = -1e37f;
        for (u32 i = 0; i < 6; i++) {
            if (minX > seen[i].x) minX = seen[i].x;
            if (minY > seen[i].y) minY = seen[i].y;
            if (minZ > seen[i].z) minZ = seen[i].z;
            if (maxX < seen[i].x) maxX = seen[i].x;
            if (maxY < seen[i].y) maxY = seen[i].y;
            if (maxZ < seen[i].z) maxZ = seen[i].z;
        }
        const f32 width = FAbs(maxX - minX);
        const f32 height = FAbs(maxY - minY);
        const f32 length = FAbs(maxZ - minZ);
        const f32 wide = 1.0f + 0.35f * (length / width - 1.0f);
        const f32 high = 1.0f + 0.35f * (length / height - 1.0f);
        Vec3 away;
        VecSub(&away, &gObjectCamera->mPlace.mPos, &fog->mPlace.mPos);
        const f32 apart = fn_7FC90A9C(&away) / fog->mLargest;
        f32 scale;
        if (apart < 5.0f)
            scale = 0.72f + 0.2f * FClamp(1.0f - 0.2f * apart, 0.0f, 1.0f);
        else
            scale = 0.72f;
        gFogRimMatrix.m[0][0] = scale * wide;
        gFogRimMatrix.m[1][1] = scale * high;
        fn_7FC90610(&view, &view, place);
        fn_7FC8FD64(&view, &lbl_7FDCA028, 3);
        fn_80036AEC(2, 2, 2, 255);
        fn_800327D4(2, 0, 1, 0x21, 1, 0x43);
        fn_80037898(&gFogRimMatrix, 0x43, 0);
        fn_80037898(&view, 0x21, 0);
        fn_80032AA4(3);
        fn_80035284(&gFogRimTexture, 2);
        value = lbl_80096180->xac_;
        if (value > 0.0f) {
            GXColor color;
            color.a = 255.0f * (1.0f - value);
            fn_800366EC(3, color);
            fn_80036468(3, 15, 15, 15, 0);
            fn_8003656C(3, 0, 0, 0, 1, 0);
            fn_800364E8(3, 7, 0, 3, 7);
            fn_8003662C(3, 0, 0, 0, 1, 0);
            fn_80036C8C(4);
        } else
            fn_80036C8C(3);
    } else {
        fn_80036C8C(2);
        fn_80032AA4(2);
    }

    GXColor sunColor;
    GXColor ambient = lbl_800961A0->mAmbient;
    GXColor sum;
    Vec3 sunWay;
    fn_7FD2F0E4(1, &sunWay, &sunColor, 1);
    ColorSum(&sum, &ambient, &sunColor);
    ColorMix(&ambient, &ambient, &sum, 0.75f);
    fn_800344AC(0, ambient);
    fn_800344AC(1, ambient);
    fn_80034614(0, fog->mColor);
    fn_80034614(1, fog->mColor);
    fn_7FD2A270();
    fn_7FD2F168();
    fn_800347C8(0, 1, 0, 0, lbl_800961A8, 2, 1);
    fn_800347C8(1, 1, 0, 0, 0x80, 2, 1);
    fn_800347C8(2, 0, 0, 0, 0, 2, 1);
    fn_800347C8(3, 0, 0, 0, 0, 2, 1);
    VecScale(&sun, &lbl_800961A0->x1c_, 1e10f);
    GXLightObj light;
    fn_80034264(&light, sunColor);
    fn_80034164(&light, sun.x, sun.y, sun.z);
    fn_80033F14(&light, 0.0f, 0);
    fn_80034094(&light, 0.0f, 0.0f, 0);
    fn_8003428C(&light, 0x80);
    fn_7FD343FC(lbl_80096200, 7, true);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_8003477C(2);
    fn_80035284(&fog->mPictures[0], 0);
    fn_80035284(ModelGetBody(fog->mModel)->x144_ + 0x50, 1);
}

static inline void DepthSetUpDraw() {
    fn_80036468(0, 15, 15, 15, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 7, 7, 6);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 255, 255, 0);
    fn_800347C8(4, 0, 0, 0, 0, 2, 2);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(0, 4, 5, 0);
    fn_8003477C(1);
    fn_80036C8C(1);
    fn_80032AA4(0);
}

static inline void PlaceStretched(Mtx34* out, const VolFog* fog) {
    fn_7FC8FE48(out, &fog->mStretch);
    fn_7FC90610(out, &fog->mToWorld, out);
}

static inline void DrawForDepth(VolFog* fog, s32 cull) {
    Mtx34 place;
    PlaceStretched(&place, fog);
    fn_800370F8(1, 3, 0);
    fn_800333A4(cull);
    fog->xdc_ = ModelDraw(fog->mModel, 0, &place, 0, 0.0f);
}

static inline void CopyPicture(VolFog* fog, u32 which, bool clear) {
    fn_8003351C(0, 0, VolFog::kWidth, VolFog::kHeight);
    fn_80033620(VolFog::kWidth, VolFog::kHeight, 0x28, 0);
    fn_80033D10(fog->mPixels[which], clear);
    fn_80032D4C();
}

static inline void DrawFogModel(VolFog* fog, const Mtx34* place, u8 inside) {
    VolFogSetUpDraw(fog, place, &fog->mFromWorld, inside);
    fn_800333A4(inside ? 1 : 2);
    fog->xdc_ = ModelDraw(fog->mModel, 0, place, 0, 0.0f);
    fn_80036920(1, 0, 0);
}

void VolFogDraw(VolFog* fog, s32 pass) {
    ObjectSphere sphere;
    Vec3 pos;
    Placement place;
    Mtx44 ortho;
    Vec3 way;
    Mtx44 projection;
    Mtx34 whole;
    sphere.mCenter = fog->mPlace.mPos;
    sphere.mRadius = fog->mLargest;
    if (!CameraSeesSphere(&sphere, gObjectCamera)) return;
    fn_7FC8F9F0(&pos, &fog->mFromWorld, &gObjectCamera->mPlace.mPos);
    const u8 inside = Holds(&pos, &fog->mRadii);
    if (inside != fog->mInside) {
        if (fog->mSoundWait <= 0.0f) {
            VecAddScaled(&place.mPos, &gObjectCamera->mPlace.mPos, &gObjectCamera->mPlace.mAxis.z, 50.0f);
            VecNeg(&place.mAxis.z, &gObjectCamera->mPlace.mAxis.z);
            place.x3c_ = 100.0f;
            fn_7FD4EA9C(0x142, &place, 1, 1, 1);
            fog->mSoundWait = 1.0f;
        }
        fog->mInside = inside;
    }
    if (fog->mSoundWait > 0.0f) fog->mSoundWait -= gObjectDelta;

    switch (pass) {
    case 0: {
        fn_7FD33BDC(lbl_80096200);
        VecSub(&way, &gObjectCamera->mPlace.mPos, &fog->mPlace.mPos);
        const f32 distance = fn_7FC90A9C(&way);
        const f32 nearest = distance - fog->mLargest;
        const f32 farthest = distance + fog->mLargest;
        f32 nearZ, farZ;
        if (!inside) {
            nearZ = nearest;
            farZ = farthest;
            if (nearZ < gObjectCamera->mNear) {
                farZ += gObjectCamera->mNear - nearZ;
                nearZ = gObjectCamera->mNear;
            }
        } else {
            nearZ = gObjectCamera->mNear;
            farZ = gObjectCamera->mFar;
        }
        MTXPerspective(&projection, gObjectCamera->mFovY, gObjectCamera->mAspect, nearZ, farZ);
        fn_8003761C(&projection, 0);
        fn_800371B0(0, 0);
        fn_80037A9C(0.0f, 0.0f, 320.0f, 240.0f, 0.0f, 1.0f);
        fn_80037AC0(0, 0, VolFog::kWidth, VolFog::kHeight);
        DepthSetUpDraw();
        fn_80036CC0(2, nearest, farthest, nearZ, farZ, lbl_80093B88);
        if (!inside) {
            VolFogDrawObjects(&fog->mFromWorld, &fog->mPlace.mPos, &fog->mRadii);
            CopyPicture(fog, 0, false);
            DrawForDepth(fog, 2);
            CopyPicture(fog, 1, false);
            fn_80036CC0(0, 0.0f, 1.0f, nearZ, farZ, lbl_80093B88);
            fn_7FD34560(lbl_80096200, &fog->mPictures[0]);
            fn_80035284(&fog->mPictures[0], 0);
            VolFogFillScreen();
            fn_8003761C(&projection, 0);
            DepthSetUpDraw();
            fn_80036CC0(2, nearest, farthest, nearZ, farZ, lbl_80093B88);
        } else {
            DrawForDepth(fog, 2);
            CopyPicture(fog, 1, true);
            VolFogDrawObjects(&fog->mFromWorld, &fog->mPlace.mPos, &fog->mRadii);
        }
        DrawForDepth(fog, 1);
        fn_80036CC0(0, 0.0f, 1.0f, nearZ, farZ, lbl_80093B88);
        fn_7FD34560(lbl_80096200, &fog->mPictures[1]);
        fn_80035284(&fog->mPictures[1], 0);
        fn_8002FF74(&ortho, 1.0f, -0.9917012f, -1.0f, 0.99376935f, 0.0f, 1.0f);
        fn_8003761C(&ortho, 1);
        fn_8003785C(0x3C);
        fn_80036468(0, 15, 15, 15, 8);
        fn_8003656C(0, 0, 0, 0, 1, 0);
        fn_80036AEC(0, 0, 0, 255);
        fn_800327D4(0, 1, 4, 0x3C, 0, 0x7D);
        fn_80036A18(7, 0, 0, 7, 0);
        fn_80036F74(3, 4, 5, 0);
        fn_800370F8(0, 7, 0);
        fn_800333A4(0);
        fn_8003477C(0);
        fn_80036C8C(1);
        fn_80032AA4(1);
        fn_800322F4();
        fn_80031E54(9, 1);
        fn_80031E54(13, 1);
        fn_80032340(1, 9, 0, 1, 0);
        fn_80032340(1, 13, 1, 0, 0);
        FullScreenVertices();
        fn_800370F8(1, 3, 1);
        CopyPicture(fog, 0, true);
        fn_7FD34560(lbl_80096200, &fog->mPictures[0]);
        break;
    }
    case 1:
        fn_7FD33BDC(lbl_80096200);
        PlaceStretched(&whole, fog);
        if (lbl_80095DC8->InCockpit()) {
            if (inside) {
                fn_7FD34424(lbl_80096200, -3.0f);
                fn_800370F8(1, 3, 0);
            } else
                fn_800370F8(1, 3, 0);
            DrawFogModel(fog, &whole, inside);
            if (!inside) fn_7FD34424(lbl_80096200, -3.0f);
            FogPuffsDraw(&fog->mPuffs);
            fn_7FD34510(lbl_80096200);
        } else {
            if (inside)
                fn_800370F8(0, 3, 0);
            else
                fn_800370F8(1, 3, 0);
            DrawFogModel(fog, &whole, inside);
            FogPuffsDraw(&fog->mPuffs);
        }
        break;
    }
    MissionFogOn(1.0f);
}

bool VolFogLoad() {
    if (gNumVolFogs++ == 0) {
        FogPuffsLoad();
        const char* name;
        switch (gGame.mMission) {
        case kMissionIson: name = "sfx/clouds/rim02"; break;
        default: name = "sfx/clouds/rim01"; break;
        }
        gFogRimImage = static_cast<ImageHeader*>(fn_7FD59D30(name, 0, 0, 1, 0, nullptr, 0));
        LoadingWait();
        fn_80034C34(&gFogRimTexture, gFogRimImage + 1, gFogRimImage->mWidth, gFogRimImage->mHeight, 1, 0, 0, 0);
    }
    return true;
}

void VolFogUnload() {
    if (--gNumVolFogs == 0) {
        FogPuffsUnload();
        fn_7FD34584(lbl_80096200, &gFogRimTexture);
        HeapFree(gFogRimImage);
    }
}

void VolFogReset() { gNumVolFogs = 0; }

void fn_7FC89838() {}

// The table of the object part leads here: the compiler's steps from that part to the whole.
static inline VolFog* Whole(WObject* object) {
    return reinterpret_cast<VolFog*>(reinterpret_cast<u8*>(object) - 0x1C);
}

void fn_7FC8983C(WObject* object, s32 pass) { VolFogDraw(Whole(object), pass); }
void fn_7FC89844(WObject* object) { VolFogUpdateAsleep(Whole(object)); }
WObject* fn_7FC8984C(WObject* object, s16 how) { return reinterpret_cast<WObject*>(VolFogDelete(Whole(object), how)); }
void fn_7FC89854(WObject* object) { VolFogUpdate(Whole(object)); }
void fn_7FC8985C(WObject* object) { VolFogDestroy(Whole(object)); }
