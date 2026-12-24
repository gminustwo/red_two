#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Rocket.hpp"

void fn_7FC6CBD0(Homing* homing, WObject* object, s32 bone, const LevelObject* record) {
    AiSeekerInit(homing, object, bone, record, 0);
    homing->mTurnRate = 90.0f;
}

bool fn_7FC6CC08(Homing* homing) {
    AiSeekerUpdate(homing, gObjectDelta);
    if (!ObjectById(homing->mTarget.mObject)) return false;
    Placement* place = &homing->mObject->mPlace;
    WObject* target = ObjectById(homing->mTarget.mObject);
    Vec3 way, axis;
    Vec4 rotation;
    Vec3 point;
    const Vec3* to;
    if (homing->mTarget.mPoint != -1) {
        if (target->mTable->GetPoint(target, homing->mTarget.mPoint, &point))
            to = &point;
        else
            to = &target->mPlace.mPos;
    } else {
        to = &target->mPlace.mPos;
    }
    VecSub(&way, to, &place->mPos);
    fn_7FC90D24(&way);
    fn_7FC8FC40(&axis, &place->mAxis.z, &way);
    const f32 angle = fn_7FC8DE10(VecDot(&place->mAxis.z, &way));
    fn_7FC8EBB0(&rotation, &axis, FAtMost(gObjectDelta * (0.017453292f * homing->mTurnRate), angle));
    fn_7FC8E9E0(&place->mAxis.z, &place->mAxis.z, &rotation);
    fn_7FC8E9E0(&place->mAxis.x, &place->mAxis.x, &rotation);
    fn_7FC8E9E0(&place->mAxis.y, &place->mAxis.y, &rotation);
    VecScale(&place->x30_, &place->mAxis.z, place->x3c_);
    PlacementSquare(place);
    return true;
}
