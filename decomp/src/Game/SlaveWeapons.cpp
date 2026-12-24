#include "Engine/ModelPackage.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Slave.hpp"

// SlaveBones of the craft, and of the cockpit when it is in view
struct SlaveBones {
    s32 mOutside[2];
    s32 mCockpit[2];
};
struct SlaveGunBones {
    s32 mOutside[4];                // only the first two are used
    s32 mCockpit[4];

    s32 GetOutside(u8 gun) const { return mOutside[gun]; }
    s32 GetCockpit(u8 gun) const { return mCockpit[gun]; }
};
const SlaveGunBones kSlaveGuns = {{0x12, 0x17, 0x13, 0x16}, {4, 8, 5, 7}};
extern const SlaveBones kSlaveTubes;      // all 0. Not written out: clang would then leave out the reads

void SlaveFire(SlaveLasers* lasers, s32 shot) {
    Placement muzzle;
    f32 sideways;
    s32 bone;
    u32 kind;
    const u32 flashOwner = InCockpit() ? lasers->mCraft->GetCockpit()->mId : lasers->mCraft->GetId();
    const f32 length = lasers->mCraft->GetData()->GetBoltLength();
    const f32 width = lasers->mCraft->GetData()->GetBoltWidth();
    const f32 time = lasers->mCraft->GetData()->GetBoltTime();
    const f32 flashTime = 0.09f * lasers->mCraft->GetData()->GetBoltWidth();
    const f32 flashSize = 0.85f * lasers->mCraft->GetData()->GetBoltLength();
    const f32 x134 = lasers->mCraft->GetData()->X134();
    const f32 x138 = lasers->mCraft->GetData()->X138();

    switch (shot) {
    case 2: {
        kind = LasersBolt(lasers, 0);
        if (GetCraftCamera()->InCockpit()) {
            bone = kSlaveGuns.mCockpit[lasers->mSide];
            ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
        } else {
            bone = kSlaveGuns.mOutside[lasers->mSide];
            ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
        }
        MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
        fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);   // towards what is ahead
        BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                 x134, x138);
        fn_7FD512F8(GetCraftCamera()->InCockpit() ? 0x6D : 0x6C, &muzzle, 0);
        ShotFlashAdd(1, &muzzle.mPos, 0xFF, 2.0f, 5.0f);
        lasers->mSide ^= 1;
        break;
    }
    case 1: {
        kind = LasersBolt(lasers, 0);
        for (u32 i = 0; i < 2; i++) {
            if (GetCraftCamera()->InCockpit()) {
                const Cockpit* cockpit = lasers->mCraft->GetCockpit();
                bone = kSlaveGuns.mCockpit[lasers->mSide];
                ModelBonePlace(&muzzle, cockpit->mModel, &cockpit->mPlace, bone);
            } else {
                bone = kSlaveGuns.mOutside[lasers->mSide];
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
            }
            MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
            fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
            BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                     x134, x138);
            fn_7FD512F8(GetCraftCamera()->InCockpit() ? 0x6D : 0x6C, &muzzle, 0);
            ShotFlashAdd(1, &muzzle.mPos, 0xFF, 2.0f, 5.0f);
            lasers->mSide ^= 1;
        }
        break;
    }
    case 3: {
        kind = LasersBolt(lasers, 1);
        if (GetCraftCamera()->InCockpit()) {
            u8 i, gun;
            for (gun = i = 0; i < 2; gun++, i++) {
                bone = kSlaveGuns.GetCockpit(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
                MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                fn_7FD512F8(0x6D, &muzzle, 0);
                ShotFlashAdd(1, &muzzle.mPos, 0xFF, 2.0f, 50.0f);
            }
        } else {
            u8 i, gun;
            for (gun = i = 0; i < 2; gun++, i++) {
                bone = kSlaveGuns.GetOutside(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
                MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);
                BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                fn_7FD512F8(0x6C, &muzzle, 0);
                ShotFlashAdd(1, &muzzle.mPos, 0xFF, 2.0f, 50.0f);
            }
        }
        break;
    }
    }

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
s32 SlaveMissileMuzzle(SlaveMissiles* missiles, Placement* out, Craft* craft, bool stay) {
    s32 bone;
    if (InCockpit()) {
        bone = kSlaveTubes.mCockpit[missiles->mSide];
        ModelBonePlace(out, craft->mCockpit->mModel, &craft->mCockpit->GetPlace(), bone);
    } else {
        bone = kSlaveTubes.mOutside[missiles->mSide];
        ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
    }
    if (!stay) missiles->mSide ^= 1;
    return bone;
}

void SlaveWeaponsInit(Slave* craft, u32 slot, u8 link) {
    CraftWeaponsLoad(&craft->mHealth);
    craft->WeaponsReset(slot, link);
    MissilesLoad(craft->mMissiles.mWeapon, craft, slot);
}

void SlaveWeaponsReset(Slave* craft, u32 slot, u8 link) {
    CraftWeaponsReset(&craft->mHealth);
    LasersReset(&craft->mLasers, link);
    craft->mLasers.mSide = 0;
    craft->mLasers.mAngle = 0.0f;
    craft->mLasers.mWantedAngle = 0.0f;
    WeaponInit(craft->mMissiles.mWeapon, craft, slot);
    craft->mMissiles.mSide = 0;
}

void SlaveWeaponsClose(Slave* craft) {
    craft->WeaponsLock();
    MissilesDrop(craft->mMissiles.mWeapon, craft);
    CraftWeaponsDrop(&craft->mHealth);
}

void SlaveWeaponsUnlock(Slave* craft) {
    craft->mMissiles.mWeapon->Unlock();
    CraftWeaponsShow(&craft->mHealth);
}

void SlaveWeaponsLock(Slave* craft) {
    craft->mMissiles.mWeapon->Lock();
    CraftWeaponsHide(&craft->mHealth);
}

bool SlaveWeaponsDisable(Slave* craft) {
    if (CraftWeaponsDisable(&craft->mHealth)) {
        craft->WeaponsLock();
        craft->mLasers.x1d_ = true;
        MissilesDisable(craft->mMissiles.mWeapon, craft);
        return true;
    }
    return false;
}

bool SlaveWeaponsEnable(Slave* craft) {
    if (CraftWeaponsEnable(&craft->mHealth)) {
        craft->mLasers.x1d_ = false;
        MissilesEnable(craft->mMissiles.mWeapon, craft);
        craft->WeaponsUnlock();
        return true;
    }
    return false;
}

f32 SlaveLaserCharge(Slave* craft) { return craft->mLasers.x14_; }

void SlaveFillAmmo(Slave* craft, s32 count) {
    CraftMissiles* weapon = craft->mMissiles.mWeapon;
    weapon->mCount = count;
    weapon->mMax = count;
}

void SlaveSetAmmo(Slave* craft, s32 count) { craft->mMissiles.mWeapon->mCount = count; }
s32 SlaveGetAmmo(Slave* craft) { return craft->mMissiles.mWeapon->mCount; }
void SlaveSetSlot(Slave* craft, u32 slot) { MissilesSetSlot(craft->mMissiles.mWeapon, slot); }
s32 SlaveGetSlot(Slave* craft) { return MissilesSlot(craft->mMissiles.mWeapon); }
bool SlaveTargets(Slave* craft, u32* targets, u32* count) {
    return MissilesTargets(craft->mMissiles.mWeapon, targets, count);
}
void SlaveForgetTargets(Slave* craft) { MissilesForgetTargets(craft->mMissiles.mWeapon); }

void SlaveDrawMarks(Slave* craft, u32 r4) {
    craft->mMissiles.mWeapon->x10_(r4, nullptr, 0.0f, 0.0f);
    CraftWeaponsDraw(&craft->mHealth, r4);
}

static inline u32 CockpitModel(const Craft* craft) { return craft->GetCockpit()->mModel; }

void SlaveWeaponsUpdate(Slave* craft, f32 dt) {
    const s32 how = LasersTrigger(&craft->mLasers, craft->mInput, dt);
    switch (how) {
    case 1:
    case 2:
    case 3:
        SlaveFire(&craft->mLasers, how);
        break;
    }

    if (!InCockpit()) {
        ModelSetAnimFloat(craft->GetModel(), 0x30, 0, -craft->mLasers.mAngle);
        ModelSetAnimFloat(craft->GetModel(), 0x34, 0, -craft->mLasers.mAngle);
    } else {
        ModelSetAnimFloat(CockpitModel(craft), 4, 0, -craft->mLasers.mAngle);
        ModelSetAnimFloat(CockpitModel(craft), 8, 0, -craft->mLasers.mAngle);
    }
    craft->mStatus |= 0x2000;

    switch (s32(MissilesSlot(craft->mMissiles.mWeapon))) {
    case 0:
    case 2:
        MissilesFireBomb(craft->mMissiles.mWeapon, craft);
        break;
    case 1:
    case 3:
        MissilesFireMine(craft->mMissiles.mWeapon, craft);
        break;
    }
    MissilesUpdate(craft->mMissiles.mWeapon, craft);
    CraftWeaponsUpdate(&craft->mHealth, dt);
}

void SlaveMissileSound(SlaveMissiles*, const Placement* place) {
    if (!InCockpit())
        fn_7FD512F8(0x6E, place, 0);
    else
        fn_7FD512F8(0x6F, place, 0);
}

// The way from the table of the part every craft has to the whole.
static inline SlaveMissiles* Whole(CraftMissiles* base) {
    SlaveMissiles* missiles = reinterpret_cast<SlaveMissiles*>(reinterpret_cast<u8*>(base) - 0xC);
    return reinterpret_cast<SlaveMissiles*>(reinterpret_cast<u8*>(missiles) + missiles->mOffset);
}

void fn_7FC5F218(CraftMissiles* base, const Placement* place) { SlaveMissileSound(Whole(base), place); }
s32 fn_7FC5F22C(CraftMissiles* base, Placement* out, Craft* craft, bool stay) {
    return SlaveMissileMuzzle(Whole(base), out, craft, stay);
}
