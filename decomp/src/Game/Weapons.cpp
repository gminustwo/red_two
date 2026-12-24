#include "Game/Weapons.hpp"

#include "Game/Bolts.hpp"
#include "Game/Bomb.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Rocket.hpp"

void WeaponsLoad() {
    BoltsLoad();
    BombsLoad();
    TorpedoModelLoad();
    MissileModelLoad();
}

void WeaponsDrop() {
    TorpedoModelUnload();
    MissileModelUnload();
    BoltsDrop();
}

void HitClear(HitInfo* hit) {
    hit->mShooter = kNoObject;
    hit->x00_ = -1;
    hit->mSide = 0;
    hit->mKind = 0;
    hit->mAmount = 0;
    hit->mWhere = nullptr;
    hit->mDirection = nullptr;
}

s32 HitObject(HitInfo* hit, WObject* object) {
    if (object) {
        if (gGame.mInScene) hit->mAmount = 0;
        return object->mTable->Damage(object, hit);
    }
    return -1;
}

s32 HitObjectId(HitInfo* hit, ObjectId id) {
    WObject* object = ObjectById(id);
    if (object) {
        if (gGame.mInScene) hit->mAmount = 0;
        return object->mTable->Damage(object, hit);
    }
    return -1;
}
