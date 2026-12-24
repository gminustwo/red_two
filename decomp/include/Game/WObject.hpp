#pragma once

#include "Game/Craft.hpp"
#include "types.h"

// The compiler's type information. The class names here are the game's own: WObject, AI, AIMOVE, OBJatat...
struct TypeInfo {
    const char* mName;
    const void* mBases;
};

// An object's handle: the lower half is its place in the table, the upper half tells apart what had the place before.
typedef u32 ObjectId;
const ObjectId kNoObject = 0xFFFFFFFF;

struct HitInfo;
struct ModelCorners;
struct WObject;
struct WObjectTable {
    const TypeInfo* mType;
    s32 mOffset;            // of the part with this table inside the complete object
    WObject* (*Delete)(WObject*, s16 how);      // +0x08: the destructor; how > 0 frees the memory too
    void (*Update)(WObject*);                   // +0x0C: once a frame
    void (*UpdateAsleep)(WObject*);             // +0x10: the same with kObjectAsleep
    void (*Draw)(WObject*, s32 pass);           // +0x14
    s32 (*Damage)(WObject*, HitInfo* hit);      // +0x18: what is left of its health; -1 here
    void (*Move)(WObject*);                     // +0x1C: on by its speed
    void (*Shift)(WObject*, bool alongAxes, const Vec3* way, bool); // +0x20: the last is not used here
    bool (*FindSphere)(WObject*, ObjectSphere* out);    // +0x24: around the model, where it is now; false without a model
    const ObjectSphere* (*GetSphere)(WObject*); // +0x28: the same; null without a model
    bool (*x2c_)(WObject*, Placement* out);     // where the model has something, see ModelTurnedBox
    bool (*GetBox)(WObject*, ModelCorners* out);    // +0x30: around the model, in its own space
    bool (*InView)(WObject*);                   // +0x34: of the camera; false without one
    f32 (*UpdateDistance)(WObject*);            // +0x38: to the camera
    s32 (*FindPoint)(WObject*, const Vec3* from, const Vec3* dir);  // +0x3C: where to shoot at it, for GetPoint; -1 for not at all
    bool (*GetPoint)(WObject*, s32 which, Vec3* out);   // +0x40: 0 is the middle, the only one here
    // +0x44: a cutscene takes it (scene) or leaves it alone; begins: false for the end and for objects without a part in it.
    // kind, number: the level object's, or an animation's number and -1
    bool (*x44_)(WObject*, bool scene, bool begins, s32 kind, s32 number);
    s32 (*SceneCue)(WObject*, u32, u32 cue, u32 value, f32 time);   // +0x48: an action of a cutscene, see SceneCue
    bool (*x4c_)(WObject*, bool on, const char* model);     // +0x4C: a detailed model for cutscenes; false if it has none
    void (*Destroy)(WObject*);                  // +0x50: none here, every class has its own
    void (*x54_)(WObject*, s32, ObjectId);      // AI and up
    void (*x58_)(WObject*, s32, s32 kind);      // AI and up: attacks the objects of this kind from now on, a guess
    void (*x5c_)(WObject*, s32, s32);           // AI and up
    bool (*Stunned)(WObject*, HitInfo* hit);    // +0x60: AI and up: an ion cannon took its shield; false: only the sparks
    void (*Recover)(WObject*);                  // +0x64: AI and up: that is over
};
CHECK_OFFSETOF(WObjectTable, Destroy, 0x50);
CHECK_OFFSETOF(WObjectTable, x54_, 0x54);
CHECK_OFFSETOF(WObjectTable, x5c_, 0x5C);

enum {
    kObjectUpdating = 0x1,  // it can't be deleted now
    kObjectDelete = 0x2,    // to be deleted after its update
    kObjectDeleting = 0x4,
    kObjectNew = 0x10,      // the next ObjectsUpdateNew is its first update
    kObjectAsleep = 0x20
};

// What everything in a level is made from. Craft is one too.
struct WObject {
    u32 mFlags;             // +0x00: 0x400000 a guess: left out of cutscenes, SceneCue does nothing for it
    u32 mFrame;             // +0x04: gObjectFrame of its last update
    s32 mSide;              // +0x08: a CraftSide; the scripts also set 3
    u32 mSlot;              // +0x0C: its place in the registry, with a count above the lower 14 bits
    u32 mNode;              // +0x10: in the list of all objects of its priority
    ObjectId mId;           // +0x14
    u32 mNodes[12];         // +0x18: in the lists of its kinds
    s32 mKinds[12];         // +0x48
    u8 mPriority;           // +0x78: 0 to 15; the lists are in this order, and lower ones make room first
    u8 mNumLists;           // +0x79: how many lists of objects it is in
    s16 mPaused;            // +0x7A: counts; the walks over the objects leave them out
    s16 x7c_;
    WObjectTable* mTable;   // +0x80
    Placement mPlace;       // +0x84
    u32 mModel;             // +0xC8: a handle, 0 for none
    f32 mDistance;          // +0xCC: from the camera
    Vec3 mToCamera;         // +0xD0
    bool xdc_;

    const ObjectSphere* GetSphere() { return mTable->GetSphere(this); }
};
CHECK_SIZEOF(WObject, 0xE0);
CHECK_OFFSETOF(WObject, mPriority, 0x78);
CHECK_OFFSETOF(WObject, mTable, 0x80);
CHECK_OFFSETOF(WObject, mPlace, 0x84);

struct AiGun;
struct QuadItem;
struct AiObject : WObject {     // the game's name for it: AI
    WObject* mSelf;         // +0xE0
    s32 mHealth;            // +0xE4: ObjectDamage takes from it
    AiGun* mGuns;           // +0xE8: a list, in Game/Ai.hpp
    const LevelObject* mRecord;     // +0xEC: what it was made from
    LevelObject* mGroup;    // +0xF0: the group that made it, a guess
    QuadItem* mRays;        // +0xF4: its place in the tree of objects that can be hit
    u32 mBehaviorNode;      // +0xF8: in the lists of kinds, see AiObjectSetBehavior
    u32 mSideNode;          // +0xFC: and see AiObjectChangeSide
    s32 mIonShield;         // +0x100: hits of ion cannons take from it
    f32 mStunTime;          // +0x104: seconds until it works again
    u8 mImmortal;           // +0x108: 1: its health comes back once, 2: it has
};
CHECK_OFFSETOF(AiObject, mHealth, 0xE4);
CHECK_OFFSETOF(AiObject, mRecord, 0xEC);
CHECK_SIZEOF(AiObject, 0x10C);

// The part of an object that moves along paths; it sits behind the AI part.
struct AiMover;
struct AiGenericMove;
struct ObjFlock;
struct AiMoveState {
    AiMover* mMover;
    AiGenericMove* mMove;   // +0x04: Game/AiMoving.hpp; may be null
    ObjFlock* mFlock;       // +0x08
    s32 x0c_;               // 1 in a flock, 4 while it falls; a guess
};
struct AiMove {
    WObject* mObject;       // whose part it is
    const LevelObject* mRecord;
    AiMoveState* mState;    // +0x08: its own
    AiMoveState mOwnState;
};
CHECK_SIZEOF(AiMove, 0x1C);

struct ObjCraftSelect;            // Game/CraftSelect.hpp

// One of the objects made from a level object.
struct LevelInstance {
    LevelInstance* mPrev;
    LevelInstance* mNext;
    ObjectId mObject;       // +0x08
};
