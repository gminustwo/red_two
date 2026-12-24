#include "Game/RayCast.hpp"
#include "Game/CraftHits.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CameraView.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftBase.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftForce.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftSend.hpp"
#include "Game/Effects.hpp"
#include "Game/Game.hpp"
#include "Game/GameModes.hpp"
#include "Game/HitSparks.hpp"
#include "Game/Hud.hpp"
#include "Game/MissionTables.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Stats.hpp"
#include "Game/Vox.hpp"
#include "Game/Weapons.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

// What the player's craft hits and what hits it. The craft is a few spheres ("engines" in the names, from the first of them
// that were found) that are moved along the frame's way and turn; what they hit costs shield and stops or turns the craft.


f32 gHitDamages[kNumHitLevels] = {0.0f, 20.0f, 40.0f, 60.0f, 80.0f, 100.0f, 200.0f};

CraftEngine gDefaultEngine;
DestructorEntry gHitListDtor;
CraftHitList gHitList;

enum { kEngineBone, kEngineModel, kEnginePoint };       // CraftEngine's x00_: where it is

enum {                      // HitInfo's mKind
    kHitCrash = 5,          // into the ground
    kHitCollision = 6       // into an object
};

enum { kShapeInside = 7 };  // RayHit's mShape

const f32 kDegrees = 57.29578f;
static inline f32 ToDegrees(f32 radians) { return kDegrees * radians; }

static inline void SetRotate(CraftForce* force, const Vec3* axis, f32 speed, bool own) {
    force->mAxis = *axis;
    force->mRotateSpeed = speed;
    force->mOwnAxis = own;
    force->mFlags |= CraftForce::kRotate;
}
static inline void SetDuration(CraftForce* force, f32 seconds) {
    force->mFlags &= ~CraftForce::kForever;
    force->mDuration = seconds;
    force->mTime = 0.0f;
}

static inline void SetVec(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline s32 DeathKind(const Craft* craft) {
    if (craft->GetState() != kCraftDead && craft->GetState() != kCraftExploding) return 0;
    return craft->x73c_;
}

static inline bool Near(f32 a, f32 b) { return fn_7FC8F99C(a, b, 1e-6f); }
static inline bool IsTiny(const Vec3* v) {
    if (FAbs(v->x) <= 1e-4f && FAbs(v->y) <= 1e-4f && FAbs(v->z) <= 1e-4f) return true;
    return false;
}

#ifndef __MWERKS__
inline __attribute__((used))    // the game's compiler expands it by itself
#endif
f32 fn_7FC3B1A0(Craft* craft, u32 level) { return gHitDamages[level]; }

s32 fn_7FC3B1B8(Craft* craft, f32 damage) {
    for (s32 i = kNumHitLevels - 1; i > 0; i--) {
        if (gHitDamages[i] <= damage) return i;
    }
    return 0;
}

void CraftSetHitDamages(Craft* craft) {
    const f32 most = craft->mData->x0f4_;
    gHitDamages[0] = 0.0f;
    gHitDamages[1] = 0.05f * most;
    gHitDamages[2] = 0.15f * most;
    gHitDamages[3] = 0.3f * most;
    gHitDamages[4] = 0.5f * most;
    gHitDamages[5] = 0.75f * most;
    gHitDamages[6] = most;
}

// One sphere around the model.
void CraftSetEngines(Craft* craft) {
    gDefaultEngine.x00_ = kEngineModel;
    gDefaultEngine.mBone = kNoBone;
    gDefaultEngine.mSize = 2.0f;
    VecZero(&gDefaultEngine.x0c_[0]);
    VecZero(&gDefaultEngine.x0c_[1]);
    gDefaultEngine.x24_ = true;
    gDefaultEngine.x25_ = true;
    craft->mNumEngines = 1;
    craft->mEngines = &gDefaultEngine;
    if (craft->mModel) {
        ObjectSphere sphere;
        ModelLocalSphere(craft->mModel, &sphere);
        const_cast<CraftEngine*>(craft->mEngines)->mSize = 0.5f * sphere.mRadius;
    }
}

// Where a sphere is with the craft at a place, or with its model turned by a matrix (then place is null); returns how big it
// is. A point of its own needs the matrix: without it the size is what happens to be on the stack.
f32 CraftEnginePos(Craft* craft, Vec3* out, u32 engine, const Placement* place, const Mtx34* m) {
    ObjectSphere sphere;
    bool found;
    switch (craft->GetEngine(engine)->x00_) {
        case kEngineModel:
            found = ModelLocalSphere(craft->mModel, &sphere);      // not asked
            fn_7FC8F9F0(out, m, &sphere.mCenter);
            sphere.mRadius *= 0.5f;
            break;
        case kEngineBone:
            if (!place) {
                Mtx34 bone;
                ModelBoneUnscaled(&bone, craft->mModel, m, craft->GetEngine(engine)->mBone);
                SetVec(out, bone.m[0][3], bone.m[1][3], bone.m[2][3]);
            } else {
                ModelBonePos(out, craft->mModel, place, craft->GetEngine(engine)->mBone);
            }
            sphere.mRadius = craft->GetEngine(engine)->mSize;
            break;
        case kEnginePoint:
            if (!m) {
                Mtx34 own;
                PlacementMatrix(place, &own);
                fn_7FC8F9F0(out, &own, &craft->GetEngine(engine)->x0c_[0]);
            } else {
                fn_7FC8F9F0(out, m, &craft->GetEngine(engine)->x0c_[0]);
                sphere.mRadius = craft->GetEngine(engine)->mSize;
            }
            break;
    }
    return sphere.mRadius;
}

void CraftNoteEngines(Craft* craft, const Placement* place) {
    Mtx34 m;
    if (place)
        PlacementMatrix(place, &m);
    else
        PlacementMatrix(&craft->mPlace, &m);
    for (u32 i = 0; i < craft->NumEngines(); i++) {
        const f32 size = craft->EnginePos(&craft->GetEngine(i)->x0c_[1], i, 0, &m);
        craft->GetEngine(i)->mSize = size;
    }
}

static inline f32 Clamp(f32 x, f32 low, f32 high) {
    if (x < low) x = low;
    if (x > high) x = high;
    return x;
}

// 1 for the ground and for what is as big as the craft, less for smaller objects.
f32 CraftCrashShare(Craft* craft, const RayHit* hit) {
    if (!hit) return 1.0f;
    if (hit->mWhat != 0) return 1.0f;
    WObject* object = ObjectById(hit->mObject);
    if (!object) return 1.0f;
    const ObjectSphere* sphere = object->mTable->GetSphere(object);
    if (!sphere) return 1.0f;
    return Clamp(sphere->mRadius / (2.5f * craft->GetSphere()->mRadius), 0.2f, 1.0f);
}

static inline void SetPair(f32* a, f32* b, f32 x, f32 y) {
    *a = x;
    *b = y;
}
static inline f32 ByAngle(f32 angle, f32 grazing, f32 headOn) { return headOn + angle / 90.0f * (grazing - headOn); }

// More the straighter it flies into it.
f32 CraftCrashDamage(Craft* craft, const RayHit* hit) {
    const f32 share = craft->CrashShare(hit);
    Vec3 way = craft->mNextVelocity;
    fn_7FC90D50(&way);
    const f32 cosine = VecDot(&way, &hit->mNormal);
    if (cosine > 0.0f) return 0.0f;
    const f32 angle = 180.0f - FAbs(kDegrees * fn_7FC8DE10(cosine));
    if (angle <= craft->mData->x108_) return fn_7FC3B1A0(craft, 6);
    if (angle >= 90.0f) return 0.0f;
    f32 grazing, headOn;
    SetPair(&grazing, &headOn, fn_7FC3B1A0(craft, 1), fn_7FC3B1A0(craft, 5));
    if (gGame.mMission == kMissionDs1) SetPair(&grazing, &headOn, fn_7FC3B1A0(craft, 0), fn_7FC3B1A0(craft, 3));
    f32 damage = ByAngle(angle, grazing, headOn);
    if (fn_7FC8F9C0(damage)) damage = fn_7FC3B1A0(craft, 4);
    return damage * share;
}

f32 CraftDamageToOther(Craft* craft, const RayHit* hit) {
    const f32 share = craft->CrashShare(hit);
    f32 damage = craft->CrashDamage(hit);
    if (!Near(share, 0.0f) && !Near(share, 1.0f)) damage /= share;
    damage /= fn_7FC3B1A0(craft, 6);
    damage *= craft->GetData()->X10c();
    if (DeathKind(craft) == 1) damage *= 4.0f;
    return damage;
}

static inline bool IsLaterPart() {
    if ((gGame.mMission == kMissionDs1 && gGame.mMissionPart == 2) ||
        (gGame.mMission == kMissionDs2 && gGame.mMissionPart > 0)) return true;
    return false;
}

static inline s32 GetSide(const HitInfo* hit) { return hit->mSide; }
static inline s32 GetSide(const Craft* craft) { return craft->mSide; }
static inline s32 GetSide(const WObject* object) { return object->mSide; }

bool CraftIsImmune(Craft* craft, const HitInfo* hit) {
    if (hit->mKind == kHitCrash) return false;
    if (u32(hit->x00_) == kNoObject && hit->mShooter == kNoObject) return GetSide(hit) == GetSide(craft);
    WObject* shooter = ObjectById(hit->mShooter);
    if (!shooter) return false;
    if (hit->mKind == kHitCollision) {
        if (WObjectIs(shooter, 0x20)) return true;
        if (IsLaterPart() && GetSide(shooter) == GetSide(craft)) return true;
        return false;
    }
    return false;
}

void CraftHitSparks(Craft* craft, const HitInfo* hit) {
    if (hit->mWhere && hit->mWhere->mWhat == 4) return;
    Placement place;
    Vec3 way;
    const Placement* from = ObjectPlace(hit->x00_);
    if (from)
        VecNeg(&way, &from->mAxis.z);
    else if (hit->mWhere)
        way = hit->mWhere->mNormal;
    else
        VecNeg(&way, &craft->mPlace.mAxis.z);
    PlacementAlong(&place, &way, &craft->mPlace);
    PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
    PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
    if (hit->mWhere) place.mPos = hit->mWhere->mSpot;
    HitSparksStart(&place, craft->mId, 0.1f, 10.0f, 25.0f, 0.25f, 40.0f);
}

// One sound for the cockpit, another for the views from outside.
void CraftHitSound(const HitInfo* hit) {
    Placement place = gCraftManager.mCraft->mPlace;
    if (hit->mWhere) place.mPos = hit->mWhere->mSpot;
    VecZero(&place.x30_);
    u32 inside, outside;
    switch (hit->mKind) {
        case 1:
        case 3:
            inside = 0x1A8;
            outside = 0x1A7;
            break;
        case 2:
            inside = 0x1AA;
            outside = 0x1A9;
            break;
        case kHitCrash:
            if (!hit->mWhere) {
                inside = 0x1AC;
                outside = 0x1AB;
            } else if (hit->mWhere->mWhat == 4) {
                inside = 0x1B0;
                outside = 0x1AF;
            } else {
                inside = 0x1AC;
                outside = 0x1AB;
            }
            break;
        case kHitCollision:
            inside = 0x1AE;
            outside = 0x1AD;
            break;
        default:
            inside = 0x1AE;
            outside = 0x1AD;
            break;
    }
    fn_7FD512F8(lbl_80095DC8->IsView(CameraView::kCockpit) ? inside : outside, &place, 0);
}

static inline s32 ShieldLeft(Craft* craft) {
    if (craft->GetShield() > 0.0f) return s32(craft->GetShield());
    return 0;
}

s32 CraftTakeHit(Craft* craft, const HitInfo* hit) {
    if (craft->GetState() == kCraftAtEdge && hit->mKind != kHitCrash && hit->mKind != kHitCollision)
        return ShieldLeft(craft);
    if (craft->GetState() != kCraftFlying) {
        if (DeathKind(craft) == 1) craft->Destroy(hit);
        return ShieldLeft(craft);
    }
    if (craft->x15c_() > 0.0f) return s32(craft->GetShield());
    if (craft->IsImmune(hit)) return s32(craft->GetShield());
    const s32 damage = hit->mAmount;
    CraftRumbleHit(craft, hit);
    CraftHitSound(hit);
    craft->SetShield(craft->GetShield() - damage);
    fn_7FCCD8E4(&lbl_7FDF6310, &craft->mPlace, hit);
    if (craft->GetShield() <= 0.0f) {
        craft->Destroy(hit);
    } else if (craft->mVox && damage > fn_7FC3B1A0(craft, 1) && craft->ShieldPart() > 0.3f) {
        VoxRequest(craft->mVox, 0);
    }
    if (hit->mKind != 0) craft->HitSparks(hit);
    return ShieldLeft(craft);
}

// Turns it by so much in a fifth of a second, unless something turns it already.
bool CraftTurnBy(Craft* craft, CraftForce* force, const Vec3* axis, f32 degrees) {
    if (craft->CountForces(1)) return false;
    ForceReset(force);
    force->mKind = 1;
    SetRotate(force, axis, 5.0f * degrees, false);
    SetDuration(force, 0.2f);
    force->mFlags |= CraftForce::kMark20 | CraftForce::kMark40;
    return craft->AddForce(force);
}

void CraftFaceMove(Craft* craft, Vec4* unused, f32 most) {
    if (craft->mData->mAboveGround || craft->GetState() != kCraftFlying) return;
    if (Near(fn_7FC90A9C(&craft->mNextVelocity), 0.0f)) return;
    Vec3 way = craft->mNextVelocity;
    fn_7FC90D50(&way);
    const f32 cosine = VecDot(&craft->mPlace.mAxis.z, &way);
    if (Near(cosine, 1.0f)) return;
    f32 angle = ToDegrees(fn_7FC8DE10(cosine));
    if (Near(FAbs(VecDot(&way, &craft->mPlace.mAxis.y)), 1.0f)) angle *= 0.8f;
    if (FAbs(angle) > most) {
        if (angle > 0.0f)
            angle = most;
        else
            angle = -most;
    }
    Vec3 axis;
    fn_7FC8FC40(&axis, &way, &craft->mPlace.mAxis.z);
    fn_7FC90D50(&axis);
    LocalForce force;
    craft->TurnBy(&force, &axis, -angle);
}

static inline bool HasObject(const CraftHitList* list, u32 object) {
    if (list->GetCount() == 0) return false;
    for (u32 i = 0; i < list->GetCount(); i++) {
        if (list->mHits[i].mWhat == 0 && list->mHits[i].mObject == object) return true;
    }
    return false;
}

// Both take damage. hard: more than the craft can take.
bool CraftCrash(Craft* craft, const RayHit* where, bool hard) {
    f32 damage = craft->CrashDamage(where);
    if (hard) damage = fn_7FC3B1A0(craft, 6);
    HitInfo hit;
    HitClear(&hit);
    hit.mWhere = where;
    bool stays = true;
    bool takes = true;
    if (where->mObject != kNoObject) {
        hit.mShooter = craft->GetId();
        hit.mSide = GetSide(craft);
        hit.mKind = kHitCollision;
        hit.mAmount = s32(craft->DamageToOther(where));
        hit.mDirection = 0;
        if (0.0f == f32(HitObjectId(&hit, where->GetObject()))) {   // it is broken
            if (HasObject(&gHitList, where->GetObject())) takes = false;
            stays = false;
        }
    }
    if (takes) {
        hit.mShooter = where->GetObject();
        hit.mSide = ObjectSide(where->GetObject());
        hit.x00_ = -1;
        hit.mAmount = s32(damage);
        hit.mDirection = 0;
        switch (where->mWhat) {
            case 1:
            case 3:
            case 4:
                hit.mKind = kHitCrash;
                break;
            case 0:
            case 2:
            default:
                hit.mKind = kHitCollision;
                break;
        }
        HitObject(&hit, reinterpret_cast<WObject*>(craft));
    }
    if (lbl_80095DC8->InCockpit() && craft->mCockpit) craft->mCockpit->ShakeFromHit(&where->mNormal, 0, damage);
    return stays;
}

static inline void KeepPart(RayHit* hit) {
    if (hit->mPart < 0.0f) hit->mPart = 0.0f;
    if (hit->mPart > 1.0f) hit->mPart = 1.0f;
}

// The level alone, along a ray that is longer than the way.
bool CraftSweepLevel(Craft* craft, const Vec3* from, const Vec3* move, CraftHit* hit, f32 more) {
    if (IsTiny(move)) return false;
    bool any = false;
    Vec3 way = *move;
    const f32 length = more + fn_7FC90D50(&way);
    if (fn_7FCACF80(from, &way, 0xC, hit, 0, 0, 0, 0, length)) {
        KeepPart(hit);
        any = true;
    }
    return any;
}

enum { kMaxExcept = 10 };

// The level and the other objects, but not what the craft itself and those of kind 0x20 are.
bool CraftSweepOthers(Craft* craft, const Vec3* from, const Vec3* move, CraftHit* hit, f32 more) {
    if (IsTiny(move)) return false;
    bool any = false;
    Vec3 way = *move;
    f32 length = fn_7FC90D50(&way);
    length += more;
    if (!gCraftManager.x6d6_) {
        if (fn_7FCACF80(from, &way, 0xC, hit, 0, 0, 0, 0, length)) {
            KeepPart(hit);
            any = true;
        }
        return any;
    }
    u32 kind = 9;
    u32 except[kMaxExcept];
    s32 numExcept = 0;
    except[numExcept++] = craft->GetId();
    KindWalk walk;
    for (u32 id = ObjectsFirst(0x20, &walk); id != kNoObject && numExcept < kMaxExcept; id = ObjectsNext(&walk)) {
        except[numExcept++] = id;
    }
    if (fn_7FCACF80(from, &way, 0xE, hit, &kind, 1, except, numExcept, length)) {
        KeepPart(hit);
        any = true;
    }
    return any;
}

// The same with a sphere.
bool CraftSweepSphere(Craft* craft, const Vec3* from, const Vec3* move, CraftHit* hit, f32 radius) {
    if (IsTiny(move)) return false;
    bool any = false;
    Vec3 way = *move;
    const f32 length = fn_7FC90D50(&way);
    if (!gCraftManager.x6d6_) {
        if (fn_7FCACFA4(from, &way, 0xC, hit, 0, 0, 0, 0, length, radius)) {
            KeepPart(hit);
            any = true;
        }
        return any;
    }
    u32 kind = 9;
    u32 except[kMaxExcept];
    s32 numExcept = 0;
    except[numExcept++] = craft->GetId();
    KindWalk walk;
    for (u32 id = ObjectsFirst(0x20, &walk); id != kNoObject && numExcept < kMaxExcept; id = ObjectsNext(&walk)) {
        except[numExcept++] = id;
    }
    if (fn_7FCACFA4(from, &way, 0xE, hit, &kind, 1, except, numExcept, length, radius)) {
        KeepPart(hit);
        any = true;
    }
    return any;
}

struct Capsule {
    Vec3 mFrom;
    Vec3 mTo;                   // not used here
    f32 mRadius;
};

// All of its spheres. A sphere that begins inside of something counts only if none of the others hits anything.
bool CraftSweep(Craft* craft, const Vec3* from, const Vec3* move, CraftHit* hit) {
    if (IsTiny(move)) return false;
    bool any = false;
    Mtx34 m;
    Vec3 back = *move;          // not used further
    fn_7FC90D50(&back);
    VecNeg(&back, &back);
    Placement place = craft->mPlace;
    place.mPos = *from;
    PlacementMatrix(&place, &m);
    bool inside = false;
    f32 nearest = 1.0f;
    Capsule sphere;
    CraftHit best;
    CraftHit within;
    Vec3 withinPos;
    f32 withinRadius;
    for (u32 i = 0; i < craft->NumEngines(); i++) {
        sphere.mRadius = craft->EnginePos(&sphere.mFrom, i, &place, &m);
        if (craft->x298_(&sphere.mFrom, move, hit, sphere.mRadius)) {
            if (fn_7FCAD244(hit)) {
                if (inside) {
                    if (within.mShape == kShapeInside && hit->mShape != kShapeInside) {
                        within = *hit;
                        withinPos = sphere.mFrom;
                        withinRadius = sphere.mRadius;
                    }
                } else {
                    within = *hit;
                    withinPos = sphere.mFrom;
                    withinRadius = sphere.mRadius;
                }
                inside = true;
            } else if (hit->mPart <= nearest) {
                best = *hit;
                nearest = hit->mPart;
                any = true;
            }
        }
    }
    if (any && best.mShape == kShapeInside) {
        best.mPart -= 0.01f;
        KeepPart(&best);
    }
    if (inside && !any) {
        if (within.mShape == kShapeInside) {
            CraftHit other;
            if (craft->SweepOthers(&withinPos, move, &other, withinRadius)) {
                within.mNormal = other.mNormal;
                within.x30_ = other.x30_;
            }
        }
        best = within;
        any = true;
    }
    if (any) *hit = best;
    return any;
}

static inline f32 QuatDot(const Vec4* a, const Vec4* b) {
    return a->w * b->w + VecDot(reinterpret_cast<const Vec3*>(a), reinterpret_cast<const Vec3*>(b));
}

// The frame's turn, tried in steps of up to 30 degrees.
bool CraftSweepTurn(Craft* craft) {
    const f32 angle = FAbs(kDegrees * fn_7FC8DE10(QuatDot(&craft->mNextRotation, &craft->mRotation)));
    f32 step = 30.0f < angle ? 30.0f : angle;
    Vec4 rotation;
    Mtx34 m;
    Mtx34 was;                  // not used further
    PlacementMatrix(&craft->mPlace, &was);
    craft->NoteEngines(0);
    rotation = craft->mNextRotation;
    f32 most = angle;
    bool any = false;
    for (u32 tries = 0; step <= most && step > 0.1f; tries++) {
        f32 part = step / angle;
        if (part > 1.0f) part = 1.0f;
        if (fn_7FC8F99C(part, 0.0f, 0.001f) || tries >= 3) {
            rotation = craft->mRotation;
            break;
        }
        fn_7FC8F0C4(&rotation, &craft->mRotation, &craft->mNextRotation, part);
        fn_7FC8F304(&m, &rotation);
        fn_7FC8FD64(&m, &craft->mPlace.mPos, 3);
        bool hits = false;
        CraftHit hit;
        for (u32 i = 0; i < craft->NumEngines(); i++) {
            Vec3 pos;
            craft->EnginePos(&pos, i, 0, &m);
            Vec3 move;
            VecSub(&move, &craft->GetEngine(i)->x0c_[1], &pos);
            const CraftEngine* engine = craft->GetEngine(i);
            if (craft->x298_(&craft->GetEngine(i)->x0c_[1], &move, &hit, engine->mSize)) {
                hits = true;
                break;
            }
        }
        if (fn_7FCAD244(&hit)) {
            any = true;
            rotation = craft->mNextRotation;
            break;
        }
        if (hits) {
            most = step;
            any = true;
            step *= 0.5f;
        } else if (step < most) {
            step += step;
            if (step > most) step = most;
        } else {
            step += step;
        }
    }
    if (any) craft->mNextRotation = rotation;
    return any;
}

// The game's compiler writes HitListVelocity out where it is called from two inline functions deep, and expands it in
// CraftSlide itself. For clang these are two functions.
#ifdef __MWERKS__
#define Velocity HitListVelocity
inline
#else
static inline
#endif
Vec3 Velocity(const CraftHitList* list, u32 index) {
    const u32 object = list->mHits[index].mObject;
    Vec3 out;
    const Placement* place;
    if (object == kNoObject || !(place = ObjectPlace(object)))
        VecZero(&out);
    else
        out = place->x30_;
    return out;
}
#ifndef __MWERKS__
__attribute__((noinline)) Vec3 HitListVelocity(const CraftHitList* list, u32 index) { return Velocity(list, index); }
#endif
static inline bool FliesInto(const CraftHitList* list, u32 index, const Vec3* velocity) {
    const Vec3 its = HitListVelocity(list, index);
    Vec3 way;
#ifndef __MWERKS__
    [[clang::noinline]]         // the same goes for this one
#endif
    VecSub(&way, velocity, &its);
    if (fn_7FC35CE4(&list->mHits[index].mNormal, &way) < 0.0f) return true;
    return false;
}
static inline bool IsInto(const CraftHitList* list, u32 index, const Vec3* velocity) {
    return FliesInto(list, index, velocity);
}
static inline Vec3 VelocityOf(const CraftHitList* list, u32 index) { return Velocity(list, index); }
static inline void Clear(CraftHitList* list) {
    MemSet(list->mHits, 0, 4);
    list->mCount = 0;
}
static inline bool Add(CraftHitList* list, const CraftHit* hit) {
    if (list->GetCount() >= CraftHitList::kMax) return false;
    list->mHits[list->mCount] = *hit;
    list->mCount++;
    return true;
}
static inline void DropTiny(Vec3* v) {
    if (fn_7FC8F99C(fn_7FC90A9C(v), 0.0f, 1e-4f)) VecZero(v);
}

// What is left of a velocity after a bounce: some of the part into the surface, turned around, and some of that along it.
static inline void Bounce(Vec3* velocity, const Vec3* surface, f32 back, f32 keep) {
    Vec3 along;
    Vec3 normal = *surface;
    const f32 into = VecDot(velocity, &normal);
    VecScale(&normal, &normal, into);
    along = *velocity;
    VecSub(&along, &along, &normal);
    if (into < 0.0f)
        VecScale(&normal, &normal, back);
    else
        VecZero(&normal);
    VecScale(&along, &along, keep);
    VecSub(velocity, &along, &normal);
}

static inline const Vec3* Normal(const CraftHitList* l, u32 i) { return &l->mHits[i].mNormal; }
static inline void Push(Vec3* slid, const Vec3* normal, Vec3 velocity) {
    const f32 push = VecDot(normal, &velocity);
    if (push > 0.0f) VecAddScaled(slid, slid, normal, push);
}

// Slides along whatever is in the way: up to four times, each time with what is left of the frame.
bool CraftSlide(Craft* craft) {
    Clear(&gHitList);
    DropTiny(&craft->mNextVelocity);
    Vec3 pos = craft->mPlace.mPos;
    Vec3 move;
    f32 dt = gObjectDelta;
    Vec3 wanted = craft->mNextVelocity;
    Vec3 first = craft->mNextVelocity;
    bool any = false;
    for (u32 pass = 0; pass < 4; pass++) {
        VecScale(&move, &craft->mNextVelocity, dt);
        DropTiny(&move);
        CraftHit hit;
        if (!craft->Sweep(&pos, &move, &hit)) break;
        any = true;
        if (!craft->Crash(&hit, false)) continue;
        if (hit.mPart > 0.0f) {
            gHitList.mCount = 0;
            VecScale(&move, &move, hit.mPart);
            VecAdd(&pos, &pos, &move);
            wanted = craft->mNextVelocity;
        }
        if (!Add(&gHitList, &hit)) {
            VecZero(&craft->mNextVelocity);
            break;
        }
        dt -= dt * hit.mPart;
        Vec3 slid;
        Vec3 edge;
        Vec3 its;
        u32 i;
        for (i = 0; i < gHitList.mCount; i++) {
            slid = wanted;
            if (IsInto(&gHitList, i, &slid)) {
                f32 back = 0.3f, keep = 0.5f;
                bool falls = false;         // not used further
                if (DeathKind(craft) == 1) falls = true;
                Bounce(&slid, Normal(&gHitList, i), back, keep);
                its = VelocityOf(&gHitList, i);
                Push(&slid, Normal(&gHitList, i), its);
            }
            u32 j;
            for (j = 0; j < gHitList.mCount; j++) {
                if (j != i && IsInto(&gHitList, j, &slid)) break;
            }
            if (j == gHitList.mCount) break;
        }
        if (i != gHitList.mCount) {
            craft->mNextVelocity = slid;
            wanted = slid;
        } else if (gHitList.mCount != 2) {
            VecZero(&craft->mNextVelocity);
            craft->Crash(&hit, true);
            break;
        } else {                // along the edge between the two
            fn_7FC8FC40(&edge, &gHitList.mHits[0].mNormal, &gHitList.mHits[1].mNormal);
            VecScale(&craft->mNextVelocity, &edge, VecDot(&edge, &craft->mNextVelocity));
        }
        if (VecDot(&craft->mNextVelocity, &first) < 0.0f) {
            VecZero(&craft->mNextVelocity);
            craft->Crash(&hit, true);
            break;
        }
    }
    return any;
}

// Made by the compiler for the list of hits.
CraftHitList* HitListDtor(CraftHitList* list, s16 kind);
void HitListStaticInit() { fn_8004D65C(&gHitList, reinterpret_cast<void*>(HitListDtor), &gHitListDtor); }
CraftHitList* HitListDtor(CraftHitList* list, s16 kind) {
    if (list && kind > 0) MemDelete(list);
    return list;
}
