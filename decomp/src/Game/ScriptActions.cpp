#include "Game/ScriptActions.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiMover.hpp"
#include "Game/Atat.hpp"
#include "Game/Atst.hpp"
#include "Game/CraftUpgrades.hpp"
#include "Game/CraftSelect.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Flock.hpp"
#include "Game/Level.hpp"
#include "Game/ObjAtpt.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Script.hpp"
#include "Game/Sounds.hpp"
#include "Game/Stats.hpp"
#include "Game/TechUpgrade.hpp"
#include "Game/Voice.hpp"
#include "Game/Weapons.hpp"
#include "Game/Wingmen.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

struct ObjAtpt;

extern const TypeInfo lbl_80093C1C;     // WObject
extern const TypeInfo lbl_80093C24;     // AI
extern const TypeInfo lbl_80093C34;     // AIMOVE
extern const TypeInfo lbl_80093C44;     // OBJflock
extern const TypeInfo lbl_80093C5C;     // OBJatat
extern const TypeInfo lbl_80093C6C;     // OBJatst
extern const TypeInfo lbl_80093C7C;     // OBJatpt
extern const TypeInfo lbl_80093C8C;     // OBJtechUpgrade
extern const TypeInfo lbl_80093C94;     // OBJcraftSelect

// where the first three numbers stand among the others is a guess

enum {
    kMaxTargets = 20,
    kVTable = 0x80          // where a WObject has its table, for the casts
};

// Stands for dynamic_cast. AiMove is a part farther inside, so the result is no address of the whole object there.
#define CAST(T, object, to, from) reinterpret_cast<T*>(fn_8004DDF8(object, kVTable, &to, &from, 0))

static inline LevelObject* FindLevelObject(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF)) return nullptr;
    return gLevel.mData->mObjects[(number & 0xFFFF) - 1];
}

// This one expects that a number has an object.
static inline LevelObject* FindLevelObject(u32 number, u8 type) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF)) return nullptr;
    LevelObject* const object = gLevel.mData->mObjects[(number & 0xFFFF) - 1];
    return object->mClass == type ? object : nullptr;
}

// Sends the target after its victims: the first with 0, the others with 1. Without any, a flock gets something else.
bool ScriptAttackTarget(const ScriptAttack* action, u32, const ScriptContext* context) {
    ObjectId id;
    if (fn_7FC96B84(&id, 1, action->mTarget, context) != 1) return false;
    s32 i;
    AiObject* ai;
    if (!ObjectById(id) || !(ai = CAST(AiObject, ObjectById(id), lbl_80093C24, lbl_80093C1C))) return false;

    ObjectId victims[kMaxTargets];
    const s32 count = fn_7FC96B84(victims, kMaxTargets, action->mVictim, nullptr);
    if (count <= 0) {
        ObjFlock* const flock = CAST(ObjFlock, ObjectById(id), lbl_80093C44, lbl_80093C1C);
        if (flock) {
            FlockForgetTarget(flock);
            LevelObject* unused;
            fn_7FC96C0C(&unused, 1, action->mTarget, context);
        }
        return false;
    }
    for (i = 0; i < count; i++) ai->mTable->x54_(ai, i == 0 ? 0 : 1, victims[i]);
    return false;
}

bool ScriptSetPath(const ScriptFollowPath* action, u32, const ScriptContext* context) {
    ObjectId id;
    if (fn_7FC96B84(&id, 1, action->mTarget, context) != 1) return false;
    AiObject* const ai = CAST(AiObject, ObjectById(id), lbl_80093C24, lbl_80093C1C);
    if (ai) {
        LevelObject* const path = FindLevelObject(action->mPath, 3);
        if (path) {
            const LevelMovement* const movement = LevelObjectMovement(ai->mRecord);
            if (movement) {
                const LevelSpeed* const speed = LevelObjectSpeed(ai->mRecord);
                f32 start;
                if (speed)
                    start = speed->mSpeed;
                else
                    start = 30.0f;
                AiMove* const move = CAST(AiMove, ai, lbl_80093C34, lbl_80093C24);
                if (move && move->mState->mMover)
                    AiMoverSetPath(move->mState->mMover, reinterpret_cast<const LevelPath*>(path), start, movement->mStart,
                                   movement->x0c_, movement->x10_, 75.0f);
            }
        }
    }
    return false;
}

bool ScriptCanSee(const ScriptSees* condition, u32, const ScriptContext* context) {
    ObjectId id;
    LevelObject* record;
    if (fn_7FC96C0C(&record, 1, condition->mTarget, context) != 1) return condition->mWanted == 0;
    const WObject* object;
    if ((id = LevelObjectFirst(record, nullptr)) == kNoObject || !(object = ObjectById(id))) return condition->mWanted == 0;
    const WObject* other;
    if (fn_7FC96B84(&id, 1, condition->mOther, context) != 1 || !(other = ObjectById(id)))
        return condition->mWanted == 0;
    const LevelSight* const sight = LevelObjectSight(record);
    if (!sight) return condition->mWanted == 0;

    Vec3 way;
    VecSub(&way, &other->mPlace.mPos, &object->mPlace.mPos);
    const f32 distance = fn_7FC90D50(&way);
    if (distance <= 0.0f || distance >= sight->mRange) return condition->mWanted == 0;
    if (VecDot(reinterpret_cast<const Vec3*>(object->mPlace.mAxes[2]), &way) <
        fn_80053884(0.017453292f * sight->mAngle))
        return condition->mWanted == 0;
    return condition->mWanted != 0;
}

bool ScriptDestroyObject(const ScriptDestroy* action, u32, const ScriptContext* context) {
    ObjectId id;
    if (fn_7FC96B84(&id, 1, action->mTarget, context) != 1) return false;
    AiObject* const ai = CAST(AiObject, ObjectById(id), lbl_80093C24, lbl_80093C1C);
    if (!ai) return false;

    HitInfo hit;            // the amount is left unset
    hit.x00_ = -1;
    hit.mShooter = kNoObject;
    hit.mSide = 0;
    if (action->mHow == 1)
        hit.mKind = 9;
    else if (action->mHow == 2)
        hit.mKind = 10;
    else
        hit.mKind = 8;
    hit.mWhere = nullptr;
    hit.mDirection = nullptr;
    HitObject(&hit, ai);
    return false;
}

bool ScriptChangeSide(const ScriptSetSide* action, u32, const ScriptContext* context) {
    LevelObject* targets[kMaxTargets];
    const s32 count = fn_7FC96C0C(targets, kMaxTargets, action->mTarget, context);
    for (s32 i = 0; i < count; i++) {
        LevelInstance* cursor;
        for (ObjectId id = LevelObjectFirst(targets[i], &cursor); id != kNoObject; id = LevelObjectNext(&cursor)) {
            WObject* const object = ObjectById(id);
            if (!object) continue;
            AiObject* const ai = CAST(AiObject, object, lbl_80093C24, lbl_80093C1C);
            if (!ai) continue;
            s32 side;       // left unset for any other value
            switch (action->mSide) {
            case ScriptSetSide::kSide2: side = 2; break;
            case ScriptSetSide::kSide1: side = 1; break;
            case ScriptSetSide::kSide3: side = 3; break;
            }
            AiObjectChangeSide(ai, side);
        }
    }
    return false;
}

bool ScriptChangeHealth(const ScriptHealth* action, u32, const ScriptContext* context) {
    LevelObject* targets[kMaxTargets];
    const s32 count = fn_7FC96C0C(targets, kMaxTargets, action->mTarget, context);
    ObjectId id;
    for (s32 i = 0; i < count; i++) {
        LevelInstance* cursor;
        for (id = LevelObjectFirst(targets[i], &cursor); id != kNoObject; id = LevelObjectNext(&cursor)) {
            WObject* const object = ObjectById(id);
            if (!object) continue;
            AiObject* const ai = CAST(AiObject, object, lbl_80093C24, lbl_80093C1C);
            if (!ai) continue;
            s32 amount;     // unset without mCompute, and then what the register held
            if (action->mCompute) {
                amount = LevelObjectHealth(targets[i]);
                if (amount <= 0) continue;
                amount = amount * action->mPercent / 100;
            }
            if (!action->mHeal) {
                if (action->mUpTo) amount = ai->mHealth - amount;
                if (amount > 0) HurtObject(id, amount, kNoObject);
            } else {
                if (action->mUpTo) amount -= ai->mHealth;
                if (amount > 0) ai->mHealth += amount;
            }
        }
    }
    return false;
}

// Hurts everything around the target, the farther away the less.
bool ScriptMakeBlast(const ScriptBlast* action, u32, const ScriptContext* context) {
    LevelObject* record;
    LevelInstance* instance;
    ObjectId center;
    const WObject* object;
    if (fn_7FC96C0C(&record, 1, action->mTarget, context) > 0 &&
        (center = LevelObjectFirst(record, &instance)) != kNoObject && (object = ObjectById(center))) {
        const Placement* const place = &object->mPlace;
        HitInfo hit;
        HitClear(&hit);
        const f32 radiusSq = action->mRadius * action->mRadius;
        KindWalk cursor;
        for (ObjectId id = ObjectsFirst(9, &cursor); id != kNoObject; id = ObjectsNext(&cursor)) {
            if (id == center) continue;
            WObject* const other = ObjectById(id);
            if (!other) continue;
            if (!action->mAll && (WObjectIs(other, 1) || WObjectIs(other, 32))) continue;
            Vec3 way;
            VecSub(&way, &other->mPlace.mPos, &place->mPos);
            const f32 inside = radiusSq - VecLengthSq(&way);
            if (!(inside > 0.0f) || !(FAbs(way.y) <= action->mHeight)) continue;
            if (action->mConstant == 1)
                hit.mAmount = action->mAmount;
            else
                hit.mAmount = s32(f32(action->mAmount) * inside);
            if (hit.mAmount > 0) HitObject(&hit, other);
        }
    }
    return false;
}

bool fn_7FC93640(const ScriptValue* action, u32, const ScriptContext* context) {
    s32 i;
    s32 value;
    switch (action->mValue) {
    case 1: value = 1; break;
    case 2: value = 2; break;
    case 3: value = 3; break;
    case 4: value = 4; break;
    case 5: value = 5; break;
    case 6: value = 6; break;
    case 7: value = 7; break;
    case 8: value = 8; break;
    case 9: value = 9; break;
    case 0:
    default: value = 0; break;
    }
    LevelObject* targets[kMaxTargets];
    const s32 count = fn_7FC96C0C(targets, kMaxTargets, action->mTarget, context);
    for (i = 0; i < count; i++) {
        LevelInstance* cursor;
        for (ObjectId id = LevelObjectFirst(targets[i], &cursor); id != kNoObject; id = LevelObjectNext(&cursor)) {
            WObject* const object = ObjectById(id);
            if (!object) continue;
            AiObject* const ai = CAST(AiObject, object, lbl_80093C24, lbl_80093C1C);
            if (ai) ai->mTable->x5c_(ai, 0, value);
        }
    }
    return false;
}

// The other way round: all of the second go after the first.
bool ScriptAllAttack(const ScriptAttack* action, u32, const ScriptContext* context) {
    LevelObject* attackers[kMaxTargets];
    LevelInstance* cursor;
    ObjectId victim;
    if (fn_7FC96B84(&victim, 1, action->mTarget, nullptr) < 1) return false;
    const s32 count = fn_7FC96C0C(attackers, kMaxTargets, action->mVictim, context);
    for (s32 i = 0; i < count; i++) {
        for (ObjectId id = LevelObjectFirst(attackers[i], &cursor); id != kNoObject; id = LevelObjectNext(&cursor)) {
            WObject* const object = ObjectById(id);
            if (!object) continue;
            AiObject* const ai = CAST(AiObject, object, lbl_80093C24, lbl_80093C1C);
            if (ai) ai->mTable->x54_(ai, 1, victim);
        }
    }
    return false;
}

static inline s32 FindTarget(LevelObject** out, const ScriptFollowPath* action, const ScriptContext* context) {
    return fn_7FC96C0C(out, 1, action->mTarget, context);
}

bool ScriptWalkPath(const ScriptFollowPath* action, u32, const ScriptContext* context) {
    LevelObject* targets[1];
    s32 i;
    const s32 count = FindTarget(targets, action, context);
    for (i = 0; i < count; i++) {
        LevelInstance* cursor;
        for (ObjectId id = LevelObjectFirst(targets[i], &cursor); id != kNoObject; id = LevelObjectNext(&cursor)) {
            WObject* const object = ObjectById(id);
            if (!object) continue;
            const LevelObject* const path = FindLevelObject(action->mPath);
            if (!path) continue;
            ObjAtat* const atat = CAST(ObjAtat, object, lbl_80093C5C, lbl_80093C1C);
            if (atat) {
                AtatWait(atat, path);
                continue;
            }
            ObjAtst* const atst = CAST(ObjAtst, object, lbl_80093C6C, lbl_80093C1C);
            if (atst) {
                AtstWait(atst, path);
                continue;
            }
            ObjAtpt* const atpt = CAST(ObjAtpt, object, lbl_80093C7C, lbl_80093C1C);
            if (atpt) fn_7FD04FF8(atpt, path);
        }
    }
    return false;
}

// The number of an event bit without the flag in its highest bit.
static inline s32 EventBit(u8 value) {
    if (value & 0x80) return value & 0x7F;
    if (value == 0x80) return 0;
    return value;
}

// Hands the number of an event bit to whatever moves the target; AiMoverWaitFor does nothing if the bit is set already.
bool ScriptPathFlag(const ScriptValue* action, u32, const ScriptContext* context) {
    s32 i;
    const s32 flag = EventBit(action->mValue);
    if (flag <= 0) return false;
    LevelObject* targets[kMaxTargets];
    const s32 count = fn_7FC96C0C(targets, kMaxTargets, action->mTarget, context);
    for (i = 0; i < count; i++) {
        LevelInstance* cursor;
        for (ObjectId id = LevelObjectFirst(targets[i], &cursor); id != kNoObject; id = LevelObjectNext(&cursor)) {
            WObject* const object = ObjectById(id);
            if (!object) continue;
            const AiMove* const move = CAST(AiMove, object, lbl_80093C34, lbl_80093C1C);
            if (!move) continue;
            const AiMoveState* const state = move->mState;
            if (state && state->x0c_ == 0) AiMoverWaitFor(state->mMover, flag, 0.0f);
        }
    }
    return false;
}

// Moves the targets to one of the lists 49 to 51, now and, through the level object's flags, for those made later.
bool fn_7FC93B1C(const ScriptValue* action, u32, const ScriptContext* context) {
    s32 i;
    s32 list;
    u32 flag;
    switch (action->mValue) {
    case 0:
        list = 49;
        flag = 0x08;
        break;
    case 1:
        list = 50;
        flag = 0x10;
        break;
    default:
        list = 51;
        flag = 0;
        break;
    }
    LevelObject* targets[kMaxTargets];
    const s32 count = fn_7FC96C0C(targets, kMaxTargets, action->mTarget, context);
    for (i = 0; i < count; i++) {
        targets[i]->mFlags = flag | (targets[i]->mFlags & ~0x18);
        LevelInstance* cursor;
        for (ObjectId id = LevelObjectFirst(targets[i], &cursor); id != kNoObject; id = LevelObjectNext(&cursor)) {
            WObject* const object = ObjectById(id);
            if (!object) continue;
            if (WObjectIs(object, 49)) {
                WObjectRemoveKind(object, 49);
                WObjectAddKind(object, list);
            } else if (WObjectIs(object, 50)) {
                WObjectRemoveKind(object, 50);
                WObjectAddKind(object, list);
            } else if (WObjectIs(object, 51)) {
                WObjectRemoveKind(object, 51);
                WObjectAddKind(object, list);
            }
        }
    }
    return false;
}

// Starts something 50 behind the player's craft and a little to one side, turned to where the craft will be.
bool fn_7FC93C84(const ScriptAction* action) {
    const Craft* const craft = gCraftManager.mCraft;
    if (craft->mState != kCraftFlying) return false;
    Placement place;
    Placement aim = craft->mPlace;
    place = aim;
    f32 angle = f32(RandomRange(-10, 10));
    if (angle < 0.0f)
        angle -= 5.0f;
    else
        angle += 5.0f;
    PlacementRotateAxis(&place, 1, angle);
    PlacementRotateAxis(&place, 0, -10.0f);
    VecAddScaled(&place.mPos, &place.mPos, reinterpret_cast<const Vec3*>(place.mAxes[2]), -50.0f);
    PlacementLead(&aim, &place, &aim.mPos, 600.0f);
    PlacementTurnTo(&place, &aim, 6.2831855f);
    fn_7FC6EF8C(&place, 0.65f, 100.0f, 1500.0f, 0, action->mTarget, -1, 1, 0.0f, 0.0f);
    fn_7FD51068(&place);
    return false;
}

bool ScriptAwardUpgrade(const ScriptAward* action) {
    u8 upgrade;
    s32 level;
    switch (action->mUpgrade) {
    case 0: upgrade = 4, level = 1; break;
    case 1: upgrade = 5, level = 1; break;
    case 2: upgrade = 2, level = 1; break;
    case 3: upgrade = 2, level = 2; break;
    case 4: upgrade = 0, level = 1; break;
    case 5: upgrade = 0, level = 2; break;
    case 6: upgrade = 1, level = 1; break;
    case 7: upgrade = 1, level = 2; break;
    case 8: upgrade = 3, level = 1; break;
    case 9: upgrade = 3, level = 2; break;
    case 10: upgrade = 6, level = 1; break;
    default: return false;
    }
    NewUpgradesAdd(upgrade, level);
    const s32 voice = action->mVoice == 0 ? -1 : action->mVoice - 1;
    if (voice >= 0) VoiceEnqueue(voice, 0x40, 0);
    ObjectId id;
    if (fn_7FC96B84(&id, 1, action->mTarget, nullptr) == 1) {
        WObject* const object = ObjectById(id);
        if (object) {
            ObjTechUpgrade* const pickup = CAST(ObjTechUpgrade, object, lbl_80093C8C, lbl_80093C1C);
            if (pickup) ObjTechUpgradeTake(pickup);
        }
    }
    return false;
}

static inline void SetCraftSelect(const LevelObject* record, s32 value) {
    LevelHealth* const health = LevelObjectHealthPart(record);
    if (health) health->x00_ = value;
}

static inline void DeleteInstances(const LevelObject* record) {
    LevelInstance* cursor;
    ObjectId id;
    while ((id = LevelObjectFirst(record, &cursor)) != kNoObject) ObjectDeleteById(id);
}

// Turns a place to change craft off (0) or on (1). 2 and 3 set and clear a byte of it whose use is unknown.
bool ScriptCraftSelect(const ScriptValue* action) {
    LevelCraftSelect* record;
    if (!(record = static_cast<LevelCraftSelect*>(FindLevelObject(action->mTarget, 0))) || record->mKind != LevelCraftSelect::kKind) return false;

    const ObjectId id = LevelObjectFirst(record, nullptr);
    if (id == kNoObject) {
        if (action->mValue == 0) {
            SetCraftSelect(record, 1);
            DeleteInstances(record);
            LevelCraftSelect* partner;
            if ((partner = static_cast<LevelCraftSelect*>(FindLevelObject(record->GetPartner(), 0)))) {
                SetCraftSelect(partner, 1);
                DeleteInstances(partner);
            }
        } else {
            SetCraftSelect(record, 0);
            LevelCraftSelect* partner;
            if ((partner = static_cast<LevelCraftSelect*>(FindLevelObject(record->GetPartner(), 0)))) SetCraftSelect(partner, 0);
        }
        return false;
    }

    ObjCraftSelect* const select = CAST(ObjCraftSelect, ObjectById(id), lbl_80093C94, lbl_80093C1C);
    if (!select) return false;
    if (action->mValue == 1 && select->GetState() == 0)
        CraftSelectSetState(select, 1);
    else if (action->mValue == 0 && select->GetState() != 0)
        CraftSelectSetState(select, 0);
    else if (action->mValue == 2)
        select->mGreen = true;
    else if (action->mValue == 3)
        select->mGreen = false;
    return false;
}
