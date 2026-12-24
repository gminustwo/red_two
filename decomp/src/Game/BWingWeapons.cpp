#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "Game/BWing.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Game.hpp"
#include "Game/Stats.hpp"

// The bones of the model that shots leave from, outside and in the cockpit.
struct BWingGunBones {
    s32 mOutside[3];
    s32 mCockpit[3];

    s32 GetOutside(u8 gun) const { return mOutside[gun]; }
    s32 GetCockpit(u8 gun) const { return mCockpit[gun]; }
};
struct BWingTubeBones {
    s32 mOutside[2];
    s32 mCockpit[2];
};
const BWingGunBones kBWingGuns = {{5, 0xA, 0x14}, {4, 6, 9}};
const BWingGunBones kBWingIonGuns = {{0x21, 0x1F, 0x20}, {0xC, 0xA, 0xB}};
const BWingTubeBones kBWingTubes = {{0x13, 0xE}, {8, 7}};

void BWingFire(BWingLasers* lasers, s32 shot) {
    Placement muzzle;
    s32 bone;
    u32 kind;
    const u32 flashOwner = GetCraftCamera()->InCockpit() ? lasers->mCraft->GetCockpit()->mId : lasers->mCraft->GetId();
    const f32 length = lasers->mCraft->GetData()->GetBoltLength();
    const f32 width = lasers->mCraft->GetData()->GetBoltWidth();
    const f32 time = lasers->mCraft->GetData()->GetBoltTime();
    const f32 flashTime = 0.09f * width;
    const f32 flashSize = 0.85f * length;
    const f32 x134 = lasers->mCraft->GetData()->X134();
    const f32 x138 = lasers->mCraft->GetData()->X138();

    switch (shot) {
    case 2: {
        kind = LasersBolt(lasers, 0);
        if (GetCraftCamera()->InCockpit()) {
            bone = kBWingGuns.mCockpit[lasers->mGun];
            ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
        } else {
            bone = kBWingGuns.mOutside[lasers->mGun];
            ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
        }
        MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
        fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);   // towards what is ahead
        BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                 x134, x138);
        fn_7FD512F8(GetCraftCamera()->InCockpit() ? 0x11 : 0x10, &muzzle, 0);
        ShotFlashAdd(1, &muzzle.mPos, 0xFF, 3.0f, 10.0f);
        lasers->mGun = (lasers->mGun + 1) % 3;
        break;
    }
    case 1: {
        kind = LasersBolt(lasers, 0);
        for (u32 i = 0; i < 2; i++) {
            if (GetCraftCamera()->InCockpit()) {
                const Cockpit* cockpit = lasers->mCraft->GetCockpit();
                bone = kBWingGuns.mCockpit[lasers->mGun];
                ModelBonePlace(&muzzle, cockpit->mModel, &cockpit->mPlace, bone);
            } else {
                bone = kBWingGuns.mOutside[lasers->mGun];
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
            }
            MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
            fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
            BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                     x134, x138);
            fn_7FD512F8(GetCraftCamera()->InCockpit() ? 0x11 : 0x10, &muzzle, 0);
            ShotFlashAdd(1, &muzzle.mPos, 0xFF, 3.0f, 10.0f);
            lasers->mGun = (lasers->mGun + 1) % 3;
        }
        break;
    }
    case 3: {
        kind = LasersBolt(lasers, 1);
        if (GetCraftCamera()->InCockpit()) {
            u8 i, gun;
            for (gun = i = 0; i < 3; gun++, i++) {
                bone = kBWingGuns.GetCockpit(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
                MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
                fn_7FD512F8(GetCraftCamera()->InCockpit() ? 0x11 : 0x10, &muzzle, 0);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                ShotFlashAdd(1, &muzzle.mPos, 0xFF, 3.0f, 50.0f);
            }
        } else {
            u8 i, gun;
            for (gun = i = 0; i < 3; gun++, i++) {
                bone = kBWingGuns.GetOutside(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
                MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
                fn_7FD512F8(InCockpit() ? 0x11 : 0x10, &muzzle, 0);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                ShotFlashAdd(1, &muzzle.mPos, 0xFF, 3.0f, 50.0f);
            }
        }
        break;
    }
    }
}

// Where the next torpedo leaves from. Returns the bone.
s32 BWingMissileMuzzle(BWingMissiles* missiles, Placement* out, Craft* craft, bool stay) {
    s32 bone;
    if (lbl_80095DC8->InCockpit()) {
        bone = kBWingTubes.mCockpit[missiles->mSide];
        ModelBonePlace(out, craft->mCockpit->mModel, &craft->GetCockpit()->mPlace, bone);
    } else {
        bone = kBWingTubes.mOutside[missiles->mSide];
        ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
    }
    if (!stay) missiles->mSide ^= 1;
    return bone;
}

static inline void CountShot() {
    gStats.mShots[0]++;
    gStats.x40_ = gGame.mFrame;
}

// The three ion cannons at once. Shots from the cockpit's view are the only ones that count here.
void BWingFireIons(BWingMissiles* missiles, Craft* craft) {
    Placement muzzle;
    f32 length, width, time;
    s32 kind;
    s32 bone;
    const u32 flashOwner = GetCraftCamera()->InCockpit() ? craft->GetCockpit()->mId : craft->GetId();
    if (GetCraftCamera()->InCockpit()) {
        u8 i, gun;          // the same number twice: it shows in the game's code
        for (gun = i = 0; i < 3; gun++, i++) {
            bone = kBWingIonGuns.GetCockpit(gun);
            ModelBonePlace(&muzzle, craft->GetCockpit()->mModel, &craft->GetCockpit()->mPlace, bone);
            fn_7FC68F98(missiles->x518_, &length, &width, &time, &kind);
            fn_7FC6D310(&muzzle, &craft->mPlace, 0x29, 2000.0f, 0.998f, 0.02617994f);   // towards what is ahead
            fn_7FC6EF8C(&muzzle, length, width, time, 2, kind, craft->GetId(), 1, craft->mPlace.x3c_, 0.0f);
            CountShot();
        }
    } else {
        u8 i, gun;
        for (gun = i = 0; i < 3; gun++, i++) {
            bone = kBWingIonGuns.GetOutside(gun);
            ModelBonePlace(&muzzle, craft->mModel, &craft->mPlace, bone);
            fn_7FC68F98(missiles->x518_, &length, &width, &time, &kind);
            const f32 flashTime = 0.09f * width;
            const f32 flashSize = 0.4f * (0.85f * length);
            MuzzleFlash(flashOwner, bone, 2, flashSize, flashTime, 0.26f * -flashTime);
            fn_7FC6D310(&muzzle, &craft->mPlace, 0x29, 2000.0f, 0.998f, 0.02617994f);
            fn_7FC6EF8C(&muzzle, length, width, time, 2, kind, craft->GetId(), 1, craft->mPlace.x3c_, 0.0f);
            ShotFlashAdd(2, &muzzle.mPos, 0xFF, 5.0f, 20.0f);
        }
    }
}

void BWingMissileSound(BWingMissiles*, const Placement* at) {
    if (!lbl_80095DC8->InCockpit())
        fn_7FD512F8(0x12, at, 0);
    else
        fn_7FD512F8(0x13, at, 0);
}

void BWingWeaponsLoad(BWing* craft, u32 slot, bool link) {
    CraftWeaponsLoad(&craft->mHealth);
    craft->WeaponsReset(slot, link);
    MissilesLoad(&craft->mMissiles, craft, slot);
}

void BWingWeaponsReset(BWing* craft, u32 slot, bool link) {
    CraftWeaponsReset(&craft->mHealth);
    LasersReset(&craft->mLasers, link);
    craft->mLasers.mGun = 0;
    WeaponInit(&craft->mMissiles, craft, slot);
    craft->mMissiles.mCanHold = true;
    craft->mMissiles.mSide = 0;
}

void BWingWeaponsDrop(BWing* craft) {
    craft->WeaponsLock();
    MissilesDrop(&craft->mMissiles, craft);
    CraftWeaponsDrop(&craft->mHealth);
}

void BWingWeaponsUnlock(BWing* craft) {
    craft->mMissiles.Unlock();
    CraftWeaponsShow(&craft->mHealth);
}

void BWingWeaponsLock(BWing* craft) {
    craft->mMissiles.Lock();
    CraftWeaponsHide(&craft->mHealth);
}

bool BWingWeaponsDisable(BWing* craft) {
    if (CraftWeaponsDisable(&craft->mHealth)) {
        craft->WeaponsLock();
        craft->mLasers.x1d_ = true;
        MissilesDisable(&craft->mMissiles, craft);
        return true;
    }
    return false;
}

bool BWingWeaponsEnable(BWing* craft) {
    if (CraftWeaponsEnable(&craft->mHealth)) {
        craft->mLasers.x1d_ = false;
        MissilesEnable(&craft->mMissiles, craft);
        craft->WeaponsUnlock();
        return true;
    }
    return false;
}

f32 BWingLaserCharge(BWing* craft) { return craft->mLasers.x14_; }

void BWingSetMissiles(BWing* craft, s32 count) {
    craft->mMissiles.mCount = count;
    craft->mMissiles.mMax = count;
}

void BWingSetMissilesLeft(BWing* craft, s32 count) { craft->mMissiles.mCount = count; }
s32 BWingMissilesLeft(BWing* craft) { return craft->mMissiles.mCount; }
void BWingSetMissileSlot(BWing* craft, u32 slot) { MissilesSetSlot(&craft->mMissiles, slot); }
s32 BWingMissileSlot(BWing* craft) { return MissilesSlot(&craft->mMissiles); }

static inline f32 ChargePart(f32 seconds) { return FAtMost(seconds / gCraftManager.mCraft->mData->mChargeTime, 1.0f); }

f32 BWingIonCharge(BWing* craft) {
    f32 part = craft->mMissiles.x518_;
    f32 most = 1.0f;
    f32 full = gCraftManager.mCraft->mData->mChargeTime;
    part = part / full;
    return FAtMost(part, most);
}

bool BWingTargets(BWing* craft, u32* targets, u32* count) { return MissilesTargets(&craft->mMissiles, targets, count); }
void BWingForgetTargets(BWing* craft) { MissilesForgetTargets(&craft->mMissiles); }

void BWingWeaponsDraw(BWing* craft, u32 pass) {
    craft->mMissiles.x10_(pass, nullptr, 0.0f, 0.0f);
    CraftWeaponsDraw(&craft->mHealth, pass);
}

void BWingWeaponsUpdate(BWing* craft, f32 dt) {
    const s32 shot = LasersTrigger(&craft->mLasers, craft->mInput, dt);
    switch (shot) {
    case kShotFirst:
    case kShotPair:
    case kShotCharged:
        BWingFire(&craft->mLasers, shot);
        break;
    }
    switch (MissilesSlot(&craft->mMissiles)) {
    case 0:
    case 2:
        if (WeaponUpdate(&craft->mMissiles, craft) == kTriggerHeld) BWingFireIons(&craft->mMissiles, craft);
        break;
    case 1:
    case 3:
        if (MissilesFireAtOne(&craft->mMissiles, craft) == kTriggerHeld) BWingFireIons(&craft->mMissiles, craft);
        break;
    }
    MissilesUpdate(&craft->mMissiles, craft);
    CraftWeaponsUpdate(&craft->mHealth, dt);
}

// While the missiles' button is held down, the ion cannons charge.
void BWingHoldStart(BWing* craft) { craft->mChargeSound = fn_7FD5123C(0x1A, 0x40); }

void BWingHoldEnd(BWing* craft, bool fired) {
    sndFXKeyOff(craft->mChargeSound);
    if (fired) fn_7FD5123C(0x1B, 0x40);
}

void BWingHold(BWing* craft, f32 time) {
    const f32 part = ChargePart(time);
    sndFXCtrl14(craft->mChargeSound, 0x80, s32(12287.0f * part) + 0x1000);
}
