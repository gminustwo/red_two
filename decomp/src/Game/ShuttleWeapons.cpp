#include "Game/Shuttle.hpp"

#include "Engine/ModelPackage.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftWeapons.hpp"

// Bones of the craft, and of the cockpit when it is in view
struct ShuttleGunBones {
    s32 mOutside[8];
    s32 mCockpit[8];

    s32 GetOutside(u8 gun) const { return mOutside[gun]; }
    s32 GetCockpit(u8 gun) const { return mCockpit[gun]; }
};
struct ShuttleTubeBones {
    s32 mOutside[2];
    s32 mCockpit[2];
};
const ShuttleGunBones kShuttleGuns = {{10, 12, 16, 31, 9, 13, 17, 32}, {4, 6, 10, 14, 3, 7, 11, 15}};
const ShuttleTubeBones kShuttleTubes = {{0x2E, 0x2F}, {0x13, 0x12}};

void ShuttleFire(ShuttleLasers* lasers, s32 how) {
    Placement muzzle;
    s32 bone;
    u32 kind;
    const u32 owner = InCockpit() ? lasers->mCraft->GetCockpit()->GetId() : lasers->mCraft->GetId();
    const f32 length = lasers->mCraft->GetData()->GetBoltLength();
    const f32 width = lasers->mCraft->GetData()->GetBoltWidth();
    const f32 time = lasers->mCraft->GetData()->GetBoltTime();
    const f32 flashWidth = 0.09f * lasers->mCraft->GetData()->GetBoltWidth();
    const f32 flashLength = 0.95f * lasers->mCraft->GetData()->GetBoltLength();
    const f32 x134 = lasers->mCraft->GetData()->X134();
    const f32 x138 = lasers->mCraft->GetData()->X138();

    switch (how) {
    case 2: {
        kind = LasersBolt(lasers, 0);
        if (InCockpit()) {
            bone = kShuttleGuns.mCockpit[lasers->mGun];
            ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
        } else {
            bone = kShuttleGuns.mOutside[lasers->mGun];
            ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
        }
        MuzzleFlash(owner, bone, 0, flashLength, flashWidth, 0.26f * -flashWidth);
        fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
        BoltFire(&muzzle, 0, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f, x134,
                 x138);
        fn_7FD512F8(InCockpit() ? 0x63 : 0x62, &muzzle, 0);
        ShotFlashAdd(0, &muzzle.mPos, 0xFF, 3.0f, 8.0f);
        lasers->mGun = (lasers->mGun + 1) & 7;
        break;
    }
    case 1: {
        kind = LasersBolt(lasers, 0);
        for (u8 i = 0; i < 2; i++) {
            if (InCockpit()) {
                const Cockpit* cockpit = lasers->mCraft->GetCockpit();
                bone = kShuttleGuns.GetCockpit(lasers->mGun);
                ModelBonePlace(&muzzle, cockpit->mModel, &cockpit->mPlace, bone);
            } else {
                bone = kShuttleGuns.GetOutside(lasers->mGun);
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
            }
            MuzzleFlash(owner, bone, 0, flashLength, flashWidth, 0.26f * -flashWidth);
            fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
            BoltFire(&muzzle, 0, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                     x134, x138);
            fn_7FD512F8(InCockpit() ? 0x63 : 0x62, &muzzle, 0);
            ShotFlashAdd(0, &muzzle.mPos, 0xFF, 3.0f, 8.0f);
            lasers->mGun = (lasers->mGun + 1) & 7;
        }
        break;
    }
    case 3: {
        kind = LasersBolt(lasers, 1);
        if (InCockpit()) {
            u8 i, gun;
            for (gun = i = 0; i < 8; gun++, i++) {
                bone = kShuttleGuns.GetCockpit(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
                MuzzleFlash(owner, bone, 0, flashLength, flashWidth, 0.26f * -flashWidth);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 0, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                fn_7FD512F8(0x63, &muzzle, 0);
                ShotFlashAdd(0, &muzzle.mPos, 0xFF, 3.0f, 50.0f);
            }
        } else {
            u8 i, gun;
            for (gun = i = 0; i < 8; gun++, i++) {
                bone = kShuttleGuns.GetOutside(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
                MuzzleFlash(owner, bone, 0, flashLength, flashWidth, 0.26f * -flashWidth);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 0, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                fn_7FD512F8(0x62, &muzzle, 0);
                ShotFlashAdd(0, &muzzle.mPos, 0xFF, 3.0f, 50.0f);
            }
        }
        break;
    }
    }
}

// Where the next missile leaves from. Returns the bone.
s32 ShuttleMissileMuzzle(ShuttleMissiles* missiles, Placement* out, Craft* craft, bool stay) {
    s32 bone;
    if (InCockpit()) {
        bone = kShuttleTubes.mCockpit[missiles->mTube];
        ModelBonePlace(out, craft->mCockpit->mModel, &craft->mCockpit->GetPlace(), bone);
    } else {
        bone = kShuttleTubes.mOutside[missiles->mTube];
        ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
    }
    if (!stay) missiles->mTube ^= 1;
    return bone;
}

void ShuttleWeaponsInit(Shuttle* craft, u32 slot, u8 link) {
    CraftWeaponsLoad(&craft->mHealth);
    craft->WeaponsReset(slot, link);
    MissilesLoad(&craft->mMissiles, craft, slot);
}

void ShuttleWeaponsReset(Shuttle* craft, u32 slot, u8 link) {
    CraftWeaponsReset(&craft->mHealth);
    LasersReset(&craft->mLasers, link);
    craft->mLasers.mGun = 0;
    WeaponInit(&craft->mMissiles, craft, slot);
    craft->mMissiles.mTube = 0;
}

void ShuttleWeaponsClose(Shuttle* craft) {
    craft->WeaponsLock();
    MissilesDrop(&craft->mMissiles, craft);
    CraftWeaponsDrop(&craft->mHealth);
}

void ShuttleWeaponsUnlock(Shuttle* craft) {
    craft->mMissiles.Unlock();
    CraftWeaponsShow(&craft->mHealth);
}

void ShuttleWeaponsLock(Shuttle* craft) {
    craft->mMissiles.Lock();
    CraftWeaponsHide(&craft->mHealth);
}

bool ShuttleWeaponsDisable(Shuttle* craft) {
    if (CraftWeaponsDisable(&craft->mHealth)) {
        craft->WeaponsLock();
        craft->mLasers.x1d_ = true;
        MissilesDisable(&craft->mMissiles, craft);
        return true;
    }
    return false;
}

bool ShuttleWeaponsEnable(Shuttle* craft) {
    if (CraftWeaponsEnable(&craft->mHealth)) {
        craft->mLasers.x1d_ = false;
        MissilesEnable(&craft->mMissiles, craft);
        craft->WeaponsUnlock();
        return true;
    }
    return false;
}

f32 ShuttleLaserCharge(Shuttle* craft) { return craft->mLasers.x14_; }

void ShuttleSetSlot(Shuttle* craft, u32 slot) { MissilesSetSlot(&craft->mMissiles, slot); }
s32 ShuttleGetSlot(Shuttle* craft) { return MissilesSlot(&craft->mMissiles); }
bool ShuttleTargets(Shuttle* craft, u32* targets, u32* count) { return MissilesTargets(&craft->mMissiles, targets, count); }
void ShuttleForgetTargets(Shuttle* craft) { MissilesForgetTargets(&craft->mMissiles); }

void ShuttleDrawMarks(Shuttle* craft, u32 r4) {
    craft->mMissiles.x10_(r4, nullptr, 0.0f, 0.0f);
    CraftWeaponsDraw(&craft->mHealth, r4);
}

void ShuttleWeaponsUpdate(Shuttle* craft, f32 dt) {
    const s32 how = LasersTrigger(&craft->mLasers, craft->mInput, dt);
    switch (how) {
    case 1:
    case 2:
    case 3:
        ShuttleFire(&craft->mLasers, how);
        break;
    }
    MissilesFireGun(&craft->mMissiles, craft);
    MissilesUpdate(&craft->mMissiles, craft);
    CraftWeaponsUpdate(&craft->mHealth, dt);
}

void ShuttleMissileSound(ShuttleMissiles*, const Placement*) {}
