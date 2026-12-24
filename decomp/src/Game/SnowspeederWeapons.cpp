#include "Engine/ModelPackage.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Snowspeeder.hpp"

// SnowspeederBones of the craft, and of the cockpit when it is in view
struct SnowspeederBones {
    s32 mOutside[2];
    s32 mCockpit[2];

    s32 GetOutside(u8 gun) const { return mOutside[gun]; }
    s32 GetCockpit(u8 gun) const { return mCockpit[gun]; }
};
const SnowspeederBones kSnowspeederGuns = {{0x19, 0x1A}, {3, 4}};
extern const SnowspeederBones kSnowspeederTubes;      // all 0. Not written out: clang would then leave out the reads

void SnowspeederFire(SnowspeederLasers* lasers, s32 shot) {
    Placement muzzle;
    s32 bone;
    u32 kind;
    const u32 flashOwner = InCockpit() ? lasers->mCraft->GetCockpit()->mId : lasers->mCraft->GetId();
    const f32 length = lasers->mCraft->GetData()->GetBoltLength();
    const f32 width = lasers->mCraft->GetData()->GetBoltWidth();
    const f32 time = lasers->mCraft->GetData()->GetBoltTime();
    const f32 flashTime = 0.09f * lasers->mCraft->GetData()->GetBoltWidth();
    const f32 flashSize = 1.1f * lasers->mCraft->GetData()->GetBoltLength();
    const f32 x134 = lasers->mCraft->GetData()->X134();
    const f32 x138 = lasers->mCraft->GetData()->X138();

    switch (shot) {
    case 2: {
        kind = LasersBolt(lasers, 0);
        if (GetCraftCamera()->InCockpit()) {
            bone = kSnowspeederGuns.mCockpit[lasers->mSide];
            ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
        } else {
            bone = kSnowspeederGuns.mOutside[lasers->mSide];
            ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
        }
        MuzzleFlash(flashOwner, bone, 3, flashSize, flashTime, 0.26f * -flashTime);
        fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);   // towards what is ahead
        BoltFire(&muzzle, 3, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                 x134, x138);
        fn_7FD512F8(GetCraftCamera()->InCockpit() ? 0x2B : 0x2A, &muzzle, 0);
        ShotFlashAdd(3, &muzzle.mPos, 0xFF, 0.5f, 5.0f);
        lasers->mSide ^= 1;
        break;
    }
    case 1: {
        kind = LasersBolt(lasers, 0);
        for (u32 i = 0; i < 2; i++) {
            if (GetCraftCamera()->InCockpit()) {
                const Cockpit* cockpit = lasers->mCraft->GetCockpit();
                bone = kSnowspeederGuns.mCockpit[lasers->mSide];
                ModelBonePlace(&muzzle, cockpit->mModel, &cockpit->mPlace, bone);
            } else {
                bone = kSnowspeederGuns.mOutside[lasers->mSide];
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
            }
            MuzzleFlash(flashOwner, bone, 3, flashSize, flashTime, 0.26f * -flashTime);
            fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
            BoltFire(&muzzle, 3, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                     x134, x138);
            fn_7FD512F8(GetCraftCamera()->InCockpit() ? 0x2B : 0x2A, &muzzle, 0);
            ShotFlashAdd(3, &muzzle.mPos, 0xFF, 0.5f, 5.0f);
            lasers->mSide ^= 1;
        }
        break;
    }
    case 3: {
        kind = LasersBolt(lasers, 1);
        if (GetCraftCamera()->InCockpit()) {
            u8 i, gun;
            for (gun = i = 0; i < 2; gun++, i++) {
                bone = kSnowspeederGuns.GetCockpit(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
                MuzzleFlash(flashOwner, bone, 3, flashSize, flashTime, 0.26f * -flashTime);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 3, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                fn_7FD512F8(0x2B, &muzzle, 0);
                ShotFlashAdd(3, &muzzle.mPos, 0xFF, 0.5f, 50.0f);
            }
        } else {
            u8 i, gun;
            for (gun = i = 0; i < 2; gun++, i++) {
                bone = kSnowspeederGuns.GetOutside(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
                MuzzleFlash(flashOwner, bone, 3, flashSize, flashTime, 0.26f * -flashTime);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 3, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                fn_7FD512F8(0x2A, &muzzle, 0);
                ShotFlashAdd(3, &muzzle.mPos, 0xFF, 0.5f, 50.0f);
            }
        }
        break;
    }
    }
}

// Where the next missile leaves from. Returns the bone.
s32 SnowspeederMissileMuzzle(SnowspeederMissiles* missiles, Placement* out, Craft* craft, bool stay) {
    s32 bone;
    if (InCockpit()) {
        bone = kSnowspeederTubes.mCockpit[missiles->mSide];
        ModelBonePlace(out, craft->mCockpit->mModel, &craft->mCockpit->GetPlace(), bone);
    } else {
        bone = kSnowspeederTubes.mOutside[missiles->mSide];
        ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
    }
    if (!stay) missiles->mSide ^= 1;
    return bone;
}

void SnowspeederWeaponsInit(Snowspeeder* craft, u32 slot, u8 link) {
    CraftWeaponsLoad(&craft->mHealth);
    craft->WeaponsReset(slot, link);
    MissilesLoad(craft->mMissiles.mWeapon, craft, slot);
}

void SnowspeederWeaponsReset(Snowspeeder* craft, u32 slot, u8 link) {
    CraftWeaponsReset(&craft->mHealth);
    LasersReset(&craft->mLasers, link);
    craft->mLasers.mSide = 0;
    WeaponInit(craft->mMissiles.mWeapon, craft, slot);
    craft->mMissiles.mSide = 0;
}

void SnowspeederWeaponsClose(Snowspeeder* craft) {
    craft->WeaponsLock();
    MissilesDrop(craft->mMissiles.mWeapon, craft);
    CraftWeaponsDrop(&craft->mHealth);
}

void SnowspeederWeaponsUnlock(Snowspeeder* craft) {
    craft->mMissiles.mWeapon->Unlock();
    CraftWeaponsShow(&craft->mHealth);
}

void SnowspeederWeaponsLock(Snowspeeder* craft) {
    craft->mMissiles.mWeapon->Lock();
    CraftWeaponsHide(&craft->mHealth);
}

bool SnowspeederWeaponsDisable(Snowspeeder* craft) {
    if (CraftWeaponsDisable(&craft->mHealth)) {
        craft->WeaponsLock();
        craft->mLasers.x1d_ = true;
        MissilesDisable(craft->mMissiles.mWeapon, craft);
        return true;
    }
    return false;
}

bool SnowspeederWeaponsEnable(Snowspeeder* craft) {
    if (CraftWeaponsEnable(&craft->mHealth)) {
        craft->mLasers.x1d_ = false;
        MissilesEnable(craft->mMissiles.mWeapon, craft);
        craft->WeaponsUnlock();
        return true;
    }
    return false;
}

f32 SnowspeederLaserCharge(Snowspeeder* craft) { return craft->mLasers.x14_; }

void SnowspeederSetSlot(Snowspeeder* craft, u32 slot) { MissilesSetSlot(craft->mMissiles.mWeapon, slot); }
s32 SnowspeederGetSlot(Snowspeeder* craft) { return MissilesSlot(craft->mMissiles.mWeapon); }
bool SnowspeederTargets(Snowspeeder* craft, u32* targets, u32* count) {
    return MissilesTargets(craft->mMissiles.mWeapon, targets, count);
}
void SnowspeederForgetTargets(Snowspeeder* craft) { MissilesForgetTargets(craft->mMissiles.mWeapon); }

void SnowspeederDrawMarks(Snowspeeder* craft, u32 r4) {
    craft->mMissiles.mWeapon->x10_(r4, nullptr, 0.0f, 0.0f);
    CraftWeaponsDraw(&craft->mHealth, r4);
}

void SnowspeederWeaponsUpdate(Snowspeeder* craft, f32 dt) {
    const s32 how = LasersTrigger(&craft->mLasers, craft->mInput, dt);
    switch (how) {
    case 1:
    case 2:
    case 3:
        SnowspeederFire(&craft->mLasers, how);
        break;
    }
    MissilesUpdate(craft->mMissiles.mWeapon, craft);
    CraftWeaponsUpdate(&craft->mHealth, dt);
}

// The way from the table of the part every craft has to the whole.
static inline SnowspeederMissiles* Whole(CraftMissiles* base) {
    SnowspeederMissiles* missiles = reinterpret_cast<SnowspeederMissiles*>(reinterpret_cast<u8*>(base) - 0xC);
    return reinterpret_cast<SnowspeederMissiles*>(reinterpret_cast<u8*>(missiles) + missiles->mOffset);
}

s32 fn_7FC61AF4(CraftMissiles* base, Placement* out, Craft* craft, bool stay) {
    return SnowspeederMissileMuzzle(Whole(base), out, craft, stay);
}
