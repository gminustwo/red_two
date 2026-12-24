#include "Game/Ai.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/IonSparks.hpp"
#include "Game/LevelKinds.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Script.hpp"
#include "Game/Weapons.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

const f32 kTwoPi = 6.2831855f;

extern const TypeInfo gTypeWObjectOfAi;
extern const TypeInfo gTypeAi;

static inline void RunScript(u32 script, const LevelObject* record) {
    ScriptRun(reinterpret_cast<void*>(script + u32(record)), true, const_cast<LevelObject*>(record),
              const_cast<LevelObject*>(record));
}

void AiObjectAddKinds(AiObject* object, const LevelObject* record, s32 targetClass, s32 behavior, s32 side, bool noBehavior) {
    LevelBehavior* found;
    if (record && (found = static_cast<LevelBehavior*>(fn_7FC21C18(record))) != nullptr) {
        switch (found->mSide) {
        case 0: object->mSide = 2; break;
        case 1: object->mSide = 1; break;
        case 2: object->mSide = 3; break;
        default: object->mSide = 0; break;
        }
        if (!noBehavior) {
            switch (found->mBehavior) {
            case 0: object->mBehaviorNode = WObjectAddKind(object, kKindBehavior0); break;
            case 1: object->mBehaviorNode = WObjectAddKind(object, kKindBehavior1); break;
            case 2: object->mBehaviorNode = WObjectAddKind(object, kKindBehavior2); break;
            case 3: object->mBehaviorNode = WObjectAddKind(object, kKindBehavior3); break;
            default: object->mBehaviorNode = -1; break;
            }
        } else {
            object->mBehaviorNode = -1;
        }
    } else {
        object->mSide = side;
        switch (behavior) {
        case 0: object->mBehaviorNode = WObjectAddKind(object, kKindBehavior0); break;
        case 1: object->mBehaviorNode = WObjectAddKind(object, kKindBehavior1); break;
        case 2: object->mBehaviorNode = WObjectAddKind(object, kKindBehavior2); break;
        case 3: object->mBehaviorNode = WObjectAddKind(object, kKindBehavior3); break;
        default: object->mBehaviorNode = -1; break;
        }
    }
    switch (object->mSide) {
    case 1:
        switch (targetClass) {
        case 0: object->mSideNode = WObjectAddKind(object, kKindSide1Air); break;
        case 1: object->mSideNode = WObjectAddKind(object, kKindSide1Ground); break;
        case 2: object->mSideNode = WObjectAddKind(object, kKindSide1Third); break;
        default: object->mSideNode = -1; break;
        }
        break;
    case 2:
        switch (targetClass) {
        case 0: object->mSideNode = WObjectAddKind(object, kKindSide2Air); break;
        case 1: object->mSideNode = WObjectAddKind(object, kKindSide2Ground); break;
        case 2: object->mSideNode = WObjectAddKind(object, kKindSide2Third); break;
        default: object->mSideNode = -1; break;
        }
        break;
    case 3: object->mSideNode = WObjectAddKind(object, kKindSide3); break;
    case 0:
    default: object->mSideNode = -1; break;
    }
}

void AiObjectSetBehavior(AiObject* object, s32 behavior) {
    if (object->mBehaviorNode != 0xFFFFFFFF) WObjectRemoveNode(object, object->mBehaviorNode);
    object->mBehaviorNode = -1;
    switch (behavior) {
    case 0: object->mBehaviorNode = WObjectAddKind(object, kKindBehavior0); break;
    case 1: object->mBehaviorNode = WObjectAddKind(object, kKindBehavior1); break;
    case 2: object->mBehaviorNode = WObjectAddKind(object, kKindBehavior2); break;
    case 3: object->mBehaviorNode = WObjectAddKind(object, kKindBehavior3); break;
    }
}

static inline s32 SideKind(AiObject* object) { return WObjectKindOf(object, object->mSideNode); }
static inline void RemoveSideKind(AiObject* object) { WObjectRemoveNode(object, object->mSideNode); }

void AiObjectChangeSide(AiObject* object, s32 side) {
    if (side == object->mSide) return;
    object->mSide = side;
    if (object->mSideNode == 0xFFFFFFFF) return;
    const s32 old = SideKind(object);
    RemoveSideKind(object);
    s32 kind;                           // left unset if the old kind is none of these
    switch (side) {
    case 2:
        switch (old) {
        case kKindSide1Air: kind = kKindSide2Air; break;
        case kKindSide1Ground: kind = kKindSide2Ground; break;
        case kKindSide1Third: kind = kKindSide2Third; break;
        case kKindSide3: kind = kKindSide2Third; break;
        }
        break;
    case 1:
        switch (old) {
        case kKindSide2Air: kind = kKindSide1Air; break;
        case kKindSide2Ground: kind = kKindSide1Ground; break;
        case kKindSide2Third: kind = kKindSide1Third; break;
        case kKindSide3: kind = kKindSide1Third; break;
        }
        break;
    case 3: kind = kKindSide3; break;
    }
    object->mSideNode = WObjectAddKind(object, kind);
    for (AiGun* gun = object->mGuns; gun; gun = gun->mNext) AiSeekerNewSide(gun);
}

void AiObjectInit(AiObject* object, WObject* self, const LevelObject* record) {
    object->mSelf = self;
    object->mGuns = nullptr;
    object->mRecord = record;
    object->mRays = nullptr;
    object->mIonShield = 0;
    object->mStunTime = 0.0f;
    object->mImmortal = 0;
    object->mGroup = nullptr;
    if (object->mRecord) {
        fn_7FC22824(&object->mPlace, record);
        if (object->mRecord->mFlags & 0x400000) object->mImmortal = 1;
        const LevelHealth* health = LevelObjectHealthPart(object->mRecord);
        if (health) {
            if (health->mRandom > 0)
                object->mHealth = health->mFull + RandomUpTo(health->mRandom);
            else
                object->mHealth = health->mFull;
            object->mIonShield = health->mIonShield;
        } else {
            object->mHealth = 100;
        }
    } else {
        object->mHealth = 100;
    }
    StatsObjectAdded(&gStats, reinterpret_cast<const ObjectBase*>(object), reinterpret_cast<const LevelRecord*>(record));
}

void AiObjectAddGun(AiObject* object, AiGun* gun) {
    gun->mNext = object->mGuns;
    object->mGuns = gun;
}

void AiObjectDestroy(AiObject* object) {
    for (AiGun* gun = object->mGuns; gun; gun = gun->mNext) gSeekerTurns[gun->mTurn]--;
    if (object->mRecord) LevelObjectRemoveInstance(const_cast<LevelObject*>(object->mRecord), object->mId);
    const LevelGroup* group = reinterpret_cast<const LevelGroup*>(object->mGroup);
    if (group && object->mGroup->mKind == kObjGroup) {
        const u32 counter = group->mCounter;
        const u32 number = counter & 0xFFFF;
        if (number != 0 && number != 0xFFFF && (counter >> 16 & 0xFF) == 4) lbl_7FDE82A4[number]--;
    }
}

void AiObjectUpdate(AiObject* object) {
    if (object->mHealth <= 0 && object->mStunTime > 0.0f) object->mStunTime = 0.0f;
    if (object->mStunTime > 0.0f) {
        if ((object->mStunTime -= gObjectDelta) <= 0.0f) {
            object->mStunTime = 0.0f;
            object->mTable->Recover(object);
            if (object->mRecord) {
                const LevelHealth* health = LevelObjectHealthPart(object->mRecord);
                if (health && health->mRecoverScript) RunScript(health->mRecoverScript, object->mRecord);
            }
        }
    } else if (object->mHealth > 0) {
        for (AiGun* gun = object->mGuns; gun; gun = gun->mNext) AiGunUpdate(gun, gObjectDelta);
    }
}

void AiObjectRemoveKinds(AiObject* object) {
    if (WObjectIs(object, kKindSide2Air)) WObjectRemoveKind(object, kKindSide2Air);
    if (WObjectIs(object, kKindSide2Ground)) WObjectRemoveKind(object, kKindSide2Ground);
    if (WObjectIs(object, kKindSide2Third)) WObjectRemoveKind(object, kKindSide2Third);
    if (WObjectIs(object, kKindSide1Air)) WObjectRemoveKind(object, kKindSide1Air);
    if (WObjectIs(object, kKindSide1Ground)) WObjectRemoveKind(object, kKindSide1Ground);
    if (WObjectIs(object, kKindSide1Third)) WObjectRemoveKind(object, kKindSide1Third);
    if (WObjectIs(object, kKindBehavior0)) WObjectRemoveKind(object, kKindBehavior0);
    if (WObjectIs(object, kKindBehavior1)) WObjectRemoveKind(object, kKindBehavior1);
    if (WObjectIs(object, kKindBehavior2)) WObjectRemoveKind(object, kKindBehavior2);
    if (WObjectIs(object, kKindBehavior3)) WObjectRemoveKind(object, kKindBehavior3);
    if (WObjectIs(object, kKind29)) WObjectRemoveKind(object, kKind29);
}

static inline s32 Smaller(s32 a, s32 b) { return a > b ? b : a; }

static inline s32 Side(const WObject* object) { return object->mSide; }
static inline u32 BehaviorNode(const AiObject* object) { return object->mBehaviorNode; }
static inline const LevelHealth* HealthPart(const AiObject* object) { return LevelObjectHealthPart(object->mRecord); }

s32 ObjectDamage(AiObject* object, HitInfo* hit) {
    WObject* shooter = ObjectById(hit->mShooter);
    if (shooter && Side(object) == Side(shooter)) return -1;
    if (shooter && hit->mShooter == gCraftManager.mCraft->mId && Side(object) != 0) gStats.mHits++;
    if (hit->mKind == 2) {
        if ((object->mIonShield -= hit->mAmount) <= 0 && object->mRecord) {
            const LevelHealth* health = HealthPart(object);
            if (health) {
                const bool stunned = object->mStunTime > 0.0f;
                if (health->mIonShield == 0) {
                    object->mIonShield = 150;
                    object->mStunTime = 0.25f;
                } else {
                    if (0.0f == (object->mStunTime = health->mStunTime)) object->mStunTime = 1e8f;
                    object->mIonShield = health->mIonShield;
                }
                if (stunned) return -1;
                if (health->mStunScript) RunScript(health->mStunScript, object->mRecord);
                if (!object->mTable->Stunned(object, hit)) IonSparksAdd(object->mId, kIonBlue, true);
            }
        }
        return -1;
    }
    s32 amount;
    if (hit->mKind > 7) {
        amount = object->mHealth;
    } else {
        const s32 most = hit->mAmount;
        const s32 health = object->mHealth;
        amount = Smaller(most, health);
    }
    if (amount && (object->mHealth -= amount) == 0) {
        if (object->mImmortal == 0 || object->mImmortal == 1) {
            if (object->mRecord) {
                const LevelHealth* health = HealthPart(object);
                if (health && health->mDeathScript) RunScript(health->mDeathScript, object->mRecord);
            }
            if (BehaviorNode(object) != 0xFFFFFFFF) WObjectRemoveNode(object, BehaviorNode(object));
            object->mBehaviorNode = -1;
            StatsObjectDestroyed(&gStats, reinterpret_cast<const ObjectBase*>(object),
                                 reinterpret_cast<const LevelRecord*>(object->mRecord), hit);
        }
        if (object->mImmortal == 1) {
            const LevelHealth* health;
            if (object->mRecord && (health = HealthPart(object)) != nullptr)
                object->mHealth = health->mFull;
            else
                object->mHealth = 1000;
            object->mImmortal = 2;
        }
    }
    return object->mHealth;
}

void AiObjectAddTarget(AiObject* object, bool more, ObjectId target) {
    for (AiGun* gun = object->mGuns; gun; gun = gun->mNext) {
        if (!more) AiSeekerClear(gun);
        MissileTarget one;
        one.mObject = target;
        one.mPoint = -1;
        AiSeekerAddTarget(gun, &one);
    }
}

void AiObjectAddTargetKind(AiObject* object, bool more, s32 kind) {
    for (AiGun* gun = object->mGuns; gun; gun = gun->mNext) {
        if (!more) AiSeekerClear(gun);
        AiSeekerAddKind(gun, kind);
    }
}

void AiObjectSetSight(AiObject* object, bool more, u32 kinds) {
    for (AiGun* gun = object->mGuns; gun; gun = gun->mNext) {
        if (!more) AiSeekerClear(gun);
        AiSeekerSetSight(gun, kinds);
    }
}

bool AiObjectStunned(AiObject*, HitInfo*) { return false; }

void AiObjectRecover(AiObject*) {}

static inline f32 PositiveAngle(f32 y, f32 x) {
    f32 angle = fn_80053680(y, x);
    if (angle < 0.0f) angle += kTwoPi;
    return angle;
}

void PlacementEuler(const Placement* place, f32* roll, f32* pitch, f32* heading) {
    const f32 up = fn_7FC8DCF4(place->mAxis.z.y);
    const f32 level = fn_80053884(up);
    f32 around;
    f32 angle;
    f32 tilt;
    if (level != 0.0f) {
        const f32 scale = 1.0f / level;
        around = angle = fn_80053680(place->mAxis.z.x * scale, place->mAxis.z.z * scale);
        if (angle < 0.0f) around += kTwoPi;
        tilt = fn_80053680(place->mAxis.x.y * scale, place->mAxis.y.y * scale);
    } else {
        const f32 x = place->mAxis.x.x + 2.0f * place->mAxis.y.z;
        const f32 y = place->mAxis.x.z + 2.0f * place->mAxis.y.x;
        around = angle = fn_80053680(y, x);
        if (angle < 0.0f) around += kTwoPi;
        tilt = 0.0f;
    }
    if (around != 0.0f) around = kTwoPi - around;
    tilt = -tilt;
    if (tilt < 0.0f) tilt += kTwoPi;
    *heading = around;
    *pitch = up;
    *roll = tilt;
}

static inline LevelObject* FindLevelObject(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF)) return nullptr;
    LevelObject* object = gLevel.mData->mObjects[(number & 0xFFFF) - 1];
    if (object->mClass == 0) return object;
    return nullptr;
}

bool SpawnAtBones(ObjectId* out, u32 number, ModelHandle model, const Placement* place, const s32* bones, s32 count) {
    s32 i;
    LevelObject* object = FindLevelObject(number);
    if (object) {
        object->mFlags |= 0x10000;
        for (i = 0; i < count; i++) {
            Placement at;
            ModelBonePlace(&at, model, place, bones[i]);
            object->mPos = at.mPos;
            PlacementAngles(&at, &object->mAngles);
            VecScale(&object->mAngles, &object->mAngles, 57.29578f);
            out[i] = LevelObjectSpawn(object);
        }
        return true;
    }
    for (i = 0; i < count; i++) out[i] = kNoObject;
    return false;
}

ObjectId SpawnAtBone(u32 number, ModelHandle model, const Placement* place, s32 bone) {
    LevelObject* object = FindLevelObject(number);
    if (object) {
        object->mFlags |= 0x10000;
        Placement at;
        ModelBonePlace(&at, model, place, bone);
        object->mPos = at.mPos;
        PlacementAngles(&at, &object->mAngles);
        VecScale(&object->mAngles, &object->mAngles, 57.29578f);
        return LevelObjectSpawn(object);
    }
    return kNoObject;
}

void MoveToBones(const ObjectId* objects, ModelHandle model, const Placement* place, const s32* bones, s32 count) {
    for (s32 i = 0; i < count; i++) {
        if (objects[i] == kNoObject) continue;
        WObject* object = ObjectById(objects[i]);
        if (!object) continue;
        AiObject* ai = static_cast<AiObject*>(fn_8004DDF8(object, 0x80, &gTypeAi, &gTypeWObjectOfAi, 0));
        if (!ai) continue;
        if (!model) {
            object->mPlace = *place;
        } else {
            Placement at;
            ModelBonePlace(&at, model, place, bones[i]);
            object->mPlace = at;
        }
        if (ai->mRays) RaysMoveObject(ai, ai->mRays);
    }
}

void PassHit(ObjectId id, s32 amount, const HitInfo* hit) {
    WObject* object;
    if (id == kNoObject || (object = ObjectById(id)) == nullptr) return;
    HitInfo own = *hit;
    own.mAmount = amount;
    own.mDirection = nullptr;
    own.mSide = 0;
    HitObject(&own, object);
}

void HurtObject(ObjectId id, s32 amount, ObjectId shooter) {
    WObject* object;
    if (id == kNoObject || (object = ObjectById(id)) == nullptr) return;
    HitInfo hit;
    hit.x00_ = shooter;
    hit.mShooter = shooter;
    hit.mSide = 0;
    hit.mKind = 0;
    hit.mWhere = nullptr;
    hit.mDirection = nullptr;
    hit.mAmount = amount;
    HitObject(&hit, object);
}
