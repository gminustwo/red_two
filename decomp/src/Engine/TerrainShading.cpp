#include "Engine/TerrainShading.hpp"

#include "Engine/HeightTerrain.hpp"
#include "Engine/LightSets.hpp"
#include "Engine/MainLight.hpp"
#include "Engine/Material.hpp"
#include "Engine/MaterialStages.hpp"
#include "Engine/Math.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/StageSettings.hpp"
#include "Game/Game.hpp"
#include "Game/MissionTables.hpp"
#include "Game/Weather.hpp"

extern f32 gSmokeWindX;
extern f32 gSmokeWindZ;
extern f32 lbl_80095FB8;                                    // how often the near texture repeats, a guess
extern f32 lbl_80095FC0;                                    // and the far one

void TerrainAddFar(TevStages* stages, u8 bumps, u8 keep);
void TerrainAddLights(TevStages* stages, u8 clouds, u8 near);
void TerrainAddClouds(TevStages* stages);
void TerrainAddNear(TevStages* stages);

f32 gCloudScale = 0.045f;
f32 gCloudShape = 0.732f;                            // how long they are for their width
f32 gCloudX;
f32 gCloudZ;


void fn_7FD2F930() {
    gCloudZ = 0.0f;
    gCloudX = 0.0f;
    fn_7FC081E4(&gCloudScale, &gCloudShape, &gSmokeWindX, &gSmokeWindZ);
}

// From places on the ground, the height left out.
static inline void GroundMatrix(Mtx34* m, f32 scale) {
    fn_7FC8FEC4(m, scale / 128.0f);
    m->m[0][2] = m->m[0][1];
    m->m[1][2] = m->m[1][1];
    m->m[0][1] = m->m[1][1] = 0.0f;
}

void fn_7FD2F96C() {
    static GXColor sBlack = {0, 0, 0, 0};
    static GXColor sWhite = {255, 255, 255, 255};
    Mtx34 m;
    fn_7FD34A78();
    fn_7FD34C3C(0);
    fn_7FD2A270();
    fn_7FD2F168();
    fn_7FD2A2A8(2, 0, 1);
    fn_800347C8(2, 0, 0, 1, 0, 2, 1);
    fn_800347C8(3, 0, 0, 1, 0, 2, 1);
    fn_800344AC(4, sBlack);
    fn_800344AC(5, lbl_800961A0->mAmbient);
    fn_80034614(4, sWhite);
    fn_80034614(5, sWhite);
    fn_7FD34F20(3, 1);
    fn_7FD34E58(0);
    if (gHeightTerrains.x10b_) {
        fn_80035284(&gHeightTerrains.x10c_, 4);
        GroundMatrix(&m, lbl_80095FB8);
        fn_80037898(&m, 3, 1);
        if (fn_7FD34408(lbl_80096200, 7) && fn_7FD2DBA4()) fn_7FD2DBAC();
    }
    if (gHeightTerrains.x12c_) {
        fn_80035284(&gHeightTerrains.x130_, 5);
        GroundMatrix(&m, lbl_80095FC0);
        fn_80037898(&m, 5, 1);
    }
    if (gHeightTerrains.x150_) {
        fn_80035284(&gHeightTerrains.x154_, 6);
        TerrainCloudMatrix(&m);
        fn_80037898(&m, 7, 1);
        gCloudX -= gGame.mDelta * gSmokeWindX;
        gCloudZ -= gGame.mDelta * gSmokeWindZ;
    }
}

void TerrainCloudMatrix(Mtx34* m) {
    fn_7FC8FE8C(m, gCloudScale / 128.0f, gCloudScale * gCloudShape / 128.0f, 0.0f);
    m->m[0][2] = m->m[0][1];
    m->m[1][2] = m->m[1][1];
    m->m[0][3] = gCloudX;
    m->m[1][3] = gCloudZ;
    m->m[0][1] = m->m[1][1] = 0.0f;
}

void fn_7FD2FC18(u8 near, u8 far, u8 next, u8 clouds) {
    TevStages stages;
    fn_7FD2A924(&stages);
    fn_7FD2A940(&stages, 0, 1, 0);
    fn_7FD34C3C(0);
    if (far) TerrainAddFar(&stages, next, 0);
    const s32& stage = stages.mStage;                       // it stays the same until the next fn_7FD2A940
    fn_80036AEC(stage, 0, 1, kNoLight);
    fn_80036468(stage, kColorZero, far ? kColor0 : kColorOne, kColorTexture, kColorZero);
    fn_8003656C(stage, kTevAdd, kNoBias, kTimes1, true, kTo2);
    gTevColorOpSet[stage] = 1;
    fn_800364E8(stage, kAZero, kAZero, kAZero, kAPrev);
    fn_7FD2A940(&stages, 1, 0, 0);
    TerrainAddLights(&stages, clouds, near);
    fn_7FD2A9E8(&stages);
    lbl_80096208->mNumStages = stages.mStage;
}

// The picture of the block has how much there is of each texture: the color for two, the color and the alpha for three.
void fn_7FD2FD60(u8 near, u8 far, u8 next, u8 clouds) {
    TevStages stages;
    fn_7FD2A924(&stages);
    fn_7FD2A940(&stages, 3, 3, 0);
    fn_7FD34C3C(0);
    fn_80036AEC(0, 2, 0, kNoLight);
    fn_80036AEC(1, 0, 1, kNoLight);
    fn_80036AEC(2, 1, 2, kNoLight);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColorTexture);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, true, kTo0);
    fn_80036468(1, kColorZero, kColor0, kColorTexture, kColorZero);
    fn_80036468(2, kColorTexture, kColorZero, kAlpha0, kColorPrev);
    SetColorOp(2, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_800364E8(0, kAZero, kAZero, kAZero, kATexture);
    SetAlphaOp(0, kTevAdd, kNoBias, kTimes1, true, kTo0);
    fn_800364E8(1, kAConst, kAZero, kA0, kAZero);
    fn_800364E8(2, kAZero, kAZero, kAZero, kAPrev);
    if (far) TerrainAddFar(&stages, next, 1);
    TerrainAddLights(&stages, clouds, near);
    fn_7FD2A9E8(&stages);
    lbl_80096208->mNumStages = stages.mStage;
}

void fn_7FD2FF30(u8 near, u8 far, u8 next, u8 clouds) {
    TevStages stages;
    fn_7FD2A924(&stages);
    fn_7FD2A940(&stages, 5, 4, 0);
    fn_7FD34C3C(0);
    fn_80036AEC(0, 3, 0, kNoLight);
    fn_80036AEC(1, 0, 1, kNoLight);
    fn_80036AEC(2, 1, 2, kNoLight);
    fn_80036AEC(3, kNoCoord, kNoMap, kNoLight);
    fn_80036AEC(4, 2, 3, kNoLight);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColorTexture);
    SetColorOp(0, kTevAdd, kNoBias, kTimes1, true, kTo0);
    fn_80036468(1, kColorZero, kColor0, kColorTexture, kColorZero);
    fn_80036468(2, kColorZero, kAlpha0, kColorTexture, kColorPrev);
    fn_80036468(3, kColor0, kColorZero, kColorZero, kAlpha0);
    SetColorOp(3, kTevAdd, kNoBias, kTimes1, true, kTo1);
    fn_80036468(4, kColorTexture, kColorZero, kColor1, kColorPrev);
    SetColorOp(4, kTevAdd, kNoBias, kTimes1, true, kTo2);
    fn_800364E8(0, kAZero, kAZero, kAZero, kATexture);
    SetAlphaOp(0, kTevAdd, kNoBias, kTimes1, true, kTo0);
    fn_800364E8(1, kAZero, kAZero, kAZero, kAPrev);
    fn_800364E8(2, kAZero, kAZero, kAZero, kAPrev);
    fn_800364E8(3, kAZero, kAZero, kAZero, kAPrev);
    fn_800364E8(4, kAZero, kAZero, kAZero, kAPrev);
    if (far) TerrainAddFar(&stages, next, 1);
    TerrainAddLights(&stages, clouds, near);
    fn_7FD2A9E8(&stages);
    lbl_80096208->mNumStages = stages.mStage;
}

// The second texture over it; with light it goes from the lit color to the plain one. keep: over what is in register 2.
void TerrainAddFar(TevStages* stages, u8 light, u8 keep) {
    const s32 coord = stages->mCoord;
    const s32 stage = stages->mStage;
    fn_800327D4(coord, kCoord2, kFromPos, 5, false, kNotAfter);
    if (light) {
        fn_80036AEC(stage, coord, 5, kLights0Alpha);
        fn_80036468(stage, kColorTexture, kColorOne, kAlphaLit, kColorZero);
        SetColorOp(stage, kTevAdd, kNoBias, kTimes1, true, kTo0);
        fn_800364E8(stage, kAZero, kAZero, kAZero, kAPrev);
        if (keep) {
            const s32 next = stage + 1;
            fn_7FD2A940(stages, 1, 0, 0);
            fn_80036AEC(next, kNoCoord, kNoMap, kNoLight);
            fn_80036468(next, kColorZero, kColor2, kColor0, kColorZero);
            SetColorOp(next, kTevAdd, kNoBias, kTimes1, true, kTo2);
            fn_800364E8(next, kAZero, kAZero, kAZero, kAPrev);
        }
    } else {
        fn_80036AEC(stage, coord, 5, kNoLight);
        fn_80036468(stage, kColorZero, keep ? kColor2 : kColorOne, kColorTexture, kColorZero);
        SetColorOp(stage, kTevAdd, kNoBias, kTimes1, true, keep ? kTo2 : kTo0);
        fn_800364E8(stage, kAZero, kAZero, kAZero, kAPrev);
    }
    fn_7FD2A940(stages, 1, 1, 0);
}

void TerrainAddLights(TevStages* stages, u8 clouds, u8 near) {
    s32 stage;
    if (clouds) {
        TerrainAddClouds(stages);
    } else {
        stage = stages->mStage;
        fn_80036AEC(stage, kNoCoord, kNoMap, kLights0);
        fn_80036468(stage, kColorZero, kColorZero, kColorZero, kColorLit);
        fn_800364E8(stage, kAZero, kAZero, kAZero, kAPrev);
        fn_7FD2A940(stages, 1, 0, 0);
    }
    stage = stages->mStage;
    fn_80036AEC(stage, kNoCoord, kNoMap, 5);
    fn_80036468(stage, kColorZero, kAlphaLit, kColorPrev, kColorLit);
    fn_800364E8(stage, kAZero, kAZero, kAZero, kAPrev);
    fn_7FD2A940(stages, 1, 0, 0);
    if (near) TerrainAddNear(stages);
    stage = stages->mStage;
    fn_80036AEC(stage, kNoCoord, kNoMap, kNoLight);
    fn_80036468(stage, kColorZero, kColor2, kColorPrev, kColorZero);
    fn_800364E8(stage, kAZero, kAZero, kAZero, kAPrev);
    fn_7FD2A940(stages, 1, 0, 0);
    bool fogged;
    switch (lbl_80096180->mMode) {
        case 2: fogged = true; break;
        case 0: fogged = false; break;
        case 1: fogged = lbl_80096180->xac_ > 0.0f; break;
    }
    if (fogged) {
        stages->mMap = 7;
        WeatherAddStages(stages, false);
    }
}

void TerrainAddClouds(TevStages* stages) {
    const s32 stage = stages->mStage;
    const s32 coord = stages->mCoord;
    fn_800327D4(coord, kCoord2, kFromPos, 7, false, kNotAfter);
    fn_80036AEC(stage, coord, 6, kLights0);
    fn_80036468(stage, kColorLit, kColorZero, kColorTexture, kColorZero);
    fn_800364E8(stage, kAZero, kAZero, kAZero, kAPrev);
    fn_7FD2A940(stages, 1, 1, 0);
}

// The first one is a height: read twice, a little apart toward the light, the difference is how much the ground is turned to it.
void TerrainAddNear(TevStages* stages) {
    const s32 stage = stages->mStage;
    const s32 coord = stages->mCoord;
    const s32 second = stage + 1;
    const s32 third = stage + 2;
    const s32 moved = coord + 1;
    const s32 emboss = fn_7FD2DB6C() + kCoordEmboss;
    const s32 source = coord + kFromCoord0;
    fn_800327D4(coord, kCoord2, kFromPos, 3, false, kNotAfter);
    fn_7FD2A968(stages, moved, emboss, source, second, 4);
    fn_80036AEC(stage, coord, 4, kNoLight);
    fn_80036AEC(second, moved, 4, kNoLight);
    fn_80036AEC(third, kNoCoord, kNoMap, kLights0Alpha);
    fn_80036468(stage, kColorZero, kColorTexture, kColorPrev, kColorPrev);
    SetColorOp(stage, kTevAdd, kNoBias, kTimes1, false, kTo0);
    fn_80036468(second, kColorZero, kColorTexture, kColorPrev, kColor0);
    SetColorOp(second, kTevSub, kNoBias, kTimes1, true, kTo0);
    fn_80036468(third, kColorPrev, kColor0, kAlphaLit, kColorZero);
    fn_800364E8(stage, kAZero, kAZero, kAZero, kAPrev);
    fn_800364E8(second, kAZero, kAZero, kAZero, kAPrev);
    fn_800364E8(third, kAZero, kAZero, kAZero, kAPrev);
    fn_7FD2A940(stages, 3, 2, 0);
}
