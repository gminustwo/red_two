#pragma once

#include "Engine/Glide.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// What the tracks of a cutscene can do. An object's table has SceneCue for the cues of its own; those here work for all, or
// without an object.
enum SceneCueKind {
    kCueScroller = 1,               // the opening's text; the scene waits
    kCueCredits,
    kCueFlash,
    kCueRocksRemove,
    kCueRocksReplace,
    kCueDestroy,                    // its object
    kCueMusicStop,
    kCueExplode = 9,
    kCueModelValue = 12,            // see ModelSetX154
    kCueFog,
    kCueModelFlag = 16,
    kCueBrightness,
    kCueSmoke,
    kCueShield,
    kCueTerrainFog = 21,
    kCueRemoveObjects,              // those of kind 0x3A
    kCuePicturesAlpha,
    kNumCues,
    kCueSound = 0xFFFE,             // see SceneSounds.hpp
    kCueShot
};

// What becomes of the track is what these return.
enum SceneCueResult { kCueDone, kCueGoesOn = 2, kCueEnds, kCueFailed };

struct SceneFlashCue {
    u32 mRed;
    u32 mGreen;
    u32 mBlue;
    f32 mSeconds;                   // +0x0C
};
struct SceneShotCue {
    Vec3 mColor;                    // 0 to 1; the bolt gets the nearest that there is
    f32 mSpeed;                     // +0x0C: these two are multiplied, by 24 as well
    f32 mLength;
    f32 mFactor;                    // +0x14
};
struct SceneExplosionCue {
    f32 mLeastSize;
    f32 mMostSize;
    f32 mRate;
};
struct SceneRocksCue {
    f32 mHalf;
    f32 mScaleFrom;
    f32 mScaleTo;
    s32 mCount;                     // +0x0C
    f32 mSpeedFrom;
    f32 mSpeedTo;
    f32 mSpinFrom;
    f32 mSpinTo;
};
struct SceneFogCue {
    f32 mStart;
    f32 mEnd;
    f32 mNear;
    f32 mFar;
    u32 mRed;                       // +0x10
    u32 mGreen;
    u32 mBlue;
};
struct SceneShieldCue {
    f32 mSize;
    f32 mTime;
};
// The first fields of SmokeParams, from mRate on
struct SceneSmokeCue {
    f32 mRate;
    f32 mRateRandom;
    f32 mRateLoss;
    f32 mRateLossRandom;
    s32 mCount;                     // +0x10
    f32 mLife;
    f32 mLifeRandom;
    f32 mSpeed;
    f32 mSpeedRandom;               // +0x20
    f32 mSize;
    f32 mSizeRandom;
    f32 mSize2;
    f32 mSize2Random;               // +0x30
    f32 mAngleFrom;
    f32 mAngleTo;
    f32 mRingFrom;
    f32 mRingTo;                    // +0x40
};

// The text that the scene waits for
struct SceneText {
    enum { kScroller, kCredits };

    ObjectId mObject;               // or kNoObject
    s32 mKind;
    Glide mAlpha;                   // +0x08: of the opening's
};
CHECK_SIZEOF(SceneText, 0x28);
extern SceneText gSceneText;

void SceneTextClear();
void fn_7FD55DA8();                                         // nothing
void SceneShotCueRun(WObject* object, const Placement* place, s32 how, const SceneShotCue* cue, f32 time);
void SceneExplosionCueRun(WObject* object, const Placement* place, const SceneExplosionCue* cue, u32 model, s32 bone);
void SceneSmokeCueRun(WObject* object, const Placement* place, const SceneSmokeCue* cue, u32 model, s32 bone);
bool SceneTextIsDone();                                     // and deletes it then
void SceneTextUpdate(f32 dt);
void SceneTextFade();                                       // in two seconds
s32 SceneCueRun(WObject* object, const Placement* place, s32 how, u32 kind, u32 cue, s32 bone, f32 time);
s32 fn_7FD56A28(const Placement* place, u32 how, u32 kind, u32 cue, s32 bone, f32 time);
bool fn_7FD56AA8(WObject* object, u32 how, u32 kind, u32 cue, s32 bone, f32 time);     // a cue that every object takes alike
