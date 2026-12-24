#include "Game/HeightRay.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Turn.hpp"
#include "Engine/Vec.hpp"
#include "Game/CameraView.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftEdge.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"

// Along a ray. what: 0xC the level alone
// The heights of the ground and of something else there, water at a guess, with their normals; false where there is none.

static inline f32 Distance(const Vec3* a, const Vec3* b) {
    Vec3 apart;
    VecSub(&apart, a, b);
    bool same;
    if (FAbs(apart.x) <= 1e-6f && FAbs(apart.y) <= 1e-6f && FAbs(apart.z) <= 1e-6f)
        same = true;
    else
        same = false;
    return same ? 0.0f : fn_7FC90A9C(&apart);
}

const f32 kRayLength = 5000.0f;

// Looks up the height map, then goes along rays: down from pos, and down to it from above. Where there is no ground at
// all it is the edge of the craft's box, and mPart is 1.
f32 fn_7FC33714(const Vec3* pos, RayHit* hit) {
    Vec3 down;
    RayHit own;
    f32 length = kRayLength;
    if (!hit) hit = &own;
    f32 height, other;
    Vec3 otherNormal;
    if (HeightGroundAndWater(pos->x, pos->z, &height, &other, &hit->mNormal, &otherNormal)) {
        if (other > height) {
            height = other;
            hit->mNormal = otherNormal;
        }
        hit->mSpot = *pos;
        hit->mSpot.y = height;
        hit->mPart = 0.0f;
        return height;
    }
    VecScale(&down, &gGame.x1d4_.mAxis.y, -1.0f);
    if (fn_7FCACF80(pos, &down, 0xC, hit, 0, 0, 0, 0, length)) return VecDot(&hit->mSpot, &gGame.x1d4_.mAxis.y);
    Vec3 from = *pos;
    VecAddScaled(&from, &from, &down, 0.5f * -length);
    if (fn_7FCACF80(&from, &down, 0xC, hit, 0, 0, 0, 0, length)) {
        hit->mPart = 0.0f;
        return VecDot(&hit->mSpot, &gGame.x1d4_.mAxis.y);
    }
    height = gGame.x1d4_.mAxis.y.y > 0.0f ? gCraftManager.mLimitsMin.y : gCraftManager.mLimitsMax.y;
    hit->mSpot = *pos;
    hit->mSpot.y = height;
    hit->mPart = 1.0f;
    hit->mNormal = gGame.x1d4_.mAxis.y;
    return height;
}

f32 CraftClearance(Craft* craft, RayHit* hit) {
    RayHit best;
    f32 ground = fn_7FC33714(&craft->GetSphere()->mCenter, &best);
    f32 least = craft->GetSphere()->mCenter.y - ground;
    Vec3 point;
    Mtx34 m;
    PlacementMatrix(&craft->mPlace, &m);
    for (u32 i = 0; i < craft->NumEngines(); i++) {
        RayHit now;
        const f32 radius = craft->EnginePos(&point, i, &craft->mPlace, &m);
        ground = fn_7FC33714(&point, &now);
        const f32 clearance = point.y - radius - ground;
        if (now.mPart != 1.0f && clearance < least) {
            best = now;
            least = clearance;
        }
    }
    *hit = best;
    return least;
}

u32 CraftNumEngines(Craft* craft) { return craft->mNumEngines; }

void fn_7FC33AD8(Craft* craft) {
    if (IsInSpace() || gGame.mMission == kMissionBespin) return;
    RayHit hit;
    const f32 least = CraftClearance(craft, &hit);
    if (least <= 0.0f) VecAddScaled(&craft->mNextVelocity, &craft->mNextVelocity, &hit.mNormal, FAbs(least) / gObjectDelta);
}

// how: 0 below the middle, 1 the average with what is below its engines, 2 the lowest of them.
f32 CraftGroundBelow(Craft* craft, s32 how, RayHit* out) {
    RayHit best;
    f32 height = fn_7FC33714(&craft->mPlace.mPos, &best);
    switch (how) {
        case 0:
            break;
        case 1: {
            Vec3 point;
            Mtx34 m;
            PlacementMatrix(&craft->mPlace, &m);
            Vec3 normal = best.mNormal;
            Vec3 spot = best.mSpot;
            RayHit now;
            u32 count = 1;
            for (u32 i = 0; i < craft->NumEngines(); i++) {
                craft->EnginePos(&point, i, &craft->mPlace, &m);
                const f32 ground = fn_7FC33714(&point, &now);
                if (now.mPart != 1.0f) {
                    height += ground;
                    count++;
                    VecAdd(&normal, &normal, &now.mNormal);
                    VecAdd(&spot, &spot, &now.mSpot);
                }
            }
            if (count > 1) {
                height *= 1.0f / count;
                VecScale(&normal, &normal, 1.0f / count);
                fn_7FC90D50(&normal);
                VecScale(&spot, &spot, 1.0f / count);
                best.mNormal = normal;
                best.mSpot = spot;
            }
            break;
        }
        case 2: {
            Vec3 point;
            Mtx34 m;
            RayHit now;
            PlacementMatrix(&craft->mPlace, &m);
            for (u32 i = 0; i < craft->NumEngines(); i++) {
                craft->EnginePos(&point, i, &craft->mPlace, &m);
                const f32 ground = fn_7FC33714(&point, &now);
                if (now.mPart != 1.0f && ground < height) {
                    best = now;
                    height = ground;
                }
            }
            break;
        }
    }
    *out = best;
    return height;
}

enum { kNumProbes = 4 };

// The ground below the craft and a little ahead of it, which turns the plane that counts as level.
void CraftFindGround(Craft* craft) {
    if (craft->x4f0_) {
        craft->x510_ = craft->x50c_;
        craft->x500_ = craft->x4f4_;
        craft->x524_ = craft->mGroundNormal;
        craft->x534_ = craft->x530_;
    }
    Vec3 way;
    VecScale(&way, &gGame.x1d4_.mAxis.y, -1.0f);
    RayHit hit;
    craft->x50c_ = CraftGroundBelow(craft, 2, &hit);
    craft->x4f4_ = hit.mNormal;
    craft->x514_ = VecDot(&craft->mPlace.mPos, &gGame.x1d4_.mAxis.y) - craft->x50c_;
    craft->x530_ = craft->x50c_;
    craft->mGroundNormal = craft->x4f4_;
    const f32 range = 1.2f * (craft->Ceiling() - craft->x530_);
    if (craft->x12c_() < 1.0f) craft->mGroundNormal = gGame.x1d4_.mAxis.y;

    if (craft->x514_ < craft->mData->X088() || craft->mData->mAboveGround) {
        u32 count = 1;
        Vec3 probe;
        f32 ahead = 1.0f;                   // seconds
        f32 step = ahead / kNumProbes;
        craft->x530_ = 0.0f;
        for (u32 i = 1; i <= kNumProbes; i++) {
            VecAddScaled(&probe, &craft->mPlace.mPos, &craft->mPlace.x30_, i * step);
            const f32 ground = fn_7FC33714(&probe, &hit);
            if (FAbs(ground - craft->x50c_) <= range) {
                const f32 share = 1.0f - fn_7FC68038(0, Distance(&hit.mSpot, &craft->mPlace.mPos), 0.0f, range, false);
                craft->x530_ += share * (ground - craft->x50c_);
                VecAddScaled(&craft->mGroundNormal, &craft->mGroundNormal, &hit.mNormal, share);
                count++;
            }
        }
        if (craft->mData->mAboveGround) {
            step = 125.0f;
            for (u32 i = 1; i <= kNumProbes; i++) {
                VecAddScaled(&probe, &craft->mPlace.mPos, &craft->mPlace.mAxis.z, i * step);
                probe.y -= 100.0f;
                VecSub(&way, &probe, &craft->mPlace.mPos);
                const f32 length = fn_7FC90D50(&way);
                probe = craft->mPlace.mPos;
                if (fn_7FCACF80(&probe, &way, 0xC, &hit, 0, 0, 0, 0, length)) {
                    const f32 ground = VecDot(&hit.mSpot, &gGame.x1d4_.mAxis.y);
                    if (FAbs(ground - craft->x50c_) <= range) {
                        const f32 share = 1.0f - fn_7FC68038(0, Distance(&hit.mSpot, &craft->mPlace.mPos), 0.0f, range, false);
                        craft->x530_ += share * (ground - craft->x50c_);
                        VecAddScaled(&craft->mGroundNormal, &craft->mGroundNormal, &hit.mNormal, share);
                        count++;
                    }
                }
            }
        }
        if (count > 1) {
            const f32 part = 1.0f / count;
            craft->x530_ *= part;
            craft->x530_ += craft->x50c_;
            VecScale(&craft->mGroundNormal, &craft->mGroundNormal, part);
            fn_7FC90D50(&craft->mGroundNormal);
        }
    }
    fn_7FC90D50(&craft->mGroundNormal);
    if (craft->x12c_() < 1.0f) {
        craft->mGroundNormal = gGame.x1d4_.mAxis.y;
        craft->x4f4_ = gGame.x1d4_.mAxis.y;
    }
    craft->x538_ = VecDot(&craft->mPlace.mPos, &gGame.x1d4_.mAxis.y) - craft->x530_;

    if (!craft->x4f0_) {
        craft->x510_ = craft->x50c_;
        craft->x500_ = craft->x4f4_;
        craft->x524_ = craft->mGroundNormal;
        craft->x534_ = craft->x530_;
        TurnStartAtSpeed(&craft->x53c_, &craft->x5bc_.mAxis.y, &craft->x5bc_.mAxis.y, 90.0f);
    } else {
        const f32 angle = FAbs(Degrees(fn_7FC8DE10(VecDot(&craft->mGroundNormal, &craft->x53c_.mValue))));
        if (angle > 1.0f) {
            TurnSetTo(&craft->x53c_, &craft->mGroundNormal);
            TurnSetSpeed(&craft->x53c_, 4.0f * angle);
        }
        TurnUpdate(&craft->x53c_, gObjectDelta);
        craft->mGroundNormal = craft->x53c_.mValue;
        fn_7FC90D50(&craft->mGroundNormal);
    }
    craft->x4f0_ = true;
}

f32 fn_7FC34700() { return 1.0f; }
