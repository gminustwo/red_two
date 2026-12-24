#include "Engine/WaterLook.hpp"

#include "Engine/Geometry.hpp"
#include "Engine/HeightTerrain.hpp"
#include "Engine/HeightWater.hpp"
#include "Engine/LightSets.hpp"
#include "Engine/Material.hpp"
#include "Engine/MaterialStages.hpp"
#include "Engine/Math.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/SphereMap.hpp"
#include "Engine/StageSettings.hpp"
#include "Engine/TerrainShading.hpp"
#include "Engine/TevColors.hpp"
#include "Engine/TextureCache.hpp"
#include "Engine/Textures.hpp"
#include "Game/Game.hpp"
#include "Game/MissionTables.hpp"
#include "Game/Packages.hpp"
#include "Game/Weather.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

extern f32 lbl_80093D98;

f32 lbl_80095438 = 0.151064f;           // how often the first layer of waves repeats
f32 lbl_8009543C = 0.53877f;            // and the second
f32 lbl_80095440 = 0.157663f;           // how steep the waves are for the color
f32 lbl_80095444 = 0.351822f;           // how small the highlight is
f32 lbl_80095448 = 45.0f;               // the turns of the reflection
f32 lbl_8009544C = 6.0f;
f32 lbl_80095450 = 87.0f;               // and of the color
f32 lbl_80095454 = 336.0f;
f32 lbl_80095458 = 3500.0f;             // the size of the sun's light on the water: along the way to the sun
f32 lbl_8009545C = 7500.0f;
GXColor lbl_80095460 = {0xE6, 0xB1, 0x7C, 0xB4};        // the sun's light on it
GXColor lbl_80095464 = {0x69, 0x69, 0x91, 5};           // what is added by the angle
f32 lbl_80096210;
f32 lbl_80096214;
WaterLook* lbl_80096240;

static inline void SetColor(GXColor* color, u8 r, u8 g, u8 b, u8 a) {
    color->r = r;
    color->g = g;
    color->b = b;
    color->a = a;
}

static inline void StartBumps(WaterLook* look, f32 rate) {
    fn_7FD4039C(look->mBumps, look->mFrames->mWidth, look->mFrames->mHeight, 2, 1, 1, look->mFrames->mMaxLevel,
                look->mFrames->mNumFrames);
    fn_7FD40424(look->mBumps, 5, 1, 0.0f, 3.5f, -0.5f, false, false, 0);
    fn_7FD401D0(look->mBumps, reinterpret_cast<u8*>(look->mFrames + 1));
    fn_7FD40448(look->mBumps, 1, rate);
}

void WaterLookLoad(f32* waveHeight, f32* waveSpeed) {
    WaterLook* look = static_cast<WaterLook*>(HeapAlloc(sizeof(WaterLook), 0));
    MemClear(look, sizeof(WaterLook));
    look->mMaterial.r = 255;
    look->mMaterial.g = 255;
    look->mMaterial.b = 255;
    look->mMaterial.a = 255;
    look->mBumps = new MovingTexture;
    switch (gGame.mMission) {
    case 6:
        WaterLookLoadTextures(look, "watercol1", "spot", "water3", nullptr);
        StartBumps(look, 20.0f);
        look->mBlend = 1;
        look->mAlphaVertices = 1;
        look->mColorVertices = 1;
        look->mFlatFromAbove = true;
        look->mHasClouds = true;
        lbl_80095438 = 0.129f;
        lbl_8009543C = 0.53877f;
        lbl_80095440 = 0.5f;
        lbl_80095444 = 0.351822f;
        lbl_80095448 = 45.0f;
        lbl_8009544C = 6.0f;
        lbl_80095450 = 87.0f;
        lbl_80095454 = 336.0f;
        lbl_80095458 = 3500.0f;
        lbl_8009545C = 7500.0f;
        lbl_80096210 = 0.016f;
        lbl_80096214 = 0.75f;
        lbl_80093D98 = 4.0f;
        *waveHeight = 0.7f;
        *waveSpeed = 0.5f;
        SetColor(&lbl_80095460, 0xE6, 0xB1, 0x7C, 0xB4);
        SetColor(&lbl_80095464, 0x69, 0x7D, 0x91, 5);
        break;
    case 17:
        WaterLookLoadTextures(look, "watercol1", "spot", "water3", nullptr);
        StartBumps(look, 20.0f);
        look->mBlend = 1;
        look->mAlphaVertices = 1;
        look->mColorVertices = 1;
        look->mFlatFromAbove = true;
        look->mHasClouds = true;
        lbl_80095438 = 0.03f;
        lbl_8009543C = 0.37384f;
        lbl_80095440 = 0.427842f;
        lbl_80095444 = 0.59f;
        lbl_80095448 = 52.05f;
        lbl_8009544C = 9.9f;
        lbl_80095450 = 59.5f;
        lbl_80095454 = 286.0f;
        lbl_80095458 = 3500.0f;
        lbl_8009545C = 7500.0f;
        lbl_80096210 = 0.016f;
        lbl_80096214 = 0.75f;
        lbl_80093D98 = 5.928f;
        *waveHeight = 1.95f;
        *waveSpeed = 0.5f;
        SetColor(&lbl_80095460, 0xEB, 0xE0, 0xBC, 0xC8);
        SetColor(&lbl_80095464, 0x5F, 0x6C, 0x8C, 6);
        break;
    case 4:
        WaterLookLoadTextures(look, "lavacol1", nullptr, "lava1", "lava_ref");
        StartBumps(look, 15.0f);
        look->mBlend = 0;
        look->mAlphaVertices = 0;
        look->mColorVertices = 0;
        look->mFlatFromAbove = false;
        look->mHasClouds = false;
        lbl_80095438 = 1.4f;
        lbl_8009543C = 1.42f;
        lbl_80095440 = 0.010387f;
        lbl_80095444 = 0.0f;
        lbl_80095448 = 45.0f;
        lbl_8009544C = 6.0f;
        lbl_80095450 = 60.37f;
        lbl_80095454 = 288.75f;
        lbl_80095458 = 3500.0f;
        lbl_8009545C = 7500.0f;
        lbl_80096210 = 0.016f;
        lbl_80096214 = 0.75f;
        lbl_80093D98 = 4.0f;
        *waveHeight = 0.881f;
        *waveSpeed = 0.155f;
        SetColor(&lbl_80095460, 0xFF, 0xE7, 0xB9, 0xAA);
        SetColor(&lbl_80095464, 0xFF, 0x82, 0, 5);
        break;
    case 7:
        if (gGame.mMissionPart == 0) {
            WaterLookLoadTextures(look, "watercol2", "spot", "water2", nullptr);
        } else {
            WaterLookLoadTextures(look, "fogTop", "spot", "water2", nullptr);
        }
        StartBumps(look, 15.0f);
        look->mBlend = 1;
        look->mColorVertices = 0;
        look->mAlphaVertices = 1;
        look->mFlatFromAbove = false;
        look->mHasClouds = false;
        lbl_80095438 = 0.422725f;
        lbl_8009543C = 1.0f;
        lbl_80095440 = 1.0f;
        lbl_80095444 = 1.0f;
        lbl_80095448 = 0.0f;
        lbl_8009544C = 0.0f;
        lbl_80095450 = 224.29176f;
        lbl_80095454 = 109.33623f;
        lbl_80095458 = 3500.0f;
        lbl_8009545C = 7500.0f;
        lbl_80096210 = 0.015799f;
        lbl_80096214 = 3.662643f;
        lbl_80093D98 = 1.75f;
        *waveHeight = 0.2f;
        *waveSpeed = 0.2f;
        SetColor(&lbl_80095460, 0, 0, 0x18, 0x5F);
        SetColor(&lbl_80095464, 0xA, 0x23, 0x23, 5);
        break;
    }
    lbl_80096240 = look;
}

void WaterLookFree() {
    WaterLook* look = lbl_80096240;
    fn_7FD40994(&look->mClouds);
    fn_7FD400F8(look->mBumps, 1);
    HeapFree(look);
    lbl_80096240 = nullptr;
}

// From places on the ground to a texture: the third column of a matrix for two coordinates is what z counts for.
static inline void ZToSecond(Mtx34* m) {
    m->m[0][2] = m->m[0][1];
    m->m[1][2] = m->m[1][1];
    m->m[1][1] = 0.0f;
    m->m[0][1] = 0.0f;
}

static inline f32 Atan2(f32 y, f32 x) { return fn_80053680(y, x); }

void WaterLookSet(const HeightTerrain* terrain) {
    GXTexObj* bumps;
    const WaterLook* look = lbl_80096240;
    Vec3 eye;
    Vec3 sun;
    Vec3 normal;
    Mtx34 m;
    GXColor color;
    TevStages stages;
    f32 part;
    fn_7FD34A78();
    fn_7FD34C3C(0);
    fn_7FD34A54(1);
    bumps = fn_7FD404B4(look->mBumps);
    const bool clouds = gHeightTerrains.x150_ && look->mHasClouds;
    const f32 water = lbl_80095FC8;
    const f32 height = fn_7FD33C50(lbl_80096200)->y - water;
    f32 steep;
    if (look->mFlatFromAbove) {
        part = FClamp(height, 0.0f, 450.0f) / 450.0f;
        part = 1.0f - part;
        steep = lbl_80095440 + 0.275f * part;
    } else {
        steep = lbl_80095440;
    }

    // The normals: how large each of their parts is
    normal.x = 4.0f * (terrain->mCell.y * terrain->mCell.z) / 256.0f;
    normal.y = steep * (-2.0f / gHeightTerrains.mStep * (terrain->mCell.x * terrain->mCell.z));
    normal.z = 4.0f * (terrain->mCell.x * terrain->mCell.y) / 256.0f;

    fn_7FD2A270();
    fn_7FD2F168();
    fn_7FD2A2A8(2, false, false);
    fn_800347C8(2, false, 0, look->mColorVertices, 0, 2, 1);
    fn_800347C8(3, false, 0, look->mAlphaVertices, 0, 2, 1);
    fn_800344AC(4, look->mAmbient);
    fn_80034614(4, look->mMaterial);
    fn_800344AC(5, look->mAmbient);
    fn_80034614(5, look->mMaterial);
    fn_7FD34E58(look->mBlend);
    fn_7FD34F20(3, look->mBlend == 0);

    fn_80035284(const_cast<GXTexObj*>(&look->mColor), 0);
    fn_80035284(bumps, 1);
    LOAD_FIXED(fn_7FD33C88(lbl_80096200), 2);
    if (look->mHasSpot) fn_80035284(const_cast<GXTexObj*>(&look->mSpot), 4);
    if (look->mHasReflection) {
        fn_80035284(const_cast<GXTexObj*>(&look->mReflection), 3);
    } else {
        LOAD_FIXED(fn_7FD33C58(lbl_80096200), 3);
    }

    fn_7FC8FE48(&m, &normal);
    m.m[0][1] = m.m[0][0];
    m.m[1][0] = m.m[1][1];
    m.m[1][1] = 0.0f;
    m.m[0][0] = 0.0f;
    fn_7FC90820(&m, lbl_80095448);
    fn_7FC908C0(&m, lbl_8009544C);
    fn_80037898(&m, 30, 0);
    fn_7FC8FE48(&m, &normal);
    m.m[0][1] = m.m[0][0];
    m.m[1][0] = m.m[1][1];
    m.m[1][1] = 0.0f;
    m.m[0][0] = 0.0f;
    fn_7FC90820(&m, lbl_80095450);
    fn_7FC908C0(&m, lbl_80095454);
    fn_80037898(&m, 42, 0);
    fn_7FC8FEC4(&m, lbl_80095438 / 128.0f);
    ZToSecond(&m);
    fn_80037898(&m, 33, 1);
    fn_7FC8FEC4(&m, lbl_8009543C / 128.0f);
    ZToSecond(&m);
    fn_80037898(&m, 39, 1);
    if (clouds) {
        fn_80035284(const_cast<GXTexObj*>(&look->mClouds), 5);
        TerrainCloudMatrix(&m);
        fn_80037898(&m, 45, 1);
    }

    // The sun's light: an ellipse from under the camera toward the sun, longer when the camera is high and the sun low
    VecSub(&eye, fn_7FD33C50(lbl_80096200), &terrain->mPos);
    sun = lbl_800961A0->mToSun;
    sun.y = 0.0f;
    fn_7FC90D50(&sun);
    part = 0.001f * (FClamp(height, 250.0f, 1250.0f) - 250.0f);
    part = 0.5f + EaseInOut(part);
    f32 length = lbl_80095458 * part;
    const f32 width = lbl_8009545C * part;
    if (part > 1.0f) length *= part;
    const f32 sunHeight = -57.29578f * fn_7FC8DCF4(lbl_800961A0->mToSun.y);
    part = FClamp(sunHeight, 0.0f, 90.0f) / 90.0f;
    part *= 2.75f;
    length *= FClamp(part, 0.1f, 1.0f);
    fn_7FC8FF44(&m, -eye.x, -eye.z, 0.0f);
    fn_7FC90960(&m, 57.29578f * Atan2(sun.x, sun.z) - 180.0f);
    fn_7FC907F8(&m, eye.x, eye.z, 0.0f);
    fn_7FC907F8(&m, 0.5f * length, 0.0f, 0.0f);
    fn_7FC90730(&m, 1.0f / length, 1.0f / width, 0.0f);
    fn_7FC907F8(&m, -eye.x / length, -eye.z / width, 0.0f);
    ZToSecond(&m);
    fn_80037898(&m, 36, 1);

    fn_80032AA4(8);
    fn_800327D4(0, kCoord2, kFromPos, 39, false, kNotAfter);
    fn_800327D4(1, kCoord3, kFromTangent, 42, true, 70);
    fn_800327D4(2, kCoord3, kFromBinormal, 42, true, 70);
    fn_800327D4(3, kCoord3, kFromNormal, 42, true, 67);
    fn_800327D4(4, kCoord3, kFromNormal, 30, true, 73);
    fn_800327D4(5, kCoord2, kFromPos, 36, false, kNotAfter);
    fn_800327D4(6, kCoord2, kFromPos, 33, false, kNotAfter);
    fn_800327D4(7, kCoord2, kFromPos, 45, false, kNotAfter);

    fn_80036C8C(7);
    fn_80036AEC(0, 1, 3 | kMapOff, 3);
    fn_80036AEC(1, 2, 3 | kMapOff, kNoLight);
    fn_80036AEC(2, 3, 3, kNoLight);
    fn_80036AEC(3, 4, 2, kNoLight);
    if (look->mHasSpot) {
        fn_80036AEC(4, 5, 4, kNoLight);
    } else {
        fn_80036AEC(4, kNoCoord, kNoMap, kNoLight);
    }
    fn_80036AEC(5, 6, 0, kLights1);
    if (clouds) {
        fn_80036AEC(6, 7, 5, kLights0Alpha);
    } else {
        fn_80036AEC(6, kNoCoord, kNoMap, kLights0Alpha);
    }
    fn_800360B4(1);
    lbl_8009620C = 1;
    fn_80035F7C(0, 0, 1);
    fn_80035BAC(0, 0, 0, kIndBiasST, kIndMatrix0S, kIndDrop, kIndDrop, false, false, 0);
    fn_80035BAC(1, 0, 0, kIndBiasST, kIndMatrix0T, kIndDrop, kIndDrop, true, false, 0);
    fn_80035BAC(2, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);
    fn_80035BAC(3, 0, 0, kIndNoBias, kIndNone, kIndKeep, kIndKeep, true, false, 0);

    fn_80036848(0, kKonst0Alpha);
    fn_80036468(0, kColorConst, kColorZero, kColorZero, kAlphaLit);
    fn_80036468(1, kColorZero, kColor0, kColorPrev, kColorZero);
    SetColorOp(1, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_80036848(2, kKonst0);
    fn_80036468(2, kColorZero, kColorTexture, kColorConst, kColorZero);
    SetColorOp(2, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(3, kColorZero, kColorTexture, kColor2, kColorZero);
    fn_80036468(4, kColorZero, look->mHasSpot ? kColorTexture : kColorZero, kColor2, kColorPrev);
    SetColorOp(4, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_80036468(5, kColorTexture, kColor1, kAlpha0, kColorLit);
    fn_80036468(6, kColor2, kColorZero, clouds ? kColorTexture : kColorZero, kColorPrev);
    fn_800364E8(0, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(2, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(3, kAZero, kAZero, kAZero, kAZero);
    fn_800364E8(4, kAZero, kAZero, kAZero, kATexture);
    fn_800364E8(5, kAZero, kAZero, kAZero, kAPrev);
    fn_800364E8(6, kALit, kAZero, kAZero, kAPrev);
    WaterLookSetShine(lbl_80095444);

    part = sunHeight / 90.0f;
    part *= 3.5f;
    const f32 bright = FClamp(part, 0.775f, 1.0f);
    color.r = lbl_80095460.r;
    color.g = lbl_80095460.g * bright;
    color.b = bright * (lbl_80095460.b * bright);
    color.a = lbl_80095460.a;
    fn_800366EC(1, color);
    fn_7FD2CBA4(0, reinterpret_cast<const Color*>(&lbl_80095464));

    bool fogged;
    switch (lbl_80096180->mMode) {
        case 2: fogged = true; break;
        case 0: fogged = false; break;
        case 1: fogged = lbl_80096180->xac_ > 0.0f; break;
    }
    if (fogged) {
        fn_7FD2A924(&stages);
        stages.mStage = 7;
        stages.mMap = 6;
        stages.mCoord = 7;
        WeatherAddStages(&stages, true);
        fn_7FD2A9E8(&stages);
    } else {
        lbl_80096208->mNumStages = 7;
    }
}

void WaterLookSetShine(f32 shine) {
    Mtx34 m;
    fn_7FD2F7F0(&m, &lbl_7FDCA058, shine);
    const f32 size = fn_80035080(fn_7FD33C88(lbl_80096200));
    const f32 part = fn_7FD33C38(lbl_80096200) / size;
    m.m[0][0] += -0.5f * part;
    m.m[1][1] += 0.5f * part;
    m.m[0][3] += -0.5f * part;
    m.m[1][3] += -0.5f * part;
    fn_80037898(&m, 73, 0);
}

void WaterLookLoadTextures(WaterLook* look, const char* color, const char* spot, const char* bumps, const char* reflection) {
    char name[0x50];
    const ImageHeader* image;
    look->mHasReflection = false;
    look->mHasSpot = false;
    fn_80051498(name, "extra/%s", color);
    image = static_cast<ImageHeader*>(fn_7FD5A8A4(name, nullptr));
    fn_7FD2C894(&look->mColor, image, image + 1, 1);
    if (spot) {
        fn_80051498(name, "extra/%s", spot);
        image = static_cast<ImageHeader*>(fn_7FD5A8A4(name, nullptr));
        fn_7FD2C894(&look->mSpot, image, image + 1, 0);
        look->mHasSpot = true;
    }
    if (reflection) {
        fn_80051498(name, "extra/%s", reflection);
        image = static_cast<ImageHeader*>(fn_7FD5A8A4(name, nullptr));
        fn_7FD2C894(&look->mReflection, image, image + 1, 1);
        look->mHasReflection = true;
    }
    fn_80051498(name, "extra/%s", bumps);
    look->mFrames = static_cast<WaterFrames*>(fn_7FD5A8A4(name, nullptr));
    MemCopy(&look->mClouds, &gHeightTerrains.x154_, sizeof(GXTexObj));
    fn_80035064(&look->mClouds, 0);
}
