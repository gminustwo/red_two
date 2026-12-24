#include "Game/Targeting.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftWeapons.hpp"

enum { kMostObjects = 10 };

s32 TargetsAmong(const ObjectId* objects, s32 numObjects, MissileTarget* out, s32 most, const Placement* from, const Vec3* dir) {
    f32 distances[kMostObjects];
    s32 i;
    s32 count = 0;
    for (i = 0; i < numObjects; i++) {
        WObject* object = ObjectById(objects[i]);
        if (object) {
            const s32 point = object->mTable->FindPoint(object, &from->mPos, dir);
            if (point != -1) {
                Vec3 at;
                if (object->mTable->GetPoint(object, point, &at)) {
                    Vec3 way;
                    VecSub(&way, &from->mPos, &at);
                    const f32 distance = VecLengthSq(&way);
                    s32 place;
                    for (place = 0; place < count; place++) {
                        if (distance < distances[place]) {
                            for (s32 j = count < most ? count : count - 1; j > place; j--) {
                                distances[j] = distances[j - 1];
                                out[j] = out[j - 1];
                            }
                            break;
                        }
                    }
                    if (place < most) {
                        distances[place] = distance;
                        out[place].mObject = objects[i];
                        out[place].mPoint = point;
                        if (count < most) count++;
                    }
                }
            }
        }
    }
    return count;
}

static inline s32 Find(MissileTarget* out, s32 most, const Placement* from, const Vec3* dir, const ObjectSearch* search,
                       const s32* kinds) {
    ObjectId objects[kMostObjects];
    const s32 count = ObjectsFind(objects, kMostObjects, from, dir, search, kinds);
    if (count == 0) return 0;
    return TargetsAmong(objects, count, out, most, from, dir);
}

s32 TargetsFind(MissileTarget* out, s32 most, const Placement* from, const Vec3* dir, const ObjectSearch* search,
                const s32* kinds) {
    return Find(out, most, from, dir, search, kinds);
}

s32 TargetsFindAmong(MissileTarget* out, s32 most, const Placement* from, const Vec3* dir, const ObjectSearch* search,
                     const MissileTarget* among) {
    ObjectId objects[kMostObjects];
    ObjectId ids[kMostObjects + 1];
    s32 i;
    for (i = 0; among[i].mObject != kNoObject; i++) ids[i] = among[i].mObject;
    ids[i] = kNoObject;
    const s32 count = ObjectsFindAmong(objects, kMostObjects, from, dir, search, ids);
    if (count == 0) return 0;
    return TargetsAmong(objects, count, out, most, from, dir);
}

s32 TargetsNear(MissileTarget* out, s32 most, const Placement* from, const s32* kinds) {
    ObjectId objects[kMostObjects];
    const s32 count = ObjectsByDistance(objects, most, from, kinds);
    if (count == 0) return 0;
    return TargetsAmong(objects, count, out, most, from, nullptr);
}

s32 TargetsNearAmong(MissileTarget* out, s32 most, const Placement* from, const MissileTarget* among) {
    ObjectId objects[kMostObjects];
    ObjectId ids[kMostObjects + 1];
    s32 i;
    for (i = 0; among[i].mObject != kNoObject; i++) ids[i] = among[i].mObject;
    ids[i] = kNoObject;
    const s32 count = ObjectsSortByDistance(objects, kMostObjects, from, ids);
    if (count == 0) return 0;
    return TargetsAmong(objects, count, out, most, from, nullptr);
}

bool fn_7FC6D310(Placement* muzzle, const Placement* aim, u32 kind, f32 range, f32 cosine, f32 turn) {
    ObjectSearch search;
    s32 kinds[2];
    MissileTarget target;
    Vec3 dir;
    Placement place;
    search.mHow = kSearchCone | kSearchNearestFirst;
    search.mWidth = 1.0f;
    search.mCosine = cosine;
    search.mNear = 0.0f;
    kinds[0] = kind;
    kinds[1] = kNumObjectKinds;
    VecScale(&dir, &aim->mAxis.z, range);
    if (Find(&target, 1, aim, &dir, &search, kinds) == 0) return false;
    if (target.mPoint == -1) {
        PlacementTurnTo(muzzle, ObjectPlace(target.mObject), turn);
    } else {
        WObject* object = ObjectById(target.mObject);
        place = object->mPlace;
        if (object->mTable->GetPoint(object, target.mPoint, &place.mPos))
            PlacementTurnTo(muzzle, &place, turn);
        else
            PlacementTurnTo(muzzle, &object->mPlace, turn);
    }
    return true;
}

bool fn_7FC6D4A4(const Placement* place, u32 kind, f32* sideways, f32* up, f32 range, f32 cosine) {
    ObjectSearch search;
    s32 kinds[2];
    ObjectId object;
    Vec3 dir, flat, high;
    Mtx34 m, inverse;
    search.mHow = kSearchCone | kSearchNearestFirst;
    search.mWidth = 1.0f;
    search.mCosine = cosine;
    search.mNear = 0.0f;
    kinds[0] = kind;
    kinds[1] = kNumObjectKinds;
    VecScale(&dir, &place->mAxis.z, range);
    if (ObjectsFind(&object, 1, place, &dir, &search, kinds) == 0) return false;
    PlacementMatrix(place, &m);
    fn_7FC904DC(&inverse, &m);
    fn_7FC8F9F0(&flat, &inverse, &ObjectPlace(object)->mPos);
    high.x = 0.0f;
    high.y = flat.y;
    high.z = flat.z;
    flat.y = 0.0f;
    fn_7FC90D50(&high);
    fn_7FC90D50(&flat);
    *sideways = fn_7FC8DCF4(flat.x);
    *up = fn_7FC8DCF4(high.y);
    return true;
}
