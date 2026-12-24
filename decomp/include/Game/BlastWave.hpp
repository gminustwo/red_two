#pragma once

#include "Engine/Camera.hpp"
#include "Engine/Glide.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/MissionTables.hpp"
#include "Game/WObject.hpp"
#include "System/IndexList.hpp"
#include "types.h"

// The shock waves of explosions: a model that grows and then goes, a flat disc or a sphere.
enum BlastModel {
    kBlastDisc,             // "_shockwave/shockwave"
    kBlastSphere,           // "_shocksphere/shocksphere"
    kNumBlastModels
};

struct BlastWave {
    union {
        Placement mPlace;           // its last fields, unused, are the three below
        struct {
            f32 x00_[12];
            Vec3 mScale;            // +0x30: now
            f32 mDelay;             // +0x3C: seconds until it starts; it isn't drawn before
            f32 mFadeFrom;          // +0x40: the part of its time after which it fades
        } mShape;
    };
    Vec3 mGrowth;           // +0x44: what mScale gains in all its time
    Vec3 mFrom;             // +0x50: mScale at the start
    Color mColor;           // +0x5C
    ObjectId mObject;       // +0x60: it moves with this one, or kNoObject
    Vec3 mOnObject;         // +0x64: its position in that one's space
    Vec3 mAxis;             // +0x70: what it turns around
    Glide mDone;            // +0x7C: 0 to 1
    const Color* mColors;   // +0x9C: what mColor goes through, or null
    s16 mNumColors;         // +0xA0
    s8 mModel;              // +0xA2: BlastModel
    bool mBack;             // +0xA3: it shrinks to its first size in the second half
    u8 mAlpha;              // +0xA4: of mColor at the start
    bool mTurns;            // +0xA5: only with mBack
};
CHECK_OFFSETOF(BlastWave, mGrowth, 0x44);
CHECK_SIZEOF(BlastWave, 0xA8);

struct BlastWaves {
    IndexList* mUsed;
    BlastWave* mWaves;                      // +0x04
    StaticModel* mModels[kNumBlastModels];  // +0x08
};
CHECK_SIZEOF(BlastWaves, 0x10);

extern BlastWaves gBlastWaves;

void BlastWaveUpdate(BlastWave* wave, u16 index, f32 dt);
void BlastWavesInit(s32 most);
void BlastWavesClose();
void BlastWavesClear();
void BlastWavesUpdate(f32 dt);
void BlastWavesDraw(const Camera* camera);
// A new one, or null. object may be kNoObject; from, to and color may be null. It starts as if it had been there for `start`
// seconds already.
BlastWave* BlastWaveNew(const Placement* place, ObjectId object, s32 model, const Vec3* from, const Vec3* to, const Color* color,
                        bool back, f32 seconds, f32 start, f32 fadeFrom, f32 delay);
void BlastWaveAdd(const Placement* place, ObjectId object, s32 model, const Vec3* from, const Vec3* to, const Color* color,
                  bool back, f32 seconds, f32 start, f32 fadeFrom, f32 delay);
// colors may be null: an orange fire
void BlastWaveAddFire(const Placement* place, ObjectId object, s32 model, const Vec3* from, const Vec3* to, const Color* colors,
                      s32 numColors, bool back, f32 seconds, f32 start, f32 fadeFrom, f32 delay);
