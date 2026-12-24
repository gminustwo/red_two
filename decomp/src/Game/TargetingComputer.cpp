#include "Game/TargetingComputer.hpp"

#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/Turn.hpp"
#include "Engine/Vec.hpp"
#include "Game/Controls.hpp"
#include "Game/CraftEdge.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Targeting.hpp"

extern const Vec3 lbl_8005CBF0;             // how far the sight moves on the screen
extern const s32 lbl_8005CBFC[];            // the kinds of objects it looks for

const u32 kNobody = 0xFFFFFFFF;

static inline void VecSet(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline f32 AngleOf(f32 cosine, f32 side) {
    const f32 sign = side < 0.0f ? -1.0f : 1.0f;
    return sign * Degrees(fn_7FC8DE10(cosine));
}

// The angles a turn about y and then one about x needs to get there from straight ahead.
static inline void AnglesOf(const Vec3* dir, f32* pitch, f32* yaw) {
    Mtx34 m;
    Vec3 flat;
    VecSet(&flat, dir->x, 0.0f, dir->z);
    fn_7FC90D50(&flat);
    *yaw = AngleOf(VecDot(&lbl_7FDCA04C, &flat), dir->x);
    fn_7FC90014(&m, -*yaw);
    fn_7FC8FBEC(&flat, &m, dir);
    fn_7FC90D50(&flat);
    *pitch = AngleOf(VecDot(&lbl_7FDCA04C, &flat), dir->y);
}

void ComputerStop(MissileTargeting* targeting) { targeting->mComputer = false; }

void ComputerUpdate(MissileTargeting* targeting) {
    if (targeting->mComputer) {
        Mtx34 m;
        f32 x, y;
        ControlsAxisValue(&x, kAxisCStickX);
        ControlsAxisValue(&y, kAxisCStickY);
        targeting->mStickX[targeting->mNextSample] = x;
        targeting->mStickY[targeting->mNextSample] = y;
        targeting->mNextSample = (targeting->mNextSample + 1) % MissileTargeting::kNumSamples;
        if (targeting->mNumSamples < MissileTargeting::kNumSamples) targeting->mNumSamples++;
        x = y = 0.0f;
        for (u8 i = 0; i < targeting->mNumSamples; i++) {
            x += targeting->mStickX[i];
            y += targeting->mStickY[i];
        }
        x /= targeting->mNumSamples;
        y /= targeting->mNumSamples;
        const f32 yaw = -15.0f * x;
        const f32 pitch = -15.0f * y;
        const f32 byYaw = yaw - targeting->mYaw;
        f32 way = -pitch - targeting->mPitch;
        way = fn_7FC8E954(way * way + byYaw * byYaw);
        if (way >= 1.0f) {
            way = 5.0f * way;
            if (way < 2.0f) way = 2.0f;
            TurnSetSpeed(&targeting->mTurn, way);
            fn_7FC8FF80(&m, pitch);
            fn_7FC908C0(&m, yaw);
            Vec3 to;
            fn_7FC8FBEC(&to, &m, &lbl_7FDCA064);
            TurnSetTo(&targeting->mTurn, &to);
            TurnUpdate(&targeting->mTurn, gObjectDelta);
            AnglesOf(targeting->mTurn.GetValue(), &targeting->mPitch, &targeting->mYaw);
        }

        // Where that is on the screen.
        Vec3 spot;
        VecMul(&spot, targeting->mTurn.GetValue(), &lbl_8005CBF0);
        const f32 depth = gObjectCamera->xa4_.m[3][2] * spot.z;
        targeting->mSpotX = (gObjectCamera->xa4_.m[0][0] * spot.x + gObjectCamera->xa4_.m[0][2] * spot.z) / depth;
        targeting->mSpotY = (gObjectCamera->xa4_.m[1][1] * spot.y + gObjectCamera->xa4_.m[1][3] * spot.z) / depth;
        FKeep(&targeting->mSpotX, -0.83666f, 0.92045f);
        FKeep(&targeting->mSpotY, -0.33819f, 0.85441f);

        targeting->mPlace = gObjectCamera->mPlace;
        targeting->mPlace.mAxis.z.x = -targeting->mSpotX * gObjectCamera->xa4_.m[3][2] / gObjectCamera->xa4_.m[0][0];
        targeting->mPlace.mAxis.z.y = -targeting->mSpotY * gObjectCamera->xa4_.m[3][2] / gObjectCamera->xa4_.m[1][1];
        targeting->mPlace.mAxis.z.z = -1.0f;
        fn_7FC90D50(&targeting->mPlace.mAxis.z);
        fn_7FC8FBEC(&targeting->mPlace.mAxis.z, &gObjectCamera->mView, &targeting->mPlace.mAxis.z);
        fn_7FC8FC40(&targeting->mPlace.mAxis.x, &targeting->mPlace.mAxis.z, &gObjectCamera->mPlace.mAxis.y);
        fn_7FC90D50(&targeting->mPlace.mAxis.x);
        fn_7FC8FC40(&targeting->mPlace.mAxis.y, &targeting->mPlace.mAxis.x, &targeting->mPlace.mAxis.z);
        fn_7FC90D50(&targeting->mPlace.mAxis.y);

        if (!targeting->mLocked && targeting->mBetter) {
            u32 i, n;
            // The noted targets that are gone or too old make room.
            n = 0;
            for (i = 0; i < targeting->mNumSeen; i++) {
                if (IsTarget(targeting->mSeen[i].mTarget.mObject)) {
                    targeting->mSeen[i].mAge += gObjectDelta;
                    if (targeting->mSeen[i].mAge < 10.0f) targeting->mSeen[n++] = targeting->mSeen[i];
                }
            }
            targeting->mNumSeen = n;

            // The first in sight that isn't noted yet must stay there for a moment.
            ObjectSearch search;
            search.mHow = kSearchNearestFirst | kSearchCone;
            search.mWidth = 1.0f;
            search.mCosine = 0.9986f;
            search.mNear = 190.8f;
            MissileTarget found[4];
            Vec3 dir;
            Placement from = targeting->mPlace;
            VecScale(&dir, &from.mAxis.z, 2114.5f);
            VecSubScaled(&from.mPos, &from.mPos, &from.mAxis.z, 114.5f);
            const u32 count = TargetsFind(found, 4, &from, &dir, &search, lbl_8005CBFC);
            if (count) {
                for (n = 0; n < count; n++) {
                    for (i = 0; i < targeting->mNumSeen; i++) {
                        if (targeting->mSeen[i].mTarget == found[n]) break;
                    }
                    if (i == targeting->mNumSeen) break;
                }
                if (n != count) {
                    if (targeting->mLookingAt == found[n]) {
                        targeting->mLookedFor += gObjectDelta;
                        if (targeting->mLookedFor >= targeting->mLookNeeded) {
                            if (targeting->mNumSeen >= MissileTargeting::kMaxSeen) {
                                for (int i = 0; i < MissileTargeting::kMaxSeen - 1; i++)
                                    targeting->mSeen[i] = targeting->mSeen[i + 1];
                                targeting->mNumSeen--;
                            }
                            targeting->mSeen[targeting->mNumSeen].mAge = 0.0f;
                            targeting->mSeen[targeting->mNumSeen++].mTarget = found[n];
                            goto nothing;
                        }
                    } else {
                        targeting->mLookedFor = 0.0f;
                        targeting->mLookNeeded = 0.125f;
                    }
                    targeting->mLookingAt = found[n];
                    goto blink;
                }
            }
        }
    nothing:
        targeting->mLookingAt.mObject = kNobody;
        targeting->mLookedFor = 0.0f;
        targeting->mLookNeeded = 0.125f;
    blink:
        targeting->mBlinkTime += gObjectDelta;
        if (targeting->mBlinkTime >= 0.5f) {
            targeting->mBlinkTime -= 0.5f;
            targeting->mBlink = !targeting->mBlink;
        }
    }
}

bool ComputerTargets(MissileTargeting* targeting, u32* targets, u32* count) {
    if (targeting->mComputer) {
        for (u32 i = 0; i < targeting->mNumSeen && i < *count; i++) *targets++ = targeting->mSeen[i].mTarget.mObject;
        if (targeting->mNumSeen > *count) return false;
        *count = targeting->mNumSeen;
    } else {
        *count = 0;
    }
    return true;
}

void ComputerForget(MissileTargeting* targeting) {
    targeting->mNumSeen = 0;
    targeting->mLookingAt.mObject = kNobody;
    targeting->mLookedFor = 0.0f;
    targeting->mLookNeeded = 0.5f;
}
