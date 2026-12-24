#pragma once

#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "Game/AiMoving.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/SimpleObjects.hpp"
#include "Game/VolFog.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// What the files of the objects that the game itself moves repeat: how a class derived from theirs is made and deleted, and
// small helpers.

// The tables of virtual functions
extern const u32 lbl_7FDCD0FC[];        // of the part all AI objects have
extern const u32 lbl_7FDCD4B8[];        // AiGenericMovingObject
extern const u32 lbl_7FDCD41C[];        // AiGenericMovingFiringObject
extern const u32 lbl_7FDCD378[];        // AiGenericMovingFiringObjectWithWings
extern const u32 lbl_7FDCDAE4[];        // OBJsimple
extern const u32 lbl_7FDCDA68[];        // OBJsimpleAI

// The compiler's form of destructors, those of the base classes. In a class's own, how > 0 frees the memory as well.
// The casts back and forth keep the game's compiler from joining the stores.
static inline void CloseAi(ObjectFront* object) {
    if (object) {
        object->mTable = lbl_7FDCD0FC;
        WObjectDelete(reinterpret_cast<WObject*>(object), 0);
    }
}
static inline void CloseMoving(AiMovingObject* object) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCD4B8);
        CloseAi(reinterpret_cast<ObjectFront*>(object));
    }
}
static inline void CloseFiring(ObjectFront* object) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCD41C);
        CloseMoving(reinterpret_cast<AiMovingObject*>(object));
    }
}
// The same for the files where the destructor of the AI part (VolFogObjectDelete) is called, not expanded.
static inline void CloseMovingByCall(ObjectFront* object) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCD4B8);
        VolFogObjectDelete(reinterpret_cast<WObject*>(object), 0);
    }
}
static inline void CloseFiringByCall(AiFiringObject* object) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCD41C);
        CloseMovingByCall(reinterpret_cast<ObjectFront*>(object));
    }
}
static inline void CloseWingedByCall(ObjectFront* object) {
    if (object) {
        object->mTable = lbl_7FDCD378;
        CloseFiringByCall(reinterpret_cast<AiFiringObject*>(object));
    }
}
static inline void CloseSimple(ObjectFront* object) {
    if (object) {
        object->mTable = lbl_7FDCDAE4;
        WObjectDelete(reinterpret_cast<WObject*>(object), 0);
    }
}
static inline void CloseSimpleAi(ObjectFront* object) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCDA68);
        CloseAi(object);
    }
}

// The objects as their constructors see them
#ifndef AI_CALLED
#define AI_CALLED                       // a file whose copy of the game calls NewAi's defines it for clang
#endif
struct NewAi : NewObject {
    TABLE(NewAi)
    u8 xe0_[0x18];
    u32 mBehaviorNode;                  // +0xF8
    u32 mSideNode;
    u8 x100_[0xC];

    AI_CALLED NewAi() {
        SET_TABLE(lbl_7FDCD0FC);
        mSideNode = 0xFFFFFFFF;
        mBehaviorNode = 0xFFFFFFFF;
    }
};
CHECK_SIZEOF(NewAi, sizeof(AiObject));
struct NewMoving : NewAi {
    TABLE(NewMoving)
    AiMove mMoving;

    NewMoving() { SET_TABLE(lbl_7FDCD4B8); }
};
CHECK_SIZEOF(NewMoving, sizeof(AiMovingObject));
struct NewFiring : NewMoving {
    TABLE(NewFiring)
    AiGun mGun;

    NewFiring() { SET_TABLE(lbl_7FDCD41C); }
};
CHECK_SIZEOF(NewFiring, sizeof(AiFiringObject));
struct NewWinged : NewFiring {
    TABLE(NewWinged)
    u8 x1dc_[0x18];

    NewWinged() { SET_TABLE(lbl_7FDCD378); }
};
CHECK_SIZEOF(NewWinged, sizeof(AiWingedObject));
struct NewSimple : NewObject {
    TABLE(NewSimple)
    u8 xe0_[0x3C];

    NewSimple() { SET_TABLE(lbl_7FDCDAE4); }
};
CHECK_SIZEOF(NewSimple, sizeof(ObjSimple));
struct NewSimpleAi : NewAi {
    TABLE(NewSimpleAi)
    u8 x10c_[0x34];

    NewSimpleAi() { SET_TABLE(lbl_7FDCDA68); }
};
CHECK_SIZEOF(NewSimpleAi, sizeof(ObjSimpleAi));

// Counts itself in x7c_ of an object for as long as it lives.
struct ObjectHold {
    WObject* volatile mObject;

    ObjectHold(WObject* object) : mObject(object) { mObject->x7c_++; }
    ~ObjectHold() { mObject->x7c_--; }
    void Release() { mObject->x7c_--; }
};

// Which of the lists 0x31 to 0x33 a level object's flags put it in: how far away it is still drawn, a guess.
static inline s32 RangeKind(u32 flags) {
    if (flags & 8) return 0x31;
    if (flags & 0x10) return 0x32;
    return 0x33;
}

// The end of the functions that take an object apart: its own destructor.
static inline void DeleteObject(WObject* object) {
    WObject* const it = object;
    if (it) it->mTable->Delete(it, 1);
}

static inline ObjectId GetId(const WObject* object) { return object->mId; }

static inline void SetRecordFlag(const AiObject* object, u32 flag) {
    const_cast<LevelObject*>(object->mRecord)->mFlags |= flag;
}

static inline void MarkWrecked(u32* flags) {
    if (!(*flags & 0x10000)) *flags |= 0x80000;
}

static inline const Vec3* HitSpot(const RayHit* where, const WObject* object) {
    return where ? &where->mSpot : &object->mPlace.mPos;
}

// Which way pieces fly: back to the shooter, away from what was hit, or up.
#define HIT_WAY(way, hit)                                                       \
    const Placement* shooter = ObjectPlace(hit->x00_);                          \
    if (shooter)                                                                \
        VecNeg(&way, &shooter->mAxis.z);                                        \
    else if (hit->mWhere)                                                       \
        way = hit->mWhere->mNormal;                                             \
    else                                                                        \
        way = gGame.x1d4_.mAxis.y

#define HIT_POS(pos, object, hit)                                               \
    Vec3 pos;                                                                   \
    if (hit->mWhere)                                                            \
        pos = hit->mWhere->mSpot;                                               \
    else                                                                        \
        pos = object->mPlace.mPos
