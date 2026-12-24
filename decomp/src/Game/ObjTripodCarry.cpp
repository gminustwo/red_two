#include "Game/ObjTripodCarry.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiMover.hpp"
#include "Game/CameraView.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/HitSparks.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Sounds.hpp"
#include "System/Random.hpp"

extern const u32 lbl_7FDD656C[];    // OBJtripodCarry
extern const u32 lbl_7FDD64F4[];    // OBJhothTripodImperialCarry
extern const u32 lbl_7FDD643C[];    // OBJimperialTripodCarry
extern const u32 lbl_7FDD6388[];    // OBJrebelTripodCarry

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

#define Face(carry) reinterpret_cast<TripodCarryFace*>(carry)

static inline AiMoveState* StateOf(const TripodCarry* carry) { return carry->mMoving.mState; }
static inline f32 LengthOf(const AiMover* mover) { return mover->mSpline.mLengths[mover->mSpline.mNumPoints - 3]; }

static inline LevelObject* ObjectOf(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF)) return nullptr;
    LevelObject* const object = gLevel.mData->mObjects[(number & 0xFFFF) - 1];
    return object->mClass == 0 ? object : nullptr;
}

void TripodCarryUpdate(TripodCarry* carry) {
    AiObjectUpdate(carry);
    const Vec3 before = carry->mPlace.mPos;
    AiMoveUpdate(&carry->mMoving, gObjectDelta);
    const f32 step = fn_7FC90B08(&carry->mPlace.mPos, &before);
    PlacementAim(&carry->mPlace, &gGame.x1d4_.mAxis.y, kAxisY);
    if (StateOf(carry)->x0c_ == kMovePath) {
        AiMover* const mover = StateOf(carry)->mMover;
        if (!carry->mSlows) {
            if (LengthOf(mover) - mover->mLength < 3.0f) {
                carry->mSlows = true;
                AiMoverSetSpeed(mover, true, 0.0f, LengthOf(mover) - 1.0f);
            }
        } else if (!carry->mStands) {
            if (mover->mSpeed <= 0.1f) {
                carry->mStands = true;
                ModelSetAnimTime(carry->mModel, carry->mWalk.mStart, 0);
                ModelPoseFor(carry, carry->mModel);
                AiMoverSetSpeed(mover, false, 0.0f, 0.0f);
            }
        } else if (!carry->xdc_) {
            // Nobody sees it: the gun takes their place
            LevelObject* const tripod = ObjectOf(carry->mTripod);
            if (tripod) {
                LevelHealth* const health = LevelObjectHealthPart(tripod);
                if (health) health->x00_ = 0;
            }
            ObjectDelete(carry);
            return;
        }
    }
    if (step > 0.0f) {
        RaysMoveObject(carry, carry->mRays);
        const f32 depth = ModelDepth(carry->mModel);
        if (depth > -5.0f && depth < 150.0f) {
            carry->mWalkTime = carry->mWalk.mStart + fn_7FC8E90C(carry->mWalkTime - carry->mWalk.mStart + step * carry->mWalkSpeed,
                                                                 carry->mWalk.mEnd - carry->mWalk.mStart);
            ModelSetAnimTime(carry->mModel, carry->mWalkTime, 0);
            ModelPoseFor(carry, carry->mModel);
        }
    }
}

void TripodCarryDraw(TripodCarry* carry, s32 pass) {
    Mtx34 matrix;
    PlacementMatrix(&carry->mPlace, &matrix);
    switch (pass) {
    case 0: ModelShadow(carry->mModel, &matrix, carry->xdc_, 1.0f); break;
    case 1: carry->xdc_ = ModelDraw(carry->mModel, 0, &matrix, 0, 0.0f); break;
    case 5: ModelDraw(carry->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
    }
}

s32 TripodCarryDamage(TripodCarry* carry, HitInfo* hit) {
    s32 left;
    if (carry->mHealth > 0)
        left = ObjectDamage(carry, hit);
    else
        left = -1;
    Face(carry)->HitEffect(hit);
    Face(carry)->HitSound(hit);
    if (left == 0) {
        Face(carry)->DeathSound(hit);
        if (!Face(carry)->Wreck(hit)) {
            ObjectDelete(carry);
            return 0;
        }
    }
    return left;
}

bool TripodCarryWreck(TripodCarry* carry, const HitInfo*) {
    const f32 size = carry->mTable->GetSphere(carry)->mRadius;
    fn_7FC7C910(kNoObject, &carry->mPlace.mPos, 20, 40, true, false, 0.5f * size, 1.5f * size, 1.5f * size, 4.0f * size, 0.8f);
    return false;
}

void TripodCarryHitEffect(TripodCarry* carry, const HitInfo* hit) {
    if (hit && hit->mWhere) {
        if (hit->mWhere) {
            Placement place;
            Vec3 way;
            HIT_WAY(way, hit);
            PlacementAlong(&place, &way, &carry->mPlace);
            PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
            PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
            place.mPos = hit->mWhere->mSpot;
            HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
            ExplosionAdd(&hit->mWhere->mSpot, true, true, 1.0f, 0.0f, 8.0f);
            fn_7FD50AFC(hit);
            if (RandomUpTo(100) < 40) {
                VecSub(&way, &gObjectCamera->mPlace.mPos, &place.mPos);
                fn_7FC90D50(&way);
                PlacementAlong(&place, &way, &carry->mPlace);
                place.mPos = hit->mWhere->mSpot;
                DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
            }
        }
    }
}

void TripodCarryHitSound(TripodCarry*, const HitInfo* hit) { fn_7FD50AFC(hit); }

void TripodCarryDeathSound(TripodCarry* carry, const HitInfo*) { fn_7FD512F8(0x184, &carry->mPlace, 0); }

// The compiler's form of constructors and destructors: how > 0 frees the memory as well.
struct NewTripodCarry : NewAi {
    TABLE(NewTripodCarry)
    u8 x10c_[0x38];

    NewTripodCarry() { SET_TABLE(lbl_7FDD656C); }
};
struct NewImperialTripodCarry : NewTripodCarry {
    TABLE(NewImperialTripodCarry)

    NewImperialTripodCarry() { SET_TABLE(lbl_7FDD643C); }
};
CHECK_SIZEOF(NewImperialTripodCarry, sizeof(TripodCarry));
struct NewHothTripodImperialCarry : NewTripodCarry {
    TABLE(NewHothTripodImperialCarry)

    NewHothTripodImperialCarry() { SET_TABLE(lbl_7FDD64F4); }
};
struct NewRebelTripodCarry : NewTripodCarry {
    TABLE(NewRebelTripodCarry)

    NewRebelTripodCarry() { SET_TABLE(lbl_7FDD6388); }
};

static inline void CloseCarry(AiMovingObject* carry) {
    if (carry) {
        SetTable(carry, 0x80, lbl_7FDD656C);
        CloseAi(reinterpret_cast<ObjectFront*>(carry));
    }
}

TripodCarry* TripodCarryDelete(TripodCarry* carry, s16 how) {
    if (carry) {
        SetTable(carry, 0x80, lbl_7FDD656C);
        CloseAi(reinterpret_cast<ObjectFront*>(carry));
        if (how > 0) WObjectFree(carry);
    }
    return carry;
}

TripodCarry* HothTripodImperialCarryDelete(TripodCarry* carry, s16 how) {
    if (carry) {
        SetTable(carry, 0x80, lbl_7FDD64F4);
        CloseCarry(reinterpret_cast<AiMovingObject*>(carry));
        if (how > 0) WObjectFree(carry);
    }
    return carry;
}

WObject* ImperialTripodCarryNew() {
    NewImperialTripodCarry* const carry = new NewImperialTripodCarry;
    return reinterpret_cast<WObject*>(carry);
}

TripodCarry* ImperialTripodCarryDelete(TripodCarry* carry, s16 how) {
    if (carry) {
        SetTable(carry, 0x80, lbl_7FDD643C);
        CloseCarry(reinterpret_cast<AiMovingObject*>(carry));
        if (how > 0) WObjectFree(carry);
    }
    return carry;
}

TripodCarry* RebelTripodCarryDelete(TripodCarry* carry, s16 how) {
    if (carry) {
        SetTable(carry, 0x80, lbl_7FDD6388);
        CloseCarry(reinterpret_cast<AiMovingObject*>(carry));
        if (how > 0) WObjectFree(carry);
    }
    return carry;
}

// ---- What makes them and takes them away

bool TripodCarryInit(TripodCarry* carry, LevelObject* record, u32 tripod, bool imperial) {
    if (imperial)
        AiObjectAddKinds(carry, record, 1, 0, 2, 0);
    else
        AiObjectAddKinds(carry, record, 1, 1, 1, 0);
    WObjectAddKind(carry, 8);
    WObjectAddKind(carry, 9);
    WObjectAddKind(carry, 0x29);
    WObjectAddKind(carry, 0x22);
    WObjectAddKind(carry, 0x34);
    WObjectAddKind(carry, RangeKind(record->mFlags));
    PlacementReset(&carry->mPlace);
    carry->mModel = ModelNew(record->mModel, 1);
    ModelPrepareAnim(carry->mModel, static_cast<ModelAnim*>(LevelFindAnimation(record->mModel, nullptr)), &carry->mWalk);
    ModelStartAnim(carry->mModel, &carry->mWalk, 0);
    Vec3 step;
    ModelAnimMove(carry->mModel, carry->mWalk.mAnim, &step, 24.0f / (carry->mWalk.mEnd - carry->mWalk.mStart));
    carry->mWalkSpeed = fn_7FC90A9C(&step);
    carry->mWalkTime = carry->mWalk.mStart;
    AiObjectInit(carry, carry, record);
    AiMoveInit(&carry->mMoving, carry, record);
    ModelPoseFor(carry, carry->mModel);
    ModelSetShadow(carry->mModel, 0, kShadowDetailed | kShadowShared);
    carry->mRays = RaysAddObject(carry);
    carry->mStands = false;
    carry->mSlows = false;
    carry->mTripod = tripod;
    return true;
}

static inline void CarryDestroy(TripodCarry* carry) {
    RaysRemoveObject(carry->mRays);
    AiMoveDestroy(&carry->mMoving);
    AiObjectDestroy(carry);
    ModelDelete(carry->mModel);
}

// The gun they bring isn't made with the level.
static inline bool HoldTripod(LevelObject* record) {
    LevelObject* const tripod = ObjectOf(static_cast<LevelTripodCarry*>(record)->mTripod);
    if (tripod) {
        LevelHealth* const health = LevelObjectHealthPart(tripod);
        if (health) health->x00_ = 1;
    }
    return false;
}

bool HothTripodImperialCarryLoad(LevelObject* record) { return HoldTripod(record); }

WObject* HothTripodImperialCarryNew() {
    NewHothTripodImperialCarry* const carry = new NewHothTripodImperialCarry;
    return reinterpret_cast<WObject*>(carry);
}

void HothTripodImperialCarryDestroy(TripodCarry* carry) {
    CarryDestroy(carry);
    DeleteObject(carry);
}

bool HothTripodImperialCarryInit(TripodCarry* carry, LevelObject* record) {
    LevelTripodCarry* const level = static_cast<LevelTripodCarry*>(record);
    level->mMovement.mHeight = 0.1f;
    level->mMovement.mBob = 0.0f;
    TripodCarryInit(carry, record, level->mTripod, true);
    return true;
}

bool ImperialTripodCarryLoad(LevelObject* record) { return HoldTripod(record); }

void ImperialTripodCarryDestroy(TripodCarry* carry) {
    CarryDestroy(carry);
    DeleteObject(carry);
}

bool ImperialTripodCarryInit(TripodCarry* carry, LevelObject* record) {
    LevelTripodCarry* const level = static_cast<LevelTripodCarry*>(record);
    level->mMovement.mHeight = 0.1f;
    level->mMovement.mBob = 0.0f;
    TripodCarryInit(carry, record, level->mTripod, true);
    return true;
}

bool RebelTripodCarryLoad(LevelObject* record) { return HoldTripod(record); }

WObject* RebelTripodCarryNew() {
    NewRebelTripodCarry* const carry = new NewRebelTripodCarry;
    return reinterpret_cast<WObject*>(carry);
}

void RebelTripodCarryDestroy(TripodCarry* carry) {
    CarryDestroy(carry);
    DeleteObject(carry);
}

bool RebelTripodCarryInit(TripodCarry* carry, LevelObject* record) {
    LevelTripodCarry* const level = static_cast<LevelTripodCarry*>(record);
    level->mMovement.mHeight = 0.1f;
    level->mMovement.mBob = 0.0f;
    TripodCarryInit(carry, record, level->mTripod, true);
    return true;
}
