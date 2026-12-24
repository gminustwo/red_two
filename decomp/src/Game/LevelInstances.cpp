#include "Game/Level.hpp"
#include "Game/ObjectRegistry.hpp"

// What was made from each level object. The game's compiler reached gNodes here as something of another file.

static inline void AddInstance(LevelNodes* nodes, LevelObject* object, ObjectId made) {
    if (object->mNumber == 0xFFFF) return;
    if (!nodes->mFreeInstances) {
        // Take back those whose objects are gone.
        for (u32 i = 0; i < gLevel.mData->mNumSpawns; i++) {
            LevelObject* const other = gLevel.mData->mSpawns[i];
            LevelInstance* next;
            for (ObjectId id = LevelObjectFirst(other, &next); id != kNoObject; id = LevelObjectNext(&next)) {
                if (!ObjectById(id)) LevelObjectRemoveInstance(other, id);
            }
        }
    }
    LevelInstance* const instance = nodes->mFreeInstances;
    if ((nodes->mFreeInstances = instance->mNext) != nullptr) instance->mNext->mPrev = nullptr;
    if ((instance->mNext = object->mInstances) != nullptr) instance->mNext->mPrev = instance;
    instance->mPrev = nullptr;
    object->mInstances = instance;
    instance->mObject = made;
}

void LevelObjectAddInstance(LevelObject* object, ObjectId made) { AddInstance(&gNodes, object, made); }

void LevelObjectRemoveInstance(LevelObject* object, ObjectId made) {
    if (object->mNumber == 0xFFFF) return;
    for (LevelInstance* instance = object->mInstances; instance; instance = instance->mNext) {
        if (instance->mObject != made) continue;
        if (!instance->mPrev) {
            object->mInstances = instance->mNext;
        } else {
            instance->mPrev->mNext = instance->mNext;
        }
        if (instance->mNext) instance->mNext->mPrev = instance->mPrev;
        if ((instance->mNext = gNodes.mFreeInstances) != nullptr) instance->mNext->mPrev = instance;
        instance->mPrev = nullptr;
        gNodes.mFreeInstances = instance;
        return;
    }
}

ObjectId LevelObjectFirst(const LevelObject* object, LevelInstance** next) {
    if (!object->mInstances) return kNoObject;
    if (next) *next = object->mInstances->mNext;
    return object->mInstances->mObject;
}

ObjectId LevelObjectNext(LevelInstance** next) {
    LevelInstance* const instance = *next;
    if (!instance || instance->mObject == kNoObject) return kNoObject;
    *next = instance->mNext;
    return instance->mObject;
}
