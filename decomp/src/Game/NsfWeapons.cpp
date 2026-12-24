#include "Game/Nsf.hpp"

#include "Engine/ModelPackage.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftWeapons.hpp"

// Bones of the craft, and of the cockpit when it is in view
struct NsfGunBones {
    s32 mOutside[2];
    s32 mCockpit[2];

    s32 GetOutside(u8 gun) const { return mOutside[gun]; }
    s32 GetCockpit(u8 gun) const { return mCockpit[gun]; }
};
struct NsfTubeBones {
    s32 mOutside[1];
    s32 mCockpit[1];
};
const NsfGunBones kNsfGuns = {{6, 7}, {6, 7}};
const NsfTubeBones kNsfTubes = {{3}, {3}};

void NsfFire(NsfLasers* lasers, s32 how) {
    Placement muzzle;
    s32 bone;
    u32 kind;
    const u32 owner = InCockpit() ? lasers->mCraft->GetCockpit()->GetId() : lasers->mCraft->GetId();
    const f32 length = lasers->mCraft->GetData()->GetBoltLength();
    const f32 width = lasers->mCraft->GetData()->GetBoltWidth();
    const f32 time = lasers->mCraft->GetData()->GetBoltTime();
    const f32 flashWidth = 0.09f * lasers->mCraft->GetData()->GetBoltWidth();
    const f32 flashLength = 0.75f * lasers->mCraft->GetData()->GetBoltLength();
    const f32 x134 = lasers->mCraft->GetData()->X134();
    const f32 x138 = lasers->mCraft->GetData()->X138();

    switch (how) {
    case 2: {
        kind = LasersBolt(lasers, 0);
        if (InCockpit()) {
            bone = kNsfGuns.mCockpit[lasers->mGun];
            ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
        } else {
            bone = kNsfGuns.mOutside[lasers->mGun];
            ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
        }
        MuzzleFlash(owner, bone, 0, flashLength, flashWidth, 0.26f * -flashWidth);
        fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
        BoltFire(&muzzle, 0, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f, x134,
                 x138);
        fn_7FD512F8(InCockpit() ? 0x77 : 0x76, &muzzle, 0);
        lasers->mGun ^= 1;
        break;
    }
    case 1: {
        kind = LasersBolt(lasers, 0);
        for (u8 i = 0; i < 2; i++) {
            if (InCockpit()) {
                const Cockpit* cockpit = lasers->mCraft->GetCockpit();
                bone = kNsfGuns.GetCockpit(lasers->mGun);
                ModelBonePlace(&muzzle, cockpit->mModel, &cockpit->mPlace, bone);
            } else {
                bone = kNsfGuns.GetOutside(lasers->mGun);
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
            }
            MuzzleFlash(owner, bone, 0, flashLength, flashWidth, 0.26f * -flashWidth);
            fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
            BoltFire(&muzzle, 0, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                     x134, x138);
            fn_7FD512F8(InCockpit() ? 0x77 : 0x76, &muzzle, 0);
            ShotFlashAdd(0, &muzzle.mPos, 0xFF, 0.6f, 8.0f);
            lasers->mGun ^= 1;
        }
        break;
    }
    case 3: {
        kind = LasersBolt(lasers, 1);
        if (InCockpit()) {
            u8 i, gun;
            for (gun = i = 0; i < 2; gun++, i++) {
                bone = kNsfGuns.GetCockpit(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
                MuzzleFlash(owner, bone, 0, flashLength, flashWidth, 0.26f * -flashWidth);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 0, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                fn_7FD512F8(0x77, &muzzle, 0);
                ShotFlashAdd(0, &muzzle.mPos, 0xFF, 1.0f, 50.0f);
            }
        } else {
            u8 i, gun;
            for (gun = i = 0; i < 2; gun++, i++) {
                bone = kNsfGuns.GetOutside(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
                MuzzleFlash(owner, bone, 0, flashLength, flashWidth, 0.26f * -flashWidth);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 0, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                fn_7FD512F8(0x76, &muzzle, 0);
                ShotFlashAdd(0, &muzzle.mPos, 0xFF, 1.5f, 50.0f);
            }
        }
        break;
    }
    }
}

// Where the next missile leaves from. Returns the bone.
s32 NsfMissileMuzzle(NsfMissiles* missiles, Placement* out, Craft* craft, bool) {
    s32 bone;
    if (InCockpit()) {
        bone = kNsfTubes.mCockpit[missiles->mTube];
        ModelBonePlace(out, craft->mCockpit->mModel, &craft->mCockpit->GetPlace(), bone);
    } else {
        bone = kNsfTubes.mOutside[missiles->mTube];
        ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
    }
    return bone;
}

void NsfWeaponsInit(Nsf* craft, u32 slot, u8 link) {
    CraftWeaponsLoad(&craft->mHealth);
    craft->WeaponsReset(slot, link);
    MissilesLoad(&craft->mMissiles, craft, slot);
}

void NsfWeaponsReset(Nsf* craft, u32 slot, u8 link) {
    CraftWeaponsReset(&craft->mHealth);
    LasersReset(&craft->mLasers, link);
    craft->mLasers.mGun = 0;
    WeaponInit(&craft->mMissiles, craft, slot);
    craft->mMissiles.mTube = 0;
}

void NsfWeaponsClose(Nsf* craft) {
    craft->WeaponsLock();
    MissilesDrop(&craft->mMissiles, craft);
    CraftWeaponsDrop(&craft->mHealth);
}

void NsfWeaponsUnlock(Nsf* craft) {
    craft->mMissiles.Unlock();
    CraftWeaponsShow(&craft->mHealth);
}

void NsfWeaponsLock(Nsf* craft) {
    craft->mMissiles.Lock();
    CraftWeaponsHide(&craft->mHealth);
}

bool NsfWeaponsDisable(Nsf* craft) {
    if (CraftWeaponsDisable(&craft->mHealth)) {
        craft->WeaponsLock();
        craft->mLasers.x1d_ = true;
        MissilesDisable(&craft->mMissiles, craft);
        return true;
    }
    return false;
}

bool NsfWeaponsEnable(Nsf* craft) {
    if (CraftWeaponsEnable(&craft->mHealth)) {
        craft->mLasers.x1d_ = false;
        MissilesEnable(&craft->mMissiles, craft);
        craft->WeaponsUnlock();
        return true;
    }
    return false;
}

f32 NsfLaserCharge(Nsf* craft) { return craft->mLasers.x14_; }

void NsfFillAmmo(Nsf* craft, s32 count) {
    craft->mMissiles.mCount = count;
    craft->mMissiles.mMax = count;
}

void NsfSetAmmo(Nsf* craft, s32 count) { craft->mMissiles.mCount = count; }
s32 NsfGetAmmo(Nsf* craft) { return craft->mMissiles.mCount; }

void NsfSetSlot(Nsf* craft, u32 slot) { MissilesSetSlot(&craft->mMissiles, slot); }
s32 NsfGetSlot(Nsf* craft) { return MissilesSlot(&craft->mMissiles); }
bool NsfTargets(Nsf* craft, u32* targets, u32* count) { return MissilesTargets(&craft->mMissiles, targets, count); }
void NsfForgetTargets(Nsf* craft) { MissilesForgetTargets(&craft->mMissiles); }

void NsfDrawMarks(Nsf* craft, u32 r4) {
    craft->mMissiles.x10_(r4, nullptr, 0.0f, 0.0f);
    CraftWeaponsDraw(&craft->mHealth, r4);
}

void NsfWeaponsUpdate(Nsf* craft, f32 dt) {
    const s32 how = LasersTrigger(&craft->mLasers, craft->mInput, dt);
    switch (how) {
    case 1:
    case 2:
    case 3:
        NsfFire(&craft->mLasers, how);
        break;
    }
    switch (s32(MissilesSlot(&craft->mMissiles))) {
    case 0:
    case 2:
        WeaponUpdate(&craft->mMissiles, craft);
        break;
    case 1:
    case 3:
        MissilesFireAtOne(&craft->mMissiles, craft);
        break;
    }
    MissilesUpdate(&craft->mMissiles, craft);
    CraftWeaponsUpdate(&craft->mHealth, dt);
}

void NsfMissileSound(NsfMissiles*, const Placement* place) {
    if (!InCockpit())
        fn_7FD512F8(0x78, place, 0);
    else
        fn_7FD512F8(0x79, place, 0);
}
