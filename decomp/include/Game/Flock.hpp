#pragma once

#include "Game/AiMoving.hpp"
#include "Game/AreaTrigger.hpp"
#include "Game/Level.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// OBJflock: a group of flying objects made from one level object. The first member leads: it flies as every other object
// does, and the others keep to their places in the formation. A flock that is far away has only its leader; the others are
// spots in a list then and can still be shot at.
//
// src/Game/Flock.cpp has 7FCF0010 to 7FCF072B and what makes a flock, src/Game/FlockMove.cpp the rest of the original file (to 7FCF598F).

struct LevelFlock : LevelObject {
    u8 x80_[0x60];
    StateRef mMember;               // +0xE0: the level object that all members are made from
    s32 mCount;                     // +0xE4
    u32 mFormation;                 // +0xE8: FlockFormations
    s32 mSplit;                     // +0xEC: how many are on one side, a guess
    s32 mSpacing;                   // +0xF0
    f32 xf4_;                       // these two are degrees a second
    f32 xf8_;
    f32 mWobbleSpeed;               // +0xFC: AiGenericMove's xd8_, a guess
    u32 x100_;
    f32 x104_;
    u32 x108_;                      // from here on flags are whole words
    u32 x10c_;
    u32 mLevel;                     // +0x110: the members stay level, as on the ground
    f32 x114_;                      // these two: something for the members' x7c_, by chance between them
    f32 x118_;
    u32 x11c_;
    StateRef mPath;                 // +0x120
    u8 x124_[0x10];
    u32 x134_;
    u32 x138_;
    s32 mWings;                     // +0x13C: 1: the members' are closed
    f32 mWobble;                    // +0x140
    u32 x144_;
    f32 mTurnFactor;                // +0x148
    s32 x14c_;
    u32 mOrderScript;               // +0x150: distance from here to the script, 0 for none
    StateRef mFlag;                 // +0x154
    u32 mNoFire;                    // +0x158: the members' guns wait
};
CHECK_OFFSETOF(LevelFlock, mMember, 0xE0);
CHECK_OFFSETOF(LevelFlock, mPath, 0x120);
CHECK_OFFSETOF(LevelFlock, mNoFire, 0x158);

enum FlockFormations {
    kFlockV,
    kFlock1,
    kFlock2,
    kFlock3,
    kFlock4,
    kFlockLoose,                    // anywhere in a volume, if the level object names one
    kFlockDiamond,                  // the game's message for it: "diamond formation has %d obj!"
    kFlockWedge,                    // kFlockRows
    kNumFlockFormations
};

// Where a member is while it has no object, away from the leader.
struct FlockSpot {
    Vec3 mPos;
    f32 mShotWait;                  // +0x0C: seconds, of its gun
    u8 mLook;                       // +0x10: what is drawn for it
    u8 mHealth;                     // +0x11: 0: it is gone
};
CHECK_SIZEOF(FlockSpot, 0x14);

struct ObjFlock : AiMovingObject {
    enum {                                                          // mFlags
        kAlwaysLooks = 0x1,         // the members look where they fly although their places are near
        kSteady = 0x2,
        kDodgeUp = 0x4,
        kPasses = 0x8,              // it overtakes its target after a while and comes back from the front
        kStartsAgain = 0x10,        // beside the player's craft when that comes back
        kPlayerLost = 0x20,
        kMayStop = 0x40,            // to keep the distance, instead of mLowSpeed
        kStopped = 0x80             // it stands until FlockTakeOff
    };
    enum Phases { kFollow, kClimb, kOver, kAttack, kPass, kHalt };  // what it does with its target: guesses
    enum SpotUse { kNoSpots, kSpots, kChanging };

    s8 mPhase;                      // +0x128
    u8 x129_;
    u16 mCount;                     // +0x12A: at the start
    u16 mLeft;                      // +0x12C
    AiMovingObject** mMembers;      // +0x130: null for one that is gone
    u8* mOrder;                     // +0x134: the members by x or z, null for up to 10 of them
    u8* mRanks;                     // +0x138: where each one is in mOrder
    bool mByX;                      // +0x13C
    s8 mPlane;                      // +0x13D: AiGround's
    bool mLeaderWaits;              // +0x13E: one of the others is in its way
    u8 mFlags;                      // +0x13F
    u8 mFormation;                  // +0x140
    u8 mNextFormation;              // +0x141: while it changes, else kNumFlockFormations
    u8 x142_;
    f32 mChangeTime;                // +0x144: seconds left
    s32 mSplit;                     // +0x148
    f32 mChase;                     // +0x14C: how close it follows its target on its path, 0: it leaves the path
    ObjectId mTarget;               // +0x150
    f32 mLowSpeed;                  // +0x154
    f32 mHighSpeed;                 // +0x158
    f32 mSpeed;                     // +0x15C
    f32 mAcceleration;              // +0x160
    f32 mMemberTurn;                // +0x164: AiGenericMove's mMostTurn
    const LevelObject* mVolume;     // +0x168: or the path, null for none
    f32 mSpacing;                   // +0x16C
    f32 mHalfSpacing;               // +0x170
    f32 mHalfSize;                  // +0x174: of the formation, 0 for where it doesn't count
    f32 mTimer;                     // +0x178
    Vec3 mPoint;                    // +0x17C: in the volume, where the leader is going
    f32 mTurnFactor;                // +0x188
    FlockSpot* mSpots;              // +0x18C: null unless the members can do without objects
    const LevelFlock* mFlockRecord; // +0x190
    Vec3 mLeast;                    // +0x194: a box around all members that have spots
    Vec3 mMost;                     // +0x1A0
    u8 mSpotUse;                    // +0x1AC: a SpotUse
    s32 mFlagNumber;                // +0x1B0: 0 for none; flags of the level have 0x80 added
    u8 mDodgeChance;                // +0x1B4: out of 256
    f32 mMostTurn;                  // +0x1B8
    f32 mAttackTurn;                // +0x1BC: AiGenericMoveTowards' mostTurn
};
CHECK_OFFSETOF(ObjFlock, mMembers, 0x130);
CHECK_OFFSETOF(ObjFlock, mFormation, 0x140);
CHECK_OFFSETOF(ObjFlock, mSpots, 0x18C);
CHECK_OFFSETOF(ObjFlock, mMostTurn, 0x1B8);
CHECK_SIZEOF(ObjFlock, 0x1C0);

// kFlockRows: which members stand in each row; the leader is not counted.
struct FlockRow {
    s8 mSize;
    s8 mFirst;
    s8 mLast;
};
enum { kNumFlockRows = 6 };
extern const FlockRow kFlockRows[kNumFlockRows];

bool FlockLoad();                                           // for LevelLoadKind: false, there is nothing to load
WObject* FlockNew();
void FlockDestroy(ObjFlock* flock);
bool FlockInit(ObjFlock* flock, LevelFlock* record);         // false: it has no members
ObjFlock* FlockDelete(ObjFlock* flock, s16 how);
// Makes the members' objects. how: 0 from their spots, 1 the first time (only the leader if there are spots), others at
// their places in the formation, by FlockPlaceMember.
void FlockMakeMembers(ObjFlock* flock, s32 how);
s32 FlockRowOf(s32 member);                                 // kFlockRows; 6 for those behind the last one

// src/Game/FlockMove.cpp
struct HitInfo;
s32 FlockLeaderOf(const ObjFlock* flock, s32 member, s32 formation);        // whose place it keeps its own to
// Puts a new member, or its spot, where it begins; with the leader itself nothing but a loose one changes.
void FlockPlaceMember(ObjFlock* flock, s32 member, AiMovingObject* object);
// Where a member should be. move: null for no wobble; matrix, place: of the one it follows, may be null.
void FlockFindPlace(ObjFlock* flock, f32* x, f32* y, f32* z, s32 member, AiMove* move, s32 formation, Mtx34* matrix,
                    Placement* place);
void FlockUpdate(ObjFlock* flock);
enum FlockMoveFlags { kFlockLooks = 0x1, kFlockHeadingGiven = 0x4 };
// Flies a member to its place around the others. pitch, heading: of the flock's path; turn: the most; now: its own heading.
void FlockMoveMember(ObjFlock* flock, AiMovingObject* object, u32 flags, s32 member, f32 x, f32 y, f32 z, f32 dt, f32 most,
                     f32 heading, f32 low, f32 pitch, f32 turn, f32 acceleration, f32 now);
void FlockMoveMemberLevel(ObjFlock* flock, AiMovingObject* object, u32 flags, s32 member, f32 x, f32 z, f32 dt, f32 most,
                          f32 heading, f32 low, f32 pitch, f32 turn, f32 acceleration, f32 now);    // on the ground
void FlockFindBox(ObjFlock* flock);
void FlockRemove(ObjFlock* flock, WObject* object);
void FlockRemoveMember(ObjFlock* flock, s32 member);        // after the leader another member leads
void FlockRandomPoint(ObjFlock* flock, Vec3* out);          // in the volume
void FlockSetVolume(ObjFlock* flock, const LevelObject* volume);            // and stops following a path
s32 FlockDamage(ObjFlock* flock, HitInfo* hit);             // only the kinds from 7 on, for all members
void FlockDraw(ObjFlock* flock, s32 pass);
void FlockSetFormation(ObjFlock* flock, u8 formation);
void FlockSetWings(ObjFlock* flock, s32 closed);
void FlockSetPathSpeed(ObjFlock* flock, f32 speed, f32 seconds);
void FlockSetTurnSpeed(ObjFlock* flock, f32 speed);         // these three: of its members
void FlockSetLowSpeed(ObjFlock* flock, f32 speed);
void FlockSetHighSpeed(ObjFlock* flock, f32 speed);
void FlockWaitFor(ObjFlock* flock, s32 flag);               // it stands until the flag is set
bool FlockMayMove(const ObjFlock* flock);
bool FlockTestFlag(s32 flag);                               // a flag of the mission
bool FlockIsStopped(const ObjFlock* flock);
void FlockLeadAttack(ObjFlock* flock);                      // gives the leader the numbers for an attack,
void FlockLeadPath(ObjFlock* flock);                        // and for its path
void FlockToSpots(ObjFlock* flock);                         // it is far away: only the leader stays an object
void FlockToObjects(ObjFlock* flock);
void FlockAttack(ObjFlock* flock, s32 more, ObjectId target);
void FlockAttackKind(ObjFlock* flock, s32 more, s32 kind);  // the nearest one
void FlockForgetTarget(ObjFlock* flock);                    // back to its path
void FlockRetreat(ObjFlock* flock);                         // the wing's orders
void FlockDefend(ObjFlock* flock);
void FlockTakeOff(ObjFlock* flock, f32 wait);
void FlockJoin(ObjFlock* flock, ObjFlock* other);           // its members go into the other one
void AiGenericMoveDodge(AiGenericMove* move);               // the next three have to do with one object only
void AiDodge(AiGenericMove* move, s32 wobbled, f32 ahead);
void AiHalt(AiGenericMove* move);
void FlocksHit(const HitInfo* hit);                         // for the spots, as they are no objects
void FlocksHitWithin(const HitInfo* hit, f32 radius, bool kill);
