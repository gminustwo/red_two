#include "Game/Flock.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/Ai.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiMoving.hpp"
#include "Game/AiObjects.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/LevelKinds.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjBloke.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/WorldDummy.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

// The rest of the same source file is Game/FlockMove.cpp.

extern const u32 lbl_7FDCE3E4[];    // OBJflock
extern const TypeInfo gTypeWObjectOfFlock, gTypeAiMovingOfFlock;
extern const TypeInfo gTypeBlokeOfFlock, gTypeSnowSpeederOfFlock, gTypeAtptOfFlock, gTypeAtstOfFlock;

#define IS_A(object, type) fn_8004DDF8(object, 0x80, &type, &gTypeAiMovingOfFlock, 0)

const FlockRow kFlockRows[kNumFlockRows] = {{0, 0, 0}, {2, 1, 3}, {4, 4, 8}, {6, 9, 14}, {8, 16, 24}, {10, 25, 35}};

static inline LevelObject* FindSpawn(u32 ref) {
    const u32 number = ref & 0xFFFF;
    if (number == 0 || number == 0xFFFF || (ref >> 16 & 0xFF) != 0) return nullptr;
    LevelObject* const object = gLevel.mData->mObjects[number - 1];
    if (object->mClass == 0) return object;
    return nullptr;
}

static inline AiGenericMove* NewMove() {
    AiGenericMove* const move = static_cast<AiGenericMove*>(MemNew(sizeof(AiGenericMove)));
    if (move) SetTable(move, 0x74, lbl_7FDCD2F0);
    return move;
}

static inline AiMovingFace* Face(AiMovingObject* object) { return reinterpret_cast<AiMovingFace*>(object); }

struct NewFlock : NewMoving {
    TABLE(NewFlock)
    u8 x128_[0x98];

    NewFlock() { SET_TABLE(lbl_7FDCE3E4); }
};
CHECK_SIZEOF(NewFlock, sizeof(ObjFlock));

WObject* FlockNew() {
    NewFlock* const flock = new NewFlock;
    return reinterpret_cast<WObject*>(flock);
}

void FlockDestroy(ObjFlock* flock) {
    flock->mSpotUse = ObjFlock::kChanging;
    if (flock->mMembers) {
        for (s32 i = 0; i < flock->mCount; i++)
            if (flock->mMembers[i]) ObjectDelete(flock->mMembers[i]);
        HeapFree(flock->mMembers);
    }
    if (flock->mOrder) HeapFree(flock->mOrder);
    if (flock->mSpots) HeapFree(flock->mSpots);
    AiMoveDestroy(&flock->mMoving);
    AiObjectDestroy(flock);
    DeleteObject(flock);
}

// The number as FlockTestFlag takes it
static inline s32 FlagNumber(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF) return 0;
    if ((ref >> 16 & 0xFF) == 3) return ref & 0xFFFF;
    if ((ref >> 16 & 0xFF) == 1) return (ref & 0xFFFF) + 0x80;
    return 0;
}

static inline LevelObject* RecordOf(u32 ref) {
    const u32 number = ref & 0xFFFF;
    if (number == 0 || number == 0xFFFF || (ref >> 16 & 0xFF) != 0) return nullptr;
    return gLevel.mData->mObjects[number - 1];
}

bool FlockInit(ObjFlock* flock, LevelFlock* record) {
    s32 i;
    flock->mSpots = nullptr;
    flock->mFlockRecord = record;
    flock->mMembers = nullptr;
    flock->mOrder = nullptr;
    flock->mRanks = nullptr;
    flock->mByX = false;
    flock->mChangeTime = 0.0f;
    flock->mNextFormation = kNumFlockFormations;
    flock->mPhase = ObjFlock::kFollow;
    flock->mFlagNumber = FlagNumber(record->mFlag);
    flock->x142_ = 0;
    PlacementReset(&flock->mPlace);
    flock->mHealth = 1;
    AiObjectInit(flock, flock, record);
    AiMoveInit(&flock->mMoving, flock, record);
    WObjectAddKind(flock, 0);
    WObjectAddKind(flock, 0x33);
    flock->mTimer = 0.0f;
    flock->mPoint.x = 0.0f;
    flock->mPoint.y = 0.0f;
    flock->mPoint.z = 0.0f;
    flock->mCount = record->mCount;
    flock->mLeft = flock->mCount;
    flock->mVolume = RecordOf(record->mPath);
    flock->mFormation = record->mFormation;
    if (flock->mFormation == kFlockV || flock->mFormation == kFlock2)
        flock->mSplit = flock->mCount >> 1;
    else
        flock->mSplit = record->mSplit;
    if (flock->mFormation == kFlockDiamond && flock->mCount > 4) {
        LogPrintf("Error! diamond formation has %d obj!\n", flock->mCount);
        flock->mCount = 4;
    }
    flock->mPlane = s8(record->x14c_);
    flock->mSpacing = record->mSpacing;
    flock->mHalfSpacing = 0.5f * record->mSpacing;
    flock->mMostTurn = 0.016683351f * (0.017453292f * record->xf4_);
    flock->mAttackTurn = 0.016683351f * (0.017453292f * record->xf8_);
    flock->mFlags = 0;
    if (record->x108_) flock->mFlags |= ObjFlock::kSteady;
    if (record->x10c_) flock->mFlags |= ObjFlock::kDodgeUp;
    if (record->x11c_) flock->mFlags |= ObjFlock::kMayStop;
    if (record->x134_) flock->mFlags |= ObjFlock::kPasses;
    if (record->x138_) flock->mFlags |= ObjFlock::kStartsAgain;
    if (flock->mFlockRecord->mNoFire) flock->mFlags |= ObjFlock::kStopped;
    flock->mDodgeChance = record->x100_;
    flock->mChase = record->x104_;
    flock->mTurnFactor = record->mTurnFactor;
    if (0.0f != flock->mChase && flock->mChase < 45.0f) flock->mChase = 45.0f;
    flock->mTarget = kNoObject;
    const LevelObject* const member = FindSpawn(record->mMember);
    if (!member) {
        ObjectDelete(flock);
        return false;
    }
    if (flock->mCount > 10) {
        flock->mOrder = static_cast<u8*>(HeapAlloc(flock->mCount * 2, 0));
        if (flock->mOrder) {
            flock->mRanks = flock->mOrder + flock->mCount;
            for (i = 0; i < flock->mCount; i++) {
                flock->mOrder[i] = i;
                flock->mRanks[i] = i;
            }
        }
    }
    flock->mMembers = static_cast<AiMovingObject**>(HeapAlloc(flock->mCount * sizeof(AiMovingObject*), 0));
    if (!flock->mMembers) {
        ObjectDelete(flock);
        return false;
    }
    for (i = 0; i < flock->mCount; i++) flock->mMembers[i] = nullptr;
    const LevelSpeed* const speed = LevelObjectSpeed(record);
    if (speed) {
        flock->mMemberTurn = 0.016683351f * (0.017453292f * speed->mTurn);
        flock->mLowSpeed = speed->mLowSpeed;
        flock->mHighSpeed = speed->mHighSpeed;
        flock->mAcceleration = 0.016683351f * speed->mAcceleration;
    } else {
        flock->mMemberTurn = 0.016683351f;
        flock->mLowSpeed = 5.0f;
        flock->mHighSpeed = 100.0f;
        flock->mAcceleration = 10.0f;
    }
    u8 spots = false;               // for the kinds that can be drawn without an object
    if (member->mKind == kObjRebelSnowTrooper || member->mKind == kObjRebelPilot || member->mKind == kObjRebelAssaultTrooper ||
        member->mKind == kObjImperialSnowTrooper || member->mKind == kObjImperialStormDancer ||
        member->mKind == kObjImperialStormTrooper || member->mKind == kObjImperialOfficer ||
        member->mKind == kObjImperialTiePilot || member->mKind == kObjWomprat)
        spots = true;
    if (flock->mCount == 1) spots = false;
    if (!spots) {
        flock->mSpots = nullptr;
        flock->mSpotUse = ObjFlock::kNoSpots;
    } else {
        flock->mSpots = static_cast<FlockSpot*>(HeapAlloc(flock->mCount * sizeof(FlockSpot), 0));
        flock->mSpotUse = ObjFlock::kSpots;
    }
    FlockMakeMembers(flock, 1);
    if (flock->mSpots) {
        flock->mSpots[0].mPos.x = 0.0f;
        flock->mSpots[0].mPos.y = 0.0f;
        flock->mSpots[0].mPos.z = 0.0f;
        u8 look;
        if (member->mKind == kObjRebelSnowTrooper)
            look = kLookRebelSnow;
        else if (member->mKind == kObjRebelPilot)
            look = kLookRebelPilot;
        else if (member->mKind == kObjRebelAssaultTrooper)
            look = kLookRebelAssault;
        else if (member->mKind == kObjImperialStormTrooper)
            look = kLookStorm;
        else if (member->mKind == kObjImperialStormDancer)
            look = kLookDancer;
        else if (member->mKind == kObjImperialOfficer)
            look = kLookOfficer;
        else if (member->mKind == kObjImperialTiePilot)
            look = kLookTiePilot;
        else if (member->mKind == kObjWomprat)
            look = kLookWomprat;
        else
            look = kLookImperialSnow;
        const AiFiringObject* const leader = static_cast<const AiFiringObject*>(flock->mMembers[0]);
        for (i = 0; i < flock->mCount; i++) {
            FlockPlaceMember(flock, i, nullptr);
            flock->mSpots[i].mShotWait = RandomFloatUpTo(leader->mGun.mBurstWait);
            flock->mSpots[i].mLook = look;
            flock->mSpots[i].mHealth = flock->mMembers[0]->mHealth;
        }
        WObjectAddKind(flock, 0x23);
        void (*const handler)(const HitInfo*) = FlocksHit;
        WorldDummySetHandler(handler);
    }
    if (flock->mFormation == kFlockLoose && flock->mVolume) flock->mPlace.mPos = flock->mMembers[0]->mPlace.mPos;
    if (record->x144_) {
        switch (flock->mFormation) {
        case kFlockV:
        case kFlock2: flock->mHalfSize = ((flock->mCount + 1) >> 1) * flock->mSpacing; break;
        case kFlock1: flock->mHalfSize = 0.0f; break;
        case kFlock3: flock->mHalfSize = flock->mSplit * flock->mSpacing; break;
        case kFlock4: flock->mHalfSize = ((flock->mCount + 3) >> 2) * flock->mSpacing; break;
        case kFlockLoose: flock->mHalfSize = 0.5f * (flock->mSpacing * fn_7FC8E954(flock->mCount)); break;
        case kFlockDiamond: flock->mHalfSize = 2.0f * flock->mSpacing; break;
        case kFlockWedge:
            i = FlockRowOf(flock->mCount - 1) + 1;
            flock->mHalfSize = i * flock->mSpacing;
            break;
        }
    } else {
        flock->mHalfSize = 0.0f;
    }
    return true;
}

bool FlockLoad() { return false; }

ObjFlock* FlockDelete(ObjFlock* flock, s16 how) {
    if (flock) {
        SetTable(flock, 0x80, lbl_7FDCE3E4);
        CloseMoving(reinterpret_cast<AiMovingObject*>(flock));
        if (how > 0) WObjectFree(flock);
    }
    return flock;
}

void FlockMakeMembers(ObjFlock* flock, s32 how) {
    f32 bank;
    const LevelSpeed* const speed = LevelObjectSpeed(flock->mFlockRecord);
    if (speed) {
        bank = 0.017453292f * speed->mBank;
        flock->mSpeed = speed->mSpeed;
    } else {
        bank = 1.0f;
        flock->mSpeed = 50.0f;
    }
    AiMove* moving;
    s32 i;
    s32 failed = 0;
    s8 known = 0;
    u32 flags;
    const f32 wobbleSpeed = flock->mFlockRecord->mWobbleSpeed;
    const s32 wings = flock->mFlockRecord->mWings;
    LevelObject* const record = FindSpawn(reinterpret_cast<const u32*>(flock->mFlockRecord)[0xE0 / 4]);
    if (!record) {
        ObjectDelete(flock);
        return;
    }
    flags = 0;
    for (i = 0; i < flock->mCount; i++) {
        if (i == 0 && how != 1) continue;
        if (flock->mSpots && flock->mSpots[i].mHealth == 0 && how != 1) continue;
        const ObjectId id = LevelObjectSpawn(record);
        if (id != kNoObject) {
            AiMovingObject* const member =
                static_cast<AiMovingObject*>(fn_8004DDF8(ObjectById(id), 0x80, &gTypeAiMovingOfFlock, &gTypeWObjectOfFlock, 0));
            flock->mMembers[i - failed] = member;
            member->mPlace = flock->mPlace;
            if (how != 0) {
                FlockPlaceMember(flock, i - failed, member);
            } else {
                if (how != 1) {
                    member->mPlace.mAxis.z = flock->mMembers[0]->mPlace.mAxis.z;
                    member->mPlace.mAxis.y = flock->mMembers[0]->mPlace.mAxis.y;
                    member->mPlace.mAxis.x = flock->mMembers[0]->mPlace.mAxis.x;
                    static_cast<AiFiringObject*>(member)->mGun.mBurstWait =
                        RandomFloatUpTo(static_cast<AiFiringObject*>(member)->mGun.mBurstWait);
                }
                VecAdd(&member->mPlace.mPos, &flock->mSpots[i].mPos, &flock->mMembers[0]->mPlace.mPos);
            }
            moving = reinterpret_cast<AiMove*>(member);
            if (moving) moving = &reinterpret_cast<AiMovingObject*>(moving)->mMoving;
            moving->mState->x0c_ = kMoveFlock;
            moving->mState->mFlock = flock;
            moving->mState->mMove = NewMove();
            moving->mState->mMove->Init(member, 0, 0);
            moving->mState->mMove->mMostTurn = 1.2f * flock->mMemberTurn;
            moving->mState->mMove->mMostBank = bank;
            moving->mState->mMove->mTurnSpeed = flock->mSpeed;
            moving->mState->mMove->mLowSpeed = flock->mLowSpeed;
            moving->mState->mMove->mHighSpeed = 1.2f * flock->mHighSpeed;
            moving->mState->mMove->mAcceleration = 3.0f * flock->mAcceleration;
            moving->mState->mMove->mWobbleSize = 3.0f;
            moving->mState->mMove->xd8_ = wobbleSpeed;
            moving->mState->mMove->mWobble = flock->mFlockRecord->mWobble;
            if (flock->mFlockRecord->mLevel) {
                moving->mState->mMove->mFlags |= kMoveLevel;
                if (0.0f != flock->mFlockRecord->x118_)
                    Face(member)->x7c_(RandomFloatRange(flock->mFlockRecord->x114_, flock->mFlockRecord->x118_));
            }
            if (!(flock->mFlags & ObjFlock::kStopped)) member->mPlace.x3c_ = flock->mSpeed;
            VecScale(&member->mPlace.x30_, &member->mPlace.mAxis.z, member->mPlace.x3c_);
            if (wings == 1) Face(member)->CloseWings(1, 1.0f);
            if (!known) {
                if (IS_A(member, gTypeBlokeOfFlock)) {
                    flags = kMoveNoFall | kMoveNoSparks | kMoveNoHits | kMoveJustGone;
                    if (flock->mCount == 1 && gGame.mMission == 7) flags |= 0x800;
                } else if (IS_A(member, gTypeSnowSpeederOfFlock)) {
                    flags = kMoveHover;
                } else if (IS_A(member, gTypeAtptOfFlock)) {
                    flags = kMoveNoHits;
                } else if (IS_A(member, gTypeAtstOfFlock)) {
                    flags = kMoveNoHits;
                }
                if (flock->mFlockRecord->mNoFire) flags |= kMoveNoFire;
                known = 1;
            }
            moving->mState->mMove->mFlags |= flags;
        } else {
            failed++;
        }
        if (i == 0 && flock->mSpots && how == 1) break;
    }
    flock->mLeft -= failed;
    if (flock->mLeft == 0) {
        ObjectDelete(flock);
        return;
    }
    FlockLeadPath(flock);
    flock->mSide = flock->mMembers[0]->mSide;
}

s32 FlockRowOf(s32 member) {
    s32 row;
    for (row = 0; row < kNumFlockRows; row++)
        if (member >= kFlockRows[row].mFirst && member <= kFlockRows[row].mLast) break;
    return row;
}
