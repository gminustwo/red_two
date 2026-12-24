#pragma once

#include "Game/CraftParts.hpp"
#include "Game/ObjectRegistry.hpp"
#include "types.h"

extern const s32 lbl_800982F0[2];           // the kinds that can stay a target

inline bool IsTarget(u32 id) {
    WObject* object = ObjectById(id);
    if (object && !(object->mFlags & 0x100000)) return WObjectIsAny(object, lbl_800982F0, 2);
    return false;
}

// Looks for objects to shoot at: a search for objects first, then for each one the point it offers. The results are the
// nearest ones by the distance between that point and 'from'. dir reaches as far as the search does.

s32 TargetsAmong(const ObjectId* objects, s32 numObjects, MissileTarget* out, s32 most, const Placement* from, const Vec3* dir);
s32 TargetsFind(MissileTarget* out, s32 most, const Placement* from, const Vec3* dir, const ObjectSearch* search,
                const s32* kinds);
s32 TargetsFindAmong(MissileTarget* out, s32 most, const Placement* from, const Vec3* dir, const ObjectSearch* search,
                     const MissileTarget* among);
s32 TargetsNear(MissileTarget* out, s32 most, const Placement* from, const s32* kinds);
s32 TargetsNearAmong(MissileTarget* out, s32 most, const Placement* from, const MissileTarget* among);
