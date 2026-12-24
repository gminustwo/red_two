#include "Game/Vader.hpp"

#include "Engine/ModelPackage.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"

const TieTubeBones kVaderTubes = {{0x16, 0x13}, {2, 1}};

s32 VaderMissileMuzzle(TieMissiles* missiles, Placement* out, Craft* craft, bool stay) {
    s32 bone;
    if (lbl_80095DC8->InCockpit()) {
        bone = kVaderTubes.mCockpit[missiles->mTube];
        ModelBonePlace(out, craft->mCockpit->mModel, &craft->GetCockpit()->mPlace, bone);
    } else {
        bone = kVaderTubes.mOutside[missiles->mTube];
        ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
    }
    if (!stay) missiles->mTube ^= 1;
    return bone;
}

void VaderWeaponsInit(Vader* craft, u32 slot, u8 link) {
    CraftWeaponsLoad(&craft->mHealth);
    craft->WeaponsReset(slot, link);
    MissilesLoad(&craft->mMissiles, craft, slot);
}

void VaderWeaponsReset(Vader* craft, u32 slot, u8 link) {
    CraftWeaponsReset(&craft->mHealth);
    TieTypeLasersReset(&craft->mLasers, link);
    craft->mLasers.mSide = 0;
    WeaponInit(&craft->mMissiles, craft, slot);
    craft->mMissiles.mTube = 0;
}

void VaderWeaponsClose(Vader* craft) {
    craft->WeaponsLock();
    MissilesDrop(&craft->mMissiles, craft);
    CraftWeaponsDrop(&craft->mHealth);
}

void VaderWeaponsUnlock(Vader* craft) {
    craft->mMissiles.Unlock();
    CraftWeaponsShow(&craft->mHealth);
}

void VaderWeaponsLock(Vader* craft) {
    craft->mMissiles.Lock();
    CraftWeaponsHide(&craft->mHealth);
}

bool VaderWeaponsDisable(Vader* craft) {
    if (CraftWeaponsDisable(&craft->mHealth)) {
        craft->WeaponsLock();
        craft->mLasers.x1d_ = true;
        MissilesDisable(&craft->mMissiles, craft);
        return true;
    }
    return false;
}

bool VaderWeaponsEnable(Vader* craft) {
    if (CraftWeaponsEnable(&craft->mHealth)) {
        craft->mLasers.x1d_ = false;
        MissilesEnable(&craft->mMissiles, craft);
        craft->WeaponsUnlock();
        return true;
    }
    return false;
}

f32 VaderLaserCharge(Vader* craft) { return craft->mLasers.x14_; }

void VaderFillAmmo(Vader* craft, s32 count) {
    craft->mMissiles.mCount = count;
    craft->mMissiles.mMax = count;
}
void VaderSetAmmo(Vader* craft, s32 count) { craft->mMissiles.mCount = count; }
s32 VaderGetAmmo(Vader* craft) { return craft->mMissiles.mCount; }
void VaderSetSlot(Vader* craft, u32 slot) { MissilesSetSlot(&craft->mMissiles, slot); }
s32 VaderGetSlot(Vader* craft) { return MissilesSlot(&craft->mMissiles); }
bool VaderTargets(Vader* craft, u32* targets, u32* count) { return MissilesTargets(&craft->mMissiles, targets, count); }
void VaderForgetTargets(Vader* craft) { MissilesForgetTargets(&craft->mMissiles); }

void VaderDrawMarks(Vader* craft, u32 r4) {
    craft->mMissiles.x10_(r4, nullptr, 0.0f, 0.0f);
    CraftWeaponsDraw(&craft->mHealth, r4);
}

void VaderWeaponsUpdate(Vader* craft, f32 dt) {
    const s32 shot = LasersTrigger(&craft->mLasers, craft->mInput, dt);
    switch (shot) {
    case 1:
    case 2:
    case 3:
        TieTypeShoot(&craft->mLasers, shot);
        break;
    }
    TieTypeFire(&craft->mLasers, craft, 0x4F, 0x4E);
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

void VaderMissileSound(TieMissiles*, const Placement* at) {
    if (!lbl_80095DC8->InCockpit())
        fn_7FD512F8(0x50, at, 0);
    else
        fn_7FD512F8(0x51, at, 0);
}
