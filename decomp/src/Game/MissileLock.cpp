#include "Game/MissileLock.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"
#include "Engine/Turn.hpp"
#include "Engine/Vec.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/HudSpriteInit.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Targeting.hpp"
#include "Game/TargetingComputer.hpp"
#include "Sdk/GX.hpp"

// The pictures in MissileTargeting::mSprites. The first five go around a target.
enum { kSpriteMiddle = 1, kSpriteNear = 5, kSpriteFar = 6 };

// What TargetDraw leaves out
enum { kNoMiddle = 1, kNoArrows = 2 };

extern const char* const lbl_7FDC8980[MissileTargeting::kNumSprites];       // "hud_lckarw_b", _c, _l, _r, _t, "hud_lock_l", _s
extern const HudColor lbl_800982DC[2];      // the cross without and with something to lock on to

// Of the marks: [0] for a target that is locked on to, [1] for one that isn't yet.
HudColor lbl_800939E0[2] = {{255, 0, 0, 255}, {0, 255, 0, 255}};
HudColor lbl_800939E8[2] = {{255, 0, 0, 255}, {0, 255, 0, 255}};            // while the targeting computer is on
HudColor lbl_800939F0[2] = {{255, 255, 255, 255}, {255, 200, 0, 255}};      // what it looks at or has noted

void MissileLockLoad(MissileTargeting* targeting, bool better, u32 maxLocks) {
    for (u32 i = 0; i < MissileTargeting::kNumSprites; i++) {
        HudSpriteInit(&targeting->mSprites[i], fn_7FD5A8A4(lbl_7FDC8980[i], nullptr), true, 0);
        targeting->mSprites[i].mFlags |= HudSprite::kKeepPixels;
    }
    MissileLockReset(targeting, better, maxLocks);
}

void MissileLockDrop(MissileTargeting* targeting) {
    for (u32 i = 0; i < MissileTargeting::kNumSprites; i++) HudSpriteDrop(&targeting->mSprites[i]);
}

void MissileLockReset(MissileTargeting* targeting, bool better, u32 maxLocks) {
    targeting->mBetter = better;
    targeting->mComputer = false;
    targeting->mLocked = true;
    targeting->mHidden = true;
    MissileLockDisable(targeting);
    targeting->mHeld = false;
    targeting->mHeldTime = 0.0f;
    targeting->mFade = 1.0f;
    targeting->mCrossFade = 0.0f;
    targeting->mMaxLocks = maxLocks;
}

void MissileLockDisable(MissileTargeting* targeting) {
    if (targeting->mLocked) {
        targeting->mLocked = false;
        targeting->mNumLocks = 0;
        targeting->mLooking = false;
        targeting->mHidReticle = false;
        targeting->mLastFound.mObject = kNoTarget;
        targeting->mLastWanted.mObject = kNoTarget;
        targeting->mWanted.mObject = kNoTarget;
        targeting->mFoundTime = 0.0f;
        targeting->mCharging = false;
    }
    MissileLockShow(targeting);
}

void MissileLockEnable(MissileTargeting* targeting) {
    if (!targeting->mLocked) targeting->mLocked = true;
    MissileLockHide(targeting);
    if (targeting->mHidReticle) PlayerWeapons()->x44_();
}

void MissileLockShow(MissileTargeting* targeting) {
    if (targeting->mHidden) targeting->mHidden = false;
}

void MissileLockHide(MissileTargeting* targeting) {
    if (!targeting->mHidden) targeting->mHidden = true;
}

const Vec3 kCorner = {1.0f, 1.0f, 0.0f};                                        // up and to the right
const Vec3 kArrows[4] = {{0.0f, -1.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
const u32 kArrowSprites[4] = {4, 2, 0, 3};

bool TargetDraw(MissileTargeting* targeting, const MissileTarget* target, bool locked, const HudColor* colors, u8 alpha, u32 without) {
    bool shown = false;
    if (target->mObject != kNoTarget) {
        WObject* object = ObjectById(target->mObject);
        if (object) {
            Vec3 seen, point;
            Vec4 middle;
            ObjectSphere sphere;
            Vec3 corner, opposite;
            Vec4 high, low;
            const Vec3* at;
            f32 byY, byX, x, reach, y, tipX, radius;
            if (object->mTable->FindSphere(object, &sphere)) {
                radius = sphere.mRadius;
                at = &sphere.mCenter;
            } else {
                at = &object->mPlace.mPos;
                radius = 3.0f;
            }
            if (target->mPoint != -1 && object->mTable->GetPoint(object, target->mPoint, &point)) at = &point;
            fn_7FC8F9F0(&seen, &gObjectCamera->mWorld, at);
            if (-seen.z >= gObjectCamera->mNear) {
                VecAddScaled(&corner, &seen, &kCorner, 1.1f * radius);
                VecSubScaled(&opposite, &seen, &kCorner, 1.1f * radius);
                MtxMulPoint(&high, &gObjectCamera->xa4_, &corner);
                MtxMulPoint(&low, &gObjectCamera->xa4_, &opposite);
                if ((FAbs(high.x) <= high.w || FAbs(low.x) <= low.w) && (FAbs(high.y) <= high.w || FAbs(low.y) <= low.w)) {
                    middle.x = 0.5f * (high.x + low.x);
                    middle.y = 0.5f * (high.y + low.y);
                    middle.w = 0.5f * (high.w + low.w);
                    x = middle.x / middle.w;
                    y = middle.y / middle.w;
                    if (!(without & kNoMiddle)) {
                        fn_7FC6929C(&targeting->mSprites[kSpriteMiddle]);
                        if (locked)
                            targeting->mSprites[kSpriteMiddle].SetColor(colors[0].r, colors[0].g, colors[0].b, u32(alpha * 110) >> 8);
                        else
                            targeting->mSprites[kSpriteMiddle].SetColor(colors[1].r, colors[1].g, colors[1].b, u32(alpha * 110) >> 8);
                        fn_7FC694A8(&targeting->mSprites[kSpriteMiddle], true, x, y, 1.0f, 1.0f);
                    }
                    if (locked && !(without & kNoArrows)) {
                        // The arrows keep some distance to the middle.
                        reach = 1.05f * radius;
                        for (u32 i = 0; i < 4; i++) {
                            Vec3 tip;
                            VecAddScaled(&tip, &seen, &kArrows[i], reach);
                            MtxMulPoint(&middle, &gObjectCamera->xa4_, &tip);
                            tipX = middle.x / middle.w;
                            f32 tipY = middle.y / middle.w;
                            byX = tipX - x;
                            byY = tipY - y;
                            const f32 length = fn_7FC8E954(byX * byX + byY * byY);
                            if (length < 0.06f) {
                                const f32 more = 0.06f / length;
                                tipX = x + more * byX;
                                tipY = y + more * byY;
                            }
                            fn_7FC6929C(&targeting->mSprites[kArrowSprites[i]]);
                            targeting->mSprites[kArrowSprites[i]].SetColor(colors->r, colors->g, colors->b, u32(alpha * 110) >> 8);
                            fn_7FC694A8(&targeting->mSprites[kArrowSprites[i]], true, tipX, tipY, 1.0f, 1.0f);
                        }
                    }
                    shown = true;
                }
            }
        }
    }
    return shown;
}

static inline void Mix(HudColor* out, const HudColor* a, const HudColor* b, f32 part) {
    out->r = u8(a->r + part * (f32(b->r) - f32(a->r)));
    out->g = u8(a->g + part * (f32(b->g) - f32(a->g)));
    out->b = u8(a->b + part * (f32(b->b) - f32(a->b)));
    out->a = u8(a->a + part * (f32(b->a) - f32(a->a)));
}

void MissileLockDraw(MissileTargeting* targeting, u8 computer) {
    if (targeting->mComputer != computer) return;
    if (targeting->mHidden && 0.0f == targeting->mFade) return;
    HudScreenStart();
    if (!targeting->mComputer) {
        if (targeting->mLooking || 0.0f != targeting->mCrossFade) {
            const u8 alpha = u8(255.0f * targeting->mFade * targeting->mCrossFade);
            Vec3 nearSpot, farSpot;
            Vec4 spot;
            f32 x[2], y[2];
            VecAddScaled(&farSpot, &gCraftManager.GetCraft()->mPlace.mPos, &gCraftManager.GetCraft()->mPlace.mAxis.z, 180.0f);
            VecAddScaled(&nearSpot, &gCraftManager.GetCraft()->mPlace.mPos, &gCraftManager.GetCraft()->mPlace.mAxis.z, 70.0f);
            fn_7FC8F9F0(&nearSpot, &gObjectCamera->mWorld, &nearSpot);
            fn_7FC8F9F0(&farSpot, &gObjectCamera->mWorld, &farSpot);
            MtxMulPoint(&spot, &gObjectCamera->xa4_, &nearSpot);
            x[0] = spot.x / spot.w;
            y[0] = spot.y / spot.w;
            MtxMulPoint(&spot, &gObjectCamera->xa4_, &farSpot);
            x[1] = spot.x / spot.w;
            y[1] = spot.y / spot.w;
            if (!InCockpit()) {
                fn_7FC6929C(&targeting->mSprites[kSpriteNear]);
                targeting->mSprites[kSpriteNear].SetColor(255, 255, 0, u32(alpha * 110) >> 8);
                fn_7FC694A8(&targeting->mSprites[kSpriteNear], true, x[0], y[0], 1.0f, 1.0f);
            }
            fn_7FC6929C(&targeting->mSprites[kSpriteFar]);
            targeting->mSprites[kSpriteFar].SetColor(255, 255, 0, u32(alpha * 110) >> 8);
            fn_7FC694A8(&targeting->mSprites[kSpriteFar], true, x[1], y[1], 1.0f, 1.0f);
        }
    } else {
        HudColor color;
        const u8 alpha = u8(255.0f * targeting->mFade);
        Mix(&color, &lbl_800982DC[0], &lbl_800982DC[1], targeting->mLooking ? targeting->mCrossFade : 0.0f);
        fn_7FC6929C(&targeting->mSprites[kSpriteFar]);
        targeting->mSprites[kSpriteFar].SetColor(color.r, color.g, color.b, u32(alpha * 110) >> 8);
        fn_7FC694A8(&targeting->mSprites[kSpriteFar], true, targeting->mSpotX, targeting->mSpotY, 1.0f, 1.0f);
    }

    u32 i, j;
    if (!targeting->mComputer) {
        if (targeting->mWanted.mObject != kNoTarget)
            TargetDraw(targeting, &targeting->mWanted, false, lbl_800939E0, u8(255.0f * targeting->mFade), 0);
        for (i = 0; i < targeting->mNumLocks; i++)
            targeting->mLocks[i].mStays =
                TargetDraw(targeting, &targeting->mLocks[i].mTarget, true, lbl_800939E0, u8(255.0f * targeting->mFade), 0);
        return;
    }

    // Where a target has marks of both kinds they take turns.
    u32 without;
    for (j = 0; j < targeting->mNumSeen; j++) {
        if (targeting->mWanted == targeting->mSeen[j].mTarget) break;
    }
    if (j != targeting->mNumSeen || targeting->mLookingAt == targeting->mWanted)
        without = targeting->mBlink ? kNoArrows : kNoMiddle;
    else
        without = 0;
    TargetDraw(targeting, &targeting->mWanted, false, lbl_800939E8, u8(255.0f * targeting->mFade), without);

    for (i = 0; i < targeting->mNumLocks; i++) {
        for (j = 0; j < targeting->mNumSeen; j++) {
            if (targeting->mLocks[i].mTarget == targeting->mSeen[j].mTarget) break;
        }
        if (j != targeting->mNumSeen || targeting->mLookingAt == targeting->mLocks[i].mTarget) {
            if (targeting->mBlink)
                without = kNoArrows;
            else
                without = kNoMiddle;
        } else {
            without = 0;
        }
        targeting->mLocks[i].mStays =
            TargetDraw(targeting, &targeting->mLocks[i].mTarget, true, lbl_800939E8, u8(255.0f * targeting->mFade), without);
    }

    for (j = 0; j < targeting->mNumLocks; j++) {
        if (targeting->mLocks[j].mTarget == targeting->mLookingAt) break;
    }
    if (j == targeting->mNumLocks && targeting->mLookingAt != targeting->mWanted) {
        without = 0;
    } else {
        if (targeting->mBlink)
            without = kNoMiddle;
        else
            without = kNoArrows;
    }
    TargetDraw(targeting, &targeting->mLookingAt, false, lbl_800939F0, u8(255.0f * targeting->mFade), without);

    for (i = 0; i < targeting->mNumSeen; i++) {
        for (j = 0; j < targeting->mNumLocks; j++) {
            if (targeting->mLocks[j].mTarget == targeting->mSeen[i].mTarget) break;
        }
        // The game's own mistake: it asks about the lock of the same number, not about the noted target.
        if (j != targeting->mNumLocks || targeting->mLocks[i].mTarget == targeting->mLookingAt) {
            if (targeting->mBlink)
                without = kNoMiddle;
            else
                without = kNoArrows;
        } else {
            without = 0;
        }
        TargetDraw(targeting, &targeting->mSeen[i].mTarget, true, lbl_800939F0, u8(255.0f * targeting->mFade), without);
    }
}

static inline void ReticleBack(MissileTargeting* targeting) {
    if (targeting->mHidReticle) {
        PlayerWeapons()->x44_();
        targeting->mHidReticle = false;
    }
}

s32 MissileLockUpdate(MissileTargeting* targeting, MissileTarget* out, s32 count, const CraftInput* input, const Placement* from,
                      u32 kind, f32* hold, f32 dt, f32 reach) {
    u32 i, n;
    if (targeting->mLooking) {
        if (targeting->mLookTime > 0.25f && !targeting->mHidReticle) {
            PlayerWeapons()->x48_(false);
            targeting->mHidReticle = true;
        }
        ObjectSearch search;
        search.mHow = kSearchNearestFirst | kSearchCone;
        search.mWidth = 1.0f;
        search.mCosine = 0.996f;
        search.mNear = 114.5f;
        s32 kinds[2];
        kinds[0] = kind;
        kinds[1] = kNumObjectKinds;
        MissileTarget found;
        Vec3 dir;
        Placement place = !targeting->mComputer ? *from : targeting->mPlace;
        VecScale(&dir, &place.mAxis.z, 114.5f + reach);
        VecSubScaled(&place.mPos, &place.mPos, &place.mAxis.z, 114.5f);
        if (!TargetsFind(&found, 1, &place, &dir, &search, kinds)) {
            if (targeting->mWanted.mObject != kNoTarget) {
                if (IsTarget(targeting->mWanted.mObject)) {
                    targeting->mLostTime += dt;
                    if (targeting->mLostTime >= 1.0f) targeting->mWanted.mObject = kNoTarget;
                } else {
                    targeting->mWanted.mObject = kNoTarget;
                }
            }
        } else if (targeting->mWanted != found) {
            if ((targeting->mNumLocks < targeting->mMaxLocks && targeting->mComputer) || targeting->mNumLocks == 0) {
                for (i = 0; i < targeting->mNumLocks; i++) {
                    if (targeting->mLocks[i].mTarget == found) break;
                }
                if (i == targeting->mNumLocks) {
                    if (targeting->mLastFound != found)
                        targeting->mFoundTime = 0.0f;
                    else
                        targeting->mFoundTime += dt;
                    if (targeting->mFoundTime >= 0.4f) {
                        targeting->mWanted = found;
                        targeting->mFoundTime = 0.0f;
                    }
                }
            }
        } else {
            targeting->mLostTime = 0.0f;
        }
        targeting->mLastFound = found;

        if (targeting->mWanted.mObject != kNoTarget) {
            if (targeting->mLastWanted == targeting->mWanted) {
                targeting->mWantedTime += dt;
                if (targeting->mWantedTime >= 0.75f) {
                    if ((targeting->mNumLocks < targeting->mMaxLocks && targeting->mComputer) || targeting->mNumLocks == 0) {
                        targeting->mLocks[targeting->mNumLocks].mTarget = targeting->mWanted;
                        targeting->mLocks[targeting->mNumLocks].mStays = true;
                        targeting->mLocks[targeting->mNumLocks].mTime = 0.0f;
                        targeting->mNumLocks++;
                        targeting->mWanted.mObject = kNoTarget;
                    } else {
                        targeting->mWantedTime = 0.75f;
                    }
                }
            } else {
                targeting->mWantedTime = 0.0f;
            }
        }
        targeting->mLastWanted = targeting->mWanted;
        targeting->mLookTime += dt;

        // The locks on what is gone or out of sight make room.
        n = 0;
        for (i = 0; i < targeting->mNumLocks; i++) {
            if (IsTarget(targeting->mLocks[i].mTarget.mObject)) {
                if (targeting->mLocks[i].mStays) {
                    targeting->mLocks[i].mTime = 0.0f;
                } else {
                    targeting->mLocks[i].mTime -= dt;
                    if (targeting->mLocks[i].mTime <= 0.0f) continue;
                }
                targeting->mLocks[n++] = targeting->mLocks[i];
            }
        }
        targeting->mNumLocks = n;
    }

    targeting->mFade = fn_7FC690A0(!targeting->mHidden, targeting->mFade, 0.5f, dt, 1.0f);
    targeting->mCrossFade = fn_7FC690A0(targeting->mLooking && targeting->mLookTime > 0.25f, targeting->mCrossFade, 0.3f, dt, 1.0f);

    if (input->Button(input->mMasks[kButtonMissiles])) {
        targeting->mHeldTime += dt;
        if (!targeting->mHeld) {
            targeting->mHeld = true;
            if (!targeting->mLocked) {
                if (!targeting->mLooking) {
                    targeting->mLooking = true;
                    targeting->mLookTime = 0.0f;
                    targeting->mLastFound.mObject = kNoTarget;
                    targeting->mLastWanted.mObject = kNoTarget;
                    targeting->mWanted.mObject = kNoTarget;
                    targeting->mNumLocks = 0;
                    targeting->mWantedTime = 0.0f;
                    targeting->mFoundTime = 0.0f;
                    targeting->mLostTime = 0.0f;
                } else {
                    ReticleBack(targeting);
                    if (targeting->mNumLocks) {
                        for (i = 0, n = 0; i < count; i++) {
                            out[i] = targeting->mLocks[n].mTarget;
                            n = (n + 1) % targeting->mNumLocks;
                        }
                        targeting->mNumLocks = 0;
                        targeting->mLooking = false;
                        targeting->mWanted.mObject = kNoTarget;
                        targeting->mFoundTime = 0.0f;
                        return 1;
                    }
                    targeting->mLooking = false;
                    targeting->mWanted.mObject = kNoTarget;
                    if (targeting->mLookTime <= 0.25f) {
                        for (i = 0; i < count; i++) out[i].mObject = kNoTarget;
                        return 1;
                    }
                }
            }
        } else if (!targeting->mLocked) {
            if (targeting->mLooking && hold && targeting->mHeldTime >= 0.3f) {
                ReticleBack(targeting);
                targeting->mLooking = false;
                targeting->mWanted.mObject = kNoTarget;
                targeting->mCharging = true;
                fn_7FC38FC0(PlayerWeapons());
            }
            if (targeting->mCharging) {
                *hold = targeting->mHeldTime - 0.3f;
                PlayerWeapons()->Hold(*hold);
            }
        } else {
            targeting->mHeldTime = 0.0f;
            if (targeting->mCharging) {
                targeting->mCharging = false;
                fn_7FC38FEC(PlayerWeapons(), false);
            }
        }
    } else {
        if (!targeting->mLocked && targeting->mHeld && targeting->mCharging) {
            targeting->mCharging = false;
            *hold = targeting->mHeldTime - 0.3f;
            const bool fired = 1.0f == PlayerWeapons()->GetHealth();
            fn_7FC38FEC(PlayerWeapons(), fired);
            targeting->mHeld = false;
            return fired ? 2 : 0;
        }
        targeting->mHeld = false;
        targeting->mHeldTime = 0.0f;
    }
    return 0;
}

void ComputerStart(MissileTargeting* targeting) {
    if (!targeting->mComputer) {
        targeting->mComputer = true;
        targeting->mSpotX = targeting->mSpotY = 0.0f;
        targeting->mPitch = targeting->mYaw = 0.0f;
        TurnStartAtSpeed(&targeting->mTurn, &lbl_7FDCA064, &lbl_7FDCA064, 90.0f);
        targeting->mLookingAt.mObject = kNoTarget;
        targeting->mLookedFor = 0.0f;
        targeting->mLookNeeded = 0.125f;
        targeting->mNumSeen = 0;
        targeting->mBlinkTime = 0.0f;
        targeting->mBlink = true;
        targeting->mNumSamples = 0;
        targeting->mNextSample = 0;
    }
}
