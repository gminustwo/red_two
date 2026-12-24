#include "Game/Tie.hpp"

#include "Engine/ModelPackage.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"

// Bones of the craft, and of the cockpit when it is in view
const TieTubeBones kTieTubes = {{0, 0}, {0, 0}};

static inline bool InVaderMission() {
    const s32 mission = gGame.mMission;
    switch (mission) {
    case kMission16:
    case kMission17:
        return true;
    }
    return false;
}

bool IsVaderMission() { return InVaderMission(); }

static inline void ResetLasers(TieTypeLasers* lasers, u8 link) {
    LasersReset(lasers, link);
    lasers->mNumShots = 0;
}

void TieTypeLasersReset(TieTypeLasers* lasers, u8 link) { ResetLasers(lasers, link); }

void TieTypeAddShot(TieTypeLasers* lasers, Craft*, s32 shot, f32 wait) {
    for (u8 i = 0; i < 2; i++) {
        if (lasers->mNumShots >= TieTypeLasers::kMaxShots) return;
        lasers->mShots[lasers->mNumShots].mWait = wait;
        wait += 0.0625f;
        lasers->mShots[lasers->mNumShots++].mShot = shot;
    }
}

// Fires the shots whose time has come.
void TieTypeFire(TieTypeLasers* lasers, Craft* craft, u32 insideSound, u32 outsideSound) {
    Placement muzzle;
    u32 kind;
    while (lasers->mNumShots > 0 && lasers->mShots[0].mWait <= 0.0f) {
        const u32 owner = lbl_80095DC8->InCockpit() ? craft->GetCockpit()->GetId() : craft->GetId();
        const f32 length = craft->GetData()->GetBoltLength();
        const f32 width = craft->GetData()->GetBoltWidth();
        const f32 time = craft->GetData()->GetBoltTime();
        const f32 flashWidth = 0.09f * craft->GetData()->GetBoltWidth();
        const f32 flashLength = 0.95f * craft->GetData()->GetBoltLength();
        const f32 x134 = craft->GetData()->X134();
        const f32 x138 = craft->GetData()->X138();
        switch (lasers->mShots[0].mShot) {
        case 1:
        case 2:
            kind = LasersBolt(lasers, 0);
            break;
        case 3:
            kind = LasersBolt(lasers, 1);
            break;
        }

        if (lbl_80095DC8->InCockpit()) {
            const Cockpit* cockpit = craft->GetCockpit();
            const s32 bone = lasers->GetGuns(true)[lasers->mSide];
            ModelBonePlace(&muzzle, cockpit->mModel, &cockpit->mPlace, bone);
        } else {
            const s32 bone = lasers->GetGuns(false)[lasers->mSide];
            ModelBonePlace(&muzzle, craft->mModel, &craft->mPlace, bone);
            MuzzleFlash(owner, bone, 0, flashLength, flashWidth, 0.26f * -flashWidth);
            ShotFlashAdd(0, &muzzle.mPos, 0xFF, 3.0f, 8.0f);
        }
        // towards what is ahead
        fn_7FC6D310(&muzzle, &craft->mPlace, InVaderMission() ? 0x2A : 0x29, 2000.0f, 0.9971f, 0.017453292f);
        BoltFire(&muzzle, 0, kind, craft->GetId(), 1, length, width, time, craft->mPlace.x3c_, 0.0f, x134, x138);
        fn_7FD512F8(lbl_80095DC8->InCockpit() ? insideSound : outsideSound, &muzzle, 0);
        lasers->mSide ^= 1;
        for (u32 i = 1; i < lasers->mNumShots; i++) lasers->mShots[i - 1] = lasers->mShots[i];
        lasers->mNumShots--;
    }
    for (u32 i = 0; i < lasers->mNumShots; i++) lasers->mShots[i].mWait -= gObjectDelta;
}

// The craft's model is asked for the cockpit's bone, unlike in the other classes.
s32 TieMissileMuzzle(TieMissiles* missiles, Placement* out, Craft* craft, bool stay) {
    s32 bone;
    if (lbl_80095DC8->InCockpit()) {
        bone = kTieTubes.mCockpit[missiles->mTube];
        ModelBonePlace(out, craft->mModel, &craft->GetCockpit()->mPlace, bone);
    } else {
        bone = kTieTubes.mOutside[missiles->mTube];
        ModelBonePlace(out, craft->mModel, &craft->mPlace, bone);
    }
    if (!stay) missiles->mTube ^= 1;
    return bone;
}

void TieWeaponsInit(Tie* craft, u32 slot, u8 link) {
    CraftWeaponsLoad(&craft->mHealth);
    craft->WeaponsReset(slot, link);
    MissilesLoad(&craft->mMissiles, craft, slot);
}

void TieWeaponsReset(Tie* craft, u32 slot, u8 link) {
    CraftWeaponsReset(&craft->mHealth);
    ResetLasers(&craft->mLasers, link);
    craft->mLasers.mSide = 0;
    WeaponInit(&craft->mMissiles, craft, slot);
    craft->mMissiles.mTube = 0;
}

void TieWeaponsClose(Tie* craft) {
    craft->WeaponsLock();
    MissilesDrop(&craft->mMissiles, craft);
    CraftWeaponsDrop(&craft->mHealth);
}

void TieWeaponsUnlock(Tie* craft) {
    craft->mMissiles.Unlock();
    CraftWeaponsShow(&craft->mHealth);
}

void TieWeaponsLock(Tie* craft) {
    craft->mMissiles.Lock();
    CraftWeaponsHide(&craft->mHealth);
}

bool TieWeaponsDisable(Tie* craft) {
    if (CraftWeaponsDisable(&craft->mHealth)) {
        craft->WeaponsLock();
        craft->mLasers.x1d_ = true;
        MissilesDisable(&craft->mMissiles, craft);
        return true;
    }
    return false;
}

bool TieWeaponsEnable(Tie* craft) {
    if (CraftWeaponsEnable(&craft->mHealth)) {
        craft->mLasers.x1d_ = false;
        MissilesEnable(&craft->mMissiles, craft);
        craft->WeaponsUnlock();
        return true;
    }
    return false;
}

f32 TieLaserCharge(Tie* craft) { return craft->mLasers.x14_; }

// It has no missiles to count.
void TieSetSlot(Tie* craft, u32 slot) { MissilesSetSlot(&craft->mMissiles, slot); }
s32 TieGetSlot(Tie* craft) { return MissilesSlot(&craft->mMissiles); }
bool TieTargets(Tie* craft, u32* targets, u32* count) { return MissilesTargets(&craft->mMissiles, targets, count); }
void TieForgetTargets(Tie* craft) { MissilesForgetTargets(&craft->mMissiles); }

void TieDrawMarks(Tie* craft, u32 r4) {
    craft->mMissiles.x10_(r4, nullptr, 0.0f, 0.0f);
    CraftWeaponsDraw(&craft->mHealth, r4);
}

void TieWeaponsUpdate(Tie* craft, f32 dt) {
    const s32 shot = LasersTrigger(&craft->mLasers, craft->mInput, dt);
    switch (shot) {
    case 1:
    case 2:
    case 3:
        TieTypeShoot(&craft->mLasers, shot);
        break;
    }
    TieTypeFire(&craft->mLasers, craft, 0x4B, 0x4A);
    MissilesUpdate(&craft->mMissiles, craft);
    CraftWeaponsUpdate(&craft->mHealth, dt);
}

void TieMissileSound(TieMissiles*, const Placement*) {}
