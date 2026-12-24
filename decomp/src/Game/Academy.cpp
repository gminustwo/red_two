#include "Game/Academy.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/Effects.hpp"
#include "Game/Game.hpp"
#include "Game/IonSparks.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Scene.hpp"
#include "Game/Script.hpp"
#include "Game/ShotFlash.hpp"
#include "Game/Sounds.hpp"
#include "System/Heap.hpp"
#include "System/Runtime.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDD10FC[];    // OBJacademyBuilding
extern const u32 lbl_7FDD0F90[];    // OBJacademyRadar, with its lights' behind it, like the others that have some
extern const u32 lbl_7FDD0EE8[];    // OBJacademyRadioTower
extern const u32 lbl_7FDD0E20[];    // OBJacademySearchLight
extern const u32 lbl_7FDD0D58[];    // OBJacademyPlatform
extern const u32 lbl_7FDD0C94[];    // OBJacademyShuttlePlatform
extern const u32 lbl_7FDD0BE0[];    // OBJacademyAABuilding
extern const u32 lbl_7FDD0B0C[];    // OBJaaSlaveGun
extern const u32 lbl_7FDD10BC[], lbl_7FDD1078[];  // the lights of a tower and of a hangar
extern const u32 lbl_7FDC3AAC[];    // lights in general
extern const TypeInfo lbl_8009459C; // WObject
extern const TypeInfo lbl_800945A8; // AI
extern const TypeInfo lbl_800945B8; // OBJaaSlaveGun

extern f32 lbl_8009457C;            // the radar: turns a second
extern f32 lbl_80094584;            // the searchlight: radians a second around
extern f32 lbl_80094588;            // and up and down

enum { kDrawMirrored = kDrawMode3 | kDrawLowDetail | kDrawNoShadow | 2 };     // a guess

// The parts of their level objects that only these have
struct LevelRadar : LevelObject {
    u8 x80_[4];
    volatile s32 mRange;            // +0x84: how near the player's craft may come; the game reads it again
    u32 mAlarmScript;               // +0x88: distance from here, 0 for none
};
CHECK_OFFSETOF(LevelRadar, mRange, 0x84);
struct LevelSwitched : LevelObject {
    u8 x80_[4];
    StateRef mFlag;                 // +0x84: begins when this one is set
};
CHECK_OFFSETOF(LevelSwitched, mFlag, 0x84);

// The lights. The game's compiler reaches all of the file's data from the first of these.
#ifdef __MWERKS__
#define TABLE_OF(what) what = {0}
#else
#define TABLE_OF(what) extern what
#endif
TABLE_OF(GlowGroup kTowerGroups[1]);
TABLE_OF(u32 kTowerBones[1][9]);
TABLE_OF(GlowGroup kHangarGroups[18]);
TABLE_OF(u32 kHangarBones[1][4]);                // the first group's; the others have a table of their own
TABLE_OF(u32 kHangarRowBones[17][4]);
TABLE_OF(char kAcademyModels[0x24]);            // names, for the function that makes the building's lights
TABLE_OF(u32 kRadarBones[4]);
TABLE_OF(GlowGroup kRadarGroups[3]);
TABLE_OF(GlowGroup kSearchLightGroups[1]);
TABLE_OF(u32 kPlatformBones[10]);
TABLE_OF(u32 kPlatformBones2[4]);
TABLE_OF(u32 kPlatformBones3[4]);
TABLE_OF(GlowGroup kPlatformGroups[3]);
TABLE_OF(u32 kShuttlePlatformBones[1][4]);
TABLE_OF(u32 kShuttlePlatformRowBones[6][20]);
TABLE_OF(GlowGroup kShuttlePlatformGroups[7]);
extern const u32 kRadarBones2[2], kRadarBones3[1];
extern const u32 kSearchLightBones[1];

// The buildings whose lights are a part of them have a second table for those.
#define SET_TABLES(object, tables)                          \
    SetTable(object, 0x80, tables);                         \
    SetTable(object, 0x1CC, tables + 0x7C / 4)

AcademyBuilding* AcademyBuildingDelete(AcademyBuilding* building, s16 how) {
    if (building) {
        SetTable(building, 0x80, lbl_7FDD10FC);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(building));
        if (how > 0) WObjectFree(building);
    }
    return building;
}

const GlowGroup* AcademyTowerGroups(GlowLights*, u32* count) {
    *count = 1;
    return kTowerGroups;
}

const u32* AcademyTowerBones(GlowLights*, u32 group) { return kTowerBones[group]; }

const GlowGroup* AcademyHangarGroups(GlowLights*, u32* count) {
    *count = 18;
    return kHangarGroups;
}

const u32* AcademyHangarBones(GlowLights*, u32 group) {
    if (group == 0) return kHangarBones[0];
    return kHangarRowBones[group - 1];
}

void AcademyBuildingUpdate(AcademyBuilding* building) {
    if (building->mLights) GlowLightsUpdate(building->mLights, building);
    ObjSimpleAiUpdate(building);
}

void AcademyBuildingUpdateAsleep(AcademyBuilding* building) {
    if (building->mLights) GlowLightsUpdate(building->mLights, building);
    ObjSimpleAiPlace(building);
}

bool AcademyBuildingWreck(AcademyBuilding* building, const HitInfo* hit) {
    AiFace(building)->DeathSound(hit);
    ObjectBlowUp(building);
    if (!ObjSimpleAiRuin(building, nullptr)) {
        SetRecordFlag(building, 0x200000);
        return false;
    }
    if (building->mLights) {
        GlowLightsClose(building->mLights);
        MemDelete(building->mLights);
    }
    building->mLights = nullptr;
    return true;
}

void AcademyBuildingDeathSound(AcademyBuilding* building, const HitInfo*) { fn_7FD512F8(0x146, &building->mPlace, 0); }

const GlowGroup* AcademyRadarGroups(AcademyRadar*, u32* count) {
    *count = 3;
    return kRadarGroups;
}

const u32* AcademyRadarBones(AcademyRadar*, u32 group) {
    switch (s32(group)) {
    case 0: return kRadarBones;
    case 1: return kRadarBones2;
    default: return kRadarBones3;
    }
}

AcademyRadar* AcademyRadarDelete(AcademyRadar* radar, s16 how) {
    if (radar) {
        SET_TABLES(radar, lbl_7FDD0F90);
        fn_7FC99A08(radar->mPose, -1);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(radar));
        if (how > 0) WObjectFree(radar);
    }
    return radar;
}

void AcademyRadarUpdate(AcademyRadar* radar) {
    AiObjectUpdate(radar);
    LevelRadar* const record = static_cast<LevelRadar*>(const_cast<LevelObject*>(radar->mRecord));
    const f32 distance = fn_7FC90B08(&gCraftManager.mCraft->mPlace.mPos, &radar->mPlace.mPos);
    if (radar->mStunTime > 0.0f) {
        radar->mAlarm = false;
        if (radar->mSpeed > 0.0f) {
            if ((radar->mSpeed -= 0.5f * gObjectDelta) < 0.0f) radar->mSpeed = 0.0f;
        }
    } else {
        GlowLightsUpdate(&radar->mLights, radar);
        if (radar->mSpeed < lbl_8009457C) {
            if ((radar->mSpeed += gObjectDelta) > lbl_8009457C) radar->mSpeed = lbl_8009457C;
        }
        const s32 range = record->mRange;
        if (range > 0) {
            if (!radar->mAlarm && distance < range) {
                radar->mAlarm = true;
                if (record->mAlarmScript) {
                    ScriptRun(reinterpret_cast<void*>(record->mAlarmScript + u32(record)), true, record, record);
                }
            } else if (radar->mAlarm && distance > 1.1f * record->mRange) {
                radar->mAlarm = false;
            }
        }
    }
    if (radar->mSpeed > 0.0f) {
        radar->mTurn = fn_7FC8E90C(radar->mTurn + radar->mSpeed * gObjectDelta, 1.0f);
        if (radar->xdc_) {
            fn_7FC99AC0(radar->mPose, 0, radar->mTurn);
            fn_7FC99AE8(radar->mPose);
            ModelPoseFor(radar, radar->mModel);
        }
    }
}

bool AcademyRadarStunned(AcademyRadar* radar, HitInfo*) {
    IonSparksAdd(radar->mId, 0, true);
    return true;
}

bool AcademyRadarWreck(AcademyRadar* radar, const HitInfo* hit) {
    AiFace(radar)->DeathSound(hit);
    ObjectBlowUp(radar);
    SetRecordFlag(radar, 0x200000);
    ObjectDelete(radar);
    return true;
}

void AcademyRadarDeathSound(AcademyRadar* radar, const HitInfo*) { fn_7FD512F8(0x147, &radar->mPlace, 0); }

ObjSimpleAi* AcademyRadioTowerDelete(ObjSimpleAi* tower, s16 how) {
    if (tower) {
        SetTable(tower, 0x80, lbl_7FDD0EE8);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(tower));
        if (how > 0) WObjectFree(tower);
    }
    return tower;
}

bool AcademyRadioTowerStunned(ObjSimpleAi* tower, HitInfo*) {
    IonSparksAdd(tower->mId, 0, true);
    return true;
}

bool AcademyRadioTowerWreck(ObjSimpleAi* tower, const HitInfo* hit) {
    AiFace(tower)->DeathSound(hit);
    ObjectBlowUp(tower);
    SetRecordFlag(tower, 0x200000);
    ObjectDelete(tower);
    return true;
}

void AcademyRadioTowerDeathSound(ObjSimpleAi* tower, const HitInfo*) { fn_7FD512F8(0x148, &tower->mPlace, 0); }

const GlowGroup* AcademySearchLightGroups(AcademySearchLight*, u32* count) {
    *count = 1;
    return kSearchLightGroups;
}

const u32* AcademySearchLightBones(AcademySearchLight*, u32 group) { return &kSearchLightBones[group]; }

AcademySearchLight* AcademySearchLightDelete(AcademySearchLight* light, s16 how) {
    if (light) {
        SET_TABLES(light, lbl_7FDD0E20);
        fn_7FC99A08(light->mPose, -1);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(light));
        if (how > 0) WObjectFree(light);
    }
    return light;
}

static inline s32 FlagNumber(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF) return 0;
    if ((ref >> 16 & 0xFF) == 3) return ref & 0xFFFF;
    if ((ref >> 16 & 0xFF) == 1) return (ref & 0xFFFF) + 0x80;
    return 0;
}

void AcademySearchLightUpdate(AcademySearchLight* light) {
    AiObjectUpdate(light);
    const LevelSwitched* const record = static_cast<const LevelSwitched*>(light->mRecord);
    if (!light->mOn && TestFlag(FlagNumber(record->mFlag))) light->mOn = true;
    if (!light->mOn) return;
    if (light->mPower < 1.0f) {
        if ((light->mPower += gObjectDelta) > 1.0f) light->mPower = 1.0f;
    }
    light->mTurn = fn_7FC8E90C(light->mTurn + gObjectDelta * (lbl_80094584 * light->mPower), 6.2831853f);
    light->mNod = fn_7FC8E90C(light->mNod + gObjectDelta * (lbl_80094588 * light->mPower), 6.2831853f);
    fn_7FC99AC0(light->mPose, 0, light->mTurn);
    fn_7FC99AC0(light->mPose, 4, 0.35f * (1.5707964f * (1.0f + fn_7FC8E6BC(light->mNod))));
    fn_7FC99AE8(light->mPose);
    ModelPoseFor(light, light->mModel);
    light->mLights.mBeamLength = 600.0f * light->mPower;
    light->mLights.mBeamSpread = 0.12f;
    // The beam can be in sight when the model isn't.
    const bool seen = light->xdc_;
    light->xdc_ = true;
    GlowLightsUpdate(&light->mLights, light);
    light->xdc_ = seen;
}

bool AcademySearchLightStunned(AcademySearchLight* light, HitInfo*) {
    IonSparksAdd(light->mId, 0, true);
    return true;
}

bool AcademySearchLightWreck(AcademySearchLight* light, const HitInfo* hit) {
    AiFace(light)->DeathSound(hit);
    ObjectBlowUp(light);
    SetRecordFlag(light, 0x200000);
    ObjectDelete(light);
    return true;
}

void AcademySearchLightDeathSound(AcademySearchLight* light, const HitInfo*) { fn_7FD512F8(0x149, &light->mPlace, 0); }

const GlowGroup* AcademyPlatformGroups(AcademyPlatform*, u32* count) {
    *count = gGame.mMissionPart == 0 ? 3 : 2;
    return kPlatformGroups;
}

const u32* AcademyPlatformBones(AcademyPlatform*, u32 group) {
    switch (s32(group)) {
    case 0: return kPlatformBones;
    case 1: return kPlatformBones2;
    default: return kPlatformBones3;
    }
}

AcademyPlatform* AcademyPlatformDelete(AcademyPlatform* platform, s16 how) {
    if (platform) {
        SET_TABLES(platform, lbl_7FDD0D58);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(platform));
        if (how > 0) WObjectFree(platform);
    }
    return platform;
}

void AcademyPlatformUpdate(AcademyPlatform* platform) {
    GlowLightsUpdate(&platform->mLights, platform);
    ObjSimpleAiUpdate(platform);
}

void AcademyPlatformUpdateAsleep(AcademyPlatform* platform) {
    GlowLightsUpdate(&platform->mLights, platform);
    ObjSimpleAiPlace(platform);
}

bool AcademyPlatformWreck(AcademyPlatform* platform, const HitInfo* hit) {
    AiFace(platform)->DeathSound(hit);
    ObjectBlowUp(platform);
    SetRecordFlag(platform, 0x200000);
    ObjectDelete(platform);
    return true;
}

void AcademyPlatformDeathSound(AcademyPlatform* platform, const HitInfo*) { fn_7FD512F8(0x14A, &platform->mPlace, 0); }

const GlowGroup* AcademyShuttlePlatformGroups(AcademyShuttlePlatform*, u32* count) {
    *count = 7;
    return kShuttlePlatformGroups;
}

const u32* AcademyShuttlePlatformBones(AcademyShuttlePlatform*, u32 group) {
    if (group == 0) return kShuttlePlatformBones[0];
    return kShuttlePlatformRowBones[group - 1];
}

AcademyShuttlePlatform* AcademyShuttlePlatformDelete(AcademyShuttlePlatform* platform, s16 how) {
    if (platform) {
        SET_TABLES(platform, lbl_7FDD0C94);
        fn_7FC99A08(platform->mPose, -1);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(platform));
        if (how > 0) WObjectFree(platform);
    }
    return platform;
}

#define platform static_cast<AcademyShuttlePlatform*>(object)
bool AcademyShuttlePlatformInit(WObject* object, LevelObject* record) {
    if (!fn_7FD8B4C4(platform, record, 2, true, nullptr)) return false;
    object->mFlags |= 0x10000;
    BonePoseInit(platform->mPose, object, object->mModel,
                 static_cast<const ModelAnim*>(LevelFindAnimation(record->mModel, nullptr)));
    ModelSetShadow(object->mModel, 0, kShadowDetailed | kShadowShared);
    WObjectAddKind(object, 0x34);
    platform->mRaised = false;
    GlowLightsOpen(&platform->mLights);
    return true;
}
#undef platform

static inline LevelObject* LevelObjectOf(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF)) return nullptr;
    LevelObject* const object = gLevel.mData->mObjects[(number & 0xFFFF) - 1];
    return object->mClass == 0 ? object : nullptr;
}

// When it comes up, what the level has within 50 units of it (kind 17) goes: a guess, the shuttle's place on the way up.
void AcademyShuttlePlatformUpdate(AcademyShuttlePlatform* platform) {
    ObjSimpleAiUpdate(platform);
    GlowLightsUpdate(&platform->mLights, platform);
    if (platform->mRaised) return;
    if (!TestFlag(FlagNumber(static_cast<const LevelSwitched*>(platform->mRecord)->mFlag))) return;
    platform->mRaised = true;
    fn_7FC99AC0(platform->mPose, 4, 1.0f);
    fn_7FC99AE8(platform->mPose);
    ModelPoseFor(platform, platform->mModel);
    u32 number = LevelNextOfKind(17, 0);
    LevelObject* object;
    while ((object = LevelObjectOf(number)) != nullptr) {
        if (fn_7FC90B08(&platform->mPlace.mPos, &object->mPos) < 50.0f) {
            const ObjectId made = LevelObjectFirst(object, nullptr);
            if (made != kNoObject) ObjectDeleteById(made);
            object->mPos.y = 10.0f + platform->mPlace.mPos.y;
            break;
        }
        number = LevelNextOfKind(17, number);
    }
}

void AcademyShuttlePlatformUpdateAsleep(AcademyShuttlePlatform* platform) {
    ObjSimpleAiPlace(platform);
    GlowLightsUpdate(&platform->mLights, platform);
}

bool AcademyShuttlePlatformWreck(AcademyShuttlePlatform* platform, const HitInfo* hit) {
    AiFace(platform)->DeathSound(hit);
    ObjectBlowUp(platform);
    SetRecordFlag(platform, 0x200000);
    ObjectDelete(platform);
    return true;
}

void AcademyShuttlePlatformDeathSound(AcademyShuttlePlatform* platform, const HitInfo*) {
    fn_7FD512F8(0x14A, &platform->mPlace, 0);
}

bool fn_7FD0051C() {
    AaSlaveGunLoad();
    return false;
}

AcademyAaBuilding* AcademyAaBuildingDelete(AcademyAaBuilding* building, s16 how) {
    if (building) {
        SetTable(building, 0x80, lbl_7FDD0BE0);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(building));
        if (how > 0) WObjectFree(building);
    }
    return building;
}

#define AsGun(object) static_cast<AaSlaveGun*>(fn_8004DDF8(object, 0x80, &lbl_800945B8, &lbl_8009459C, 0))

void AcademyAaBuildingUpdate(AcademyAaBuilding* building) {
    int i;
    bool changed = false;
    AiObjectUpdate(building);
    for (i = 0; i < AcademyAaBuilding::kNumGuns; i++) {
        const ObjectId id = building->mGuns[i];
        WObject* object;
        AaSlaveGun* gun;
        if (id != kNoObject && (object = ObjectById(id)) != nullptr && (gun = AsGun(object)) != nullptr) {
            if (AaSlaveGunUpdate(gun)) changed = true;
        }
    }
    if (changed) ModelPoseFor(building, building->mModel);
}

void AcademyAaBuildingDraw(AcademyAaBuilding* building, s32 pass) {
    Mtx34 m;
    PlacementMatrix(&building->mPlace, &m);
    switch (pass) {
    case 0: ModelShadow(building->mModel, &m, building->xdc_, 1.0f); break;
    case 1: building->xdc_ = ModelDraw(building->mModel, 0, &m, 0, 0.0f); break;
    case 5: ModelDraw(building->mModel, 0, &m, kDrawMirrored, 0.0f); break;
    }
}

#define AsAi(object) static_cast<AiObject*>(fn_8004DDF8(object, 0x80, &lbl_800945A8, &lbl_8009459C, 0))

void AcademyAaBuildingAddTarget(AcademyAaBuilding* building, s32 more, ObjectId target) {
    for (int i = 0; i < AcademyAaBuilding::kNumGuns; i++) {
        const ObjectId id = building->mGuns[i];
        WObject* object;
        AiObject* gun;
        if (id != kNoObject && (object = ObjectById(id)) != nullptr && (gun = AsAi(object)) != nullptr) {
            gun->mTable->x54_(gun, more, target);
        }
    }
}

void AcademyAaBuildingAddTargetKind(AcademyAaBuilding* building, s32 more, s32 kind) {
    for (int i = 0; i < AcademyAaBuilding::kNumGuns; i++) {
        const ObjectId id = building->mGuns[i];
        WObject* object;
        AiObject* gun;
        if (id != kNoObject && (object = ObjectById(id)) != nullptr && (gun = AsAi(object)) != nullptr) {
            gun->mTable->x58_(gun, more, kind);
        }
    }
}

void AcademyAaBuildingSetSight(AcademyAaBuilding* building, s32 more, u32 kinds) {
    for (int i = 0; i < AcademyAaBuilding::kNumGuns; i++) {
        const ObjectId id = building->mGuns[i];
        WObject* object;
        AiObject* gun;
        if (id != kNoObject && (object = ObjectById(id)) != nullptr && (gun = AsAi(object)) != nullptr) {
            gun->mTable->x5c_(gun, more, kinds);
        }
    }
}

bool AcademyAaBuildingWreck(AcademyAaBuilding* building, const HitInfo* hit) {
    AiFace(building)->DeathSound(hit);
    ObjectBlowUp(building);
    if (!ObjSimpleAiRuin(building, nullptr)) return false;
    for (int i = 0; i < AcademyAaBuilding::kNumGuns; i++) {
        if (building->mGuns[i] != kNoObject && ObjectById(building->mGuns[i])) {
            ObjectDeleteById(building->mGuns[i]);
            building->mGuns[i] = kNoObject;
        }
    }
    return true;
}

void AcademyAaBuildingDeathSound(AcademyAaBuilding* building, const HitInfo*) { fn_7FD512F8(0x14B, &building->mPlace, 0); }

AaSlaveGun* AaSlaveGunDelete(AaSlaveGun* gun, s16 how) {
    if (gun) {
        SetTable(gun, 0x80, lbl_7FDD0B0C);
        CloseTurret(reinterpret_cast<ObjectFront*>(gun));
        if (how > 0) WObjectFree(gun);
    }
    return gun;
}

bool AaSlaveGunUpdate(AaSlaveGun* gun) {
    TurretUpdate(gun);
    if (gun->mPoseChanged) {
        fn_7FC99AE8(gun->mPose);
        TurretPlaceMuzzle(gun);
        gun->mPoseChanged = false;
        return true;
    }
    return false;
}

extern const s32 kSlaveGunBarrels[][AaSlaveGun::kNumBarrels];   // bones, by mVariant

static inline void Flash(ObjectId owner, s32 bone, const WeaponData* data) { WeaponFlash(owner, bone, 0, data); }
void AaSlaveGunFire(WObject* object, AiGun* which) {
    AaSlaveGun* const gun = static_cast<AaSlaveGun*>(object);
    const int barrel = which->mOrdered & 1;
    Placement muzzle;
    ModelBonePlace(&muzzle, gun->mModel, &gun->mPlace, kSlaveGunBarrels[gun->mVariant][barrel]);
    AiGunAim(&gun->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(10);
    Flash(gun->mId, kSlaveGunBarrels[gun->mVariant][barrel], data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, data->mSpeed, 0, data->mDamage, gun->mOwner, true, gun->mPlace.x3c_,
                0.0f);
    fn_7FD512F8(0x14C, &muzzle, 0);
    ShotFlashAdd(0, &muzzle.mPos, 0xFF, 15.0f, 3000.0f);
    if (which->mOrdered < 1) AiGunOrder(which, 0.15f);
    gun->mRecoiling |= 1 << barrel;
    gun->mRecoil[barrel] = 0.0f;
}

void AaSlaveGunTurning(AaSlaveGun* gun, const Placement* place, f32 heading, f32 pitch) {
    fn_7FD4E278(&gun->mTurnSound, 0x14D, place, heading, pitch, 0.002f, 0.002f);
}

// What the lights' own tables call: these get the lights and pass on the building they are a part of.
#define OwnerOf(T, lights) reinterpret_cast<T*>(reinterpret_cast<u8*>(lights) - sizeof(ObjSimpleAi))

const u32* AcademyRadarLightBones(GlowLights* lights, u32 group) {
    return AcademyRadarBones(OwnerOf(AcademyRadar, lights), group);
}
const GlowGroup* AcademyRadarLightGroups(GlowLights* lights, u32* count) {
    return AcademyRadarGroups(OwnerOf(AcademyRadar, lights), count);
}
const u32* AcademySearchLightLightBones(GlowLights* lights, u32 group) {
    return AcademySearchLightBones(OwnerOf(AcademySearchLight, lights), group);
}
const GlowGroup* AcademySearchLightLightGroups(GlowLights* lights, u32* count) {
    return AcademySearchLightGroups(OwnerOf(AcademySearchLight, lights), count);
}
const u32* AcademyPlatformLightBones(GlowLights* lights, u32 group) {
    return AcademyPlatformBones(OwnerOf(AcademyPlatform, lights), group);
}
const GlowGroup* AcademyPlatformLightGroups(GlowLights* lights, u32* count) {
    return AcademyPlatformGroups(OwnerOf(AcademyPlatform, lights), count);
}
const u32* AcademyShuttlePlatformLightBones(GlowLights* lights, u32 group) {
    return AcademyShuttlePlatformBones(OwnerOf(AcademyShuttlePlatform, lights), group);
}
const GlowGroup* AcademyShuttlePlatformLightGroups(GlowLights* lights, u32* count) {
    return AcademyShuttlePlatformGroups(OwnerOf(AcademyShuttlePlatform, lights), count);
}

// ---- What makes them and takes them away

struct NewBuilding : NewSimpleAi {
    TABLE(NewBuilding)
    GlowLights* mLights;

    NewBuilding() {
        SET_TABLE(lbl_7FDD10FC);
        mLights = nullptr;
    }
};
CHECK_SIZEOF(NewBuilding, sizeof(AcademyBuilding));
WObject* AcademyBuildingNew() {
    NewBuilding* const building = new NewBuilding;
    return reinterpret_cast<WObject*>(building);
}

void AcademyBuildingDestroy(AcademyBuilding* building) {
    if (building->mLights) {
        GlowLightsClose(building->mLights);
        MemDelete(building->mLights);
    }
    building->mLights = nullptr;
    fn_7FD8B464(building);
    DeleteObject(building);
}

struct NewBuildingLights : NewGlowLights {
    NewBuildingLights(const u32* own) {
        mTable = lbl_7FDC3AAC;
        mReady = false;
        mTable = own;
    }
#ifndef __MWERKS__
    static void* operator new(unsigned long size) noexcept { return MemNew(size); }    // what new is in the game
#endif
};

bool AcademyBuildingInit(AcademyBuilding* building, LevelObject* record) {
    if (!fn_7FD8B4C4(building, record, 0, false, nullptr)) return false;
    if (!(record->mFlags & 0x80000)) {
        if (StrCompareNoCase(record->mModel, "gfxAcademyTower") == 0) {
            building->mLights = reinterpret_cast<GlowLights*>(new NewBuildingLights(lbl_7FDD10BC));
            GlowLightsOpen(building->mLights);
        } else if (StrCompareNoCase(record->mModel, "gfxAcademyHangar") == 0) {
            building->mLights = reinterpret_cast<GlowLights*>(new NewBuildingLights(lbl_7FDD1078));
            GlowLightsOpen(building->mLights);
        }
    }
    return true;
}

// The ones that have lights as a part of them. The object is a member here, for the reason that Shuttle.cpp gives.
// Written out in each: a common base class would be one level too many for the game's compiler to expand.
struct NewLitObject {
    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        noexcept { return WObjectNew(size); }
#endif
};
#define SET_LIT_TABLES(tables)          \
    mLights.mTable = lbl_7FDC3AAC;      \
    mLights.mReady = false;             \
    SET_TABLES(this, tables)

struct NewRadar : NewLitObject {
    NewSimpleAi mBase;
    NewGlowLights mLights;
    u8 x1d0_[sizeof(AcademyRadar) - sizeof(AcademyPlatform)];

    NewRadar() { SET_LIT_TABLES(lbl_7FDD0F90); }
};
CHECK_SIZEOF(NewRadar, sizeof(AcademyRadar));
WObject* AcademyRadarNew() { return reinterpret_cast<WObject*>(new NewRadar); }

void AcademyRadarDestroy(AcademyRadar* radar) {
    GlowLightsClose(&radar->mLights);
    fn_7FD8B464(radar);
    DeleteObject(radar);
}

bool AcademyRadarInit(AcademyRadar* radar, LevelObject* record) {
    radar->mAlarm = false;
    radar->mTurn = 0.0f;
    radar->mSpeed = lbl_8009457C;
    if (!fn_7FD8B4C4(radar, record, 2, true, nullptr)) return false;
    radar->mFlags |= 0x10000;
    BonePoseInit(radar->mPose, radar, radar->mModel,
                 static_cast<const ModelAnim*>(LevelFindAnimation(record->mModel, nullptr)));
    ModelSetShadow(radar->mModel, 0, kShadowDetailed | kShadowShared);
    ModelSetReflects(radar->mModel);
    WObjectAddKind(radar, 0x34);
    GlowLightsOpen(&radar->mLights);
    return true;
}

struct NewRadioTower : NewSimpleAi {
    TABLE(NewRadioTower)

    NewRadioTower() { SET_TABLE(lbl_7FDD0EE8); }
};
WObject* AcademyRadioTowerNew() {
    NewRadioTower* const tower = new NewRadioTower;
    return reinterpret_cast<WObject*>(tower);
}

void AcademyRadioTowerDestroy(ObjSimpleAi* tower) {
    fn_7FD8B464(tower);
    DeleteObject(tower);
}

bool AcademyRadioTowerInit(ObjSimpleAi* tower, LevelObject* record) {
    if (!fn_7FD8B4C4(tower, record, 2, true, nullptr)) return false;
    tower->mFlags |= 0x10000;
    ModelSetShadow(tower->mModel, 0, kShadowDetailed | kShadowShared);
    ModelSetReflects(tower->mModel);
    WObjectAddKind(tower, 0x34);
    return true;
}

struct NewSearchLight : NewLitObject {
    NewSimpleAi mBase;
    NewGlowLights mLights;
    u8 x1d0_[sizeof(AcademySearchLight) - sizeof(AcademyPlatform)];

    NewSearchLight() { SET_LIT_TABLES(lbl_7FDD0E20); }
};
CHECK_SIZEOF(NewSearchLight, sizeof(AcademySearchLight));
WObject* AcademySearchLightNew() {
    NewSearchLight* const light = new NewSearchLight;
    return reinterpret_cast<WObject*>(light);
}

void AcademySearchLightDestroy(AcademySearchLight* light) {
    GlowLightsClose(&light->mLights);
    fn_7FD8B464(light);
    DeleteObject(light);
}

bool AcademySearchLightInit(AcademySearchLight* light, LevelObject* record) {
    light->mNod = 0.0f;
    light->mTurn = 0.0f;
    light->mPower = 0.0f;
    light->mOn = false;
    if (!fn_7FD8B4C4(light, record, 0, false, nullptr)) return false;
    light->mFlags |= 0x10000;
    BonePoseInit(light->mPose, light, light->mModel,
                 static_cast<const ModelAnim*>(LevelFindAnimation(record->mModel, nullptr)));
    ModelSetShadow(light->mModel, 0, kShadowDetailed | kShadowShared);
    WObjectAddKind(light, 0x34);
    GlowLightsOpen(&light->mLights);
    return true;
}

struct NewPlatform : NewLitObject {
    NewSimpleAi mBase;
    NewGlowLights mLights;

    NewPlatform() { SET_LIT_TABLES(lbl_7FDD0D58); }
};
CHECK_SIZEOF(NewPlatform, sizeof(AcademyPlatform));
WObject* AcademyPlatformNew() {
    NewPlatform* const platform = new NewPlatform;
    return reinterpret_cast<WObject*>(platform);
}

void AcademyPlatformDestroy(AcademyPlatform* platform) {
    GlowLightsClose(&platform->mLights);
    fn_7FD8B464(platform);
    DeleteObject(platform);
}

bool AcademyPlatformInit(AcademyPlatform* platform, LevelObject* record) {
    if (!fn_7FD8B4C4(platform, record, 0, false, nullptr)) return false;
    platform->mFlags |= 0x10000;
    ModelSetShadow(platform->mModel, 0, kShadowDetailed | kShadowShared);
    WObjectAddKind(platform, 0x34);
    ModelSetReflects(platform->mModel);
    GlowLightsOpen(&platform->mLights);
    return true;
}

struct NewShuttlePlatform : NewLitObject {
    NewSimpleAi mBase;
    NewGlowLights mLights;
    u8 x1d0_[sizeof(AcademyShuttlePlatform) - sizeof(AcademyPlatform)];

    NewShuttlePlatform() { SET_LIT_TABLES(lbl_7FDD0C94); }
};
CHECK_SIZEOF(NewShuttlePlatform, sizeof(AcademyShuttlePlatform));
WObject* AcademyShuttlePlatformNew() {
    NewShuttlePlatform* const platform = new NewShuttlePlatform;
    return reinterpret_cast<WObject*>(platform);
}

void AcademyShuttlePlatformDestroy(AcademyShuttlePlatform* platform) {
    GlowLightsClose(&platform->mLights);
    fn_7FD8B464(platform);
    DeleteObject(platform);
}

struct NewAaBuilding : NewSimpleAi {
    TABLE(NewAaBuilding)
    ObjectId mGuns[AcademyAaBuilding::kNumGuns];

    NewAaBuilding() { SET_TABLE(lbl_7FDD0BE0); }
};
WObject* AcademyAaBuildingNew() {
    NewAaBuilding* const building = new NewAaBuilding;
    return reinterpret_cast<WObject*>(building);
}

void AcademyAaBuildingDestroy(AcademyAaBuilding* building) {
    fn_7FD8B464(building);
    for (int i = 0; i < AcademyAaBuilding::kNumGuns; i++) {
        if (building->mGuns[i] != kNoObject && ObjectById(building->mGuns[i])) ObjectDeleteById(building->mGuns[i]);
    }
    DeleteObject(building);
}

bool AcademyAaBuildingInit(AcademyAaBuilding* building, LevelObject* record) {
    if (!fn_7FD8B4C4(building, record, 2, true, nullptr)) return false;
    building->mFlags |= 0x10000;
    WObjectAddKind(building, 0x34);
    ModelSetShadow(building->mModel, 0, kShadowDetailed | kShadowShared);
    building->mGuns[0] = building->mGuns[1] = kNoObject;
    if (!(record->mFlags & 0x80000)) {
        for (int i = 0; i < AcademyAaBuilding::kNumGuns; i++) {
            gObjectPriority = 10;
            AaSlaveGun* const gun = static_cast<AaSlaveGun*>(AaSlaveGunNew());
            building->mGuns[i] = GetId(gun);
            AaSlaveGunInit(gun, record, building, i);
        }
    }
    return true;
}

bool gSlaveGunPivotKnown[2];        // worked out once for all, by mVariant
Vec3 gSlaveGunPivots[2];

bool AaSlaveGunLoad() {
    gSlaveGunPivotKnown[0] = gSlaveGunPivotKnown[1] = false;
    return false;
}

struct NewSlaveGun : NewTurret {
    TABLE(NewSlaveGun)
    u8 x348_[0x14];

    NewSlaveGun() { SET_TABLE(lbl_7FDD0B0C); }
};
CHECK_SIZEOF(NewSlaveGun, sizeof(AaSlaveGun));
WObject* AaSlaveGunNew() {
    NewSlaveGun* const gun = new NewSlaveGun;
    return reinterpret_cast<WObject*>(gun);
}

void AaSlaveGunDestroy(AaSlaveGun* gun) {
    fn_7FD8E184(gun);
    DeleteObject(gun);
}

bool AaSlaveGunInit(AaSlaveGun* gun, LevelObject* record, const WObject* building, s32 variant) {
    gun->mSide = 2;
    static_cast<LevelTurret*>(record)->mSight.mAngle = 180.0f;
    gun->mVariant = variant;
    gun->mModel = building->mModel;
    gun->mPitchFactor = -1.0f;
    if (!fn_7FD8E1F0(gun, record, record->mModel, nullptr, true, true)) {
        ObjectDelete(gun);
        return false;
    }
    gun->mPitchFactor = -1.0f;
    if (gun->mVariant == 0) {
        gun->mHeadingAnim = 0;
        gun->mPitchAnim = 4;
        gun->mMuzzleBone = 5;
    } else {
        gun->mHeadingAnim = 8;
        gun->mPitchAnim = 12;
        gun->mMuzzleBone = 9;
    }
    if (!gSlaveGunPivotKnown[gun->mVariant]) {
        gSlaveGunPivotKnown[gun->mVariant] = true;
        TurretFindPivot(gun, &gSlaveGunPivots[gun->mVariant], gun->mMuzzleBone, gun->mHeadingAnim, gun->mPitchAnim);
    }
    gun->mPivot = gSlaveGunPivots[gun->mVariant];
    gun->mOwner = GetId(building);
    gun->mGun.mFire = AaSlaveGunFire;
    gun->mGun.mShotSpeed = fn_7FC69078(10)->mSpeed;
    gun->mRecoiling = 0;
    gun->mTurnRate = 3.1415927f;
    gun->mLeastPitch = -1.3962634f;
    gun->mMostPitch = 0.0f;
    return true;
}
