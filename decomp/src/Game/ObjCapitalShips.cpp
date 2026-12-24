#ifndef __MWERKS__
#define OWN_CALL [[clang::noinline]]    // the game's compiler expands three levels of constructors and calls the fourth
#define AI_CALLED OWN_CALL
#else
#define OWN_CALL
#endif

#include "Game/ObjCapitalShips.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/Harvey.hpp"
#include "Game/HitSparks.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjShips.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/RockField.hpp"
#include "Game/ShotFlash.hpp"
#include "Game/Weapons.hpp"
#include "System/Random.hpp"
#include "System/Runtime.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDD4018[];        // OBJcapitalShip
extern const u32 lbl_7FDD3F20[];        // OBJrebelCruiser
extern const u32 lbl_7FDD3DE8[];        // OBJrebelCruiserIson
extern const u32 lbl_7FDD3CAC[];        // OBJblockadeRunner
extern const u32 lbl_7FDD3BDC[];        // OBJblockadeRunnerSlaveGun
extern const u32 lbl_7FDD3AF0[];        // OBJrebelTransport
extern const u32 lbl_7FDD39B4[];        // OBJcalamariCruiser
extern const u32 lbl_7FDD3874[];        // OBJcalamariHeadquarter
extern const u32 lbl_7FDD36F0[];        // OBJimperialTanker, with the one of its GlowLights
extern const u32 lbl_7FDD3D88[];        // the blockade runner's glow
extern const u32 lbl_7FDD4008[], lbl_7FDD3EC4[];        // the glows of the two rebel cruisers
extern const u32 lbl_7FDD3BCC[], lbl_7FDD3A90[];        // of the rebel transport and the calamari cruiser
extern const u32 lbl_7FDD3954[], lbl_7FDD3810[];        // of the headquarter and the tanker
extern const u32 lbl_7FDC3AAC[];        // lights in general

extern bool gRunnerGunPivotKnown[2][2];  // by the variant and which of them
extern Vec3 gRunnerGunPivots[2][2];
extern const TypeInfo lbl_80094AFC;     // WObject
extern const TypeInfo lbl_80094B18;     // OBJblockadeRunnerSlaveGun

#define Face(ship) reinterpret_cast<CapitalFace*>(ship)

// The bones of the engines
static const u32 kRebelCruiserEngines[] = {2, 3, 4, 5, 6, 7, 8};
static const u32 kRebelCruiserIsonEngines[] = {2, 3, 4, 5, 6, 7, 8};
static const u32 kBlockadeRunnerEngines0[] = {15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25};
static const u32 kBlockadeRunnerEngines1[] = {15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25};
static const u32 kTransportSmallEngines[] = {2, 3, 4, 5};
static const u32 kTransportEngines[] = {6, 7, 8, 9, 10, 11};
static const u32 kCalamariCruiserEngines1[] = {1, 2, 9};
static const u32 kCalamariCruiserEngines0[] = {3, 4, 6, 7, 8, 5};
static const u32 kHeadquarterEngines1[] = {1, 2, 3, 4};
static const u32 kHeadquarterEngines0[] = {5, 6, 7, 8};
static const u32 kTankerEngines0[] = {1, 2};
static const u32 kTankerEngines1[] = {3};
static const u32 kTankerEngines2[] = {4, 5};

// And of the muzzles
static const s32 kSlaveGunMuzzles[2][2][2] = {{{10, 11}, {4, 5}}, {{10, 11}, {4, 5}}};
static const s32 kCalamariCruiserMuzzles[6] = {10, 11, 12, 13, 14, 15};
static const s32 kHeadquarterMuzzles[11] = {9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19};

// The small lights of the tanker
static const GlowGroup kTankerLights[ImperialTanker::kNumGlowGroups] = {
    {3, kGlowWhite, kGlowBlinkOff, 0.8f, 0.0f, 0.08f, 0.12f, -0.98f, 1.0f, 1.75f, 1.5f, 0.0f},
    {3, kGlowRed, kGlowBlinkRandom, 1.0f, 0.0f, 0.03f, 0.06f, -0.98f, 1.0f, 3.5f, 1.5f, 0.0f},
    {1, kGlowYellow, kGlowBlinkOn, 1.5f, 0.01f, 0.12f, 0.25f, -0.98f, 1.0f, 1.75f, 1.5f, 0.0f}};
static const u32 kTankerLightBones0[] = {8, 13, 14};
static const u32 kTankerLightBones1[] = {9, 10, 11};
extern const u32 kTankerLightBones2[1];    // 12

// ---- The ships as their constructors see them

struct NewCapital : NewMoving, NewEngineSound {      // a base class: it comes before the table
    TABLE(NewCapital)

    NewCapital() { SET_TABLE(lbl_7FDD4018); }
};
CHECK_SIZEOF(NewCapital, sizeof(CapitalShip));
struct NewCapitalGlow : NewGlow {
    u8 mKind;

    NewCapitalGlow(const u32* table) { mTable = table; }
};
CHECK_SIZEOF(NewCapitalGlow, sizeof(CapitalGlow));
struct NewCruiserGlow : NewGlow {
    NewCruiserGlow(const u32* table) { mTable = table; }
};
struct NewRebelCruiser : NewCapital {
    TABLE(NewRebelCruiser)
    NewCruiserGlow mGlow;

    NewRebelCruiser() : mGlow(lbl_7FDD4008) { SET_TABLE(lbl_7FDD3F20); }
};
CHECK_SIZEOF(NewRebelCruiser, sizeof(RebelCruiser));
struct NewRebelCruiserIson : NewCapital {
    TABLE(NewRebelCruiserIson)
    NewCruiserGlow mGlow;

    NewRebelCruiserIson() : mGlow(lbl_7FDD3EC4) { SET_TABLE(lbl_7FDD3DE8); }
};
struct NewRunnerGlow : NewGlow {
    s32 mVariant;

    NewRunnerGlow() { mTable = lbl_7FDD3D88; }
};
CHECK_SIZEOF(NewRunnerGlow, sizeof(BlockadeRunnerGlow));
struct NewBlockadeRunner : NewCapital {
    TABLE(NewBlockadeRunner)
    NewRunnerGlow mGlow;
    u8 x450_[0x1C];

    NewBlockadeRunner() { SET_TABLE(lbl_7FDD3CAC); }
};
CHECK_SIZEOF(NewBlockadeRunner, sizeof(BlockadeRunner));
struct NewRunnerSlaveGun : NewTurret {
    TABLE(NewRunnerSlaveGun)
    u8 x348_[0xC];

    NewRunnerSlaveGun() { SET_TABLE(lbl_7FDD3BDC); }
};
CHECK_SIZEOF(NewRunnerSlaveGun, sizeof(SlaveGun));
struct NewRebelTransport : NewCapital {
    TABLE(NewRebelTransport)
    NewCapitalGlow mGlow;
    NewCapitalGlow mSmallGlow;
    bool mNoFade;

    NewRebelTransport() : mGlow(lbl_7FDD3BCC), mSmallGlow(lbl_7FDD3BCC) { SET_TABLE(lbl_7FDD3AF0); }
};
CHECK_SIZEOF(NewRebelTransport, sizeof(RebelTransport));
struct NewCalamariCruiser : NewCapital {
    TABLE(NewCalamariCruiser)
    NewCapitalGlow mGlow;
    NewCapitalGlow mSecondGlow;
    u8 x6a4_[0xB8];

    NewCalamariCruiser() : mGlow(lbl_7FDD3A90), mSecondGlow(lbl_7FDD3A90) { SET_TABLE(lbl_7FDD39B4); }
};
CHECK_SIZEOF(NewCalamariCruiser, sizeof(CalamariCruiser));
struct NewCalamariHeadquarter : NewCapital {
    TABLE(NewCalamariHeadquarter)
    NewCapitalGlow mGlow;
    NewCapitalGlow mSecondGlow;
    u8 x6a4_[0xB8];

    NewCalamariHeadquarter() : mGlow(lbl_7FDD3954), mSecondGlow(lbl_7FDD3954) { SET_TABLE(lbl_7FDD3874); }
};

struct TankerGlow {
    u8 x000_[0x24C];
    const u32* mTable;
    u8 mKind;

    void SetTables() {
        mTable = lbl_7FDBF40C;
        mTable = lbl_7FDD3810;
    }
};
CHECK_SIZEOF(TankerGlow, sizeof(CapitalGlow));
// The ship is a member here, for the reason that Shuttle.cpp gives.
struct NewImperialTanker {
    NewCapital mShip;
    NewGlowLights mLights;
    TankerGlow mGlow;
    TankerGlow mSecondGlow;
    TankerGlow mThirdGlow;

    NewImperialTanker() {
        mLights.mTable = lbl_7FDC3AAC;
        mLights.mReady = false;
        SetTable(this, 0x80, lbl_7FDD36F0);
        mLights.mTable = lbl_7FDD36F0 + 0xB4 / 4;
        mGlow.SetTables();
        mSecondGlow.SetTables();
        mThirdGlow.SetTables();
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        noexcept { return WObjectNew(size); }
#endif
};
CHECK_SIZEOF(NewImperialTanker, sizeof(ImperialTanker));

bool CapitalShipSetUp(CapitalShip* ship, const LevelObject* record, s32 side, u32 flags, const char* model) {
    switch (side) {
    case 2:
        AiObjectAddKinds(ship, record, 0, 0, side, false);
        WObjectAddKind(ship, 0x29);
        break;
    case 1:
        AiObjectAddKinds(ship, record, 0, 1, side, false);
        WObjectAddKind(ship, 0x2A);
        break;
    default: AiObjectAddKinds(ship, record, 0, 2, side, false); break;
    }
    WObjectAddKind(ship, 8);
    WObjectAddKind(ship, 9);
    WObjectAddKind(ship, 0x2B);
    WObjectAddKind(ship, 0x22);
    WObjectAddKind(ship, 0x35);
    WObjectAddKind(ship, RangeKind(record->mFlags));
    AiMovingInit(ship, "", model ? model : record->mModel, record, 0);
    ship->mRays = RaysAddObject(ship);
    if (flags & kCapitalShadow) {
        WObjectAddKind(ship, 0x34);
        ModelSetShadow(ship->mModel, 0, kShadowDetailed | kShadowShared);
    }
    return true;
}

// These three are also a part of what the ships do.
static inline void UpdateShip(CapitalShip* ship) {
    AiMovingUpdate(ship);
    Face(ship)->UpdateSound();
    RaysMoveObject(ship, ship->mRays);
}
static inline void UpdateShipAsleep(CapitalShip* ship) {
    if (!(ship->mFlags & kObjectSilent)) Face(ship)->UpdateSound();
    AiObjectUpdate(ship);
    ModelPoseFor(ship, ship->mModel);
    RaysMoveObject(ship, ship->mRays);
}
static inline void DrawShip(CapitalShip* ship, s32 pass) {
    Mtx34 matrix;
    PlacementMatrix(&ship->mPlace, &matrix);
    switch (pass) {
    case 0: ModelShadow(ship->mModel, &matrix, ship->xdc_, 1.0f); break;
    case 1: ship->xdc_ = ModelDraw(ship->mModel, 0, &matrix, 0, 0.0f); break;
    case 3: ModelDraw(ship->mModel, 0, &matrix, 0x98, 0.0f); break;
    case 2: break;
    }
}

void CapitalShipUpdate(CapitalShip* ship) { UpdateShip(ship); }

void CapitalShipUpdateAsleep(CapitalShip* ship) { UpdateShipAsleep(ship); }

bool CapitalShipX44(CapitalShip*) { return true; }

s32 CapitalShipSceneCue(CapitalShip* ship, u32 r4, u32 cue, u32 value, f32 time) {
    switch (s32(cue)) {
    case 8:
        if (s32(r4) == 0) {
            ship->mFlags |= kObjectSilent;
            fn_7FD4E1B8(&ship->mEngine);
            return 1;
        }
        if (s32(r4) == 2) {
            ship->mFlags &= ~kObjectSilent;
            fn_7FD4E20C(&ship->mEngine);
            return 3;
        }
        break;
    default: return AiMovingSceneCue(ship, r4, cue, value, time);
    }
    return 0;
}

void CapitalShipUpdateSound(CapitalShip* ship) { fn_7FD4F0B8(&ship->mEngine, &ship->mPlace, 0x7F); }

void CapitalShipDraw(CapitalShip* ship, s32 pass) { DrawShip(ship, pass); }

s32 CapitalShipDamage(CapitalShip* ship, HitInfo* hit) {
    s32 left;
    if (ship->mHealth > 0)
        left = ObjectDamage(ship, hit);
    else
        left = -1;
    Face(ship)->HitEffect(hit);
    if (left == 0) {
        Face(ship)->DeathSound(hit);
        if (!Face(ship)->Wreck(hit)) {
            ObjectDelete(ship);
            return 0;
        }
    } else {
        Face(ship)->HitSound(hit);
    }
    return left;
}

bool CapitalShipWreck(CapitalShip* ship, const HitInfo* hit) {
    Face(ship)->DeathEffect(hit);
    return false;
}

void CapitalShipHitSound(CapitalShip*, const HitInfo* hit) { fn_7FD50AFC(hit); }

void CapitalShipDeathSound(CapitalShip* ship, const HitInfo*) { fn_7FD50CF8(&ship->mPlace, 0x95, 0xFFFF); }

void CapitalShipHitEffect(CapitalShip* ship, const HitInfo* hit) {
    Placement place;
    Vec3 way;
    HIT_WAY(way, hit);
    PlacementAlong(&place, &way, &ship->mPlace);
    PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
    PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
    HIT_POS(at, ship, hit);
    place.mPos = at;
    HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
    ExplosionAdd(&place.mPos, false, true, 1.0f, 0.0f, 8.0f);
    if (RandomUpTo(100) < 40) {
        VecSub(&way, &gObjectCamera->mPlace.mPos, &place.mPos);
        fn_7FC90D50(&way);
        PlacementAlong(&place, &way, &ship->mPlace);
        HIT_POS(from, ship, hit);
        place.mPos = from;
        DebrisThrow(&place, RandomRange(1, 2), 10000.0f, 0.5f, 1.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
    }
}

void CapitalShipDeathEffect(CapitalShip* ship, const HitInfo* hit) {
    Placement place;
    Vec3 way;
    ObjectSphere sphere;
    ship->mTable->FindSphere(ship, &sphere);
    fn_7FC7C718(GetId(ship), &ship->mPlace.mPos, true, true, 2.0f * sphere.mRadius, 0.1f * sphere.mRadius,
                2.0f + RandomFloatUpTo(0.5f));
    fn_7FC7C910(ship->mId, &ship->mPlace.mPos, 5, 10, true, true, 0.5f * sphere.mRadius, sphere.mRadius,
                1.5f * sphere.mRadius, 0.4f * sphere.mRadius, 1.5f);
    const Vec3* const at = HitSpot(hit->mWhere, ship);
    VecSub(&way, &gObjectCamera->mPlace.mPos, at);
    fn_7FC90D50(&way);
    PlacementAlong(&place, &way, &ship->mPlace);
    DebrisThrow(&place, RandomRange(20, 30), 10000.0f, 1.0f, 2.0f, 20.0f, 100.0f, 50.0f, 1.0f, 0.5f);
}

// ---- The rebel cruiser

static GlowParams kRebelCruiserGlow = {7, 1.3f, 54.0f, 0.006f, 150, 180, 130.0f, 0.5f, 1, 200.0f};

WObject* RebelCruiserNew() {
    NewRebelCruiser* const ship = new NewRebelCruiser;
    return reinterpret_cast<WObject*>(ship);
}

void RebelCruiserDestroy(RebelCruiser* ship) {
    fn_7FC7650C(&ship->mGlow);
    fn_7FD4F068(&ship->mEngine);
    RaysRemoveObject(ship->mRays);
    AiMovingDestroy(ship);
}

bool RebelCruiserInit(RebelCruiser* ship, const LevelObject* record) {
    CapitalShipSetUp(ship, record, 1, 0, nullptr);
    fn_7FD4EFD4(&ship->mEngine, 0x127, 0xFFFF, 0x7F, false, 0.0f, 0.0f);
    WObjectAddKind(ship, 0x37);
    fn_7FC76410(&ship->mGlow, 8, ship->mModel);
    return true;
}

const u32* RebelCruiserGlowBones(EngineGlow*) { return kRebelCruiserEngines; }

// The compiler's form of destructors: how > 0 frees the memory as well.
static inline void CloseCapital(ObjectFront* object) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDD4018);
        CloseMoving(reinterpret_cast<AiMovingObject*>(object));
    }
}

CapitalShip* CapitalShipDelete(CapitalShip* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD4018);
        CloseMoving(reinterpret_cast<AiMovingObject*>(reinterpret_cast<ObjectFront*>(ship)));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}

void RebelCruiserUpdateSound(RebelCruiser* ship) {
    Placement place;
    ModelBonePlace(&place, ship->mModel, &ship->mPlace, 5);
    fn_7FD4F0B8(&ship->mEngine, &place, 0x7F);
}

void RebelCruiserDeathSound(RebelCruiser* ship, const HitInfo*) { fn_7FD50CF8(&ship->mPlace, 0x128, 0xFFFF); }

void RebelCruiserUpdate(RebelCruiser* ship) {
    UpdateShip(ship);
    if (gGame.mMission == kMissionEndor || gGame.mMission == kMissionRazor)
        fn_7FC7F524(&ship->mPlace.mPos, "rebelcruiser");
}

void RebelCruiserDraw(RebelCruiser* ship, s32 pass) {
    switch (pass) {
    case 1:
    case 3:
        DrawShip(ship, pass);
        break;
    case 2:
        if (ship->xdc_) {
            fn_7FC7618C(&ship->mGlow, &ship->mPlace, pass);
        }
        break;
    }
}

// ---- Ison's

static GlowParams kRebelCruiserIsonGlow = {7, 1.3f, 54.0f, 0.006f, 150, 180, 130.0f, 0.5f, 1, 200.0f};

WObject* RebelCruiserIsonNew() {
    NewRebelCruiserIson* const ship = new NewRebelCruiserIson;
    return reinterpret_cast<WObject*>(ship);
}

void RebelCruiserIsonDestroy(RebelCruiser* ship) {
    fn_7FC7650C(&ship->mGlow);
    fn_7FD4F068(&ship->mEngine);
    RaysRemoveObject(ship->mRays);
    AiMovingDestroy(ship);
}

bool RebelCruiserIsonInit(RebelCruiser* ship, const LevelObject* record) {
    CapitalShipSetUp(ship, record, 1, 0, nullptr);
    fn_7FD4EFD4(&ship->mEngine, 0x127, 0xFFFF, 0x7F, false, 0.0f, 0.0f);
    WObjectAddKind(ship, 0x37);
    fn_7FC76410(&ship->mGlow, 8, ship->mModel);
    return true;
}

const u32* RebelCruiserIsonGlowBones(EngineGlow*) { return kRebelCruiserIsonEngines; }

void RebelCruiserIsonDeathSound(RebelCruiser* ship, const HitInfo*) { fn_7FD50CF8(&ship->mPlace, 0x128, 0xFFFF); }

void RebelCruiserIsonDraw(RebelCruiser* ship, s32 pass) {
    switch (pass) {
    case 1:
    case 3:
        DrawShip(ship, pass);
        break;
    case 2:
        if (ship->xdc_) {
            fn_7FC7618C(&ship->mGlow, &ship->mPlace, pass);
        }
        break;
    }
}

// ---- The blockade runner and its guns

static GlowParams kBlockadeRunnerGlow = {11, 0.325f, 13.5f, 0.007f, 150, 180, 32.5f, 0.6f, 0, 130.0f};

WObject* BlockadeRunnerNew() {
    NewBlockadeRunner* const ship = new NewBlockadeRunner;
    return reinterpret_cast<WObject*>(ship);
}

bool BlockadeRunnerLoad() {
    SlaveGunLoad();
    return false;
}

void BlockadeRunnerDestroy(BlockadeRunner* ship) {
    for (s32 i = 0; i < BlockadeRunner::kNumGuns; i++) {
        if (ship->mGuns[i] != kNoObject && ObjectById(ship->mGuns[i])) ObjectDeleteById(ship->mGuns[i]);
    }
    fn_7FC7650C(&ship->mGlow);
    fn_7FD4F068(&ship->mEngine);
    RaysRemoveObject(ship->mRays);
    AiMovingDestroy(ship);
}

bool BlockadeRunnerInit(BlockadeRunner* ship, LevelBlockadeRunner* record) {
    s32 i;
    const char* model;
    if (gGame.mInScene && gGame.mMission == kMissionRazor) {
        model = "gfxBlockadeRunnerV2";
        CapitalShipSetUp(ship, record, 1, kCapitalShadow, model);
        ship->mVariant = 1;
    } else {
        CapitalShipSetUp(ship, record, 1, kCapitalShadow, nullptr);
        model = record->mModel;
        if (StrCompareNoCase(record->mModel, "gfxBlockadeRunner") == 0)
            ship->mVariant = 0;
        else if (StrCompareNoCase(record->mModel, "gfxBlockadeRunnerV2") == 0)
            ship->mVariant = 1;
    }
    WObjectRemoveKind(ship, 0x19);
    ship->mSideNode = -1;
    fn_7FD4EFD4(&ship->mEngine, 0x124, 0xFFFF, 0x7F, false, 0.0f, 0.0f);
    WObjectAddKind(ship, 0x37);
    ship->mGlow.mVariant = ship->mVariant;
    fn_7FC76410(&ship->mGlow, 7, ship->mModel);
    ship->mGuns[0] = ship->mGuns[1] = kNoObject;
    for (i = 0; i < BlockadeRunner::kNumGuns; i++) {
        gObjectPriority = 10;
        SlaveGun* const gun = SlaveGunNew();
        ship->mGuns[i] = GetId(gun);
        SlaveGunInit(gun, record, ship, i, ship->mVariant, model);
    }
    ship->mTurn = 0.0f;
    BonePoseInit(ship->mPose, ship, ship->mModel, static_cast<const ModelAnim*>(LevelFindAnimation(model, nullptr)));
    return true;
}

bool SlaveGunLoad() {
    gRunnerGunPivotKnown[0][0] = gRunnerGunPivotKnown[0][1] = false;
    gRunnerGunPivotKnown[1][0] = gRunnerGunPivotKnown[1][1] = false;
    return false;
}

SlaveGun* SlaveGunNew() {
    NewRunnerSlaveGun* const gun = new NewRunnerSlaveGun;
    return reinterpret_cast<SlaveGun*>(gun);
}

void SlaveGunDestroy(SlaveGun* gun) {
    fn_7FD8E184(gun);
    DeleteObject(gun);
}

static inline void SetBones(SlaveGun* gun, s32 heading, s32 pitch, s32 muzzle) {
    gun->mHeadingAnim = heading;
    gun->mPitchAnim = pitch;
    gun->mMuzzleBone = muzzle;
}

bool SlaveGunInit(SlaveGun* gun, LevelBlockadeRunner* record, const BlockadeRunner* ship, s32 which, s32 variant,
                  const char* model) {
    gun->mSide = 1;
    record->mSight.mAngle = 180.0f;
    gun->mVariant = variant;
    gun->mWhich = which;
    gun->mModel = ship->mModel;
    if (!fn_7FD8E1F0(gun, record, model ? model : record->mModel, nullptr, true, true)) {
        ObjectDelete(gun);
        return false;
    }
    gun->mPitchFactor = -1.0f;
    if (gun->mVariant == 0 && gun->mWhich == 0)
        SetBones(gun, 20, 24, 10);
    else if (gun->mVariant == 0 && gun->mWhich == 1)
        SetBones(gun, 4, 8, 4);
    else if (gun->mVariant == 1 && gun->mWhich == 0)
        SetBones(gun, 20, 24, 10);
    else if (gun->mVariant == 1 && gun->mWhich == 1)
        SetBones(gun, 4, 8, 4);
    if (!gRunnerGunPivotKnown[gun->mVariant][gun->mWhich]) {
        gRunnerGunPivotKnown[gun->mVariant][gun->mWhich] = true;
        TurretFindPivot(gun, &gRunnerGunPivots[gun->mVariant][gun->mWhich], gun->mMuzzleBone, gun->mHeadingAnim, gun->mPitchAnim);
    }
    gun->mPivot = gRunnerGunPivots[gun->mVariant][gun->mWhich];
    gun->mGun.mFire = reinterpret_cast<AiGunFire>(SlaveGunFire);
    gun->mTurnRate = 3.1415927f;
    if (which == 0) {
        gun->mLeastPitch = 0.17453292f;
        gun->mMostPitch = 1.553343f;
    } else {
        gun->mLeastPitch = 3.1415927f;
        gun->mMostPitch = 4.712389f;
    }
    AiSeekerClear(&gun->mGun);
    AiSeekerSetSight(&gun->mGun, 3);
    gun->mShip = GetId(ship);
    return true;
}

const u32* BlockadeRunnerGlowBones(BlockadeRunnerGlow* glow) {
    return glow->mVariant == 0 ? kBlockadeRunnerEngines0 : kBlockadeRunnerEngines1;
}

void BlockadeRunnerDeathSound(BlockadeRunner* ship, const HitInfo*) { fn_7FD50CF8(&ship->mPlace, 0x125, 0xFFFF); }

static inline SlaveGun* SlaveGunOf(WObject* object) {
    return static_cast<SlaveGun*>(fn_8004DDF8(object, 0x80, &lbl_80094B18, &lbl_80094AFC, 0));
}

void BlockadeRunnerUpdate(BlockadeRunner* ship) {
    bool moved = false;
    UpdateShip(ship);
    for (int i = 0; i < BlockadeRunner::kNumGuns; i++) {
        if (ship->mGuns[i] == kNoObject) continue;
        WObject* const object = ObjectById(ship->mGuns[i]);
        if (!object) continue;
        SlaveGun* const gun = SlaveGunOf(object);
        if (!gun) continue;
        gun->mPlace = ship->mPlace;
        if (SlaveGunUpdate(gun)) moved = true;
    }
    ship->mTurn = fn_7FC8E90C(ship->mTurn + gObjectDelta, 6.2831855f);
    if (ship->xdc_ || moved) {
        if (ship->mVariant == 0)
            fn_7FC99AC0(ship->mPose, 0x24, ship->mTurn);
        else
            fn_7FC99AC0(ship->mPose, 0x24, ship->mTurn);
        fn_7FC99AE8(ship->mPose);
        ModelPoseFor(ship, ship->mModel);
    }
}

void BlockadeRunnerDraw(BlockadeRunner* ship, s32 pass) {
    switch (pass) {
    case 0:
    case 1:
    case 3:
        DrawShip(ship, pass);
        break;
    case 2:
        if (ship->xdc_) {
            fn_7FC7618C(&ship->mGlow, &ship->mPlace, pass);
        }
        break;
    }
}

SlaveGun* SlaveGunDelete(SlaveGun* gun, s16 how) {
    if (gun) {
        SetTable(gun, 0x80, lbl_7FDD3BDC);
        CloseTurret(reinterpret_cast<ObjectFront*>(gun));
        if (how > 0) WObjectFree(gun);
    }
    return gun;
}

bool SlaveGunUpdate(SlaveGun* gun) {
    TurretUpdate(gun);
    if (gun->mPoseChanged) {
        fn_7FC99AE8(gun->mPose);
        TurretPlaceMuzzle(gun);
        gun->mPoseChanged = 0;
        return true;
    }
    return false;
}

void SlaveGunFire(SlaveGun* turret, AiGun* gun) {
    const s32 bone = kSlaveGunMuzzles[turret->mVariant][turret->mWhich][gun->mOrdered & 1];
    Placement muzzle;
    ModelBonePlace(&muzzle, turret->mModel, &turret->mPlace, bone);
    AiGunAim(&turret->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(22);
    const ObjectId id = GetId(turret);
    WeaponFlash(id, bone, kBoltRed, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, data->mSpeed, kBoltRed, data->mDamage, turret->mShip, true,
                turret->mPlace.x3c_, 0.0f);
    fn_7FD512F8(0x126, &muzzle, 0);
    ShotFlashAdd(kShotFlashRed, &muzzle.mPos, 255, 7.0f, 2000.0f);
    if (gun->mOrdered < 1) AiGunOrder(gun, 0.15f);
}

// ---- The rebel transport

static GlowParams kTransportSmallGlow = {4, 0.45f, 13.8f, 0.0045f, 150, 180, 31.5f, 0.6f, 0, 30.0f};
static GlowParams kTransportGlow = {6, 0.18f, 5.1f, 0.0045f, 150, 180, 12.0f, 0.5f, 0, 20.0f};

WObject* RebelTransportNew() {
    NewRebelTransport* const ship = new NewRebelTransport;
    return reinterpret_cast<WObject*>(ship);
}

void RebelTransportDestroy(RebelTransport* ship) {
    fn_7FC7650C(&ship->mGlow);
    fn_7FC7650C(&ship->mSmallGlow);
    fn_7FD4F068(&ship->mEngine);
    RaysRemoveObject(ship->mRays);
    AiMovingDestroy(ship);
}

bool RebelTransportInit(RebelTransport* ship, const LevelObject* record) {
    CapitalShipSetUp(ship, record, 1, kCapitalShadow, nullptr);
    WObjectAddKind(ship, 0x37);
    ship->mGlow.mKind = 1;
    fn_7FC76410(&ship->mGlow, 9, ship->mModel);
    ship->mSmallGlow.mKind = 0;
    fn_7FC76410(&ship->mSmallGlow, 9, ship->mModel);
    fn_7FD4EFD4(&ship->mEngine, 0x122, 0xFFFF, 0x7F, false, 0.0f, 0.0f);
    ship->mNoFade = false;
    return true;
}

const u32* RebelTransportGlowBones(CapitalGlow* glow) {
    return glow->mKind ? kTransportSmallEngines : kTransportEngines;
}

void RebelTransportDeathSound(RebelTransport* ship, const HitInfo*) { fn_7FD50CF8(&ship->mPlace, 0x123, 0xFFFF); }

void RebelTransportDraw(RebelTransport* ship, s32 pass) {
    // Far away it fades, in these two missions.
    if ((gGame.mMission == kMissionHoth || gGame.mMission == kMission17) && !ship->mNoFade) {
        Vec3 way;
        VecSub(&way, &gObjectCamera->mPlace.mPos, &ship->mPlace.mPos);
        const f32 far = FClamp(0.00066666666f * (fn_7FC90A9C(&way) - 4000.0f), 0.0f, 1.0f);
        ModelSetX154(ship->mModel, 300000.0f * far);
    }
    switch (pass) {
    case 0:
    case 1:
    case 3:
        DrawShip(ship, pass);
        break;
    case 2:
        if (ship->xdc_) {
            fn_7FC7618C(&ship->mSmallGlow, &ship->mPlace, pass);
            fn_7FC7618C(&ship->mGlow, &ship->mPlace, pass);
        }
        break;
    }
}

bool RebelTransportX44(RebelTransport* ship, bool, bool on) {
    ship->mNoFade = on;
    return true;
}

// ---- The calamari cruiser

static GlowParams kCalamariCruiserGlow1 = {3, 0.45f, 190.0f, 0.0025f, 150, 180, 330.0f, 0.9f, 1, 300.0f};
static GlowParams kCalamariCruiserGlow0 = {6, 0.45f, 110.0f, 0.0025f, 150, 180, 300.0f, 0.9f, 0, 200.0f};

WObject* CalamariCruiserNew() {
    NewCalamariCruiser* const ship = new NewCalamariCruiser;
    return reinterpret_cast<WObject*>(ship);
}

void CalamariCruiserDestroy(CalamariCruiser* ship) {
    fn_7FC7650C(&ship->mGlow);
    fn_7FC7650C(&ship->mSecondGlow);
    fn_7FD4F068(&ship->mEngine);
    RaysRemoveObject(ship->mRays);
    AiMovingDestroy(ship);
}

bool CalamariCruiserInit(CalamariCruiser* ship, const LevelObject* record) {
    CapitalShipSetUp(ship, record, 1, 0, nullptr);
    WObjectAddKind(ship, 0x37);
    ship->mGlow.mKind = 1;
    fn_7FC76410(&ship->mGlow, 10, ship->mModel);
    ship->mSecondGlow.mKind = 0;
    fn_7FC76410(&ship->mSecondGlow, 10, ship->mModel);
    fn_7FD4EFD4(&ship->mEngine, 0x129, 0xFFFF, 0x7F, false, 0.0f, 0.0f);
    AiGunInit(&ship->mGun, ship, -1, record, 0);
    ship->mGun.mFire = reinterpret_cast<AiGunFire>(CalamariCruiserFire);
    AiObjectAddGun(ship, &ship->mGun);
    return true;
}

const u32* CalamariCruiserGlowBones(CapitalGlow* glow) {
    return glow->mKind ? kCalamariCruiserEngines1 : kCalamariCruiserEngines0;
}

void CalamariCruiserUpdateSound(CalamariCruiser* ship) {
    Placement place;
    ModelBonePlace(&place, ship->mModel, &ship->mPlace, 2);
    fn_7FD4F0B8(&ship->mEngine, &place, 0x7F);
}

void CalamariCruiserUpdate(CalamariCruiser* ship) {
    UpdateShip(ship);
    if (gGame.mMission == kMissionEndor) fn_7FC7F524(&ship->mPlace.mPos, nullptr);
}

void CalamariCruiserDeathSound(CalamariCruiser* ship, const HitInfo*) { fn_7FD50CF8(&ship->mPlace, 0x12A, 0xFFFF); }

void CalamariCruiserDraw(CalamariCruiser* ship, s32 pass) {
    switch (pass) {
    case 0:
    case 1:
        DrawShip(ship, pass);
        break;
    case 2:
        if (ship->xdc_) {
            fn_7FC7618C(&ship->mSecondGlow, &ship->mPlace, pass);
            fn_7FC7618C(&ship->mGlow, &ship->mPlace, pass);
        }
        break;
    }
}

void CalamariCruiserFire(CalamariCruiser* ship, AiGun* gun) {
    s32 shot = ship->mShot;
    shot %= 6;
    if (shot < 0) shot = 0;
    ship->mShot = shot + 1;
    Placement muzzle;
    ModelBonePlace(&muzzle, ship->mModel, &ship->mPlace, kCalamariCruiserMuzzles[shot]);
    AiGunAim(&ship->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(23);
    WeaponFlash(GetId(ship), kCalamariCruiserMuzzles[shot], kBoltPinkyRed, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, data->mSpeed, kBoltPinkyRed, data->mDamage, GetId(ship), true,
                ship->mPlace.x3c_, 0.0f);
    fn_7FD512F8(0x12B, &muzzle, 0);
    ShotFlashAdd(kShotFlashPinkRed, &muzzle.mPos, 255, 15.0f, 2000.0f);
    if (gun->mOrdered < 1) AiGunOrder(gun, 0.15f);
}

// ---- The headquarter

static GlowParams kHeadquarterGlow1 = {4, 0.45f, 120.0f, 0.0025f, 150, 180, 210.0f, 0.9f, 1, 300.0f};
static GlowParams kHeadquarterGlow0 = {4, 0.45f, 80.0f, 0.0025f, 150, 180, 200.0f, 0.9f, 0, 200.0f};

WObject* CalamariHeadquarterNew() {
    NewCalamariHeadquarter* const ship = new NewCalamariHeadquarter;
    return reinterpret_cast<WObject*>(ship);
}

void CalamariHeadquarterDestroy(CalamariCruiser* ship) {
    fn_7FC7650C(&ship->mGlow);
    fn_7FC7650C(&ship->mSecondGlow);
    fn_7FD4F068(&ship->mEngine);
    RaysRemoveObject(ship->mRays);
    AiMovingDestroy(ship);
}

bool CalamariHeadquarterInit(CalamariCruiser* ship, const LevelObject* record) {
    CapitalShipSetUp(ship, record, 1, 0, nullptr);
    WObjectAddKind(ship, 0x37);
    ship->mGlow.mKind = 1;
    fn_7FC76410(&ship->mGlow, 11, ship->mModel);
    ship->mSecondGlow.mKind = 0;
    fn_7FC76410(&ship->mSecondGlow, 11, ship->mModel);
    fn_7FD4EFD4(&ship->mEngine, 0x12C, 0xFFFF, 0x7F, false, 0.0f, 0.0f);
    AiGunInit(&ship->mGun, ship, -1, record, 0);
    ship->mGun.mFire = reinterpret_cast<AiGunFire>(CalamariHeadquarterFire);
    AiObjectAddGun(ship, &ship->mGun);
    return true;
}

const u32* CalamariHeadquarterGlowBones(CapitalGlow* glow) {
    return glow->mKind ? kHeadquarterEngines1 : kHeadquarterEngines0;
}

void CalamariHeadquarterUpdateSound(CalamariCruiser* ship) {
    Placement place;
    ModelBonePlace(&place, ship->mModel, &ship->mPlace, 2);
    fn_7FD4F0B8(&ship->mEngine, &place, 0x7F);
}

void CalamariHeadquarterUpdate(CalamariCruiser* ship) {
    UpdateShip(ship);
    if (gGame.mMission == kMissionEndor) fn_7FC7F524(&ship->mPlace.mPos, nullptr);
}

void CalamariHeadquarterDeathSound(CalamariCruiser* ship, const HitInfo*) { fn_7FD50CF8(&ship->mPlace, 0x12D, 0xFFFF); }

void CalamariHeadquarterDraw(CalamariCruiser* ship, s32 pass) {
    switch (pass) {
    case 0:
    case 1:
        DrawShip(ship, pass);
        break;
    case 2:
        if (ship->xdc_) {
            fn_7FC7618C(&ship->mSecondGlow, &ship->mPlace, pass);
            fn_7FC7618C(&ship->mGlow, &ship->mPlace, pass);
        }
        break;
    }
}

void CalamariHeadquarterFire(CalamariCruiser* ship, AiGun* gun) {
    s32 shot = ship->mShot;
    shot %= 11;
    if (shot < 0) shot = 0;
    ship->mShot = shot + 1;
    Placement muzzle;
    ModelBonePlace(&muzzle, ship->mModel, &ship->mPlace, kHeadquarterMuzzles[shot]);
    AiGunAim(&ship->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(23);
    WeaponFlash(GetId(ship), kHeadquarterMuzzles[shot], kBoltPinkyRed, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, data->mSpeed, kBoltPinkyRed, data->mDamage, GetId(ship), true,
                ship->mPlace.x3c_, 0.0f);
    fn_7FD512F8(0x12E, &muzzle, 0);
    ShotFlashAdd(kShotFlashPinkRed, &muzzle.mPos, 255, 15.0f, 2000.0f);
    if (gun->mOrdered < 7) AiGunOrder(gun, 0.15f);
}

// ---- The tanker

static GlowParams kTankerGlow0 = {2, 1.6f, 30.0f, 0.0025f, 150, 180, 70.0f, 0.4f, 1, 200.0f};
static GlowParams kTankerGlow1 = {1, 2.5f, 22.0f, 0.0025f, 150, 180, 50.0f, 0.4f, 0, 140.0f};
static GlowParams kTankerGlow2 = {2, 1.5f, 10.0f, 0.0027f, 150, 180, 30.0f, 0.6f, 0, 70.0f};

WObject* ImperialTankerNew() {
    NewImperialTanker* const ship = new NewImperialTanker;
    return reinterpret_cast<WObject*>(ship);
}

void ImperialTankerDestroy(ImperialTanker* ship) {
    fn_7FC7650C(&ship->mGlow);
    fn_7FC7650C(&ship->mSecondGlow);
    fn_7FC7650C(&ship->mThirdGlow);
    GlowLightsClose(&ship->mLights);
    fn_7FD4F068(&ship->mEngine);
    RaysRemoveObject(ship->mRays);
    AiMovingDestroy(ship);
}

static inline void TankerGlowStart(ImperialTanker* ship, CapitalGlow* glow, u8 kind) {
    glow->mKind = kind;
    fn_7FC76410(glow, glow->mKind == 2 ? 0x13 : 0x12, ship->mModel);
}

bool ImperialTankerInit(ImperialTanker* ship, const LevelObject* record) {
    CapitalShipSetUp(ship, record, 1, kCapitalShadow, nullptr);
    WObjectAddKind(ship, 0x37);
    TankerGlowStart(ship, &ship->mGlow, 0);
    TankerGlowStart(ship, &ship->mSecondGlow, 1);
    TankerGlowStart(ship, &ship->mThirdGlow, 2);
    GlowLightsOpen(&ship->mLights);
    fn_7FD4EFD4(&ship->mEngine, 0x12F, 0xFFFF, 0x7F, false, 0.0f, 0.0f);
    return true;
}

const u32* ImperialTankerGlowBones(CapitalGlow* glow) {
    switch (glow->mKind) {
    case 0: return kTankerEngines0;
    case 1: return kTankerEngines1;
    default: return kTankerEngines2;
    }
}

void ImperialTankerUpdate(ImperialTanker* ship) {
    UpdateShip(ship);
    // In the Maw the rocks that it flies into break.
    ObjectSphere sphere;
    if (gGame.mMission == kMissionMaw && 0.0f != gObjectDelta && ship->mTable->FindSphere(ship, &sphere)) {
        RayHit where;
        f32 length = ship->mPlace.x3c_ * gObjectDelta;
        if (length < 0.1f) length = 1.0f;
        if (RocksTrace(&ship->mPlace.mPos, &ship->mPlace.mAxis.z, length, 8, &where, 0.7f * sphere.mRadius)) {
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
    GlowLightsUpdate(&ship->mLights, ship);
}

void ImperialTankerUpdateAsleep(ImperialTanker* ship) {
    UpdateShipAsleep(ship);
    GlowLightsUpdate(&ship->mLights, ship);
}

void ImperialTankerDeathSound(ImperialTanker* ship, const HitInfo*) { fn_7FD50CF8(&ship->mPlace, 0x130, 0xFFFF); }

void ImperialTankerDraw(ImperialTanker* ship, s32 pass) {
    switch (pass) {
    case 0:
    case 1:
    case 3:
        DrawShip(ship, pass);
        break;
    case 2:
        if (ship->xdc_) {
            fn_7FC7618C(&ship->mSecondGlow, &ship->mPlace, pass);
            fn_7FC7618C(&ship->mGlow, &ship->mPlace, pass);
            fn_7FC7618C(&ship->mThirdGlow, &ship->mPlace, pass);
        }
        break;
    }
}

const GlowGroup* ImperialTankerGetGroups(ImperialTanker*, u32* count) {
    *count = ImperialTanker::kNumGlowGroups;
    return kTankerLights;
}

const u32* ImperialTankerGetBones(ImperialTanker*, u32 group) {
    switch (s32(group)) {
    case 0: return kTankerLightBones0;
    case 1: return kTankerLightBones1;
    default: return kTankerLightBones2;
    }
}

ImperialTanker* ImperialTankerDelete(ImperialTanker* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD36F0);
        SetTable(ship, 0x288, lbl_7FDD36F0 + 0xB4 / 4);
        CloseCapital(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}

const GlowParams* ImperialTankerGlowParams(CapitalGlow* glow) {
    switch (glow->mKind) {
    case 0: return &kTankerGlow0;
    case 1: return &kTankerGlow1;
    default: return &kTankerGlow2;
    }
}

CalamariCruiser* CalamariHeadquarterDelete(CalamariCruiser* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD3874);
        CloseCapital(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}

const GlowParams* CalamariHeadquarterGlowParams(CapitalGlow* glow) {
    return glow->mKind ? &kHeadquarterGlow1 : &kHeadquarterGlow0;
}

CalamariCruiser* CalamariCruiserDelete(CalamariCruiser* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD39B4);
        CloseCapital(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}

const GlowParams* CalamariCruiserGlowParams(CapitalGlow* glow) {
    return glow->mKind ? &kCalamariCruiserGlow1 : &kCalamariCruiserGlow0;
}

RebelTransport* RebelTransportDelete(RebelTransport* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD3AF0);
        CloseCapital(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}

const GlowParams* RebelTransportGlowParams(CapitalGlow* glow) {
    return glow->mKind ? &kTransportSmallGlow : &kTransportGlow;
}

BlockadeRunner* BlockadeRunnerDelete(BlockadeRunner* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD3CAC);
        fn_7FC99A08(ship->mPose, -1);
        CloseCapital(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}

const GlowParams* BlockadeRunnerGlowParams(BlockadeRunnerGlow*) { return &kBlockadeRunnerGlow; }

RebelCruiser* RebelCruiserIsonDelete(RebelCruiser* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD3DE8);
        CloseCapital(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}

const GlowParams* RebelCruiserIsonGlowParams(EngineGlow*) { return &kRebelCruiserIsonGlow; }

RebelCruiser* RebelCruiserDelete(RebelCruiser* ship, s16 how) {
    if (ship) {
        SetTable(ship, 0x80, lbl_7FDD3F20);
        CloseCapital(reinterpret_cast<ObjectFront*>(ship));
        if (how > 0) WObjectFree(ship);
    }
    return ship;
}

const GlowParams* RebelCruiserGlowParams(EngineGlow*) { return &kRebelCruiserGlow; }

// What the lights' own table calls
static inline ImperialTanker* LightsOwner(GlowLights* lights) {
    return reinterpret_cast<ImperialTanker*>(reinterpret_cast<u8*>(lights) - sizeof(CapitalShip));
}

const u32* ImperialTankerLightsBones(GlowLights* lights, u32 group) { return ImperialTankerGetBones(LightsOwner(lights), group); }

const GlowGroup* ImperialTankerLightsGroups(GlowLights* lights, u32* count) {
    return ImperialTankerGetGroups(LightsOwner(lights), count);
}
