#pragma once

#include "Engine/AnimHandler.hpp"
#include "Engine/Glide.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Turn.hpp"
#include "Game/Ai.hpp"
#include "Game/AiMoving.hpp"
#include "Game/FalconGun.hpp"
#include "Game/WObject.hpp"
#include "Game/Walker.hpp"
#include "types.h"

// The AT-ST (OBJatst). It walks along its path and can wait at a LevelEventWalk; its head turns to the target. When it is shot
// it blows up, or it loses its head and falls.

struct AtstFeet {
    enum { kCount = 2 };

    u8 mDown[kCount];               // it came down in this frame
    s8 mGround[kCount];             // +0x02: 0 in the air, 1 on the ground, 2 in water
};

struct ObjAtst : AiMovingObject {
    TurnSound mHeadSound;           // +0x128
    AnimHandler* mAnims;            // +0x1A0
    AnimTrack* mWalk;               // +0x1A4: these three are null while they don't play
    AnimTrack* mStop;               // +0x1A8: stops, or starts to walk again
    AnimTrack* mDeath;              // +0x1AC
    AnimId mAnim;                   // +0x1B0: the last one that began
    f32 mOwed;                      // +0x1B4: seconds the animations are behind while nobody sees it
    u8 x1b8_[4];
    u8 mHidden;                     // +0x1BC: nobody sees it, or it is far away
    AiGun mGun;                     // +0x1C0
    Glide mPitch;                   // +0x274: of the head, radians
    Glide mYaw;                     // +0x294
    Turn mAim;                      // +0x2B4: the same as a direction; this is what the head follows
    u8 mBarrel;                     // +0x334: 0 or 1, the one that fires next
    u8 mFalling;                    // +0x335: it was shot
    u8 mFallen;                     // +0x336
    u8 mLies;                       // +0x337: it moves no more
    u8 mInWater;                    // +0x338
    AtstFeet mFeet;                 // +0x339
    f32 mWaitLeft;                  // +0x340: seconds
    f32 mWaitSpeed;                 // +0x344: what it had before
    u8 mWaits;                      // +0x348
    u8 mGoes;                       // +0x349: the animation that ends the wait plays
    u8 mWaitScript;                 // +0x34A: its script has run
    const LevelEventWalk* mWait;    // +0x34C
    WalkerHits mHits;               // +0x350
    WalkerState<ObjAtst> mState;    // +0x360
};
CHECK_OFFSETOF(ObjAtst, mAnims, 0x1A0);
CHECK_OFFSETOF(ObjAtst, mGun, 0x1C0);
CHECK_OFFSETOF(ObjAtst, mAim, 0x2B4);
CHECK_OFFSETOF(ObjAtst, mFeet, 0x339);
CHECK_OFFSETOF(ObjAtst, mWait, 0x34C);
CHECK_SIZEOF(ObjAtst, 0x36C);

// The functions its table has behind WObjectTable's and those of the AI objects.
struct ObjAtstFace;
struct ObjAtstFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x94];
    void (*HitSound)(ObjAtstFace*, const HitInfo* hit);         // +0x9C
    void (*DeathSound)(ObjAtstFace*, const HitInfo* hit);
    void (*xa4_)(ObjAtstFace*, const HitInfo* hit);             // +0xA4: these two do nothing here
    void (*xa8_)(ObjAtstFace*, const HitInfo* hit);
    bool (*Destroyed)(ObjAtstFace*, const HitInfo* hit);        // +0xAC: nothing here calls it
};
CHECK_OFFSETOF(ObjAtstFaceTable, Destroyed, 0xAC);
struct ObjAtstFace {
    u8 x00_[0x80];
    ObjAtstFaceTable* mTable;
    u8 x84_[0x2E8];

    void HitSound(const HitInfo* hit) { mTable->HitSound(this, hit); }
    void DeathSound(const HitInfo* hit) { mTable->DeathSound(this, hit); }
    void xa4_(const HitInfo* hit) { mTable->xa4_(this, hit); }
};
CHECK_SIZEOF(ObjAtstFace, sizeof(ObjAtst));

enum AtstAnims { kAtstWalk, kAtstStop, kAtstStart, kAtstWalkOn, kAtstFallHead, kAtstFallLeg, kAtstFallRoll, kNumAtstAnims };
extern AnimId gAtstAnims[kNumAtstAnims];

bool AtstLoad(LevelObject* record);                          // the animations, once for all; true
void AtstUnload();
WObject* AtstNew();
bool AtstInit(ObjAtst* atst, const LevelObject* record);       // true
void AtstDestroy(ObjAtst* atst);
ObjAtst* AtstDelete(ObjAtst* atst, s16 how);
s32 AtstOnModelPart(void* user, ModelDrawPart* part);       // while the wreck is drawn: takes its head away
s32 AtstModelPart(void* user, ModelDrawPart* part);
s32 AtstOnAnimEvent(AnimTrack* track, AnimEvent* event);
s32 AtstAnimEvent(ObjAtst* atst, AnimTrack* track, const AnimEvent* event);
void AtstOnAnimCue(AnimCue* cue);
void AtstAnimCue(ObjAtst* atst, AnimCue* cue);
void AtstDraw(ObjAtst* atst, s32 pass);
void AtstFire(ObjAtst* atst, AiGun* gun);
void AtstHitSound(ObjAtst* atst, const HitInfo* hit);
void AtstDeathSound(ObjAtst* atst, const HitInfo* hit);
void AtstFoot(ObjAtst* atst, AnimCue* cue);                 // one goes down or up
void AtstXa4(ObjAtst* atst, const HitInfo* hit);
void AtstXa8(ObjAtst* atst, const HitInfo* hit);
s32 AtstFindPoint(ObjAtst* atst, const Vec3* from, const Vec3* dir);
bool AtstGetPoint(ObjAtst* atst, s32 which, Vec3* out);
bool AtstDestroyed(ObjAtst* atst, const HitInfo* hit);
void AtstHitEffect(ObjAtst* atst, const HitInfo* hit);
s32 AtstDamage(ObjAtst* atst, HitInfo* hit);
void AtstFall(ObjAtst* atst, s32 anim);
void AtstAim(ObjAtst* atst);
void AtstStateWalk(ObjAtst* atst);
void AtstStateStand(ObjAtst* atst);
void AtstStateGo(ObjAtst* atst);
void AtstUpdate(ObjAtst* atst);
void AtstUpdateAsleep(ObjAtst* atst);
bool AtstX44(ObjAtst* atst);
s32 AtstSceneCue(ObjAtst* atst, u32 r4, s32 cue, u32 value, f32 time);
s32 AtstOnGoEvent(AnimTrack* track, AnimEvent* event);
s32 AtstGoEvent(ObjAtst* atst, AnimTrack* track, const AnimEvent* event);
void AtstGo(ObjAtst* atst);                                 // starts to walk again
bool AtstWaitIsOver(ObjAtst* atst);
void AtstWait(ObjAtst* atst, const LevelObject* event);     // it has come to a LevelEventWalk
s32 AtstOnStopEvent(AnimTrack* track, AnimEvent* event);
s32 AtstStopEvent(ObjAtst* atst, AnimTrack* track, const AnimEvent* event);

void AtstHitsUpdate(WalkerHits* hits, f32 dt);
void AtstHitsForget(WalkerHits* hits);
WalkerHits* AtstHitsInit(WalkerHits* hits);
void AtstFeetClear(AtstFeet* feet);
