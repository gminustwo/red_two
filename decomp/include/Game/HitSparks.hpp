#pragma once

#include "Engine/Camera.hpp"
#include "Engine/Placement.hpp"
#include "Game/MissionTables.hpp"
#include "Game/ParticleEmitter.hpp"
#include "Game/WObject.hpp"
#include "System/IndexList.hpp"
#include "types.h"

// The sparks of hits: short lines that fall. Each one runs through its last four places.

struct HitSpark {
    enum { kNumPoints = 4 };

    Vec3 mPoints[kNumPoints];   // the newest first
    Vec3 mSpeed;            // +0x30
    f32 mLife;              // +0x3C: seconds left
    u8 mColor;              // +0x40: number of its first point's color
    u8 x41_;                // only cleared
};
CHECK_SIZEOF(HitSpark, 0x44);

struct HitSparks {
    HitSpark* mSparks;
    IndexList* mUsed;       // +0x04
    Color* mColors;         // +0x08: kNumHitSparkColors times four, for the points of a line
};
CHECK_SIZEOF(HitSparks, 0xC);

enum { kNumHitSparkColors = 5 };

extern HitSparks gHitSparks;

void HitSparksSetUpDraw(const Camera* camera);
void HitSparkDraw(const HitSpark* spark, const Camera* camera);
bool HitSparkMake(NewParticle* particle, f32 dt);
void HitSparksInit(s32 most);
void HitSparksClose();
void HitSparksDraw(const Camera* camera);
void HitSparksUpdate(f32 dt);
void HitSparksClear();
// Sends 100 * rate sparks a second for that long, up from the place, at most `spread` degrees off. They follow the object.
ObjectId HitSparksStart(const Placement* place, ObjectId object, f32 seconds, f32 rate, f32 spread, f32 life, f32 speed);
