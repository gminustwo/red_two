#include "Game/AWing.hpp"
#include "Engine/ModelPackage.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/ObjectRegistry.hpp"

// AWingBones of the craft, and of the cockpit when it is in view
struct AWingBones {
    s32 mOutside[2];
    s32 mCockpit[2];

    s32 GetOutside(u32 side) const { return mOutside[side]; }
    s32 GetCockpit(u32 side) const { return mCockpit[side]; }
};
const AWingBones kAWingGuns = {{0x11, 0x13}, {3, 4}};
const AWingBones kAWingTubes = {{0x16, 0x15}, {0xE, 0xD}};

void AWingFire(AWingLasers* lasers, s32 how) {
    Placement muzzle;
    s32 bone;
    u32 kind;
    const u32 owner = GetCraftCamera()->InCockpit() ? lasers->mCraft->GetCockpit()->mId : lasers->mCraft->GetId();
    const f32 length = lasers->mCraft->GetData()->GetBoltLength();
    const f32 width = lasers->mCraft->GetData()->GetBoltWidth();
    const f32 time = lasers->mCraft->GetData()->GetBoltTime();
    const f32 flashWidth = 0.09f * lasers->mCraft->GetData()->GetBoltWidth();
    const f32 flashLength = 0.85f * lasers->mCraft->GetData()->GetBoltLength();
    const f32 x134 = lasers->mCraft->GetData()->X134();
    const f32 x138 = lasers->mCraft->GetData()->X138();

    switch (how) {
    case 2: {
        kind = LasersBolt(lasers, 0);
        if (GetCraftCamera()->InCockpit()) {
            bone = kAWingGuns.mCockpit[lasers->mSide];
            ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
        } else {
            bone = kAWingGuns.mOutside[lasers->mSide];
            ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
        }
        MuzzleFlash(owner, bone, 1, flashLength, flashWidth, 0.26f * -flashWidth);
        fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);   // towards what is ahead
        BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                 x134, x138);
        fn_7FD512F8(GetCraftCamera()->InCockpit() ? 0x1F : 0x1E, &muzzle, 0);
        lasers->mSide ^= 1;
        break;
    }
    case 1: {
        kind = LasersBolt(lasers, 0);
        for (u32 i = 0; i < 2; i++) {
            if (GetCraftCamera()->InCockpit()) {
                const Cockpit* cockpit = lasers->mCraft->GetCockpit();
                bone = kAWingGuns.mCockpit[lasers->mSide];
                ModelBonePlace(&muzzle, cockpit->mModel, &cockpit->mPlace, bone);
            } else {
                bone = kAWingGuns.mOutside[lasers->mSide];
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->GetPlace(), bone);
            }
            MuzzleFlash(owner, bone, 1, flashLength, flashWidth, 0.26f * -flashWidth);
            fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
            BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                     x134, x138);
            fn_7FD512F8(lbl_80095DC8->InCockpit() ? 0x1F : 0x1E, &muzzle, 0);
            ShotFlashAdd(1, &muzzle.mPos, 0xFF, 0.6f, 5.0f);
            lasers->mSide ^= 1;
        }
        break;
    }
    case 3: {
        kind = LasersBolt(lasers, 1);
        if (GetCraftCamera()->InCockpit()) {
            u8 i, side;
            for (side = i = 0; i < 2; side++, i++) {
                bone = kAWingGuns.mCockpit[side];
                ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
                MuzzleFlash(owner, bone, 1, flashLength, flashWidth, 0.26f * -flashWidth);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                fn_7FD512F8(GetCraftCamera()->InCockpit() ? 0x1F : 0x1E, &muzzle, 0);
                ShotFlashAdd(1, &muzzle.mPos, 0xFF, 1.5f, 50.0f);
            }
        } else {
            u8 i, side;
            for (side = i = 0; i < 2; side++, i++) {
                bone = kAWingGuns.mOutside[side];
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
                MuzzleFlash(owner, bone, 1, flashLength, flashWidth, 0.26f * -flashWidth);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                fn_7FD512F8(GetCraftCamera()->InCockpit() ? 0x1F : 0x1E, &muzzle, 0);
                ShotFlashAdd(1, &muzzle.mPos, 0xFF, 1.5f, 50.0f);
            }
        }
        break;
    }
    }

    f32 sideways;
    if (!fn_7FC6D4A4(&lasers->mCraft->mPlace, 0x29, &sideways, &lasers->mWantedAngle, 900.0f, 0.9982f)) lasers->mWantedAngle = 0.0f;
    if (lasers->mWantedAngle != lasers->mAngle) {
        if (lasers->mAngle < lasers->mWantedAngle) {
            lasers->mAngle += 0.3491f * gObjectDelta;
            if (lasers->mAngle > lasers->mWantedAngle) lasers->mAngle = lasers->mWantedAngle;
        } else {
            lasers->mAngle -= 0.3491f * gObjectDelta;
            if (lasers->mAngle < lasers->mWantedAngle) lasers->mAngle = lasers->mWantedAngle;
        }
    }
}

// Where the next missile leaves from. Returns the bone.
s32 AWingMissileMuzzle(AWingMissiles* missiles, Placement* out, Craft* craft, bool stay) {
    s32 bone;
    if (InCockpit()) {
        bone = kAWingTubes.mCockpit[missiles->mSide];
        ModelBonePlace(out, craft->mCockpit->mModel, &craft->mCockpit->GetPlace(), bone);
    } else {
        bone = kAWingTubes.mOutside[missiles->mSide];
        ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
    }
    if (!stay) missiles->mSide ^= 1;
    return bone;
}

void AWingWeaponsInit(AWing* craft, u32 slot, u8 link) {
    CraftWeaponsLoad(&craft->mHealth);
    craft->WeaponsReset(slot, link);
    MissilesLoad(craft->mMissiles.mWeapon, craft, slot);
}

void AWingWeaponsReset(AWing* craft, u32 slot, u8 link) {
    CraftWeaponsReset(&craft->mHealth);
    LasersReset(&craft->mLasers, link);
    craft->mLasers.mSide = 0;
    craft->mLasers.mAngle = 0.0f;
    craft->mLasers.mWantedAngle = 0.0f;
    WeaponInit(craft->mMissiles.mWeapon, craft, slot);
    craft->mMissiles.mSide = 0;
}

void AWingWeaponsClose(AWing* craft) {
    craft->WeaponsLock();
    MissilesDrop(craft->mMissiles.mWeapon, craft);
    CraftWeaponsDrop(&craft->mHealth);
}

void AWingWeaponsUnlock(AWing* craft) {
    craft->mMissiles.mWeapon->Unlock();
    CraftWeaponsShow(&craft->mHealth);
}

void AWingWeaponsLock(AWing* craft) {
    craft->mMissiles.mWeapon->Lock();
    CraftWeaponsHide(&craft->mHealth);
}

bool AWingWeaponsDisable(AWing* craft) {
    if (CraftWeaponsDisable(&craft->mHealth)) {
        craft->WeaponsLock();
        craft->mLasers.x1d_ = true;
        MissilesDisable(craft->mMissiles.mWeapon, craft);
        return true;
    }
    return false;
}

bool AWingWeaponsEnable(AWing* craft) {
    if (CraftWeaponsEnable(&craft->mHealth)) {
        craft->mLasers.x1d_ = false;
        MissilesEnable(craft->mMissiles.mWeapon, craft);
        craft->WeaponsUnlock();
        return true;
    }
    return false;
}

f32 fn_7FC4BCC8(AWing* craft) { return craft->mLasers.x14_; }

void AWingFillAmmo(AWing* craft, s32 count) {
    CraftMissiles* weapon = craft->mMissiles.mWeapon;
    weapon->mCount = count;
    weapon->mMax = count;
}

void AWingSetAmmo(AWing* craft, s32 count) { craft->mMissiles.mWeapon->mCount = count; }
s32 AWingGetAmmo(AWing* craft) { return craft->mMissiles.mWeapon->mCount; }
void AWingSetSlot(AWing* craft, u32 slot) { MissilesSetSlot(craft->mMissiles.mWeapon, slot); }
s32 AWingGetSlot(AWing* craft) { return MissilesSlot(craft->mMissiles.mWeapon); }
bool AWingTargets(AWing* craft, u32* targets, u32* count) {
    return MissilesTargets(craft->mMissiles.mWeapon, targets, count);
}
void AWingForgetTargets(AWing* craft) { MissilesForgetTargets(craft->mMissiles.mWeapon); }

void AWingDrawMarks(AWing* craft, u32 r4) {
    craft->mMissiles.mWeapon->x10_(r4, nullptr, 0.0f, 0.0f);
    CraftWeaponsDraw(&craft->mHealth, r4);
}

void AWingWeaponsUpdate(AWing* craft, f32 dt) {
    const s32 how = LasersTrigger(&craft->mLasers, craft->mInput, dt);
    switch (how) {
    case 1:
    case 2:
    case 3:
        AWingFire(&craft->mLasers, how);
        break;
    }

    if (!InCockpit())
        ModelSetAnimFloat(craft->mModel, 12, 0, -craft->mLasers.mAngle);
    else
        static_cast<AWingCockpit*>(craft->GetCockpit())->SetAnim(0, -craft->mLasers.mAngle);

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

void AWingMissileSound(AWingMissiles*, const Placement* place) {
    if (!InCockpit())
        fn_7FD512F8(0x20, place, 0);
    else
        fn_7FD512F8(0x21, place, 0);
}

// The way from the table of the part every craft has to the whole.
static inline AWingMissiles* Whole(CraftMissiles* base) {
    AWingMissiles* missiles = reinterpret_cast<AWingMissiles*>(reinterpret_cast<u8*>(base) - 0xC);
    return reinterpret_cast<AWingMissiles*>(reinterpret_cast<u8*>(missiles) + missiles->mOffset);
}

void fn_7FC4BF78(CraftMissiles* base, const Placement* place) { AWingMissileSound(Whole(base), place); }
s32 fn_7FC4BF8C(CraftMissiles* base, Placement* out, Craft* craft, bool stay) {
    return AWingMissileMuzzle(Whole(base), out, craft, stay);
}
