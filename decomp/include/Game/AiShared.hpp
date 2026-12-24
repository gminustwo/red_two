#pragma once

#include "Engine/Vec.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// What all AI objects of a level share: how much of them the camera sees, their gravity, how many soldiers may have a model
// and the planes that soldiers stand on.

// Ground for soldiers, where the level's own has none, as on a roof. The game's messages call it "bloke plane" and "ai ground
// plane".
struct AiPlane {
    Vec3 mPoint;
    Vec3 mNormal;               // +0x0C: 1 long, up
    s32 x18_;                   // nothing here reads it
};
CHECK_SIZEOF(AiPlane, 0x1C);

struct AiShared {
    s8 mWingsPressed;           // the player's button for the wings: new in this frame
    s8 mWingsHeld;
    u16 mNumModels;             // +0x02: soldiers with a model, and how many may have one
    u16 mMostModels;
    f32 mTanX;                  // +0x08: of half the camera's angles of view
    f32 mTanY;
    f32 mRightX;                // +0x10: the camera's x axis in the world, level and 1 long
    f32 mRightZ;
    f32 mGravity;               // +0x18: 0 in space
    u8 mNumPlanes;              // +0x1C
    AiPlane* mPlanes;           // +0x20
    u8 x24_;                    // whether fn_7FCE52A4 said false in this frame
};
CHECK_OFFSETOF(AiShared, mGravity, 0x18);
CHECK_SIZEOF(AiShared, 0x28);
extern AiShared gAiShared;

void AiSharedInit(AiShared* shared);
void AiSharedUpdate(AiShared* shared);
bool AiSharedTakeModel(AiShared* shared);                   // false if there are enough, except in a cutscene
void AiSharedGiveModel(AiShared* shared);
void AiSharedSetPlane(AiShared* shared, s32 plane, const Vec3* a, const Vec3* b, const Vec3* c, s32 r8);
void AiSharedGetPlane(AiShared* shared, s32 plane, Vec3* point, Vec3* normal);     // a level one at 0 if there is none
s32 AiSharedHeight(AiShared* shared, s32 plane, const Vec3* pos, f32* height);    // of the plane there
s32 fn_7FCE52A4(AiShared* shared, ObjectId target);        // false for the first that asks about the player's craft in a frame
void AiLevelOpen(s32 r3);                                        // for the level
void AiLevelUpdate(f32 dt);
void AiLevelClose();
