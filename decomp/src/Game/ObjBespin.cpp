#include "Game/ObjBespin.hpp"

#include "Engine/ModelPackage.hpp"
#include "Engine/Vec.hpp"
#include "Game/Ai.hpp"
#include "Game/AiObjects.hpp"
#include "Game/AiShared.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Explosion.hpp"
#include "Game/Flock.hpp"
#include "Game/Game.hpp"
#include "Game/GlowLights.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjBalloonCloth.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Sounds.hpp"
#include "Game/Turret.hpp"
#include "System/Runtime.hpp"

extern const u32 lbl_7FDD4CF4[];    // OBJbespinPowerGenerator
extern const u32 lbl_7FDD4DA4[];    // OBJbespinGasContainer
extern const u32 lbl_7FDD4E64[];    // OBJbespinGasPlatform, and 0x5C behind it the one for its lights
extern const u32 lbl_7FDD4F2C[];    // OBJbespinBalloonEngine
extern const u32 lbl_7FDD4FD8[];    // OBJbespinBalloon
extern const u32 lbl_7FDD5080[];    // OBJbespinBridge
extern const u32 lbl_7FDC3AAC[];    // lights in general
extern const TypeInfo lbl_80094D08; // WObject
extern const TypeInfo lbl_80094D24; // OBJturboLaserTurret

extern const s32 kEngineFireBones[ObjBalloonEngine::kNumFires] = {1, 2, 3};
extern const s32 kBalloonTurretBones[ObjBalloon::kNumTurrets] = {2, 4, 6, 3, 5, 7};
extern const GlowGroup kPlatformGlow[2] = {
    {8, kGlowWhite, kGlowBlinkOff, 1.0f, 0.0f, 0.08f, 0.12f, -0.98f, 1.0f, 2.7f, 1.5f, 0.0f},
    {2, kGlowRed, kGlowBlinkOn, 0.8f, 0.0f, 0.2f, 0.24f, -0.98f, 1.0f, 5.0f, 1.5f, 0.0f},
};
extern const u32 kPlatformWhiteBones[16] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18};
extern const s32 kPlatformGunBones[ObjGasPlatform::kNumGuns];               // 51 to 58
extern const s32 kPlatformContainerBones[ObjGasPlatform::kNumContainers];   // 19 to 50
extern const u32 kPlatformBlueBones[2] = {1, 2};

// ---- The objects as their constructors see them

struct NewBridge : NewSimpleAi {
    TABLE(NewBridge)

    NewBridge() { SET_TABLE(lbl_7FDD5080); }
};
CHECK_SIZEOF(NewBridge, sizeof(ObjSimpleAi));
struct NewBalloon : NewSimpleAi {
    TABLE(NewBalloon)
    u8 x140_[0x28];

    NewBalloon() { SET_TABLE(lbl_7FDD4FD8); }
};
CHECK_SIZEOF(NewBalloon, sizeof(ObjBalloon));
struct NewBalloonEngine : NewSimpleAi {
    TABLE(NewBalloonEngine)
    u8 x140_[0x18];

    NewBalloonEngine() { SET_TABLE(lbl_7FDD4F2C); }
};
CHECK_SIZEOF(NewBalloonEngine, sizeof(ObjBalloonEngine));
// Its base is a member here, for the reason that Shuttle.cpp gives.
struct NewGasPlatform {
    NewSimple mObject;
    NewGlowLights mLights;
    u8 x1ac_[0xA0];

    NewGasPlatform() {
        mLights.mTable = lbl_7FDC3AAC;
        mLights.mReady = false;
        SetTable(this, 0x80, lbl_7FDD4E64);
        mLights.mTable = lbl_7FDD4E64 + 0x5C / 4;
    }

    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        noexcept { return WObjectNew(size); }
#endif
};
CHECK_SIZEOF(NewGasPlatform, sizeof(ObjGasPlatform));
struct NewGasContainer : NewSimpleAi {
    TABLE(NewGasContainer)

    NewGasContainer() { SET_TABLE(lbl_7FDD4DA4); }
};
CHECK_SIZEOF(NewGasContainer, sizeof(ObjSimpleAi));
struct NewPowerGenerator : NewSimpleAi {
    TABLE(NewPowerGenerator)
    NewLoopSound mSound;

    NewPowerGenerator() { SET_TABLE(lbl_7FDD4CF4); }
};
CHECK_SIZEOF(NewPowerGenerator, sizeof(ObjPowerGenerator));

static inline LevelObject* ObjectOfRef(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF) != 0) return nullptr;
    LevelObject* const object = gLevel.mData->mObjects[(number & 0xFFFF) - 1];
    if (object->mClass == 0) return object;
    return nullptr;
}

WObject* ObjBridgeNew() {
    NewBridge* const bridge = new NewBridge;
    return reinterpret_cast<WObject*>(bridge);
}

void ObjBridgeDestroy(ObjSimpleAi* bridge) {
    fn_7FD8B464(bridge);
    DeleteObject(bridge);
}

bool ObjBridgeInit(ObjSimpleAi* bridge, const LevelBridge* record) {
    if (!fn_7FD8B4C4(bridge, record, 0, false, nullptr)) return false;
    ObjBridgeSetPlane(bridge, record);
    return true;
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjSimpleAi* ObjBridgeDelete(ObjSimpleAi* bridge, s16 how) {
    if (bridge) {
        SetTable(bridge, 0x80, lbl_7FDD5080);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(bridge));
        if (how > 0) WObjectFree(bridge);
    }
    return bridge;
}

s32 ObjBridgeDamage(ObjSimpleAi* bridge, HitInfo* hit) {
    FlocksHit(hit);
    return ObjSimpleAiDamage(bridge, hit);
}

bool ObjBridgeWreck(ObjSimpleAi* bridge, const HitInfo* hit) {
    AiFace(bridge)->DeathSound(hit);
    AiFace(bridge)->DeathEffect(hit);
    SetRecordFlag(bridge, 0x200000);
    const LevelObject* const under = ObjectOfRef(static_cast<const LevelBridge*>(bridge->mRecord)->mUnder);
    if (under) PassHit(LevelObjectFirst(under, nullptr), 10000, hit);
    FlocksHitWithin(hit, 60.0f, true);
    ObjectDelete(bridge);
    return true;
}

void ObjBridgeDeathSound(ObjSimpleAi* bridge, const HitInfo*) { fn_7FD50CF8(&bridge->mPlace, 0x13A, 0xFFFF); }

void ObjBridgeSetPlane(ObjSimpleAi* bridge, const LevelBridge* record) {
    if (record->mPlane == -1) return;
    Vec3 a, b, c;
    ModelBonePos(&a, bridge->mModel, &bridge->mPlace, 1);
    ModelBonePos(&b, bridge->mModel, &bridge->mPlace, 2);
    ModelBonePos(&c, bridge->mModel, &bridge->mPlace, 3);
    const s32 id = bridge->mId;
    AiSharedSetPlane(&gAiShared, record->mPlane, &a, &b, &c, id);
}

bool ObjBalloonLoad(LevelBalloon* record) {
    LevelObject* const turret = ObjectOfRef(record->mTurret);
    if (turret) turret->mFlags |= 4;
    return false;
}

WObject* ObjBalloonNew() {
    NewBalloon* const balloon = new NewBalloon;
    return reinterpret_cast<WObject*>(balloon);
}

void ObjBalloonDestroy(ObjBalloon* balloon) {
    fn_7FD8B464(balloon);
    for (s32 i = 0; i < ObjBalloon::kNumTurrets; i++) {
        if (balloon->mTurrets[i] != kNoObject && ObjectById(balloon->mTurrets[i])) ObjectDeleteById(balloon->mTurrets[i]);
    }
    if (balloon->mEngine != kNoObject && ObjectById(balloon->mEngine)) ObjectDeleteById(balloon->mEngine);
    DeleteObject(balloon);
}

bool ObjBalloonInit(ObjBalloon* balloon, const LevelBalloon* record) {
    if (!fn_7FD8B4C4(balloon, record, 0, false, nullptr)) return false;
    s32 i;
    for (i = 0; i < ObjBalloon::kNumTurrets; i++) balloon->mTurretGone[i] = false;
    for (i = ObjBalloon::kNumFarTurrets; i < ObjBalloon::kNumTurrets; i++) balloon->mTurrets[i] = kNoObject;
    balloon->mNumTurrets = ObjBalloon::kNumFarTurrets;
    SpawnAtBones(balloon->mTurrets, record->mTurret, balloon->mModel, &balloon->mPlace, kBalloonTurretBones,
                 ObjBalloon::kNumFarTurrets);
    balloon->mEngine = SpawnAtBone(record->mEngine, balloon->mModel, &balloon->mPlace, 1);
    WObjectAddKind(balloon, 0x35);
    WObjectAddKind(balloon, 0x22);
    return true;
}

ObjBalloon* ObjBalloonDelete(ObjBalloon* balloon, s16 how) {
    if (balloon) {
        SetTable(balloon, 0x80, lbl_7FDD4FD8);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(balloon));
        if (how > 0) WObjectFree(balloon);
    }
    return balloon;
}

static inline const Vec3* ViewerPos() {
    return gGame.x1c8_ ? &CameraNow()->mPlace.mPos : &gCraftManager.GetCraft()->mPlace.mPos;
}

void ObjBalloonUpdate(ObjBalloon* balloon) {
    ObjSimpleAiUpdate(balloon);
    if (balloon->mEngine != kNoObject && !ObjectById(balloon->mEngine)) {
        balloon->mEngine = kNoObject;
        HurtObject(balloon->mId, 100000, gCraftManager.GetCraft()->mId);
        return;
    }
    int i;
    Vec3 way;
    VecSub(&way, &balloon->mPlace.mPos, ViewerPos());
    const f32 distance = VecLengthSq(&way);
    if (distance < 2000.0f * 2000.0f && balloon->mNumTurrets < ObjBalloon::kNumTurrets) {
        for (i = ObjBalloon::kNumFarTurrets; i < ObjBalloon::kNumTurrets; i++) {
            if (!balloon->mTurretGone[i])
                SpawnAtBones(&balloon->mTurrets[i], static_cast<const LevelBalloon*>(balloon->mRecord)->mTurret, balloon->mModel,
                             &balloon->mPlace, &kBalloonTurretBones[i], 1);
        }
        balloon->mNumTurrets = ObjBalloon::kNumTurrets;
    } else if (distance > 2500.0f * 2500.0f && balloon->mNumTurrets > ObjBalloon::kNumFarTurrets) {
        for (i = ObjBalloon::kNumFarTurrets; i < ObjBalloon::kNumTurrets; i++) {
            if (balloon->mTurrets[i] == kNoObject || !ObjectById(balloon->mTurrets[i]))
                balloon->mTurretGone[i] = true;
            else
                ObjectDeleteById(balloon->mTurrets[i]);
            balloon->mTurrets[i] = kNoObject;
        }
        balloon->mNumTurrets = ObjBalloon::kNumFarTurrets;
    }
}

// What the balloon needs of OBJturboLaserTurret
struct BalloonTurret {
    u8 x000_[0x350];
    bool x350_;                     // it goes down with its balloon, a guess
};

bool ObjBalloonWreck(ObjBalloon* balloon, const HitInfo* hit) {
    AiFace(balloon)->DeathSound(hit);
    AiFace(balloon)->DeathEffect(hit);
    SetRecordFlag(balloon, 0x200000);
    for (int i = 0; i < ObjBalloon::kNumTurrets; i++) {
        if (balloon->mTurrets[i] == kNoObject) continue;
        WObject* const object = ObjectById(balloon->mTurrets[i]);
        if (object) {
            BalloonTurret* const turret =
                static_cast<BalloonTurret*>(fn_8004DDF8(object, 0x80, &lbl_80094D24, &lbl_80094D08, 0));
            if (turret) turret->x350_ = true;
        }
        PassHit(balloon->mTurrets[i], 100000, hit);
    }
    if (balloon->mEngine != kNoObject) PassHit(balloon->mEngine, 100000, hit);
    gObjectPriority = 10;
    ObjBalloonClothFace* const cloth = reinterpret_cast<ObjBalloonClothFace*>(ObjBalloonClothNew());
    cloth->Start(&balloon->mPlace);
    ObjectDelete(balloon);
    return true;
}

void ObjBalloonDeathSound(ObjBalloon* balloon, const HitInfo*) { fn_7FD50CF8(&balloon->mPlace, 0x13B, 0xFFFF); }

bool ObjBalloonEngineLoad(LevelObject* record) {
    record->mFlags |= 4;
    return false;
}

WObject* ObjBalloonEngineNew() {
    NewBalloonEngine* const engine = new NewBalloonEngine;
    return reinterpret_cast<WObject*>(engine);
}

void ObjBalloonEngineDestroy(ObjBalloonEngine* engine) {
    for (s32 i = 0; i < ObjBalloonEngine::kNumFires; i++) {
        FireStop(engine->mFires[i], 0.0f);
        engine->mFires[i] = kNoObject;
    }
    fn_7FD8B464(engine);
    DeleteObject(engine);
}

ObjBalloonEngine* ObjBalloonEngineDelete(ObjBalloonEngine* engine, s16 how) {
    if (engine) {
        SetTable(engine, 0x80, lbl_7FDD4F2C);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(engine));
        if (how > 0) WObjectFree(engine);
    }
    return engine;
}

bool ObjBalloonEngineInit(ObjBalloonEngine* engine, const LevelObject* record) {
    for (int i = 0; i < ObjBalloonEngine::kNumFires; i++) engine->mFires[i] = kNoObject;
    if (!fn_7FD8B4C4(engine, record, 2, false, nullptr)) return false;
    ModelBonePos(&engine->mFirePos, engine->mModel, &engine->mPlace, kEngineFireBones[0]);
    WObjectAddKind(engine, 0x35);
    return true;
}

void ObjBalloonEngineLight(ObjBalloonEngine* engine) {
    FireParams fire;
    FireParamsReset(&fire);
    fire.mSpeed = 100.0f;
    fire.mRate = 1.2f;
    fire.mRingFrom = 2.0f;
    fire.mRingTo = 6.0f;
    fire.mLife = 0.5f;
    fire.mSize = 20.0f;
    fire.mSpread = 4.0f;
    for (int i = 0; i < ObjBalloonEngine::kNumFires; i++) {
        if (engine->mFires[i] == kNoObject || !ObjectById(engine->mFires[i]))
            engine->mFires[i] = FireStart(&fire, nullptr, engine->mId, kEngineFireBones[i], false);
    }
}

static inline void StopFires(ObjBalloonEngine* engine) {
    for (int i = 0; i < ObjBalloonEngine::kNumFires; i++) {
        if (engine->mFires[i] != kNoObject) FireStop(engine->mFires[i], 0.0f);
        engine->mFires[i] = kNoObject;
    }
}

void ObjBalloonEngineUpdate(ObjBalloonEngine* engine) {
    ObjSimpleAiUpdate(engine);
    Vec3 way;
    VecSub(&way, &engine->mPlace.mPos, &gObjectCamera->mPlace.mPos);
    const f32 distance = VecLengthSq(&way);
    if (VecDot(&way, &gObjectCamera->mPlace.mAxis.z) < 0.0f) {
        if (distance > 400.0f * 400.0f) StopFires(engine);
    } else if (distance > 6000.0f * 6000.0f) {
        StopFires(engine);
    } else {
        ObjBalloonEngineLight(engine);
    }
}

WObject* ObjGasPlatformNew() {
    NewGasPlatform* const platform = new NewGasPlatform;
    return reinterpret_cast<WObject*>(platform);
}

void ObjGasPlatformDestroy(ObjGasPlatform* platform) {
    GlowLightsClose(&platform->mLights);
    fn_7FD8B2F0(platform);
    for (s32 i = 0; i < ObjGasPlatform::kNumGuns; i++) {
        if (platform->mGuns[i] != kNoObject && ObjectById(platform->mGuns[i])) ObjectDeleteById(platform->mGuns[i]);
    }
    for (s32 i = 0; i < ObjGasPlatform::kNumContainers; i++) {
        if (platform->mContainers[i] != kNoObject && ObjectById(platform->mContainers[i])) ObjectDeleteById(platform->mContainers[i]);
    }
    DeleteObject(platform);
}

bool ObjGasPlatformInit(ObjGasPlatform* platform, LevelObject* record) {
    s32 i;
    for (i = 0; i < ObjGasPlatform::kNumGuns; i++) platform->mGuns[i] = kNoObject;
    for (i = 0; i < ObjGasPlatform::kNumContainers; i++) platform->mContainers[i] = kNoObject;
    WObjectAddKind(platform, 0x27);
    if (!fn_7FD8B35C(platform, record, nullptr)) return true;
    const LevelGasPlatform* const parts = reinterpret_cast<const LevelGasPlatform*>(record);
    SpawnAtBones(platform->mGuns, parts->mGuns, platform->mModel, &platform->mPlace, kPlatformGunBones,
                 ObjGasPlatform::kNumGuns);
    SpawnAtBones(platform->mContainers, parts->mContainers, platform->mModel, &platform->mPlace, kPlatformContainerBones,
                 ObjGasPlatform::kNumContainers);
    WObjectAddKind(platform, 0x35);
    WObjectAddKind(platform, 0x22);
    GlowLightsOpen(&platform->mLights);
    return true;
}

const GlowGroup* ObjGasPlatformGlowGroups(ObjGasPlatform*, u32* count) {
    *count = 2;
    return kPlatformGlow;
}

const u32* ObjGasPlatformGlowBones(ObjGasPlatform*, u32 group) {
    if (group == 0) return kPlatformWhiteBones;
    return kPlatformBlueBones;
}

ObjGasPlatform* ObjGasPlatformDelete(ObjGasPlatform* platform, s16 how) {
    if (platform) {
        SetTable(platform, 0x80, lbl_7FDD4E64);
        SetTable(platform, 0x1A8, lbl_7FDD4E64 + 0x5C / 4);
        CloseSimple(reinterpret_cast<ObjectFront*>(platform));
        if (how > 0) WObjectFree(platform);
    }
    return platform;
}

void ObjGasPlatformUpdate(ObjGasPlatform* platform) {
    GlowLightsUpdate(&platform->mLights, platform);
    ObjSimpleUpdate(platform);
}

void ObjGasPlatformPlace(ObjGasPlatform* platform) {
    GlowLightsUpdate(&platform->mLights, platform);
    ObjSimplePlace(platform);
}

bool ObjGasContainerLoad(LevelObject* record) {
    record->mFlags |= 4;
    return false;
}

WObject* ObjGasContainerNew() {
    NewGasContainer* const container = new NewGasContainer;
    return reinterpret_cast<WObject*>(container);
}

void ObjGasContainerDestroy(ObjSimpleAi* container) {
    fn_7FD8B464(container);
    DeleteObject(container);
}

bool ObjGasContainerInit(ObjSimpleAi* container, const LevelObject* record) {
    if (!fn_7FD8B4C4(container, record, 3, false, nullptr)) return false;
    WObjectAddKind(container, 0x35);
    WObjectAddKind(container, 0x22);
    return true;
}

ObjSimpleAi* ObjGasContainerDelete(ObjSimpleAi* container, s16 how) {
    if (container) {
        SetTable(container, 0x80, lbl_7FDD4DA4);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(container));
        if (how > 0) WObjectFree(container);
    }
    return container;
}

void ObjGasContainerDeathSound(ObjSimpleAi* container, const HitInfo*) { fn_7FD50CF8(&container->mPlace, 0x13C, 0xFFFF); }

WObject* ObjPowerGeneratorNew() {
    NewPowerGenerator* const generator = new NewPowerGenerator;
    return reinterpret_cast<WObject*>(generator);
}

void ObjPowerGeneratorDestroy(ObjPowerGenerator* generator) {
    fn_7FD4E02C(&generator->mSound);
    fn_7FD8B464(generator);
    DeleteObject(generator);
}

bool ObjPowerGeneratorInit(ObjPowerGenerator* generator, const LevelObject* record) {
    if (!fn_7FD8B4C4(generator, record, 2, false, nullptr)) return false;
    fn_7FD4DFC8(&generator->mSound, 0x13D, 0x7F, false, true);
    fn_7FD4E088(&generator->mSound, &generator->mPlace, 0x7F);
    return true;
}

ObjPowerGenerator* ObjPowerGeneratorDelete(ObjPowerGenerator* generator, s16 how) {
    if (generator) {
        SetTable(generator, 0x80, lbl_7FDD4CF4);
        CloseSimpleAi(reinterpret_cast<ObjectFront*>(generator));
        if (how > 0) WObjectFree(generator);
    }
    return generator;
}

bool ObjPowerGeneratorWreck(ObjPowerGenerator* generator, const HitInfo* hit) {
    fn_7FD4E02C(&generator->mSound);
    return ObjSimpleAiWreck(generator, hit);
}

void ObjPowerGeneratorDeathSound(ObjPowerGenerator* generator, const HitInfo*) {
    fn_7FD50CF8(&generator->mPlace, 0x13E, 0xFFFF);
}

// What the lights' own table calls
static inline ObjGasPlatform* LightsOwner(GlowLights* lights) {
    return reinterpret_cast<ObjGasPlatform*>(reinterpret_cast<u8*>(lights) - sizeof(ObjSimple));
}

const u32* ObjGasPlatformLightsBones(GlowLights* lights, u32 group) { return ObjGasPlatformGlowBones(LightsOwner(lights), group); }

const GlowGroup* ObjGasPlatformLightsGroups(GlowLights* lights, u32* count) {
    return ObjGasPlatformGlowGroups(LightsOwner(lights), count);
}
