#pragma once

#include "Engine/Material.hpp"
#include "Engine/Shadow.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/MissionTables.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// Flat pictures on the ground: burns, the footprints of walkers and soldiers, the glow of an explosion. All levels have a
// fixed number of them; the oldest one makes room for a new one.
enum MarkKind {
    kMarkFoot,              // "blokeMark"
    kMarkBurn,
    kMarkAtst,
    kMarkAtat,
    kMarkExplosion,
    kNumMarkKinds
};

enum { kMarkFades = 1 };    // it goes in its last second; without it only once it is out of sight

struct GroundMark {
    GroundMark* mNext;
    f32 mLeft;              // +0x04: seconds
    f32 mTime;              // +0x08: seconds in all
    u8 mFlags;              // +0x0C
    s8 mNormal[3];          // +0x0D
    Color mColor;           // +0x10
    Vec3 mCorners[4];       // +0x14
    const Color* mColors;   // +0x44: what mColor changes through, or null
    u8 mNumColors;          // +0x48
};
CHECK_SIZEOF(GroundMark, 0x4C);

struct GroundMarks {
    GroundMark* mMarks;
    u32 mCount;
    GroundMark* mFree;
    GroundMark* mFirst[kNumMarkKinds];      // +0x0C: the oldest
    GroundMark* mLast[kNumMarkKinds];       // +0x20
    GXTexObj mFootTexture;                  // +0x34
    GXTexObj mBurnTexture;
    GXTexObj mAtstTexture;                  // +0x74
    GXTexObj mAtatTexture;                  // +0x94
    GXTexObj mExplosionTexture;             // +0xB4
    Color mColor;                           // +0xD4: for marks without their own
    Material mBurn;                         // +0xD8
    Material mAtat;
    Material mAtst;                         // +0x2F8
    Material mExplosion;                    // +0x408
    Material mFoot;                         // +0x518
};
CHECK_OFFSETOF(GroundMarks, mColor, 0xD4);
CHECK_SIZEOF(GroundMarks, 0x628);

void MarksOpen(u32 count);
void MarksClose();
void MarksClear();
// On the plane of the place's x and z axes, 2 * halfLength along z. color and colors may be null.
void MarkAdd(s32 kind, s32 flags, const Placement* place, const Color* color, const Color* colors, s32 numColors,
             f32 halfWidth, f32 halfLength, f32 seconds);
void MarksDraw(f32 dt);
GroundMark* MarkTake(GroundMarks* marks);
void MarkDraw(const GroundMark* mark);
void MarkDrawOnGround(const GroundMark* mark);             // over the terrain's own shape
