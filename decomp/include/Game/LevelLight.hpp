#pragma once

#include "Engine/VertexMesh.hpp"
#include "Game/Craft.hpp"

// A light of a level, made from a level object of kind 0x9A.
struct LevelLight {
    enum { kPoint = 0, kSpot = 1 };

    Vec3 mPos;
    Vec3 mDirection;        // +0x0C: only a spotlight has one
    f32 mRange;             // +0x18
    f32 mAngle;             // +0x1C
    u8 mColor[3];           // +0x20
    u8 mKind;               // +0x23
    u32 x24_;
    f32 x28_;
    VertexMesh* mModel;             // +0x2C: drawn at the light, turning; only in one level
    f32 mTurn;              // +0x30
    f32 mTurnSpeed;         // +0x34
};
CHECK_SIZEOF(LevelLight, 0x38);

struct LevelLightObject {
    u8 x00_[0x50];
    s32 mKind;              // +0x50
    s32 mRed, mGreen, mBlue;        // +0x54
    f32 mRange;             // +0x60
    f32 mAngle;             // +0x64
    u32 x68_;
    f32 x6c_;
};
CHECK_OFFSETOF(LevelLightObject, x6c_, 0x6C);

// others: the lights made before, of which there are count. A light within the range of one of them stays empty.
void LevelLightInit(LevelLight* light, const LevelLightObject* object, const LevelLight* others, s32 count);

void LevelLightsLoad();
void LevelLightsFree();
void LevelLightsUpdate(f32 dt);       // each frame: turns them on for the renderer, and draws their models
s32 LevelLightsMake(LevelLight** lights);                   // all of the level -> how many
void LevelLightsShow(LevelLight* lights, s32 count);
