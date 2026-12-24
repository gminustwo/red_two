#include "Game/CraftParts.hpp"

#include "Game/Rocket.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Vec.hpp"
#include "Game/BlobParticles.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Effects.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Shockwave.hpp"
#include "Game/Stats.hpp"
#include "Game/Targeting.hpp"
#include "Game/Trail.hpp"
#include "Game/Weapons.hpp"
#include "Sdk/GX.hpp"
#include "System/Random.hpp"

#ifndef __MWERKS__
#define CALLED [[clang::noinline]]      // the game's compiler expands three levels and calls the fourth
#endif
#include "Game/NewObject.hpp"

// The tables of virtual functions.
extern const u32 lbl_7FDC90B4[];    // Rocket
extern const u32 lbl_7FDC904C[];    // the torpedo
extern const u32 lbl_7FDC8FE4[];    // HomingTorpedo
extern const u32 lbl_7FDC8F20[];    // Missile
extern const u32 lbl_7FDC8EB8[];    // HomingMissile
extern const u32 lbl_7FDC8E10[];    // Cluster
extern const u32 lbl_7FDC8DA0[];    // HomingCluster

static inline WObject* Object(Rocket* rocket) { return reinterpret_cast<WObject*>(rocket); }

#ifndef __MWERKS__
[[gnu::weak]]       // or clang would leave out the tests of what it returns, always true; the game has them
#endif
bool RocketInit(Rocket* rocket, const Placement* muzzle, f32 speed, s32 damage, ObjectId owner) {
    rocket->mOwner = owner;
    WObject* const shooter = ObjectById(rocket->mOwner);
    if (shooter) rocket->mSide = shooter->mSide;
    WObjectAddKind(reinterpret_cast<WObject*>(rocket), 0x15);
    rocket->mPlace.mAxis.z = muzzle->mAxis.z;
    rocket->mPlace.mAxis.x = muzzle->mAxis.x;
    rocket->mPlace.mAxis.y = muzzle->mAxis.y;
    rocket->mPlace.mPos = muzzle->mPos;
    rocket->mPlace.x3c_ = speed;
    rocket->mPlace.mScale = 1.0f;
    VecScale(&rocket->mPlace.x30_, &rocket->mPlace.mAxis.z, speed);
    rocket->mSplitTime = 10.0f;
    rocket->mDamage = damage;
    rocket->mHeld = false;
    rocket->mWarnTime = 0.0f;
    rocket->mPuffTime = fn_7FC8E90C(RandomFloat(), 0.025f);
    rocket->Start();
    rocket->mTimeLeft = 30.0f;
    return true;
}

void RocketStart(Rocket*) {}

const u32 kCraftKind[] = {9};

void RocketUpdate(Rocket* rocket) {
    if ((rocket->mPuffTime += gObjectDelta) > 0.025f && rocket->mDistance < 650.0f) {
        rocket->mPuffTime -= 0.025f;
        ShockwaveAdd(0, &rocket->mPlace);
    }
    if (!rocket->mHeld) {
        rocket->mSplitTime -= gObjectDelta;
        if (rocket->mSplitTime <= 0.0f && !rocket->Split()) {
            ObjectDelete(Object(rocket));
            return;
        }
        rocket->Steer();
        RayHit hit;
        if (!fn_7FCACF80(&rocket->mPlace.mPos, &rocket->mPlace.mAxis.z, 0xE, &hit, kCraftKind, 1, &rocket->mOwner, 1,
                         rocket->mPlace.x3c_ * gObjectDelta)) {
            if (rocket->mTimeLeft <= 0.0f) {
                ObjectDelete(Object(rocket));
                return;
            }
            rocket->mTimeLeft -= gObjectDelta;
            VecAddScaled(&rocket->mPlace.mPos, &rocket->mPlace.mPos, &rocket->mPlace.x30_, gObjectDelta);
            rocket->UpdateTrail();
        } else {
            switch (hit.mWhat) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4: {
                WObject* const object = ObjectById(hit.mObject);
                if (object) {
                    HitInfo info;
                    info.mAmount = rocket->mDamage;
                    info.mKind = 3;
                    info.x00_ = rocket->mId;
                    info.mShooter = rocket->mOwner;
                    info.mSide = rocket->mSide;
                    info.mWhere = &hit;
                    info.mDirection = &rocket->mPlace.mAxis.z;
                    HitObject(&info, object);
                }
                break;
            }
            }
            rocket->Hit();
            ObjectDelete(Object(rocket));
        }
    } else {
        rocket->UpdateTrail();
    }
}

void RocketHit(Rocket*) {}
void RocketUpdateTrail(Rocket*) {}
void RocketSteer(Rocket*) {}
bool RocketSplit(Rocket*) { return false; }
void RocketSetHeld(Rocket* rocket, bool held) { rocket->mHeld = held; }

#ifdef __MWERKS__
#define EXPANDED
#define DIRECT(code)
#else
#define EXPANDED [[clang::always_inline]]
#define DIRECT(code) code
struct Direct {};       // for the constructors of a class that is not so deep: NewRocket's is expanded there
#endif

struct NewRocket : NewObject {
    TABLE(NewRocket)
    u8 xe0_[sizeof(Rocket) - sizeof(WObject)];

    CALLED NewRocket() { SET_TABLE(lbl_7FDC90B4); }
    DIRECT(EXPANDED NewRocket(Direct) { SET_TABLE(lbl_7FDC90B4); })
};
struct NewTorpedo : NewRocket {
    TABLE(NewTorpedo)

    EXPANDED NewTorpedo() { SET_TABLE(lbl_7FDC904C); }
};
struct NewHomingTorpedo : NewTorpedo {
    TABLE(NewHomingTorpedo)
    u8 xfc_[sizeof(HomingTorpedo) - sizeof(Rocket)];

    EXPANDED NewHomingTorpedo() { SET_TABLE(lbl_7FDC8FE4); }
};
struct NewMissile : NewRocket {
    TABLE(NewMissile)
    u8 xfc_[sizeof(Missile) - sizeof(Rocket)];

    EXPANDED NewMissile() { SET_TABLE(lbl_7FDC8F20); }
    DIRECT(EXPANDED NewMissile(Direct how) : NewRocket(how) { SET_TABLE(lbl_7FDC8F20); })
};
struct NewHomingMissile : NewMissile {
    TABLE(NewHomingMissile)
    u8 x100_[sizeof(HomingMissile) - sizeof(Missile)];

    EXPANDED NewHomingMissile() { SET_TABLE(lbl_7FDC8EB8); }
};
struct NewCluster : NewMissile {
    TABLE(NewCluster)
    u8 x100_[sizeof(Cluster) - sizeof(Missile)];

    EXPANDED NewCluster() { SET_TABLE(lbl_7FDC8E10); }
};
struct NewHomingCluster : NewCluster {
    TABLE(NewHomingCluster)
    u8 x104_[sizeof(HomingCluster) - sizeof(Cluster)];

    EXPANDED NewHomingCluster() { SET_TABLE(lbl_7FDC8DA0); }
};
CHECK_SIZEOF(NewRocket, sizeof(Rocket));
CHECK_SIZEOF(NewHomingCluster, sizeof(HomingCluster));

// The compiler's form of destructors: how > 0 frees the memory as well.
static inline void CloseRocket(ObjectFront* rocket) {
    if (rocket) {
        rocket->mTable = lbl_7FDC90B4;
        WObjectDelete(reinterpret_cast<WObject*>(rocket), 0);
    }
}

static inline void CloseTorpedo(ObjectFront* torpedo) {
    if (torpedo) {
        SetTable(torpedo, 0x80, lbl_7FDC904C);
        CloseRocket(torpedo);
    }
}

static inline void CloseMissile(Missile* missile) {
    if (missile) {
        SetTable(missile, 0x80, lbl_7FDC8F20);
        CloseRocket(reinterpret_cast<ObjectFront*>(missile));
    }
}

static inline void CloseCluster(ObjectFront* cluster) {
    if (cluster) {
        SetTable(cluster, 0x80, lbl_7FDC8E10);
        CloseMissile(reinterpret_cast<Missile*>(cluster));
    }
}

static inline void Destroy(Rocket* rocket) {
    Rocket* const self = rocket;
    if (self) self->Delete(1);
}

Rocket* RocketDelete(Rocket* rocket, s16 how) {
    if (rocket) {
        SetTable(rocket, 0x80, lbl_7FDC90B4);
        WObjectDelete(Object(rocket), 0);
        if (how > 0) WObjectFree(rocket);
    }
    return rocket;
}

static inline void CountDown(s32* count) { *count = *count <= 0 ? 0 : *count - 1; }

void TorpedoDestroy(Rocket* torpedo) {
    CountDown(&gStats.x08_);
    if (torpedo) torpedo->Delete(1);
}

Rocket* TorpedoDelete(Rocket* torpedo, s16 how) {
    if (torpedo) {
        SetTable(torpedo, 0x80, lbl_7FDC904C);
        CloseRocket(reinterpret_cast<ObjectFront*>(torpedo));
        if (how > 0) WObjectFree(torpedo);
    }
    return torpedo;
}

inline bool TorpedoInit(Rocket* torpedo, const Placement* muzzle, f32 speed, s32 damage, ObjectId owner, bool nsf) {
    if (!RocketInit(torpedo, muzzle, speed, damage, owner)) return false;
    Vec3 back;
    Placement place;
    VecNeg(&back, &torpedo->mPlace.mAxis.z);
    PlacementAlong(&place, &back, &torpedo->mPlace);
    BlobSparksEmit(&place, torpedo->mId, nsf, 2.0f, 1.0f, 45.0f);
    return true;
}

Rocket* TorpedoFire(const Placement* muzzle, f32 speed, s32 damage, ObjectId owner, bool nsf) {
    gObjectPriority = 4;
    Rocket* torpedo = reinterpret_cast<Rocket*>(new NewTorpedo);
    TorpedoInit(torpedo, muzzle, speed, damage, owner, nsf);
    return torpedo;
}

struct RocketFiles {
    ModelSkeleton* mSkeleton;
    ModelGeometry* mGeometry;
    ModelTextures* mTextures;
};
RocketFiles gTorpedoFiles;
RocketFiles gMissileFiles;
StaticModel* gTorpedoModel;
StaticModel* gMissileModel;

void TorpedoModelLoad() {
    gTorpedoFiles.mSkeleton = reinterpret_cast<ModelSkeleton*>(fn_7FD5A8A4("_prTorp/prTorp_su", nullptr));
    gTorpedoFiles.mGeometry = reinterpret_cast<ModelGeometry*>(fn_7FD5A8A4("_prTorp/prTorp_ge", nullptr));
    gTorpedoFiles.mTextures = reinterpret_cast<ModelTextures*>(fn_7FD5A8A4("_prTorp/prTorp_si", nullptr));
    gTorpedoModel = StaticModelNew("prTorp", gTorpedoFiles.mSkeleton, gTorpedoFiles.mGeometry, gTorpedoFiles.mTextures,
                                   nullptr, 0);
}

void TorpedoModelUnload() { StaticModelDelete(gTorpedoModel); }

void TorpedoUpdate(Rocket* torpedo) {
    GXColor color;
    color.r = 0xFF;
    color.g = 0x40 + (Random() & 0x3F);
    color.b = Random() & 0x3F;
    color.a = 0xFF;
    fn_7FD2EC74(lbl_8009611C, 0, &color, &torpedo->mPlace.mPos, 170.0f);
    RocketUpdate(torpedo);
}

void TorpedoDraw(Rocket* torpedo, s32 pass) {
    if (pass == 1) {
        Mtx34 place;
        Mtx34 m;
        fn_7FC90610(&m, &gObjectCamera->mWorld, PlacementMatrix(&torpedo->mPlace, &place));
        StaticModelDraw(gTorpedoModel, &m, 1, 0);
    }
}

void TorpedoUpdateTrail(Rocket*) {}

void HomingTorpedoDestroy(HomingTorpedo* torpedo) {
    CountDown(&gStats.x08_);
    if (torpedo) torpedo->Delete(1);
}

HomingTorpedo* HomingTorpedoDelete(HomingTorpedo* torpedo, s16 how) {
    if (torpedo) {
        SetTable(torpedo, 0x80, lbl_7FDC8FE4);
        CloseTorpedo(reinterpret_cast<ObjectFront*>(torpedo));
        if (how > 0) WObjectFree(torpedo);
    }
    return torpedo;
}

void HomingTorpedoStart(HomingTorpedo* torpedo) { fn_7FC6CBD0(&torpedo->mHoming, Object(torpedo), -1, nullptr); }

// Warns the player of a missile that comes for the craft.
static inline void Warn(Rocket* rocket, const Homing* homing) {
    if (gCraftManager.GetCraft() && homing->mTarget.mObject == gCraftManager.GetCraft()->GetId()) {
        if (rocket->mWarnTime <= 0.0f) {
            if (rocket->mDistance < 2000.0f) {
                fn_7FD5123C(0x1BE, 0x40);
                rocket->mWarnTime = 10.0f;
            }
        } else if (rocket->mDistance >= 2000.0f) {
            rocket->mWarnTime -= gObjectDelta;
        }
    }
}

void HomingTorpedoSteer(HomingTorpedo* torpedo) {
    fn_7FC6CC08(&torpedo->mHoming);
    Warn(torpedo, &torpedo->mHoming);
}

static inline void TakeOrder(Homing* homing, const MissileOrder* order) {
    if (order->mKind != kNumObjectKinds) AiSeekerAddKind(homing, order->mKind);
    if (order->mTarget.mObject != kNoTarget) AiSeekerAddTarget(homing, &order->mTarget);
    homing->mTurnRate = order->mTurnRate;
    homing->mLeastWait = order->x20_;
    homing->mMostWait = order->x1c_;
    homing->mRange = order->mRange;
    homing->mWidth = order->x10_;
    homing->mCosine = order->x14_;
}

HomingTorpedo* HomingTorpedoFire(const Placement* muzzle, f32 speed, s32 damage, ObjectId owner,
                                 const MissileOrder* order, bool nsf) {
    gObjectPriority = 4;
    HomingTorpedo* torpedo = reinterpret_cast<HomingTorpedo*>(new NewHomingTorpedo);
    if (TorpedoInit(torpedo, muzzle, speed, damage, owner, nsf)) TakeOrder(&torpedo->mHoming, order);
    return torpedo;
}

void MissileDestroy(Missile* missile) {
    fn_7FC7AE18(&missile->mTrail);
    Destroy(missile);
}

Missile* MissileDelete(Missile* missile, s16 how) {
    if (missile) {
        SetTable(missile, 0x80, lbl_7FDC8F20);
        CloseRocket(reinterpret_cast<ObjectFront*>(missile));
        if (how > 0) WObjectFree(missile);
    }
    return missile;
}

inline bool MissileInit(Missile* missile, const Placement* muzzle, f32 speed, s32 damage, ObjectId owner) {
    if (!RocketInit(missile, muzzle, speed, damage, owner)) return false;
    fn_7FC7AD78(&missile->mTrail, 900.0f, 12.0f, 0.125f, 100.0f);
    return true;
}

Missile* MissileFire(const Placement* muzzle, f32 speed, s32 damage, ObjectId owner) {
    gObjectPriority = 4;
    Missile* missile = reinterpret_cast<Missile*>(new NewMissile DIRECT((Direct())));
    MissileInit(missile, muzzle, speed, damage, owner);
    return missile;
}

void MissileModelLoad() {
    gMissileFiles.mSkeleton = reinterpret_cast<ModelSkeleton*>(fn_7FD5A8A4("_missile/missile_su", nullptr));
    gMissileFiles.mGeometry = reinterpret_cast<ModelGeometry*>(fn_7FD5A8A4("_missile/missile_ge", nullptr));
    gMissileFiles.mTextures = reinterpret_cast<ModelTextures*>(fn_7FD5A8A4("_missile/missile_si", nullptr));
    gMissileModel = StaticModelNew("missile", gMissileFiles.mSkeleton, gMissileFiles.mGeometry, gMissileFiles.mTextures,
                                   nullptr, 0);
}

void MissileModelUnload() { StaticModelDelete(gMissileModel); }

void MissileDraw(Missile* missile, s32 pass) {
    if (pass == 1) {
        Mtx34 m;
        Mtx34 place;
        fn_7FC90610(&m, &gObjectCamera->mWorld, PlacementMatrix(&missile->mPlace, &place));
        StaticModelDraw(gMissileModel, &m, 0, 0);
    }
}

void MissileUpdateTrail(Missile* missile) { fn_7FC7AE74(&missile->mTrail, &missile->mPlace); }

void HomingMissileDestroy(HomingMissile* missile) {
    fn_7FC7AE18(&missile->mTrail);
    Destroy(missile);
}

HomingMissile* HomingMissileDelete(HomingMissile* missile, s16 how) {
    if (missile) {
        SetTable(missile, 0x80, lbl_7FDC8EB8);
        CloseMissile(reinterpret_cast<Missile*>(missile));
        if (how > 0) WObjectFree(missile);
    }
    return missile;
}

#ifndef __MWERKS__
[[clang::noinline]]     // expanded in HomingMissileFire, a call in HomingClusterRelease
#endif
bool HomingMissileInit(HomingMissile* missile, const Placement* muzzle, f32 speed, s32 damage, ObjectId owner,
                       const MissileOrder* order) {
    if (!MissileInit(missile, muzzle, speed, damage, owner)) return false;
    TakeOrder(&missile->mHoming, order);
    return true;
}

void HomingMissileStart(HomingMissile* missile) { fn_7FC6CBD0(&missile->mHoming, Object(missile), -1, nullptr); }

void HomingMissileSteer(HomingMissile* missile) {
    fn_7FC6CC08(&missile->mHoming);
    Warn(missile, &missile->mHoming);
}

HomingMissile* HomingMissileFire(const Placement* muzzle, f32 speed, s32 damage, ObjectId owner,
                                 const MissileOrder* order) {
    gObjectPriority = 4;
    HomingMissile* missile = reinterpret_cast<HomingMissile*>(new NewHomingMissile);
    HomingMissileInit(missile, muzzle, speed, damage, owner, order);
    return missile;
}

void ClusterDestroy(Cluster* cluster) {
    fn_7FC7AE18(&cluster->mTrail);
    Destroy(cluster);
}

Cluster* ClusterDelete(Cluster* cluster, s16 how) {
    if (cluster) {
        SetTable(cluster, 0x80, lbl_7FDC8E10);
        CloseMissile(reinterpret_cast<Missile*>(cluster));
        if (how > 0) WObjectFree(cluster);
    }
    return cluster;
}

// The missiles leave in a ring and spread out.
bool ClusterSplit(Cluster* cluster) {
    const MissileTarget* const targets = cluster->FindTargets();
    Mtx34 m;
    Placement place = cluster->mPlace;
    PlacementMatrix(&cluster->mPlace, &m);
    f32 angle = 0.0f;
    const f32 step = 6.2831855f / cluster->mCount;
    Vec3 from, to, way, up;
    Vec3 *start, *end, *out;
    out = &way;
    end = &to;
    start = &from;
    for (u8 i = 0; i < cluster->mCount; i++) {
        to.y = fn_7FC8E518(&to.x, angle);
        VecScale(start, end, 0.5f);
        from.z = 0.0f;
        to.z = 7.5f;
        VecSub(out, end, start);
        fn_7FC90D50(out);
        fn_7FC90DE4(&up, end);
        fn_7FC8F9F0(&place.mPos, &m, start);
        fn_7FC8FBEC(&place.mAxis.z, &m, out);
        fn_7FC8FBEC(&place.mAxis.y, &m, &up);
        fn_7FC8FC40(&place.mAxis.x, &place.mAxis.z, &place.mAxis.y);
        PlacementSquare(&place);
        if (targets)
            cluster->Release(&place, &targets[i]);
        else
            cluster->Release(&place, nullptr);
        gStats.mShots[0]++;
        gStats.x40_ = gGame.mFrame;
        angle += step;
    }
    cluster->mSplitTime = 9.9f;
    return false;
}

const MissileTarget* ClusterFindTargets(Cluster*) { return nullptr; }

void ClusterRelease(Cluster* cluster, const Placement* place, const MissileTarget*) {
    EXPANDED MissileFire(place, cluster->GetSpeed(), cluster->mDamage, cluster->mOwner);
}

inline bool ClusterInit(Cluster* cluster, const Placement* muzzle, f32 speed, s32 damage, ObjectId owner) {
    const bool ok = MissileInit(cluster, muzzle, speed, damage, owner);
    if (!ok) return false;
    cluster->mCount = 6;
    cluster->mSplitTime = 0.1f;
    return true;
}

Cluster* ClusterFire(const Placement* muzzle, f32 speed, s32 damage, ObjectId owner) {
    gObjectPriority = 4;
    Cluster* cluster = reinterpret_cast<Cluster*>(new NewCluster);
    ClusterInit(cluster, muzzle, speed, damage, owner);
    return cluster;
}

void HomingClusterDestroy(HomingCluster* cluster) {
    fn_7FC7AE18(&cluster->mTrail);
    Destroy(cluster);
}

HomingCluster* HomingClusterDelete(HomingCluster* cluster, s16 how) {
    if (cluster) {
        SetTable(cluster, 0x80, lbl_7FDC8DA0);
        CloseCluster(reinterpret_cast<ObjectFront*>(cluster));
        if (how > 0) WObjectFree(cluster);
    }
    return cluster;
}

// With fewer targets than missiles, several fly to the same one.
const MissileTarget* HomingClusterFindTargets(HomingCluster* cluster) {
    ObjectSearch search;
    search.mHow = kSearchNearestFirst;
    search.mWidth = 1.0f;
    search.mCosine = 0.9239f;
    search.mNear = 0.0f;
    MissileTarget found[HomingCluster::kMax];
    Vec3 way;
    VecScale(&way, &cluster->mPlace.mAxis.z, cluster->mOrder.mRange);
    const u32 count = TargetsFind(found, HomingCluster::kMax, &cluster->mPlace, &way, &search, cluster->mKinds);
    if (count) {
        for (u32 i = 0; i < HomingCluster::kMax; i++) cluster->mTargets[i] = found[i % count];
        return cluster->mTargets;
    }
    return nullptr;
}

void HomingClusterRelease(HomingCluster* cluster, const Placement* place, const MissileTarget* target) {
    if (target) {
        cluster->mOrder.mTarget = *target;
        if (cluster->mOrder.mTarget.mObject != kNoTarget)
            EXPANDED HomingMissileFire(place, cluster->GetSpeed(), cluster->mDamage, cluster->mOwner, &cluster->mOrder);
        else
            EXPANDED MissileFire(place, cluster->GetSpeed(), cluster->mDamage, cluster->mOwner);
    } else {
        EXPANDED MissileFire(place, cluster->GetSpeed(), cluster->mDamage, cluster->mOwner);
    }
}

inline bool HomingClusterInit(HomingCluster* cluster, const Placement* muzzle, f32 speed, s32 damage, ObjectId owner,
                              const MissileOrder* order) {
    if (!ClusterInit(cluster, muzzle, speed, damage, owner)) return false;
    cluster->mOrder = *order;
    cluster->mKinds[0] = cluster->mOrder.mKind;
    cluster->mKinds[1] = kNumObjectKinds;
    cluster->mOrder.mKind = kNumObjectKinds;
    return true;
}

HomingCluster* HomingClusterFire(const Placement* muzzle, f32 speed, s32 damage, ObjectId owner,
                                 const MissileOrder* order) {
    gObjectPriority = 4;
    NewHomingCluster* cluster = new NewHomingCluster;
    HomingClusterInit(reinterpret_cast<HomingCluster*>(cluster), muzzle, speed, damage, owner, order);
    return reinterpret_cast<HomingCluster*>(cluster);
}
