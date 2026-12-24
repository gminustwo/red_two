#pragma once

#include "Engine/Camera.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// Every object is in several lists: all objects of its priority, and one for each kind it belongs to. The nodes of all
// lists come from one pool. An ObjectId is the handle of a node too, one in no list, which holds the object's slot.

// A node's handle: its number in the lower half; the upper half counts how often the node was given back.
struct ObjectNode {
    u16 mNext;
    u16 mPrev;
    u32 mData;              // a WObject* in the lists of all objects, an ObjectId in the lists of kinds, a slot for an id
};

struct NodePool {
    ObjectNode* mNodes;
    u16* mCounts;
    u16 mFirst;             // free ones
    u16 mLast;
};

enum { kNoNode = 0xFFFF };

struct ObjectList;
void ListClear(ObjectList* list);

struct ObjectList {
    u16 mFirst;
    u16 mLast;
    u32 mNone;              // what an empty node holds: ListPurge takes those out

    void Init(u32 none) {
        mFirst = mLast = kNoNode;
        mNone = none;
    }
#ifdef __MWERKS__
    ~ObjectList();          // ListDelete; gObjects is destroyed when the program ends
#endif
};

struct SlotLink {           // a ring of free slots
    u16 mNext;
    u16 mPrev;
};

// A slot's handle: its number in the lower 14 bits, the count above.
struct SlotPool {
    SlotLink* mLinks;
    WObject** mObjects;     // +0x04
    u16 mFirst;             // +0x08
    u16 mFree;              // +0x0A
    u16* mCounts;           // +0x0C
};

enum {
    kNumPriorities = 16,
    kNumObjectKinds = 59    // also ends a list of kinds
};

struct ObjectRegistry {
    void* mMemory;
    ObjectList mAll[kNumPriorities];        // +0x004
    ObjectList mKinds[kNumObjectKinds];     // +0x084
    ObjectList mNew;                        // +0x25C: not updated yet
    SlotPool mSlots;                        // +0x264
    NodePool mNodes;                        // +0x274
};
CHECK_OFFSETOF(ObjectRegistry, mNew, 0x25C);
CHECK_OFFSETOF(ObjectRegistry, mSlots, 0x264);
CHECK_SIZEOF(ObjectRegistry, 0x280);

// A walk over the objects of a kind.
struct KindWalk {
    u16 mNode;
};

// A walk over all objects.
struct ObjectWalk {
    s8 mPriority;
    bool mDone;
    u16 mNode;
};

// What ObjectsFind looks for.
enum {
    kSearchCone = 0,
    kSearchCylinder = 1,
    kSearchShape = 0xFF,        // the bits with one of these two
    kSearchNearestFirst = 0x100,
    kSearchOrder = 0xFF00       // the bits with that
};
struct ObjectSearch {
    u32 mHow;
    f32 mNear;              // nothing nearer than this; a cylinder takes it for (distance times the length of dir), squared
    f32 mWidth;             // +0x08: a cylinder's radius, or the cosine a cone's directions stay below
    f32 mCosine;            // +0x0C: the cosine they stay above
};

struct ObjectFound {
    ObjectId mId;
    f32 mDistance;          // squared, or from 0 to 1 along a cylinder
};
struct ObjectsFound {
    ObjectFound* mFound;
    s32 mCount;
};

extern ObjectRegistry gObjects;
extern f32 gObjectDelta;            // the update's time step
extern Camera* gObjectCamera;
extern s32 gObjectPriority;         // for the objects made next
extern u32 gObjectFrame;
extern s32 gMaxObjects;

u32 NodeTake();                                         // -> a handle
void NodeGive(u16 node);
u16 ListRemove(ObjectList* list, u16 node);             // -> the next one
void ListPurge(ObjectList* list);                       // takes the empty nodes out
u32 ListAddFirst(ObjectList* list, u32 data);
u32 ListAddLast(ObjectList* list, u32 data);

bool ObjectsOpen(s32 maxObjects, u32 maxNodes);          // true
bool ObjectsClose();                                    // false while there are objects
void ObjectsPurge();                                    // the lists of kinds, each frame
void ObjectsSetCamera(Camera* camera);
void ObjectsUpdate(s32 kind, f32 dt);
void ObjectsUpdateNew(f32 dt);                          // the first update of the new ones
void ObjectsDraw(s32 kind, s32 pass);
WObject* ObjectById(ObjectId id);
bool ObjectExists(ObjectId id);
s32 ObjectSide(ObjectId id);
Placement* ObjectPlace(ObjectId id);
ObjectId ObjectsFirst(s32 kind, KindWalk* walk);             // these two leave paused objects out
ObjectId ObjectsNext(KindWalk* walk);
void ObjectsPause(bool pause, const ObjectId* ids, s32 count);
void ObjectDeleteById(ObjectId id);                     // later, if it is being updated
void ObjectDelete(WObject* object);
bool ObjectsDeleteAll();                                // false if some are left
WObject* ObjectWalkFirst(ObjectWalk* walk);
WObject* ObjectWalkNext(ObjectWalk* walk);

WObject* WObjectDelete(WObject* object, s16 how);       // the destructor
void ObjectsMakeRoom();
void* WObjectNew(u32 size);                             // operator new and delete
void WObjectFree(void* memory);
void WObjectInit(WObject* object);                      // from the constructors: registers it
void WObjectMove(WObject* object);                      // on by its speed
void WObjectSetAsleep(WObject* object, bool asleep);
bool WObjectFindSphere(WObject* object, ObjectSphere* out);
bool WObjectIs(const WObject* object, s32 kind);
bool WObjectIsAny(const WObject* object, const s32* kinds, s32 count);
s32 WObjectKindOf(const WObject* object, u32 node);     // -1 if the node is none of its
u32 WObjectAddKind(WObject* object, s32 kind);          // -> the node, -1 if it has 12 already
void WObjectRemoveNode(WObject* object, u32 node);
void WObjectRemoveKind(WObject* object, s32 kind);
WObject* ObjectResolve(ObjectId id);                    // null if it is gone

// These write the ids they find and return how many, `most` at most. dir reaches as far as the search does. A list of kinds
// ends with kNumObjectKinds, one of ids with kNoObject.
s32 ObjectsFind(ObjectId* out, s32 most, const Placement* from, const Vec3* dir, const ObjectSearch* search, const s32* kinds);
s32 ObjectsFindAmong(ObjectId* out, s32 most, const Placement* from, const Vec3* dir, const ObjectSearch* search,
                     const ObjectId* ids);
s32 ObjectsWithin(ObjectId* out, s32 most, const Placement* from, const s32* kinds, f32 distance);
s32 ObjectsByDistance(ObjectId* out, s32 most, const Placement* from, const s32* kinds);        // the nearest first
s32 ObjectsSortByDistance(ObjectId* out, s32 most, const Placement* from, const ObjectId* ids);

void ObjectsSort(ObjectsFound* found, s32 first, s32 last);
void FindInCylinder(ObjectsFound* found, ObjectId id, const Placement* from, const Vec3* dir, f32 nearSq, f32 lengthSq,
                    f32 widthSq);
void FindInCone(ObjectsFound* found, ObjectId id, const Placement* from, const Vec3* dir, const ObjectSearch* search, f32 nearSq,
                f32 lengthSq);
