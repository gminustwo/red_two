#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Game.hpp"
#include "Game/Stats.hpp"
#include "Game/YWing.hpp"

// The bones of the model that shots leave from, outside and in the cockpit.
struct YWingGunBones {
    s32 mOutside[2];
    s32 mCockpit[2];

    s32 GetOutside(u8 gun) const { return mOutside[gun]; }
    s32 GetCockpit(u8 gun) const { return mCockpit[gun]; }
};
struct YWingTubeBones {
    s32 mBombsOutside;              // where the bombs fall from
    s32 mOutside[2];
    s32 mBombsCockpit;
    s32 mCockpit[2];
};
const YWingGunBones kYWingGuns = {{6, 7}, {1, 2}};
const YWingGunBones kYWingIonGuns = {{4, 5}, {7, 8}};
const YWingTubeBones kYWingTubes = {8, {6, 7}, 3, {1, 2}};

void YWingFire(YWingLasers* lasers, s32 shot) {
    Placement muzzle;
    s32 bone;
    u32 kind;
    const u32 flashOwner = GetCraftCamera()->InCockpit() ? lasers->mCraft->GetCockpit()->mId : lasers->mCraft->GetId();
    const f32 length = lasers->mCraft->GetData()->GetBoltLength();
    const f32 width = lasers->mCraft->GetData()->GetBoltWidth();
    const f32 time = lasers->mCraft->GetData()->GetBoltTime();
    const f32 flashTime = 0.1f * width;
    const f32 flashSize = 1.05f * length;
    const f32 x134 = lasers->mCraft->GetData()->X134();
    const f32 x138 = lasers->mCraft->GetData()->X138();

    switch (shot) {
    case 2: {
        kind = LasersBolt(lasers, 0);
        if (GetCraftCamera()->InCockpit()) {
            bone = kYWingGuns.mCockpit[lasers->mSide];
            ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
        } else {
            bone = kYWingGuns.mOutside[lasers->mSide];
            ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
        }
        MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.13f * -flashTime);
        fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);   // towards what is ahead
        BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                 x134, x138);
        fn_7FD512F8(GetCraftCamera()->InCockpit() ? 0x37 : 0x36, &muzzle, 0);
        lasers->mSide ^= 1;
        break;
    }
    case 1: {
        kind = LasersBolt(lasers, 0);
        for (u32 i = 0; i < 2; i++) {
            if (GetCraftCamera()->InCockpit()) {
                const Cockpit* cockpit = lasers->mCraft->GetCockpit();
                bone = kYWingGuns.mCockpit[lasers->mSide];
                ModelBonePlace(&muzzle, cockpit->mModel, &cockpit->mPlace, bone);
            } else {
                bone = kYWingGuns.mOutside[lasers->mSide];
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
            }
            MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.13f * -flashTime);
            fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
            BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                     x134, x138);
            fn_7FD512F8(GetCraftCamera()->InCockpit() ? 0x37 : 0x36, &muzzle, 0);
            if (!GetCraftCamera()->InCockpit()) ShotFlashAdd(1, &muzzle.mPos, 0xFF, 3.0f, 10.0f);
            lasers->mSide ^= 1;
        }
        break;
    }
    case 3: {
        kind = LasersBolt(lasers, 1);
        if (GetCraftCamera()->InCockpit()) {
            u8 i, gun;
            for (gun = i = 0; i < 2; gun++, i++) {
                bone = kYWingGuns.GetCockpit(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
                MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.13f * -flashTime);
                fn_7FD512F8(0x37, &muzzle, 0);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                if (!InCockpit()) ShotFlashAdd(1, &muzzle.mPos, 0xFF, 3.0f, 50.0f);
            }
        } else {
            u8 i, gun;
            for (gun = i = 0; i < 2; gun++, i++) {
                bone = kYWingGuns.GetOutside(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
                MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.13f * -flashTime);
                fn_7FD512F8(0x36, &muzzle, 0);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                if (!InCockpit()) ShotFlashAdd(1, &muzzle.mPos, 0xFF, 3.0f, 50.0f);
            }
        }
        break;
    }
    }
}

// Where the next missile leaves from. Returns the bone. The tube changes each time, whatever the last argument says.
s32 YWingMissileMuzzle(YWingMissiles* missiles, Placement* out, Craft* craft, bool) {
    s32 bone;
    if (!missiles->mTorpedoes) {
        missiles->mSide = 0;
        if (lbl_80095DC8->InCockpit()) {
            bone = kYWingTubes.mBombsCockpit;
            ModelBonePlace(out, craft->GetCockpit()->mModel, &craft->GetCockpit()->mPlace, bone);
        } else {
            bone = kYWingTubes.mBombsOutside;
            ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
        }
    } else {
        if (lbl_80095DC8->InCockpit()) {
            bone = kYWingTubes.mCockpit[missiles->mSide];
            ModelBonePlace(out, craft->GetCockpit()->mModel, &craft->GetCockpit()->mPlace, bone);
        } else {
            bone = kYWingTubes.mOutside[missiles->mSide];
            ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
        }
        missiles->mSide ^= 1;
    }
    return bone;
}

static inline void CountShot() {
    gStats.mShots[0]++;
    gStats.x40_ = gGame.mFrame;
}

// Both ion cannons, after the missiles' button was held.
void YWingFireIons(YWingMissiles* missiles, Craft* craft) {
    Placement muzzle;
    f32 length, width, time;
    s32 kind;
    s32 bone;
    const u32 flashOwner = GetCraftCamera()->InCockpit() ? craft->GetCockpit()->mId : craft->GetId();
    if (GetCraftCamera()->InCockpit()) {
        u8 i, gun;          // the same number twice: it shows in the game's code
        for (gun = i = 0; i < 2; gun++, i++) {
            bone = kYWingIonGuns.GetCockpit(gun);
            ModelBonePlace(&muzzle, craft->GetCockpit()->mModel, &craft->GetCockpit()->mPlace, bone);
            fn_7FC68F98(missiles->x518_, &length, &width, &time, &kind);
            fn_7FC6D310(&muzzle, &craft->mPlace, 0x29, 2000.0f, 0.998f, 0.02617994f);   // towards what is ahead
            fn_7FC6EF8C(&muzzle, length, width, time, 2, kind, craft->GetId(), 1, craft->mPlace.x3c_, 0.0f);
            CountShot();
        }
    } else {
        u8 i, gun;
        for (gun = i = 0; i < 2; gun++, i++) {
            bone = kYWingIonGuns.GetOutside(gun);
            ModelBonePlace(&muzzle, craft->mModel, &craft->mPlace, bone);
            fn_7FC68F98(missiles->x518_, &length, &width, &time, &kind);
            const f32 flashTime = 0.5f * (0.1f * width);
            const f32 flashSize = 0.11f * (1.05f * length);
            MuzzleFlash(flashOwner, bone, 2, flashSize, flashTime, 0.13f * -flashTime);
            fn_7FC6D310(&muzzle, &craft->mPlace, 0x29, 2000.0f, 0.998f, 0.02617994f);
            fn_7FC6EF8C(&muzzle, length, width, time, 2, kind, craft->GetId(), 1, craft->mPlace.x3c_, 0.0f);
            ShotFlashAdd(2, &muzzle.mPos, 0xFF, 0.5f, 20.0f);
            CountShot();
        }
    }
}

void YWingMissileSound(YWingMissiles* missiles, const Placement* place) {
    if (!missiles->mTorpedoes) {
        if (!lbl_80095DC8->InCockpit())
            fn_7FD512F8(0x3A, place, 0);
        else
            fn_7FD512F8(0x3B, place, 0);
    } else {
        if (!lbl_80095DC8->InCockpit())
            fn_7FD512F8(0x3C, place, 0);
        else
            fn_7FD512F8(0x3D, place, 0);
    }
}

bool YWingHasBombs(YWing* craft) { return !craft->mMissiles.mTorpedoes; }
bool YWingIsAiming(YWing* craft) { return !!craft->mMissiles.mAiming; }

// Where the camera of the bombs' sight sits: at the hatch, turned down by 80 degrees.
Placement* YWingBombPlace(YWing* craft, Placement* out) {
    Vec4 rotation;
    craft->mMissiles.Muzzle(out, craft, true);
    fn_7FC8EAD4(&rotation, &craft->mPlace.mAxis.x, -80.0f);
    fn_7FC8E9E0(&out->mAxis.z, &out->mAxis.z, &rotation);
    fn_7FC8E9E0(&out->mAxis.x, &out->mAxis.x, &rotation);
    fn_7FC8E9E0(&out->mAxis.y, &out->mAxis.y, &rotation);
    return out;
}

void YWingWeaponsLoad(YWing* craft, u32 slot, u8 link) {
    CraftWeaponsLoad(&craft->mHealth);
    craft->WeaponsReset(slot, link);
    MissilesLoad(&craft->mMissiles, craft, slot);
    craft->mMissiles.mTorpedoes = gGame.mMission == kMissionDs1;
}

void YWingWeaponsReset(YWing* craft, u32 slot, u8 link) {
    CraftWeaponsReset(&craft->mHealth);
    LasersReset(&craft->mLasers, link);
    craft->mLasers.mSide = 0;
    WeaponInit(&craft->mMissiles, craft, slot);
    craft->mMissiles.mCanHold = true;
    craft->mMissiles.mSide = 0;
}

void YWingWeaponsDrop(YWing* craft) {
    craft->WeaponsLock();
    MissilesDrop(&craft->mMissiles, craft);
    CraftWeaponsDrop(&craft->mHealth);
}

void YWingWeaponsUnlock(YWing* craft) {
    craft->mMissiles.Unlock();
    CraftWeaponsShow(&craft->mHealth);
}

void YWingWeaponsLock(YWing* craft) {
    craft->mMissiles.Lock();
    CraftWeaponsHide(&craft->mHealth);
}

bool YWingWeaponsDisable(YWing* craft) {
    if (CraftWeaponsDisable(&craft->mHealth)) {
        craft->WeaponsLock();
        craft->mLasers.x1d_ = true;
        MissilesDisable(&craft->mMissiles, craft);
        return true;
    }
    return false;
}

bool YWingWeaponsEnable(YWing* craft) {
    if (CraftWeaponsEnable(&craft->mHealth)) {
        craft->mLasers.x1d_ = false;
        MissilesEnable(&craft->mMissiles, craft);
        craft->WeaponsUnlock();
        return true;
    }
    return false;
}

f32 YWingLaserCharge(YWing* craft) { return craft->mLasers.x14_; }

void YWingSetMissiles(YWing* craft, s32 count) {
    craft->mMissiles.mCount = count;
    craft->mMissiles.mMax = count;
}

void YWingSetMissilesLeft(YWing* craft, s32 count) { craft->mMissiles.mCount = count; }
s32 YWingMissilesLeft(YWing* craft) { return craft->mMissiles.mCount; }
void YWingSetMissileSlot(YWing* craft, u32 slot) { MissilesSetSlot(&craft->mMissiles, slot); }
s32 YWingMissileSlot(YWing* craft) { return MissilesSlot(&craft->mMissiles); }

// 1 for a charge that is complete.
static inline f32 ChargePart(f32 seconds) { return FAtMost(seconds / gCraftManager.mCraft->mData->mChargeTime, 1.0f); }

f32 YWingIonCharge(YWing* craft) {
    f32 part = craft->mMissiles.x518_;
    f32 most = 1.0f;
    f32 full = gCraftManager.mCraft->mData->mChargeTime;
    part = part / full;
    return FAtMost(part, most);
}

bool YWingTargets(YWing* craft, u32* targets, u32* count) { return MissilesTargets(&craft->mMissiles, targets, count); }
void YWingForgetTargets(YWing* craft) { MissilesForgetTargets(&craft->mMissiles); }

void YWingWeaponsDraw(YWing* craft, u32 pass) {
    craft->mMissiles.x10_(pass, nullptr, 0.0f, 0.0f);
    CraftWeaponsDraw(&craft->mHealth, pass);
}

void YWingWeaponsDrawAt(YWing* craft, u32 pass, void* r5, f32 f1, f32 f2) {
    craft->mMissiles.x10_(pass, r5, f1, f2);
    CraftWeaponsDraw(&craft->mHealth, pass);
}

void YWingWeaponsUpdate(YWing* craft, f32 dt) {
    const s32 shot = LasersTrigger(&craft->mLasers, craft->mInput, dt);
    switch (shot) {
    case kShotFirst:
    case kShotPair:
    case kShotCharged:
        YWingFire(&craft->mLasers, shot);
        if (!craft->mMissiles.mTorpedoes) TurretStop(&craft->mMissiles);
        break;
    }
    if (!craft->mMissiles.mTorpedoes) {
        switch (MissilesSlot(&craft->mMissiles)) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (MissilesTurret(&craft->mMissiles, craft) == kTriggerHeld) YWingFireIons(&craft->mMissiles, craft);
            break;
        }
    } else {
        switch (MissilesSlot(&craft->mMissiles)) {
        case 0:
        case 2:
            if (WeaponUpdate(&craft->mMissiles, craft) == kTriggerHeld) YWingFireIons(&craft->mMissiles, craft);
            break;
        case 1:
        case 3:
            if (MissilesFireAtOne(&craft->mMissiles, craft) == kTriggerHeld) YWingFireIons(&craft->mMissiles, craft);
            break;
        }
    }
    MissilesUpdate(&craft->mMissiles, craft);
    CraftWeaponsUpdate(&craft->mHealth, dt);
}

// While the missiles' button is held down, the ion cannons charge.
void YWingHoldStart(YWing* craft) { craft->mChargeSound = fn_7FD5123C(0x38, 0x40); }

void YWingHoldEnd(YWing* craft, bool fired) {
    sndFXKeyOff(craft->mChargeSound);
    if (fired) fn_7FD5123C(0x39, 0x40);
}

void YWingHold(YWing* craft, f32 time) {
    const f32 part = ChargePart(time);
    sndFXCtrl14(craft->mChargeSound, 0x80, s32(12287.0f * part) + 0x1000);
}
