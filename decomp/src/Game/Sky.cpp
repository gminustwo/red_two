#include "Game/Sky.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Craft.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/MissionTables.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/SpeedLines.hpp"
#include "Game/Tunnel.hpp"
#include "Game/Weather.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"

extern const u32 lbl_7FDCDF70[];    // the table of virtual functions
extern u32 lbl_80096114;            // the lights of the level, a guess


enum { kSkyHangar = 19, kSkyHangar2 = 21 };         // levels where the sky turns too

struct SkyLayerHeight {
    f32 mLow;
    f32 mRange;
};

#ifndef __MWERKS__              // operator new is MemNew, which may return null
void* operator new(unsigned long size) { return MemNew(size); }
#endif

GXLightObj gSkyLight;
ObjectId gSkyId;
f32 gSkyTime;
Vec3 gSkyDown = {0.0f, 0.0f, 0.0f};
GXColor gSkyLightColor = {255, 255, 255, 255};
GXColor gSkyCloudColor = {255, 255, 255, 255};
GXColor gSkyCloudAmbient = {255, 255, 255, 30};

const f32 kSkyFarCloudSpeeds[3] = {0.63f, 0.41f, 0.24f};
const SkyLayerHeight kSkyLayerHeights[SkyClouds::kMostLayers] = {
    {900.0f, 300.0f}, {-1200.0f, 300.0f}, {-1700.0f, 300.0f}, {-1200.0f, 400.0f}};
const f32 kSkyHorizonSpeeds[SkyClouds::kNumHorizons] = {0.63f, 0.41f, 0.24f};
const u8 kSkyLayerFar[SkyClouds::kMostLayers] = {1, 1, 1, 0};       // drawn behind everything but the first layer
const u8 kSkyLayerFixed[SkyClouds::kMostLayers] = {0, 0, 0, 1};     // doesn't move with the camera

const f32 kSkyTop = 1500.0f;         // meters; what goes up or down with the camera comes to its other end there

// What is drawn until EndFar is behind everything else.
static inline void BeginFar(f32 part) { fn_7FD34424(lbl_80096200, part * -gObjectCamera->mFar); }
static inline void EndFar() { fn_7FD34510(lbl_80096200); }

static inline void DrawModel(const u32& model, const Mtx34* place) {
    ModelDraw(model, 0, place, 0, 0.0f);
    ModelDraw(model, 1, place, 0, 0.0f);
}

void SkySpriteDraw(HudSprite* sprite, const Vec3* pos, f32 width, f32 height) {
    Mtx34 m;
    Mtx34 axes;
    Vec3 up;
    Vec3 y;
    Vec3 z;
    Vec3 x;
    Vec3 at;
    fn_7FC8FBEC(&at, &gObjectCamera->mWorld, pos);
    fn_7FC90F54(&up, 1, &gObjectCamera->mWorld);
    VecNeg(&z, &at);
    const f32 distance = fn_7FC90D50(&z);
    const f32 scale = distance / gObjectCamera->xa4_.m[1][1] * (f32(sprite->mImage->mHeight) / f32(gGame.mHeight));
    fn_7FC8FC40(&x, &up, &z);
    fn_7FC90D50(&x);
    fn_7FC8FC40(&y, &z, &x);
    fn_7FC8FDE4(&axes, &x, &y, &z, &at);
    fn_7FC8FE8C(&m, width * scale, height * scale, 1.0f);
    fn_7FC90610(&m, &axes, &m);
    fn_800366EC(1, sprite->mColor);
    fn_8003785C(0);
    fn_8003777C(&m, 0);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    GXPosition3f32(-0.5f, 0.5f, 0.0f);
    GXTexCoord2u8(0, 0);
    GXPosition3f32(0.5f, 0.5f, 0.0f);
    GXTexCoord2u8(1, 0);
    GXPosition3f32(0.5f, -0.5f, 0.0f);
    GXTexCoord2u8(1, 1);
    GXPosition3f32(-0.5f, -0.5f, 0.0f);
    GXTexCoord2u8(0, 1);
}

static inline void DrawFogSquare(const SkyFog* fog, f32 repeats) {
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    GXPosition3f32(-0.5f, 0.0f, -0.5f);
    GXTexCoord2f32(fog->mU, fog->mV);
    GXPosition3f32(0.5f, 0.0f, -0.5f);
    GXTexCoord2f32(repeats + fog->mU, fog->mV);
    GXPosition3f32(0.5f, 0.0f, 0.5f);
    GXTexCoord2f32(repeats + fog->mU, repeats + fog->mV);
    GXPosition3f32(-0.5f, 0.0f, 0.5f);
    GXTexCoord2f32(fog->mU, repeats + fog->mV);
}

void SkyFogDraw(SkyFog* fog, HudSprite* upper) {
    fog->mU += 0.04f * (gObjectCamera->mPlace.mAxis.z.x * gGame.mDelta);
    fog->mV += 0.04f * (gObjectCamera->mPlace.mAxis.z.z * gGame.mDelta);
    fog->mU = fn_7FC8E90C(fog->mU, 20.0f);
    fog->mV = fn_7FC8E90C(fog->mV, 20.0f);
    fn_7FC6929C(&fog->mSprite);
    fn_800370F8(1, 3, 0);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 4, 0);
    GXColor color;
    color.r = color.g = color.b = 255;
    color.a = u8(180.0f * (1.0f - lbl_80096180->xac_));
    fn_800366EC(1, color);
    f32 y;
    switch (gGame.mMission) {
        case kMissionPrefsbelt:
            y = 3356.0f - 1.01f * fn_7FD33C50(lbl_80096200)->y;
            break;
        case kMissionBespin:
            switch (gGame.mMissionPart) {
                case 0: y = -7280.0f - 3.24f * fn_7FD33C50(lbl_80096200)->y; break;
                case 1: y = 5270.0f - 1.01f * fn_7FD33C50(lbl_80096200)->y; break;
            }
            break;
    }
    Mtx34 m;
    fn_7FC8FE8C(&m, 100000.0f, 1.0f, 100000.0f);
    fn_7FC907F8(&m, 0.0f, y, 0.0f);
    fn_7FC90610(&m, fn_7FD33C40(lbl_80096200), &m);
    fn_8003785C(0);
    fn_8003777C(&m, 0);
    // The second stage takes the image's alpha from another channel.
    fn_80036920(0, 0, 2);
    fn_80036920(1, 0, 1);
    fn_7FC8FF44(&m, 0.5f + 0.5f * fog->mU, 0.4f + 0.4f * fog->mV, 0.0f);
    fn_80037898(&m, 30, 1);
    fn_80032AA4(2);
    fn_800327D4(1, 1, 4, 30, 0, 125);
    fn_80036C8C(2);
    fn_80036AEC(1, 1, 0, 255);
    fn_80036468(1, 0, 8, 9, 15);
    fn_8003656C(1, 0, 0, 0, 1, 0);
    fn_800364E8(1, 7, 1, 4, 0);
    fn_8003662C(1, 0, 0, 0, 1, 0);
    GXColor fogColor = {0x93, 0x92, 0x92, 0xFF};
    if (gGame.mMission == kMissionPrefsbelt) {
        fn_80036CC0(5, fog->mStart, fog->mEnd, gObjectCamera->mNear, gObjectCamera->mFar, fogColor);
    } else {
        fn_80036CC0(5, fog->mStart, fog->mEnd, gObjectCamera->mNear, gObjectCamera->mFar, lbl_80096180->mNow.mLowColor);
    }
    DrawFogSquare(fog, 6.0f);
    if (upper) {
        fn_7FC8FE8C(&m, 100000.0f, 1.0f, 100000.0f);
        fn_7FC907F8(&m, 0.0f, 8600.0f - 5.1f * fn_7FD33C50(lbl_80096200)->y, 0.0f);
        fn_7FC90610(&m, fn_7FD33C40(lbl_80096200), &m);
        fn_8003777C(&m, 0);
        fn_80035284(&upper->mTexture, 0);
        fn_80036CC0(5, 7000.0f, 20000.0f, gObjectCamera->mNear, gObjectCamera->mFar, lbl_80096180->mNow.mHighColor);
        DrawFogSquare(fog, 4.0f);
    }
    MissionFogOff();
    fn_80036920(0, 0, 0);
    fn_80036920(1, 0, 0);
}


void SkyCloudDraw(HudSprite* sprite, const Vec3* pos, f32 width, f32 length) {
    enum { kSquares = 8 };
    fn_800366EC(1, sprite->mColor);
    Vec3 at;
    at.x = pos->x - 0.5f * width;
    at.y = pos->y;
    at.z = pos->z - 0.5f * length;
    const f32 stepX = width / 7.0f;
    const f32 stepZ = length / 7.0f;
    fn_80037BB4(0);
    fn_80033130(0x80, 0, kSquares * kSquares * 4);
    f32 x = 0.0f;
    for (u8 i = 0; i < kSquares; i++) {
        f32 z = 0.0f;
        for (u8 j = 0; j < kSquares; j++) {
            GXPosition3f32(at.x + x, at.y, at.z + z);
            GXTexCoord2u8(i, j);
            GXPosition3f32(stepX + (at.x + x), at.y, at.z + z);
            GXTexCoord2u8(i + 1, j);
            GXPosition3f32(stepX + (at.x + x), at.y, stepZ + (at.z + z));
            GXTexCoord2u8(i + 1, j + 1);
            GXPosition3f32(at.x + x, at.y, stepZ + (at.z + z));
            GXTexCoord2u8(i, j + 1);
            z += stepZ;
        }
        x += stepX;
    }
}

WObject* SkyDelete(WObject* sky, s16 how) {
    if (sky) {
        SetTable(sky, 0x80, lbl_7FDCDF70);
        WObjectDelete(sky, 0);
        if (how > 0) WObjectFree(sky);
    }
    return sky;
}

// Making and deleting it

static inline void DeleteClouds(SkyClouds* clouds) {
    if (clouds) {
        SkyCloudsDelete(clouds, 0);
        MemDelete(clouds);
    }
}

void SkyDestroy(Sky* sky) {
    switch (gGame.mMission) {
        case kMissionTatooine:
            if (sky->mTatooine.mMesh) fn_7FD32484(sky->mTatooine.mMesh);
            DeleteClouds(sky->mTatooine.mClouds);
            break;
        case kMissionDs1:
        case kMission16:
            fn_7FC99A08(sky->mSpace.mRimPose, 1);
            fn_7FC99A08(sky->mSpace.mPlanetPose, 1);
            ModelDelete(sky->mSpace.mRim);
            ModelDelete(sky->mSpace.mStars);
            ModelDelete(sky->mSpace.mPlanet);
            break;
        case kMissionIson:
            ModelDelete(sky->mIson.mNebula);
            break;
        case kMissionHoth:
            DeleteClouds(sky->mTatooine.mClouds);
            break;
        case kMissionMaw:
            ModelDelete(sky->mMaw.mAsteroids[0]);
            ModelDelete(sky->mMaw.mAsteroids[1]);
            ModelDelete(sky->mMaw.mPlanet);
            ModelDelete(sky->mMaw.mHoleOuter);
            ModelDelete(sky->mMaw.mHoleInner);
            break;
        case kMissionRazor:
            ModelDelete(sky->mRazor.mPlanet);
            SkyMoonDelete(sky->mRazor.mMoon, 1);
            break;
        case kMissionKothlis:
            DeleteClouds(sky->mKothlis.mClouds);
            ModelDelete(sky->mKothlis.mFarClouds);
            break;
        case kMissionPrefsbelt:
            if (gGame.mMissionPart == 0) {
                ModelDelete(sky->mPrefsbelt.mModels[0]);
            } else if (gGame.mMissionPart == 1) {
                for (s32 i = 0; i < 3; i++) ModelDelete(sky->mPrefsbelt.mModels[i]);
                SkyCloudsDelete(sky->mPrefsbelt.mClouds, 1);
            }
            break;
        case kMissionBespin:
            SkyCloudsDelete(sky->mBespin.mClouds, 1);
            if (gGame.mMissionPart == 0) ModelDelete(sky->mBespin.mCity);
            break;
        case kMissionEndor:
            ModelDelete(sky->mEndor.mMoon);
            ModelDelete(sky->mEndor.mMoonSky);
            ModelDelete(sky->mEndor.mStars);
            ModelDelete(sky->mEndor.mDeathStar);
            ModelDelete(sky->mEndor.mSun);
            ModelDelete(sky->mEndor.mRebels);
            break;
        case kMissionAsteroids:
            ModelDelete(sky->mAsteroids.mFields[0]);
            ModelDelete(sky->mAsteroids.mFields[1]);
            break;
        case kMission17:
            fn_7FC99A08(sky->mYavin.mPose, 1);
            ModelDelete(sky->mYavin.mYavin);
            ModelDelete(sky->mYavin.mCrown);
            DeleteClouds(sky->mYavin.mClouds);
            break;
    }
    ModelDelete(sky->mModel);
    WObject* const it = sky;
    if (it) it->mTable->Delete(it, 1);
}

#define NEW_MODEL(model, name, flags)  \
    (model) = ModelNew(name, 0);       \
    ModelSetFlags(model, flags, 0);    \
    ModelPoseFor(sky, model)
#define NEW_POSE(pose, model, name)                                                 \
    (pose) = reinterpret_cast<u32*>(new BonePose(sky, model));                      \
    fn_7FC99A74(pose, static_cast<const ModelAnim*>(LevelFindAnimation(name, nullptr)))
#define NEW_CLOUDS(clouds, horizons, sun)                             \
    (clouds) = static_cast<SkyClouds*>(MemNew(sizeof(SkyClouds)));    \
    SkyCloudsInit(clouds, sky, horizons, sun)

bool SkyInit(Sky* sky) {
    char name[64];
    WObjectAddKind(sky, 3);
    PlacementReset(&sky->mPlace);
    sky->mPlace.mScale = 10.0f;
    fn_80051498(name, "sky%02d", gGame.mMission);
    sky->mModel = ModelNew(name, 0);
    ModelPoseFor(sky, sky->mModel);
    ModelSetFlags(sky->mModel, 0x10080, 0);
    sky->xdc_ = true;
    VecZero(&sky->mOffset);
    gSkySunPos.x = 0.8f;
    gSkySunPos.y = 0.2f;
    gSkySunPos.z = 0.55f;
    gSkyTime = 0.0f;
    sky->mTurbulence = false;
    sky->mNextGust = 0.0f;
    sky->mTurnSpeed = 0.0f;
    VecZero(&sky->mAxis);
    GlideStart(&sky->mSpeedGlide, 0.0f, 0.0f, 0.0f, kGlideLinear, nullptr);
    TurnStartAtSpeed(&sky->mAxisTurn, &lbl_7FDCA04C, &lbl_7FDCA04C, 150.0f);
    PlacementReset(&sky->mTurned);
    VecScale(&gSkyDown, &lbl_7FDCA040, -1.0f);
    sky->mOnlyModel = false;
    switch (gGame.mMission) {
        case kMissionTatooine:
            NEW_CLOUDS(sky->mTatooine.mClouds, gGame.mMissionPart != 2, true);
            if (gGame.mMissionPart == 1 || gGame.mMissionPart == 0)
                sky->mTatooine.mMesh = fn_7FD32384(VertexMesh::kWall, 0, nullptr, 0, nullptr, 0);
            else
                sky->mTatooine.mMesh = nullptr;
            break;
        case kMissionDs1:
        case kMission16:
            NEW_MODEL(sky->mSpace.mPlanet, "sky01_pl", 0x10080);
            NEW_MODEL(sky->mSpace.mStars, "sky01_st", 0x10080);
            NEW_MODEL(sky->mSpace.mRim, "sky01_rm", 0x10080);
            NEW_POSE(sky->mSpace.mPlanetPose, sky->mSpace.mPlanet, "sky01_pl");
            NEW_POSE(sky->mSpace.mRimPose, sky->mSpace.mRim, "sky01_rm");
            sky->mSpace.mPlanetTime = 0.0f;
            sky->mSpace.mRimTime = gGame.mMissionPart == 0 ? 0.0f : gGame.mMissionPart == 1 ? 180.0f : 300.0f;
            sky->mSpace.mWay = 0.0f;
            break;
        case kMissionIson:
            NEW_MODEL(sky->mIson.mNebula, "sky02_nb", 0x10080);
            break;
        case kMissionHoth:
            sky->mOffset.y = -4.0f;
            NEW_CLOUDS(sky->mTatooine.mClouds, true, true);
            break;
        case kMissionMaw:
            NEW_MODEL(sky->mMaw.mAsteroids[0], "sky04_as1", 0x10080);
            NEW_MODEL(sky->mMaw.mAsteroids[1], "sky04_as2", 0x10080);
            if (gGame.mMissionPart == 0) {
                NEW_MODEL(sky->mMaw.mPlanet, "gfxSkyMawPlanet", 0x10080);
                NEW_MODEL(sky->mMaw.mHoleOuter, "gfxSkyMawHoleOuter", 0x10080);
                NEW_MODEL(sky->mMaw.mHoleInner, "gfxSkyMawHoleInner", 0x10080);
            } else {
                NEW_MODEL(sky->mMaw.mPlanet, "gfxSkyMaw2Atmosphere", 0x10080);
                NEW_MODEL(sky->mMaw.mHoleOuter, "gfxSkyMaw2HoleOuter", 0x10080);
                NEW_MODEL(sky->mMaw.mHoleInner, "gfxSkyMaw2HoleInner", 0x10080);
            }
            sky->mMaw.mHoleTilt = -15.0f;
            sky->mMaw.mHoleAngle = 0.0f;
            sky->mMaw.mHoleDistance = -140.0f;
            sky->mMaw.mHoleHeight = 31.0f;
            sky->mMaw.mHoleSide = 180.0f;
            break;
        case kMissionRazor:
            NEW_MODEL(sky->mRazor.mPlanet, "sky05_pl", 0x10080);
            sky->mRazor.mMoon = static_cast<SkyMoon*>(MemNew(sizeof(SkyMoon)));
            SkyMoonInit(sky->mRazor.mMoon);
            break;
        case kMissionKothlis:
            NEW_CLOUDS(sky->mKothlis.mClouds, false, true);
            NEW_MODEL(sky->mKothlis.mFarClouds, "xptSkyKothlisSurfaceCloudsMd", 0x10080);
            sky->mKothlis.mAngle = 0.0f;
            break;
        case kMissionPrefsbelt:
            switch (gGame.mMissionPart) {
                case 0:
                    NEW_MODEL(sky->mPrefsbelt.mModels[0], "gfxSkyPrefsbeltAtmosphere", 0x10080);
                    break;
                case 1:
                    for (s32 i = 0; i < 3; i++) {
                        NEW_MODEL(sky->mPrefsbelt.mModels[i], i == 0   ? "xptSkyPrefbeltDayCloudsOut"
                                                              : i == 1 ? "xptSkyPrefbeltDayCloudsMdl"
                                                                       : "xptSkyPrefbeltDayCloudsInr", 0x10080);
                        sky->mPrefsbelt.mAngles[i] = 0.0f;
                    }
                    NEW_CLOUDS(sky->mPrefsbelt.mClouds, false, false);
                    break;
            }
            break;
        case kMissionBespin:
            ModelSetFlags(sky->mModel, 0x100, 0);
            NEW_CLOUDS(sky->mBespin.mClouds, true, true);
            if (gGame.mMissionPart == 0) {
                NEW_MODEL(sky->mBespin.mCity, "gfxSkyBespinCityVista", 0x10080);
            }
            break;
        case kMissionEndor:
            NEW_MODEL(sky->mEndor.mMoon, "sky09_pl", 0x10080);
            NEW_MODEL(sky->mEndor.mMoonSky, "xptSkyEndorSky", 0x10080);
            NEW_MODEL(sky->mEndor.mStars, "sky09_st", 0x10080);
            NEW_MODEL(sky->mEndor.mDeathStar, "sky09_ds", 0x10080);
            NEW_MODEL(sky->mEndor.mSun, "xptSkyEndorSun", 0x10080);
            NEW_MODEL(sky->mEndor.mRebels, "xptSkyEndorRebels", 0x10080);
            if (gGame.mMission == kMissionEndor) {
                sky->mEndor.mMoonHeight = -60.6f;
                sky->mEndor.mStarsHeight = -45.1f;
                sky->mEndor.mStretch = 0.45f;
                sky->mEndor.mFollow = 0.98f;
                sky->mEndor.mSkyAngle = 0.0f;
                sky->mEndor.mTilt = 0.0f;
                sky->mEndor.mTurn = 0.0f;
            } else {
                sky->mEndor.mMoonHeight = 60.6f;
                sky->mEndor.mStarsHeight = -45.1f;
                sky->mEndor.mStretch = 0.45f;
                sky->mEndor.mFollow = 0.98f;
                sky->mEndor.mSkyAngle = 0.0f;
                sky->mEndor.mTilt = 180.0f;
                sky->mEndor.mTurn = 0.0f;
            }
            break;
        case kMissionEscape:
            sky->mTurbulence = true;
            GlideStart(&sky->mSpeedGlide, sky->mSpeedGlide.GetValue(), 0.0f, 0.0f, kGlideLinear, nullptr);
            TurnStart(&sky->mAxisTurn, sky->mAxisTurn.GetValue(), &lbl_7FDCA040, 0.0f, kGlideSquares);
            sky->mAxis = lbl_7FDCA040;
            sky->mTurnSpeed = 0.0f;
            sky->mNextGust = 5.0f;
            break;
        case kMissionAsteroids:
            NEW_MODEL(sky->mAsteroids.mFields[0], "gfxSkyAsteroidfieldField01", 0x10080);
            NEW_MODEL(sky->mAsteroids.mFields[1], "gfxSkyAsteroidfieldField02", 0x10080);
            break;
        case kMission17:
            NEW_MODEL(sky->mYavin.mYavin, "gfxSkyYavinSurfaceYavin", 0x30080);
            NEW_MODEL(sky->mYavin.mCrown, "gfxSkyYavinSurfaceCrown", 0x30080);
            NEW_CLOUDS(sky->mYavin.mClouds, true, true);
            sky->mYavin.mTilt = -42.0f;
            sky->mYavin.mTurn = 32.0f;
            sky->mYavin.mTime = 0.0f;
            NEW_POSE(sky->mYavin.mPose, sky->mYavin.mYavin, "gfxSkyYavinSurfaceYavin");
            break;
    }
    return true;
}

struct NewSky : NewObject {
    TABLE(NewSky)
    u8 xe0_[0x140];

    NewSky() { SET_TABLE(lbl_7FDCDF70); }
};
CHECK_SIZEOF(NewSky, sizeof(Sky));

static inline Sky* SkyNew() {
    char name[64];
    gObjectPriority = 15;
    fn_80051498(name, "sky%02d", gGame.mMission);
    if (!PackageExists(name)) return nullptr;
    NewSky* const sky = new NewSky;
    SkyInit(reinterpret_cast<Sky*>(sky));
    return reinterpret_cast<Sky*>(sky);
}

static inline ObjectId GetId(const WObject* object) { return object->mId; }

void SkyOpen() {
    WObject* const sky = SkyNew();
    gSkyId = sky ? GetId(sky) : kNoObject;
}

void SkyTurn(Sky* sky) {
    if (!sky->mTurbulence || gGame.mInScene) return;
    sky->mNextGust -= gObjectDelta;
    if (sky->mNextGust <= 0.0f) {
        Placement gust;
        PlacementSet(&gust, nullptr, RandomFloatAround(360.0f), RandomFloatAround(360.0f), RandomFloatAround(360.0f));
        const f32 seconds = RandomFloatRange(2.0f, 5.0f);
        f32 speed = RandomFloatRange(10.0f, 60.0f);
        if (0.0f != sky->mTurnSpeed && RandomFloat() < 0.6f) speed = 0.0f;
        GlideStart(&sky->mSpeedGlide, sky->mSpeedGlide.GetValue(), speed, seconds, kGlideLinear, nullptr);
        TurnStart(&sky->mAxisTurn, sky->mAxisTurn.GetValue(), &gust.mAxis.z, seconds, kGlideSquares);
        if (0.0f == seconds) {
            sky->mAxis = gust.mAxis.z;
            sky->mTurnSpeed = speed;
        }
        sky->mNextGust = seconds + RandomFloatUpTo(2.0f);
    }
    GlideUpdate(&sky->mSpeedGlide, gObjectDelta);
    TurnUpdate(&sky->mAxisTurn, gObjectDelta);
    sky->mTurnSpeed = sky->mSpeedGlide.mValue;
    sky->mAxis = sky->mAxisTurn.mValue;

    Mtx34 m;
    Vec4 rotation;
    Vec4 turn;
    PlacementMatrix(&sky->mTurned, &m);
    fn_7FC8F184(&rotation, &m);
    fn_7FC8EAD4(&turn, &sky->mAxis, sky->mTurnSpeed * gObjectDelta);
    fn_7FC8EE7C(&rotation, &rotation, &turn);
    fn_7FC8F304(&m, &rotation);
    PlacementSetAxes(&sky->mTurned, &m);

    // The lines rush past the craft, and to the side as it turns.
    Vec3 way;
    VecScale(&way, &gCraftManager.mCraft->mPlace.mAxis.z, -1.0f);
    Vec3 axis;
    fn_7FC8E9E0(&axis, &sky->mAxis, &rotation);
    const f32 along = FAbs(VecDot(&axis, &gCraftManager.mCraft->mPlace.mAxis.z));
    if (!fn_7FC8F99C(1.0f - along, 0.0f, 0.000001f)) {
        Vec3 side;
        fn_7FC8FC40(&side, &axis, &gCraftManager.mCraft->mPlace.mAxis.z);
        VecAddScaled(&way, &way, &side, 4.0f * (sky->mTurnSpeed / 60.0f * (1.0f - along)));
    }
    fn_7FC90F94(&way, &way, &gCraftManager.mCraft->mPlace.mAxis.x, 90.0f);
    fn_7FC90D50(&way);
    SpeedLinesSetDir(&way);
    PlacementSquare(&sky->mTurned);
    VecScale(&gSkyDown, &sky->mTurned.mAxis.y, -1.0f);
}

static inline f32 Part(f32 x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }

void SkyUpdate(Sky* sky) {
    if (sky->mTurbulence) SkyTurn(sky);
    switch (gGame.mMission) {
        case kMissionTatooine:
            SkyCloudsUpdate(sky->mTatooine.mClouds, gSkyTime, gObjectDelta);
            break;
        case kMissionDs1:
        case kMission16:
            sky->mSpace.mPlanetTime += 0.0015151515f * gObjectDelta;
            sky->mSpace.mPlanetTime = fn_7FC8E90C(sky->mSpace.mPlanetTime, 1.0f);
            fn_7FC99AC0(sky->mSpace.mPlanetPose, 0, sky->mSpace.mPlanetTime);
            fn_7FC99AE8(sky->mSpace.mPlanetPose);
            ModelPoseFor(sky, sky->mSpace.mPlanet);
            sky->mSpace.mRimTime += gObjectDelta;
            fn_7FC99AC0(sky->mSpace.mRimPose, 0, Part(0.5f + sky->mSpace.mRimTime / 300.0f));
            fn_7FC99AE8(sky->mSpace.mRimPose);
            ModelPoseFor(sky, sky->mSpace.mRim);
            if ((sky->mSpace.mWay += gObjectDelta / 240.0f) > 1.0f) sky->mSpace.mWay = 1.0f;
            break;
        case kMissionHoth:
            SkyCloudsUpdate(sky->mTatooine.mClouds, gSkyTime, gObjectDelta);
            break;
        case kMissionMaw:
            sky->mMaw.mHoleAngle = fn_7FC8E90C(sky->mMaw.mHoleAngle + 2.0f * gObjectDelta, 1440.0f);
            break;
        case kMissionKothlis:
            sky->mKothlis.mAngle = fn_7FC8E90C(sky->mKothlis.mAngle + 0.41f * gObjectDelta, 360.0f);
            SkyCloudsUpdate(sky->mKothlis.mClouds, gSkyTime, gObjectDelta);
            break;
        case kMissionPrefsbelt:
            if (gGame.mMissionPart == 1) {
                for (s32 i = 0; i < 3; i++) {
                    sky->mPrefsbelt.mAngles[i] =
                        fn_7FC8E90C(sky->mPrefsbelt.mAngles[i] + gObjectDelta * kSkyFarCloudSpeeds[i], 360.0f);
                }
                SkyCloudsUpdate(sky->mPrefsbelt.mClouds, gSkyTime, gObjectDelta);
            }
            break;
        case kMissionBespin:
            SkyCloudsUpdate(sky->mBespin.mClouds, gSkyTime, gObjectDelta);
            break;
        case kMissionEndor:
            sky->mEndor.mSkyAngle = fn_7FC8E90C(sky->mEndor.mSkyAngle + -0.25f * gObjectDelta, 360.0f);
            break;
        case kSkyHangar:
        case kSkyHangar2:
            PlacementRotateAxis(&sky->mPlace, kAxisY, gObjectDelta);
            PlacementSquareClean(&sky->mPlace);
            sky->mTurned = sky->mPlace;
            break;
        case kMission17:
            sky->mYavin.mTime += gObjectDelta / 660.0f;
            sky->mYavin.mTime = fn_7FC8E90C(sky->mYavin.mTime, 1.0f);
            fn_7FC99AC0(sky->mYavin.mPose, 0, sky->mYavin.mTime);
            fn_7FC99AE8(sky->mYavin.mPose);
            ModelPoseFor(sky, sky->mYavin.mYavin);
            break;
    }
}

static inline void MoveToCamera(Mtx34* m) {
    fn_7FC907F8(m, gObjectCamera->mPlace.mPos.x, gObjectCamera->mPlace.mPos.y, gObjectCamera->mPlace.mPos.z);
}

void SkyDraw(Sky* sky, s32) {
    MissionFogOff();
    bool x2cf18 = true;
    PlacementReset(&sky->mPlace);
    if (sky->mTurbulence || gGame.mMission == kSkyHangar || gGame.mMission == kSkyHangar2) sky->mPlace = sky->mTurned;
    sky->mPlace.mPos = gObjectCamera->mPlace.mPos;
    VecAdd(&sky->mPlace.mPos, &sky->mPlace.mPos, &sky->mOffset);

    f32 part;
    f32 up = 0.0f;
    f32 farUp = 0.0f;
    bool drawModel = true;
    switch (gGame.mMission) {
        case kMissionTatooine:
            switch (gGame.mMissionPart) {
                case 0:
                case 2:
                    part = gObjectCamera->mPlace.mPos.y / kSkyTop;
                    up = -4.9f * part + 17.0f * (1.0f - part);
                    break;
                case 1:
                    part = gObjectCamera->mPlace.mPos.y / kSkyTop;
                    up = -19.9f * part + 2.0f * (1.0f - part);
                    break;
                case 3:
                    part = gObjectCamera->mPlace.mPos.y / kSkyTop;
                    up = -10.9f * part + 11.0f * (1.0f - part);
                    break;
            }
            break;
        case kMissionDs1:
        case kMission16:
            PlacementRotateAxis(&sky->mPlace, kAxisZ, 0.003f * gObjectCamera->mPlace.mPos.x);
            PlacementRotateAxis(&sky->mPlace, kAxisX, 0.003f * gObjectCamera->mPlace.mPos.z);
            PlacementSquareClean(&sky->mPlace);
            break;
        case kMissionHoth:
            part = gObjectCamera->mPlace.mPos.y / kSkyTop;
            up = -50.0f * part + -27.0f * (1.0f - part);
            break;
        case kMissionMaw:
            if (gGame.mMissionPart == 1) {
                part = gObjectCamera->mPlace.mPos.y / kSkyTop;
                up = -11.0f * part + 20.0f * (1.0f - part);
            }
            break;
        case kMissionKothlis:
            part = gObjectCamera->mPlace.mPos.y / kSkyTop;
            up = -24.5f * part + 2.4f * (1.0f - part);
            farUp = -5.0f;
            break;
        case kMissionPrefsbelt:
            switch (gGame.mMissionPart) {
                case 0:
                    part = gObjectCamera->mPlace.mPos.y / kSkyTop;
                    up = -59.0f * part + -10.0f * (1.0f - part);
                    sky->mPlace.mScale = 2.0f;
                    sky->mPlace.mPos.y -= 20.0f * sky->mPlace.mScale;
                    break;
                case 1:
                    sky->mPlace.mScale = 48.0f;
                    sky->mPlace.mPos.y = 0.0f;
                    break;
            }
            x2cf18 = false;
            break;
        case kMissionBespin:
            x2cf18 = false;
            sky->mPlace.mScale = 64.0f;
            sky->mPlace.mPos.y = 0.0f;
            break;
        case kMissionDs2:
            if (gGame.mMissionPart == 1 || gGame.mMissionPart == 3) drawModel = TunnelAtStart();
            break;
        case kMission17:
            part = gObjectCamera->mPlace.mPos.y / kSkyTop;
            up = -6.4f * part + 21.5f * (1.0f - part);
            break;
    }
    sky->mPlace.mPos.y += up;

    Mtx34 place;
    PlacementMatrix(&sky->mPlace, &place);
    up /= 141.0f;
    if (drawModel) {
        BeginFar(0.95f);
        ModelDraw(sky->mModel, 0, &place, 0, 0.0f);
        EndFar();
    }
    u32 old;
    if (x2cf18) old = fn_7FD2CF18(0);
    if (!sky->mOnlyModel) {
        Mtx34 m;
        switch (gGame.mMission) {
            case kMissionTatooine:
                SkyCloudsDraw(sky->mTatooine.mClouds, &gSkySunPos, up, farUp);
                if (sky->mTatooine.mMesh) fn_7FD324C4(sky->mTatooine.mMesh, 0x80, nullptr, nullptr);
                break;
            case kMissionDs1:
            case kMission16: {
                Mtx34 turned;
                Placement at;
                PlacementReset(&at);
                at.mPos = gObjectCamera->mPlace.mPos;
                const f32 height = -15.0f - 10.0f * sky->mSpace.mWay;
                VecAdd(&at.mPos, &gObjectCamera->mPlace.mPos, &sky->mOffset);
                at.mPos.y += height;
                PlacementMatrix(&at, &turned);
                BeginFar(0.925f);
                DrawModel(sky->mSpace.mRim, &turned);
                VecAdd(&at.mPos, &gObjectCamera->mPlace.mPos, &sky->mOffset);
                at.mPos.y += 2.3f + height;
                PlacementMatrix(&at, &turned);
                DrawModel(sky->mSpace.mStars, &turned);
                VecAdd(&at.mPos, &gObjectCamera->mPlace.mPos, &sky->mOffset);
                at.mPos.y += height;
                PlacementMatrix(&at, &turned);
                fn_7FD2DED4(lbl_80096114);
                DrawModel(sky->mSpace.mPlanet, &turned);
                fn_7FD2DED4(1);
                EndFar();
                break;
            }
            case kMissionIson:
                BeginFar(0.925f);
                DrawModel(sky->mAsteroids.mFields[0], &place);
                EndFar();
                break;
            case kMissionHoth:
                SkyCloudsDraw(sky->mTatooine.mClouds, &gSkySunPos, up, farUp);
                break;
            case kMissionMaw:
                BeginFar(0.925f);
                fn_7FC900A8(&m, sky->mMaw.mHoleAngle);
                fn_7FC90820(&m, sky->mMaw.mHoleTilt);
                fn_7FC907F8(&m, 0.0f, 0.0f, sky->mMaw.mHoleDistance);
                fn_7FC90820(&m, sky->mMaw.mHoleHeight);
                fn_7FC908C0(&m, 180.0f + sky->mMaw.mHoleSide - 5.0f);
                fn_7FC907F8(&m, gObjectCamera->mPlace.mPos.x, gObjectCamera->mPlace.mPos.y + 144.0f * up,
                            gObjectCamera->mPlace.mPos.z);
                DrawModel(sky->mMaw.mHoleOuter, &m);
                fn_7FC900A8(&m, 0.5f * sky->mMaw.mHoleAngle);
                fn_7FC90820(&m, sky->mMaw.mHoleTilt);
                fn_7FC907F8(&m, 0.0f, 0.0f, sky->mMaw.mHoleDistance);
                fn_7FC90820(&m, sky->mMaw.mHoleHeight);
                fn_7FC908C0(&m, 180.0f + sky->mMaw.mHoleSide);
                fn_7FC907F8(&m, gObjectCamera->mPlace.mPos.x, gObjectCamera->mPlace.mPos.y + 144.0f * up,
                            gObjectCamera->mPlace.mPos.z);
                DrawModel(sky->mMaw.mHoleInner, &m);
                if (gGame.mMissionPart == 0) {
                    fn_7FC90014(&m, 175.0f);
                    fn_7FC90820(&m, -5.0f);
                    MoveToCamera(&m);
                    DrawModel(sky->mMaw.mPlanet, &m);
                } else {
                    fn_7FC90014(&m, 180.0f);
                    fn_7FC907C8(&m, &sky->mOffset);
                    fn_7FC907F8(&m, gObjectCamera->mPlace.mPos.x, gObjectCamera->mPlace.mPos.y + 141.0f * up,
                                gObjectCamera->mPlace.mPos.z);
                    DrawModel(sky->mMaw.mPlanet, &m);
                }
                DrawModel(sky->mMaw.mAsteroids[0], &place);
                DrawModel(sky->mMaw.mAsteroids[1], &place);
                EndFar();
                break;
            case kMissionRazor:
                BeginFar(0.925f);
                DrawModel(sky->mRazor.mPlanet, &place);
                SkyMoonDraw(sky->mRazor.mMoon);
                EndFar();
                break;
            case kMissionKothlis:
                BeginFar(0.925f);
                fn_7FC90014(&m, sky->mKothlis.mAngle);
                fn_7FC907F8(&m, gObjectCamera->mPlace.mPos.x, farUp + (gObjectCamera->mPlace.mPos.y + 141.0f * up),
                            gObjectCamera->mPlace.mPos.z);
                DrawModel(sky->mKothlis.mFarClouds, &m);
                SkyCloudsDraw(sky->mKothlis.mClouds, &gSkySunPos, 0.0f, 0.0f);
                EndFar();
                break;
            case kMissionPrefsbelt:
                if (gGame.mMissionPart == 0) {
                    BeginFar(0.925f);
                    DrawModel(sky->mPrefsbelt.mModels[0], &place);
                    EndFar();
                } else if (gGame.mMissionPart == 1) {
                    BeginFar(0.925f);
                    for (s32 i = 0; i < 3; i++) {
                        fn_7FC90014(&m, sky->mPrefsbelt.mAngles[i]);
                        MoveToCamera(&m);
                        DrawModel(sky->mPrefsbelt.mModels[i], &m);
                    }
                    EndFar();
                    SkyCloudsDraw(sky->mPrefsbelt.mClouds, &gSkySunPos, 0.0f, 0.0f);
                }
                break;
            case kMissionBespin:
                if (gGame.mMissionPart == 0) {
                    BeginFar(0.925f);
                    DrawModel(sky->mBespin.mCity, &place);
                    EndFar();
                }
                SkyCloudsDraw(sky->mBespin.mClouds, &gSkySunPos, 0.0f, 0.0f);
                break;
            case kMissionEndor:
                BeginFar(0.925f);
                fn_7FC8FE8C(&m, 1.0f, sky->mEndor.mStretch, 1.0f);
                fn_7FC90820(&m, sky->mEndor.mTilt);
                fn_7FC908C0(&m, sky->mEndor.mTurn);
                fn_7FC90960(&m, -8.0f);
                fn_7FC907F8(&m, gObjectCamera->mPlace.mPos.x, gObjectCamera->mPlace.mPos.y + sky->mEndor.mStarsHeight,
                            gObjectCamera->mPlace.mPos.z);
                DrawModel(sky->mEndor.mStars, &m);
                fn_7FC8FE8C(&m, 1.0f, sky->mEndor.mStretch, 1.0f);
                fn_7FC90820(&m, sky->mEndor.mTilt);
                fn_7FC908C0(&m, sky->mEndor.mTurn);
                fn_7FC90960(&m, -10.0f);
                fn_7FC907F8(&m, gObjectCamera->mPlace.mPos.x, gObjectCamera->mPlace.mPos.y + sky->mEndor.mMoonHeight,
                            gObjectCamera->mPlace.mPos.z);
                fn_7FD2DED4(lbl_80096114);
                DrawModel(sky->mEndor.mMoon, &m);
                fn_7FC8FE8C(&m, 1.0f, sky->mEndor.mStretch, 1.0f);
                fn_7FC908C0(&m, sky->mEndor.mSkyAngle);
                fn_7FC90820(&m, sky->mEndor.mTilt);
                fn_7FC908C0(&m, sky->mEndor.mTurn);
                fn_7FC90960(&m, -10.0f);
                fn_7FC907F8(&m, gObjectCamera->mPlace.mPos.x, gObjectCamera->mPlace.mPos.y + sky->mEndor.mMoonHeight,
                            gObjectCamera->mPlace.mPos.z);
                DrawModel(sky->mEndor.mMoonSky, &m);
                fn_7FD2DED4(1);
                fn_7FC90014(&m, 180.0f);
                fn_7FC907F8(&m, gObjectCamera->mPlace.mPos.x * sky->mEndor.mFollow,
                            gObjectCamera->mPlace.mPos.y * sky->mEndor.mFollow,
                            gObjectCamera->mPlace.mPos.z * sky->mEndor.mFollow);
                DrawModel(sky->mEndor.mDeathStar, &m);
                if (gGame.mMissionPart == 1) DrawModel(sky->mEndor.mRebels, &m);
                fn_7FC90014(&m, 180.0f);
                MoveToCamera(&m);
                DrawModel(sky->mEndor.mSun, &m);
                EndFar();
                break;
            case kMissionAsteroids:
                BeginFar(0.925f);
                DrawModel(sky->mAsteroids.mFields[0], &place);
                DrawModel(sky->mAsteroids.mFields[1], &place);
                EndFar();
                break;
            case kMission17:
                BeginFar(0.925f);
                fn_7FD2DED4(lbl_80096114);
                fn_7FC8FF80(&m, sky->mYavin.mTilt);
                fn_7FC908C0(&m, sky->mYavin.mTurn);
                MoveToCamera(&m);
                DrawModel(sky->mYavin.mCrown, &m);
                fn_7FC8FF80(&m, sky->mYavin.mTilt);
                fn_7FC908C0(&m, sky->mYavin.mTurn);
                MoveToCamera(&m);
                DrawModel(sky->mYavin.mYavin, &m);
                SkyCloudsDraw(sky->mYavin.mClouds, &gSkySunPos, up, 0.0f);
                fn_7FD2DED4(1);
                EndFar();
                break;
        }
    }
    MissionFogOn(1.0f);
    if (x2cf18) fn_7FD2CF18(old);
}

SkyMoon* SkyMoonDelete(SkyMoon* moon, s16 how) {
    if (moon) {
        if (how > 0) MemDelete(moon);
    }
    return moon;
}

void SkyMoonInit(SkyMoon* moon) {
    moon->mImage = static_cast<ImageHeader*>(fn_7FD5A93C("moon02", nullptr));
    fn_7FC6910C(&moon->mSprite, moon->mImage, true, 0);
}

// What the fog leaves of something far away.
static inline u8 FarAlpha() { return u8(255.0f * (1.0f - lbl_80096180->xac_)); }

void SkyMoonDraw(SkyMoon* moon) {
    Vec3 pos;
    pos.x = 0.21f * gObjectCamera->mFar;
    pos.y = 0.1f * gObjectCamera->mFar;
    pos.z = 0.8f * -gObjectCamera->mFar;
    VecSubScaled(&pos, &pos, &gObjectCamera->mPlace.mPos, 0.1f);
    fn_7FC6929C(&moon->mSprite);
    moon->mSprite.mColor.a = FarAlpha();
    fn_800370F8(1, 3, 0);
    fn_80032340(0, 9, 1, 4, 0);
    SkySpriteDraw(&moon->mSprite, &pos, 1.0f, 1.0f);
}

static inline void SunInit(SkySun* sun) {
    sun->mWidth = 1.8f;
    sun->mHeight = 1.8f;
    sun->mImage = static_cast<ImageHeader*>(fn_7FD5A93C("sun", nullptr));
    fn_7FC6910C(&sun->mSprite, sun->mImage, true, 0);
}
// FogPuffs, but the constructor is VolFog.cpp's FogPuffsInit, which this file calls.
struct SkyPuffs {
    u8 x00_[sizeof(FogPuffs)];

    SkyPuffs();
};
static inline void FogSet(SkyFog* fog, bool onTop, f32 start, f32 end) {
    fog->mU = fog->mV = 0.0f;
    fog->x2c_ = onTop;
    fog->mStart = start;
    fog->mEnd = end;
}

const u8 kSkyLayerTextures[SkyClouds::kMostLayers] = {0, 2, 2, 0};

void SkyCloudsInit(SkyClouds* clouds, Sky* sky, bool horizons, bool sun) {
    char name[32];
    if (sun) {
        clouds->mSun = static_cast<SkySun*>(MemNew(sizeof(SkySun)));
        SunInit(clouds->mSun);
    } else {
        clouds->mSun = nullptr;
    }
    clouds->mNumTextures = 0;
    clouds->mNumLayers = 0;
    clouds->mPuffs = nullptr;
    clouds->mUpperFog = nullptr;
    clouds->mFog = nullptr;
    clouds->mHasHorizons = horizons;
    clouds->mHorizons[0] = 0;
    clouds->mHorizons[1] = 0;
    clouds->mHorizons[2] = 0;
    switch (gGame.mMission) {
        case kMissionTatooine:
            clouds->mNumTextures = 2;
            clouds->mNumLayers = 1;
            break;
        case kMissionHoth:
            clouds->mNumTextures = 2;
            clouds->mNumLayers = 1;
            break;
        case kMissionKothlis:
            clouds->mNumTextures = 2;
            clouds->mNumLayers = 1;
            break;
        case kMissionPrefsbelt:
            clouds->mFog = static_cast<SkyFog*>(MemNew(sizeof(SkyFog)));
            fn_7FC6910C(&clouds->mFog->mSprite, fn_7FD5A93C("fogTop", nullptr), true, 1);
            FogSet(clouds->mFog, true, 5500.0f, 6500.0f);
            break;
        case kMissionBespin: {
            SkyPuffs* const puffs = new SkyPuffs;
            clouds->mPuffs = reinterpret_cast<FogPuffs*>(puffs);
            clouds->mFog = static_cast<SkyFog*>(MemNew(sizeof(SkyFog)));
            FogPuffsLoad();
            switch (gGame.mMissionPart) {
                case 0:
                    fn_7FC6910C(&clouds->mFog->mSprite, fn_7FD5A93C("fogFloor", nullptr), true, 1);
                    FogSet(clouds->mFog, false, 7000.0f, 20000.0f);
                    clouds->mUpperFog = static_cast<HudSprite*>(MemNew(sizeof(SkyFog)));
                    fn_7FC6910C(clouds->mUpperFog, fn_7FD5A93C("fogTop", nullptr), true, 1);
                    break;
                case 1:
                    fn_7FC6910C(&clouds->mFog->mSprite, fn_7FD5A93C("fogTopCity", nullptr), true, 1);
                    FogSet(clouds->mFog, true, 6000.0f, 10000.0f);
                    break;
            }
            break;
        }
        case kMission17:
            clouds->mNumTextures = 2;
            clouds->mNumLayers = 1;
            break;
    }
    s32 i;
    for (i = 0; i < clouds->mNumTextures; i++) {
        fn_80051498(name, "cloud%d", i);
        fn_7FC6910C(&clouds->mTextures[i], fn_7FD5A93C(name, nullptr), true, 0);
    }
    for (s32 layer = 0; layer < clouds->mNumLayers; layer++) {
        SkyCloudLayer* const it = &clouds->mLayers[layer];
        it->mTexture = kSkyLayerTextures[layer];
        for (i = 0; i < SkyCloudLayer::kNumClouds; i++) SkyCloudStart(clouds, layer, i, true);
    }

    if (!clouds->mHasHorizons) return;
    for (i = 0; i < SkyClouds::kNumHorizons; i++) {
        if (i == 1 && gGame.mMission == kMissionBespin) {
            clouds->mHorizons[i] = 0;
        } else {
            fn_80051498(name, "sky08hori%d", i + 1);
            NEW_MODEL(clouds->mHorizons[i], name, 0x10080);
            clouds->mAngles[i] = 0.0f;
        }
    }
}

SkyClouds* SkyCloudsDelete(SkyClouds* clouds, s16 how) {
    if (clouds) {
        if (clouds->mSun) MemDelete(clouds->mSun);
        for (u32 i = 0; i < SkyClouds::kNumHorizons; i++) {
            if (clouds->mHorizons[i]) ModelDelete(clouds->mHorizons[i]);
        }
        if (clouds->mPuffs) {
            FogPuffsUnload();
            FogPuffsDelete(clouds->mPuffs, 1);
        }
        if (clouds->mFog) MemDelete(clouds->mFog);
        if (clouds->mUpperFog) MemDelete(clouds->mUpperFog);
        if (how > 0) MemDelete(clouds);
    }
    return clouds;
}

void SkyCloudStart(SkyClouds* clouds, s32 layer, s32 cloud, bool ahead) {
    clouds->mLayers[layer].mPos[cloud].x = -4455.0f;
    clouds->mLayers[layer].mPos[cloud].y =
        kSkyLayerHeights[layer].mLow + kSkyLayerHeights[layer].mRange * (1.0f / 65535.0f * (Random() & 0xFFFF));
    clouds->mLayers[layer].mPos[cloud].z = 1.0f / 65535.0f * (8550.0f * (Random() & 0xFFFF)) - 4500.0f;
    clouds->mLayers[layer].mSpeed[cloud].x = 60.0f + 110.0f * (1.0f / 255.0f * (Random() & 0xFF));
    clouds->mLayers[layer].mSpeed[cloud].y = 0.0f;
    clouds->mLayers[layer].mSpeed[cloud].z = 0.0f;
    clouds->mLayers[layer].mWidth[cloud] = 800.0f + 1.0f / 255.0f * (1600.0f * (Random() & 0xFF));
    clouds->mLayers[layer].mHeight[cloud] = 800.0f + 1.0f / 255.0f * (1600.0f * (Random() & 0xFF));
    if (ahead) {
        VecAddScaled(&clouds->mLayers[layer].mPos[cloud], &clouds->mLayers[layer].mPos[cloud],
                     &clouds->mLayers[layer].mSpeed[cloud], 90.0f / 255.0f * (Random() & 0xFF));
    }
}

void SkyCloudsUpdate(SkyClouds* clouds, f32 time, f32 dt) {
    s32 i;
    if (clouds->mHasHorizons) {
        for (i = 0; i < SkyClouds::kNumHorizons; i++) {
            clouds->mAngles[i] = fn_7FC8E90C(time * kSkyHorizonSpeeds[i], 360.0f);
        }
    }
    for (s32 layer = 0; layer < clouds->mNumLayers; layer++) {
        for (i = 0; i < SkyCloudLayer::kNumClouds; i++) {
            const bool slow = gGame.mMission == kMissionTatooine && gGame.mMissionPart == 2;
            VecAddScaled(&clouds->mLayers[layer].mPos[i], &clouds->mLayers[layer].mPos[i],
                         &clouds->mLayers[layer].mSpeed[i], slow ? 0.5f * dt : dt);
            if (FAbs(clouds->mLayers[layer].mPos[i].x) >= 4500.0f || FAbs(clouds->mLayers[layer].mPos[i].z) >= 4500.0f) {
                SkyCloudStart(clouds, layer, i, false);
            }
        }
    }
    if (clouds->mPuffs) {
        const f32 fog = lbl_80096180->xac_;
        if (fog > 0.0f && fog < 1.0f && RandomFloat() < 1.5f * fog) {
            GXColor color;
            if (fn_7FD33C50(lbl_80096200)->y < 0.0f) {
                color = lbl_80096180->mNow.mLowColor;
            } else {
                color = lbl_80096180->mNow.mHighColor;
            }
            s32 r;
            s32 g;
            s32 b;
            const s32 lighter = Random() & 15;
            r = lighter + (Random() & 3);
            r = color.r + r;
            g = lighter + (Random() & 3);
            g = color.g + g;
            b = lighter + (Random() & 3);
            b = color.b + b;
            if (r > 255) r = 255;
            if (g > 255) g = 255;
            if (b > 255) b = 255;
            color.r = r;
            color.g = g;
            color.b = b;
            color.a = 255;
            FogPuffsAdd(clouds->mPuffs, &color);
        }
        FogPuffsUpdate(clouds->mPuffs, FAtMost(2.0f * fog, 1.0f));
    }
}

static inline void SetVec(Vec3* out, f32 x, f32 y, f32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline void DrawSun(SkySun* sun, const Vec3* pos, f32 scale) {
    BeginFar(0.95f);
    fn_7FC6929C(&sun->mSprite);
    sun->mSprite.mColor.a = FarAlpha();
    fn_800370F8(1, 3, 0);
    fn_80032340(0, 9, 1, 4, 0);
    SkySpriteDraw(&sun->mSprite, pos, sun->mWidth * scale, sun->mHeight * scale);
    EndFar();
}

// A light from below, at the clouds' own height.
static inline void SetUpCloudLight(f32 y) {
    fn_7FD33BDC(lbl_80096200);
    Vec3 pos;
    pos.x = 0.0f;
    pos.y = y;
    pos.z = 0.0f;
    fn_80034094(&gSkyLight, 4050.0f, 0.1f, 3);
    fn_80033EF4(&gSkyLight, 1.0f, 0.0f, 0.0f);
    fn_80034164(&gSkyLight, pos.x, pos.y, pos.z);
    fn_80034264(&gSkyLight, gSkyLightColor);
    fn_8003428C(&gSkyLight, 0x80);
    fn_8003785C(0);
    fn_8003777C(&gObjectCamera->mWorld, 0);
    fn_7FD343FC(lbl_80096200, 7, true);
}

static inline void SetUpClouds(HudSprite* texture) {
    fn_7FC6929C(texture);
    gSkyCloudColor.a = FarAlpha();
    fn_80034614(4, gSkyCloudColor);
    fn_800344AC(4, gSkyCloudAmbient);
    fn_800347C8(0, 1, 0, 0, 0, 0, 1);
    fn_800347C8(2, 1, 0, 0, 0x80, 0, 1);
    fn_8003477C(1);
    fn_80036AEC(0, 0, 0, 4);
    fn_800364E8(0, 7, 5, 4, 7);
    fn_800370F8(1, 3, 0);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 0, 3);
}

void SkyCloudsDraw(SkyClouds* clouds, const Vec3* sun, f32 height, f32 add) {
    s32 j;
    Vec3 at;
    Vec3 pos;
    Mtx34 turn;
    if (clouds->mSun) {
        if (gGame.mMission == kMissionTatooine && gGame.mMissionPart == 2) {
            // Tatooine has two of them.
            fn_7FC8FF80(&turn, -5.0f);
            fn_7FC8F9F0(&pos, &turn, sun);
            pos.y += height;
            DrawSun(clouds->mSun, &pos, 0.5f);
            fn_7FC90014(&turn, -20.0f);
            fn_7FC90820(&turn, 10.0f);
            fn_7FC8F9F0(&pos, &turn, sun);
            pos.y += height;
            DrawSun(clouds->mSun, &pos, 0.15f);
        } else if (gGame.mMission == kMissionBespin) {
            SetVec(&pos, sun->x, 0.35f * sun->y, sun->z);
            DrawSun(clouds->mSun, &pos, 1.0f);
        } else {
            pos = *sun;
            pos.y += height;
            DrawSun(clouds->mSun, &pos, 1.0f);
        }
    }
    if (clouds->mFog) {
        fn_7FC6929C(&clouds->mFog->mSprite);
        SkyFogDraw(clouds->mFog, clouds->mUpperFog ? clouds->mUpperFog : nullptr);
    }
    for (s32 i = 0; i < clouds->mNumLayers; i++) {
        if (kSkyLayerFar[i] && i != 0) BeginFar(0.925f);
        SetUpCloudLight(kSkyLayerHeights[i].mLow + 0.5f * kSkyLayerHeights[i].mRange);
        SetUpClouds(&clouds->mTextures[clouds->mLayers[i].mTexture]);
        for (j = 0; j < SkyCloudLayer::kNumClouds / 2; j++) {
            if (!kSkyLayerFixed[i]) {
                VecAdd(&at, &clouds->mLayers[i].mPos[j], &gObjectCamera->mPlace.mPos);
                SkyCloudDraw(&clouds->mTextures[clouds->mLayers[i].mTexture], &at, clouds->mLayers[i].mWidth[j],
                             clouds->mLayers[i].mHeight[j]);
            } else {
                SkyCloudDraw(&clouds->mTextures[clouds->mLayers[i].mTexture], &clouds->mLayers[i].mPos[j],
                             clouds->mLayers[i].mWidth[j], clouds->mLayers[i].mHeight[j]);
            }
        }
        SetUpClouds(&clouds->mTextures[clouds->mLayers[i].mTexture + 1]);
        for (; j < SkyCloudLayer::kNumClouds; j++) {
            if (!kSkyLayerFixed[i]) {
                VecAdd(&at, &clouds->mLayers[i].mPos[j], &gObjectCamera->mPlace.mPos);
                SkyCloudDraw(&clouds->mTextures[clouds->mLayers[i].mTexture + 1], &at, clouds->mLayers[i].mWidth[j],
                             clouds->mLayers[i].mHeight[j]);
            } else {
                SkyCloudDraw(&clouds->mTextures[clouds->mLayers[i].mTexture + 1], &clouds->mLayers[i].mPos[j],
                             clouds->mLayers[i].mWidth[j], clouds->mLayers[i].mHeight[j]);
            }
        }
        if (kSkyLayerFar[i]) EndFar();
    }
    if (clouds->mHasHorizons) {
        BeginFar(0.925f);
        add = 141.0f * height + add;
        for (s32 j = SkyClouds::kNumHorizons - 1; j >= 0; j--) {
            if (clouds->mHorizons[j] == 0) continue;
            fn_7FC90014(&turn, clouds->mAngles[j]);
            pos.x = 0.0f;
            pos.y = add;
            pos.z = 0.0f;
            ModelSetAlpha(clouds->mHorizons[j], FarAlpha());
            ModelDrawAt(clouds->mHorizons[j], 0, &turn, &pos, 0);
            ModelDrawAt(clouds->mHorizons[j], 1, &turn, &pos, 0);
        }
        EndFar();
    }
    if (clouds->mPuffs) FogPuffsDraw(clouds->mPuffs);
}

// The compiler made this one, for a gSkyDown that starts as up.
void SkyStaticInit() { gSkyDown = lbl_7FDCA040; }

Vec3 gSkySunPos;
