#include "Game/ObjectRegistry.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftParts.hpp"
#include "Game/NewObject.hpp"
#include "System/Arrays.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

#ifdef __MWERKS__
#define EXPANDED inline             // also called, so each is in the program as well
#else
#define EXPANDED inline __attribute__((used))
#endif

ObjectRegistry gObjects;
f32 gObjectDelta;
Camera* gObjectCamera;
bool lbl_80095D84;
s32 gObjectPriority;
u32 gObjectFrame;
s32 gMaxObjects;
u32 gMaxNodes;

const f32 kFarAway = 1e37f;

// ---- the nodes and the lists of them

u32 NodeTake() {
    u32 node = 0xFFFFFFFF;
    if (gObjects.mNodes.mFirst != kNoNode) {
        node = gObjects.mNodes.mFirst;
        if ((gObjects.mNodes.mFirst = gObjects.mNodes.mNodes[node].mNext) != kNoNode)
            gObjects.mNodes.mNodes[gObjects.mNodes.mFirst].mPrev = kNoNode;
        else
            gObjects.mNodes.mLast = kNoNode;
    }
    node |= gObjects.mNodes.mCounts[node] << 16;
    return node;
}

void NodeGive(u16 node) {
    if (gObjects.mNodes.mLast != kNoNode) {
        gObjects.mNodes.mNodes[node].mPrev = gObjects.mNodes.mLast;
        gObjects.mNodes.mNodes[gObjects.mNodes.mLast].mNext = node;
        gObjects.mNodes.mNodes[node].mNext = kNoNode;
        gObjects.mNodes.mLast = node;
    } else {
        gObjects.mNodes.mLast = node;
        gObjects.mNodes.mFirst = node;
        gObjects.mNodes.mNodes[node].mPrev = kNoNode;
        gObjects.mNodes.mNodes[node].mNext = kNoNode;
    }
    gObjects.mNodes.mCounts[node]++;
}

// The node of a handle, or kNoNode if it was given back since.
static inline u16 NodeOf(u32 handle) {
    u16 node = handle & 0xFFFF;
    if (node != kNoNode && handle >> 16 == gObjects.mNodes.mCounts[node]) return node;
    return kNoNode;
}

#ifdef __MWERKS__
ObjectList::~ObjectList() { ListClear(this); }
#else
ObjectList* ListDelete(ObjectList* list, s16 how) {
    if (list) {
        ListClear(list);
        if (how > 0) MemDelete(list);
    }
    return list;
}
#endif

void ListClear(ObjectList* list) {
    u16 node = list->mFirst;
    while (node != kNoNode) {
        const u16 next = gObjects.mNodes.mNodes[node].mNext;
        NodeGive(node);
        node = next;
    }
    list->mFirst = list->mLast = kNoNode;
}

u16 ListRemove(ObjectList* list, u16 node) {
    u16 prev;
    if ((prev = gObjects.mNodes.mNodes[node].mPrev) != kNoNode) gObjects.mNodes.mNodes[prev].mNext = gObjects.mNodes.mNodes[node].mNext;
    if (node == list->mLast) list->mLast = prev;
    const u16 next = gObjects.mNodes.mNodes[node].mNext;
    if (next != kNoNode) gObjects.mNodes.mNodes[next].mPrev = gObjects.mNodes.mNodes[node].mPrev;
    if (node == list->mFirst) list->mFirst = next;
    NodeGive(node);
    return next;
}

void ListPurge(ObjectList* list) {
    u16 node = list->mFirst;
    while (node != kNoNode) {
        if (list->mNone == gObjects.mNodes.mNodes[node].mData)
            node = ListRemove(list, node);
        else
            node = gObjects.mNodes.mNodes[node].mNext;
    }
}

u32 ListAddFirst(ObjectList* list, u32 data) {
    const u32 handle = NodeTake();
    u16 node = handle & 0xFFFF;
    gObjects.mNodes.mNodes[node].mData = data;
    gObjects.mNodes.mNodes[node].mNext = list->mFirst;
    if (list->mFirst != kNoNode) {
        gObjects.mNodes.mNodes[list->mFirst].mPrev = node;
        list->mFirst = node;
    } else {
        list->mLast = node;
        list->mFirst = node;
    }
    return handle;
}

u32 ListAddLast(ObjectList* list, u32 data) {
    const u32 handle = NodeTake();
    u16 node = handle & 0xFFFF;
    gObjects.mNodes.mNodes[node].mData = data;
    gObjects.mNodes.mNodes[node].mNext = kNoNode;
    gObjects.mNodes.mNodes[node].mPrev = list->mLast;
    if (list->mLast != kNoNode) {
        gObjects.mNodes.mNodes[list->mLast].mNext = node;
        list->mLast = node;
    } else {
        list->mFirst = node;
        list->mLast = node;
    }
    return handle;
}

// Before a node of the list, or at the end for kNoNode.
inline u32 ListAddBefore(ObjectList* list, u16 before, u32 data) {
    u32 handle;
    if (list->mFirst == kNoNode || before == list->mFirst) {
        handle = ListAddFirst(list, data);
    } else if (before == kNoNode) {
        handle = ListAddLast(list, data);
    } else {
        handle = NodeTake();
        u16 node = handle & 0xFFFF;
        gObjects.mNodes.mNodes[node].mData = data;
        gObjects.mNodes.mNodes[node].mNext = before;
        gObjects.mNodes.mNodes[gObjects.mNodes.mNodes[node].mPrev = gObjects.mNodes.mNodes[before].mPrev].mNext = node;
        gObjects.mNodes.mNodes[before].mPrev = node;
    }
    return handle;
}

// ---- all objects

#define WORDS(size) ((size) + 3 & ~3)

static inline void InitNodes() {
    gObjects.mNodes.mFirst = 0;
    gObjects.mNodes.mLast = gMaxNodes - 1;
    for (u32 i = 0; i < gMaxNodes; i++) {
        gObjects.mNodes.mNodes[i].mNext = i + 1;
        gObjects.mNodes.mNodes[i].mPrev = i - 1;
    }
    gObjects.mNodes.mNodes[0].mPrev = kNoNode;
    gObjects.mNodes.mNodes[gMaxNodes - 1].mNext = kNoNode;
}

bool ObjectsOpen(s32 maxObjects, u32 maxNodes) {
    gMaxObjects = maxObjects;
    gMaxNodes = maxNodes;
    const u32 links = WORDS(maxObjects * sizeof(SlotLink));
    const u32 slotCounts = WORDS(maxObjects * sizeof(u16));
    const u32 nodes = WORDS(maxNodes * sizeof(ObjectNode));
    const u32 nodeCounts = WORDS(maxNodes * sizeof(u16));
    u32 size = links + links;
    size += slotCounts;
    size += nodes;
    size += nodeCounts;
    u8* memory = static_cast<u8*>(HeapAlloc(size, 0x30106));
    gObjects.mMemory = memory;
    gObjects.mSlots.mLinks = reinterpret_cast<SlotLink*>(memory);
    u8* const objects = memory + links;
    gObjects.mSlots.mObjects = reinterpret_cast<WObject**>(objects);
    u8* const counts = objects + links;
    gObjects.mSlots.mCounts = reinterpret_cast<u16*>(counts);
    u8* const list = counts + slotCounts;
    gObjects.mNodes.mNodes = reinterpret_cast<ObjectNode*>(list);
    gObjects.mNodes.mCounts = reinterpret_cast<u16*>(list + nodes);

    // Only the first 4 bytes, as in the original; HeapAlloc has cleared it all.
    MemSet(gObjects.mSlots.mObjects, 0, sizeof(gObjects.mSlots.mObjects));
    MemSet(gObjects.mSlots.mCounts, 0, sizeof(gObjects.mSlots.mCounts));
    s32 i;
    for (i = 0; i < gMaxObjects; i++) {
        gObjects.mSlots.mLinks[i].mNext = i + 1;
        gObjects.mSlots.mLinks[i].mPrev = i - 1;
    }
    gObjects.mSlots.mLinks[0].mPrev = gMaxObjects - 1;
    gObjects.mSlots.mLinks[gMaxObjects - 1].mNext = 0;
    gObjects.mSlots.mFirst = 0;
    gObjects.mSlots.mFree = gMaxObjects;

    InitNodes();
    MemSet(gObjects.mNodes.mCounts, 0, sizeof(gObjects.mNodes.mCounts));

    for (i = 0; i < kNumPriorities; i++) gObjects.mAll[i].Init(0);
    for (i = 0; i < long(kNumObjectKinds); i++) gObjects.mKinds[i].Init(kNoObject);
    gObjects.mNew.Init(kNoObject);
    gObjectCamera = nullptr;
    gObjectDelta = 1.0f / 60.0f;
    gObjectFrame = 0;
    lbl_80095D84 = false;
    return true;
}

bool ObjectsClose() {
    if (gObjects.mSlots.mFree != gMaxObjects) return false;
    HeapFree(gObjects.mMemory);
    gMaxObjects = 0;
    gMaxNodes = 0;
    return true;
}

void ObjectsPurge() {
    for (int i = 0; i < kNumObjectKinds; i++) ListPurge(&gObjects.mKinds[i]);
}

void ObjectsSetCamera(Camera* camera) { gObjectCamera = camera; }

void ObjectsUpdate(s32 kind, f32 dt) {
    gObjectDelta = dt;
    KindWalk walk;
    for (ObjectId id = ObjectsFirst(kind, &walk); id != kNoObject; id = ObjectsNext(&walk)) {
        WObject* object = ObjectResolve(id);
        if (!object) continue;
        if (!(object->mFlags & kObjectDelete)) {
            if (object->mFlags & kObjectNew) continue;
            if (object->mFrame == gObjectFrame) continue;
            object->mFlags |= kObjectUpdating;
            object->mTable->UpdateDistance(object);
            if (!(object->mFlags & kObjectAsleep))
                object->mTable->Update(object);
            else
                object->mTable->UpdateAsleep(object);
            object->mFlags &= ~kObjectUpdating;
            object->mFrame = gObjectFrame;
        }
        if (object->mFlags & kObjectDelete) {
            object->mFlags |= kObjectDeleting;
            object->mTable->Destroy(object);
        }
    }
}

void ObjectsUpdateNew(f32 dt) {
    gObjectDelta = dt;
    u16 node = gObjects.mNew.mFirst;
    while (node != kNoNode) {
        WObject* object = ObjectResolve(gObjects.mNodes.mNodes[node].mData);
        if (object) {
            object->mFlags |= kObjectUpdating;
            object->mTable->UpdateDistance(object);
            if (!(object->mFlags & kObjectAsleep))
                object->mTable->Update(object);
            else
                object->mTable->UpdateAsleep(object);
            object->mFlags &= ~(kObjectNew | kObjectUpdating);
            if (object->mFlags & kObjectDelete) {
                object->mFlags |= kObjectDeleting;
                object->mTable->Destroy(object);
            }
        }
        const u16 next = gObjects.mNodes.mNodes[node].mNext;
        const u16 first = gObjects.mNew.mFirst;
        if (first != kNoNode) {
            if ((gObjects.mNew.mFirst = gObjects.mNodes.mNodes[first].mNext) != kNoNode)
                gObjects.mNodes.mNodes[gObjects.mNew.mFirst].mPrev = kNoNode;
            else
                gObjects.mNew.mLast = kNoNode;
        }
        NodeGive(first);
        node = next;
    }
    gObjectFrame++;
}

void ObjectsDraw(s32 kind, s32 pass) {
    KindWalk walk;
    for (ObjectId id = ObjectsFirst(kind, &walk); id != kNoObject; id = ObjectsNext(&walk)) {
        WObject* object = ObjectResolve(id);
        if (object && !(object->mFlags & (kObjectDelete | kObjectDeleting | kObjectNew))) object->mTable->Draw(object, pass);
    }
}

WObject* ObjectById(ObjectId id) { return ObjectResolve(id); }

bool ObjectExists(ObjectId id) {
    if (ObjectResolve(id)) return true;
    return false;
}

s32 ObjectSide(ObjectId id) {
    WObject* object = ObjectResolve(id);
    if (object) return object->mSide;
    return 0;
}

Placement* ObjectPlace(ObjectId id) {
    WObject* object = ObjectResolve(id);
    if (object) return &object->mPlace;
    return nullptr;
}

const u32 kSlotMask = 0x3FFF;

// The object of an id that is known to be good.
static inline WObject* Known(ObjectId id) {
    return gObjects.mSlots.mObjects[gObjects.mNodes.mNodes[u16(id)].mData & kSlotMask];
}

EXPANDED ObjectId ObjectsFirst(s32 kind, KindWalk* walk) {
    walk->mNode = kNoNode;
    ObjectId id = kNoObject;
    u16 node = gObjects.mKinds[kind].mFirst;
    while (node != kNoNode) {
        id = gObjects.mNodes.mNodes[node].mData;
        if (id != kNoObject) break;
        node = gObjects.mNodes.mNodes[node].mNext;
    }
    walk->mNode = node;
    if (id != kNoObject) {
        u32 slot = gObjects.mNodes.mNodes[id & 0xFFFF].mData & kSlotMask;
        WObject* object = gObjects.mSlots.mObjects[slot];
        if (object->mPaused != 0) id = ObjectsNext(walk);
    }
    return id;
}

EXPANDED ObjectId ObjectsNext(KindWalk* walk) {
    ObjectId id = kNoObject;
    if (walk->mNode != kNoNode) {
        u16 node = gObjects.mNodes.mNodes[walk->mNode].mNext;
        while (node != kNoNode) {
            if ((id = gObjects.mNodes.mNodes[node].mData) != kNoObject) {
                WObject* object;
                u32 slot = gObjects.mNodes.mNodes[id & 0xFFFF].mData & kSlotMask;
                object = gObjects.mSlots.mObjects[slot];
                if (object->mPaused == 0) break;
                id = kNoObject;
            }
            node = gObjects.mNodes.mNodes[node].mNext;
        }
        walk->mNode = node;
    }
    return id;
}

void ObjectsPause(bool pause, const ObjectId* ids, s32 count) {
    if (ids) {
        for (s32 i = 0; i < count; i++) {
            WObject* object = ObjectResolve(*ids);
            if (object) object->mPaused += pause ? 1 : -1;
            ids++;
        }
    }
}

static inline void Delete(WObject* object) {
    if (!(object->mFlags & kObjectUpdating) && object->x7c_ == 0) {
        object->mFlags |= kObjectDeleting;
        object->mTable->Destroy(object);
    } else {
        object->mFlags |= kObjectDelete;
    }
}

void ObjectDeleteById(ObjectId id) {
    WObject* object = ObjectResolve(id);
    if (object) Delete(object);
}

void ObjectDelete(WObject* object) {
    if (object) Delete(object);
}

// ---- one object

static inline void EmptyNode(u32 handle) {
    const u16 node = NodeOf(handle);
    if (node != kNoNode) gObjects.mNodes.mNodes[node].mData = kNoObject;
}

static inline void TakeSlot(WObject* object) {
    const u16 slot = gObjects.mSlots.mFirst;
    gObjects.mSlots.mFirst = gObjects.mSlots.mLinks[gObjects.mSlots.mLinks[slot].mPrev].mNext = gObjects.mSlots.mLinks[slot].mNext;
    const u16 next = gObjects.mSlots.mLinks[slot].mNext;
    gObjects.mSlots.mLinks[next].mPrev = gObjects.mSlots.mLinks[slot].mPrev;
    object->mSlot = slot | gObjects.mSlots.mCounts[slot] << 14;
    gObjects.mSlots.mObjects[slot] = object;
}

WObject* WObjectDelete(WObject* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDBC4B0);
        for (int i = 0; i < object->mNumLists; i++) EmptyNode(object->mNodes[i]);
        const u32 node = NodeOf(object->mNode);
        if (u16(node) != kNoNode) ListRemove(&gObjects.mAll[object->mPriority], node);
        NodeGive(object->mId);
        u16 slot = object->mSlot & kSlotMask;
        gObjects.mSlots.mLinks[slot].mNext = gObjects.mSlots.mFirst;
        gObjects.mSlots.mLinks[gObjects.mSlots.mLinks[slot].mPrev = gObjects.mSlots.mLinks[gObjects.mSlots.mFirst].mPrev].mNext = slot;
        gObjects.mSlots.mLinks[gObjects.mSlots.mFirst].mPrev = slot;
        gObjects.mSlots.mCounts[slot]++;
        gObjects.mSlots.mObjects[slot] = nullptr;
        if (how > 0) WObjectFree(object);
    }
    return object;
}

// Deletes the last object of the first list that has one to spare.
void ObjectsMakeRoom() {
    for (;;) {
        for (int i = 0; i < kNumPriorities; i++) {
            u16 node = gObjects.mAll[i].mLast;
            while (node != kNoNode) {
                WObject* object = reinterpret_cast<WObject*>(gObjects.mNodes.mNodes[node].mData);
                if (object && !(object->mFlags & kObjectUpdating) && object->x7c_ == 0) {
                    object->mFlags |= 0xE;
                    object->mTable->Destroy(object);
                    return;
                }
                node = gObjects.mNodes.mNodes[node].mPrev;
            }
        }
        for (;;) {}
    }
}

void* WObjectNew(u32 size) {
    if (gObjects.mSlots.mFree == 1) ObjectsMakeRoom();
    void* memory = HeapAlloc(size, 0);
    gObjects.mSlots.mFree--;
    return memory;
}

void WObjectFree(void* memory) {
    HeapFree(memory);
    gObjects.mSlots.mFree++;
}

void WObjectInit(WObject* object) {
    TakeSlot(object);
    object->mFlags = kObjectNew;
    object->mNumLists = 0;
    object->mId = NodeTake();
    const u32 node = object->mId & 0xFFFF;
    gObjects.mNodes.mNodes[node].mNext = gObjects.mNodes.mNodes[node].mPrev = kNoNode;
    gObjects.mNodes.mNodes[node].mData = object->mSlot;
    object->mPaused = 0;
    object->x7c_ = 0;
    object->mFrame = gObjectFrame;
    object->mPriority = gObjectPriority;
    object->mNode = ListAddFirst(&gObjects.mAll[gObjectPriority], reinterpret_cast<u32>(object));
    ListAddLast(&gObjects.mNew, object->mId);
    object->mModel = 0;
    object->mDistance = kFarAway;
    object->mToCamera.x = 0.0f;
    object->mToCamera.y = 0.0f;
    object->mToCamera.z = 1.0f;
    object->xdc_ = true;
    object->mSide = 0;
}

void WObjectSetAsleep(WObject* object, bool asleep) {
    if (asleep)
        object->mFlags |= kObjectAsleep;
    else
        object->mFlags &= ~kObjectAsleep;
}

static inline bool Is(const WObject* object, s32 kind) {
    for (int i = object->mNumLists - 1; i >= 0; i--)
        if (object->mKinds[i] == kind) return true;
    return false;
}

bool WObjectIs(const WObject* object, s32 kind) { return Is(object, kind); }

bool WObjectIsAny(const WObject* object, const s32* kinds, s32 count) {
    while (count-- > 0) {
        for (int i = object->mNumLists - 1; i >= 0; i--)
            if (object->mKinds[i] == *kinds) return true;
        kinds++;
    }
    return false;
}

s32 WObjectKindOf(const WObject* object, u32 node) {
    for (int i = object->mNumLists - 1; i >= 0; i--)
        if (object->mNodes[i] == node) return object->mKinds[i];
    return -1;
}

static inline u32 SlotOf(u32 handle) {
    const u16 slot = handle & kSlotMask;
    if (gObjects.mSlots.mCounts[slot] == handle >> 14) return slot;
    return 0xFFFFFFFF;
}

// The list stays in the order of the objects' priorities.
u32 WObjectAddKind(WObject* object, s32 kind) {
    u32 handle = 0xFFFFFFFF;
    if (object->mNumLists < 12) {
        u16 before = gObjects.mKinds[kind].mFirst;
        while (before != kNoNode) {
            const u16 node = NodeOf(gObjects.mNodes.mNodes[before].mData);
            if (node != kNoNode) {
                u32 slot = gObjects.mNodes.mNodes[node].mData;
                slot = SlotOf(slot);
                if (slot != 0xFFFFFFFF) {
                    const WObject* other = gObjects.mSlots.mObjects[slot];
                    if (other && other->mPriority > object->mPriority) break;
                }
            }
            before = gObjects.mNodes.mNodes[before].mNext;
        }
        handle = ListAddBefore(&gObjects.mKinds[kind], before, object->mId);
        object->mKinds[object->mNumLists] = kind;
        object->mNodes[object->mNumLists++] = handle;
    }
    return handle;
}

void WObjectRemoveNode(WObject* object, u32 node) {
    for (int i = object->mNumLists - 1; i >= 0; i--) {
        if (object->mNodes[i] == node) {
            EmptyNode(object->mNodes[i]);
            object->mNumLists--;
            for (; i < object->mNumLists; i++) {
                object->mNodes[i] = object->mNodes[i + 1];
                object->mKinds[i] = object->mKinds[i + 1];
            }
            return;
        }
    }
}

void WObjectRemoveKind(WObject* object, s32 kind) {
    for (int i = object->mNumLists - 1; i >= 0; i--) {
        if (object->mKinds[i] == kind) {
            EmptyNode(object->mNodes[i]);
            object->mNumLists--;
            for (; i < object->mNumLists; i++) {
                object->mNodes[i] = object->mNodes[i + 1];
                object->mKinds[i] = object->mKinds[i + 1];
            }
            return;
        }
    }
}

#ifdef __MWERKS__
#pragma auto_inline off         // the later functions call it
#endif
WObject* ObjectResolve(ObjectId id) {
    if (id != kNoNode) {
        WObject* object = nullptr;
        const u16 node = NodeOf(id);
        if (node != kNoNode) {
            const u32 handle = gObjects.mNodes.mNodes[node].mData;
            const u32 slot = handle & kSlotMask;
            object = gObjects.mSlots.mObjects[slot];
            if (object && handle >> 14 != gObjects.mSlots.mCounts[slot]) object = nullptr;
        }
        return object;
    }
    return nullptr;
}

#ifdef __MWERKS__
#pragma auto_inline on
#endif
bool ObjectsDeleteAll() {
    ObjectsPurge();
    for (int i = 0; i <= kNumPriorities - 1; i++) {
        while (gObjects.mAll[i].mLast != kNoNode) {
            u32 data;
            if ((data = gObjects.mNodes.mNodes[gObjects.mAll[i].mLast].mData) != 0) {
                WObject* object = reinterpret_cast<WObject*>(data);
                object->mFlags |= 0xE;
                object->mTable->Destroy(object);
            }
        }
    }
    if (gObjects.mSlots.mFree != gMaxObjects) return false;
    ObjectsPurge();
    return true;
}

WObject* ObjectWalkFirst(ObjectWalk* walk) {
    walk->mDone = false;
    for (int i = 0; i < kNumPriorities; i++) {
        u16 node = gObjects.mAll[i].mFirst;
        while (node != kNoNode) {
            if (gObjects.mNodes.mNodes[node].mData) {
                walk->mNode = node;
                walk->mPriority = i;
                return reinterpret_cast<WObject*>(gObjects.mNodes.mNodes[node].mData);
            }
            node = gObjects.mNodes.mNodes[node].mNext;
        }
    }
    walk->mDone = true;
    return nullptr;
}

WObject* ObjectWalkNext(ObjectWalk* walk) {
    if (!walk->mDone) {
        int i;
        u16 node;
        if ((node = gObjects.mNodes.mNodes[walk->mNode].mNext) == kNoNode) walk->mPriority++;
        for (i = walk->mPriority; i <= kNumPriorities - 1; i++) {
            if (node == kNoNode) node = gObjects.mAll[i].mFirst;
            while (node != kNoNode) {
                if (gObjects.mNodes.mNodes[node].mData) {
                    walk->mNode = node;
                    walk->mPriority = i;
                    return reinterpret_cast<WObject*>(gObjects.mNodes.mNodes[node].mData);
                }
                node = gObjects.mNodes.mNodes[node].mNext;
            }
        }
    }
    walk->mDone = true;
    return nullptr;
}

// ---- WObject's own virtual functions

void WObjectUpdate(WObject* object) {}
void WObjectUpdateAsleep(WObject* object) {}
void WObjectDraw(WObject* object, s32 pass) {}
ObjectId fn_7FC0E080(WObject* object) { return kNoObject; }

void WObjectMove(WObject* object) {
    VecAddScaled(&object->mPlace.mPos, &object->mPlace.mPos, &object->mPlace.x30_, gObjectDelta);
}

void WObjectShift(WObject* object, bool alongAxes, const Vec3* way) {
    if (!alongAxes) {
        VecAdd(&object->mPlace.mPos, &object->mPlace.mPos, way);
    } else {
        object->mPlace.mPos.x += object->mPlace.mAxes[0][0] * way->x + object->mPlace.mAxes[1][0] * way->y + object->mPlace.mAxes[2][0] * way->z;
        object->mPlace.mPos.y += object->mPlace.mAxes[0][1] * way->x + object->mPlace.mAxes[1][1] * way->y + object->mPlace.mAxes[2][1] * way->z;
        object->mPlace.mPos.z += object->mPlace.mAxes[0][2] * way->x + object->mPlace.mAxes[1][2] * way->y + object->mPlace.mAxes[2][2] * way->z;
    }
}

bool WObjectFindSphere(WObject* object, ObjectSphere* out) {
    if (object->mModel) return ModelSphereAt(&object->mPlace, object->mModel, out) != nullptr;
    return false;
}

const ObjectSphere* WObjectGetSphere(WObject* object) {
    if (object->mModel) return ModelSphereAt(&object->mPlace, object->mModel, nullptr);
    return nullptr;
}

bool fn_7FC0E21C(WObject* object, Placement* out) {
    if (object->mModel) {
        Mtx34 m, inside;
        if (!ModelTurnedBox(object->mModel, &inside, &out->x30_)) return false;
        PlacementMatrix(&object->mPlace, &m);
        fn_7FC90610(&m, &m, &inside);
        VecScale(&out->x30_, &out->x30_, object->mPlace.mScale);
        PlacementFromScaledMatrix(out, &m);
        out->mScale = 1.0f;
        out->x3c_ = 0.0f;
        return true;
    }
    return false;
}

bool WObjectGetBox(WObject* object, ModelCorners* out) {
    if (object->mModel) {
        if (!ModelBox(object->mModel, out)) return false;
        return true;
    }
    return false;
}

bool WObjectInView(WObject* object) {
    if (gObjectCamera) return CameraSeesSphere(object->mTable->GetSphere(object), gObjectCamera);
    return false;
}

f32 WObjectUpdateDistance(WObject* object) {
    if (gObjectCamera) {
        const ObjectSphere* sphere = object->mTable->GetSphere(object);
        if (sphere)
            VecSub(&object->mToCamera, &gObjectCamera->mPlace.mPos, &sphere->mCenter);
        else
            VecSub(&object->mToCamera, &gObjectCamera->mPlace.mPos, &object->mPlace.mPos);
        object->mDistance = fn_7FC90A9C(&object->mToCamera);
    } else {
        object->mDistance = kFarAway;
        object->mToCamera = object->mPlace.mAxis.z;
    }
    return object->mDistance;
}

s32 fn_7FC0E458(WObject* object) { return 0; }

bool WObjectGetPoint(WObject* object, s32 which, Vec3* out) {
    if (which == 0) {
        const ObjectSphere* sphere = object->mTable->GetSphere(object);
        if (sphere)
            *out = sphere->mCenter;
        else
            *out = object->mPlace.mPos;
        return true;
    }
    return false;
}

bool fn_7FC0E4F8(WObject* object) { return true; }
s32 WObjectSceneCue(WObject* object, u32 r4, u32 cue, u32 value, f32 time) { return 0; }
s32 fn_7FC0E508(WObject* object) { return 0; }

// ---- looking for objects

static inline void FoundOpen(ObjectsFound* found) {
    found->mFound = static_cast<ObjectFound*>(HeapAlloc(gMaxObjects * sizeof(ObjectFound), 0x20000));
    found->mCount = 0;
}

static inline void FoundAdd(ObjectsFound* found, ObjectId id, f32 distance) {
    if (found->mCount < gMaxObjects) {
        found->mFound[found->mCount].mId = id;
        found->mFound[found->mCount].mDistance = distance;
        found->mCount++;
    }
}

static inline void FoundSort(ObjectsFound* found) {
    if (found->mCount > 2) {
        ObjectsSort(found, 0, found->mCount - 1);
    } else if (found->mCount == 2) {
        if (found->mFound[0].mDistance > found->mFound[1].mDistance) {
            const ObjectFound first = found->mFound[0];
            found->mFound[0] = found->mFound[1];
            found->mFound[1] = first;
        }
    }
}

static inline void FindOfKindsInCone(ObjectsFound* found, const Placement* from, const Vec3* dir, const ObjectSearch* search,
                                     const s32* kinds) {
    const f32 lengthSq = VecDot(dir, dir);
    const f32 nearSq = search->mNear * search->mNear;
    for (int i = 0; kinds[i] != kNumObjectKinds; i++) {
        KindWalk walk;
        for (ObjectId id = ObjectsFirst(kinds[i], &walk); id != kNoObject; id = ObjectsNext(&walk))
            FindInCone(found, id, from, dir, search, nearSq, lengthSq);
    }
}

static inline void FindOfKindsInCylinder(ObjectsFound* found, const Placement* from, const Vec3* dir, const ObjectSearch* search,
                                         const s32* kinds) {
    const f32 lengthSq = VecDot(dir, dir);
    const f32 nearSq = search->mNear * search->mNear;
    f32 widthSq = search->mWidth;
    widthSq *= widthSq;
    for (int i = 0; kinds[i] != kNumObjectKinds; i++) {
        KindWalk walk;
        for (ObjectId id = ObjectsFirst(kinds[i], &walk); id != kNoObject; id = ObjectsNext(&walk))
            FindInCylinder(found, id, from, dir, nearSq, lengthSq, widthSq);
    }
}

s32 ObjectsFind(ObjectId* out, s32 most, const Placement* from, const Vec3* dir, const ObjectSearch* search, const s32* kinds) {
    ObjectsFound found;
    s32 i;
    s32 count;
    ObjectId one;
    s32 result;
    FoundOpen(&found);
    if ((search->mHow & kSearchShape) == kSearchCone)
        FindOfKindsInCone(&found, from, dir, search, kinds);
    else if ((search->mHow & kSearchShape) == kSearchCylinder)
        FindOfKindsInCylinder(&found, from, dir, search, kinds);
    if ((search->mHow & kSearchOrder) == kSearchNearestFirst) FoundSort(&found);
    count = found.mCount;
    for (i = 0; i < most && i < count; i++) {
        one = found.mFound[i].mId;
        out[i] = one;
    }
    result = i;
    HeapFree(found.mFound);
    return result;
}

static inline void Swap(ObjectsFound* found, s32 a, s32 b) {
    const ObjectFound old = found->mFound[a];
    found->mFound[a] = found->mFound[b];
    found->mFound[b] = old;
}

// Quicksort, the nearest first.
EXPANDED void ObjectsSort(ObjectsFound* found, s32 first, s32 last) {
    if (first >= last) return;
    Swap(found, first, first + last >> 1);
    s32 middle = first;
    for (s32 i = first + 1; i <= last; i++)
        if (found->mFound[i].mDistance < found->mFound[first].mDistance) Swap(found, ++middle, i);
    Swap(found, first, middle);
    ObjectsSort(found, first, middle - 1);
    ObjectsSort(found, middle + 1, last);
}

void FindInCylinder(ObjectsFound* found, ObjectId id, const Placement* from, const Vec3* dir, f32 nearSq, f32 lengthSq,
                    f32 widthSq) {
    const WObject* object = ObjectResolve(id);
    if (!object) return;
    Vec3 way;
    VecSub(&way, &object->mPlace.mPos, &from->mPos);
    const f32 along = VecDot(&way, dir);
    if (along >= nearSq && along < lengthSq) {
        const f32 t = along / lengthSq;
        Vec3 middle;
        VecAddScaled(&middle, &from->mPos, dir, t);
        VecSub(&way, &middle, &object->mPlace.mPos);
        if (VecDot(&way, &way) < widthSq) FoundAdd(found, id, t);
    }
}

static inline f32 SignedSquare(f32 x) { return (x < 0.0f ? -1.0f : 1.0f) * (x * x); }

void FindInCone(ObjectsFound* found, ObjectId id, const Placement* from, const Vec3* dir, const ObjectSearch* search, f32 nearSq,
                f32 lengthSq) {
    const WObject* object = ObjectResolve(id);
    if (!object) return;
    Vec3 way;
    VecSub(&way, &object->mPlace.mPos, &from->mPos);
    const f32 distanceSq = VecDot(&way, &way);
    if (distanceSq < lengthSq && distanceSq >= nearSq) {
        const f32 along = VecDot(dir, &way);
        const f32 alongSq = (along < 0.0f ? -1.0f : 1.0f) * (along * along);
        f32 low = search->mCosine;
        low = lengthSq * (distanceSq * ((low < 0.0f ? -1.0f : 1.0f) * (low * low)));
        f32 high = search->mWidth;
        high = lengthSq * (distanceSq * ((high < 0.0f ? -1.0f : 1.0f) * (high * high)));
        if (alongSq >= low && alongSq <= high) FoundAdd(found, id, distanceSq);
    }
}

static inline void FindAmongInCone(ObjectsFound* found, const Placement* from, const Vec3* dir, const ObjectSearch* search,
                                   const ObjectId* ids) {
    const f32 lengthSq = VecDot(dir, dir);
    const f32 nearSq = search->mNear * search->mNear;
    for (int i = 0; ids[i] != kNoObject; i++) FindInCone(found, ids[i], from, dir, search, nearSq, lengthSq);
}

static inline void FindAmongInCylinder(ObjectsFound* found, const Placement* from, const Vec3* dir, const ObjectSearch* search,
                                       const ObjectId* ids) {
    const f32 lengthSq = VecDot(dir, dir);
    const f32 nearSq = search->mNear * search->mNear;
    f32 widthSq = search->mWidth;
    widthSq *= widthSq;
    for (int i = 0; ids[i] != kNoObject; i++) FindInCylinder(found, ids[i], from, dir, nearSq, lengthSq, widthSq);
}

s32 ObjectsFindAmong(ObjectId* out, s32 most, const Placement* from, const Vec3* dir, const ObjectSearch* search,
                     const ObjectId* ids) {
    ObjectsFound found;
    s32 i;
    s32 count;
    ObjectId one;
    s32 result;
    FoundOpen(&found);
    if ((search->mHow & kSearchShape) == kSearchCone)
        FindAmongInCone(&found, from, dir, search, ids);
    else if ((search->mHow & kSearchShape) == kSearchCylinder)
        FindAmongInCylinder(&found, from, dir, search, ids);
    if ((search->mHow & kSearchOrder) == kSearchNearestFirst) FoundSort(&found);
    count = found.mCount;
    for (i = 0; i < most && i < count; i++) {
        one = found.mFound[i].mId;
        out[i] = one;
    }
    result = i;
    HeapFree(found.mFound);
    return result;
}

s32 ObjectsWithin(ObjectId* out, s32 most, const Placement* from, const s32* kinds, f32 distance) {
    Vec3 way;
    KindWalk walk;
    ObjectsFound found;
    s32 i;
    s32 count;
    ObjectId one;
    s32 result;
    FoundOpen(&found);
    const f32 most2 = distance * distance;
    for (int i = 0; kinds[i] != kNumObjectKinds; i++) {
        for (ObjectId id = ObjectsFirst(kinds[i], &walk); id != kNoObject; id = ObjectsNext(&walk)) {
            const WObject* object = ObjectResolve(id);
            if (!object) continue;
            VecSub(&way, &from->mPos, &object->mPlace.mPos);
            const f32 distanceSq = VecLengthSq(&way);
            if (distanceSq <= most2) FoundAdd(&found, id, distanceSq);
        }
    }
    count = found.mCount;
    for (i = 0; i < most && i < count; i++) {
        one = found.mFound[i].mId;
        out[i] = one;
    }
    result = i;
    HeapFree(found.mFound);
    return result;
}

s32 ObjectsByDistance(ObjectId* out, s32 most, const Placement* from, const s32* kinds) {
    ObjectsFound found;
    s32 i;
    s32 count;
    ObjectId one;
    s32 result;
    FoundOpen(&found);
    for (int i = 0; kinds[i] != kNumObjectKinds; i++) {
        KindWalk walk;
        for (ObjectId id = ObjectsFirst(kinds[i], &walk); id != kNoObject; id = ObjectsNext(&walk)) {
            const WObject* object = ObjectResolve(id);
            if (!object) continue;
            Vec3 way;
            VecSub(&way, &from->mPos, &object->mPlace.mPos);
            FoundAdd(&found, id, VecLengthSq(&way));
        }
    }
    FoundSort(&found);
    count = found.mCount;
    for (i = 0; i < most && i < count; i++) {
        one = found.mFound[i].mId;
        out[i] = one;
    }
    result = i;
    HeapFree(found.mFound);
    return result;
}

s32 ObjectsSortByDistance(ObjectId* out, s32 most, const Placement* from, const ObjectId* ids) {
    ObjectsFound found;
    s32 i;
    s32 count;
    ObjectId one;
    s32 result;
    FoundOpen(&found);
    for (int i = 0; ids[i] != kNoObject; i++) {
        const ObjectId id = ids[i];
        const WObject* object = ObjectResolve(id);
        if (!object) continue;
        Vec3 way;
        VecSub(&way, &from->mPos, &object->mPlace.mPos);
        FoundAdd(&found, id, VecLengthSq(&way));
    }
    FoundSort(&found);
    count = found.mCount;
    for (i = 0; i < most && i < count; i++) {
        one = found.mFound[i].mId;
        out[i] = one;
    }
    result = i;
    HeapFree(found.mFound);
    return result;
}

#ifndef __MWERKS__
// What the game's compiler makes for gObjects: its destructor, and what registers that when the game starts
ObjectRegistry* ObjectRegistryDtor(ObjectRegistry* registry, s16 how) {
    if (registry) {
        ListClear(&registry->mNew);
        fn_8004D768(registry->mKinds, DestructFn(ListDelete), sizeof(ObjectList), kNumObjectKinds);
        fn_8004D768(registry->mAll, DestructFn(ListDelete), sizeof(ObjectList), kNumPriorities);
        if (how > 0) MemDelete(registry);
    }
    return registry;
}
extern DestructorEntry lbl_7FDE9840;
void __sinit_ObjectRegistry_cpp() { fn_8004D65C(&gObjects, reinterpret_cast<void*>(ObjectRegistryDtor), &lbl_7FDE9840); }
#endif
