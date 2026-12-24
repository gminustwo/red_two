#include "Game/CraftWeapons.hpp"
#include "Engine/ModelPackage.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/Falcon.hpp"

// Bones of the craft, and of the cockpit when it is in view
struct FalconGunBones {
    s32 mOutside[2][8];             // the upper turret's, then the lower one's, a guess
    s32 mCockpit[2][8];
};
struct FalconTubeBones {
    s32 mOutside[2];
    s32 mCockpit[2];
};
const FalconGunBones kFalconGuns = {
    {{6, 7, 8, 9, 10, 11, 12, 13}, {16, 17, 18, 19, 20, 21, 22, 23}},
    {{9, 10, 11, 12, 13, 14, 15, 16}, {19, 20, 21, 22, 23, 24, 25, 26}},
};
const FalconTubeBones kFalconTubes = {{0x22, 0x21}, {1, 2}};

void FalconFire(FalconLasers* lasers, s32 how) {
    Placement muzzle;
    s32 bone;
    const u32 owner = lbl_80095DC8->InCockpit() ? lasers->mCraft->GetCockpit()->mId : lasers->mCraft->GetId();
    const f32 length = lasers->mCraft->GetData()->GetBoltLength();
    const f32 width = lasers->mCraft->GetData()->GetBoltWidth();
    const f32 time = lasers->mCraft->GetData()->GetBoltTime();
    const f32 flashWidth = 0.04f * lasers->mCraft->GetData()->GetBoltWidth();
    const f32 flashLength = 0.6f * lasers->mCraft->GetData()->GetBoltLength();
    const f32 x134 = lasers->mCraft->GetData()->X134();
    const f32 x138 = lasers->mCraft->GetData()->X138();

    // the muzzle is turned towards what is in front of the craft
#define SHOOT_FROM(bone, size)                                                                                              \
    MuzzleFlash(owner, bone, 1, flashLength, flashWidth, 0.05f * -flashWidth);                                              \
    fn_7FC6D310(&muzzle, lasers->mCraft->x108_(), 0x29, 2000.0f, 0.998f, 0.017453292f);                                     \
    BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f, x134,    \
             x138);                                                                                                         \
    if (!lbl_80095DC8->InCockpit())                                                                                         \
        fn_7FD512F8(0x40, &muzzle, 0);                                                                                      \
    else                                                                                                                    \
        fn_7FD512F8(0x41, &muzzle, 0);                                                                                      \
    ShotFlashAdd(1, &muzzle.mPos, 0xFF, 1.0f, size)
#define SHOOT(turret, gun, size)                                                                                            \
    if (GetCraftCamera()->InCockpit()) {                                                                                    \
        const Cockpit* cockpit = lasers->mCraft->GetCockpit();                                                              \
        const s32 index = gun;                                                                                              \
        bone = kFalconGuns.mCockpit[turret][index];                                                                         \
        ModelBonePlace(&muzzle, cockpit->mModel, &cockpit->mPlace, bone);                                                   \
    } else {                                                                                                                \
        bone = kFalconGuns.mOutside[turret][gun];                                                                           \
        ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);                                     \
    }                                                                                                                       \
    SHOOT_FROM(bone, size)
#define SHOOT_IN(turret, gun, size)                                                                                         \
    bone = kFalconGuns.mCockpit[turret][gun];                                                                               \
    ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);             \
    SHOOT_FROM(bone, size)
#define SHOOT_OUT(turret, gun, size)                                                                                        \
    bone = kFalconGuns.mOutside[turret][gun];                                                                               \
    ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);                                         \
    SHOOT_FROM(bone, size)

    switch (how) {
    case 2: {
        const u32 kind = LasersBolt(lasers, 0);
        SHOOT(0, lasers->mGun, 5.0f);
        if (lasers->mBoth) {
            SHOOT(1, lasers->mGun, 5.0f);
        }
        lasers->mBoth ^= 1;
        lasers->mGun = (lasers->mGun + 1) & 7;
        break;
    }
    case 1: {
        const u32 kind = LasersBolt(lasers, 0);
        for (u32 i = 0; i < 2; i++) {
            SHOOT(0, lasers->mGun, 5.0f);
            if (lasers->mBoth) {
                SHOOT(1, lasers->mGun, 5.0f);
            }
            lasers->mBoth ^= 1;
            lasers->mGun = (lasers->mGun + 1) & 7;
        }
        break;
    }
    case 3: {       // only the first four guns of each turret
        const u32 kind = LasersBolt(lasers, 1);
        if (lbl_80095DC8->InCockpit()) {
            u8 upper, lower, i;
            for (lower = upper = i = 0; i < 4; upper++, lower++, i++) {
                SHOOT_IN(0, upper, 50.0f);
                SHOOT_IN(1, lower, 50.0f);
            }
        } else {
            u8 upper, lower, i;
            for (lower = upper = i = 0; i < 4; upper++, lower++, i++) {
                SHOOT_OUT(0, upper, 50.0f);
                SHOOT_OUT(1, lower, 50.0f);
            }
        }
        break;
    }
    }
#undef SHOOT_OUT
#undef SHOOT_IN
#undef SHOOT
#undef SHOOT_FROM
}

// Where the next missile leaves from. Returns the bone.
s32 FalconMissileMuzzle(FalconMissiles* missiles, Placement* out, Craft* craft, bool stay) {
    s32 bone;
    if (InCockpit()) {
        bone = kFalconTubes.mCockpit[missiles->mSide];
        ModelBonePlace(out, craft->mCockpit->mModel, &craft->mCockpit->GetPlace(), bone);
    } else {
        bone = kFalconTubes.mOutside[missiles->mSide];
        ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
    }
    if (!stay) missiles->mSide ^= 1;
    return bone;
}

void FalconWeaponsInit(Falcon* craft, u32 slot, u8 link) {
    CraftWeaponsLoad(&craft->mHealth);
    craft->WeaponsReset(slot, link);
    MissilesLoad(craft->mMissiles.mWeapon, craft, slot);
}

void FalconWeaponsReset(Falcon* craft, u32 slot, u8 link) {
    CraftWeaponsReset(&craft->mHealth);
    LasersReset(&craft->mLasers, link);
    craft->mLasers.mGun = 0;
    craft->mLasers.mBoth = 0;
    WeaponInit(craft->mMissiles.mWeapon, craft, slot);
    craft->mMissiles.mSide = 0;
}

void FalconWeaponsClose(Falcon* craft) {
    craft->WeaponsLock();
    MissilesDrop(craft->mMissiles.mWeapon, craft);
    CraftWeaponsDrop(&craft->mHealth);
}

void FalconWeaponsUnlock(Falcon* craft) {
    craft->mMissiles.mWeapon->Unlock();
    CraftWeaponsShow(&craft->mHealth);
}

void FalconWeaponsLock(Falcon* craft) {
    craft->mMissiles.mWeapon->Lock();
    CraftWeaponsHide(&craft->mHealth);
}

bool FalconWeaponsDisable(Falcon* craft) {
    if (CraftWeaponsDisable(&craft->mHealth)) {
        craft->WeaponsLock();
        craft->mLasers.x1d_ = true;
        MissilesDisable(craft->mMissiles.mWeapon, craft);
        return true;
    }
    return false;
}

bool FalconWeaponsEnable(Falcon* craft) {
    if (CraftWeaponsEnable(&craft->mHealth)) {
        craft->mLasers.x1d_ = false;
        MissilesEnable(craft->mMissiles.mWeapon, craft);
        craft->WeaponsUnlock();
        return true;
    }
    return false;
}

f32 fn_7FC52638(Falcon* craft) { return craft->mLasers.x14_; }

void FalconFillAmmo(Falcon* craft, s32 count) {
    CraftMissiles* weapon = craft->mMissiles.mWeapon;
    weapon->mCount = count;
    weapon->mMax = count;
}

void FalconSetAmmo(Falcon* craft, s32 count) { craft->mMissiles.mWeapon->mCount = count; }
s32 FalconGetAmmo(Falcon* craft) { return craft->mMissiles.mWeapon->mCount; }
void FalconSetSlot(Falcon* craft, u32 slot) { MissilesSetSlot(craft->mMissiles.mWeapon, slot); }
s32 FalconGetSlot(Falcon* craft) { return MissilesSlot(craft->mMissiles.mWeapon); }
bool FalconTargets(Falcon* craft, u32* targets, u32* count) {
    return MissilesTargets(craft->mMissiles.mWeapon, targets, count);
}
void FalconForgetTargets(Falcon* craft) { MissilesForgetTargets(craft->mMissiles.mWeapon); }

void FalconDrawMarks(Falcon* craft, u32 r4) {
    craft->mMissiles.mWeapon->x10_(r4, nullptr, 0.0f, 0.0f);
    CraftWeaponsDraw(&craft->mHealth, r4);
}

void FalconWeaponsUpdate(Falcon* craft, f32 dt) {
    const s32 how = LasersTrigger(&craft->mLasers, craft->mInput, dt);
    switch (how) {
    case 1:
    case 2:
    case 3:
        FalconFire(&craft->mLasers, how);
        break;
    }

    switch (s32(MissilesSlot(craft->mMissiles.mWeapon))) {
    case 0:
    case 2:
        MissilesFirePairs(craft->mMissiles.mWeapon, craft);
        break;
    case 1:
    case 3:
        MissilesFireAtFour(craft->mMissiles.mWeapon, craft);
        break;
    }
    MissilesUpdate(craft->mMissiles.mWeapon, craft);
    CraftWeaponsUpdate(&craft->mHealth, dt);
}

void FalconMissileSound(FalconMissiles*, const Placement* place) {
    if (!InCockpit())
        fn_7FD512F8(0x42, place, 0);
    else
        fn_7FD512F8(0x43, place, 0);
}

// The way from the table of the part every craft has to the whole.
static inline FalconMissiles* Whole(CraftMissiles* base) {
    FalconMissiles* missiles = reinterpret_cast<FalconMissiles*>(reinterpret_cast<u8*>(base) - 0xC);
    return reinterpret_cast<FalconMissiles*>(reinterpret_cast<u8*>(missiles) + missiles->mOffset);
}

void fn_7FC52884(CraftMissiles* base, const Placement* place) { FalconMissileSound(Whole(base), place); }
s32 fn_7FC52898(CraftMissiles* base, Placement* out, Craft* craft, bool stay) {
    return FalconMissileMuzzle(Whole(base), out, craft, stay);
}
