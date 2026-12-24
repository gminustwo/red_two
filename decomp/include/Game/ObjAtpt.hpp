#pragma once

#include "Engine/AnimHandler.hpp"
#include "Engine/Glide.hpp"
#include "Engine/Turn.hpp"
#include "Game/Ai.hpp"
#include "Game/AiMoving.hpp"
#include "Game/GlowLights.hpp"
#include "Game/WObject.hpp"
#include "Game/Walker.hpp"
#include "types.h"

// The AT-PT (OBJatpt), the small walker with two legs. Alone it walks along a path and waits at a LevelEventWalk; in a flock
// it stands while the flock doesn't move.

struct AtptFeet {
    u8 mDown[2];                    // it came down in this frame
    s8 mGround[2];                  // +0x02: 0 in the air, 1 on the ground, 2 in water
};

struct ObjAtpt : AiMovingObject {
    GlowLights mLights;             // +0x128
    AnimHandler* mAnims;            // +0x1B8
    AnimTrack* mWalk;               // +0x1BC: these two are null while they don't play
    AnimTrack* mStop;               // +0x1C0
    AnimId mAnim;                   // +0x1C4: the last one that began
    f32 mOwed;                      // +0x1C8: seconds the animations are behind while nobody sees it
    u8 mHidden;                     // +0x1CC: nobody sees it, or it is far away
    AiGun mGun;                     // +0x1D0
    Glide x284_[2];                 // as the AT-AT's for its head, a guess; nothing here uses them
    Turn mAim;                      // +0x2C4: what the head follows
    u8 mBarrel;                     // +0x344: 0 or 1, the one that fires next
    u8 mDead;                       // +0x345
    u8 x346_;
    u8 mNoAnims;                    // +0x347: they stand still
    u8 mInWater;                    // +0x348
    u8 mDeep;                       // +0x349: 7 units; it can't fire then
    AtptFeet mFeet;                 // +0x34A
    f32 mWaitLeft;                  // +0x350: seconds
    f32 mWaitSpeed;                 // +0x354: what it had before
    u8 mWaits;                      // +0x358
    u8 x359_;                       // cleared when it goes on alone
    u8 mWaitScript;                 // +0x35A: its script has run
    const LevelEventWalk* mWait;    // +0x35C
    WalkerHits mHits;               // +0x360
    WalkerState<ObjAtpt> mState;    // +0x370
};
CHECK_OFFSETOF(ObjAtpt, mAnims, 0x1B8);
CHECK_OFFSETOF(ObjAtpt, mAim, 0x2C4);
CHECK_OFFSETOF(ObjAtpt, mFeet, 0x34A);
CHECK_OFFSETOF(ObjAtpt, mWait, 0x35C);
CHECK_SIZEOF(ObjAtpt, 0x37C);

// The functions its table has behind WObjectTable's; the lights' table is in the middle of it.
struct ObjAtptFace;
struct ObjAtptFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0xA4];
    const u32* (*GetGlowBones)(ObjAtptFace*, u32 group);        // +0xAC
    const GlowGroup* (*GetGlowGroups)(ObjAtptFace*, u32* count);
    void (*HitSound)(ObjAtptFace*, const HitInfo* hit);         // +0xB4
    void (*DeathSound)(ObjAtptFace*, const HitInfo* hit);
    void (*HitEffect)(ObjAtptFace*, const HitInfo* hit);        // +0xBC
    void (*xc0_)(ObjAtptFace*, const HitInfo* hit);             // nothing here
    bool (*Destroyed)(ObjAtptFace*, const HitInfo* hit);        // +0xC4: false: it goes away
};
CHECK_OFFSETOF(ObjAtptFaceTable, Destroyed, 0xC4);
struct ObjAtptFace {
    u8 x00_[0x80];
    ObjAtptFaceTable* mTable;
    u8 x84_[0x2F8];

    void HitSound(const HitInfo* hit) { mTable->HitSound(this, hit); }
    void DeathSound(const HitInfo* hit) { mTable->DeathSound(this, hit); }
    void HitEffect(const HitInfo* hit) { mTable->HitEffect(this, hit); }
    bool Destroyed(const HitInfo* hit) { return mTable->Destroyed(this, hit); }
};
CHECK_SIZEOF(ObjAtptFace, sizeof(ObjAtpt));

enum AtptAnims { kAtptWalk, kAtptStop, kNumAtptAnims };
extern AnimId gAtptAnims[kNumAtptAnims];

ObjAtpt* AtptDelete(ObjAtpt* atpt, s16 how);
const u32* AtptGlowBones(ObjAtpt* atpt, u32 group);
const GlowGroup* AtptGlowGroups(ObjAtpt* atpt, u32* count);
s32 AtptOnWalkEvent(AnimTrack* track, AnimEvent* event);
s32 AtptWalkEvent(ObjAtpt* atpt, AnimTrack* track, const AnimEvent* event);
void AtptOnAnimCue(AnimCue* cue);
void AtptAnimCue(ObjAtpt* atpt, AnimCue* cue);
void AtptDraw(ObjAtpt* atpt, s32 pass);
void AtptFire(ObjAtpt* atpt, AiGun* gun);
void AtptHitSound(ObjAtpt* atpt, const HitInfo* hit);
void AtptDeathSound(ObjAtpt* atpt, const HitInfo* hit);
void AtptFoot(ObjAtpt* atpt, AnimCue* cue);                 // one goes down or up
void AtptHitEffect(ObjAtpt* atpt, const HitInfo* hit);
void AtptXc0(ObjAtpt* atpt, const HitInfo* hit);
s32 AtptFindPoint(ObjAtpt* atpt, const Vec3* from, const Vec3* dir);
bool AtptGetPoint(ObjAtpt* atpt, s32 which, Vec3* out);
bool AtptDestroyed(ObjAtpt* atpt, const HitInfo* hit);
s32 AtptDamage(ObjAtpt* atpt, HitInfo* hit);
void AtptAim(ObjAtpt* atpt);
void AtptStateWalk(ObjAtpt* atpt);
void AtptStateStand(ObjAtpt* atpt);
void AtptAnimateFar(ObjAtpt* atpt);                         // in larger steps the farther away it is
void AtptUpdate(ObjAtpt* atpt);
void AtptUpdateAsleep(ObjAtpt* atpt);
bool AtptX44(ObjAtpt* atpt);
s32 AtptSceneCue(ObjAtpt* atpt, u32 r4, s32 cue, u32 value, f32 time);
void AtptGo(ObjAtpt* atpt);
bool AtptWaitIsOver(ObjAtpt* atpt);
void fn_7FD04FF8(ObjAtpt* walker, const LevelObject* path);  // it stands, at a LevelEventWalk or (null) in its flock
s32 AtptOnStopEvent(AnimTrack* track, AnimEvent* event);
s32 AtptStopEvent(ObjAtpt* atpt, AnimTrack* track, const AnimEvent* event);

void AtptHitsUpdate(WalkerHits* hits, f32 dt);
void AtptHitsForget(WalkerHits* hits);
WalkerHits* AtptHitsInit(WalkerHits* hits);
void AtptFeetClear(AtptFeet* feet);

extern s32 gAtptAnimSet;
bool AtptLoad(LevelObject* record);                         // true
void AtptUnload();
WObject* AtptNew();
void AtptDestroy(ObjAtpt* atpt);
bool AtptInit(ObjAtpt* atpt, const LevelObject* record);    // true
