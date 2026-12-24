#include "Game/ObjYavin.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/Bolts.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Sounds.hpp"

extern const u32 lbl_7FDD84F0[];    // OBJyavinScoutTower
extern const u32 lbl_7FDD85A8[];    // OBJyavinRebelTurret
extern const u32 lbl_7FDD8678[];    // OBJyavinTempleDoor
extern const u32 lbl_7FDD8730[];    // OBJyavinTemple

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjSimple* ObjTempleDelete(ObjSimple* temple, s16 how) {
    if (temple) {
        SetTable(temple, 0x80, lbl_7FDD8730);
        CloseSimple(reinterpret_cast<ObjectFront*>(temple));
        if (how > 0) WObjectFree(temple);
    }
    return temple;
}

ObjTempleDoor* ObjTempleDoorDelete(ObjTempleDoor* door, s16 how) {
    if (door) {
        SetTable(door, 0x80, lbl_7FDD8678);
        fn_7FC99A08(door->mPose, -1);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(door));
        if (how > 0) WObjectFree(door);
    }
    return door;
}

static inline s32 FlagNumber(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF) return 0;
    if ((ref >> 16 & 0xFF) == 3) return ref & 0xFFFF;
    if ((ref >> 16 & 0xFF) == 1) return (ref & 0xFFFF) + 0x80;
    return 0;
}

void ObjTempleDoorUpdate(ObjTempleDoor* door) {
    const s32 flag = FlagNumber(static_cast<const LevelTempleDoor*>(door->mRecord)->mFlag);
    if (flag > 0) {
        Placement place;            // where its sounds come from; the axes are never set
        place.mPos.x = 4806.0f;
        place.mPos.y = 44.5f;
        place.mPos.z = 4644.2f;
        VecZero(&place.x30_);
        place.x3c_ = 0.0f;
        if (!door->mOpened && TestFlag(flag)) {
            sndFXKeyOff(door->mSound);
            door->mSound = fn_7FD512F8(0x190, &place, 1);
            door->mOpened = 1;
        } else if (door->mOpened && !TestFlag(flag)) {
            sndFXKeyOff(door->mSound);
            door->mSound = fn_7FD512F8(0x191, &place, 1);
            door->mOpened = 0;
        }
        const f32 before = door->mOpen;
        if (door->mOpened && door->mOpen < 1.0f && (door->mOpen += 0.5f * gObjectDelta) > 1.0f)
            door->mOpen = 1.0f;
        else if (!door->mOpened && door->mOpen > 0.0f && (door->mOpen -= 0.5f * gObjectDelta) < 0.0f)
            door->mOpen = 0.0f;
        if (before != door->mOpen) {
            fn_7FC99AC0(door->mPose, 0, door->mOpen);
            fn_7FC99AE8(door->mPose);
            ModelPoseFor(door, door->mModel);
        }
    }
    ObjSimpleAiUpdate(door);
}

bool ObjTempleDoorWreck(ObjTempleDoor* door, const HitInfo* hit) {
    AiFace(door)->DeathSound(hit);
    AiFace(door)->DeathEffect(hit);
    SetRecordFlag(door, 0x200000);
    ObjectDelete(door);
    return true;
}

void ObjTempleDoorDeathSound(ObjTempleDoor* door, const HitInfo*) { fn_7FD512F8(0x192, &door->mPlace, 0); }

YavinTurret* RebelTurretDelete(YavinTurret* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDD85A8);
        CloseTurret(reinterpret_cast<ObjectFront*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

static inline void ShowPose(Turret* turret) {
    if (!turret->mPoseChanged) return;
    fn_7FC99AE8(turret->mPose);
    ModelPoseFor(turret, turret->mModel);
    TurretPlaceMuzzle(turret);
    turret->mPoseChanged = 0;
}

void RebelTurretUpdate(YavinTurret* turret) {
    TurretUpdate(turret);
    ShowPose(turret);
}

void RebelTurretFire(WObject* object, AiGun* gun) {
    YavinTurret* const turret = static_cast<YavinTurret*>(object);
    turret->mShot = (turret->mShot + 1) & 3;
    Placement muzzle;
    ModelBonePlace(&muzzle, turret->mModel, &turret->mPlace, 4);
    AiGunAim(&turret->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(0x18);
    WeaponFlash(GetId(turret), 4, kBoltGreen, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, gun->mShotSpeed, kBoltGreen, data->mDamage, GetId(turret), true,
                turret->mPlace.x3c_, 0.0f);
    fn_7FD512F8(0x18A, &muzzle, 0);
    if (gun->mOrdered < 1) AiGunOrder(gun, 0.15f);
}

void RebelTurretTurning(YavinTurret* turret, const Placement* place, f32 heading, f32 pitch) {
    fn_7FD4E278(&turret->mTurnSound, 0x18C, place, heading, pitch, 0.002f, 0.002f);
}

void RebelTurretDeathSound(YavinTurret* turret, const HitInfo*) { fn_7FD50CF8(&turret->mPlace, 0x18B, 0xFFFF); }

YavinTurret* ScoutTowerDelete(YavinTurret* turret, s16 how) {
    if (turret) {
        SetTable(turret, 0x80, lbl_7FDD84F0);
        CloseTurret(reinterpret_cast<ObjectFront*>(turret));
        if (how > 0) WObjectFree(turret);
    }
    return turret;
}

void ScoutTowerUpdate(YavinTurret* turret) {
    TurretUpdate(turret);
    ShowPose(turret);
}

void ScoutTowerFire(WObject* object, AiGun* gun) {
    YavinTurret* const turret = static_cast<YavinTurret*>(object);
    const s32 bone = turret->mMuzzleBone;
    turret->mShot = (turret->mShot + 1) & 3;
    Placement muzzle;
    ModelBonePlace(&muzzle, turret->mModel, &turret->mPlace, bone);
    AiGunAim(&turret->mGun, &muzzle, nullptr);
    const WeaponData* const data = fn_7FC69078(0x18);
    WeaponFlash(GetId(turret), bone, kBoltGreen, data);
    fn_7FC6EF8C(&muzzle, data->mWidth, data->mLength, gun->mShotSpeed, kBoltGreen, data->mDamage, GetId(turret), true,
                turret->mPlace.x3c_, 0.0f);
    fn_7FD512F8(0x18D, &muzzle, 0);
    if (gun->mOrdered < 1) AiGunOrder(gun, 0.15f);
}

void ScoutTowerTurning(YavinTurret* turret, const Placement* place, f32 heading, f32 pitch) {
    fn_7FD4E278(&turret->mTurnSound, 0x18F, place, heading, pitch, 0.002f, 0.002f);
}

void ScoutTowerDeathSound(YavinTurret* turret, const HitInfo*) { fn_7FD50CF8(&turret->mPlace, 0x18E, 0xFFFF); }

// ---- What makes them and takes them away

struct NewTemple : NewSimple {
    TABLE(NewTemple)

    NewTemple() { SET_TABLE(lbl_7FDD8730); }
};

WObject* ObjTempleNew() {
    NewTemple* const temple = new NewTemple;
    return reinterpret_cast<WObject*>(temple);
}

void ObjTempleDestroy(ObjSimple* temple) {
    fn_7FD8B2F0(temple);
    DeleteObject(temple);
}

bool ObjTempleInit(ObjSimple* temple, LevelObject* record) {
    WObjectAddKind(temple, 8);
    WObjectAddKind(temple, 0x22);
    return fn_7FD8B35C(temple, record, nullptr);
}

struct NewTempleDoor : NewSimpleAi {
    TABLE(NewTempleDoor)
    u8 x140_[0x18];

    NewTempleDoor() { SET_TABLE(lbl_7FDD8678); }
};
CHECK_SIZEOF(NewTempleDoor, sizeof(ObjTempleDoor));

WObject* ObjTempleDoorNew() {
    NewTempleDoor* const door = new NewTempleDoor;
    return reinterpret_cast<WObject*>(door);
}

void ObjTempleDoorDestroy(ObjTempleDoor* door) {
    fn_7FD8B464(door);
    DeleteObject(door);
}

bool ObjTempleDoorInit(ObjTempleDoor* door, const LevelObject* record) {
    WObjectAddKind(door, 0x22);
    if (!fn_7FD8B4C4(door, record, 0, false, nullptr)) return false;
    door->mOpened = false;
    door->mOpen = 0.0f;
    BonePoseInit(door->mPose, door, door->mModel, static_cast<const ModelAnim*>(LevelFindAnimation(record->mModel, nullptr)));
    ModelSetShadow(door->mModel, 0, kShadowDetailed | kShadowShared);
    WObjectAddKind(door, 0x34);
    door->mSound = 0xFFFFFFFF;
    return true;
}

bool gRebelTurretPivotKnown;        // worked out once for all of a kind
bool gScoutTowerPivotKnown;
Vec3 gRebelTurretPivot;
Vec3 gScoutTowerPivot;

struct NewRebelTurret : NewTurret {
    TABLE(NewRebelTurret)
    s32 mShot;

    NewRebelTurret() { SET_TABLE(lbl_7FDD85A8); }
};
CHECK_SIZEOF(NewRebelTurret, sizeof(YavinTurret));

bool RebelTurretLoad() {
    gRebelTurretPivotKnown = false;
    return false;
}

WObject* RebelTurretNew() {
    NewRebelTurret* const turret = new NewRebelTurret;
    return reinterpret_cast<WObject*>(turret);
}

void RebelTurretDestroy(YavinTurret* turret) {
    fn_7FD8E184(turret);
    DeleteObject(turret);
}

bool RebelTurretInit(YavinTurret* turret, LevelObject* record) {
    turret->mSide = 1;
    static_cast<LevelTurret*>(record)->mSight.mAngle = 180.0f;
    reinterpret_cast<LevelBehavior*>(record->x50_)->mSide = 1;
    if (!fn_7FD8E1F0(turret, record, record->mModel, nullptr, false, true)) {
        ObjectDelete(turret);
        return false;
    }
    turret->mHeadingAnim = 0;
    turret->mPitchAnim = 4;
    turret->mMuzzleBone = 4;
    if (!gRebelTurretPivotKnown) {
        gRebelTurretPivotKnown = true;
        TurretFindPivot(turret, &gRebelTurretPivot, turret->mMuzzleBone, turret->mHeadingAnim, turret->mPitchAnim);
    }
    turret->mPivot = gRebelTurretPivot;
    turret->mGun.mFire = RebelTurretFire;
    turret->mGun.mShotSpeed = 400.0f;
    turret->mTurnRate = 3.1415927f;
    turret->mLeastPitch = 0.0f;
    turret->mMostPitch = 1.5707964f;
    turret->mPitchFactor = -1.0f;
    turret->mDestroyed = 0;
    return true;
}

struct NewScoutTower : NewTurret {
    TABLE(NewScoutTower)
    s32 mShot;

    NewScoutTower() { SET_TABLE(lbl_7FDD84F0); }
};
CHECK_SIZEOF(NewScoutTower, sizeof(YavinTurret));

bool ScoutTowerLoad() {
    gScoutTowerPivotKnown = false;
    return false;
}

WObject* ScoutTowerNew() {
    NewScoutTower* const turret = new NewScoutTower;
    return reinterpret_cast<WObject*>(turret);
}

void ScoutTowerDestroy(YavinTurret* turret) {
    fn_7FD8E184(turret);
    DeleteObject(turret);
}

bool ScoutTowerInit(YavinTurret* turret, LevelObject* record) {
    turret->mSide = 1;
    static_cast<LevelTurret*>(record)->mSight.mAngle = 180.0f;
    reinterpret_cast<LevelBehavior*>(record->x50_)->mSide = 1;
    if (!fn_7FD8E1F0(turret, record, record->mModel, nullptr, false, true)) {
        ObjectDelete(turret);
        return false;
    }
    turret->mHeadingAnim = 4;
    turret->mPitchAnim = 8;
    turret->mMuzzleBone = 3;
    if (!gScoutTowerPivotKnown) {
        gScoutTowerPivotKnown = true;
        TurretFindPivot(turret, &gScoutTowerPivot, turret->mMuzzleBone, turret->mHeadingAnim, turret->mPitchAnim);
    }
    turret->mPivot = gScoutTowerPivot;
    turret->mGun.mFire = ScoutTowerFire;
    turret->mGun.mShotSpeed = 400.0f;
    turret->mTurnRate = 3.1415927f;
    turret->mLeastPitch = 0.0f;
    turret->mMostPitch = 1.5707964f;
    turret->mPitchFactor = -1.0f;
    turret->mDestroyed = 0;
    return true;
}
