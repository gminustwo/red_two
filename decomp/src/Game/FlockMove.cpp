#include "Game/Flock.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Turn.hpp"
#include "Engine/Vec.hpp"
#include "Game/Ai.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiMoving.hpp"
#include "Game/AiShared.hpp"
#include "Game/AreaTrigger.hpp"
#include "Game/CameraView.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/ObjBloke.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Script.hpp"
#include "Game/Sounds.hpp"
#include "Game/Stats.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

extern const TypeInfo gTypeAiMoveOfFlock, gTypeWObjectOfFlock, gTypeAiOfFlock, gTypeAiMovingOfFlock, gTypeAiFiringOfFlock,
    gTypeFlock;

// An object as another of its classes; null if it isn't one.
#define AS_MOVE(object) static_cast<AiMove*>(fn_8004DDF8(object, 0x80, &gTypeAiMoveOfFlock, &gTypeAiOfFlock, 0))
#define AS_MOVING(object) \
    static_cast<AiMovingObject*>(fn_8004DDF8(object, 0x80, &gTypeAiMovingOfFlock, &gTypeAiOfFlock, 0))
#define AS_FIRING(object) \
    static_cast<AiFiringObject*>(fn_8004DDF8(object, 0x80, &gTypeAiFiringOfFlock, &gTypeAiOfFlock, 0))

static inline ObjectId PlayerId() { return gCraftManager.mCraft->mId; }
static inline s32 SideOf(const WObject* object) { return object->mSide; }
static inline AiMovingFace* Face(AiMovingObject* object) { return reinterpret_cast<AiMovingFace*>(object); }
static inline void Damage(AiMovingObject* object, HitInfo* hit) { object->mTable->Damage(object, hit); }
static inline void AddTarget(AiMovingObject* object, s32 more, ObjectId target) { object->mTable->x54_(object, more, target); }

// The numbers of the leader's own flight: for an attack, and for the flock's path.
static inline void LeadAttack(ObjFlock* flock) {
    AiMove* const leader = AS_MOVE(flock->mMembers[0]);
    leader->mState->mMove->mMostTurn = flock->mMostTurn;
    leader->mState->mMove->mHighSpeed = flock->mHighSpeed;
    leader->mState->mMove->mAcceleration = flock->mAcceleration;
}
static inline void LeadPath(ObjFlock* flock) {
    AiMove* const leader = AS_MOVE(flock->mMembers[0]);
    leader->mState->mMove->mMostTurn = flock->mMemberTurn;
    leader->mState->mMove->mHighSpeed = flock->mHighSpeed;
    leader->mState->mMove->mAcceleration = flock->mAcceleration;
}

static inline s32 RowOf(const FlockRow* rows, s32 member) {
    s32 i;
    for (i = 0; i < kNumFlockRows; i++) {
        if (member >= rows[i].mFirst && member <= rows[i].mLast) break;
    }
    return i;
}

s32 FlockLeaderOf(const ObjFlock* flock, s32 member, s32 formation) {
    const FlockRow* const rows = kFlockRows;
    s32 leader;
    switch (formation) {
    case kFlockV:
        if (member == flock->mSplit + 1) return 0;
        if ((leader = member - 1) < 0) leader = 0;
        return leader;
    case kFlock1:
        if ((leader = member - 1) < 0) leader = 0;
        return leader;
    case kFlock2:
        if (member == flock->mSplit + 1) return 0;
        if ((leader = member - 1) < 0) leader = 0;
        return leader;
    case kFlock3:
        if (member < flock->mSplit) return 0;
        return member - flock->mSplit;
    case kFlock4: {
        s32 ahead;
        if ((ahead = member - 4) < 0) ahead = 0;
        return leader = ahead;
    }
    case kFlockLoose: return 0;
    case kFlockDiamond: return 0;
    case kFlockWedge: {
        const s32 row = RowOf(rows, member);
        s32 ahead;
        leader = ahead = member - rows[row].mSize;
        if (ahead < rows[row - 1].mFirst)
            leader = rows[row - 1].mFirst;
        else if (leader > rows[row - 1].mLast)
            leader = rows[row - 1].mLast;
        return leader;
    }
    }
}

// Whose place a member keeps its own to; null if that one is gone or only a spot.
static inline const Placement* LeaderPlace(const ObjFlock* flock, s32 member, s32 formation, s32* leader) {
    const s32 number = FlockLeaderOf(flock, member, formation);
    const AiMovingObject* const object = flock->mMembers[number];
    const Placement* const place = !object ? nullptr : &object->mPlace;
    *leader = number;
    return place;
}
static inline void FindRow(const FlockRow* rows, s32 member, s32* first, s32* last) {
    s32 i;
    for (i = 0; i < kNumFlockRows; i++) {
        if (member >= rows[i].mFirst && member <= rows[i].mLast) break;
    }
    *first = rows[i].mFirst;
    *last = rows[i].mLast;
}

void FlockPlaceMember(ObjFlock* flock, s32 member, AiMovingObject* object) {
    const FlockRow* const rows = kFlockRows;
    if (member == 0) {
        if (flock->mFormation != kFlockLoose || !flock->mVolume) return;
        FlockRandomPoint(flock, &flock->mMembers[0]->mPlace.mPos);
        return;
    }
    Vec3 pos;
    switch (flock->mFormation) {
    case kFlockV:
        if (member <= flock->mSplit)
            pos.x = -flock->mSpacing;
        else
            pos.x = flock->mSpacing;
        pos.z = -flock->mSpacing;
        pos.y = 0.0f;
        break;
    case kFlock1:
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = -1.0f * flock->mSpacing;
        break;
    case kFlock2:
        if (member <= flock->mSplit)
            pos.x = -flock->mSpacing;
        else
            pos.x = flock->mSpacing;
        pos.z = -flock->mSpacing;
        if (member != 0)
            pos.y = 5.0f;
        else
            pos.y = 0.0f;
        break;
    case kFlock3:
        if (member < flock->mSplit) {
            if (member & 1)
                pos.x = flock->mSpacing * (((member + 1) >> 1) % flock->mSplit);
            else
                pos.x = flock->mSpacing * -(((member + 1) >> 1) % flock->mSplit);
            pos.z = 0.0f;
        } else {
            pos.z = -1.0f * flock->mSpacing;
            pos.x = 0.0f;
        }
        pos.y = 0.0f;
        break;
    case kFlock4:
        if (member & 1)
            pos.x = flock->mSpacing;
        else
            pos.x = -flock->mSpacing;
        if (member & 2)
            pos.y = -flock->mSpacing;
        else
            pos.y = flock->mSpacing;
        pos.z = -flock->mSpacing;
        break;
    case kFlockLoose:
        if (flock->mVolume) {
            FlockRandomPoint(flock, &pos);
        } else {
            const f32 size = 0.5f * (flock->mSpacing * fn_7FC8E954(flock->mCount));
            pos.x = RandomFloatRange(-size, size);
            pos.y = RandomFloatRange(-size, size);
            pos.z = RandomFloatRange(-size, size);
        }
        break;
    case kFlockDiamond:
        if (!(member & 1)) {
            pos.x = 0.0f;
            pos.z = 0.0f;
            if (member == 0)
                pos.y = 0.0f;
            else
                pos.y = 2.0f * flock->mSpacing;
        } else {
            if (member == 1)
                pos.x = flock->mSpacing;
            else
                pos.x = -flock->mSpacing;
            pos.y = flock->mSpacing;
            pos.z = -0.5f * flock->mSpacing;
        }
        break;
    case kFlockWedge: {
        s32 first, last;
        FindRow(rows, member, &first, &last);
        if (member == first)
            pos.x = -flock->mSpacing;
        else if (member == last)
            pos.x = flock->mSpacing;
        else
            pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = -flock->mSpacing;
        break;
    }
    }
    if (!flock->mSpots || flock->mSpotUse == ObjFlock::kNoSpots) {
        if (flock->mFormation != kFlockLoose || !flock->mVolume) {
            Mtx34 matrix;
            s32 leader;
            const Placement* const at = LeaderPlace(flock, member, flock->mFormation, &leader);
            PlacementMatrix(at, &matrix);
            fn_7FC8F9F0(&pos, &matrix, &pos);
        }
        object->mPlace.mPos = pos;
    } else {
        const s32 leader = FlockLeaderOf(flock, member, flock->mFormation);
        if (flock->mFormation != kFlockLoose || !flock->mVolume)
            VecAdd(&pos, &pos, &flock->mSpots[leader].mPos);
        else
            VecSub(&pos, &pos, &flock->mMembers[0]->mPlace.mPos);
        flock->mSpots[member].mPos = pos;
    }
}

void FlockFindPlace(ObjFlock* flock, f32* x, f32* y, f32* z, s32 member, AiMove* move, s32 formation, Mtx34* matrix,
                    Placement* place) {
    const FlockRow* const rows = kFlockRows;
    struct {
        s32 mMember;
        Placement mPlace;
    } leader;
    Mtx34 turn;
    const Placement* at = LeaderPlace(flock, member, formation, &leader.mMember);
    if (!at) {
        // The one it follows is gone: from where that one would be.
        at = &leader.mPlace;
        f32 atX, atY, atZ;
        FlockFindPlace(flock, &atX, &atY, &atZ, leader.mMember, nullptr, formation, &turn, &leader.mPlace);
        leader.mPlace.mPos.x = turn.m[0][3] = atX;
        leader.mPlace.mPos.y = turn.m[1][3] = atY;
        leader.mPlace.mPos.z = turn.m[2][3] = atZ;
    } else {
        PlacementMatrix(at, &turn);
    }
    if (move && move->mState->mMove->mWobbleSize != 0.0f && flock->mMembers[leader.mMember]) {
        const AiMove* const other = AS_MOVE(flock->mMembers[leader.mMember]);
        turn.m[0][3] -= other->mState->mMove->mWobbleBy.x;
        turn.m[1][3] -= other->mState->mMove->mWobbleBy.y;
        turn.m[2][3] -= other->mState->mMove->mWobbleBy.z;
    }
    Vec3 pos;
    switch (formation) {
    case kFlockV:
        if (member <= flock->mSplit)
            pos.x = -flock->mSpacing;
        else
            pos.x = flock->mSpacing;
        pos.z = -flock->mSpacing + 0.9f * flock->mSpacing;
        pos.y = 0.0f;
        break;
    case kFlock1:
        pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = (0.9f - 1.0f) * flock->mSpacing;
        break;
    case kFlock2:
        if (member <= flock->mSplit)
            pos.x = -flock->mSpacing;
        else
            pos.x = flock->mSpacing;
        pos.z = -flock->mSpacing + 0.9f * flock->mSpacing;
        if (member != 0)
            pos.y = 5.0f;
        else
            pos.y = 0.0f;
        break;
    case kFlock3:
        if (member < flock->mSplit) {
            if (member & 1)
                pos.x = flock->mSpacing * (((member + 1) >> 1) % flock->mSplit);
            else
                pos.x = flock->mSpacing * -(((member + 1) >> 1) % flock->mSplit);
            pos.z = 0.9f * flock->mSpacing;
        } else {
            pos.z = (0.9f - 1.0f) * flock->mSpacing;
            pos.x = 0.0f;
        }
        pos.y = 0.0f;
        break;
    case kFlock4:
        if (member & 1)
            pos.x = flock->mSpacing;
        else
            pos.x = -flock->mSpacing;
        if (member & 2)
            pos.y = -flock->mSpacing;
        else
            pos.y = flock->mSpacing;
        pos.z = -flock->mSpacing + 0.9f * flock->mSpacing;
        break;
    case kFlockLoose:
        if (flock->mVolume && flock->mMoving.mState->x0c_ != kMoveForward) {
            // x60_ and on is the point that it flies to, for some seconds.
            move->mState->mMove->mStuckTime -= gObjectDelta;
            if (move->mState->mMove->mStuckTime <= 0.0f) {
                FlockRandomPoint(flock, &pos);
                move->mState->mMove->mStuckTime = RandomFloatRange(5.0f, 10.0f);
                move->mState->mMove->x60_ = pos.x;
                move->mState->mMove->x64_ = pos.y;
                move->mState->mMove->x68_ = pos.z;
            } else {
                pos.x = move->mState->mMove->x60_;
                pos.y = move->mState->mMove->x64_;
                pos.z = move->mState->mMove->x68_;
            }
        } else {
            Vec3 way;
            VecSub(&way, &move->mObject->mPlace.mPos, &at->mPos);
            const f32 size = 0.5f * (flock->mSpacing * fn_7FC8E954(flock->mCount));
            if (fn_7FC90A9C(&way) < size) {
                const WObject* const object = move->mObject;
                VecAddScaled(&pos, &object->mPlace.mPos, &at->mAxis.z, 0.9f * flock->mSpacing);
            } else {
                pos = at->mPos;
            }
        }
        break;
    case kFlockDiamond:
        if (!(member & 1)) {
            pos.x = 0.0f;
            pos.z = 0.9f * flock->mSpacing;
            pos.y = 2.0f * flock->mSpacing;
        } else {
            if (member == 1)
                pos.x = flock->mSpacing;
            else
                pos.x = -flock->mSpacing;
            pos.y = flock->mSpacing;
            pos.z = (0.9f - 1.0f) * flock->mSpacing;
        }
        break;
    case kFlockWedge: {
        s32 first, last;
        FindRow(rows, member, &first, &last);
        if (member == first)
            pos.x = -flock->mSpacing;
        else if (member == last)
            pos.x = flock->mSpacing;
        else
            pos.x = 0.0f;
        pos.y = 0.0f;
        pos.z = (0.9f - 1.0f) * flock->mSpacing;
        break;
    }
    }
    if (formation != kFlockLoose) fn_7FC8F9F0(&pos, &turn, &pos);
    *x = pos.x;
    *y = pos.y;
    *z = pos.z;
    if (matrix) *matrix = turn;
    if (place) *place = *at;
}

// The objects that a flock with spots is made of have one more function behind AiMovingFaceTable's.
struct FlockFiring;
struct FlockFiringTable {
    u8 x00_[0xA0];
    void (*GunPoint)(FlockFiring*, Vec3* out);          // +0xA0: in its own space
};
struct FlockFiring {
    u8 x00_[0x80];
    FlockFiringTable* mTable;

    void GunPoint(Vec3* out) { mTable->GunPoint(this, out); }
};

static inline f32 Part(f32 x) {
    if (x < 0.0f)
        x = 0.0f;
    else if (x > 1.0f)
        x = 1.0f;
    return x;
}

// Two members next to each other in the order change places.
static inline void SwapOrder(ObjFlock* flock, s32 n) {
    const u8 was = flock->mOrder[n];
    flock->mOrder[n] = flock->mOrder[n - 1];
    flock->mOrder[n - 1] = was;
    flock->mRanks[flock->mOrder[n]] = n;
    flock->mRanks[flock->mOrder[n - 1]] = n - 1;
}

static inline s32 Mission() { return gGame.mMission; }
static inline s32 Phase(const ObjFlock* flock) { return flock->mPhase; }
static inline s32 Mode(const AiGenericMove* move) { return move->mMode; }
static inline bool IsPaused(const WObject* object) { return object->mPaused != 0; }

void FlockUpdate(ObjFlock* flock) {
    WObject* target;
    f32 distance;                   // only set with a target
    s32 i;
    if (!flock->mLeft) return;

    if (flock->mSpots) {
        f32 distance = flock->mMembers[0]->mDistance;
        Vec3 size;
        ObjectSphere sphere;
        VecAdd(&sphere.mCenter, &flock->mLeast, &flock->mMost);
        VecScale(&sphere.mCenter, &sphere.mCenter, 0.5f);
        VecSub(&size, &flock->mMost, &flock->mLeast);
        sphere.mRadius = size.x;
        if (sphere.mRadius < size.y) sphere.mRadius = size.y;
        if (sphere.mRadius < size.z) sphere.mRadius = size.z;
        distance -= sphere.mRadius;
        const bool seen = CameraSeesSphere(&sphere, gObjectCamera);
        if (flock->mSpotUse == ObjFlock::kNoSpots) {
            if (distance > 550.0f || !seen) FlockToSpots(flock);
        } else {
            AiFiringObject* const leader = static_cast<AiFiringObject*>(flock->mMembers[0]);
            if (ObjectById(leader->mGun.mTarget.mObject)) {
                Placement place = flock->mMembers[0]->mPlace;
                Vec3 gun;
                reinterpret_cast<FlockFiring*>(leader)->GunPoint(&gun);
                for (i = 1; i < flock->mCount; i++) {
                    if (!flock->mSpots[i].mHealth) continue;
                    flock->mSpots[i].mShotWait -= gObjectDelta;
                    if (flock->mSpots[i].mShotWait < 0.0f) {
                        flock->mSpots[i].mShotWait =
                            leader->mGun.mBurstWait + 0.001f * (leader->mGun.mRandom * RandomUpTo(1000));
                        VecAdd(&place.mPos, &flock->mSpots[i].mPos, &flock->mMembers[0]->mPlace.mPos);
                        BlokeSpotShoot(flock->mSpots[i].mLook, &place, &gun);
                    }
                }
            }
            if (distance < 500.0f && seen) FlockToObjects(flock);
        }
    }
    if (!FlockMayMove(flock)) return;

    if (!flock->mSpots) {
        for (i = 1; i < flock->mCount; i++) {
            if (flock->mMembers[i]) flock->mMembers[i]->mPaused++;
        }
    }

    // The leader begins again near where the player's new craft is.
    if (flock->mFlags & ObjFlock::kStartsAgain && Mission() == kMissionDs1) {
        const Craft* const craft = gCraftManager.mCraft;
        if (craft->mState == kCraftDead) {
            flock->mFlags |= ObjFlock::kPlayerLost;
        } else if (flock->mFlags & ObjFlock::kPlayerLost) {
            flock->mFlags ^= ObjFlock::kPlayerLost;
            Vec3 pos = craft->mPlace.mPos;
            if (flock->mSide == kSideRebels) {
                pos.x -= 40.0f;
            } else {
                flock->mPhase = ObjFlock::kFollow;
                pos.x -= 300.0f;
            }
            AiMoverPlaceNear(flock->mMoving.mState->mMover, &pos, &flock->mMembers[0]->mPlace);
            if (!flock->mLeft) return;
            for (i = 1; i < flock->mCount; i++) {
                if (flock->mMembers[i]) {
                    flock->mMembers[i]->mPlace.mAxis.x = flock->mMembers[0]->mPlace.mAxis.x;
                    flock->mMembers[i]->mPlace.mAxis.y = flock->mMembers[0]->mPlace.mAxis.y;
                    flock->mMembers[i]->mPlace.mAxis.z = flock->mMembers[0]->mPlace.mAxis.z;
                    FlockPlaceMember(flock, i, flock->mMembers[i]);
                }
            }
        }
    }

    // How fast it goes on its path depends on how far its target is.
    target = nullptr;
    if (flock->mChase != 0.0f && flock->mTarget != kNoObject && flock->mMoving.mState->x0c_ == 0) {
        target = ObjectById(flock->mTarget);
        if (target) {
            Vec3 way;
            VecSub(&way, &flock->mPlace.mPos, &target->mPlace.mPos);
            way.y = 0.0f;
            distance = fn_7FC90A9C(&way);
            if (distance < 0.0f) distance = 0.0f;
            switch (flock->mPhase) {
            case ObjFlock::kFollow:
            case ObjFlock::kAttack: {
                f32 near = flock->mChase - 30.0f;
                if (near < 0.0f) near = 0.0f;
                const f32 far = 50.0f + flock->mChase;
                f32 pace = target->mPlace.x3c_;
                if (pace < flock->mLowSpeed)
                    pace = flock->mLowSpeed;
                else if (pace > flock->mHighSpeed)
                    pace = flock->mHighSpeed;
                f32 speed;
                if (flock->mPhase == ObjFlock::kFollow) {
                    if (distance < near)
                        speed = flock->mLowSpeed;
                    else if (distance < flock->mChase)
                        speed = flock->mLowSpeed +
                                (distance - near) * (pace - flock->mLowSpeed) / (flock->mChase - near);
                    else if (distance < far)
                        speed = pace + (distance - flock->mChase) * (flock->mHighSpeed - pace) / (far - flock->mChase);
                    else
                        speed = flock->mHighSpeed;
                    if (distance - flock->mChase < 10.0f) {
                        Vec3 behind;
                        VecSub(&behind, &flock->mPlace.mPos, &flock->mMembers[0]->mPlace.mPos);
                        if (fn_7FC90A9C(&behind) < 30.0f && gAiShared.mWingsPressed) flock->mPhase = ObjFlock::kClimb;
                    }
                } else {
                    if (distance < near)
                        speed = flock->mHighSpeed;
                    else if (distance < flock->mChase)
                        speed = flock->mHighSpeed +
                                (distance - near) * (pace - flock->mHighSpeed) / (flock->mChase - near);
                    else if (distance < far)
                        speed = pace + (distance - flock->mChase) * (flock->mLowSpeed - pace) / (far - flock->mChase);
                    else
                        speed = flock->mLowSpeed;
                    if (flock->mFlags & ObjFlock::kPasses) {
                        flock->mTimer -= gObjectDelta;
                        if (flock->mTimer <= 0.0f) {
                            flock->mPhase = ObjFlock::kPass;
                            flock->mTimer = 0.0f;
                        }
                    }
                }
                AiMoverSetSpeed(flock->mMoving.mState->mMover, 0, speed, 0.0f);
                break;
            }
            case ObjFlock::kClimb:
            case ObjFlock::kOver:
                AiMoverSetSpeed(flock->mMoving.mState->mMover, 0, 80.0f + target->mPlace.x3c_, 0.0f);
                break;
            case ObjFlock::kPass:
                AiMoverSetSpeed(flock->mMoving.mState->mMover, 0, 10.0f + target->mPlace.x3c_, 0.0f);
                break;
            }
            VecSub(&way, &flock->mMembers[0]->mPlace.mPos, &target->mPlace.mPos);
            distance = fn_7FC90A9C(&way);
        } else {
            flock->mTarget = kNoObject;
            flock->mPhase = ObjFlock::kFollow;
        }
    }

    // The flock itself flies ahead, along its path.
    if (flock->mMoving.mState->x0c_ != 3) {
        if (flock->mPhase == ObjFlock::kPass) {
            if (flock->mPlace.mPos.x - flock->mMembers[0]->mPlace.mPos.x < 40.0f)
                AiMoveUpdate(&flock->mMoving, gObjectDelta);
        } else {
            f32 dt;
            if (FlockMayMove(flock)) {
                dt = gObjectDelta;
                flock->mFlagNumber = 0;
            } else {
                dt = 0.0f;
            }
            AiMoveUpdate(&flock->mMoving, dt);
        }
    } else if (flock->mMoving.mRecord) {
        AreaTriggerUpdate(reinterpret_cast<TriggerUser*>(const_cast<LevelObject*>(flock->mMoving.mRecord)),
                          &flock->mMembers[0]->mPlace.mPos);
    }
    const f32 flockHeading = AiPlaceHeading(&flock->mPlace);
    const f32 flockPitch = AiPlacePitch(&flock->mPlace);

    // Sorts the members by x or z, whichever they are further apart in.
    if (flock->mOrder && flock->mSpotUse == ObjFlock::kNoSpots) {
        f32 leastX, mostX, leastZ, mostZ;
        leastX = mostX = flock->mMembers[0]->mPlace.mPos.x;
        leastZ = mostZ = flock->mMembers[0]->mPlace.mPos.z;
        if (flock->mByX) {
            for (i = 1; i < flock->mCount; i++) {
                s32 n = i;
                const AiMovingObject* const member = flock->mMembers[flock->mOrder[n]];
                f32 z, x;
                if (member) {
                    x = member->mPlace.mPos.x;
                    z = member->mPlace.mPos.z;
                    if (x < leastX)
                        leastX = x;
                    else if (x > mostX)
                        mostX = x;
                    if (z < leastZ)
                        leastZ = z;
                    else if (z > mostZ)
                        mostZ = z;
                } else {
                    x = 1e8f;
                }
                while (n >= 1 && flock->mMembers[flock->mOrder[n - 1]] &&
                       x < flock->mMembers[flock->mOrder[n - 1]]->mPlace.mPos.x) {
                    SwapOrder(flock, n);
                    n--;
                }
            }
        } else {
            for (i = 1; i < flock->mCount; i++) {
                s32 n = i;
                const AiMovingObject* const member = flock->mMembers[flock->mOrder[n]];
                f32 z, x;
                if (member) {
                    x = member->mPlace.mPos.x;
                    z = member->mPlace.mPos.z;
                    if (x < leastX)
                        leastX = x;
                    else if (x > mostX)
                        mostX = x;
                    if (z < leastZ)
                        leastZ = z;
                    else if (z > mostZ)
                        mostZ = z;
                } else {
                    z = 1e8f;
                }
                while (n >= 1 && flock->mMembers[flock->mOrder[n - 1]] &&
                       z < flock->mMembers[flock->mOrder[n - 1]]->mPlace.mPos.z) {
                    SwapOrder(flock, n);
                    n--;
                }
            }
        }
        if (mostX - leastX > mostZ - leastZ)
            flock->mByX = true;
        else
            flock->mByX = false;
    }

    u32 flags;                      // the game does not set it before the first use, see below
    f32 leadHeading;
    for (i = 0; i < flock->mCount; i++) {
        if (flock->mSpotUse != ObjFlock::kNoSpots && i != 0) continue;
        AiMovingObject* const object = flock->mMembers[i];
        if (!object) continue;
        if (object->mStunTime > 0.0f) continue;
        AiMove* const move = AS_MOVE(object);
        // Those behind others don't fire.
        if ((flock->mFormation == kFlock1 && i != 0) || (flock->mFormation == kFlock3 && i >= flock->mSplit)) {
            AiFiringObject* const firing = AS_FIRING(object);
            if (firing) firing->mGun.mFireWait = firing->mGun.mBurstWait;
        }
        if (move->mState->mMove) {
            if (move->mState->mMove->mFlags & kMoveNoFire) continue;
            if (move->mState->mMove->mFlags & kMoveDodging) {
                reinterpret_cast<AiMovingFace*>(AS_FIRING(object))->UpdateDodge();
                continue;
            }
        }
        const s32 left = flock->mLeft;

        // Where it is going.
        Vec3 to;
        if (i != 0) {
            if (flock->mNextFormation == kNumFlockFormations) {
                FlockFindPlace(flock, &to.x, &to.y, &to.z, i, move, flock->mFormation, nullptr, nullptr);
            } else {
                Vec3 from;
                FlockFindPlace(flock, &from.x, &from.y, &from.z, i, move, flock->mFormation, nullptr, nullptr);
                FlockFindPlace(flock, &to.x, &to.y, &to.z, i, move, flock->mNextFormation, nullptr, nullptr);
                const f32 part = flock->mChangeTime / 9.0f;
                VecSub(&from, &from, &to);
                VecAddScaled(&to, &to, &from, part);
                flock->mChangeTime -= gObjectDelta;
                if (flock->mChangeTime <= 0.0f) {
                    flock->mFormation = flock->mNextFormation;
                    flock->mNextFormation = kNumFlockFormations;
                }
            }
        } else if (Phase(flock) == ObjFlock::kClimb) {
            if (distance < 40.0f) flock->mPhase = ObjFlock::kOver;
            to = flock->mPlace.mPos;
            f32 part = (10.0f + (40.0f - distance)) / 40.0f;
            if (part < 0.0f)
                part = 0.0f;
            else if (part > 1.0f)
                part = 1.0f;
            const f32 y = target->mPlace.mPos.y + 10.0f * part;
            if (y > flock->mPlace.mPos.y) to.y = y;
        } else if (flock->mPhase == ObjFlock::kOver) {
            AiMove* const leader = AS_MOVE(flock->mMembers[0]);
            to = flock->mPlace.mPos;
                        f32 part = (10.0f + (40.0f - distance)) / 40.0f;
            if (part < 0.0f)
                part = 0.0f;
            else if (part > 1.0f)
                part = 1.0f;
            const f32 y = target->mPlace.mPos.y + 10.0f * part -
                          leader->mState->mMove->mWobbleBy.y;
            if (y > flock->mPlace.mPos.y) to.y = y;
            if (distance >= 45.0f) {
                flock->mTimer = RandomFloatRange(2.0f, 4.0f);
                flock->mPhase = ObjFlock::kAttack;
            }
        } else if (Phase(flock) == ObjFlock::kPass) {
            to.x = 100.0f + flock->mMembers[0]->mPlace.mPos.x;
            to.y = flock->mMembers[0]->mPlace.mPos.y + 40.0f * flock->mTimer;
            to.z = 0.0f;
            flock->mTimer += gObjectDelta;
            if (target->mPlace.mPos.x > 100.0f + flock->mPlace.mPos.x) flock->mPhase = ObjFlock::kFollow;
        } else if (!flock->mVolume) {
            to = flock->mPlace.mPos;
            if (target) {
                if (flock->mPhase == ObjFlock::kAttack) {
                    AiMove* const leader = AS_MOVE(flock->mMembers[0]);
                    const f32 y = flock->mMembers[0]->mPlace.mPos.y - leader->mState->mMove->mWobbleBy.y;
                    if (to.y < y - 2.0f)
                        to.y = y - 2.0f;
                    else if (to.y > 2.0f + y)
                        to.y = 2.0f + y;
                } else {
                    const f32 part = Part((distance - 50.0f) / 50.0f);
                    to.y = target->mPlace.mPos.y + part * (to.y - target->mPlace.mPos.y);
                }
            }
        } else {
            flock->mTimer -= gObjectDelta;
            if (flock->mTimer < 0.0f) {
                flock->mTimer = RandomFloatRange(5.0f, 10.0f);
                FlockRandomPoint(flock, &to);
                flock->mPoint.x = to.x;
                flock->mPoint.y = to.y;
                flock->mPoint.z = to.z;
            }
            to.x = flock->mPoint.x;
            to.y = flock->mPoint.y;
            to.z = flock->mPoint.z;
            if (flock->mSpots) {
                VecAdd(&flock->mPlace.mPos, &flock->mLeast, &flock->mMost);
                VecScale(&flock->mPlace.mPos, &flock->mPlace.mPos, 0.5f);
            } else {
                flock->mPlace.mPos = flock->mMembers[0]->mPlace.mPos;
            }
        }
        Vec3 way;
        VecSub(&way, &to, &object->mPlace.mPos);
        const f32 waySq = VecLengthSq(&way);

        bool looks = true;
        if (gGame.mMission == kMissionAsteroids) {
            // Fast in the player's view, and slow away from it.
            Vec3 seen;
            VecSub(&seen, &object->mPlace.mPos, &gGame.mCamera.mPlace.mPos);
            const f32 far = fn_7FC90D50(&seen);
            if (far > 0.9f) {
                const f32 ahead = VecDot(&seen, &gGame.mCamera.mPlace.mAxis.z);
                if (ahead < 0.2f) looks = false;
                if (ahead > 0.0f || far < 50.0f) {
                    flock->mHighSpeed = 20.0f + gCraftManager.mCraft->mPlace.x3c_;
                    flock->mSpeed = 100.0f;
                    flock->mLowSpeed = 20.0f;
                    flock->mAcceleration = 0.6673341f;
                    flock->mMemberTurn = 0.008735383f;
                    flock->mHighSpeed =
                        100.0f + 0.5f * ((flock->mHighSpeed - 100.0f) *
                                         (1.0f + VecDot(&object->mPlace.mAxis.z, &gCraftManager.mCraft->mPlace.mAxis.z)));
                } else {
                    flock->mHighSpeed = 600.0f;
                    flock->mSpeed = 120.0f;
                    flock->mLowSpeed = 20.0f;
                    flock->mAcceleration = 40.040043f;
                    flock->mMemberTurn = 0.03494153f;
                }
                move->mState->mMove->mTurnSpeed = flock->mSpeed;
                move->mState->mMove->mHighSpeed = flock->mHighSpeed;
                move->mState->mMove->mAcceleration = flock->mAcceleration;
                move->mState->mMove->mMostTurn = flock->mMemberTurn;
                if (object->mPlace.x3c_ > flock->mHighSpeed) object->mPlace.x3c_ = flock->mHighSpeed;
            }
        }
        if (looks && (flock->mFlags & ObjFlock::kAlwaysLooks || waySq > 1600.0f) &&
            !(move->mState->mMove->mFlags & kMoveNoHits))
            AiRunInto(object, nullptr, nullptr);
        if (left != flock->mLeft) continue;

        if (Mode(move->mState->mMove) == 5) {
            if (i == 0) leadHeading = AiPlaceHeading(&object->mPlace);
            AiGenericMoveDodge(move->mState->mMove);
            continue;
        }
        if (flock->mPhase == ObjFlock::kHalt) {
            AiHalt(move->mState->mMove);
            continue;
        }
        if (i == 0 && flock->mMoving.mState->x0c_ == 3) {
            leadHeading = AiPlaceHeading(&object->mPlace);
            // What this tests was never set in this call: only one bit of it is certain.
            flags |= kFlockLooks;
            move->mState->mMove->mFlags |= kMoveAvoid | kMoveUnstick;
            AiGenericMoveTowards(move->mState->mMove, flags & 0x40 ? 1 : 0, flock->mPlane, gObjectDelta, flock->mHalfSize,
                                 flock->mAttackTurn);
            continue;
        }
        if (Mode(move->mState->mMove) != kAiMoveNothing) continue;

        const f32 most = move->mState->mMove->mHighSpeed;
        const f32 heading = AiPlaceHeading(&object->mPlace);
        f32 low, acceleration;
        if (i == 0) {
            if (flock->mMoving.mState->x0c_ == 0) {
                low = flock->mMoving.mState->mMover->mSpeed - 20.0f;
                if (low < move->mState->mMove->mLowSpeed) low = move->mState->mMove->mLowSpeed;
            } else {
                low = move->mState->mMove->mTurnSpeed;
            }
            leadHeading = heading;
            acceleration = move->mState->mMove->mAcceleration;
        } else if (waySq < 900.0f && FAbs(AiAngleTo(heading, leadHeading)) < 1.3962634f) {
            low = move->mState->mMove->mLowSpeed;
            low = 10.0f <= low ? 10.0f : low;
            acceleration = 10.0f;
        } else {
            low = move->mState->mMove->mLowSpeed;
            if (object->mPlace.x3c_ < low)
                acceleration = 10.0f;
            else
                acceleration = move->mState->mMove->mAcceleration;
        }
        const f32 turn = move->mState->mMove->mMostTurn;
        flags = 0;
        if (i == 0 && flock->mMoving.mState->x0c_ == 0 && waySq > 1600.0f) flags |= kFlockLooks;
        if (!(move->mState->mMove->mFlags & kMoveLevel)) {
            FlockMoveMember(flock, object, flags, i, to.x, to.y, to.z, gObjectDelta, most, flockHeading, low, flockPitch,
                            turn, acceleration, heading);
        } else {
            FlockMoveMemberLevel(flock, object, flags, i, to.x, to.z, gObjectDelta, most, flockHeading, low, flockPitch,
                                 turn, acceleration, heading);
        }
    }

    if (flock->mSpots) FlockFindBox(flock);
    if (!flock->mSpots) {
        for (i = 0; i < flock->mCount; i++) {
            if (flock->mMembers[i] && IsPaused(flock->mMembers[i])) flock->mMembers[i]->mPaused--;
        }
    }
}

#ifdef __MWERKS__
#define FABS(x) __fabs(x)
#else
#define FABS(x) __builtin_fabs(x)
#endif

static inline const Placement* PlaceOfMember(const ObjFlock* flock, s32 n) {
    const AiMovingObject* const object = flock->mMembers[n];
    const Placement* const place = !object ? nullptr : &object->mPlace;
    return place;
}
static inline f32 SpeedOf(const WObject* object) { return object->mPlace.x3c_; }

void FlockMoveMember(ObjFlock* flock, AiMovingObject* object, u32 flags, s32 member, f32 x, f32 y, f32 z, f32 dt, f32 most,
                     f32 heading, f32 low, f32 pitch, f32 turn, f32 acceleration, f32 now) {
    AiMove* const move = AS_MOVE(object);
    move->mState->mMove->WobbleOff(&object->mPlace);
    object->mTable->Move(object);

    // How close the others are. Without any close one and with kFlockHeadingGiven the game uses distance as it is.
    f32 distance;
    f32 awayHeading = 0.0f;
    f32 avoid = 0.0f;
    s8 blocked = false;
    const f32 both = flock->mHalfSpacing + flock->mSpacing;
    f32 toHeading, off;
    const f32 near = 0.5f * both;
    const f32 nearSq = near * near;
    f32 closest = nearSq;
    s32 n;
    if (flock->mOrder) {
        for (s32 side = 0; side < 2; side++) {
            n = flock->mRanks[member];
            for (;;) {
                if (side != 0) {
                    n++;
                    if (n == flock->mCount) break;
                } else {
                    n--;
                    if (n < 0) break;
                }
                const AiMovingObject* const other = flock->mMembers[flock->mOrder[n]];
                if (!other) continue;
                const f32 dx = object->mPlace.mPos.x - other->mPlace.mPos.x;
                if (flock->mByX && FAbs(dx) >= near) break;
                const f32 dz = object->mPlace.mPos.z - other->mPlace.mPos.z;
                if (!flock->mByX && FAbs(dz) >= near) break;
                const f32 dy = object->mPlace.mPos.y - other->mPlace.mPos.y;
                distance = dx * dx + dy * dy + dz * dz;
                if (distance < nearSq) {
                    const f32 apart = fn_7FC8E954(distance);
                    const f32 away = AiHeading(dx, dz);
                    const f32 aheadX = object->mPlace.mAxis.z.x;
                    const f32 aheadZ = object->mPlace.mAxis.z.z;
                    const f32 across = -dx * aheadZ + dz * aheadX;
                    const f32 along = dz * aheadZ + dx * aheadX;
                    // The game compares inside of fabs, so that everything on one side counts too.
                    if (along < 0.0f && f32(FABS(f64(across < flock->mHalfSpacing)))) blocked = true;
                    distance = near - apart;
                    if (apart < closest) {
                        awayHeading = away;
                        avoid = 1.0f;
                        closest = apart;
                    }
                }
            }
        }
    } else {
        for (n = 0; n < flock->mCount; n++) {
            const AiMovingObject* const other = flock->mMembers[n];
            if (other && object != other) {
                const f32 dx = object->mPlace.mPos.x - other->mPlace.mPos.x;
                const f32 dy = object->mPlace.mPos.y - other->mPlace.mPos.y;
                const f32 dz = object->mPlace.mPos.z - other->mPlace.mPos.z;
                distance = dx * dx + dy * dy + dz * dz;
                if (distance < nearSq) {
                    const f32 apart = fn_7FC8E954(distance);
                    const f32 away = AiHeading(dx, dz);
                    const f32 aheadX = object->mPlace.mAxis.z.x;
                    const f32 aheadZ = object->mPlace.mAxis.z.z;
                    const f32 across = -dx * aheadZ + dz * aheadX;
                    const f32 along = dz * aheadZ + dx * aheadX;
                    // The game compares inside of fabs, so that everything on one side counts too.
                    if (along < 0.0f && f32(FABS(f64(across < flock->mHalfSpacing)))) blocked = true;
                    distance = near - apart;
                    if (apart < closest) {
                        awayHeading = away;
                        avoid = 1.0f;
                        closest = apart;
                    }
                }
            }
        }
    }

    f32 aheadX, aheadY, aheadZ;
    f32 less;
    f32 toPitch;
    f32 to;
    if (flags & kFlockHeadingGiven) {
        toPitch = pitch;
        to = heading;
    } else {
        f32 dx = x - object->mPlace.mPos.x;
        f32 dy = y - object->mPlace.mPos.y;
        f32 dz = z - object->mPlace.mPos.z;
        aheadX = 10.0f * object->mPlace.mAxis.z.x;
        aheadY = 10.0f * object->mPlace.mAxis.z.y;
        aheadZ = 10.0f * object->mPlace.mAxis.z.z;
        dx += aheadX;
        dy += aheadY;
        dz += aheadZ;
        distance = fn_7FC8E954(dx * dx + dy * dy + dz * dz);
        to = AiHeading(dx, dz);
        toPitch = AiPitch(dx, dy, dz);
        if (move->mState->mMove->mFlags & kMoveLevel) toPitch = 0.0f;
    }
    toHeading = to;
    const f32 gap = 0.9f * flock->mSpacing;
    if (avoid != 0.0f) toHeading = awayHeading;
    off = FAbs(AiAngleTo(now, toHeading));
    move->mState->mMove->WobbleOn(&object->mPlace, &toHeading, &toPitch);
    AiTurnHeading(move->mState->mMove, &object->mPlace, &move->mState->mMove->mTurn, toHeading, now, dt, turn);
    f32 turnedPitch;
    if (!(move->mState->mMove->mFlags & kMoveLevel))
        turnedPitch = AiTurnPitch(move->mState->mMove, &object->mPlace, toPitch, dt, turn);
    else
        turnedPitch = 0.0f;
    if (!(move->mState->mMove->mFlags & kMoveLevel) && flags & kFlockLooks) {
        AiAvoid(move->mState->mMove, &object->mPlace, &move->mState->mMove->mTurn, &turnedPitch, nullptr,
                flock->mHalfSize);
    }
    AiBankFromAxes(move->mState->mMove, &object->mPlace, move->mState->mMove->mTurn);

    const Placement* const leader = PlaceOfMember(flock, FlockLeaderOf(flock, member, flock->mFormation));
    f32 speed;
    if (member == 0)
        speed = SpeedOf(flock);
    else if (leader)
        speed = leader->x3c_;
    else
        speed = SpeedOf(flock->mMembers[0]);
    if (blocked) {
        speed = low;
    } else if (off > 1.5707964f) {
        speed = low;
    } else {
        if (off > 0.08726646f) {
            speed = 0.9f * speed;
            if (speed < low) speed = low;
        }
        distance -= 10.0f;
        if (distance < gap) {
            less = (gap - distance) / (10.0f + gap);
            speed -= less * (speed - low);
        } else if (distance < 10.0f + 2.0f * gap)
            speed += (distance - gap) / (10.0f + gap) * (most - speed);
        else
            speed = off > 0.2617994f ? speed : most;
        if (flock->mPhase == ObjFlock::kPass) {
            const f32 mostNow = 20.0f + SpeedOf(flock);
            if (speed > mostNow) speed = mostNow;
        }
    }
    AiSpeedUpBy(move->mState->mMove, &object->mPlace, speed, acceleration);
    PlacementSquare(&object->mPlace);
}

void FlockMoveMemberLevel(ObjFlock* flock, AiMovingObject* object, u32 flags, s32 member, f32 x, f32 z, f32 dt, f32 most,
                          f32 heading, f32 low, f32 pitch, f32 turn, f32 acceleration, f32 now) {
    AiMove* const move = AS_MOVE(object);
    object->mTable->Move(object);
    f32 both;
    f32 toHeading, off;
    Vec3 normal;
    object->mPlace.mPos.y =
        AiGround(&normal, flock->mPlane, object->mPlace.mPos.x, object->mPlace.mPos.y, object->mPlace.mPos.z);
    AiMovingFace* const lifted = Face(object);      // for those that stand on something, a guess
    if (flock->mFlockRecord->x118_ != 0.0f) {
        AiMovingFace* const face = lifted;
        face->mPlace.mPos.y += lifted->x80_();
    }

    both = flock->mHalfSpacing + flock->mSpacing;
    f32 distance;
    f32 awayHeading = 0.0f;
    f32 avoid = 0.0f;
    s8 blocked = false;
    const f32 near = 0.5f * both;
    const f32 nearSq = near * near;
    f32 closest = nearSq;
    if (object == flock->mMembers[0]) flock->mLeaderWaits = false;
    s32 n;
    if (flock->mOrder) {
        for (s32 side = 0; side < 2; side++) {
            n = flock->mRanks[member];
            for (;;) {
                if (side != 0) {
                    n++;
                    if (n == flock->mCount) break;
                } else {
                    n--;
                    if (n < 0) break;
                }
                const AiMovingObject* const other = flock->mMembers[flock->mOrder[n]];
                if (!other) continue;
                const f32 dx = object->mPlace.mPos.x - other->mPlace.mPos.x;
                if (flock->mByX && FAbs(dx) >= near) break;
                const f32 dz = object->mPlace.mPos.z - other->mPlace.mPos.z;
                if (!flock->mByX && FAbs(dz) >= near) break;
                distance = dx * dx + dz * dz;
                if (distance < nearSq) {
                    const f32 apart = fn_7FC8E954(distance);
                    const f32 away = AiHeading(dx, dz);
                    const f32 aheadX = object->mPlace.mAxis.z.x;
                    const f32 aheadZ = object->mPlace.mAxis.z.z;
                    const f32 across = -dx * aheadZ + dz * aheadX;
                    const f32 along = dz * aheadZ + dx * aheadX;
                    // The game compares inside of fabs, so that everything on one side counts too.
                    if (along < 0.0f && f32(FABS(f64(across < flock->mHalfSpacing)))) blocked = true;
                    distance = near - apart;
                    if (apart < closest) {
                        awayHeading = away;
                        avoid = 1.0f;
                        closest = apart;
                    }
                }
            }
        }
    } else {
        for (n = 0; n < flock->mCount; n++) {
            const AiMovingObject* const other = flock->mMembers[n];
            if (other && object != other) {
                const f32 dx = object->mPlace.mPos.x - other->mPlace.mPos.x;
                const f32 dz = object->mPlace.mPos.z - other->mPlace.mPos.z;
                distance = dx * dx + dz * dz;
                if (distance < nearSq) {
                    const f32 apart = fn_7FC8E954(distance);
                    const f32 away = AiHeading(dx, dz);
                    const f32 aheadX = object->mPlace.mAxis.z.x;
                    const f32 aheadZ = object->mPlace.mAxis.z.z;
                    const f32 across = -dx * aheadZ + dz * aheadX;
                    const f32 along = dz * aheadZ + dx * aheadX;
                    // The game compares inside of fabs, so that everything on one side counts too.
                    if (along < 0.0f && f32(FABS(f64(across < flock->mHalfSpacing)))) blocked = true;
                    distance = near - apart;
                    if (apart < closest) {
                        awayHeading = away;
                        avoid = 1.0f;
                        closest = apart;
                    }
                }
            }
        }
    }

    f32 to;
    f32 aheadX, aheadZ, less;
    if (flags & kFlockHeadingGiven) {
        to = heading;
    } else {
        f32 dx = x - object->mPlace.mPos.x;
        f32 dz = z - object->mPlace.mPos.z;
        aheadX = 10.0f * object->mPlace.mAxis.z.x;
        aheadZ = 10.0f * object->mPlace.mAxis.z.z;
        dx += aheadX;
        dz += aheadZ;
        distance = fn_7FC8E954(dx * dx + dz * dz);
        to = AiHeading(dx, dz);
    }
    toHeading = to;
    const f32 gap = 0.9f * flock->mSpacing;
    if (avoid != 0.0f) toHeading = awayHeading;
    off = FAbs(AiAngleTo(now, toHeading));
    AiTurnHeading(move->mState->mMove, &object->mPlace, &move->mState->mMove->mTurn, toHeading, now, dt, turn);
    if (!(move->mState->mMove->mFlags & kMoveLevel) && flags & kFlockLooks) {
        f32 turnedPitch;
        AiAvoid(move->mState->mMove, &object->mPlace, &move->mState->mMove->mTurn, &turnedPitch, nullptr,
                flock->mHalfSize);
    }
    if (move->mState->mMove->mMostBank != 0.0f)
        AiBankFromAxes(move->mState->mMove, &object->mPlace, move->mState->mMove->mTurn);

    const Placement* const leader = PlaceOfMember(flock, FlockLeaderOf(flock, member, flock->mFormation));
    f32 speed;
    if (member == 0)
        speed = SpeedOf(flock);
    else if (flock->mLeaderWaits)
        speed = flock->mSpeed;
    else if (leader)
        speed = leader->x3c_;
    else
        speed = SpeedOf(flock->mMembers[0]);
    f32 stopBelow;
    if (flock->mFlags & ObjFlock::kMayStop) {
        stopBelow = low;
        low = 0.0f;
    }
    if (speed < low) speed = low;
    if (move->mState->mMove->mFlags & 0x80) {
        speed = 0.0f;
    } else if (blocked) {
        speed = low;
        if (object == flock->mMembers[0]) flock->mLeaderWaits = true;
    } else if (off > 1.5707964f) {
        speed = low;
    } else {
        if (off > 0.08726646f) {
            speed = 0.9f * speed;
            if (speed < low) speed = low;
        }
        distance -= 10.0f;
        if (distance < gap) {
            less = (gap - distance) / (10.0f + gap);
            speed -= less * (speed - low);
        } else if (distance < 10.0f + 2.0f * gap)
            speed += (distance - gap) / (10.0f + gap) * (most - speed);
        else
            speed = off > 0.2617994f ? speed : most;
    }
    if (flock->mFlags & ObjFlock::kMayStop && speed < stopBelow) speed = 0.0f;
    AiSpeedUpBy(move->mState->mMove, &object->mPlace, speed, acceleration);
    AiVelocityAlong(move->mState->mMove, &normal);
    AiStandUp(move->mState->mMove);
}

void FlockFindBox(ObjFlock* flock) {
    AiMove* const leader = AS_MOVE(flock->mMembers[0]);
    if (flock->mSpotUse == ObjFlock::kNoSpots) {
        flock->mLeast = flock->mMembers[0]->mPlace.mPos;
        flock->mMost = flock->mLeast;
    } else {
        flock->mLeast.x = 0.0f;
        flock->mLeast.y = 0.0f;
        flock->mLeast.z = 0.0f;
        flock->mMost.x = 0.0f;
        flock->mMost.y = 0.0f;
        flock->mMost.z = 0.0f;
    }
    for (s32 i = 1; i < flock->mCount; i++) {
        if (flock->mSpotUse == ObjFlock::kSpots && leader->mState->mMove->mFlags & kMoveLevel) {
            flock->mSpots[i].mPos.y = AiGround(nullptr, flock->mPlane,
                                              flock->mMembers[0]->mPlace.mPos.x + flock->mSpots[i].mPos.x,
                                              flock->mMembers[0]->mPlace.mPos.y,
                                              flock->mMembers[0]->mPlace.mPos.z + flock->mSpots[i].mPos.z) -
                                      flock->mMembers[0]->mPlace.mPos.y;
        }
        const Vec3* pos;
        if (flock->mSpotUse == ObjFlock::kSpots) {
            pos = &flock->mSpots[i].mPos;
        } else {
            if (!flock->mMembers[i]) continue;
            pos = &flock->mMembers[i]->mPlace.mPos;
        }
        if (pos->x < flock->mLeast.x)
            flock->mLeast.x = pos->x;
        else if (pos->x > flock->mMost.x)
            flock->mMost.x = pos->x;
        if (pos->y < flock->mLeast.y)
            flock->mLeast.y = pos->y;
        else if (pos->y > flock->mMost.y)
            flock->mMost.y = pos->y;
        if (pos->z < flock->mLeast.z)
            flock->mLeast.z = pos->z;
        else if (pos->z > flock->mMost.z)
            flock->mMost.z = pos->z;
    }
    if (flock->mSpotUse == ObjFlock::kSpots) {
        VecAdd(&flock->mLeast, &flock->mLeast, &flock->mMembers[0]->mPlace.mPos);
        VecAdd(&flock->mMost, &flock->mMost, &flock->mMembers[0]->mPlace.mPos);
    }
}

void FlockRemove(ObjFlock* flock, WObject* object) {
    if (flock->mSpotUse == ObjFlock::kChanging) return;
    for (s32 i = 0; i < flock->mCount; i++) {
        if (flock->mMembers[i] == object) {
            FlockRemoveMember(flock, i);
            return;
        }
    }
}

void FlockRemoveMember(ObjFlock* flock, s32 member) {
    if (member == 0 && flock->mLeft > 1 && (!flock->mSpots || flock->mSpotUse == ObjFlock::kNoSpots)) {
        s32 i;
        ObjectId target;
        s32 next;
        AiMovingObject* const old = flock->mMembers[0];
        AiMove* move = AS_MOVE(old);
        target = move->mState->mMove->mTarget;
        for (i = 1; i < flock->mCount; i++) {
            if (flock->mMembers[i]) break;
        }
        if (move->mState->mMove->mFlags & kMoveJustGone && i == flock->mCount) return;
        next = i;
        flock->mMembers[0] = flock->mMembers[i];
        flock->mMembers[i] = old;
        move = AS_MOVE(flock->mMembers[0]);
        move->mState->mMove->mTarget = target;
        if (flock->mMoving.mState->x0c_ == kMoveForward)
            FlockLeadAttack(flock);
        else
            FlockLeadPath(flock);
        if (flock->mSpots) {
            flock->mSpots[0].mHealth = flock->mSpots[i].mHealth;
            flock->mSpots[i].mHealth = 0;
            for (i = 1; i < flock->mCount; i++) {
                VecAdd(&flock->mSpots[i].mPos, &flock->mSpots[i].mPos, &old->mPlace.mPos);
                VecSub(&flock->mSpots[i].mPos, &flock->mSpots[i].mPos, &flock->mMembers[0]->mPlace.mPos);
            }
        }
        const u16 flags = move->mState->mMove->mFlags;
        if (!(flags & kMoveJustGone) && !(flock->mFlags & ObjFlock::kSteady) && !(flags & kMoveLevel) &&
            !(flags & kMoveHover)) {
            for (member = 0; member < flock->mCount; member++) {
                AiMovingObject* const object = flock->mMembers[member];
                if (object) Face(object)->Dodge();
            }
        }
        member = next;
    }
    flock->mMembers[member] = nullptr;
    flock->mLeft--;
    if (flock->mLeft == 0 && flock->x142_ == 0) {
        if (flock->mRecord) {
            const LevelHealth* const health = LevelObjectHealthPart(flock->mRecord);
            if (health && health->mDeathScript) {
                ScriptRun(reinterpret_cast<void*>(health->mDeathScript + u32(flock->mRecord)), true,
                          const_cast<LevelObject*>(flock->mRecord), const_cast<LevelObject*>(flock->mRecord));
            }
        }
        ObjectDelete(flock);
    }
}

void FlockRandomPoint(ObjFlock* flock, Vec3* out) {
    const LevelTrigger* const volume = reinterpret_cast<const LevelTrigger*>(flock->mVolume);
    if (volume->mClass == LevelTrigger::kClassBox) {
        out->x = RandomFloatUpTo(volume->mBox.mSize.x);
        out->y = RandomFloatUpTo(volume->mBox.mSize.y);
        out->z = RandomFloatUpTo(volume->mBox.mSize.z);
        Mtx34 turn;
        fn_7FC8FF80(&turn, volume->mBox.mAngles.x);
        fn_7FC908C0(&turn, volume->mBox.mAngles.y);
        fn_7FC90960(&turn, volume->mBox.mAngles.z);
        const Vec3* size;
        VecSubScaled(out, out, size = &volume->mBox.mSize, 0.5f);
        fn_7FC8F9F0(out, &turn, out);
        VecAddScaled(out, out, size, 0.5f);
        VecAdd(out, out, &volume->mPos);
    } else if (volume->mClass == LevelTrigger::kClassSphere) {
        out->x = RandomFloatRange(volume->mPos.x, volume->mPos.x + volume->mSphere.mRadius);
        out->y = RandomFloatRange(volume->mPos.y, volume->mPos.y + volume->mSphere.mRadius);
        out->z = RandomFloatRange(volume->mPos.z, volume->mPos.z + volume->mSphere.mRadius);
    }
}

void FlockSetVolume(ObjFlock* flock, const LevelObject* volume) {
    flock->mVolume = volume;
    flock->mMoving.mState->x0c_ = kMoveNone;
}

s32 FlockDamage(ObjFlock* flock, HitInfo* hit) {
    if (hit->mKind < 7) return -1;
    for (s32 i = flock->mCount - 1; i >= 0; i--) {
        if (flock->mMembers[i]) Damage(flock->mMembers[i], hit);
    }
    return 0;
}

void FlockDraw(ObjFlock* flock, s32 pass) {
    if (flock->mLeft != 0 && pass == 1 && flock->mSpots && flock->mSpotUse == ObjFlock::kSpots) {
        for (s32 i = 1; i < flock->mCount; i++) {
            if (flock->mSpots[i].mHealth) BlokeAddSpot(&flock->mSpots[i], &flock->mMembers[0]->mPlace.mPos);
        }
    }
}

void FlockSetFormation(ObjFlock* flock, u8 formation) {
    flock->mNextFormation = formation;
    flock->mChangeTime = 9.0f;
}

void FlockSetWings(ObjFlock* flock, s32 closed) {
    for (s32 i = 0; i < flock->mCount; i++) {
        AiMovingObject* const member = AS_MOVING(flock->mMembers[i]);
        if (member) {
            if (closed == 0)
                Face(member)->OpenWings(0, 1.0f);
            else
                Face(member)->CloseWings(0, 1.0f);
        }
    }
}

void FlockSetPathSpeed(ObjFlock* flock, f32 speed, f32 seconds) {
    if (flock->mMoving.mState->mMover) AiMoverSetSpeed(flock->mMoving.mState->mMover, 0, speed, seconds);
}

void FlockSetTurnSpeed(ObjFlock* flock, f32 speed) {
    flock->mSpeed = speed;
    for (s32 i = 0; i < flock->mCount; i++) {
        if (flock->mMembers[i]) {
            AiMove* const move = AS_MOVE(flock->mMembers[i]);
            move->mState->mMove->mTurnSpeed = flock->mSpeed;
        }
    }
}

void FlockSetLowSpeed(ObjFlock* flock, f32 speed) {
    flock->mLowSpeed = speed;
    for (s32 i = 0; i < flock->mCount; i++) {
        if (flock->mMembers[i]) {
            AiMove* const move = AS_MOVE(flock->mMembers[i]);
            move->mState->mMove->mLowSpeed = flock->mLowSpeed;
        }
    }
}

void FlockSetHighSpeed(ObjFlock* flock, f32 speed) {
    flock->mHighSpeed = speed;
    for (s32 i = 0; i < flock->mCount; i++) {
        if (flock->mMembers[i]) {
            AiMove* const move = AS_MOVE(flock->mMembers[i]);
            move->mState->mMove->mHighSpeed = flock->mHighSpeed;
        }
    }
}

void FlockWaitFor(ObjFlock* flock, s32 flag) { flock->mFlagNumber = flag; }

bool FlockMayMove(const ObjFlock* flock) {
    if (flock->mFlagNumber == 0) return true;
    if (flock->mFlagNumber & 0x80)
        return (lbl_7FDE8294[flock->mFlagNumber >> 5 & 3] & 1 << (flock->mFlagNumber & 31)) != 0;
    return FlockTestFlag(flock->mFlagNumber);
}

bool FlockTestFlag(s32 flag) {
    if (flag > 0 && flag < 0x80) return (lbl_7FDE8294[flag >> 5 & 3] & 1 << (flag & 31)) != 0;
    return false;
}

bool FlockIsStopped(const ObjFlock* flock) {
    if (flock->mFlags & ObjFlock::kStopped) return true;
    return false;
}

void FlockLeadAttack(ObjFlock* flock) { LeadAttack(flock); }

void FlockLeadPath(ObjFlock* flock) { LeadPath(flock); }

void FlockToSpots(ObjFlock* flock) {
    flock->mSpotUse = ObjFlock::kChanging;
    for (s32 i = 1; i < flock->mCount; i++) {
        AiMovingObject* const member = flock->mMembers[i];
        if (member) {
            VecSub(&flock->mSpots[i].mPos, &member->mPlace.mPos, &flock->mMembers[0]->mPlace.mPos);
            ObjectDelete(flock->mMembers[i]);
            flock->mMembers[i] = nullptr;
        }
    }
    flock->mSpotUse = ObjFlock::kSpots;
}

void FlockToObjects(ObjFlock* flock) {
    flock->mSpotUse = ObjFlock::kNoSpots;
    FlockMakeMembers(flock, 0);
}

static inline AiGenericMove* NewMove() {
    AiGenericMove* const move = reinterpret_cast<AiGenericMove*>(MemNew(sizeof(AiGenericMove)));
    if (move) reinterpret_cast<MoveFront*>(move)->mTable = lbl_7FDCD2F0;
    return move;
}

struct StuckPart {                      // AiGenericMove from mStuckTime to x68_, one part of the original
    u32 x00_[4];
};

// What the compiler's own = does: everything but the table.
static inline void CopyMove(AiGenericMove& to, const AiGenericMove& from) {
    to.mMostTurn = from.mMostTurn;
    to.mMostBank = from.mMostBank;
    to.mBankFactor = from.mBankFactor;
    to.mTurnSpeed = from.mTurnSpeed;
    to.mLowSpeed = from.mLowSpeed;
    to.mHighSpeed = from.mHighSpeed;
    to.mAcceleration = from.mAcceleration;
    to.mTurn = from.mTurn;
    to.mWobbleWait = from.mWobbleWait;
    to.mWobble = from.mWobble;
    to.mWobbleBy = from.mWobbleBy;
    to.mWobbleTo = from.mWobbleTo;
    to.mWobbleSpeed = from.mWobbleSpeed;
    to.mWobbleSize = from.mWobbleSize;
    to.mTarget = from.mTarget;
    to.mObject = from.mObject;
    to.mFlags = from.mFlags;
    *reinterpret_cast<StuckPart*>(&to.mStuckTime) = *reinterpret_cast<const StuckPart*>(&from.mStuckTime);
    to.mSlide = from.mSlide;
    to.mSlideFollow = from.mSlideFollow;
    to.mMode = from.mMode;
    to.mNextMode = from.mNextMode;
    to.mModeTime = from.mModeTime;
    to.mTargetPlace = from.mTargetPlace;
    to.mTargetPitch = from.mTargetPitch;
    to.mTargetHeading = from.mTargetHeading;
    to.mTargetPitchRate = from.mTargetPitchRate;
    to.mTargetHeadingRate = from.mTargetHeadingRate;
    to.xd4_ = from.xd4_;
    to.xd8_ = from.xd8_;
    to.xdc_ = from.xdc_;
    to.xe0_ = from.xe0_;
}

void FlockAttack(ObjFlock* flock, s32 more, ObjectId target) {
    flock->mPhase = ObjFlock::kFollow;
    if (flock->mLeft == 0) return;
    if (flock->mChase != 0.0f) {
        flock->mTarget = target;
    } else {
        flock->mMoving.mState->x0c_ = kMoveForward;
        AiMove* const leader = AS_MOVE(flock->mMembers[0]);
        leader->mState->mMove->mTarget = target;
        if (!flock->mMoving.mState->mMove) {
            flock->mMoving.mState->mMove = NewMove();
            flock->mMoving.mState->mMove->Init(flock, 0, kAiMoveNothing);
            CopyMove(*flock->mMoving.mState->mMove, *leader->mState->mMove);
            flock->mMoving.mState->mMove->mObject = flock;
        }
        flock->mMoving.mState->mMove->mStuckTime = 0.0f;
        flock->mMoving.mState->mMove->mTarget = target;
        flock->mFlags |= ObjFlock::kAlwaysLooks;
        flock->mMoving.mState->mMove->mFlags |= kMoveUnstick;
        flock->mMoving.mState->mMove->mAcceleration = 0.001f;
        LeadAttack(flock);
    }
    if (flock->mSpotUse == ObjFlock::kNoSpots) {
        for (s32 i = 0; i < flock->mCount; i++) {
            if (flock->mMembers[i]) AddTarget(flock->mMembers[i], more, target);
        }
    } else {
        AddTarget(flock->mMembers[0], more, target);
    }
}

void FlockAttackKind(ObjFlock* flock, s32 more, s32 kind) {
    KindWalk walk;
    ObjectId id;
    ObjectId nearest = kNoObject;
    f32 best = 65000.0f * 65000.0f;
    for (id = ObjectsFirst(kind, &walk); id != kNoObject; id = ObjectsNext(&walk)) {
        const WObject* const object = ObjectResolve(id);
        if (!object) continue;
        Vec3 way;
        VecSub(&way, &flock->mPlace.mPos, &object->mPlace.mPos);
        const f32 distance = VecLengthSq(&way);
        if (distance < best) {
            best = distance;
            nearest = id;
        }
    }
    if (nearest != kNoObject) flock->mTable->x54_(flock, more, nearest);
}

void FlockForgetTarget(ObjFlock* flock) {
    flock->mPhase = ObjFlock::kFollow;
    flock->mTarget = kNoObject;
    flock->mMoving.mState->x0c_ = kMovePath;
    if (flock->mMembers[0]) {
        AS_MOVE(flock->mMembers[0])->mState->mMove->SetMode(kAiMoveNothing);
        LeadPath(flock);
    }
}

void FlockRetreat(ObjFlock* flock) {
    flock->mPhase = ObjFlock::kFollow;
    if (flock->mFlockRecord->mOrderScript) {
        ScriptRun(reinterpret_cast<void*>(flock->mFlockRecord->mOrderScript + u32(flock->mFlockRecord)), true,
                  const_cast<LevelFlock*>(flock->mFlockRecord), const_cast<LevelFlock*>(flock->mFlockRecord));
    }
}

void FlockDefend(ObjFlock* flock) { flock->mPhase = ObjFlock::kHalt; }

void FlockTakeOff(ObjFlock* flock, f32 wait) {
    flock->mFlags &= ~ObjFlock::kStopped;
    for (s32 i = 0; i < flock->mCount; i++) {
        if (flock->mMembers[i]) {
            AiFiringObject* const firing = AS_FIRING(flock->mMembers[i]);
            if (firing->mMoving.mState->mMove->mFlags & kMoveNoFire) {
                firing->mMoving.mState->mMove->mFlags &= ~kMoveNoFire;
                firing->mMoving.mState->mMove->mFlags |= kMoveDodging;
                firing->mMoving.mState->mMove->mStuckTime = 1.5f;
                firing->mMoving.mState->mMove->x60_ = 0.0f;
                firing->mMoving.mState->mMove->x64_ = wait;
            }
        }
    }
}

static inline void SetFlock(AiFiringObject* object, ObjFlock* flock) { object->mMoving.mState->mFlock = flock; }

void FlockJoin(ObjFlock* flock, ObjFlock* other) {
    AiMovingObject** const members =
        static_cast<AiMovingObject**>(HeapAlloc((flock->mCount + other->mCount) * sizeof(AiMovingObject*), 0));
    s32 i;
    for (i = 0; i < other->mCount; i++) members[i] = other->mMembers[i];
    for (i = 0; i < flock->mCount; i++) {
        const s32 to = i + other->mCount;
        members[to] = flock->mMembers[i];
        if (flock->mMembers[i]) SetFlock(AS_FIRING(flock->mMembers[i]), other);
    }
    HeapFree(other->mMembers);
    other->mMembers = members;
    other->mCount += flock->mCount;
    other->mLeft += flock->mLeft;
    if (other->mFormation == kFlockV || other->mFormation == kFlock2) other->mSplit = other->mCount >> 1;
    flock->mLeft = 0;
    ObjectDelete(flock);
}

void AiGenericMoveDodge(AiGenericMove* move) { AiDodge(move, 0, 0.0f); }

void AiDodge(AiGenericMove* move, s32 wobbled, f32 ahead) {
    AiMovingObject* const object = move->mObject;
    if (wobbled == 0) move->WobbleOff(&object->mPlace);
    f32 roll, pitch, heading;
    PlacementEuler(&object->mPlace, &roll, &pitch, &heading);
    const f32 dt = gObjectDelta;
    Vec3 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    f32 turn = move->x60_;
    PlacementRotateAround(&object->mPlace, &up, 57.29578f * (59.94f * (turn * dt)));
    f32 climb;
    if (move->x64_ == 0.0f)
        climb = 0.1f * pitch;
    else
        climb = move->x64_;
    move->WobbleOn(&object->mPlace, &turn, &climb);
    PlacementRotateAxis(&object->mPlace, 0, 57.29578f * (59.94f * (climb * dt)));
    AiAvoid(move, &object->mPlace, &turn, &climb, nullptr, ahead);
    AiBank(move, &object->mPlace, turn, roll);
    move->mStuckTime -= dt;
    if (move->mStuckTime <= 0.0f) move->SetMode(kAiMoveNothing);
    AiSetVelocity(move, &object->mPlace);
    object->mTable->Move(object);
    PlacementSquare(&object->mPlace);
}

void AiHalt(AiGenericMove* move) {
    AiSpeedUp(move, &move->mObject->mPlace, 0.0f);
    move->mObject->mTable->Move(move->mObject);
}

void FlocksHit(const HitInfo* hit) {
    f32 radius;
    if (gGame.mMission == 0)
        radius = 30.0f;
    else if (hit->mKind == 4)
        radius = 20.0f;
    else
        radius = 10.0f;
    FlocksHitWithin(hit, radius, false);
}

void FlocksHitWithin(const HitInfo* hit, f32 radius, bool kill) {
    const f32 radiusSq = radius * radius;
    KindWalk walk;
    Vec3 least;
    least.x = hit->mWhere->mSpot.x - radius;
    least.y = hit->mWhere->mSpot.y - radius;
    least.z = hit->mWhere->mSpot.z - radius;
    Vec3 most;
    most.x = hit->mWhere->mSpot.x + radius;
    most.y = hit->mWhere->mSpot.y + radius;
    most.z = hit->mWhere->mSpot.z + radius;
    const WObject* const shooter = ObjectById(hit->mShooter);
    s32 n;
    for (ObjectId id = ObjectsFirst(0x23, &walk); id != kNoObject; id = ObjectsNext(&walk)) {
        WObject* const object = ObjectResolve(id);
        if (!object) continue;
        ObjFlock* const flock = static_cast<ObjFlock*>(fn_8004DDF8(object, 0x80, &gTypeFlock, &gTypeWObjectOfFlock, 0));
        if (least.x > flock->mMost.x || least.y > flock->mMost.y || least.z > flock->mMost.z || most.x < flock->mLeast.x ||
            most.y < flock->mLeast.y || most.z < flock->mLeast.z)
            continue;
        if (shooter && SideOf(flock) == SideOf(shooter)) break;
        s32 i;
        s32 left = flock->mLeft;
        if (left == 0) continue;
        for (n = flock->mCount - 1; n >= 0; n--) {
            Vec3* pos;
            Vec3 there;
            if (n == 0 || flock->mSpotUse == ObjFlock::kNoSpots) {
                if (!flock->mMembers[n]) continue;
                pos = &flock->mMembers[n]->mPlace.mPos;
            } else {
                if (!flock->mSpots[n].mHealth) continue;
                pos = &there;
                VecAdd(pos, &flock->mSpots[n].mPos, &flock->mMembers[0]->mPlace.mPos);
            }
            Vec3 way;
            VecSub(&way, pos, &hit->mWhere->mSpot);
            if (VecLengthSq(&way) > radiusSq) continue;
            if (hit->mShooter == PlayerId()) gStats.mHits++;
            s32 health = flock->mSpots[n].mHealth;
            health -= hit->mAmount;
            if (kill) health = 0;
            if (health < 0) health = 0;
            flock->mSpots[n].mHealth = health;
            if (health != 0) continue;
            const s32 look = flock->mSpots[n].mLook;
            if (flock->mMembers[0]->mRecord) {
                const LevelHealth* const part = LevelObjectHealthPart(flock->mMembers[0]->mRecord);
                if (part && part->mDeathScript) {
                    const LevelObject* const record = flock->mMembers[0]->mRecord;
                    ScriptRun(reinterpret_cast<void*>(part->mDeathScript + u32(record)), true, const_cast<LevelObject*>(record),
                              const_cast<LevelObject*>(record));
                }
            }
            Vec3 where;
            if (flock->mSpotUse == ObjFlock::kNoSpots || (n == 0 && flock->mLeft == 1)) {
                where = flock->mMembers[n]->mPlace.mPos;
                ObjectDelete(flock->mMembers[n]);
            } else if (n == 0 && flock->mLeft != 1) {
                // The leader's object stays and takes the place of the next one.
                s32 next;
                for (next = 1; next < flock->mCount; next++) {
                    if (flock->mSpots[next].mHealth) break;
                }
                where = flock->mMembers[n]->mPlace.mPos;
                for (i = 1; i < flock->mCount; i++)
                    VecAdd(&flock->mSpots[i].mPos, &flock->mSpots[i].mPos, &flock->mMembers[0]->mPlace.mPos);
                flock->mMembers[0]->mPlace.mPos = flock->mSpots[next].mPos;
                flock->mSpots[0] = flock->mSpots[next];
                flock->mSpots[next].mHealth = 0;
                for (i = 1; i < flock->mCount; i++)
                    VecSub(&flock->mSpots[i].mPos, &flock->mSpots[i].mPos, &flock->mMembers[0]->mPlace.mPos);
                FlockRemoveMember(flock, next);
            } else {
                // The game means n: i is what an earlier loop left.
                VecAdd(&where, &flock->mSpots[i].mPos, &flock->mMembers[0]->mPlace.mPos);
                FlockRemoveMember(flock, n);
            }
            switch (look) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6: fn_7FD51370(0x96, &where, 0); break;
            case 7: fn_7FD51370(0x97, &where, 0); break;
            }
            if (--left == 0) break;
        }
    }
}
