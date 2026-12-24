#include "Game/CraftWeapons.hpp"
#include "Engine/ModelPackage.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/FalconGun.hpp"

// Bones of the craft, and of the cockpit when it is in view; both the same
struct FalconGunnerBones {
    s32 mOutside[8];
    s32 mCockpit[8];
};
struct FalconGunTubeBones {
    s32 mOutside[2];
    s32 mCockpit[2];
};
const FalconGunnerBones kFalconGunGuns = {{10, 16, 11, 13, 9, 15, 12, 14}, {10, 16, 11, 13, 9, 15, 12, 14}};
extern const FalconGunTubeBones kFalconGunTubes;        // all 0: no missile ever leaves from here

void FalconGunFire(FalconGunLasers* lasers, s32 how) {
    Placement muzzle;
    s32 bone;
    u32 kind;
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
    fn_7FD512F8(0x45, &muzzle, 0);                                                                                          \
    ShotFlashAdd(1, &muzzle.mPos, 0xFF, 1.0f, size)
#define SHOOT(gun, size)                                                                                                    \
    if (GetCraftCamera()->InCockpit()) {                                                                                    \
        const Cockpit* cockpit = lasers->mCraft->GetCockpit();                                                              \
        const s32 index = gun;                                                                                              \
        bone = kFalconGunGuns.mCockpit[index];                                                                              \
        ModelBonePlace(&muzzle, cockpit->mModel, &cockpit->mPlace, bone);                                                   \
    } else {                                                                                                                \
        const s32 index = gun;                                                                                              \
        bone = kFalconGunGuns.mOutside[index];                                                                              \
        ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);                                     \
    }                                                                                                                       \
    SHOOT_FROM(bone, size)

    switch (how) {
    case 2:
        kind = LasersBolt(lasers, 0);
        SHOOT(lasers->mGun, 5.0f);
        lasers->mGun = (lasers->mGun + 1) & 7;
        break;
    case 1:
        kind = LasersBolt(lasers, 0);
        for (u32 i = 0; i < 2; i++) {
            SHOOT(lasers->mGun, 5.0f);
            lasers->mGun = (lasers->mGun + 1) & 7;
        }
        break;
    case 3:         // only from the cockpit, and only the first four
        kind = LasersBolt(lasers, 1);
        if (lbl_80095DC8->InCockpit()) {
            u8 gun, i;
            for (gun = i = 0; i < 4; gun++, i++) {
                bone = kFalconGunGuns.mCockpit[gun];
                ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
                SHOOT_FROM(bone, 50.0f);
            }
        }
        break;
    }
#undef SHOOT
#undef SHOOT_FROM
}

// Where the next missile leaves from. Returns the bone.
s32 FalconGunMissileMuzzle(FalconGunMissiles* missiles, Placement* out, Craft* craft, bool stay) {
    s32 bone;
    if (InCockpit()) {
        bone = kFalconGunTubes.mCockpit[missiles->mSide];
        ModelBonePlace(out, craft->mCockpit->mModel, &craft->mCockpit->GetPlace(), bone);
    } else {
        bone = kFalconGunTubes.mOutside[missiles->mSide];
        ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
    }
    if (!stay) missiles->mSide ^= 1;
    return bone;
}

void FalconGunWeaponsInit(FalconGun* craft, u32 slot, u8 link) {
    CraftWeaponsLoad(&craft->mHealth);
    reinterpret_cast<FalconGunCalls*>(craft)->WeaponsReset(slot, link);
    MissilesLoad(craft->mMissiles.mWeapon, craft, slot);
}

void FalconGunWeaponsReset(FalconGun* craft, u32 slot, u8 link) {
    CraftWeaponsReset(&craft->mHealth);
    LasersReset(&craft->mLasers, link);
    craft->mLasers.mGun = 0;
    WeaponInit(craft->mMissiles.mWeapon, craft, slot);
    craft->mMissiles.mSide = 0;
}

void FalconGunWeaponsClose(FalconGun* craft) {
    reinterpret_cast<FalconGunCalls*>(craft)->WeaponsLock();
    MissilesDrop(craft->mMissiles.mWeapon, craft);
    CraftWeaponsDrop(&craft->mHealth);
}

void FalconGunWeaponsUnlock(FalconGun* craft) {
    craft->mMissiles.mWeapon->Unlock();
    CraftWeaponsShow(&craft->mHealth);
}

void FalconGunWeaponsLock(FalconGun* craft) {
    craft->mMissiles.mWeapon->Lock();
    CraftWeaponsHide(&craft->mHealth);
}

bool FalconGunWeaponsDisable(FalconGun* craft) {
    if (CraftWeaponsDisable(&craft->mHealth)) {
        reinterpret_cast<FalconGunCalls*>(craft)->WeaponsLock();
        craft->mLasers.x1d_ = true;
        MissilesDisable(craft->mMissiles.mWeapon, craft);
        return true;
    }
    return false;
}

bool FalconGunWeaponsEnable(FalconGun* craft) {
    if (CraftWeaponsEnable(&craft->mHealth)) {
        craft->mLasers.x1d_ = false;
        MissilesEnable(craft->mMissiles.mWeapon, craft);
        reinterpret_cast<FalconGunCalls*>(craft)->WeaponsUnlock();
        return true;
    }
    return false;
}

f32 fn_7FC546E0(FalconGun* craft) { return craft->mLasers.x14_; }

void FalconGunSetSlot(FalconGun* craft, u32 slot) { MissilesSetSlot(craft->mMissiles.mWeapon, slot); }
s32 FalconGunGetSlot(FalconGun* craft) { return MissilesSlot(craft->mMissiles.mWeapon); }
bool FalconGunTargets(FalconGun* craft, u32* targets, u32* count) {
    return MissilesTargets(craft->mMissiles.mWeapon, targets, count);
}
void FalconGunForgetTargets(FalconGun* craft) { MissilesForgetTargets(craft->mMissiles.mWeapon); }

void FalconGunDrawMarks(FalconGun*, u32) {}

void FalconGunWeaponsUpdate(FalconGun* craft, f32 dt) {
    const s32 how = LasersTrigger(&craft->mLasers, craft->mInput, dt);
    switch (how) {
    case 1:
    case 2:
    case 3:
        FalconGunFire(&craft->mLasers, how);
        break;
    }
    MissilesUpdate(craft->mMissiles.mWeapon, craft);
    CraftWeaponsUpdate(&craft->mHealth, dt);
}

void FalconGunMissileSound(FalconGunMissiles*, const Placement*) {}

// The way from the table of the part every craft has to the whole: the end of a FalconGunMissiles as that part sees it.
struct FalconGunMissilesEnd {
    CraftMissiles mBase;
    volatile s32 mOffset;           // volatile only so that the read stays where the whole goes unused
};
static inline FalconGunMissiles* Whole(FalconGunMissilesEnd* end) {
    return reinterpret_cast<FalconGunMissiles*>(reinterpret_cast<u8*>(end) + end->mOffset - 0xC);
}

void fn_7FC547F8(FalconGunMissilesEnd* end, const Placement* place) { FalconGunMissileSound(Whole(end), place); }
s32 fn_7FC5480C(FalconGunMissilesEnd* end, Placement* out, Craft* craft, bool stay) {
    return FalconGunMissileMuzzle(Whole(end), out, craft, stay);
}
