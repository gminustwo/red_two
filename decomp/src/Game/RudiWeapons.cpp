#include "Game/CraftCamera.hpp"
#include "Engine/ModelPackage.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Rudi.hpp"

// The bones of the model that shots leave from.
struct RudiGunBones {
    s32 mOutside[4];
    s32 mCockpit[4];

    s32 GetOutside(u8 gun) const { return mOutside[gun]; }
    s32 GetCockpit(u8 gun) const { return mCockpit[gun]; }
};
struct RudiTubeBones {
    s32 mOutside[2];
    s32 mCockpit[2];
};
const RudiGunBones kRudiGuns = {{0x13, 0x16, 0x14, 0x15}, {0xD, 0x10, 0xE, 0xF}};
const RudiTubeBones kRudiTubes = {{0x17, 0x18}, {0x11, 0x12}};

void RudiFire(RudiLasers* lasers, s32 shot) {
    Placement muzzle;
    s32 bone;
    u32 kind;
    const u32 flashOwner = InCockpit() ? lasers->mCraft->GetCockpit()->GetId() : lasers->mCraft->GetId();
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
        if (InCockpit()) {
            bone = kRudiGuns.mCockpit[lasers->mGun];
            ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
        } else {
            bone = kRudiGuns.mOutside[lasers->mGun];
            ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
        }
        MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
        fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);   // towards what is ahead
        BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                 x134, x138);
        fn_7FD512F8(InCockpit() ? 0x7D : 0x7C, &muzzle, 0);
        lasers->mGun = (lasers->mGun + 1) & 3;
        break;
    }
    case 1: {
        lasers->mGun = (lasers->mGun + 1) & 2;
        kind = LasersBolt(lasers, 0);
        for (u8 i = 0; i < 2; i++) {
            if (InCockpit()) {
                const Cockpit* cockpit = lasers->mCraft->GetCockpit();
                bone = kRudiGuns.GetCockpit(lasers->mGun);
                ModelBonePlace(&muzzle, cockpit->mModel, &cockpit->mPlace, bone);
            } else {
                bone = kRudiGuns.GetOutside(lasers->mGun);
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
            }
            MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
            fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);   // towards what is ahead
            BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                     x134, x138);
            fn_7FD512F8(InCockpit() ? 0x7D : 0x7C, &muzzle, 0);
            if (!lbl_80095DC8->InCockpit()) ShotFlashAdd(1, &muzzle.mPos, 0xFF, 1.5f, 8.0f);
            lasers->mGun = (lasers->mGun + 1) & 3;
        }
        break;
    }
    case 3: {
        kind = LasersBolt(lasers, 1);
        if (InCockpit()) {
            u8 i, gun;
            for (gun = i = 0; i < 4; gun++, i++) {
                bone = kRudiGuns.GetCockpit(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->GetCockpit()->mModel, &lasers->mCraft->GetCockpit()->mPlace, bone);
                MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);   // towards what is ahead
                BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                fn_7FD512F8(0x7D, &muzzle, 0);
                ShotFlashAdd(1, &muzzle.mPos, 0xFF, 1.0f, 50.0f);
            }
        } else {
            u8 i, gun;
            for (gun = i = 0; i < 4; gun++, i++) {
                bone = kRudiGuns.GetOutside(gun);
                ModelBonePlace(&muzzle, lasers->mCraft->mModel, &lasers->mCraft->mPlace, bone);
                MuzzleFlash(flashOwner, bone, 1, flashSize, flashTime, 0.26f * -flashTime);
                fn_7FC6D310(&muzzle, &lasers->mCraft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);   // towards what is ahead
                BoltFire(&muzzle, 1, kind, lasers->mCraft->GetId(), 1, length, width, time, lasers->mCraft->mPlace.x3c_, 0.0f,
                         x134, x138);
                fn_7FD512F8(0x7C, &muzzle, 0);
                ShotFlashAdd(1, &muzzle.mPos, 0xFF, 2.5f, 50.0f);
            }
        }
        break;
    }
    }
}

s32 RudiMissileMuzzle(RudiMissiles* missiles, Placement* out, Craft* craft, bool stay) {
    s32 bone;
    if (lbl_80095DC8->InCockpit()) {
        bone = kRudiTubes.mCockpit[missiles->mTube];
        ModelBonePlace(out, craft->mCockpit->mModel, &craft->GetCockpit()->mPlace, bone);
    } else {
        bone = kRudiTubes.mOutside[missiles->mTube];
        ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
    }
    if (!stay) missiles->mTube ^= 1;
    return bone;
}

void RudiWeaponsLoad(Rudi* craft, u32 slot, bool level) {
    CraftWeaponsLoad(&craft->mHealth);
    craft->WeaponsReset(slot, level);
    MissilesLoad(&craft->mMissiles, craft, slot);
}

void RudiWeaponsReset(Rudi* craft, u32 slot, bool level) {
    CraftWeaponsReset(&craft->mHealth);
    LasersReset(&craft->mLasers, level);
    craft->mLasers.mGun = 0;
    WeaponInit(&craft->mMissiles, craft, slot);
    craft->mMissiles.mTube = 0;
}

void RudiWeaponsDrop(Rudi* craft) {
    craft->WeaponsLock();
    MissilesDrop(&craft->mMissiles, craft);
    CraftWeaponsDrop(&craft->mHealth);
}

void RudiWeaponsUnlock(Rudi* craft) {
    craft->mMissiles.Unlock();
    CraftWeaponsShow(&craft->mHealth);
}

void RudiWeaponsLock(Rudi* craft) {
    craft->mMissiles.Lock();
    CraftWeaponsHide(&craft->mHealth);
}

bool RudiWeaponsDisable(Rudi* craft) {
    if (CraftWeaponsDisable(&craft->mHealth)) {
        craft->WeaponsLock();
        craft->mLasers.x1d_ = true;
        MissilesDisable(&craft->mMissiles, craft);
        return true;
    }
    return false;
}

bool RudiWeaponsEnable(Rudi* craft) {
    if (CraftWeaponsEnable(&craft->mHealth)) {
        craft->mLasers.x1d_ = false;
        MissilesEnable(&craft->mMissiles, craft);
        craft->WeaponsUnlock();
        return true;
    }
    return false;
}

f32 RudiLaserCharge(Rudi* craft) { return craft->mLasers.x14_; }

void RudiSetMissiles(Rudi* craft, s32 count) {
    craft->mMissiles.mCount = count;
    craft->mMissiles.mMax = count;
}

void RudiSetMissilesLeft(Rudi* craft, s32 count) { craft->mMissiles.mCount = count; }

s32 RudiMissilesLeft(Rudi* craft) { return craft->mMissiles.mCount; }

void RudiSetMissileSlot(Rudi* craft, u32 slot) { MissilesSetSlot(&craft->mMissiles, slot); }

u32 RudiMissileSlot(Rudi* craft) { return MissilesSlot(&craft->mMissiles); }

bool RudiTargets(Rudi* craft, u32* targets, u32* count) { return MissilesTargets(&craft->mMissiles, targets, count); }

void RudiForgetTargets(Rudi* craft) { MissilesForgetTargets(&craft->mMissiles); }

void RudiWeaponsDraw(Rudi* craft, s32 r4) {
    craft->mMissiles.x10_(r4, 0, 0.0f, 0.0f);
    CraftWeaponsDraw(&craft->mHealth, r4);
}

void RudiWeaponsUpdate(Rudi* craft, f32 dt) {
    const s32 shot = LasersTrigger(&craft->mLasers, craft->mInput, dt);
    switch (shot) {
    case 1:
    case 2:
    case 3:
        RudiFire(&craft->mLasers, shot);
        break;
    }
    switch (s32(MissilesSlot(&craft->mMissiles))) {
    case 0:
    case 2:
        MissilesFireBomb(&craft->mMissiles, craft);
        break;
    case 1:
    case 3:
        MissilesFireMine(&craft->mMissiles, craft);
        break;
    }
    MissilesUpdate(&craft->mMissiles, craft);
    CraftWeaponsUpdate(&craft->mHealth, dt);
}

void RudiMissileSound(RudiMissiles*, const Placement* at) {
    if (!lbl_80095DC8->InCockpit())
        fn_7FD512F8(0x7E, at, 0);
    else
        fn_7FD512F8(0x7F, at, 0);
}
