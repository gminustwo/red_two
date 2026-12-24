#pragma once

#include "Engine/AnimHandler.hpp"
#include "Engine/Glide.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Turn.hpp"
#include "Game/Ai.hpp"
#include "Game/AiMoving.hpp"
#include "Game/FalconGun.hpp"
#include "Game/GlowLights.hpp"
#include "Game/Stats.hpp"
#include "Game/WObject.hpp"
#include "Game/Walker.hpp"
#include "types.h"

// The AT-AT (OBJatat). Its animations move it along its path; shots don't harm it while it stands, only a tow cable around
// its legs brings it down. The wreck can be destroyed then, but only at its neck.

struct AtatFeet {
    enum { kCount = 4 };

    u8 mDown[kCount];               // it came down in this frame
    s8 mGround[kCount];             // +0x04: 0 in the air, 1 on the ground, 2 in water
    s32 x08_;                       // -1
};
CHECK_SIZEOF(AtatFeet, 0xC);

struct ObjAtat : AiMovingObject {
    enum { kMostSpots = 16 };
    enum { kGoing, kStopping, kStarting };          // mStep

    TurnSound mHeadSound;           // +0x128
    GlowLights mLights;             // +0x1A0
    AnimHandler* mAnims;            // +0x230
    AnimTrack* mWalk;               // +0x234: these three are null while they don't play
    AnimTrack* mDeath;              // +0x238
    AnimTrack* mStop;               // +0x23C: stops, or starts to walk again
    AnimId mAnim;                   // +0x240: the last one that began
    f32 mOwed;                      // +0x244: seconds the animations are behind while nobody sees it
    f32 mAhead;                     // +0x248: seconds they were too far, of those
    u8 mHidden;                     // +0x24C: nobody sees it, or it is far away
    AiGun mGun;                     // +0x250
    Glide mRecoil;                  // +0x304: of the head
    Glide mPitch;                   // +0x324: of the head, radians
    Glide mYaw;                     // +0x344
    Turn mAim;                      // +0x364: the same as a direction; this is what the head follows
    u8 mBarrel;                     // +0x3E4: 0 or 1, the one that fires next
    u8 mFalling;                    // +0x3E5: and once it has fallen
    u8 mFallen;                     // +0x3E6: it lies
    u8 mRuined;                     // +0x3E7: that was destroyed too
    u8 mHeld;                       // +0x3E8: it neither walks nor leaves marks, see AtatHold
    u8 mWaits;                      // +0x3E9: it stands at a LevelEventWalk
    s8 mStep;
    u8 mLanded;                     // +0x3EB: the last spots have hit the ground
    s32 mFall;                      // +0x3EC: 0 forward, 1 and 2 other ways; -1 for not at all
    u8 mSpots[kMostSpots];          // +0x3F0: which parts have hit the ground
    u8 mInWater;                    // +0x400
    AtatFeet mFeet;                 // +0x404
    f32 mWaitLeft;                  // +0x410: seconds
    f32 mWaitSpeed;                 // +0x414: what it had before
    const LevelEventWalk* mWait;    // +0x418
    u8 mWaitScript;                 // +0x41C: its script has run
    WalkerHits mHits;               // +0x420
    WalkerState<ObjAtat> mState;    // +0x430
};
CHECK_OFFSETOF(ObjAtat, mAnims, 0x230);
CHECK_OFFSETOF(ObjAtat, mAim, 0x364);
CHECK_OFFSETOF(ObjAtat, mFall, 0x3EC);
CHECK_OFFSETOF(ObjAtat, mWait, 0x418);
CHECK_SIZEOF(ObjAtat, 0x43C);

// The functions its table has behind WObjectTable's; the lights' table is in the middle of it.
struct ObjAtatFace;
struct ObjAtatFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x70];
    const u32* (*GetGlowBones)(ObjAtatFace*, u32 group);        // +0x78
    const GlowGroup* (*GetGlowGroups)(ObjAtatFace*, u32* count);
    void (*HitSound)(ObjAtatFace*, const HitInfo* hit);         // +0x80
    void (*DeathSound)(ObjAtatFace*, const HitInfo* hit);
    void (*x88_)(ObjAtatFace*, const HitInfo* hit);             // +0x88: these two do nothing here
    void (*x8c_)(ObjAtatFace*, const HitInfo* hit);
    bool (*Destroyed)(ObjAtatFace*, const HitInfo* hit);        // +0x90: false: it goes away
};
CHECK_OFFSETOF(ObjAtatFaceTable, Destroyed, 0x90);
struct ObjAtatFace {
    u8 x00_[0x80];
    ObjAtatFaceTable* mTable;
    u8 x84_[0x3B8];

    void HitSound(const HitInfo* hit) { mTable->HitSound(this, hit); }
    void DeathSound(const HitInfo* hit) { mTable->DeathSound(this, hit); }
    void x88_(const HitInfo* hit) { mTable->x88_(this, hit); }
    bool Destroyed(const HitInfo* hit) { return mTable->Destroyed(this, hit); }
};
CHECK_SIZEOF(ObjAtatFace, sizeof(ObjAtat));

enum AtatAnims { kAtatWalk, kAtatStop, kAtatStart, kAtatFall0, kAtatFall1, kAtatFall2, kNumAtatAnims };
extern AnimId gAtatAnims[kNumAtatAnims];

bool AtatLoad(LevelObject* record);                          // the animations, once for all; true
void AtatUnload();
WObject* AtatNew();
bool AtatInit(ObjAtat* atat, const LevelObject* record);       // true
void AtatDestroy(ObjAtat* atat);
ObjAtat* AtatDelete(ObjAtat* atat, s16 how);
const u32* AtatGlowBones(ObjAtat* atat, u32 group);
const GlowGroup* AtatGlowGroups(ObjAtat* atat, u32* count);
s32 AtatOnAnimEvent(AnimTrack* track, AnimEvent* event);
s32 AtatAnimEvent(ObjAtat* atat, AnimTrack* track, const AnimEvent* event);
void AtatDraw(ObjAtat* atat, s32 pass);
void AtatFire(ObjAtat* atat, AiGun* gun);
void AtatHitSound(ObjAtat* atat, const HitInfo* hit);
void AtatDeathSound(ObjAtat* atat, const HitInfo* hit);
void AtatX88(ObjAtat* atat, const HitInfo* hit);
void AtatX8c(ObjAtat* atat, const HitInfo* hit);
s32 AtatFindPoint(ObjAtat* atat, const Vec3* from, const Vec3* dir);
bool AtatGetPoint(ObjAtat* atat, s32 which, Vec3* out);

// For tow cables. The nearest of its eight points; from: only those ahead of it, unless anyWay. False if it stands or none is
// that near.
bool AtatFindCablePoint(ObjAtat* atat, const Placement* from, s32* which, bool anyWay, f32 range);
bool AtatGetCablePoint(ObjAtat* atat, s32 which, Vec3* out);
void AtatTrip(ObjAtat* atat);                               // a cable brings it down
void AtatHold(ObjAtat* atat);                               // stays where it is, in a cable
void AtatRelease(ObjAtat* atat);

bool AtatWreck(ObjAtat* atat);                              // it has lost: the level's scripts and lists, no more targets
void AtatExplode(ObjAtat* atat, const Placement* box);            // x30_ is half the box' size
bool AtatDestroyed(ObjAtat* atat, const HitInfo* hit);
void AtatHitEffect(ObjAtat* atat, const HitInfo* hit);
s32 AtatDamage(ObjAtat* atat, HitInfo* hit);
void AtatFall(ObjAtat* atat, s32 which);
void AtatGo(ObjAtat* atat, bool go);                        // starts to walk, or stops
void AtatAim(ObjAtat* atat);
void AtatOnAnimCue(AnimCue* cue);
void AtatAnimCue(ObjAtat* atat, AnimCue* cue);
void AtatFoot(ObjAtat* atat, AnimCue* cue);                 // one goes down or up
void AtatLineLands(ObjAtat* atat, const Vec3* from, const Vec3* way, bool water, f32 height);   // a part's edge: dust or a splash
void AtatPartsLand(ObjAtat* atat, bool all);                // while it falls: those that are at the ground, or all others
void AtatStateWalk(ObjAtat* atat);
void AtatStateStop(ObjAtat* atat);
void AtatStateStart(ObjAtat* atat);
void AtatStateFall(ObjAtat* atat);
void AtatUpdate(ObjAtat* atat);
void AtatUpdateAsleep(ObjAtat* atat);
bool AtatX44(ObjAtat* atat);
s32 AtatSceneCue(ObjAtat* atat, u32 r4, s32 cue, u32 value, f32 time);
void AtatWait(ObjAtat* atat, const LevelObject* event);     // it has come to a LevelEventWalk
bool AtatWaitIsOver(ObjAtat* atat);

void AtatHitsUpdate(WalkerHits* hits, f32 dt);
void AtatHitsForget(WalkerHits* hits);
WalkerHits* AtatHitsInit(WalkerHits* hits);
void AtatFeetClear(AtatFeet* feet);
