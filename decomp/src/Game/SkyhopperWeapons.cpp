#include "Game/Skyhopper.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftUpgrades.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Game.hpp"
#include "Game/Stats.hpp"

// Bones of the craft, and of the cockpit when it is in view
struct SkyhopperGunBones {
    s32 mOutside[2];
    s32 mCockpit[2];

    s32 GetOutside(u8 gun) const { return mOutside[gun]; }
    s32 GetCockpit(u8 gun) const { return mCockpit[gun]; }
};
struct SkyhopperIonBones {
    s32 mOutside[1];
    s32 mCockpit[1];

    s32 GetOutside(u8 gun) const { return mOutside[gun]; }
    s32 GetCockpit(u8 gun) const { return mCockpit[gun]; }
};
const SkyhopperGunBones kSkyhopperGuns = {{8, 9}, {5, 6}};
const SkyhopperGunBones kSkyhopperTubes = {{10, 11}, {2, 3}};       // the second one is the turret's
const SkyhopperIonBones kSkyhopperIonGun = {{4}, {4}};

void SkyhopperFire(SkyhopperLasers* lasers, s32 how) {
    Placement muzzle;
    s32 bone;
    u32 kind;
    const u32 owner = InCockpit() ? lasers->mCraft->GetCockpit()->GetId() : lasers->mCraft->GetId();
    f32 length = lasers->mCraft->GetData()->GetBoltLength();
    f32 width = lasers->mCraft->GetData()->GetBoltWidth();
    const f32 time = lasers->mCraft->GetData()->GetBoltTime();
    const f32 flashWidth = 0.09f * lasers->mCraft->GetData()->GetBoltWidth();
    const f32 flashLength = 0.85f * lasers->mCraft->GetData()->GetBoltLength();
    const f32 x134 = lasers->mCraft->GetData()->X134();
    const f32 x138 = lasers->mCraft->GetData()->X138();

    switch (how) {
    case 1:
    case 2: {
        kind = LasersBolt(lasers, 0);
        if (InCockpit()) {
            bone = kSkyhopperGuns.GetCockpit(lasers->mGun);
            const Cockpit* cockpit = lasers->mCraft->GetCockpit();
            ModelBonePlace(&muzzle, cockpit->mModel, &cockpit->mPlace, bone);
        } else {
            bone = kSkyhopperGuns.GetOutside(lasers->mGun);
            ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
        }
        MuzzleFlash(owner, bone, 4, flashLength, flashWidth, 0.26f * -flashWidth);
        fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.99f, 0.029670598f);
        BoltFire(&muzzle, 4, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f, x134,
                 x138);
        fn_7FD512F8(InCockpit() ? 0x57 : 0x56, &muzzle, 0);
        ShotFlashAdd(3, &muzzle.mPos, 0xFF, 0.5f, 5.0f);
        lasers->mGun ^= 1;
        break;
    }
    case 3: {
        length *= 0.5f;
        width *= 0.5f;
        u8 i, gun;
        for (gun = i = 0; i < 2; gun++, i++) {
            kind = LasersBolt(lasers, 1);
            if (InCockpit()) {
                bone = kSkyhopperGuns.mCockpit[gun];
                ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
            } else {
                bone = kSkyhopperGuns.mOutside[gun];
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
            }
            MuzzleFlash(owner, bone, 4, flashLength, flashWidth, 0.26f * -flashWidth);
            fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.99f, 0.029670598f);
            BoltFire(&muzzle, 4, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_,
                     0.0f, x134, x138);
            fn_7FD512F8(InCockpit() ? 0x57 : 0x56, &muzzle, 0);
            ShotFlashAdd(3, &muzzle.mPos, 0xFF, 0.5f, 5.0f);
        }
        break;
    }
    }
}

// Where the next missile leaves from. Returns the bone.
s32 SkyhopperMissileMuzzle(SkyhopperMissiles* missiles, Placement* out, Craft* craft, bool) {
    s32 bone;
    if (!missiles->mTurret) {
        if (lbl_80095DC8->InCockpit()) {
            bone = kSkyhopperTubes.mCockpit[0];
            ModelBonePlace(out, craft->GetCockpit()->mModel, &craft->GetCockpit()->mPlace, bone);
        } else {
            bone = kSkyhopperTubes.mOutside[0];
            ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
        }
    } else {
        if (InCockpit()) {
            bone = kSkyhopperTubes.mCockpit[1];
            ModelBonePlace(out, craft->GetCockpit()->mModel, &craft->GetCockpit()->mPlace, bone);
        } else {
            bone = kSkyhopperTubes.mOutside[1];
            ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
        }
    }
    return bone;
}

static inline void CountShot() {
    gStats.mShots[0]++;
    gStats.x40_ = gGame.mFrame;
}

// The ion cannon under the nose, after the missiles' button was held.
void SkyhopperFireIon(SkyhopperMissiles* missiles, Craft* craft) {
    Placement muzzle;
    f32 length, width, time;
    s32 kind;
    s32 bone;
    const u32 owner = InCockpit() ? craft->GetCockpit()->GetId() : craft->GetId();
    if (InCockpit()) {
        const s32 inner = kSkyhopperIonGun.mCockpit[0];
        ModelBonePlace(&muzzle, craft->GetCockpit()->mModel, &craft->GetCockpit()->mPlace, kSkyhopperIonGun.GetCockpit(0));
        fn_7FC68F98(missiles->mWeapon->x518_, &length, &width, &time, &kind);
        fn_7FC6D310(&muzzle, &craft->mPlace, 0x29, 2000.0f, 0.998f, 0.02617994f);
        fn_7FC6EF8C(&muzzle, length, width, time, 2, kind, craft->GetId(), 1, craft->mPlace.x3c_, 0.0f);
        ShotFlashAdd(2, &muzzle.mPos, 0xFF, 5.0f, 20.0f);
    } else {
        bone = kSkyhopperIonGun.GetOutside(0);
        ModelBonePlace(&muzzle, craft->mModel, &craft->mPlace, bone);
        fn_7FC68F98(missiles->mWeapon->x518_, &length, &width, &time, &kind);
        const f32 flashWidth = 0.09f * width;
        const f32 flashLength = 0.3f * (0.85f * length);
        MuzzleFlash(owner, bone, 2, flashLength, flashWidth, 0.26f * -flashWidth);
        fn_7FC6D310(&muzzle, &craft->mPlace, 0x29, 2000.0f, 0.998f, 0.02617994f);
        fn_7FC6EF8C(&muzzle, length, width, time, 2, kind, craft->GetId(), 1, craft->mPlace.x3c_, 0.0f);
        ShotFlashAdd(2, &muzzle.mPos, 0xFF, 5.0f, 20.0f);
    }
    CountShot();
}

void SkyhopperWeaponsInit(Skyhopper* craft, u32 slot, u8 link) {
    CraftWeaponsLoad(&craft->mHealth);
    craft->WeaponsReset(slot, link);
    MissilesLoad(craft->mMissiles.mWeapon, craft, slot);
}

void SkyhopperWeaponsReset(Skyhopper* craft, u32 slot, u8 link) {
    CraftWeaponsReset(&craft->mHealth);
    LasersReset(&craft->mLasers, link);
    craft->mLasers.mGun = 0;
    WeaponInit(craft->mMissiles.mWeapon, craft, slot);
    craft->mMissiles.mWeapon->mCanHold = true;
}

void SkyhopperWeaponsClose(Skyhopper* craft) {
    craft->WeaponsLock();
    MissilesDrop(craft->mMissiles.mWeapon, craft);
    CraftWeaponsDrop(&craft->mHealth);
}

void SkyhopperWeaponsUnlock(Skyhopper* craft) {
    craft->mMissiles.mWeapon->Unlock();
    CraftWeaponsShow(&craft->mHealth);
}

void SkyhopperWeaponsLock(Skyhopper* craft) {
    craft->mMissiles.mWeapon->Lock();
    CraftWeaponsHide(&craft->mHealth);
}

bool SkyhopperWeaponsDisable(Skyhopper* craft) {
    if (CraftWeaponsDisable(&craft->mHealth)) {
        craft->WeaponsLock();
        craft->mLasers.x1d_ = true;
        MissilesDisable(craft->mMissiles.mWeapon, craft);
        return true;
    }
    return false;
}

bool SkyhopperWeaponsEnable(Skyhopper* craft) {
    if (CraftWeaponsEnable(&craft->mHealth)) {
        craft->mLasers.x1d_ = false;
        MissilesEnable(craft->mMissiles.mWeapon, craft);
        craft->WeaponsUnlock();
        return true;
    }
    return false;
}

// 1 for a charge that is complete.
static inline f32 ChargePart(f32 seconds) { return FAtMost(seconds / gCraftManager.mCraft->mData->mChargeTime, 1.0f); }

static inline f32 IonCharge(const Skyhopper* craft) { return craft->mMissiles.mWeapon->x518_; }

f32 SkyhopperIonCharge(Skyhopper* craft) {
    const f32 full = gCraftManager.mCraft->mData->mChargeTime;
    const f32 held = IonCharge(craft);
    return FAtMost(held / full, 1.0f);
}

f32 SkyhopperLaserCharge(Skyhopper* craft) { return craft->mLasers.x14_; }

void SkyhopperFillAmmo(Skyhopper* craft, s32 count) {
    CraftMissiles* weapon = craft->mMissiles.mWeapon;
    weapon->mCount = count;
    weapon->mMax = count;
}

void SkyhopperSetAmmo(Skyhopper* craft, s32 count) { craft->mMissiles.mWeapon->mCount = count; }
s32 SkyhopperGetAmmo(Skyhopper* craft) { return craft->mMissiles.mWeapon->mCount; }

void SkyhopperSetSlot(Skyhopper* craft, u32 slot) { MissilesSetSlot(craft->mMissiles.mWeapon, slot); }
s32 SkyhopperGetSlot(Skyhopper* craft) { return MissilesSlot(craft->mMissiles.mWeapon); }
bool SkyhopperTargets(Skyhopper* craft, u32* targets, u32* count) { return MissilesTargets(craft->mMissiles.mWeapon, targets, count); }
void SkyhopperForgetTargets(Skyhopper* craft) { MissilesForgetTargets(craft->mMissiles.mWeapon); }

void SkyhopperDrawMarks(Skyhopper* craft, u32 r4) {
    craft->mMissiles.mWeapon->x10_(r4, nullptr, 0.0f, 0.0f);
    CraftWeaponsDraw(&craft->mHealth, r4);
}

void SkyhopperDrawMarksAt(Skyhopper* craft, u32 r4, void* r5, f32 f1, f32 f2) {
    craft->mMissiles.mWeapon->x10_(r4, r5, f1, f2);
    CraftWeaponsDraw(&craft->mHealth, r4);
}

static inline void FillMissiles(CraftMissiles* missiles, s32 count) {
    missiles->mCount = count;
    missiles->mMax = count;
}

static inline u32 MissileKind(const Skyhopper* craft) { return CraftWeaponSlot(craft); }

// Changes between the missiles that fly ahead and the turret's.
void SkyhopperSetTurret(Skyhopper* craft, s32 on) {
    switch (on) {
    case 0:
        if (craft->mMissiles.mTurret) {
            craft->mMissiles.mTurret = false;
            MissilesReset(craft->mMissiles.mWeapon, craft);
            fn_7FC68D78(craft->mData, 0);
        }
        break;
    case 1:
        if (!craft->mMissiles.mTurret) {
            craft->mMissiles.mTurret = true;
            MissilesReset(craft->mMissiles.mWeapon, craft);
            fn_7FC68D78(craft->mData, 1);
            craft->mMissiles.mWeapon->Unlock();
        }
        break;
    }
    FillMissiles(craft->mMissiles.mWeapon, craft->GetData()->GetMissileCount(MissileKind(craft)));
}

void SkyhopperWeaponsUpdate(Skyhopper* craft, f32 dt) {
    const s32 how = LasersTrigger(&craft->mLasers, craft->mInput, dt);
    switch (how) {
    case 1:
    case 2:
    case 3:
        SkyhopperFire(&craft->mLasers, how);
        if (craft->mMissiles.mTurret) TurretStop(craft->mMissiles.mWeapon);
        break;
    }
    if (!craft->mMissiles.mTurret) {
        switch (s32(MissilesSlot(craft->mMissiles.mWeapon))) {
        case 0:
        case 2:
            if (WeaponUpdate(craft->mMissiles.mWeapon, craft) == kTriggerHeld) SkyhopperFireIon(&craft->mMissiles, craft);
            break;
        case 1:
        case 3:
            if (MissilesFireAtOne(craft->mMissiles.mWeapon, craft) == kTriggerHeld) SkyhopperFireIon(&craft->mMissiles, craft);
            break;
        }
    } else {
        switch (s32(MissilesSlot(craft->mMissiles.mWeapon))) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (MissilesTurret(craft->mMissiles.mWeapon, craft) == kTriggerHeld) SkyhopperFireIon(&craft->mMissiles, craft);
            break;
        }
    }
    MissilesUpdate(craft->mMissiles.mWeapon, craft);
    CraftWeaponsUpdate(&craft->mHealth, dt);
}

void SkyhopperMissileSound(SkyhopperMissiles* missiles, const Placement* place) {
    if (!missiles->mTurret) {
        if (!InCockpit())
            fn_7FD512F8(0x58, place, 0);
        else
            fn_7FD512F8(0x59, place, 0);
    } else {
        if (!InCockpit())
            fn_7FD512F8(0x5A, place, 0);
        else
            fn_7FD512F8(0x5B, place, 0);
    }
}

bool SkyhopperHasTurret(Skyhopper* craft) { return !!craft->mMissiles.mTurret; }
bool SkyhopperIsAiming(Skyhopper* craft) { return !!craft->mMissiles.mWeapon->mAiming; }

// Where the camera of the turret sits: at the tube, turned down by 80 degrees.
Placement* SkyhopperTurretPlace(Skyhopper* craft, Placement* out) {
    Vec4 rotation;
    craft->mMissiles.Muzzle(out, craft, true);
    fn_7FC8EAD4(&rotation, &craft->mPlace.mAxis.x, -80.0f);
    fn_7FC8E9E0(&out->mAxis.z, &out->mAxis.z, &rotation);
    fn_7FC8E9E0(&out->mAxis.x, &out->mAxis.x, &rotation);
    fn_7FC8E9E0(&out->mAxis.y, &out->mAxis.y, &rotation);
    return out;
}

// While the missiles' button is held down, the ion cannon charges.
void SkyhopperHoldStart(Skyhopper* craft) { craft->mMissiles.mSound = fn_7FD5123C(0x5C, 0x40); }

void SkyhopperHoldEnd(Skyhopper* craft, bool fired) {
    sndFXKeyOff(craft->mMissiles.mSound);
    if (fired) fn_7FD5123C(0x5D, 0x40);
}

void SkyhopperHold(Skyhopper* craft, f32 time) {
    const f32 part = ChargePart(time);
    sndFXCtrl14(craft->mMissiles.mSound, 0x80, s32(12287.0f * part) + 0x1000);
}

// The table of the missiles' shared part leads here: the compiler's steps from it back to the whole.
static inline SkyhopperMissiles* Whole(CraftMissiles* base) {
    return reinterpret_cast<SkyhopperMissiles*>(reinterpret_cast<u8*>(base) + *reinterpret_cast<s32*>(&base[1]) - 0x10);
}

void fn_7FC5C918(CraftMissiles* base, const Placement* place) { SkyhopperMissileSound(Whole(base), place); }

s32 fn_7FC5C92C(CraftMissiles* base, Placement* out, Craft* craft, bool stay) {
    return SkyhopperMissileMuzzle(Whole(base), out, craft, stay);
}
