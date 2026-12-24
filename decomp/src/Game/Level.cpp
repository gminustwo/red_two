#include "Game/Level.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Spline.hpp"
#include "Game/Academy.hpp"
#include "Game/Atat.hpp"
#include "Game/Atst.hpp"
#include "Game/Attached.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftSelect.hpp"
#include "Game/Flock.hpp"
#include "Game/Game.hpp"
#include "Game/GameModes.hpp"
#include "Game/HangarCraft.hpp"
#include "Game/HangarDecoration.hpp"
#include "Game/HangarPilot.hpp"
#include "Game/HothObjects.hpp"
#include "Game/HothTripods.hpp"
#include "Game/LevelKinds.hpp"
#include "Game/LevelLight.hpp"
#include "Game/MissionTables.hpp"
#include "Game/ObjAWing.hpp"
#include "Game/ObjAtpt.hpp"
#include "Game/ObjBWing.hpp"
#include "Game/ObjBespin.hpp"
#include "Game/ObjCapitalShips.hpp"
#include "Game/ObjCloudCar.hpp"
#include "Game/ObjCutsceneGeneric.hpp"
#include "Game/ObjCutsceneVideo.hpp"
#include "Game/ObjDs2Core.hpp"
#include "Game/ObjDummy.hpp"
#include "Game/ObjFalcon.hpp"
#include "Game/ObjHangar.hpp"
#include "Game/ObjImperialLander.hpp"
#include "Game/ObjImperialTroopers.hpp"
#include "Game/ObjMaw.hpp"
#include "Game/ObjProbeDroid.hpp"
#include "Game/ObjRebelTroopers.hpp"
#include "Game/ObjShuttle.hpp"
#include "Game/ObjSkyhopper.hpp"
#include "Game/ObjSnowspeeder.hpp"
#include "Game/ObjSpaceRocks.hpp"
#include "Game/ObjSpaceSlug.hpp"
#include "Game/ObjStarDestroyer.hpp"
#include "Game/ObjTatooine.hpp"
#include "Game/ObjTie.hpp"
#include "Game/ObjTripodCarry.hpp"
#include "Game/ObjXWing.hpp"
#include "Game/ObjYWing.hpp"
#include "Game/ObjYavin.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/RayTests.hpp"
#include "Game/SimpleObjects.hpp"
#include "Game/TechUpgrade.hpp"
#include "Game/Tunnel.hpp"
#include "Game/Turret.hpp"
#include "Game/VolFog.hpp"
#include "Game/Wingmen.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Str.hpp"

Level gLevel;
LevelNodes gNodes;
LevelVar gVars[LevelVar::kNumVars];

f32 lbl_80095DD8;
f32 lbl_80095DDC;
f32 lbl_80095DE0;
f32 lbl_80095DE4;
PendingNode* gPending;
u16 gPendingFree;
u16 gPendingFirst;
PendingGrid* gPendingGrid;
u16 lbl_80095DF4;
u16 lbl_80095DF6;

// Nodes of both kinds. A macro, as an inline function takes room on the stack.
#define UNLINK(node, count)                                                                          \
    if (((node)->mPrev->mNext = (node)->mNext) != nullptr) (node)->mNext->mPrev = (node)->mPrev;    \
    (count)--
#define LINK(node, list, count)                                                                     \
    (node)->mPrev = &(list);                                                                        \
    if (((node)->mNext = (list).mNext) != nullptr) (node)->mNext->mPrev = (node);                   \
    (list).mNext = (node);                                                                          \
    (count)++

// A distance becomes a pointer.
#define LOCATE(T, member, base) member = reinterpret_cast<T>(u32(base) + u32(member))
#define LOCATE_IF(T, member, base) if (member) LOCATE(T, member, base)

#define GROW_ONE(axis, pos)                                 \
    if ((pos).axis < min.axis) min.axis = (pos).axis;       \
    else if ((pos).axis > max.axis) max.axis = (pos).axis
#define GROW(pos) GROW_ONE(x, pos); GROW_ONE(y, pos); GROW_ONE(z, pos)

// The level's edges, moved out to whole cells of 4.
static inline f32 CellBelow(const f32& x) {
    if (x < 0.0f) return x - 4.0f - fn_7FC8E90C(x, 4.0f);
    return x - fn_7FC8E90C(x, 4.0f);
}

static inline f32 CellAbove(const f32& x) {
    if (x < 0.0f) return x - fn_7FC8E90C(x, 4.0f);
    return 4.0f + x - fn_7FC8E90C(x, 4.0f);
}

s32 LevelDataLoad(s32 mission) {
    u32 i;
    Vec3 min, max;
    LevelData* const data = gLevel.mData = static_cast<LevelData*>(fn_7FD5A8A4("dat", nullptr));
    max.x = min.x = max.y = min.y = max.z = min.z = 0.0f;
    if (data->mObjects) {
        data->mObjects = reinterpret_cast<LevelObject**>(u32(data->mObjects) + u32(data));
        for (i = 0; i < data->mNumObjects; i++) LOCATE(LevelObject*, data->mObjects[i], data);
    }
    if (data->mNumSpawns) {
        LevelObject** const list = LOCATE(LevelObject**, data->mSpawns, data);
        for (i = 0; i < data->mNumSpawns; i++) {
            LevelObject* const object = LOCATE(LevelObject*, list[i], list);
            object->mInstances = nullptr;
            LOCATE_IF(const char*, object->mName, object);
            LOCATE_IF(u32*, object->mTriggers, object);
            if (!(object->mFlags & 2)) {
                LOCATE_IF(const char*, object->mModel, object);
            }
            GROW(object->mPos);
        }
    } else {
        data->mSpawns = nullptr;
    }
    if (data->mNumPlaces) {
        LevelPlace** const list = LOCATE(LevelPlace**, data->mPlaces, data);
        for (i = 0; i < data->mNumPlaces; i++) {
            LevelPlace* const place = LOCATE(LevelPlace*, list[i], list);
            LOCATE_IF(const char*, place->mName, place);
            GROW(place->mPos);
        }
    } else {
        data->mPlaces = nullptr;
    }
    if (data->mNumRoutes) {
        LevelRoute** const list = LOCATE(LevelRoute**, data->mRoutes, data);
        for (i = 0; i < data->mNumRoutes; i++) {
            LevelRoute* const route = LOCATE(LevelRoute*, list[i], list);
            LOCATE_IF(const char*, route->mName, route);
            LOCATE_IF(u8*, route->x24_, route);
            if (route->x28_) LOCATE(u8*, route->x2c_, route);
            route->x30_ = 0xFFFF;
        }
    } else {
        data->mRoutes = nullptr;
    }
    if (data->x30_) {
        LevelNamed** const list = LOCATE(LevelNamed**, data->x34_, data);
        for (i = 0; i < data->x30_; i++) {
            LevelNamed* const named = LOCATE(LevelNamed*, list[i], list);
            LOCATE_IF(const char*, named->mName, named);
        }
    } else {
        data->x34_ = nullptr;
    }
    if (data->x38_) {
        LevelNamed** const list = LOCATE(LevelNamed**, data->x3c_, data);
        for (i = 0; i < data->x38_; i++) {
            LevelNamed* const named = LOCATE(LevelNamed*, list[i], list);
            LOCATE_IF(const char*, named->mName, named);
        }
    } else {
        data->x3c_ = nullptr;
    }
    if (data->x40_) {
        LevelNamed2** const list = LOCATE(LevelNamed2**, data->x44_, data);
        for (i = 0; i < data->x40_; i++) {
            LevelNamed2* const named = LOCATE(LevelNamed2*, list[i], list);
            LOCATE_IF(const char*, named->mName, named);
            LOCATE(u8*, named->x1c_, named);
            LOCATE(u8*, named->x24_, named);
        }
    }
    if (data->x58_) LOCATE(u8*, data->x5c_, data);
    if (data->x60_) {
        LevelObject* object;
        LevelObject** others;
        u32 next;
        data->x64_ = reinterpret_cast<LevelObject**>(u32(data->x64_) + u32(data));
        others = data->x64_ + data->x60_;
        for (i = 0, next = 0; i < data->x60_; i++) {
            if (!data->x64_[i]) continue;
            object = reinterpret_cast<LevelObject*>(u32(others) + u32(others[next]));
            object->mInstances = nullptr;
            others[next++] = object;
            data->x64_[i] = object;
            LOCATE_IF(const char*, object->mName, object);
            LOCATE_IF(u32*, object->mTriggers, object);
            if (!(object->mFlags & 2)) {
                LOCATE_IF(const char*, object->mModel, object);
            }
        }
    }
    LOCATE_IF(u8*, data->x68_, data);
    if (data->mNumFlagNames) {
        LOCATE(char**, data->mFlagNames, data);
        for (i = 0; i < data->mNumFlagNames; i++) LOCATE(char*, data->mFlagNames[i], data->mFlagNames);
    }
    if (data->mNumCounterNames) {
        LOCATE(char**, data->mCounterNames, data);
        for (i = 0; i < data->mNumCounterNames; i++) LOCATE(char*, data->mCounterNames[i], data->mCounterNames);
    }

    min.x = CellBelow(min.x);
    min.z = CellBelow(min.z);
    max.x = CellAbove(max.x);
    max.z = CellAbove(max.z);
    if ((gLevel.mCellsX = s32((max.x - min.x) / 4.0f)) <= 0) gLevel.mCellsX = 1;
    if ((gLevel.mCellsZ = s32((max.z - min.z) / 4.0f)) <= 0) gLevel.mCellsZ = 1;
    gLevel.mMinX = min.x;
    gLevel.mMinZ = min.z;
    gLevel.mMaxX = max.x;
    gLevel.mMaxZ = max.z;
    Vec3 wideMin, wideMax;
    VecScale(&wideMin, &min, 2.0f);
    VecScale(&wideMax, &max, 2.0f);
    RaysSetBounds(&wideMin, &wideMax);
    SplineLoad(mission);
    LevelResetKinds(mission);
    for (i = 0; i < data->mNumObjects; i++) LevelLoadKind(data->mObjects[i]);
    LevelPendingInit();
    LevelNodesInit();
    LevelLightsLoad();
    return 0;
}

void LevelDataUnload() {
    LevelUnloadAllKinds();
    LevelLightsFree();
    LevelNodesFree();
    LevelPendingFree();
    SplineUnload();
}

LevelObject* LevelObjectByNumber(u16 number) {
    if (number != 0 && number <= gLevel.mData->mNumObjects) return gLevel.mData->mObjects[number - 1];
    return nullptr;
}

s32 LevelObjectHealth(const LevelObject* object) {
    const LevelHealth* const health = LevelObjectHealthPart(object);
    return health ? health->mFull : -1;
}

void LevelObjectDisable(LevelObject* object, bool disable) {
    if (disable) {
        object->mFlags |= 0x800000;
    } else {
        object->mFlags &= ~0x800000;
    }
}

static inline bool MayAppear(const LevelObject* object) {
    if (object->mFlags & 0x800000) return false;
    const LevelHealth* const health = LevelObjectHealthPart(object);
    if (!health) return true;
    if (health->x00_) return false;
    const s32 flag = StateNumber(health->mFlag);
    if (flag >= 0 && !TestFlag(flag)) return false;
    const s32 counter = StateNumber(health->mCounter);
    if (counter >= 0 && lbl_7FDE82A4[counter & 0x7F] < health->mLeast) return false;
    return true;
}

bool LevelObjectMayAppear(const LevelObject* object) { return MayAppear(object); }

LevelObject* LevelObjectByName(const char* name) {
    LevelObject* object;
    u32 i;
    for (i = 0; i < gLevel.mData->mNumObjects; i++) {
        object = gLevel.mData->mObjects[i];
        if (object->mName && StrCompare(name, object->mName) == 0) return object;
    }
    return nullptr;
}

void LevelPendingInit() {
    u32 i;
    lbl_80095DF6 = 0;
    lbl_80095DF4 = 0;
    lbl_80095DD8 = 800.0f;
    lbl_80095DDC = 640000.0f;
    lbl_80095DE0 = 960.00006f;
    lbl_80095DE4 = 921600.125f;

    // Around all objects; only a grid of one cell came of it.
    LevelData* data = gLevel.mData;
    f32 minX, maxX, minZ, maxZ;
    minX = maxX = data->mSpawns[0]->mPos.x;
    minZ = maxZ = data->mSpawns[0]->mPos.z;
    for (i = 1; i < data->mNumSpawns; i++) {
        const LevelObject* const object = data->mSpawns[i];
        if (object->mPos.x < minX) minX = object->mPos.x;
        else if (object->mPos.x > maxX) maxX = object->mPos.x;
        if (object->mPos.z < minZ) minZ = object->mPos.z;
        else if (object->mPos.z > maxZ) maxZ = object->mPos.z;
    }
    s32 size = 1;
    gPendingGrid = static_cast<PendingGrid*>(HeapAlloc(sizeof(PendingGrid) + (size * size - 2) * sizeof(u16), 0));
    gPendingGrid->x00_ = 1;
    gPendingGrid->mSize = size;
    gPendingGrid->x04_[0] = 0.0f;
    gPendingGrid->x04_[1] = 0.0f;
    gPendingGrid->x04_[2] = 0.0f;
    gPendingGrid->x04_[3] = 0.0f;
    gPendingGrid->x04_[4] = 0.0f;
    MemSet(gPendingGrid->mCells, 0xFF, size * (size * sizeof(u16)));

    gPending = static_cast<PendingNode*>(HeapAlloc(gLevel.mData->mNumSpawns * sizeof(PendingNode), 0));
    for (i = 0; i < gLevel.mData->mNumSpawns; i++) {
        gPending[i].mPrev = i - 1;
        gPending[i].mNext = i + 1;
        gPending[i].mObject = nullptr;
    }
    if (i) {
        gPending[i - 1].mNext = kNoPending;
        gPending[0].mPrev = kNoPending;
    }
    gPendingFree = 0;
    gPendingFirst = kNoPending;
    for (i = 0; i < gLevel.mData->mNumSpawns; i++) {
        if (gLevel.mData->mSpawns[i]->mFlags & 4) continue;
        const u16 node = gPendingFree;
        if ((gPendingFree = gPending[node].mNext) != kNoPending) gPending[gPendingFree].mPrev = kNoPending;
        if ((gPending[node].mNext = gPendingFirst) != kNoPending) gPending[gPendingFirst].mPrev = node;
        gPendingFirst = node;
        gPending[node].mPrev = kNoPending;
        gPending[node].mObject = gLevel.mData->mSpawns[i];
        gPending[node].mObject->mFlags |= 0x100000;
    }
}

void LevelPendingFree() {
    HeapFree(gPending);
    HeapFree(gPendingGrid);
}

static inline LevelObject* PendingObject(u16 node) { return gPending[node].mObject; }

void LevelUpdate() {
    u16 node = gPendingFirst;
    while (node != kNoPending) {
        const u16 next = gPending[node].mNext;
        if (MayAppear(PendingObject(node))) {
            PendingObject(node)->mFlags &= ~0x100000;
            if (next != kNoPending) gPending[next].mPrev = gPending[node].mPrev;
            if (gPending[node].mPrev == kNoPending) {
                gPendingFirst = next;
            } else {
                gPending[gPending[node].mPrev].mNext = next;
            }
            if (gPendingFree != kNoPending) gPending[gPendingFree].mPrev = node;
            gPending[node].mNext = gPendingFree;
            gPending[node].mPrev = kNoPending;
            gPendingFree = node;
            LevelObjectSpawn(PendingObject(node));
        }
        node = next;
    }
    LevelCheckAwake();
    LevelCheckAsleep();
}

u32 LevelNextOfKind(u16 kind, u32 after) {
    u32 i;
    if (after == 0) {
        i = 0;
    } else {
        if ((after & 0xFFFF) == 0 || (after & 0xFFFF) == 0xFFFF || (after >> 16 & 0xFF) != 0) return 0xFFFF;
        i = after & 0xFFFF;
    }
    if (i >= gLevel.mData->mNumObjects) return 0xFFFF;
    for (; i < gLevel.mData->mNumObjects; i++) {
        if (kind == gLevel.mData->mObjects[i]->mKind) return gLevel.mData->mObjects[i]->mNumber;
    }
    return 0xFFFF;
}

void LevelNodesInit() {
    s32 i;
    gNodes.mInstances = static_cast<LevelInstance*>(HeapAlloc(gMaxObjects * sizeof(LevelInstance), 0));
    for (i = 0; i < gMaxObjects; i++) {
        gNodes.mInstances[i].mPrev = &gNodes.mInstances[i - 1];
        gNodes.mInstances[i].mNext = &gNodes.mInstances[i + 1];
        gNodes.mInstances[i].mObject = kNoObject;
    }
    gNodes.mFreeInstances = gNodes.mInstances;
    gNodes.mInstances[0].mPrev = nullptr;
    gNodes.mInstances[gMaxObjects - 1].mNext = nullptr;

    for (i = 0; i < LevelNodes::kNumLists + 1; i++) {
        gNodes.mAwake[i].mNext = nullptr;
        gNodes.mAwake[i].mPrev = nullptr;
        gNodes.mAwake[i].mObject = kNoObject;
        gNodes.mAwake[i].mRangeSq = 0.0f;
        gNodes.mNumAwake[i] = 0;
        gNodes.mAsleep[i].mNext = nullptr;
        gNodes.mAsleep[i].mPrev = nullptr;
        gNodes.mAsleep[i].mObject = nullptr;
        gNodes.mAsleep[i].mRangeSq = 0.0f;
        gNodes.mNumAsleep[i] = 0;
    }

    gNodes.mAwakeNodes = static_cast<AwakeNode*>(HeapAlloc(gMaxObjects * sizeof(AwakeNode), 0));
    for (i = 0; i < gMaxObjects; i++) {
        gNodes.mAwakeNodes[i].mPrev = &gNodes.mAwakeNodes[i - 1];
        gNodes.mAwakeNodes[i].mNext = &gNodes.mAwakeNodes[i + 1];
        gNodes.mAwakeNodes[i].mObject = kNoObject;
        gNodes.mAwakeNodes[i].mRangeSq = 0.0f;
    }
    gNodes.mAwake[LevelNodes::kFree].mNext = gNodes.mAwakeNodes;
    gNodes.mAwakeNodes[0].mPrev = &gNodes.mAwake[LevelNodes::kFree];
    gNodes.mAwakeNodes[gMaxObjects - 1].mNext = nullptr;
    gNodes.mNumAwake[LevelNodes::kFree] = gMaxObjects;

    gNodes.mAsleepNodes = static_cast<AsleepNode*>(HeapAlloc(gLevel.mData->mNumSpawns * sizeof(AsleepNode), 0));
    for (i = 0; i < s32(gLevel.mData->mNumSpawns); i++) {
        gNodes.mAsleepNodes[i].mPrev = &gNodes.mAsleepNodes[i - 1];
        gNodes.mAsleepNodes[i].mNext = &gNodes.mAsleepNodes[i + 1];
        gNodes.mAsleepNodes[i].mObject = nullptr;
        gNodes.mAsleepNodes[i].mRangeSq = 0.0f;
    }
    gNodes.mAsleep[LevelNodes::kFree].mNext = gNodes.mAsleepNodes;
    gNodes.mAsleepNodes[0].mPrev = &gNodes.mAsleep[LevelNodes::kFree];
    gNodes.mAsleepNodes[gLevel.mData->mNumSpawns - 1].mNext = nullptr;
    gNodes.mNumAsleep[LevelNodes::kFree] = gLevel.mData->mNumSpawns;

    gNodes.mRangeSq = MissionTerrainDistance() * MissionTerrainDistance();
    gNodes.mRangeSq += 250000.0f;
}

void LevelNodesFree() {
    HeapFree(gNodes.mAsleepNodes);
    HeapFree(gNodes.mAwakeNodes);
    HeapFree(gNodes.mInstances);
}

// Squared, with the sign.
static inline f32 SignedSquare(f32 x) {
    if (x < 0.0f) return -(x * x);
    return x * x;
}

bool LevelObjectAwake(LevelObject*, WObject* made, f32 range) {
    const f32 rangeSq = SignedSquare(range);
    const Vec3* const camera = &CameraNow()->mPlace.mPos;
    const ObjectSphere* const sphere = made->mTable->GetSphere(made);
    if (!sphere) return true;

    AwakeNode* const node = gNodes.mAwake[LevelNodes::kFree].mNext;
    UNLINK(node, gNodes.mNumAwake[LevelNodes::kFree]);
    s32 list = 0;
    for (s32 i = 1; i < LevelNodes::kNumLists; i++) {
        if (gNodes.mNumAwake[i] < gNodes.mNumAwake[list]) list = i;
    }
    LINK(node, gNodes.mAwake[list], gNodes.mNumAwake[list]);
    node->mObject = made->mId;
    node->mRangeSq = rangeSq;

    Vec3 way;
    VecSub(&way, camera, &sphere->mCenter);
    f32 beyond = -(rangeSq + sphere->mRadius * sphere->mRadius);
    beyond += VecLengthSq(&way);
    beyond -= gNodes.mRangeSq;
    if (beyond > 10000.0f) {
        ObjectDelete(made);
        return false;
    }
    return true;
}

void LevelCheckAwake() {
    const f32 limit = 40000.0f + gNodes.mRangeSq;
    const Vec3* const camera = &CameraNow()->mPlace.mPos;
    const s32 list = gGame.mFrame & 3;
    AwakeNode* node = gNodes.mAwake[list].mNext;
    AwakeNode* next;
    for (; node; node = next) {
        next = node->mNext;
        WObject* const object = ObjectById(node->mObject);
        const ObjectSphere* sphere;
        if (!object || !(sphere = object->mTable->GetSphere(object))) {
            UNLINK(node, gNodes.mNumAwake[list]);
            LINK(node, gNodes.mAwake[LevelNodes::kFree], gNodes.mNumAwake[LevelNodes::kFree]);
            continue;
        }
        Vec3 way;
        VecSub(&way, camera, &sphere->mCenter);
        f32 beyond = -(node->mRangeSq + sphere->mRadius * sphere->mRadius);
        beyond += VecLengthSq(&way);
        beyond -= limit;
        if (beyond > 0.0f) {
            UNLINK(node, gNodes.mNumAwake[list]);
            LINK(node, gNodes.mAwake[LevelNodes::kFree], gNodes.mNumAwake[LevelNodes::kFree]);
            ObjectDelete(object);
        }
    }
}

void LevelNearAll() {
    for (s32 i = 1; i < LevelNodes::kNumLists; i++) {
        AsleepNode* node = gNodes.mAsleep[i].mNext;
        AsleepNode* next;
        for (; node; node = next) {
            next = node->mNext;
            UNLINK(node, gNodes.mNumAsleep[i]);
            LINK(node, gNodes.mAsleep[0], gNodes.mNumAsleep[0]);
        }
    }
}

void LevelCheckAsleep() {
    const Vec3* const camera = &CameraNow()->mPlace.mPos;
    const f32 wake = 10000.0f + gNodes.mRangeSq;
    f32 leave = 360000.0f + wake;
    AsleepNode* node;
    AsleepNode* next;
    Vec3 way;
    for (node = gNodes.mAsleep[0].mNext; node; node = next) {
        next = node->mNext;
        VecSub(&way, camera, &node->mPos);
        const f32 beyond = VecLengthSq(&way) - node->mRangeSq;
        if (beyond < wake) {
            if (MayAppear(node->mObject)) {
                UNLINK(node, gNodes.mNumAsleep[0]);
                LINK(node, gNodes.mAsleep[LevelNodes::kFree], gNodes.mNumAsleep[LevelNodes::kFree]);
                LevelObjectSpawn(node->mObject);
            }
        } else if (beyond > leave) {
            UNLINK(node, gNodes.mNumAsleep[0]);
            const s32 shorter = gNodes.mNumAsleep[1] < gNodes.mNumAsleep[2] ? 1 : 2;
            const s32 list = gNodes.mNumAsleep[3] < gNodes.mNumAsleep[shorter] ? 3 : shorter;
            LINK(node, gNodes.mAsleep[list], gNodes.mNumAsleep[list]);
        }
    }
    leave -= 10000.0f;
    const s32 list = u32(gGame.mFrame) % 3 + 1;
    for (node = gNodes.mAsleep[list].mNext; node; node = next) {
        next = node->mNext;
        VecSub(&way, camera, &node->mPos);
        if (VecLengthSq(&way) - node->mRangeSq < leave) {
            UNLINK(node, gNodes.mNumAsleep[list]);
            LINK(node, gNodes.mAsleep[0], gNodes.mNumAsleep[0]);
        }
    }
}

bool LevelObjectSleep(LevelObject* object, WObject* made, const Placement* place) {
    f32 range = 0.0f;
    if (object->mClass != 0) return false;
    if (object->mFlags & 0x210004) return false;
    const f32 rangeSq = SignedSquare(range);
    if (place) {
        PlacementAngles(place, &object->mAngles);
        VecScale(&object->mAngles, &object->mAngles, 57.29578f);
        object->mPos = place->mPos;
    }
    AsleepNode* const node = gNodes.mAsleep[LevelNodes::kFree].mNext;
    UNLINK(node, gNodes.mNumAsleep[LevelNodes::kFree]);
    LINK(node, gNodes.mAsleep[0], gNodes.mNumAsleep[0]);
    node->mObject = object;
    const ObjectSphere* sphere;
    if (made && (sphere = made->mTable->GetSphere(made))) {
        node->mPos = sphere->mCenter;
        node->mRangeSq = rangeSq + sphere->mRadius * sphere->mRadius;
    } else {
        node->mPos = object->mPos;
        node->mRangeSq = 40000.0f + rangeSq;
    }
    return true;
}

void LevelVarsClear() { MemSet(gVars, 0, sizeof(gVars)); }

void LevelSetFlag(s32 name, bool flag) {
    const char* const text = gLevel.mData->mFlagNames[name - 1];
    LevelVar* var = gVars;
    s32 i = 0;
    s32 empty = -1;
    for (; i < LevelVar::kNumVars; i++, var++) {
        if (empty < 0 && var->mKind == LevelVar::kFree) empty = i;
        if (var->mKind == LevelVar::kFlag && StrCompareNoCase(text, var->mName) == 0) {
            gVars[i].mFlag = flag;
            return;
        }
    }
    if (empty >= 0) {
        StrCopy(gVars[empty].mName, text);
        gVars[empty].mKind = LevelVar::kFlag;
        gVars[empty].mFlag = flag;
    }
}

bool LevelGetFlag(s32 name, bool* flag) {
    LevelVar* var = gVars;
    const char* const text = gLevel.mData->mFlagNames[name - 1];
    for (s32 i = 0; i < LevelVar::kNumVars; i++, var++) {
        if (var->mKind == LevelVar::kFlag && StrCompareNoCase(text, var->mName) == 0) {
            *flag = gVars[i].mFlag != 0;
            return true;
        }
    }
    return false;
}

void LevelSetCounter(s32 name, s32 value) {
    const char* const text = gLevel.mData->mCounterNames[name - 1];
    LevelVar* var = gVars;
    s32 i = 0;
    s32 empty = -1;
    for (; i < LevelVar::kNumVars; i++, var++) {
        if (empty < 0 && var->mKind == LevelVar::kFree) empty = i;
        if (var->mKind == LevelVar::kCounter && StrCompareNoCase(text, var->mName) == 0) {
            gVars[i].mValue = value;
            return;
        }
    }
    if (empty >= 0) {
        StrCopy(gVars[empty].mName, text);
        gVars[empty].mKind = LevelVar::kCounter;
        gVars[empty].mValue = value;
    }
}

bool LevelGetCounter(s32 name, s32* value) {
    LevelVar* var = gVars;
    const char* const text = gLevel.mData->mCounterNames[name - 1];
    for (s32 i = 0; i < LevelVar::kNumVars; i++, var++) {
        if (var->mKind == LevelVar::kCounter && StrCompareNoCase(text, var->mName) == 0) {
            *value = gVars[i].mValue;
            return true;
        }
    }
    return false;
}

// What makes each class of object, and what sets it up from its level object.

template<class T> static inline ObjectId GetId(const T* object) { return object->mId; }
static inline WObject* Find(ObjectId id) { return ObjectById(id); }

#define SPAWN(priority, make, setUp) \
    gObjectPriority = priority;      \
    object = make();                 \
    id = GetId(object);              \
    setUp;                           \
    break

// These are entered somewhere.
#define SPAWN_ENTERED(priority, make, setUp) \
    gObjectPriority = priority;              \
    object = make();                         \
    id = GetId(object);                      \
    setUp;                                   \
    if (Find(id)) WingmenAdd(&gWingmen, static_cast<AiFiringObject*>(object), &static_cast<AiFiringObject*>(object)->mGun); \
    break

ObjectId LevelObjectSpawn(LevelObject* record) {
    ObjectId id = kNoObject;
    WObject* object;
    switch (record->mKind) {
    case kObjTieInterceptor:
        SPAWN(10, ObjTieInterceptorNew, ObjTieInterceptorInit(static_cast<ObjTie*>(object), record));
    case kObjTieBomber:
        SPAWN(10, ObjTieBomberNew, ObjTieBomberInit(static_cast<ObjTieBomber*>(object), record));
    case kObjTieVader:
        SPAWN(10, ObjTieVaderNew, ObjTieVaderInit(static_cast<ObjTie*>(object), record));
    case kObjFlock:
        SPAWN(12, FlockNew, FlockInit(static_cast<ObjFlock*>(object), static_cast<LevelFlock*>(record)));
    case kObjStarDestroyer:
        SPAWN(14, ObjStarDestroyerNew,
              ObjStarDestroyerInit(static_cast<ObjStarDestroyer*>(object), static_cast<const LevelStarDestroyer*>(record)));
    case kObjStarDestroyerDestroyed:
        SPAWN(14, ObjStarDestroyerDestroyedNew,
              ObjStarDestroyerDestroyedInit(static_cast<ObjStarDestroyerDestroyed*>(object), static_cast<LevelStarDestroyerDestroyed*>(record)));
    case kObjSdShieldGen:
        SPAWN(14, ObjSdShieldGenNew, ObjSdShieldGenInit(static_cast<ObjSdShieldGen*>(object), record));
    case kObjSdIonCannon:
        SPAWN(10, IonCannonNew, IonCannonInit(static_cast<IonCannon*>(object), record, 0));
    case kObjSdIonCannon2:
        SPAWN(10, IonCannonNew, IonCannonInit1(static_cast<IonCannon*>(object), record));
    case kObjSdSmallGun:
        SPAWN(10, SmallGunNew, SmallGunInit(static_cast<SmallGun*>(object), record, 0));
    case kObjSdSmallGun2:
        SPAWN(10, SmallGunNew, SmallGunInit1(static_cast<SmallGun*>(object), record));
    case kObjSdComDeck:
        SPAWN(14, ObjSdComDeckNew, ObjSdComDeckInit(static_cast<ObjSimpleAi*>(object), record));
    case kObjDeathStarTurret:
        SPAWN(10, DeathStarTurretNew, DeathStarTurretInit(static_cast<DeathStarTurret*>(object), record));
    case kObjDeathStar2Turret:
        SPAWN(10, DeathStar2TurretNew, DeathStar2TurretInit(static_cast<DeathStarTurret*>(object), record));
    case kObjDsDeflectorTower:
        SPAWN(10, ObjTowerNew, ObjTowerInit(object, record));
    case kObjDsObstacle:
        SPAWN(10, ObjObstacleNew, ObjObstacleInit(static_cast<ObjSimple*>(object), record));
    case kObjDsExhaust:
        SPAWN(14, ObjExhaustNew, ObjExhaustInit(static_cast<ObjExhaust*>(object), record));
    case kObjDs2Core:
        SPAWN(14, ObjDs2CoreNew, ObjDs2CoreInit(static_cast<ObjDs2Core*>(object), record));
    case kObjDs2CoreTower:
        SPAWN(14, ObjDs2CoreTowerNew, ObjDs2CoreTowerInit(static_cast<ObjDs2CoreTower*>(object), record));
    case kObjBespinBridge:
        SPAWN(10, ObjBridgeNew, ObjBridgeInit(static_cast<ObjSimpleAi*>(object), static_cast<const LevelBridge*>(record)));
    case kObjBespinBalloon:
        SPAWN(10, ObjBalloonNew, ObjBalloonInit(static_cast<ObjBalloon*>(object), static_cast<const LevelBalloon*>(record)));
    case kObjBespinBalloonEngine:
        SPAWN(10, ObjBalloonEngineNew, ObjBalloonEngineInit(static_cast<ObjBalloonEngine*>(object), record));
    case kObjBespinGasPlatform:
        SPAWN(10, ObjGasPlatformNew, ObjGasPlatformInit(static_cast<ObjGasPlatform*>(object), record));
    case kObjBespinGasContainer:
        SPAWN(10, ObjGasContainerNew, ObjGasContainerInit(static_cast<ObjSimpleAi*>(object), record));
    case kObjBespinPowerGenerator:
        SPAWN(10, ObjPowerGeneratorNew, ObjPowerGeneratorInit(static_cast<ObjPowerGenerator*>(object), record));
    case kObjTurboLaserTurret:
        SPAWN(10, TurboLaserTurretNew, TurboLaserTurretInit(static_cast<TurboLaserTurret*>(object), record));
    case kObjRebelCruiser:
        SPAWN(14, RebelCruiserNew, RebelCruiserInit(static_cast<RebelCruiser*>(object), record));
    case kObjRebelCruiserIson:
        SPAWN(14, RebelCruiserIsonNew, RebelCruiserIsonInit(static_cast<RebelCruiser*>(object), record));
    case kObjBlockadeRunner:
        SPAWN(14, BlockadeRunnerNew,
              BlockadeRunnerInit(static_cast<BlockadeRunner*>(object), static_cast<LevelBlockadeRunner*>(record)));
    case kObjRebelTransport:
        SPAWN(14, RebelTransportNew, RebelTransportInit(static_cast<RebelTransport*>(object), record));
    case kObjCalamariCruiser:
        SPAWN(14, CalamariCruiserNew, CalamariCruiserInit(static_cast<CalamariCruiser*>(object), record));
    case kObjCalamariHeadquarter:
        SPAWN(14, CalamariHeadquarterNew, CalamariHeadquarterInit(static_cast<CalamariCruiser*>(object), record));
    case kObjImperialTanker:
        SPAWN(14, ImperialTankerNew, ImperialTankerInit(static_cast<ImperialTanker*>(object), record));
    case kObjImperialLander:
        SPAWN(14, ObjImperialLanderNew, ObjImperialLanderInit(static_cast<ObjImperialLander*>(object), record));
    case kObjImperialATSTLander:
        SPAWN(14, ObjAtstLanderNew, ObjAtstLanderInit(static_cast<ObjAtstLander*>(object), record));
    case kObjAWing:
        SPAWN(11, ObjAWingNew, ObjAWingInit(static_cast<ObjAWing*>(object), record));
    case kObjBWing:
        SPAWN(11, ObjBWingNew, ObjBWingInit(static_cast<ObjBWing*>(object), record));
    case kObjXWing:
        SPAWN(11, ObjXWingNew, ObjXWingInit(static_cast<ObjXWing*>(object), record));
    case kObjYWing:
        SPAWN(11, ObjYWingNew, ObjYWingInit(static_cast<ObjYWing*>(object), record));
    case kObjCloudCar:
        SPAWN(11, ObjCloudCarNew, ObjCloudCarInit(static_cast<ObjCloudCar*>(object), record));
    case kObjProbeDroid:
        SPAWN(10, ObjProbeDroidNew, ObjProbeDroidInit(static_cast<ObjProbeDroid*>(object), record));
    case kObjSpaceSlug:
        SPAWN(10, ObjSlugNew, ObjSlugInit(static_cast<AiMovingObject*>(object), record));
    case kObjCutsceneGenericObj:
        SPAWN(10, ObjCutsceneGenericNew, ObjCutsceneGenericInit(static_cast<ObjCutsceneModel*>(object), record));
    case kObjCutsceneVideoObj:
        SPAWN(15, ObjCutsceneVideoNew, ObjCutsceneVideoInit(static_cast<ObjCutsceneVideo*>(object), record));
    case kObjCutsceneLogoObj:
        SPAWN(15, ObjCutsceneLogoNew, ObjCutsceneLogoInit(static_cast<ObjCutsceneLogo*>(object), record));
    case kObjCutsceneMine:
        SPAWN(10, ObjCutsceneMineNew, ObjCutsceneMineInit(static_cast<ObjCutsceneModel*>(object), record));
    case kObjTieFighter:
        SPAWN(10, ObjTieNew, ObjTieInit(static_cast<ObjTie*>(object), reinterpret_cast<const AiModelInfo*>(&record->mFlags), record));
    case kObjTieFighter2:
        SPAWN(10, ObjTieNew, ObjTieInit(static_cast<ObjTie*>(object), reinterpret_cast<const AiModelInfo*>(&record->mFlags), record));
    case kObjSnowSpeeder:
        SPAWN(11, ObjSnowspeederNew, ObjSnowspeederInit(static_cast<ObjSnowspeeder*>(object), reinterpret_cast<const AiModelInfo*>(&record->mFlags), record));
    case kObjFalcon:
        SPAWN(11, ObjFalconNew,
              ObjFalconSetUp(static_cast<ObjFalcon*>(object), reinterpret_cast<const AiModelInfo*>(&record->mFlags), record));
    case kObjFalcon2:
        SPAWN(11, ObjFalconNew,
              ObjFalconSetUp(static_cast<ObjFalcon*>(object), reinterpret_cast<const AiModelInfo*>(&record->mFlags), record));
    case kObjSkyhopper:
        SPAWN(11, ObjSkyhopperNew, ObjSkyhopperInit(static_cast<ObjSkyhopper*>(object), reinterpret_cast<const AiModelInfo*>(&record->mFlags), record));
    case kObjImperialShuttle:
        SPAWN(10, ObjShuttleNew, ObjShuttleInit(static_cast<ObjShuttle*>(object), record));
    case kObjDs2Fire:
        SPAWN(11, ObjDs2FireNew, ObjDs2FireInit(static_cast<ObjDs2Fire*>(object), record));
    case kObjRebelSnowTrooper:
        SPAWN(11, RebelSnowTrooperNew, RebelSnowTrooperInit(static_cast<ObjBloke*>(object), record));
    case kObjRebelPilot:
        SPAWN(11, RebelPilotNew, RebelPilotInit(static_cast<ObjBloke*>(object), record));
    case kObjRebelAssaultTrooper:
        SPAWN(11, RebelAssaultTrooperNew, RebelAssaultTrooperInit(static_cast<ObjBloke*>(object), record));
    case kObjImperialSnowTrooper:
        SPAWN(10, ImperialSnowTrooperNew, ImperialSnowTrooperInit(static_cast<ObjBloke*>(object), record));
    case kObjImperialStormTrooper:
        SPAWN(10, ImperialStormTrooperNew, ImperialStormTrooperInit(static_cast<ObjBloke*>(object), record));
    case kObjImperialStormDancer:
        SPAWN(10, ImperialStormDancerNew, ImperialStormDancerInit(static_cast<ObjBloke*>(object), record));
    case kObjImperialOfficer:
        SPAWN(10, ImperialOfficerNew, ImperialOfficerInit(static_cast<ObjBloke*>(object), record));
    case kObjImperialTiePilot:
        SPAWN(10, ImperialTiePilotNew, ImperialTiePilotInit(static_cast<ObjBloke*>(object), record));
    case kObjWomprat:
        SPAWN(10, WompratNew, WompratInit(static_cast<ObjBloke*>(object), record));
    case kObjDummy:
        SPAWN(11, ObjDummyNew, ObjDummyInit(object, record));
    case kObjTechUpgrade:
        SPAWN(14, ObjTechUpgradeNew, ObjTechUpgradeInit(object, record));
    case kObjHangar:
        SPAWN(15, HangarNew, HangarInit(static_cast<ObjHangar*>(object), record));
    case kObjHangarPilot:
        SPAWN(15, HangarPilotNew, HangarPilotInit(static_cast<ObjHangarPilot*>(object), record));
    case kObjHangarCraft:
        SPAWN(15, HangarCraftNew, HangarCraftInit(static_cast<ObjHangarCraft*>(object), record));
    case kObjHangarDecoration:
        SPAWN(15, HangarDecorationNew, HangarDecorationInit(static_cast<ObjHangarDecoration*>(object), record));
    case kObjAsteroid:
        SPAWN(10, ObjAsteroidNew,
              ObjAsteroidInit(static_cast<ObjAsteroid*>(object), static_cast<const LevelAsteroid*>(record)));
    case kObjSpaceDebris:
        SPAWN(10, ObjSpaceDebrisNew,
              ObjSpaceDebrisInit(static_cast<ObjAsteroid*>(object), static_cast<const LevelSpaceDebris*>(record)));
    case kObjTatooineBuildings:
        SPAWN(10, TatooineBuildingsNew, TatooineBuildingsInit(static_cast<ObjSimpleAi*>(object), record));
    case kObjJabbasBarge:
        SPAWN(10, TatooineBargeNew, TatooineBargeInit(static_cast<TatooineLoudThing*>(object), record));
    case kObjTatooineBantha:
        SPAWN(10, TatooineBanthaNew, TatooineBanthaInit(static_cast<TatooineLoudThing*>(object), record));
    case kObjTatooineDewback:
        SPAWN(10, TatooineDewbackNew, TatooineDewbackInit(static_cast<TatooineThing*>(object), record));
    case kObjTatooineSandcrawler:
        SPAWN(10, TatooineSandcrawlerNew, TatooineSandcrawlerInit(static_cast<TatooineSandcrawler*>(object), record));
    case kObjTatooineR2D2:
        SPAWN(10, TatooineR2D2New, TatooineR2D2Init(static_cast<TatooineThing*>(object), record));
    case kObjTatooineC3PO:
        SPAWN(10, TatooineC3PONew, TatooineC3POInit(static_cast<TatooineThing*>(object), record));
    case kObjHothGenerator:
        SPAWN(11, HothGeneratorNew, HothGeneratorInit(static_cast<HothGenerator*>(object), record));
    case kObjHothCannon:
        SPAWN(11, HothCannonNew, HothCannonInit(static_cast<Turret*>(object), record));
    case kObjHothIonCannon:
        SPAWN(11, HothIonCannonNew, HothIonCannonInit(static_cast<HothIonCannon*>(object), record));
    case kObjHothTurret:
        SPAWN(11, HothTurretNew, HothTurretInit(static_cast<Turret*>(object), record));
    case kObjHothTripodRebel:
        SPAWN(11, HothTripodRebelNew, HothTripodRebelInit(static_cast<HothTripod*>(object), record));
    case kObjHothTripodImperial:
        SPAWN(10, HothTripodImperialNew, HothTripodImperialInit(static_cast<HothTripod*>(object), record));
    case kObjHothTripodImperialCarry:
        SPAWN(10, HothTripodImperialCarryNew, HothTripodImperialCarryInit(static_cast<TripodCarry*>(object), record));
    case kObjHothObservationTower:
        SPAWN(11, HothTowerNew, HothTowerInit(static_cast<Turret*>(object), record));
    case kObjHothCrates:
        SPAWN(10, HothCratesNew, HothCratesInit(static_cast<ObjSimpleAi*>(object), record));
    case kObjHothIndestructible:
        SPAWN(10, HothIndestructibleNew, HothIndestructibleInit(static_cast<ObjSimple*>(object), record));
    case kObjMawBase:
        SPAWN(10, MawBaseNew, MawBaseInit(reinterpret_cast<MawBase*>(object), record));
    case kObjMawTrainEngine:
        SPAWN(10, MawTrainNew, MawTrainInit(static_cast<MawTrain*>(object), record));
    case kObjMawGunTower:
        SPAWN(10, MawGunTowerNew, MawGunTowerInit(static_cast<MawGun*>(object), record));
    case kObjMawGunSphere:
        SPAWN(10, MawGunSphereNew, MawGunSphereInit(static_cast<MawGun*>(object), record));
    case kObjMawShieldGen:
        SPAWN(10, MawShieldGenNew, MawShieldGenInit(static_cast<MawShieldGen*>(object), record));
    case kObjRebelTripodCarry:
        SPAWN(11, RebelTripodCarryNew, RebelTripodCarryInit(static_cast<TripodCarry*>(object), record));
    case kObjRebelTripod:
        SPAWN(11, RebelTripodNew, RebelTripodInit(static_cast<HothTripod*>(object), record));
    case kObjImperialTripodCarry:
        SPAWN(10, ImperialTripodCarryNew, ImperialTripodCarryInit(static_cast<TripodCarry*>(object), record));
    case kObjImperialTripod:
        SPAWN(10, ImperialTripodNew, ImperialTripodInit(static_cast<HothTripod*>(object), record));
    case kObjAcademyBuilding:
        SPAWN(10, AcademyBuildingNew, AcademyBuildingInit(static_cast<AcademyBuilding*>(object), record));
    case kObjAcademyRadar:
        SPAWN(10, AcademyRadarNew, AcademyRadarInit(static_cast<AcademyRadar*>(object), record));
    case kObjAcademyRadioTower:
        SPAWN(10, AcademyRadioTowerNew, AcademyRadioTowerInit(static_cast<ObjSimpleAi*>(object), record));
    case kObjAcademySearchLight:
        SPAWN(10, AcademySearchLightNew, AcademySearchLightInit(static_cast<AcademySearchLight*>(object), record));
    case kObjAcademyPlatform:
        SPAWN(10, AcademyPlatformNew, AcademyPlatformInit(static_cast<AcademyPlatform*>(object), record));
    case kObjAcademyShuttlePlatform:
        SPAWN(10, AcademyShuttlePlatformNew, AcademyShuttlePlatformInit(object, record));
    case kObjAcademyAABuilding:
        SPAWN(10, AcademyAaBuildingNew, AcademyAaBuildingInit(static_cast<AcademyAaBuilding*>(object), record));
    case kObjYavinTemple:
        SPAWN(10, ObjTempleNew, ObjTempleInit(static_cast<ObjSimple*>(object), record));
    case kObjYavinTempleDoor:
        SPAWN(10, ObjTempleDoorNew, ObjTempleDoorInit(static_cast<ObjTempleDoor*>(object), record));
    case kObjYavinRebelTurret:
        SPAWN(10, RebelTurretNew, RebelTurretInit(static_cast<YavinTurret*>(object), record));
    case kObjYavinScoutTower:
        SPAWN(10, ScoutTowerNew, ScoutTowerInit(static_cast<YavinTurret*>(object), record));
    case kObjAtat:
        SPAWN(10, AtatNew, AtatInit(static_cast<ObjAtat*>(object), record));
    case kObjAtst:
        SPAWN(10, AtstNew, AtstInit(static_cast<ObjAtst*>(object), record));
    case kObjAtpt:
        SPAWN(10, AtptNew, AtptInit(static_cast<ObjAtpt*>(object), record));
    case kObjVolFog:
        gObjectPriority = 15;
        {
            VolFog* const fog = VolFogNew();
            id = GetId(fog);
            VolFogInit(fog, record);
        }
        break;
    case kObjCraftSelect:
        gObjectPriority = 15;
        {
            ObjCraftSelect* const select = CraftSelectNew();
            id = GetId(select);
            reinterpret_cast<CraftSelectFace*>(select)->SetUp(record);
        }
        break;
    case kObjCraftSelectCraft:
    case kObjCraftSelectCraft2:
    case kObjCraftSelectCraft3:
    case kObjCraftSelectCraft4:
    case kObjCraftSelectCraft5:
    case kObjCraftSelectCraft6:
    case kObjCraftSelectCraft7:
    case kObjCraftSelectCraft8:
    case kObjCraftSelectCraft9:
    case kObjCraftSelectCraft10:
    case kObjCraftSelectCraft11:
    case kObjCraftSelectCraft12:
    case kObjCraftSelectCraft13:
        SPAWN(15, SelectCraftNew, SelectCraftInit(object, record));
    case kObjXWing2:
        SPAWN_ENTERED(14, ObjXWingNew, ObjXWingInitWingman(static_cast<ObjXWing*>(object), record));
    case kObjAWing2:
        SPAWN_ENTERED(14, ObjAWingNew, ObjAWingInitWingman(static_cast<ObjAWing*>(object), record));
    case kObjBWing2:
        SPAWN_ENTERED(14, ObjBWingNew, ObjBWingInitWingman(static_cast<ObjBWing*>(object), record));
    case kObjYWing2:
        SPAWN_ENTERED(14, ObjYWingNew,
                      ObjYWingSetUp(static_cast<ObjYWing*>(object), reinterpret_cast<const AiModelInfo*>(&record->mFlags), record));
    case kObjSnowSpeeder2:
        SPAWN_ENTERED(14, ObjSnowspeederNew, ObjSnowspeederInit(static_cast<ObjSnowspeeder*>(object), reinterpret_cast<const AiModelInfo*>(&record->mFlags), record));
    case kObjTieFighter3:
        SPAWN_ENTERED(14, ObjTieNew, ObjTieInit(static_cast<ObjTie*>(object), reinterpret_cast<const AiModelInfo*>(&record->mFlags), record));
    case kObjAttached:
        SPAWN(11, AttachedNew, AttachedInit(static_cast<Attached*>(object), record));
    case kObj8B:
        TunnelObjectSpawn(record);
        break;
    }
    if (id != kNoObject && ObjectById(id)) LevelObjectAddInstance(record, id);
    return id;
}

// Where the parts of a record are. The records of the kinds are not described yet.
#define PART(T, offset) reinterpret_cast<T*>(u32(record) + (offset))

LevelMovement* LevelObjectMovement(const LevelObject* record) {
    switch (record->mKind) {
    case kObjGeneric: return PART(LevelMovement, 0x84);
    case kObjAsteroid: return PART(LevelMovement, 0x84);
    case kObjAtat: return PART(LevelMovement, 0x88);
    case kObjAtpt: return PART(LevelMovement, 0x84);
    case kObjAtst: return PART(LevelMovement, 0x84);
    case kObjAWing: return PART(LevelMovement, 0x84);
    case kObjBWing: return PART(LevelMovement, 0x84);
    case kObjFalcon: return PART(LevelMovement, 0x84);
    case kObjFlock: return PART(LevelMovement, 0x84);
    case kObjHothTripodImperialCarry: return PART(LevelMovement, 0x84);
    case kObjImperialATSTLander: return PART(LevelMovement, 0x84);
    case kObjImperialLander: return PART(LevelMovement, 0x84);
    case kObjImperialOfficer: return PART(LevelMovement, 0x84);
    case kObjImperialSnowTrooper: return PART(LevelMovement, 0x84);
    case kObjImperialStormTrooper: return PART(LevelMovement, 0x84);
    case kObjImperialStormDancer: return PART(LevelMovement, 0x84);
    case kObjImperialTiePilot: return PART(LevelMovement, 0x84);
    case kObjImperialTripodCarry: return PART(LevelMovement, 0x84);
    case kObjMawTrainEngine: return PART(LevelMovement, 0x84);
    case kObjProbeDroid: return PART(LevelMovement, 0x84);
    case kObjRebelAssaultTrooper: return PART(LevelMovement, 0x84);
    case kObjRebelPilot: return PART(LevelMovement, 0x84);
    case kObjRebelSnowTrooper: return PART(LevelMovement, 0x84);
    case kObjRebelTripodCarry: return PART(LevelMovement, 0x84);
    case kObjBlockadeRunner: return PART(LevelMovement, 0x84);
    case kObjCalamariCruiser: return PART(LevelMovement, 0x84);
    case kObjCalamariHeadquarter: return PART(LevelMovement, 0x84);
    case kObjImperialTanker: return PART(LevelMovement, 0x84);
    case kObjRebelCruiser: return PART(LevelMovement, 0x84);
    case kObjRebelCruiserIson: return PART(LevelMovement, 0x84);
    case kObjRebelTransport: return PART(LevelMovement, 0x84);
    case kObjSkyhopper: return PART(LevelMovement, 0x84);
    case kObjImperialShuttle: return PART(LevelMovement, 0x84);
    case kObjSnowSpeeder: return PART(LevelMovement, 0x84);
    case kObjSpaceDebris: return PART(LevelMovement, 0x7C);
    case kObjStarDestroyer: return PART(LevelMovement, 0xA8);
    case kObjJabbasBarge: return PART(LevelMovement, 0x84);
    case kObjTatooineBantha: return PART(LevelMovement, 0x84);
    case kObjTatooineDewback: return PART(LevelMovement, 0x84);
    case kObjTatooineSandcrawler: return PART(LevelMovement, 0x84);
    case kObjTatooineR2D2: return PART(LevelMovement, 0x84);
    case kObjTatooineC3PO: return PART(LevelMovement, 0x84);
    case kObjTieBomber: return PART(LevelMovement, 0x84);
    case kObjTieFighter: return PART(LevelMovement, 0x84);
    case kObjTieFighter2: return PART(LevelMovement, 0x84);
    case kObjTieInterceptor: return PART(LevelMovement, 0x84);
    case kObjTieVader: return PART(LevelMovement, 0x84);
    case kObjWomprat: return PART(LevelMovement, 0x84);
    case kObjXWing: return PART(LevelMovement, 0x84);
    case kObjYWing: return PART(LevelMovement, 0x84);
    case kObjDummy: return PART(LevelMovement, 0x84);
    case kObjTechUpgrade: return PART(LevelMovement, 0x7C);
    case kObjXWing2: return PART(LevelMovement, 0x84);
    case kObjAWing2: return PART(LevelMovement, 0x84);
    case kObjBWing2: return PART(LevelMovement, 0x84);
    case kObjSnowSpeeder2: return PART(LevelMovement, 0x84);
    case kObjYWing2: return PART(LevelMovement, 0x84);
    case kObjTieFighter3: return PART(LevelMovement, 0x84);
    case kObjDs2Fire: return PART(LevelMovement, 0x84);
    }
    return nullptr;
}

LevelHealth* LevelObjectHealthPart(const LevelObject* record) {
    switch (record->mKind) {
    case kObjGeneric: return PART(LevelHealth, 0x58);
    case kObjAsteroid: return PART(LevelHealth, 0x58);
    case kObjHangarPilot: return PART(LevelHealth, 0x50);
    case kObjAtat: return PART(LevelHealth, 0x5C);
    case kObjAtpt: return PART(LevelHealth, 0x58);
    case kObjAtst: return PART(LevelHealth, 0x58);
    case kObjAWing: return PART(LevelHealth, 0x58);
    case kObjBWing: return PART(LevelHealth, 0x58);
    case kObjDeathStar2Turret: return PART(LevelHealth, 0x58);
    case kObjDeathStarTurret: return PART(LevelHealth, 0x58);
    case kObjFalcon: return PART(LevelHealth, 0x58);
    case kObjFlock: return PART(LevelHealth, 0x58);
    case kObjHothCannon: return PART(LevelHealth, 0x58);
    case kObjHothGenerator: return PART(LevelHealth, 0x58);
    case kObjHothIonCannon: return PART(LevelHealth, 0x58);
    case kObjHothObservationTower: return PART(LevelHealth, 0x58);
    case kObjHothTripodRebel: return PART(LevelHealth, 0x58);
    case kObjHothTripodImperial: return PART(LevelHealth, 0x58);
    case kObjHothTripodImperialCarry: return PART(LevelHealth, 0x58);
    case kObjHothTurret: return PART(LevelHealth, 0x58);
    case kObjImperialATSTLander: return PART(LevelHealth, 0x58);
    case kObjImperialLander: return PART(LevelHealth, 0x58);
    case kObjImperialOfficer: return PART(LevelHealth, 0x58);
    case kObjImperialSnowTrooper: return PART(LevelHealth, 0x58);
    case kObjImperialStormTrooper: return PART(LevelHealth, 0x58);
    case kObjImperialStormDancer: return PART(LevelHealth, 0x58);
    case kObjImperialTiePilot: return PART(LevelHealth, 0x58);
    case kObjImperialTripod: return PART(LevelHealth, 0x58);
    case kObjImperialTripodCarry: return PART(LevelHealth, 0x58);
    case kObjMawGunSphere: return PART(LevelHealth, 0x58);
    case kObjMawGunTower: return PART(LevelHealth, 0x58);
    case kObjMawShieldGen: return PART(LevelHealth, 0x58);
    case kObjMawTrainEngine: return PART(LevelHealth, 0x58);
    case kObjProbeDroid: return PART(LevelHealth, 0x58);
    case kObjRebelAssaultTrooper: return PART(LevelHealth, 0x58);
    case kObjRebelPilot: return PART(LevelHealth, 0x58);
    case kObjRebelSnowTrooper: return PART(LevelHealth, 0x58);
    case kObjRebelTripod: return PART(LevelHealth, 0x58);
    case kObjRebelTripodCarry: return PART(LevelHealth, 0x58);
    case kObjBlockadeRunner: return PART(LevelHealth, 0x58);
    case kObjCalamariCruiser: return PART(LevelHealth, 0x58);
    case kObjCalamariHeadquarter: return PART(LevelHealth, 0x58);
    case kObjImperialTanker: return PART(LevelHealth, 0x58);
    case kObjRebelCruiser: return PART(LevelHealth, 0x58);
    case kObjRebelCruiserIson: return PART(LevelHealth, 0x58);
    case kObjRebelTransport: return PART(LevelHealth, 0x58);
    case kObjSkyhopper: return PART(LevelHealth, 0x58);
    case kObjImperialShuttle: return PART(LevelHealth, 0x58);
    case kObjSnowSpeeder: return PART(LevelHealth, 0x58);
    case kObjSpaceDebris: return PART(LevelHealth, 0x50);
    case kObjStarDestroyer: return PART(LevelHealth, 0x58);
    case kObjStarDestroyerDestroyed: return PART(LevelHealth, 0x58);
    case kObjSdComDeck: return PART(LevelHealth, 0x58);
    case kObjSdIonCannon: return PART(LevelHealth, 0x58);
    case kObjSdIonCannon2: return PART(LevelHealth, 0x58);
    case kObjSdShieldGen: return PART(LevelHealth, 0x58);
    case kObjSdSmallGun: return PART(LevelHealth, 0x58);
    case kObjSdSmallGun2: return PART(LevelHealth, 0x58);
    case kObjJabbasBarge: return PART(LevelHealth, 0x58);
    case kObjTatooineBantha: return PART(LevelHealth, 0x58);
    case kObjTatooineDewback: return PART(LevelHealth, 0x58);
    case kObjTatooineSandcrawler: return PART(LevelHealth, 0x58);
    case kObjTatooineR2D2: return PART(LevelHealth, 0x58);
    case kObjTatooineC3PO: return PART(LevelHealth, 0x58);
    case kObjTieBomber: return PART(LevelHealth, 0x58);
    case kObjTieFighter: return PART(LevelHealth, 0x58);
    case kObjTieFighter2: return PART(LevelHealth, 0x58);
    case kObjTieInterceptor: return PART(LevelHealth, 0x58);
    case kObjTieVader: return PART(LevelHealth, 0x58);
    case kObjTurboLaserTurret: return PART(LevelHealth, 0x58);
    case kObjWomprat: return PART(LevelHealth, 0x58);
    case kObjXWing: return PART(LevelHealth, 0x58);
    case kObjYWing: return PART(LevelHealth, 0x58);
    case kObjYavinRebelTurret: return PART(LevelHealth, 0x58);
    case kObjYavinScoutTower: return PART(LevelHealth, 0x58);
    case kObjDummy: return PART(LevelHealth, 0x58);
    case kObjTechUpgrade: return PART(LevelHealth, 0x50);
    case kObjAttached: return PART(LevelHealth, 0x54);
    case kObjCraftSelect: return PART(LevelHealth, 0x50);
    case kObjCraftSelectCraft: return PART(LevelHealth, 0x50);
    case kObjCraftSelectCraft2: return PART(LevelHealth, 0x50);
    case kObjCraftSelectCraft7: return PART(LevelHealth, 0x50);
    case kObjCraftSelectCraft4: return PART(LevelHealth, 0x50);
    case kObjCraftSelectCraft6: return PART(LevelHealth, 0x50);
    case kObjCraftSelectCraft3: return PART(LevelHealth, 0x50);
    case kObjCraftSelectCraft5: return PART(LevelHealth, 0x50);
    case kObjCraftSelectCraft8: return PART(LevelHealth, 0x50);
    case kObjCraftSelectCraft9: return PART(LevelHealth, 0x50);
    case kObjCraftSelectCraft10: return PART(LevelHealth, 0x50);
    case kObjCraftSelectCraft11: return PART(LevelHealth, 0x50);
    case kObjCraftSelectCraft12: return PART(LevelHealth, 0x50);
    case kObjAcademyAABuilding: return PART(LevelHealth, 0x58);
    case kObjAcademyBuilding: return PART(LevelHealth, 0x58);
    case kObjAcademyPlatform: return PART(LevelHealth, 0x58);
    case kObjAcademyRadar: return PART(LevelHealth, 0x58);
    case kObjAcademyRadioTower: return PART(LevelHealth, 0x58);
    case kObjAcademySearchLight: return PART(LevelHealth, 0x58);
    case kObjAcademyShuttlePlatform: return PART(LevelHealth, 0x58);
    case kObjBespinBalloon: return PART(LevelHealth, 0x58);
    case kObjBespinBalloonEngine: return PART(LevelHealth, 0x58);
    case kObjBespinBridge: return PART(LevelHealth, 0x58);
    case kObjBespinGasContainer: return PART(LevelHealth, 0x58);
    case kObjBespinPowerGenerator: return PART(LevelHealth, 0x58);
    case kObjDsDeflectorTower: return PART(LevelHealth, 0x58);
    case kObjDs2Core: return PART(LevelHealth, 0x58);
    case kObjDs2CoreTower: return PART(LevelHealth, 0x58);
    case kObjHothCrates: return PART(LevelHealth, 0x58);
    case kObjMawBase: return PART(LevelHealth, 0x58);
    case kObjTatooineBuildings: return PART(LevelHealth, 0x50);
    case kObjYavinTempleDoor: return PART(LevelHealth, 0x58);
    case kObjXWing2: return PART(LevelHealth, 0x58);
    case kObjAWing2: return PART(LevelHealth, 0x58);
    case kObjBWing2: return PART(LevelHealth, 0x58);
    case kObjSnowSpeeder2: return PART(LevelHealth, 0x58);
    case kObjYWing2: return PART(LevelHealth, 0x58);
    case kObjDs2Fire: return PART(LevelHealth, 0x58);
    }
    return nullptr;
}

LevelSpeed* LevelObjectSpeed(const LevelObject* record) {
    switch (record->mKind) {
    case kObjGeneric: return PART(LevelSpeed, 0xA4);
    case kObjAsteroid: return PART(LevelSpeed, 0xA4);
    case kObjAtat: return PART(LevelSpeed, 0xA8);
    case kObjAtpt: return PART(LevelSpeed, 0xA4);
    case kObjAtst: return PART(LevelSpeed, 0xA4);
    case kObjAWing: return PART(LevelSpeed, 0xA4);
    case kObjBWing: return PART(LevelSpeed, 0xA4);
    case kObjFalcon: return PART(LevelSpeed, 0xA4);
    case kObjFlock: return PART(LevelSpeed, 0xA4);
    case kObjHothTripodImperialCarry: return PART(LevelSpeed, 0xA4);
    case kObjImperialATSTLander: return PART(LevelSpeed, 0xA4);
    case kObjImperialLander: return PART(LevelSpeed, 0xA4);
    case kObjImperialOfficer: return PART(LevelSpeed, 0xA4);
    case kObjImperialSnowTrooper: return PART(LevelSpeed, 0xA4);
    case kObjImperialStormTrooper: return PART(LevelSpeed, 0xA4);
    case kObjImperialStormDancer: return PART(LevelSpeed, 0xA4);
    case kObjImperialTiePilot: return PART(LevelSpeed, 0xA4);
    case kObjImperialTripodCarry: return PART(LevelSpeed, 0xA4);
    case kObjMawTrainEngine: return PART(LevelSpeed, 0xA4);
    case kObjProbeDroid: return PART(LevelSpeed, 0xA4);
    case kObjRebelAssaultTrooper: return PART(LevelSpeed, 0xA4);
    case kObjRebelPilot: return PART(LevelSpeed, 0xA4);
    case kObjRebelSnowTrooper: return PART(LevelSpeed, 0xA4);
    case kObjRebelTripodCarry: return PART(LevelSpeed, 0xA4);
    case kObjBlockadeRunner: return PART(LevelSpeed, 0xA4);
    case kObjCalamariCruiser: return PART(LevelSpeed, 0xA4);
    case kObjCalamariHeadquarter: return PART(LevelSpeed, 0xA4);
    case kObjImperialTanker: return PART(LevelSpeed, 0xA4);
    case kObjRebelCruiser: return PART(LevelSpeed, 0xA4);
    case kObjRebelCruiserIson: return PART(LevelSpeed, 0xA4);
    case kObjRebelTransport: return PART(LevelSpeed, 0xA4);
    case kObjSkyhopper: return PART(LevelSpeed, 0xA4);
    case kObjImperialShuttle: return PART(LevelSpeed, 0xA4);
    case kObjSnowSpeeder: return PART(LevelSpeed, 0xA4);
    case kObjSpaceDebris: return PART(LevelSpeed, 0x9C);
    case kObjStarDestroyer: return PART(LevelSpeed, 0xC8);
    case kObjJabbasBarge: return PART(LevelSpeed, 0xA4);
    case kObjTatooineBantha: return PART(LevelSpeed, 0xA4);
    case kObjTatooineDewback: return PART(LevelSpeed, 0xA4);
    case kObjTatooineSandcrawler: return PART(LevelSpeed, 0xA4);
    case kObjTatooineR2D2: return PART(LevelSpeed, 0xA4);
    case kObjTatooineC3PO: return PART(LevelSpeed, 0xA4);
    case kObjTieBomber: return PART(LevelSpeed, 0xA4);
    case kObjTieFighter: return PART(LevelSpeed, 0xA4);
    case kObjTieFighter2: return PART(LevelSpeed, 0xA4);
    case kObjTieInterceptor: return PART(LevelSpeed, 0xA4);
    case kObjTieVader: return PART(LevelSpeed, 0xA4);
    case kObjWomprat: return PART(LevelSpeed, 0xA4);
    case kObjXWing: return PART(LevelSpeed, 0xA4);
    case kObjYWing: return PART(LevelSpeed, 0xA4);
    case kObjDummy: return PART(LevelSpeed, 0xA4);
    case kObjTechUpgrade: return PART(LevelSpeed, 0x9C);
    case kObjAWing2: return PART(LevelSpeed, 0xA4);
    case kObjBWing2: return PART(LevelSpeed, 0xA4);
    case kObjSnowSpeeder2: return PART(LevelSpeed, 0xA4);
    case kObjYWing2: return PART(LevelSpeed, 0xA4);
    case kObjXWing2: return PART(LevelSpeed, 0xA4);
    case kObjTieFighter3: return PART(LevelSpeed, 0xA4);
    case kObjDs2Fire: return PART(LevelSpeed, 0xA4);
    }
    return nullptr;
}

LevelSight* LevelObjectSight(const LevelObject* record) {
    switch (record->mKind) {
    case kObjGeneric: return PART(LevelSight, 0xBC);
    case kObjAtat: return PART(LevelSight, 0xC0);
    case kObjAtpt: return PART(LevelSight, 0xBC);
    case kObjAtst: return PART(LevelSight, 0xBC);
    case kObjAWing: return PART(LevelSight, 0xBC);
    case kObjBWing: return PART(LevelSight, 0xBC);
    case kObjDeathStar2Turret: return PART(LevelSight, 0x84);
    case kObjDeathStarTurret: return PART(LevelSight, 0x84);
    case kObjFalcon: return PART(LevelSight, 0xBC);
    case kObjFlock: return PART(LevelSight, 0xBC);
    case kObjHothCannon: return PART(LevelSight, 0x84);
    case kObjHothIonCannon: return PART(LevelSight, 0x84);
    case kObjHothObservationTower: return PART(LevelSight, 0x84);
    case kObjHothTripodRebel: return PART(LevelSight, 0x84);
    case kObjHothTripodImperial: return PART(LevelSight, 0x84);
    case kObjHothTurret: return PART(LevelSight, 0x84);
    case kObjImperialOfficer: return PART(LevelSight, 0xBC);
    case kObjImperialSnowTrooper: return PART(LevelSight, 0xBC);
    case kObjImperialStormTrooper: return PART(LevelSight, 0xBC);
    case kObjImperialStormDancer: return PART(LevelSight, 0xBC);
    case kObjImperialTiePilot: return PART(LevelSight, 0xBC);
    case kObjImperialTripod: return PART(LevelSight, 0x84);
    case kObjMawGunSphere: return PART(LevelSight, 0x84);
    case kObjMawGunTower: return PART(LevelSight, 0x84);
    case kObjProbeDroid: return PART(LevelSight, 0xBC);
    case kObjRebelAssaultTrooper: return PART(LevelSight, 0xBC);
    case kObjRebelPilot: return PART(LevelSight, 0xBC);
    case kObjRebelSnowTrooper: return PART(LevelSight, 0xBC);
    case kObjRebelTripod: return PART(LevelSight, 0x84);
    case kObjBlockadeRunner: return PART(LevelSight, 0xBC);
    case kObjCalamariCruiser: return PART(LevelSight, 0xBC);
    case kObjCalamariHeadquarter: return PART(LevelSight, 0xBC);
    case kObjSkyhopper: return PART(LevelSight, 0xBC);
    case kObjImperialShuttle: return PART(LevelSight, 0xBC);
    case kObjSnowSpeeder: return PART(LevelSight, 0xBC);
    case kObjStarDestroyer: return PART(LevelSight, 0x84);
    case kObjStarDestroyerDestroyed: return PART(LevelSight, 0x84);
    case kObjSdIonCannon: return PART(LevelSight, 0x84);
    case kObjSdIonCannon2: return PART(LevelSight, 0x84);
    case kObjSdSmallGun: return PART(LevelSight, 0x84);
    case kObjSdSmallGun2: return PART(LevelSight, 0x84);
    case kObjTieBomber: return PART(LevelSight, 0xBC);
    case kObjTieFighter: return PART(LevelSight, 0xBC);
    case kObjTieFighter2: return PART(LevelSight, 0xBC);
    case kObjTieInterceptor: return PART(LevelSight, 0xBC);
    case kObjTieVader: return PART(LevelSight, 0xBC);
    case kObjTurboLaserTurret: return PART(LevelSight, 0x84);
    case kObjWomprat: return PART(LevelSight, 0xBC);
    case kObjXWing: return PART(LevelSight, 0xBC);
    case kObjYWing: return PART(LevelSight, 0xBC);
    case kObjYavinRebelTurret: return PART(LevelSight, 0x84);
    case kObjYavinScoutTower: return PART(LevelSight, 0x84);
    case kObjDummy: return PART(LevelSight, 0xBC);
    case kObjAcademyAABuilding: return PART(LevelSight, 0x84);
    case kObjXWing2: return PART(LevelSight, 0xBC);
    case kObjAWing2: return PART(LevelSight, 0xBC);
    case kObjBWing2: return PART(LevelSight, 0xBC);
    case kObjSnowSpeeder2: return PART(LevelSight, 0xBC);
    case kObjYWing2: return PART(LevelSight, 0xBC);
    case kObjTieFighter3: return PART(LevelSight, 0xBC);
    }
    return nullptr;
}

void* fn_7FC21BF8(const LevelObject* record) {
    switch (record->mKind) {
    case kObjTieBomber: return PART(void, 0xE0);
    }
    return nullptr;
}

// Something all kinds with health have in front of it, and some without.
void* fn_7FC21C18(const LevelObject* record) {
    switch (record->mKind) {
    case kObjAsteroid: return PART(void, 0x50);
    case kObjAtat: return PART(void, 0x54);
    case kObjAtpt: return PART(void, 0x50);
    case kObjAtst: return PART(void, 0x50);
    case kObjAWing: return PART(void, 0x50);
    case kObjBWing: return PART(void, 0x50);
    case kObjDeathStar2Turret: return PART(void, 0x50);
    case kObjDeathStarTurret: return PART(void, 0x50);
    case kObjFalcon: return PART(void, 0x50);
    case kObjFlock: return PART(void, 0x50);
    case kObjHothCannon: return PART(void, 0x50);
    case kObjHothGenerator: return PART(void, 0x50);
    case kObjHothIonCannon: return PART(void, 0x50);
    case kObjHothObservationTower: return PART(void, 0x50);
    case kObjHothTripodRebel: return PART(void, 0x50);
    case kObjHothTripodImperial: return PART(void, 0x50);
    case kObjHothTripodImperialCarry: return PART(void, 0x50);
    case kObjHothTurret: return PART(void, 0x50);
    case kObjImperialATSTLander: return PART(void, 0x50);
    case kObjImperialLander: return PART(void, 0x50);
    case kObjImperialOfficer: return PART(void, 0x50);
    case kObjImperialSnowTrooper: return PART(void, 0x50);
    case kObjImperialStormTrooper: return PART(void, 0x50);
    case kObjImperialStormDancer: return PART(void, 0x50);
    case kObjImperialTiePilot: return PART(void, 0x50);
    case kObjImperialTripod: return PART(void, 0x50);
    case kObjImperialTripodCarry: return PART(void, 0x50);
    case kObjMawGunSphere: return PART(void, 0x50);
    case kObjMawGunTower: return PART(void, 0x50);
    case kObjMawShieldGen: return PART(void, 0x50);
    case kObjMawTrainEngine: return PART(void, 0x50);
    case kObjProbeDroid: return PART(void, 0x50);
    case kObjRebelAssaultTrooper: return PART(void, 0x50);
    case kObjRebelPilot: return PART(void, 0x50);
    case kObjRebelSnowTrooper: return PART(void, 0x50);
    case kObjRebelTripod: return PART(void, 0x50);
    case kObjRebelTripodCarry: return PART(void, 0x50);
    case kObjBlockadeRunner: return PART(void, 0x50);
    case kObjCalamariCruiser: return PART(void, 0x50);
    case kObjCalamariHeadquarter: return PART(void, 0x50);
    case kObjImperialTanker: return PART(void, 0x50);
    case kObjRebelCruiser: return PART(void, 0x50);
    case kObjRebelCruiserIson: return PART(void, 0x50);
    case kObjRebelTransport: return PART(void, 0x50);
    case kObjSkyhopper: return PART(void, 0x50);
    case kObjImperialShuttle: return PART(void, 0x50);
    case kObjSnowSpeeder: return PART(void, 0x50);
    case kObjStarDestroyer: return PART(void, 0x50);
    case kObjStarDestroyerDestroyed: return PART(void, 0x50);
    case kObjSdComDeck: return PART(void, 0x50);
    case kObjSdIonCannon: return PART(void, 0x50);
    case kObjSdIonCannon2: return PART(void, 0x50);
    case kObjSdShieldGen: return PART(void, 0x50);
    case kObjSdSmallGun: return PART(void, 0x50);
    case kObjSdSmallGun2: return PART(void, 0x50);
    case kObjJabbasBarge: return PART(void, 0x50);
    case kObjTatooineBantha: return PART(void, 0x50);
    case kObjTatooineDewback: return PART(void, 0x50);
    case kObjTatooineSandcrawler: return PART(void, 0x50);
    case kObjTatooineR2D2: return PART(void, 0x50);
    case kObjTatooineC3PO: return PART(void, 0x50);
    case kObjTieBomber: return PART(void, 0x50);
    case kObjTieFighter: return PART(void, 0x50);
    case kObjTieFighter2: return PART(void, 0x50);
    case kObjTieInterceptor: return PART(void, 0x50);
    case kObjTieVader: return PART(void, 0x50);
    case kObjTurboLaserTurret: return PART(void, 0x50);
    case kObjWomprat: return PART(void, 0x50);
    case kObjXWing: return PART(void, 0x50);
    case kObjYWing: return PART(void, 0x50);
    case kObjYavinRebelTurret: return PART(void, 0x50);
    case kObjYavinScoutTower: return PART(void, 0x50);
    case kObjDummy: return PART(void, 0x50);
    case kObjAcademyAABuilding: return PART(void, 0x50);
    case kObjAcademyBuilding: return PART(void, 0x50);
    case kObjAcademyPlatform: return PART(void, 0x50);
    case kObjAcademyRadar: return PART(void, 0x50);
    case kObjAcademyRadioTower: return PART(void, 0x50);
    case kObjAcademySearchLight: return PART(void, 0x50);
    case kObjAcademyShuttlePlatform: return PART(void, 0x50);
    case kObjBespinBalloon: return PART(void, 0x50);
    case kObjBespinBalloonEngine: return PART(void, 0x50);
    case kObjBespinBridge: return PART(void, 0x50);
    case kObjBespinGasContainer: return PART(void, 0x50);
    case kObjBespinPowerGenerator: return PART(void, 0x50);
    case kObjDsDeflectorTower: return PART(void, 0x50);
    case kObjDs2Core: return PART(void, 0x50);
    case kObjDs2CoreTower: return PART(void, 0x50);
    case kObjHothCrates: return PART(void, 0x50);
    case kObjMawBase: return PART(void, 0x50);
    case kObjYavinTempleDoor: return PART(void, 0x50);
    case kObjXWing2: return PART(void, 0x50);
    case kObjAWing2: return PART(void, 0x50);
    case kObjBWing2: return PART(void, 0x50);
    case kObjSnowSpeeder2: return PART(void, 0x50);
    case kObjYWing2: return PART(void, 0x50);
    case kObjTieFighter3: return PART(void, 0x50);
    case kObjDs2Fire: return PART(void, 0x50);
    }
    return nullptr;
}
