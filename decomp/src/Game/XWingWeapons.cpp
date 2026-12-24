#include "Game/XWing.hpp"

#include "Engine/ModelPackage.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftWeapons.hpp"

// The bones of the model that shots leave from.
struct XWingGunBones {
    s32 mOutside[4];
    s32 mCockpit[4];

    s32 GetOutside(u32 gun) const { return mOutside[gun]; }
    s32 GetCockpit(u32 gun) const { return mCockpit[gun]; }
};
struct XWingTubeBones {
    s32 mOutside[2];
    s32 mCockpit[2];
};
const XWingGunBones kXWingGuns = {{0x1F, 0x18, 0x10, 9}, {3, 4, 7, 6}};
const XWingTubeBones kXWingTubes = {{0x25, 0x26}, {8, 9}};

void XWingFire(XWingLasers* lasers, s32 shot) {
    Placement muzzle;
    s32 bone;
    u32 kind;
    const u32 flashOwner = lbl_80095DC8->InCockpit() ? lasers->mCraft->GetCockpit()->mId : lasers->mCraft->GetId();
    const f32 length = lasers->mCraft->GetData()->GetBoltLength();
    const f32 width = lasers->mCraft->GetData()->GetBoltWidth();
    const f32 time = lasers->mCraft->GetData()->GetBoltTime();
    const f32 flashTime = 0.09f * lasers->mCraft->GetData()->GetBoltWidth();
    const f32 flashSize = 0.95f * lasers->mCraft->GetData()->GetBoltLength();
    const f32 x134 = lasers->mCraft->GetData()->X134();
    const f32 x138 = lasers->mCraft->GetData()->X138();

    switch (shot) {
    case 2: {
        kind = LasersBolt(lasers, 0);
        if (GetCraftCamera()->InCockpit()) {
            bone = kXWingGuns.mCockpit[lasers->mGun];
            ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
        } else {
            bone = kXWingGuns.mOutside[lasers->mGun];
            ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
        }
        MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
        fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);   // towards what is ahead
        BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                 x134, x138);
        fn_7FD512F8(GetCraftCamera()->InCockpit() ? 4 : 3, &muzzle, 0);
        ShotFlashAdd(1, &muzzle.mPos, 0xFF, 3.0f, 8.0f);
        lasers->mGun = (lasers->mGun + 1) & 3;
        break;
    }
    case 1: {
        lasers->mGun = (lasers->mGun + 1) & 2;
        kind = LasersBolt(lasers, 0);
        for (u8 i = 0; i < 2; i++) {
            if (GetCraftCamera()->InCockpit()) {
                const Cockpit* cockpit = lasers->mCraft->GetCockpit();
                bone = kXWingGuns.mCockpit[lasers->mGun];
                ModelBonePlace(&muzzle, cockpit->mModel, &cockpit->mPlace, bone);
            } else {
                bone = kXWingGuns.mOutside[lasers->mGun];
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
            }
            MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
            fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
            BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                     x134, x138);
            fn_7FD512F8(GetCraftCamera()->InCockpit() ? 4 : 3, &muzzle, 0);
            ShotFlashAdd(1, &muzzle.mPos, 0xFF, 3.0f, 8.0f);
            lasers->mGun = (lasers->mGun + 1) & 3;
        }
        break;
    }
    case 3: {
        kind = LasersBolt(lasers, 1);
        if (GetCraftCamera()->InCockpit()) {
            u8 i, gun;
            for (gun = i = 0; i < 4; gun++, i++) {
                bone = kXWingGuns.GetCockpit(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
                MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                fn_7FD512F8(4, &muzzle, 0);
                ShotFlashAdd(1, &muzzle.mPos, 0xFF, 3.0f, 50.0f);
            }
        } else {
            u8 i, gun;
            for (gun = i = 0; i < 4; gun++, i++) {
                bone = kXWingGuns.GetOutside(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
                MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                fn_7FD512F8(3, &muzzle, 0);
                ShotFlashAdd(1, &muzzle.mPos, 0xFF, 3.0f, 50.0f);
            }
        }
        break;
    }
    }
}

s32 XWingMissileMuzzle(XWingMissiles* missiles, Placement* out, Craft* craft, bool stay) {
    s32 bone;
    if (lbl_80095DC8->InCockpit()) {
        bone = kXWingTubes.mCockpit[missiles->mTube];
        ModelBonePlace(out, craft->mCockpit->mModel, &craft->GetCockpit()->mPlace, bone);
    } else {
        bone = kXWingTubes.mOutside[missiles->mTube];
        ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
    }
    if (!stay) missiles->mTube ^= 1;
    return bone;
}

void XWingWeaponsInit(XWing* craft, u32 slot, u8 link) {
    CraftWeaponsLoad(&craft->mHealth);
    craft->WeaponsReset(slot, link);
    MissilesLoad(&craft->mMissiles, craft, slot);
}

void XWingWeaponsReset(XWing* craft, u32 slot, u8 link) {
    CraftWeaponsReset(&craft->mHealth);
    LasersReset(&craft->mLasers, link);
    craft->mLasers.mGun = 0;
    WeaponInit(&craft->mMissiles, craft, slot);
    craft->mMissiles.mTube = 0;
}

void XWingWeaponsClose(XWing* craft) {
    craft->WeaponsLock();
    MissilesDrop(&craft->mMissiles, craft);
    CraftWeaponsDrop(&craft->mHealth);
}

void XWingWeaponsUnlock(XWing* craft) {
    craft->mMissiles.Unlock();
    CraftWeaponsShow(&craft->mHealth);
}

void XWingWeaponsLock(XWing* craft) {
    craft->mMissiles.Lock();
    CraftWeaponsHide(&craft->mHealth);
}

bool XWingWeaponsDisable(XWing* craft) {
    if (CraftWeaponsDisable(&craft->mHealth)) {
        craft->WeaponsLock();
        craft->mLasers.x1d_ = true;
        MissilesDisable(&craft->mMissiles, craft);
        return true;
    }
    return false;
}

bool XWingWeaponsEnable(XWing* craft) {
    if (CraftWeaponsEnable(&craft->mHealth)) {
        craft->mLasers.x1d_ = false;
        MissilesEnable(&craft->mMissiles, craft);
        craft->WeaponsUnlock();
        return true;
    }
    return false;
}

f32 XWingLaserCharge(XWing* craft) { return craft->mLasers.x14_; }

void XWingFillAmmo(XWing* craft, s32 count) {
    craft->mMissiles.mCount = count;
    craft->mMissiles.mMax = count;
}
void XWingSetAmmo(XWing* craft, s32 count) { craft->mMissiles.mCount = count; }
s32 XWingGetAmmo(XWing* craft) { return craft->mMissiles.mCount; }
void XWingSetSlot(XWing* craft, u32 slot) { MissilesSetSlot(&craft->mMissiles, slot); }
s32 XWingGetSlot(XWing* craft) { return MissilesSlot(&craft->mMissiles); }
bool XWingTargets(XWing* craft, u32* targets, u32* count) { return MissilesTargets(&craft->mMissiles, targets, count); }
void XWingForgetTargets(XWing* craft) { MissilesForgetTargets(&craft->mMissiles); }

void XWingDrawMarks(XWing* craft, u32 r4) {
    craft->mMissiles.x10_(r4, nullptr, 0.0f, 0.0f);
    CraftWeaponsDraw(&craft->mHealth, r4);
}

void XWingWeaponsUpdate(XWing* craft, f32 dt) {
    const s32 shot = LasersTrigger(&craft->mLasers, craft->mInput, dt);
    switch (shot) {
    case 1:
    case 2:
    case 3:
        XWingFire(&craft->mLasers, shot);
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

void XWingMissileSound(XWingMissiles*, const Placement* at) {
    if (!lbl_80095DC8->InCockpit())
        fn_7FD512F8(5, at, 0);
    else
        fn_7FD512F8(6, at, 0);
}
