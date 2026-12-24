#include "Game/LevelPlace.hpp"

#include "Engine/Math.hpp"

void fn_7FC22824(Placement* out, const LevelObject* object) {
    Mtx34 m;
    fn_7FC8FF80(&m, object->mAngles.x);
    fn_7FC908C0(&m, object->mAngles.y);
    fn_7FC90960(&m, object->mAngles.z);
    fn_7FC907C8(&m, &object->mPos);
    PlacementFromScaledMatrix(out, &m);
    out->mScale = 1.0f;
    out->x30_.x = 0.0f;
    out->x30_.y = 0.0f;
    out->x30_.z = 0.0f;
    out->x3c_ = 0.0f;
}

void fn_7FC228B0(Mtx34* out, const LevelObject* object) {
    fn_7FC8FF80(out, object->mAngles.x);
    fn_7FC908C0(out, object->mAngles.y);
    fn_7FC90960(out, object->mAngles.z);
    fn_7FC907C8(out, &object->mPos);
}

void fn_7FC22910(LevelObject* object, const Mtx34* m) {
    Placement place;
    PlacementFromScaledMatrix(&place, m);
    PlacementAngles(&place, &object->mAngles);
    VecScale(&object->mAngles, &object->mAngles, 57.29578f);
    object->mPos = place.mPos;
}
