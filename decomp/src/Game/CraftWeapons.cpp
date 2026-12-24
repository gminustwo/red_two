#include "Game/CraftWeapons.hpp"

#include "Engine/Math.hpp"
#include "Engine/Vec.hpp"
#include "Game/Bomb.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/MissileLock.hpp"
#include "Game/MissileSight.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Progress.hpp"
#include "Game/Rocket.hpp"
#include "Game/Stats.hpp"
#include "Game/TargetingComputer.hpp"
#include "Game/TargetingScreen.hpp"
#include "Game/Tie.hpp"
#include "System/Heap.hpp"

const u32 kNoSound = 0xFFFFFFFF;

// The missiles themselves.

// The weapons of the base craft. The table for them has one for each of these.
void CraftWeaponsLoad(CraftHealth* weapons) {
    ReticleLoad(weapons);
    weapons->SetDisabled(false);
}

void CraftWeaponsReset(CraftHealth* weapons) {
    ReticleReset(weapons);
    weapons->SetDisabled(false);
    if (gProgress.mOptions & 0x10)
        weapons->x3c_();
    else
        weapons->x40_();
}

void CraftWeaponsDrop(CraftHealth* weapons) { ReticleDrop(weapons); }

void CraftWeaponsShow(CraftHealth* weapons) {
    if (weapons->mHidden && --weapons->mHidden == 0) weapons->x01_ = 0;
}

void CraftWeaponsHide(CraftHealth* weapons) {
    weapons->x01_ = 0;
    weapons->mHidden++;
}

void CraftWeaponsUpdate(CraftHealth* weapons, f32 dt) {
    if (lbl_80095DC8->IsMode(11))
        weapons->x03_ = true;
    else
        weapons->x03_ = false;
    ReticleUpdate(weapons, dt);
}

bool CraftWeaponsDisable(CraftHealth* weapons) {
    if (!weapons->mDisabled) {
        weapons->SetDisabled(true);
        weapons->x48_(false);
        return true;
    }
    return false;
}

bool CraftWeaponsEnable(CraftHealth* weapons) {
    if (weapons->mDisabled) {
        weapons->SetDisabled(false);
        weapons->x44_();
        return true;
    }
    return false;
}

f32 fn_7FC38F38(CraftHealth*) { return 0.0f; }
f32 fn_7FC38F40(CraftHealth*) { return 0.0f; }
u32 CraftChargeSound(CraftHealth*) { return fn_7FD5123C(0xD, 0x40); }

bool CraftNoTargets(CraftHealth*, u32*, u32* count) {
    *count = 0;
    return true;
}

void fn_7FC38F80(CraftHealth*) {}
void fn_7FC38F84(CraftHealth*, u32) {}
u32 fn_7FC38F88(CraftHealth*) { return 0; }
void fn_7FC38F90(CraftHealth*) {}
u32 fn_7FC38F94(CraftHealth*) { return 0; }
void fn_7FC38F9C(CraftHealth*) {}
void CraftWeaponsDraw(CraftHealth* weapons, u32) { ReticleDraw(weapons); }
void fn_7FC38FC0(CraftHealth* weapons) { weapons->HoldStart(); }
void fn_7FC38FEC(CraftHealth* weapons, bool fired) { weapons->HoldEnd(fired); }
void CraftReticleOn(CraftHealth* weapons) { weapons->x02_ = true; }
void CraftReticleOff(CraftHealth* weapons) { weapons->x02_ = false; }

void CraftReticleUnhide(CraftHealth* weapons) {
    if (weapons->mHidden && --weapons->mHidden == 0) weapons->x01_ = 0;
}

void CraftReticleHide(CraftHealth* weapons, bool on) {
    weapons->x01_ = on;
    weapons->mHidden++;
}

void PlayerReticleDraw() { gCraftManager.GetCraft()->mHealth.x50_(0); }

// The lasers.
CraftLasers* LasersInit(CraftLasers* lasers, Craft* craft) {
    lasers->mCraft = craft;
    lasers->mSound = kNoSound;
    return lasers;
}

CraftLasers* LasersDelete(CraftLasers* lasers, s16 kind) {
    if (lasers) {
        if (lasers->mSound != kNoSound) sndFXKeyOff(lasers->mSound);
        if (kind > 0) MemDelete(lasers);
    }
    return lasers;
}

static inline void StopCharge(CraftLasers* lasers) {
    lasers->x14_ = 0.0f;
    sndFXKeyOff(lasers->mSound);
    lasers->mSound = kNoSound;
}

void LasersReset(CraftLasers* lasers, u8 link) {
    lasers->mFiring = false;
    lasers->x1d_ = false;
    lasers->x1e_ = link;
    StopCharge(lasers);
    lasers->mPause.Set(lasers->mCraft->GetData()->GetLaserPause());
    lasers->mWait.Set(lasers->mCraft->GetData()->GetLaserWait());
}

static inline f32 Max(f32 a, f32 b, f32 c) { return a > b ? (a > c ? a : c) : (b > c ? b : c); }

// The button, or one of two axes: some layouts fire with the L and R buttons.
static inline f32 Trigger(const CraftInput* input) {
    return Max(input->Button(input->mMasks[kButtonLasers]), input->Axis(input->x114_[6]), input->Axis(input->x114_[7]));
}

s32 LasersTrigger(CraftLasers* lasers, const CraftInput* input, f32 dt) {
    if (!lasers->x1d_) {
        if (lasers->mFiring) {
            if (Trigger(input)) {
                if (lasers->mPause.mLeft <= 0.0f) {
                    lasers->mPause.Start();
                    gStats.x6c_ = kShotPair;
                    return kShotPair;
                }
                lasers->mPause.mLeft -= dt;
            } else {
                lasers->mFiring = false;
                lasers->x14_ = 0.0f;
                lasers->mSound = kNoSound;
            }
            return kShotNone;
        }
        if (lasers->mWait.mLeft <= 0.0f) {
            if (Trigger(input)) {
                lasers->mWait.Start();
                lasers->mPause.mLeft = 1.2f * lasers->mPause.mTime;
                lasers->mFiring = true;
                const s32 shot = lasers->x14_ < 1.0f ? kShotFirst : kShotCharged;
                StopCharge(lasers);
                gStats.x6c_ = shot;
                return shot;
            }
        } else {
            lasers->mWait.mLeft -= dt;
            goto done;
        }
    } else {
        lasers->mFiring = false;
        lasers->mWait.Start();
    }
    lasers->x14_ = FMin(lasers->x14_ + 0.5f * dt, 1.0f);
    if (lasers->mSound == kNoSound && lasers->x14_ >= 0.01f) lasers->mSound = lasers->mCraft->mHealth.x80_();
done:
    return kShotNone;
}

u32 LasersBolt(const CraftLasers* lasers, u8 strong) { return lasers->mCraft->mData->mBolts[strong][lasers->x1e_ != 0]; }

// The missiles, torpedoes and bombs.
enum { kUpgradeBolts = 4, kUpgradeTargeting = 6 };      // guesses

static inline u8 PilotLevel(u8 upgrade) { return UpgradeLevel(&gProgress, gProgress.mPilot, upgrade); }

static inline void SetCount(CraftMissiles* missiles, u32 count) {
    missiles->mCount = count;
    missiles->mMax = count;
}

static inline void LoadTargeting(CraftMissiles* missiles, u8 level, u32 r5) {
    MissileLockLoad(&missiles->mTargeting, level != 0, r5);
}

static inline void ResetTargeting(CraftMissiles* missiles, u8 level, u32 r5) {
    MissileLockReset(&missiles->mTargeting, level != 0, r5);
}

void MissilesLoad(CraftMissiles* missiles, Craft* craft, u32 slot) {
    missiles->mSlot = slot;
    SetCount(missiles, craft->mData->GetMissileCount(slot));
    LoadTargeting(missiles, PilotLevel(kUpgradeTargeting), craft->GetData()->X170());
    SightLoad(&missiles->mSight);
}

void MissilesDrop(CraftMissiles* missiles, Craft* craft) {
    craft->mHealth.HoldEnd(false);
    MissileLockDrop(&missiles->mTargeting);
    SightDrop(&missiles->mSight);
}

void MissilesDisable(CraftMissiles* missiles, Craft* craft) {
    craft->mHealth.HoldEnd(false);
    if (missiles->mAiming) {
        craft->mHealth.x44_();
        missiles->mAiming = false;
    }
    missiles->mLocked = true;
}

static inline void Reset(CraftMissiles* missiles, Craft* craft) {
    missiles->mPressed = false;
    missiles->mHeldTime = 0.0f;
    missiles->mHeld = false;
    missiles->x518_ = 0.0f;
    missiles->x40c_ = fn_7FCD84A4(true);
    missiles->x40d_ = false;
    missiles->mAiming = false;
    ResetTargeting(missiles, PilotLevel(kUpgradeTargeting), craft->GetData()->X170());
    SightReset(&missiles->mSight);
}

void MissilesEnable(CraftMissiles* missiles, Craft* craft) {
    MissilesReset(missiles, craft);
    missiles->mLocked = false;
}

void MissilesReset(CraftMissiles* missiles, Craft* craft) { Reset(missiles, craft); }

const f32 kReloadTime = 4.5f;

void WeaponInit(CraftMissiles* missiles, Craft* craft, u32 slot) {
    missiles->mSlot = slot;
    craft->mHealth.HoldEnd(false);
    missiles->mReload = kReloadTime;
    missiles->mQueued = 0;
    missiles->mQueueWait = 0.0f;
    missiles->mCanHold = false;
    SetCount(missiles, craft->mData->GetMissileCount(slot));
    Reset(missiles, craft);
    missiles->mLocked = false;
}

s32 WeaponTrigger(CraftMissiles* missiles, const CraftInput* input) {
    missiles->x518_ = 0.0f;
    if (missiles->mLocked) {
        missiles->mHeldTime = 0.0f;
        missiles->mHeld = false;
        PlayerWeapons()->HoldEnd(false);
    }
    if (input->Button(input->mMasks[kButtonMissiles])) {
        missiles->mHeldTime += gObjectDelta;
        if (!missiles->mHeld) {
            if (missiles->mCanHold && missiles->mHeldTime >= 0.3f) {
                missiles->mHeld = true;
                PlayerWeapons()->HoldStart();
            }
        } else {
            missiles->x518_ = missiles->mHeldTime - 0.3f;
            PlayerWeapons()->Hold(missiles->x518_);
        }
        missiles->mPressed = true;
    } else if (missiles->mPressed) {
        missiles->x518_ = missiles->mHeldTime - 0.3f;
        missiles->mPressed = false;
        missiles->mHeldTime = 0.0f;
        if (!missiles->mHeld) return missiles->mLocked ? kTriggerNone : kTriggerPressed;
        missiles->mHeld = false;
        const bool fired = 1.0f == PlayerWeapons()->GetHealth();
        PlayerWeapons()->HoldEnd(fired);
        return fired ? kTriggerHeld : kTriggerNone;
    }
    return kTriggerNone;
}

// For a gun in the missiles' place.
static s32 GunTrigger(CraftMissiles* missiles, const CraftInput* input) {
    missiles->x518_ = 0.0f;
    if (missiles->mLocked) {
        missiles->mHeldTime = 0.0f;
        missiles->mPressed = false;
    } else if (input->Button(input->mMasks[kButtonMissiles])) {
        if (!missiles->mPressed) {
            missiles->mPressed = true;
            if (missiles->mHeldTime > 0.1f) {
                missiles->mHeldTime = 0.0f;
                return 1;
            }
            missiles->mHeldTime = 0.0f;
            return 0;
        }
        missiles->mHeldTime += gObjectDelta;
        if (missiles->mHeldTime >= 0.2f) {
            missiles->mHeldTime = 0.0f;
            return 3;
        }
    } else {
        missiles->mPressed = false;
        missiles->mHeldTime += gObjectDelta;
    }
    return 0;
}

void MissilesSetSlot(CraftMissiles* missiles, u32 slot) { missiles->mSlot = slot; }
s32 MissilesSlot(CraftMissiles* missiles) { return missiles->mSlot; }

void MissilesUnlock(CraftMissiles* missiles) {
    MissileLockDisable(&missiles->mTargeting);
    missiles->mSight.mLocked = true;
}

void MissilesLock(CraftMissiles* missiles) {
    MissileLockEnable(&missiles->mTargeting);
    missiles->mSight.mLocked = false;
}

bool MissilesTargets(CraftMissiles* missiles, u32* targets, u32* count) {
    return ComputerTargets(&missiles->mTargeting, targets, count);
}

void MissilesForgetTargets(CraftMissiles* missiles) { ComputerForget(&missiles->mTargeting); }

void MissilesDraw(CraftMissiles* missiles, u8 pass, bool turret, f32 x, f32 y) {
    MissileLockDraw(&missiles->mTargeting, pass);
    SightDraw(&missiles->mSight, turret, x, y);
}

static inline bool IsNsf(CraftClass type) {
    if (type == kCraftNsf) return true;
    return false;
}

// False if there is none left.
static inline bool TakeOne(CraftMissiles* missiles) {
    if (missiles->mCount == CraftMissiles::kEndless) return true;
    if (missiles->mCount == 0) return false;
    missiles->mCount--;
    return true;
}

static inline void CountShot() {
    gStats.mShots[1]++;
    gStats.x44_ = gGame.mFrame;
}

static inline void PlayEmpty() { fn_7FD5123C(0x1BD, 0x40); }

s32 MissilesFireAtOne(CraftMissiles* missiles, Craft* craft) {
    s32 result = kTriggerNone;
    MissileTarget target;
    missiles->x518_ = 0.0f;
    f32* hold;
    if (missiles->mCanHold)
        hold = &missiles->x518_;
    else
        hold = nullptr;
    switch (MissileLockUpdate(&missiles->mTargeting, &target, 1, craft->GetInput(), &craft->mPlace, 0x29,
                        hold, gObjectDelta, craft->GetData()->X15c())) {
    case 1:
        if (TakeOne(missiles)) {
            Placement muzzle;
            MissileOrder order;
            fn_7FC68F4C(missiles->mSlot, &order);
            order.mTarget = target;
            missiles->Muzzle(&muzzle, craft, false);
            if (target.mObject != kNoTarget)
                HomingTorpedoFire(&muzzle, craft->mData->GetMissileSpeed(missiles->mSlot),
                                  craft->GetMissileDamage(missiles->mSlot), craft->GetId(), &order,
                                  IsNsf(craft->GetClass()));
            else
                TorpedoFire(&muzzle, craft->mData->GetMissileSpeed(missiles->mSlot),
                            craft->GetMissileDamage(missiles->mSlot), craft->GetId(), IsNsf(craft->GetClass()));
            CountShot();
            gStats.x08_++;
            missiles->PlaySound(&muzzle);
            result = kTriggerPressed;
        } else {
            PlayEmpty();
        }
        break;
    case 2:
        result = kTriggerHeld;
        break;
    }
    return result;
}

void MissilesNoSound(CraftMissiles*, const Placement*) {}
u32 MissilesNoMuzzle(CraftMissiles*, Placement*, Craft*, bool) { return 0; }

// Whether the targeting computer or the turret came on or went off, a guess.
void MissilesUpdate(CraftMissiles* missiles, Craft* craft) {
    if (missiles->x40c_ != fn_7FCD84A4(true)) {
        if (!missiles->x40c_) {
            craft->mHealth.x48_(false);
            ComputerStart(&missiles->mTargeting);
            missiles->x40c_ = true;
        } else {
            craft->mHealth.x44_();
            ComputerStop(&missiles->mTargeting);
            missiles->x40c_ = false;
        }
    }
    if (missiles->x40d_ != fn_7FCD84E0()) {
        if (!missiles->x40d_) {
            craft->mHealth.x48_(false);
            SightStart(&missiles->mSight);
            missiles->x40d_ = true;
        } else {
            craft->mHealth.x44_();
            SightStop(&missiles->mSight);
            missiles->x40d_ = false;
        }
    }
    ComputerUpdate(&missiles->mTargeting);
}

s32 WeaponUpdate(CraftMissiles* missiles, Craft* craft) {
    s32 result = WeaponTrigger(missiles, craft->GetInput());
    switch (result) {
    case kTriggerPressed:
        if (TakeOne(missiles)) {
            Placement muzzle;
            missiles->Muzzle(&muzzle, craft, false);
            TorpedoFire(&muzzle, craft->mData->GetMissileSpeed(missiles->mSlot),
                        craft->GetMissileDamage(missiles->mSlot), craft->GetId(), IsNsf(craft->GetClass()));
            CountShot();
            gStats.x08_++;
            missiles->PlaySound(&muzzle);
        } else {
            PlayEmpty();
            result = kTriggerNone;
        }
        break;
    }
    return result;
}

const f32 kPairWait = 0.25f;

static inline void CountWait(CraftMissiles* missiles) {
    missiles->mQueueWait -= gObjectDelta;
    if (missiles->mQueueWait < 0.0f) missiles->mQueueWait = 0.0f;
}

s32 MissilesFirePairs(CraftMissiles* missiles, Craft* craft) {
    u32 i;
    s32 result = WeaponTrigger(missiles, craft->GetInput());
    switch (result) {
    case kTriggerPressed:
        missiles->mQueued += 4;
        missiles->mQueueWait = 0.0f;
        break;
    }
    if (missiles->mQueued > 0) {
        if (missiles->mQueueWait <= 0.0f) {
            missiles->mQueued -= 2;
            if (missiles->mQueued < 0) missiles->mQueued = 0;
            missiles->mQueueWait = kPairWait;
            for (i = 0; i < 2; i++) {
                if (TakeOne(missiles)) {
                    Placement muzzle;
                    missiles->Muzzle(&muzzle, craft, false);
                    MissileFire(&muzzle, craft->mData->GetMissileSpeed(missiles->mSlot),
                                craft->GetMissileDamage(missiles->mSlot), craft->GetId());
                    CountShot();
                    missiles->PlaySound(&muzzle);
                } else {
                    PlayEmpty();
                    missiles->mQueued = 0;
                    result = kTriggerNone;
                    break;
                }
            }
        } else {
            CountWait(missiles);
        }
    }
    return result;
}

s32 MissilesFireBomb(CraftMissiles* missiles, Craft* craft) {
    s32 result = WeaponTrigger(missiles, craft->GetInput());
    switch (result) {
    case kTriggerPressed:
        if (TakeOne(missiles)) {
            Placement muzzle;
            missiles->Muzzle(&muzzle, craft, false);
            ClusterFire(&muzzle, craft->mData->GetMissileSpeed(missiles->mSlot),
                        craft->GetMissileDamage(missiles->mSlot), craft->GetId());
            CountShot();
            missiles->PlaySound(&muzzle);
        } else {
            PlayEmpty();
            result = kTriggerNone;
        }
        break;
    }
    return result;
}

s32 MissilesFireAtFour(CraftMissiles* missiles, Craft* craft) {
    s32 i;
    s32 result = kTriggerNone;
    Placement muzzle;
    MissileOrder order;
    MissileTarget targets[4];
    switch (MissileLockUpdate(&missiles->mTargeting, targets, 4, craft->GetInput(), &craft->mPlace, 0x29, nullptr, gObjectDelta,
                        craft->GetData()->X15c())) {
    case 1:
        for (i = 0; i < 4 && missiles->mQueued < CraftMissiles::kMaxQueued; i++)
            missiles->mQueue[missiles->mQueued++] = targets[i];
        missiles->mQueueWait = 0.0f;
        break;
    case 2:
        result = kTriggerHeld;
        break;
    }
    if (missiles->mQueued > 0) {
        if (missiles->mQueueWait <= 0.0f) {
            fn_7FC68F4C(missiles->mSlot, &order);
            for (i = 0; i < 2; i++) {
                if (TakeOne(missiles)) {
                    if (missiles->mQueue[i].mObject == kNoTarget) {
                        missiles->Muzzle(&muzzle, craft, false);
                        MissileFire(&muzzle, craft->mData->GetMissileSpeed(missiles->mSlot),
                                    craft->GetMissileDamage(missiles->mSlot), craft->GetId());
                    } else {
                        order.mTarget = missiles->mQueue[i];
                        missiles->Muzzle(&muzzle, craft, false);
                        HomingMissileFire(&muzzle, craft->mData->GetMissileSpeed(missiles->mSlot),
                                          craft->GetMissileDamage(missiles->mSlot), craft->GetId(), &order);
                    }
                    CountShot();
                    missiles->PlaySound(&muzzle);
                } else {
                    PlayEmpty();
                    missiles->mQueued = 0;
                    result = kTriggerNone;
                    break;
                }
            }
            if (missiles->mQueued >= 2) {
                for (i = 2; i < missiles->mQueued; i++) missiles->mQueue[i - 2] = missiles->mQueue[i];
                missiles->mQueued -= 2;
                missiles->mQueueWait = kPairWait;
            } else {
                missiles->mQueued = 0;
            }
        } else {
            CountWait(missiles);
        }
    }
    return result;
}

s32 MissilesFireMine(CraftMissiles* missiles, Craft* craft) {
    s32 result = WeaponTrigger(missiles, craft->GetInput());
    switch (result) {
    case kTriggerPressed:
        if (TakeOne(missiles)) {
            Placement muzzle;
            MissileOrder order;
            fn_7FC68F4C(missiles->mSlot, &order);
            order.mTarget.mObject = kNoTarget;
            switch (craft->mClass) {
            case kCraftTie:
            case kCraftVader:
                if (IsVaderMission()) {
                    order.mKind = 0x2A;
                    break;
                }
            default:
                order.mKind = 9;
                break;
            }
            missiles->Muzzle(&muzzle, craft, false);
            HomingClusterFire(&muzzle, craft->mData->GetMissileSpeed(missiles->mSlot),
                              craft->GetMissileDamage(missiles->mSlot), craft->GetId(), &order);
            CountShot();
            missiles->PlaySound(&muzzle);
        } else {
            PlayEmpty();
            result = kTriggerNone;
        }
        break;
    }
    return result;
}

// The place a turret's missile leaves from, turned the way the sight is.
static inline void TurretMuzzle(CraftMissiles* missiles, Craft* craft, Placement* muzzle) {
    Vec4 turn, turnY;
    f32 pitch, yaw;
    missiles->Muzzle(muzzle, craft, true);
    SightAngles(&missiles->mSight, &pitch, &yaw);
    fn_7FC8EAD4(&turn, reinterpret_cast<const Vec3*>(craft->mPlace.mAxes[0]), -80.0f + pitch);
    fn_7FC8EAD4(&turnY, reinterpret_cast<const Vec3*>(craft->mPlace.mAxes[2]), yaw);
    fn_7FC8EE7C(&turn, &turnY, &turn);
    fn_7FC8E9E0(reinterpret_cast<Vec3*>(muzzle->mAxes[2]), reinterpret_cast<const Vec3*>(muzzle->mAxes[2]), &turn);
    fn_7FC8E9E0(reinterpret_cast<Vec3*>(muzzle->mAxes[0]), reinterpret_cast<const Vec3*>(muzzle->mAxes[0]), &turn);
    fn_7FC8E9E0(reinterpret_cast<Vec3*>(muzzle->mAxes[1]), reinterpret_cast<const Vec3*>(muzzle->mAxes[1]), &turn);
}

static inline void SetSight(CraftMissiles* missiles, Craft* craft, Placement* muzzle) {
    const f32 speed = craft->GetData()->GetMissileSpeed(missiles->mSlot);
    TurretMuzzle(missiles, craft, muzzle);
    missiles->mSight.mMuzzle = *muzzle;
    missiles->mSight.mSpeed = speed;
}

// The cockpit's model goes away while the player looks through the sight.
static inline void HideCockpit() {
    if (gCraftManager.GetCraft()->GetCockpit()) gCraftManager.GetCraft()->GetCockpit()->mFlags |= 1;
}

static inline void ShowCockpit() {
    if (gCraftManager.GetCraft()->GetCockpit()) gCraftManager.GetCraft()->GetCockpit()->mFlags &= ~1;
}

static inline s32 Slot(const CraftMissiles* missiles) { return missiles->mSlot; }

s32 MissilesTurret(CraftMissiles* missiles, Craft* craft) {
    Placement muzzle;
    s32 result = WeaponTrigger(missiles, craft->GetInput());
    switch (result) {
    case kTriggerPressed:
        if (missiles->mAiming) {
            if (TakeOne(missiles)) {
                missiles->mReload = kReloadTime;
                const bool better = Slot(missiles) == 1 || Slot(missiles) == 3;
                const u32 owner = craft->GetId();
                const f32 radius = craft->GetData()->GetBombRadius(missiles->mSlot);
                const u32 damage = craft->GetMissileDamage(missiles->mSlot);
                const f32 speed = craft->GetData()->GetMissileSpeed(missiles->mSlot);
                const f32 size = craft->GetData()->GetBombSize();
                TurretMuzzle(missiles, craft, &muzzle);
                const Placement* const at = &muzzle;
                BombDrop(at, 1, size, speed, damage, radius, owner, true, better);
                CountShot();
                missiles->PlaySound(at);
                if (missiles->mCount == 0) TurretStop(missiles);
            }
        } else {
            if (missiles->mCount != 0) {
                missiles->mAiming = true;
                missiles->mAimInCockpit = lbl_80095DC8->InCockpit();
                missiles->x016_ = gCraftManager.GetCraft()->x708_;
                craft->mHealth.x48_(false);
                SetSight(missiles, craft, &muzzle);
                if (missiles->mSight.mHidden) missiles->mSight.mHidden--;
                if (!lbl_80095DC8->InCockpit()) {
                    CameraPauseView(GetCraftCamera());
                } else {
                    fn_7FCD812C(true);
                    HideCockpit();
                }
            } else {
                PlayEmpty();
            }
            result = kTriggerNone;
        }
        break;
    default:
        if (missiles->mHeld) TurretStop(missiles);
        break;
    }

    if (missiles->mAiming) {
        SetSight(missiles, craft, &muzzle);
        if (!missiles->mAimInCockpit && lbl_80095DC8->InCockpit()) {
            missiles->mAimInCockpit = true;
            fn_7FCD812C(true);
            HideCockpit();
        } else if (missiles->mAimInCockpit && !lbl_80095DC8->InCockpit()) {
            missiles->mAimInCockpit = false;
            fn_7FCD8304(false, false);
            ShowCockpit();
            CameraPauseView(GetCraftCamera());
        }
    } else if (fn_7FCD84E0()) {
        fn_7FCD8304(lbl_80095DC8->InCockpit(), missiles->X016());
        ShowCockpit();
    }

    SightUpdate(&missiles->mSight, gObjectDelta);
    missiles->mReload -= gObjectDelta;
    if (missiles->mReload <= 0.0f) {
        if (missiles->mCount != CraftMissiles::kEndless && missiles->mCount < missiles->mMax) missiles->mCount++;
        missiles->mReload = kReloadTime;
    }
    return result;
}

void TurretStop(CraftMissiles* missiles) {
    if (!missiles->mAiming) return;
    missiles->mAiming = false;
    PlayerWeapons()->x44_();
    missiles->mSight.mHidden++;
    if (!lbl_80095DC8->InCockpit()) {
        CameraPauseViewEnd(GetCraftCamera(), false);
    } else {
        fn_7FCD8304(lbl_80095DC8->InCockpit(), missiles->X016());
        ShowCockpit();
    }
}

s32 MissilesFireGun(CraftMissiles* missiles, Craft* craft) {
    u32 kind;
    const s32 result = GunTrigger(missiles, craft->GetInput());
    switch (result) {
    case 1:
    case 3: {
        Placement muzzle;
        const f32 length = craft->GetData()->GetBoltLength();
        const f32 width = craft->GetData()->GetBoltWidth();
        const f32 time = craft->GetData()->GetBoltTime();
        const f32 flashTime = 0.09f * craft->GetData()->GetBoltWidth();
        const f32 flashSize = 0.95f * craft->GetData()->GetBoltLength();
        const f32 x134 = craft->GetData()->X134();
        const f32 x138 = craft->GetData()->X138();
        const u8 level = PilotLevel(kUpgradeBolts);
        kind = craft->GetData()->GetBolt(0, level != 0);
        const u32 bone = missiles->Muzzle(&muzzle, craft, false);
        MuzzleFlash(GetCraftCamera()->InCockpit() ? craft->GetCockpit()->GetId() : craft->GetId(), bone, 0, flashSize, flashTime, 0.26f * -flashTime);
        fn_7FC6D310(&muzzle, &craft->mPlace, 0x29, 2000.0f, 0.998f, 0.017453292f);      // towards what is ahead
        BoltFire(&muzzle, 0, kind, GetCraftCamera()->InCockpit() ? craft->GetCockpit()->GetId() : craft->GetId(), 1, length, width, time,
                 craft->mPlace.x3c_, 0.0f, x134, x138);
        fn_7FD512F8(GetCraftCamera()->InCockpit() ? 0x65 : 0x64, &muzzle, 0);
        ShotFlashAdd(0, &muzzle.mPos, 0xFF, 3.0f, 8.0f);
        break;
    }
    }
    return result;
}
