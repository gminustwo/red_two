#include "Game/ObjStarDestroyer.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Ai.hpp"
#include "Game/AiMover.hpp"
#include "Game/AiObjects.hpp"
#include "Game/AiShared.hpp"
#include "Game/Bolts.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftParts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Flock.hpp"
#include "Game/Game.hpp"
#include "Game/Harvey.hpp"
#include "Game/HeightRay.hpp"
#include "Game/HitSparks.hpp"
#include "Game/IonSparks.hpp"
#include "Game/Level.hpp"
#include "Game/LevelKinds.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjShips.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Progress.hpp"
#include "Game/RayTests.hpp"
#include "Game/RockField.hpp"
#include "Game/Scene.hpp"
#include "Game/Turret.hpp"
#include "Game/Weapons.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"

extern const u32 lbl_7FDD43C8[];        // OBJstarDestBombTarget
extern const u32 lbl_7FDD4444[];        // OBJstarDestroyerDestroyed
extern const u32 lbl_7FDD44F8[];        // OBJsdComDeck
extern const u32 lbl_7FDD45A0[];        // OBJsdShieldGen
extern const u32 lbl_7FDD464C[];        // OBJstarDestroyer
extern const u32 lbl_7FDD46F8[];        // its glow
extern const TypeInfo lbl_80094BDC;     // WObject
extern const TypeInfo lbl_80094BE4;     // AI
extern const TypeInfo lbl_80094BF0;     // OBJstarDestBombTarget
extern const TypeInfo lbl_80094BF8;     // OBJstarDestroyerDestroyed

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

#define CAST(T, object, type) static_cast<T*>(fn_8004DDF8(object, 0x80, &type, &lbl_80094BDC, 0))

// The bones of the engines, and those that the parts of the ship go with
static const u32 kBigEngines[3] = {5, 6, 7};
static const u32 kSmallEngines[4] = {1, 2, 3, 4};
static s32 kGunBones[ObjStarDestroyer::kNumGuns] = {
    20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40,
    41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60};
static s32 kSystemBones[ObjStarDestroyer::kNumSystems] = {8, 15, 13, 14, 12, 9, 11, 10};
static s32 kPartBones[ObjStarDestroyer::kNumParts] = {16, 17, 18, 19};
static GlowParams kBigGlow = {3, 3.5f, 130.0f, 0.002f, 150, 100, 320.0f, 0.3f, 1, 550.0f};
static GlowParams kSmallGlow = {4, 10.5f, 80.0f, 0.0015f, 190, 110, 180.0f, 0.4f, 1, 250.0f};

static f32 lbl_80094BEC = 5.0f;         // what fn_7FD341D0 gets above 1 far from the camera

static inline ObjectId GetId(const Craft* craft) { return craft->mId; }
static inline s32 GetSide(const WObject* object) { return object->mSide; }
static inline bool IsPaused(const WObject* object) { return object->mPaused != 0; }

// ---- The objects as their constructors see them

struct NewDestroyerGlow : NewGlow {
    u8 mKind;

    NewDestroyerGlow() { mTable = lbl_7FDD46F8; }
};
CHECK_SIZEOF(NewDestroyerGlow, sizeof(StarDestroyerGlow));
struct NewStarDestroyer : NewAi {
    TABLE(NewStarDestroyer)
    u8 x10c_[0xF8];
    NewDestroyerGlow mGlow;
    NewDestroyerGlow mSecondGlow;
    NewLoopSound mSound;

    NewStarDestroyer() { SET_TABLE(lbl_7FDD464C); }
};
CHECK_SIZEOF(NewStarDestroyer, sizeof(ObjStarDestroyer));
struct NewSdShieldGen : NewSimpleAi {
    TABLE(NewSdShieldGen)
    s32 mWhich;
    NewLoopSound mSound;

    NewSdShieldGen() { SET_TABLE(lbl_7FDD45A0); }
};
CHECK_SIZEOF(NewSdShieldGen, sizeof(ObjSdShieldGen));
struct NewSdComDeck : NewSimpleAi {
    TABLE(NewSdComDeck)

    NewSdComDeck() { SET_TABLE(lbl_7FDD44F8); }
};
CHECK_SIZEOF(NewSdComDeck, sizeof(ObjSimpleAi));
struct NewStarDestroyerDestroyed : NewAi {
    TABLE(NewStarDestroyerDestroyed)
    u8 x10c_[0x70];

    NewStarDestroyerDestroyed() { SET_TABLE(lbl_7FDD4444); }
};
CHECK_SIZEOF(NewStarDestroyerDestroyed, sizeof(ObjStarDestroyerDestroyed));
struct NewBombTarget : NewAi {
    TABLE(NewBombTarget)
    u8 x10c_[0xC];

    NewBombTarget() { SET_TABLE(lbl_7FDD43C8); }
};
CHECK_SIZEOF(NewBombTarget, sizeof(ObjStarDestBombTarget));

static inline LevelObject* LevelObjectOf(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF) != 0) return nullptr;
    LevelObject* const object = gLevel.mData->mObjects[(number & 0xFFFF) - 1];
    if (object->mClass == 0) return object;
    return nullptr;
}

// The number of a shield generator on its ship
static inline void SetWhich(ObjectId id, s32 which) {
    ObjSdShieldGen* const shield = static_cast<ObjSdShieldGen*>(ObjectById(id));
    if (shield) shield->mWhich = which;
}

// ---- The star destroyer

WObject* ObjStarDestroyerNew() {
    NewStarDestroyer* const ship = new NewStarDestroyer;
    return reinterpret_cast<WObject*>(ship);
}

void ObjStarDestroyerDestroy(ObjStarDestroyer* ship) {
    s32 i;
    if (gGame.mMission == kMissionRazor && gGame.x21a_ && gGame.mWon) {
        for (i = 0; i < 64; i++) fn_7FD581E8(&gProgress, i, (ship->mLost[i >> 5] & 1 << (i & 31)) != 0);
    }
    RaysRemoveObject(ship->mRays);
    fn_7FC7650C(&ship->mGlow);
    fn_7FC7650C(&ship->mSecondGlow);
    for (i = 0; i < ObjStarDestroyer::kNumParts; i++) {
        if (ObjectById(ship->mParts[i])) ObjectDeleteById(ship->mParts[i]);
    }
    for (i = 0; i < ObjStarDestroyer::kNumSystems; i++) {
        if (ObjectById(ship->mSystems[i])) ObjectDeleteById(ship->mSystems[i]);
    }
    for (i = 0; i < ObjStarDestroyer::kNumGuns; i++) {
        if (ObjectById(ship->mGuns[i])) ObjectDeleteById(ship->mGuns[i]);
    }
    fn_7FD4E02C(&ship->mSound);
    AiObjectDestroy(ship);
    AiMoveDestroy(&ship->mMoving);
    ModelDelete(ship->mModel);
    DeleteObject(ship);
}

bool ObjStarDestroyerInit(ObjStarDestroyer* ship, const LevelStarDestroyer* record) {
    long i;
    AiObjectAddKinds(ship, record, 1, 3, 2, false);
    WObjectAddKind(ship, 8);
    WObjectAddKind(ship, 9);
    WObjectAddKind(ship, 0x29);
    WObjectAddKind(ship, 0x2B);
    WObjectAddKind(ship, 0x22);
    WObjectAddKind(ship, RangeKind(record->mFlags));
    PlacementReset(&ship->mPlace);
    ship->mModel = ModelNew("stardest", 0);
    WObjectAddKind(ship, 0x37);
    ship->mGlow.mKind = 1;
    fn_7FC76410(&ship->mGlow, 6, ship->mModel);
    ship->mSecondGlow.mKind = 0;
    fn_7FC76410(&ship->mSecondGlow, 6, ship->mModel);
    AiObjectInit(ship, ship, record);
    AiMoveInit(&ship->mMoving, ship, record);
    ModelPoseFor(ship, ship->mModel);
    fn_7FD4DFC8(&ship->mSound, 0x121, 0x7F, false, true);
    for (i = 0; i < ObjStarDestroyer::kNumParts; i++) ship->mParts[i] = kNoObject;
    for (i = 0; i < ObjStarDestroyer::kNumSystems; i++) ship->mSystems[i] = kNoObject;
    for (i = 0; i < ObjStarDestroyer::kNumGuns; i++) ship->mGuns[i] = kNoObject;
    const u32 systems = LevelNextOfKind(kObjSdIonCannon, 0);
    if (LevelObjectOf(systems))
        SpawnAtBones(ship->mSystems, systems, ship->mModel, &ship->mPlace, kSystemBones, ObjStarDestroyer::kNumSystems);
    ship->mParts[0] = SpawnAtBone(record->mParts[0], ship->mModel, &ship->mPlace, kPartBones[0]);
    SetWhich(ship->mParts[0], 0);
    ship->mParts[1] = SpawnAtBone(record->mParts[1], ship->mModel, &ship->mPlace, kPartBones[1]);
    SetWhich(ship->mParts[1], 1);
    ship->mParts[2] = SpawnAtBone(record->mParts[2], ship->mModel, &ship->mPlace, kPartBones[2]);
    SetWhich(ship->mParts[2], 2);
    ship->mParts[3] = SpawnAtBone(record->mParts[3], ship->mModel, &ship->mPlace, kPartBones[3]);
    SpawnAtBones(ship->mGuns, record->mGuns, ship->mModel, &ship->mPlace, kGunBones, ObjStarDestroyer::kNumGuns);
    ship->mRays = RaysAddObject(ship);
    BoltsAddSolid(ship->mId);
    ship->mLost[0] = ship->mLost[1] = 0;
    return true;
}

const u32* StarDestroyerGlowBones(StarDestroyerGlow* glow) { return glow->mKind ? kBigEngines : kSmallEngines; }

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjStarDestroyer* ObjStarDestroyerDelete(ObjStarDestroyer* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD464C);
        CloseAi(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}

static inline void MoveParts(ObjStarDestroyer* ship) {
    RaysMoveObject(ship, ship->mRays);
    MoveToBones(ship->mParts, ship->mModel, &ship->mPlace, kPartBones, ObjStarDestroyer::kNumParts);
    MoveToBones(ship->mSystems, ship->mModel, &ship->mPlace, kSystemBones, ObjStarDestroyer::kNumSystems);
    MoveToBones(ship->mGuns, ship->mModel, &ship->mPlace, kGunBones, ObjStarDestroyer::kNumGuns);
}

static inline void SetLost(ObjStarDestroyer* ship, s32 number) { ship->mLost[number >> 5] |= 1 << (number & 31); }

void ObjStarDestroyerUpdate(ObjStarDestroyer* ship) {
    Placement place;
    const Vec3 last = ship->mPlace.mPos;
    if (!(ship->mFlags & kObjectAsleep)) AiMoveUpdate(&ship->mMoving, gObjectDelta);
    if (fn_7FC90B08(&ship->mPlace.mPos, &last) > 0.0f) MoveParts(ship);
    for (s32 i = 0; i < ObjStarDestroyer::kNumSystems; i++) {
        if (ship->mSystems[i] == kNoObject) continue;
        WObject* const object = ObjectById(ship->mSystems[i]);
        if (object) {
            const AiObject* const part = CAST(AiObject, object, lbl_80094BE4);
            if (part && part->mHealth > 0) continue;
        }
        SetLost(ship, i);
    }
    for (s32 i = 0; i < ObjStarDestroyer::kNumGuns; i++) {
        if (ship->mGuns[i] == kNoObject) continue;
        WObject* const object = ObjectById(ship->mGuns[i]);
        if (object) {
            const AiObject* const part = CAST(AiObject, object, lbl_80094BE4);
            if (part && part->mHealth > 0) continue;
        }
        SetLost(ship, ObjStarDestroyer::kNumSystems + i);
    }
    ModelBonePlace(&place, ship->mModel, &ship->mPlace, 6);
    fn_7FD4E088(&ship->mSound, &place, 0x7F);
    if (gGame.mMission == kMissionRazor) fn_7FC7F524(&ship->mPlace.mPos, "stardest");
    ObjStarDestroyerBurnPlayer(ship);
    // Among the asteroids the rocks that it flies into break.
    ObjectSphere sphere;
    if (gGame.mMission == kMissionAsteroids && 0.0f != gObjectDelta && ship->mTable->FindSphere(ship, &sphere)) {
        RayHit where;
        f32 length = ship->mPlace.x3c_ * gObjectDelta;
        if (length < 0.1f) length = 1.0f;
        if (RocksTrace(&ship->mPlace.mPos, &ship->mPlace.mAxis.z, length, 8, &where, sphere.mRadius)) {
            HitInfo hit;
            HitClear(&hit);
            hit.x00_ = -1;
            hit.mShooter = kNoObject;
            hit.mSide = 0;
            hit.mKind = 0;
            hit.mAmount = 200;
            hit.mWhere = &where;
            hit.mDirection = nullptr;
            HitObjectId(&hit, where.mObject);
        }
    }
}

s32 ObjStarDestroyerDamage(ObjStarDestroyer* ship, const HitInfo* hit) {
    if (hit->mWhere) {
        Placement place;
        Vec3 way;
        const Placement* shooter = ObjectPlace(hit->x00_);
        if (shooter)
            VecNeg(&way, &shooter->mAxis.z);
        else if (hit->mWhere)
            way = hit->mWhere->mNormal;
        else
            VecNeg(&way, &ship->mPlace.mAxis.z);
        PlacementAlong(&place, &way, &ship->mPlace);
        PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
        PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
        place.mPos = hit->mWhere->mSpot;
        HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
        ExplosionAdd(&hit->mWhere->mSpot, false, true, 1.0f, 0.0f, 8.0f);
        fn_7FD50AFC(hit);
        if (RandomUpTo(100) < 40) {
            VecSub(&way, &gObjectCamera->mPlace.mPos, &place.mPos);
            fn_7FC90D50(&way);
            PlacementAlong(&place, &way, &ship->mPlace);
            place.mPos = hit->mWhere->mSpot;
            DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
        }
    }
    return -1;
}

void ObjStarDestroyerBurnPlayer(ObjStarDestroyer* ship) {
    if (!gCraftManager.mCraft) return;
    for (u32 i = 0; i < 3; i++) {
        Vec3 way, engine;
        ModelBonePos(&engine, ship->mModel, &ship->mPlace, kBigEngines[i]);
        VecSub(&way, &gCraftManager.mCraft->mPlace.mPos, &engine);
        if (fn_7FC90A9C(&way) > 100.0f) continue;
        const f32 amount = 120.0f * gObjectDelta;
        HitInfo hit;
        HitClear(&hit);
        hit.mWhere = nullptr;
        hit.mShooter = ship->mId;
        hit.mSide = GetSide(ship);
        hit.x00_ = -1;
        hit.mKind = 0;
        hit.mAmount = s32(amount);
        hit.mDirection = nullptr;
        HitObjectId(&hit, GetId(gCraftManager.mCraft));
        break;
    }
}

void ObjStarDestroyerUpdateAsleep(ObjStarDestroyer* ship) {
    MoveParts(ship);
    Placement place;
    ModelBonePlace(&place, ship->mModel, &ship->mPlace, 6);
    fn_7FD4E088(&ship->mSound, &place, 0x7F);
}

bool ObjStarDestroyerX44(ObjStarDestroyer*) { return true; }

s32 ObjStarDestroyerSceneCue(ObjStarDestroyer* ship, u32 r4, u32 cue, u32 value, f32 time) {
    return fn_7FD56A6C(ship, r4, cue, value, -1, time);
}

void StarDestroyerPauseList(const ObjectId* objects, s32 count, bool pause) {
    for (s32 i = 0; i < count; i++) {
        if (objects[i] == kNoObject) continue;
        WObject* const object = ObjectById(objects[i]);
        if (!object) continue;
        if (pause && IsPaused(object)) continue;
        if (!pause && !IsPaused(object)) continue;
        object->mPaused += pause ? 1 : -1;
    }
}

void ObjStarDestroyerPauseParts(ObjStarDestroyer* ship) {
    const bool pause = IsPaused(ship);
    StarDestroyerPauseList(ship->mParts, ObjStarDestroyer::kNumParts, pause);
    StarDestroyerPauseList(ship->mSystems, ObjStarDestroyer::kNumSystems, pause);
    StarDestroyerPauseList(ship->mGuns, ObjStarDestroyer::kNumGuns, pause);
}

void ObjStarDestroyerDraw(ObjStarDestroyer* ship, s32 pass) {
    Mtx34 matrix;
    PlacementMatrix(&ship->mPlace, &matrix);
    switch (pass) {
    case 1: {
        ModelCorners box;
        ship->mTable->GetBox(ship, &box);
        fn_7FD341D0(lbl_80096200, fn_7FD2A018(&matrix, &box, 400.0f, 550.0f, lbl_80094BEC));
        ship->xdc_ = ModelDraw(ship->mModel, 0, &matrix, 0, 0.0f);
        fn_7FD341D0(lbl_80096200, 1.0f);
        break;
    }
    case 2:
        if (ship->xdc_) {
            fn_7FC7618C(&ship->mGlow, &ship->mPlace, pass);
            fn_7FC7618C(&ship->mSecondGlow, &ship->mPlace, pass);
        }
        break;
    case 5: ModelDraw(ship->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
    }
}

bool ObjSdShieldGenLoad(LevelObject* record) {
    record->mFlags |= 4;
    return false;
}

WObject* ObjSdShieldGenNew() {
    NewSdShieldGen* const shield = new NewSdShieldGen;
    return reinterpret_cast<WObject*>(shield);
}

void ObjSdShieldGenDestroy(ObjSdShieldGen* shield) {
    fn_7FD4E02C(&shield->mSound);
    fn_7FD8B464(shield);
    DeleteObject(shield);
}

bool ObjSdShieldGenInit(ObjSdShieldGen* shield, const LevelObject* record) {
    if (!fn_7FD8B4C4(shield, record, 2, true, nullptr)) return false;
    return true;
}

ObjSdShieldGen* ObjSdShieldGenDelete(ObjSdShieldGen* shield, s16 how) {
    if (shield) {
        SetTable(shield, 0x80, lbl_7FDD45A0);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(shield));
        if (how > 0) WObjectFree(shield);
    }
    return shield;
}

void ObjSdShieldGenDraw(ObjSdShieldGen* shield, s32 pass) {
    PlacementMatrix(&shield->mPlace, &shield->mMatrix);
    switch (pass) {
    case 0: ModelShadow(shield->mModel, &shield->mMatrix, shield->xdc_, 1.0f); break;
    case 1: shield->xdc_ = ModelDraw(shield->mModel, 0, &shield->mMatrix, 0, 0.0f); break;
    case 5: ModelDraw(shield->mModel, 0, &shield->mMatrix, kDrawMirrored, 0.0f); break;
    }
}

bool ObjSdShieldGenWreck(ObjSdShieldGen* shield, const HitInfo* hit) {
    AiFace(shield)->DeathSound(hit);
    AiFace(shield)->DeathEffect(hit);
    if (!ObjSimpleAiRuin(shield, nullptr)) return false;
    if (shield->mWhich != 2) {
        FireParams fire;
        FireParamsReset(&fire);
        fire.mSpeed = 30.0f;
        fire.mRate = 1.0f;
        fire.mRingTo = 10.0f;
        fire.mLife = 2.0f;
        fire.mSize = 15.0f;
        fire.mSpread = 10.0f;
        // The same bone for both.
        FireStart(&fire, nullptr, shield->mId, shield->mWhich == 0 ? 1 : 1, false);
        fn_7FD4DFC8(&shield->mSound, 0x11F, 0x7F, false, true);
    }
    return true;
}

void ObjSdShieldGenUpdate(ObjSdShieldGen* shield) {
    ObjSimpleAiUpdate(shield);
    fn_7FD4E088(&shield->mSound, &shield->mPlace, 0x7F);
}

// Ion cannons make the other weapons count twice.
s32 ObjSdShieldGenDamage(ObjSdShieldGen* shield, HitInfo* hit) {
    if (shield->mStunTime > 0.0f) {
        const s32 amount = hit->mAmount;
        hit->mAmount = amount * 2;
        const s32 left = ObjSimpleAiDamage(shield, hit);
        hit->mAmount = amount;
        return left;
    }
    return ObjSimpleAiDamage(shield, hit);
}

bool ObjSdShieldGenStunned(ObjSdShieldGen* shield, HitInfo*) {
    IonSparksAdd(shield->mId, 0, true);
    return true;
}

void ObjSdShieldGenDeathSound(ObjSdShieldGen* shield, const HitInfo*) { fn_7FD512F8(0x11E, &shield->mPlace, 0); }

bool ObjSdComDeckLoad(LevelObject* record) {
    record->mFlags |= 4;
    return false;
}

WObject* ObjSdComDeckNew() {
    NewSdComDeck* const deck = new NewSdComDeck;
    return reinterpret_cast<WObject*>(deck);
}

void ObjSdComDeckDestroy(ObjSimpleAi* deck) {
    fn_7FD8B464(deck);
    DeleteObject(deck);
}

bool ObjSdComDeckInit(ObjSimpleAi* deck, const LevelObject* record) {
    if (!fn_7FD8B4C4(deck, record, 2, true, nullptr)) return false;
    return true;
}

ObjSimpleAi* ObjSdComDeckDelete(ObjSimpleAi* deck, s16 how) {
    if (deck) {
        SetTable(deck, 0x80, lbl_7FDD44F8);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(deck));
        if (how > 0) WObjectFree(deck);
    }
    return deck;
}

void ObjSdComDeckDraw(ObjSimpleAi* deck, s32 pass) {
    PlacementMatrix(&deck->mPlace, &deck->mMatrix);
    switch (pass) {
    case 0: ModelShadow(deck->mModel, &deck->mMatrix, deck->xdc_, 1.0f); break;
    case 1: deck->xdc_ = ModelDraw(deck->mModel, 0, &deck->mMatrix, 0, 0.0f); break;
    case 5: ModelDraw(deck->mModel, 0, &deck->mMatrix, kDrawMirrored, 0.0f); break;
    }
}

bool ObjSdComDeckWreck(ObjSimpleAi* deck, const HitInfo* hit) {
    AiFace(deck)->DeathSound(hit);
    AiFace(deck)->DeathEffect(hit);
    if (!ObjSimpleAiRuin(deck, nullptr)) return false;
    FireParams fire;
    FireParamsReset(&fire);
    fire.mSpeed = 24.0f;
    fire.mRate = 0.7f;
    fire.mRingTo = 5.0f;
    fire.mLife = 1.6f;
    fire.mSize = 15.0f;
    fire.mSpread = 10.0f;
    FireStart(&fire, nullptr, deck->mId, 1, false);
    return true;
}

void ObjSdComDeckDeathSound(ObjSimpleAi* deck, const HitInfo*) { fn_7FD512F8(0x120, &deck->mPlace, 0); }

ObjStarDestroyerDestroyed* ObjStarDestroyerDestroyedDelete(ObjStarDestroyerDestroyed* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD4444);
        CloseAi(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}

static s32 kDestroyedMoreBones[ObjStarDestroyerDestroyed::kNumMoreParts] = {9,  10, 11, 23, 12, 13, 22, 27,
                                                                                 25, 24, 26, 21, 20, 19, 18};
// Flags of the progress: that this part was destroyed. Those of mParts are 0 to 7.
static u8 kMorePartFlags[ObjStarDestroyerDestroyed::kNumMoreParts] = {27, 28, 30, 33, 34, 35, 36, 37,
                                                                           38, 39, 40, 45, 46, 47, 48};
static s32 kDestroyedBones[ObjStarDestroyerDestroyed::kNumParts] = {5, 6, 7, 8, 4, 1, 3, 2};

// The lists 0x31 and 0x33 of objects: a target is in the first one while it can be bombed, a guess.
WObject* ObjStarDestroyerDestroyedNew() {
    NewStarDestroyerDestroyed* const ship = new NewStarDestroyerDestroyed;
    return reinterpret_cast<WObject*>(ship);
}

void ObjStarDestroyerDestroyedDestroy(ObjStarDestroyerDestroyed* ship) {
    RaysRemoveObject(ship->mRays);
    for (s32 i = 0; i < ObjStarDestroyerDestroyed::kNumParts; i++) {
        if (ObjectById(ship->mParts[i])) ObjectDeleteById(ship->mParts[i]);
    }
    for (s32 i = 0; i < ObjStarDestroyerDestroyed::kNumMoreParts; i++) {
        if (ObjectById(ship->mMoreParts[i])) ObjectDeleteById(ship->mMoreParts[i]);
    }
    for (s32 i = 0; i < ObjStarDestroyerDestroyed::kNumTargets; i++) {
        if (ObjectById(ship->mTargets[i])) ObjectDeleteById(ship->mTargets[i]);
    }
    AiObjectDestroy(ship);
    ModelDelete(ship->mModel);
    DeleteObject(ship);
}

bool ObjStarDestroyerDestroyedInit(ObjStarDestroyerDestroyed* ship, LevelStarDestroyerDestroyed* record) {
    AiObjectAddKinds(ship, record, 1, 3, 2, false);
    WObjectAddKind(ship, 8);
    WObjectAddKind(ship, 9);
    WObjectAddKind(ship, 0x29);
    WObjectAddKind(ship, 0x2B);
    WObjectAddKind(ship, 0x22);
    WObjectAddKind(ship, RangeKind(record->mFlags));
    PlacementReset(&ship->mPlace);
    ship->mModel = ModelNew(record->mModel, 0);
    WObjectAddKind(ship, 0x37);
    reinterpret_cast<LevelHealth*>(record->x58_)->mFull = 100;
    AiObjectInit(ship, ship, record);
    ModelPoseFor(ship, ship->mModel);
    for (long i = 0; i < ObjStarDestroyerDestroyed::kNumParts; i++) ship->mParts[i] = kNoObject;
    for (long i = 0; i < ObjStarDestroyerDestroyed::kNumMoreParts; i++) ship->mMoreParts[i] = kNoObject;
    const u32 parts = LevelNextOfKind(kObjSdIonCannon2, 0);
    if (LevelObjectOf(parts))
        SpawnAtBones(ship->mParts, parts, ship->mModel, &ship->mPlace, kDestroyedBones, ObjStarDestroyerDestroyed::kNumParts);
    SpawnAtBones(ship->mMoreParts, record->mMoreParts, ship->mModel, &ship->mPlace, kDestroyedMoreBones,
                 ObjStarDestroyerDestroyed::kNumMoreParts);
    ship->mRays = RaysAddObject(ship);
    BoltsAddSolid(ship->mId);
    for (s32 i = 0; i < ObjStarDestroyerDestroyed::kNumTargets; i++) {
        gObjectPriority = 14;
        ObjStarDestBombTarget* const target = ObjBombTargetNew();
        ObjBombTargetInit(target, ship, i);
        ship->mTargets[i] = GetId(target);
    }
    ship->mDone = false;
    ship->mPartsWait = 2;
    if (record->mPlane != -1) {
        Vec3 a, b, c;
        ModelBonePos(&a, ship->mModel, &ship->mPlace, 28);
        ModelBonePos(&b, ship->mModel, &ship->mPlace, 29);
        ModelBonePos(&c, ship->mModel, &ship->mPlace, 30);
        AiSharedSetPlane(&gAiShared, record->mPlane, &a, &b, &c, GetId(ship));
    }
    return true;
}

void ObjStarDestroyerDestroyedUpdate(ObjStarDestroyerDestroyed* ship) {
    int i;
    AiObjectUpdate(ship);
    RaysMoveObject(ship, ship->mRays);
    if (ship->mPartsWait > 0 && --ship->mPartsWait <= 0) {
        for (i = 0; i < ObjStarDestroyerDestroyed::kNumParts; i++) {
            if (fn_7FD581AC(&gProgress, i)) HurtObject(ship->mParts[i], 10000, kNoObject);
        }
        for (i = 0; i < ObjStarDestroyerDestroyed::kNumMoreParts; i++) {
            if (fn_7FD581AC(&gProgress, kMorePartFlags[i])) HurtObject(ship->mMoreParts[i], 10000, kNoObject);
        }
    }
    if (!ship->mDone) {
        if (WObjectIs(ship, 0x31)) {
            WObjectRemoveKind(ship, 0x31);
            WObjectAddKind(ship, 0x33);
            for (i = 0; i < ObjStarDestroyerDestroyed::kNumTargets; i++) {
                if (ship->mTargets[i] == kNoObject) continue;
                WObject* const target = ObjectById(ship->mTargets[i]);
                if (target && WObjectIs(target, 0x33)) {
                    WObjectRemoveKind(target, 0x33);
                    WObjectAddKind(target, 0x31);
                }
            }
        }
        s32 damage = 0;
        for (i = 0; i < ObjStarDestroyerDestroyed::kNumTargets; i++) {
            if (ship->mTargets[i] == kNoObject) continue;
            WObject* const object = ObjectById(ship->mTargets[i]);
            if (!object) continue;
            const ObjStarDestBombTarget* const target = CAST(ObjStarDestBombTarget, object, lbl_80094BF0);
            if (target) damage += target->mStage * 10;
        }
        if (damage >= 90) {
            // One target stays as a ruin, the others go.
            for (i = 0; i < ObjStarDestroyerDestroyed::kNumTargets; i++) {
                if (ship->mTargets[i] == kNoObject) continue;
                WObject* const object = ObjectById(ship->mTargets[i]);
                if (!object) continue;
                if (!ship->mDone) {
                    ObjStarDestBombTarget* const target = CAST(ObjStarDestBombTarget, object, lbl_80094BF0);
                    if (target) {
                        ObjBombTargetSetStage(target, ObjStarDestBombTarget::kLastStage);
                        AiObjectRemoveKinds(target);
                        if (WObjectIs(target, 0x31)) {
                            WObjectRemoveKind(object, 0x31);
                            WObjectAddKind(object, 0x33);
                        }
                        ship->mDone = true;
                        continue;
                    }
                }
                ObjectDeleteById(ship->mTargets[i]);
                ship->mTargets[i] = kNoObject;
            }
        }
        ship->mHealth = 100 - damage;
    } else {
        ship->mHealth = 0;
    }
}

void ObjStarDestroyerDestroyedUpdateAsleep(ObjStarDestroyerDestroyed* ship) {
    RaysMoveObject(ship, ship->mRays);
    MoveToBones(ship->mTargets, 0, &ship->mPlace, nullptr, ObjStarDestroyerDestroyed::kNumTargets);
    MoveToBones(ship->mParts, ship->mModel, &ship->mPlace, kDestroyedBones, ObjStarDestroyerDestroyed::kNumParts);
    MoveToBones(ship->mMoreParts, ship->mModel, &ship->mPlace, kDestroyedMoreBones,
                ObjStarDestroyerDestroyed::kNumMoreParts);
}

s32 ObjStarDestroyerDestroyedDamage(ObjStarDestroyerDestroyed* ship, const HitInfo* hit) {
    if (hit->mWhere) {
        FlocksHit(hit);
        Placement place;
        Vec3 way;
        const Placement* shooter = ObjectPlace(hit->x00_);
        if (shooter)
            VecNeg(&way, &shooter->mAxis.z);
        else if (hit->mWhere)
            way = hit->mWhere->mNormal;
        else
            VecNeg(&way, &ship->mPlace.mAxis.z);
        PlacementAlong(&place, &way, &ship->mPlace);
        PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
        PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
        place.mPos = hit->mWhere->mSpot;
        HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
        ExplosionAdd(&hit->mWhere->mSpot, false, true, 1.0f, 0.0f, 8.0f);
        fn_7FD50AFC(hit);
        if (RandomUpTo(100) < 40) {
            VecSub(&way, &gObjectCamera->mPlace.mPos, &place.mPos);
            fn_7FC90D50(&way);
            PlacementAlong(&place, &way, &ship->mPlace);
            place.mPos = hit->mWhere->mSpot;
            DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
        }
    }
    return -1;
}

s32 ObjStarDestroyerDestroyedPassHit(ObjStarDestroyerDestroyed* ship, HitInfo* hit, ObjectId target) {
    if (ship->mDone) {
        hit->mAmount = -hit->mAmount;
        return HitObjectId(hit, target);
    }
    int i;
    s32 least = 0;
    ObjStarDestBombTarget* best = nullptr;
    for (i = 0; i < ObjStarDestroyerDestroyed::kNumTargets; i++) {
        if (ship->mTargets[i] == kNoObject) continue;
        WObject* const object = ObjectById(ship->mTargets[i]);
        if (!object) continue;
        ObjStarDestBombTarget* const other = CAST(ObjStarDestBombTarget, object, lbl_80094BF0);
        if (!other) continue;
        const s32 damage = ObjStarDestBombTarget::kStageHealth - other->mHealth +
                           other->mStage * ObjStarDestBombTarget::kStageHealth;
        if (!best || damage < least) {
            least = damage;
            best = other;
        }
    }
    if (best) {
        hit->mAmount = -hit->mAmount;
        return HitObject(hit, best);
    }
    return -1;
}

void ObjStarDestroyerDestroyedDraw(ObjStarDestroyerDestroyed* ship, s32 pass) {
    Mtx34 matrix;
    const f32 y = ship->mPlace.mPos.y;
    ship->mPlace.mPos.y += HeightSink(ship->mPlace.mPos.x, ship->mPlace.mPos.z);
    PlacementMatrix(&ship->mPlace, &matrix);
    ship->mPlace.mPos.y = y;
    switch (pass) {
    case 1: ship->xdc_ = ModelDraw(ship->mModel, 0, &matrix, 0, 0.0f); break;
    case 2: break;
    case 5: ModelDraw(ship->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
    }
}

ObjStarDestBombTarget* ObjBombTargetDelete(ObjStarDestBombTarget* target, s16 how) {
    if (target) {
        SetTable(target, 0x80, lbl_7FDD43C8);
        CloseAi(reinterpret_cast<ObjectFront*>(target));
        if (how > 0) WObjectFree(target);
    }
    return target;
}

void ObjBombTargetUpdate(ObjStarDestBombTarget* target) {
    AiObjectUpdate(target);
    RaysMoveObject(target, target->mRays);
}

void ObjBombTargetDraw(ObjStarDestBombTarget* target, s32 pass) {
    if (target->mShip != kNoObject) {
        const WObject* const ship = ObjectById(target->mShip);
        if (ship && IsPaused(ship)) return;
    }
    Mtx34 matrix;
    const f32 y = target->mPlace.mPos.y;
    target->mPlace.mPos.y += HeightSink(target->mPlace.mPos.x, target->mPlace.mPos.z);
    PlacementMatrix(&target->mPlace, &matrix);
    target->mPlace.mPos.y = y;
    switch (pass) {
    case 3: ModelDraw(target->mModel, 0, &matrix, 0x98, 0.0f); break;
    case 1: target->xdc_ = ModelDraw(target->mModel, 0, &matrix, 0, 0.0f); break;
    case 5: ModelDraw(target->mModel, 0, &matrix, kDrawMirrored, 0.0f); break;
    }
}

// A bomb first goes to the ship, which picks the target; it comes back with the amount below 0.
s32 ObjBombTargetDamage(ObjStarDestBombTarget* target, HitInfo* hit) {
    if (hit->mKind != 4) return -1;
    if (hit->mAmount > 0) {
        WObject* const object = ObjectById(target->mShip);
        if (object) {
            ObjStarDestroyerDestroyed* const ship = CAST(ObjStarDestroyerDestroyed, object, lbl_80094BF8);
            if (ship) return ObjStarDestroyerDestroyedPassHit(ship, hit, target->mId);
        }
    } else {
        hit->mAmount = -hit->mAmount;
    }
    s32 left;
    if (target->mHealth > 0)
        left = ObjectDamage(target, hit);
    else
        left = -1;
    AiFace(target)->HitEffect(hit);
    if (left == 0) {
        AiFace(target)->DeathSound(hit);
        if (!AiFace(target)->Wreck(hit)) {
            ObjectDelete(target);
            return 0;
        }
    } else {
        AiFace(target)->HitSound(hit);
    }
    return left;
}

static const char* kTargetModels[3][ObjStarDestBombTarget::kLastStage] = {
    {"gfxStaD_NonD_01", "gfxStaD_D1_01", "gfxStaD_D2_01", "gfxStaD_D3_01"},
    {"gfxStaD_NonD_02", "gfxStaD_D1_02", "gfxStaD_D2_02", "gfxStaD_D3_02"},
    {"gfxStaD_NonD_03", "gfxStaD_D1_03", "gfxStaD_D2_03", "gfxStaD_D3_03"}};

ObjStarDestBombTarget* ObjBombTargetNew() {
    NewBombTarget* const target = new NewBombTarget;
    return reinterpret_cast<ObjStarDestBombTarget*>(target);
}

void ObjBombTargetDestroy(ObjStarDestBombTarget* target) {
    RaysRemoveObject(target->mRays);
    AiObjectDestroy(target);
    if (target->mModel) {
        ModelDelete(target->mModel);
        target->mModel = 0;
    }
    DeleteObject(target);
}

bool ObjBombTargetInit(ObjStarDestBombTarget* target, const ObjStarDestroyerDestroyed* ship, s32 which) {
    target->mSide = 2;
    WObjectAddKind(target, 0x1D);
    WObjectAddKind(target, 8);
    WObjectAddKind(target, 9);
    WObjectAddKind(target, 0x33);
    AiObjectInit(target, target, nullptr);
    target->mPlace = ship->mPlace;
    target->mShip = ship->mId;
    target->mWhich = which;
    target->mStage = 0;
    target->mHealth = ObjStarDestBombTarget::kStageHealth;
    target->mModel = ModelNew(kTargetModels[which][0], 0);
    ModelPoseFor(target, target->mModel);
    target->mRays = RaysAddObject(target);
    return true;
}

// The model it gets is that of the stage before.
void ObjBombTargetSetStage(ObjStarDestBombTarget* target, s32 stage) {
    if (target->mStage == stage) return;
    const char* const model =
        stage < ObjStarDestBombTarget::kLastStage ? kTargetModels[target->mWhich][target->mStage] : "gfxStaD_04";
    ModelDelete(target->mModel);
    target->mModel = ModelNew(model, 0);
    ModelPoseFor(target, target->mModel);
    ModelSetShadow(target->mModel, 0, kShadowDetailed | kShadowShared);
    target->mStage = stage > ObjStarDestBombTarget::kLastStage ? ObjStarDestBombTarget::kLastStage : stage;
    target->mHealth = target->mStage < ObjStarDestBombTarget::kLastStage ? ObjStarDestBombTarget::kStageHealth : 0;
    if (target->mStage == ObjStarDestBombTarget::kLastStage) AiObjectSetBehavior(target, 3);
}

bool ObjBombTargetWreck(ObjStarDestBombTarget* target, const HitInfo* hit) {
    AiFace(target)->DeathEffect(hit);
    if (target->mStage < ObjStarDestBombTarget::kLastStage - 1) ObjBombTargetSetStage(target, target->mStage + 1);
    return true;
}

void ObjBombTargetHitSound(ObjStarDestBombTarget*, const HitInfo* hit) { fn_7FD50AFC(hit); }

void ObjBombTargetDeathSound(ObjStarDestBombTarget* target, const HitInfo*) {
    fn_7FD50CF8(&target->mPlace, 0x1A6, 0xFFFF);
}

void ObjBombTargetHitEffect(ObjStarDestBombTarget* target, const HitInfo* hit) {
    Placement place;
    Vec3 way;
    HIT_WAY(way, hit);
    PlacementAlong(&place, &way, &target->mPlace);
    PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
    PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
    HIT_POS(at, target, hit);
    place.mPos = at;
    HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
    ExplosionAdd(&place.mPos, false, true, 1.0f, 0.0f, 8.0f);
    if (RandomUpTo(100) < 40) {
        VecSub(&way, &gObjectCamera->mPlace.mPos, &place.mPos);
        fn_7FC90D50(&way);
        PlacementAlong(&place, &way, &target->mPlace);
        HIT_POS(from, target, hit);
        place.mPos = from;
        DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
    }
}

void ObjBombTargetDeathEffect(ObjStarDestBombTarget* target, const HitInfo* hit) {
    Placement place;
    Vec3 way;
    ObjectSphere sphere;
    target->mTable->FindSphere(target, &sphere);
    fn_7FC7C718(GetId(target), &target->mPlace.mPos, true, true, 2.0f * sphere.mRadius, 0.1f * sphere.mRadius,
                2.0f + RandomFloatUpTo(0.5f));
    fn_7FC7C910(target->mId, &target->mPlace.mPos, 5, 10, true, true, 0.5f * sphere.mRadius, sphere.mRadius,
                1.5f * sphere.mRadius, 0.4f * sphere.mRadius, 1.5f);
    const Vec3* const at = HitSpot(hit->mWhere, target);
    VecSub(&way, &gObjectCamera->mPlace.mPos, at);
    fn_7FC90D50(&way);
    PlacementAlong(&place, &way, &target->mPlace);
    DebrisThrow(&place, RandomRange(20, 30), 10000.0f, 1.0f, 2.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
}

const GlowParams* StarDestroyerGlowParams(StarDestroyerGlow* glow) { return glow->mKind ? &kBigGlow : &kSmallGlow; }
