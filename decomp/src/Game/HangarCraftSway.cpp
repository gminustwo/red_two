#include "Engine/Camera.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Game.hpp"
#include "Game/Hangar.hpp"
#include "Game/HangarCraft.hpp"
#include "Game/ObjectRegistry.hpp"
#include "System/Random.hpp"

// The second half of the game's file OBJhangarCraft; the first ends before 7FD60328.

struct PilotBone {
    s16 mBone;                      // -1 for no pilot
    s16 mCalamariBone;              // in the model for the other pilot
};

static const PilotBone kHangarXWingPilots[ObjHangarCraft::kPilots] = {{57, 46}, {-1, -1}};
static const PilotBone kHangarYWingPilots[ObjHangarCraft::kPilots] = {{21, 21}, {-1, -1}};
static const PilotBone kHangarAWingPilots[ObjHangarCraft::kPilots] = {{48, 36}, {-1, -1}};
static const PilotBone kHangarBWingPilots[ObjHangarCraft::kPilots] = {{36, 30}, {-1, -1}};
static const PilotBone kHangarFalconPilots[ObjHangarCraft::kPilots] = {{56, -1}, {-1, -1}};
static const PilotBone kHangarSnowspeederPilots[ObjHangarCraft::kPilots] = {{42, 42}, {43, 43}};
static const PilotBone kHangarNsfPilots[ObjHangarCraft::kPilots] = {{1, -1}, {-1, -1}};
static const PilotBone kHangarRudiPilots[ObjHangarCraft::kPilots] = {{9, -1}, {-1, -1}};

static const PilotBone* const kHangarPilotBones[kNumHangarCraft] = {
    kHangarXWingPilots, kHangarYWingPilots, kHangarAWingPilots, kHangarBWingPilots, kHangarSnowspeederPilots, kHangarFalconPilots, nullptr, nullptr, nullptr,
    kHangarNsfPilots, nullptr, kHangarRudiPilots, nullptr, nullptr};

static const u32 kHangarXWingEngines[2][4] = {{6, 11, 17, 22}, {6, 11, 17, 22}};
static const u32 kHangarYWingEngines[] = {8, 7};
static const u32 kHangarAWingEngines[2][2] = {{17, 13}, {17, 13}};
static const u32 kHangarBWingEngines[2][4] = {{11, 10, 14, 9}, {13, 15, 14, 16}};
static const u32 kHangarCloudCarEngines[] = {0, 0};
static const u32 kHangarSlaveWideEngines[] = {6, 7, 8};
static const u32 kHangarSlaveEngines[] = {4, 5};
static const u32 kHangarFalconEngines[] = {7, 12, 11, 10, 9, 8, 14, 15, 16, 17, 18};
static const u32 kHangarSkyhopperEngines[] = {0};
static const u32 kHangarShuttleFlames[] = {6, 5};
static const u32 kHangarShuttleEngines[] = {1, 6, 4, 2, 5, 3};
static const u32 kHangarNsfEngines[] = {5, 6};

void HangarCraftDraw(ObjHangarCraft* craft, s32 pass) {
    Mtx34 matrix = craft->mMatrix;
    switch (pass) {
    case 1:
        craft->xdc_ = ModelDraw(craft->mModel, 0, &matrix, 0, 0.0f);
        for (s32 i = 0; i < ObjHangarCraft::kPilots; i++) {
            if (craft->mPilots[i]) {
                Mtx34 place;
                ModelBoneUnscaled(&place, craft->mModel, &matrix, craft->mPilotBones[i]);
                ModelMoved(craft->mPilots[i]);
                ModelDraw(craft->mPilots[i], 0, &place, 0, 0.0f);
            }
        }
        break;
    case 2:
        if (craft->xdc_) {
            if (craft->mGlows[0]) fn_7FC3DACC(craft->mGlows[0], &craft->mPlace, pass);
            if (craft->mGlows[1]) fn_7FC3DACC(craft->mGlows[1], &craft->mPlace, pass);
            if (craft->mFlames[0]) fn_7FC3DD88(craft->mFlames[0], &craft->mPlace, pass);
            if (craft->mFlames[1]) fn_7FC3DD88(craft->mFlames[1], &craft->mPlace, pass);
        }
        break;
    }
}

void HangarCraftSwayStart(ObjHangarCraft* craft, bool leaves) {
    craft->mSways = true;
    if (!leaves) {
        craft->mRest = craft->mPlace;
        craft->mPhases.mRise = RandomFloatAround(1.0f);
        craft->mPhases.mRoll = RandomFloatAround(1.0f);
        craft->mPhases.mPitch = RandomFloatAround(1.0f);
        craft->mPhases.mYaw = RandomFloatAround(1.0f);
        craft->mSpeeds.mRise = RandomFloatUpTo(0.5f);
        craft->mSpeeds.mRoll = RandomFloatUpTo(0.5f);
        craft->mSpeeds.mPitch = RandomFloatUpTo(0.5f);
        craft->mSpeeds.mYaw = RandomFloatUpTo(0.5f);
        craft->mSizes.mRise = 0.03f + RandomFloatUpTo(0.07f);
        craft->mSizes.mRoll = RandomFloatUpTo(1.8f);
        craft->mSizes.mPitch = RandomFloatUpTo(1.5f);
        craft->mSizes.mYaw = RandomFloatUpTo(0.3f);
    } else {
        switch (craft->mCraft) {
        case kHangarRudi: craft->mSways = false; break;
        default:
            craft->mRest = craft->mPlace;
            craft->mPhases.mRise = 0.0f;
            craft->mPhases.mRoll = 0.0f;
            craft->mPhases.mPitch = 0.0f;
            craft->mPhases.mYaw = 0.0f;
            craft->mSpeeds.mRise = RandomFloatUpTo(0.5f);
            craft->mSpeeds.mRoll = RandomFloatUpTo(0.5f);
            craft->mSpeeds.mPitch = RandomFloatUpTo(0.5f);
            craft->mSpeeds.mYaw = RandomFloatUpTo(0.5f);
            if (gGame.mMission != kLevelHangar20) {
                craft->mSizes.mRise = 1.0f + RandomFloatUpTo(0.5f);
            } else {
                craft->mSizes.mRise = 0.0f;
            }
            craft->mSizes.mRoll = RandomFloatUpTo(10.0f);
            craft->mSizes.mPitch = RandomFloatUpTo(0.5f);
            craft->mSizes.mYaw = RandomFloatUpTo(5.0f);
            break;
        }
    }
}

#define SWAY_ON(craft, way)                                                                         \
    while ((craft->mPhases.way += craft->mSpeeds.way * gObjectDelta) > 1.0f) craft->mPhases.way -= 2.0f

static inline void SwayPhases(ObjHangarCraft* craft) {
    SWAY_ON(craft, mRise);
    SWAY_ON(craft, mRoll);
    SWAY_ON(craft, mPitch);
    SWAY_ON(craft, mYaw);
}

static inline void SetVec(Vec3* out, f32 x, f32 y, f32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

#define SWAY_ROTATION(craft, rotation)                                                              \
    Mtx34 matrix;                                                                                   \
    Vec4 rotation;                                                                                  \
    Vec3 sines;                                                                                     \
    SetVec(&sines, 3.1415927f * craft->mPhases.mRoll, 3.1415927f * craft->mPhases.mYaw,             \
           3.1415927f * craft->mPhases.mPitch);                                                     \
    fn_7FC8DE84(&sines);                                                                            \
    fn_7FC900A8(&matrix, sines.x * craft->mSizes.mRoll);                                            \
    fn_7FC908C0(&matrix, sines.y * craft->mSizes.mYaw);                                             \
    fn_7FC90820(&matrix, sines.z * craft->mSizes.mPitch);                                           \
    fn_7FC8F184(&rotation, &matrix)

#define SWAY_RISE(craft) craft->mPlace.mPos.y += craft->mSizes.mRise * fn_80053A18(3.1415927f * craft->mPhases.mRise)

void HangarCraftSway(ObjHangarCraft* craft) {
    if (!craft->mSways) return;
    if (!craft->mLeaves) {
        if (craft->mRecord->mStill == 0) {
            SwayPhases(craft);
            SWAY_ROTATION(craft, rotation);
            craft->mPlace = craft->mRest;
            PlacementRotate(&craft->mPlace, &rotation);
            SWAY_RISE(craft);
        }
    } else {
        SwayPhases(craft);                  // on from where the scene has put it
        SWAY_ROTATION(craft, rotation);
        PlacementRotate(&craft->mPlace, &rotation);
        SWAY_RISE(craft);
    }
}

static inline void StandStill(ObjHangarCraft* craft) {
    Placement* const to = &craft->mPlace;
    *to = craft->mRest;
}

bool HangarCraftX44(ObjHangarCraft* craft, bool leaves) {
    if (leaves) {
        if (craft->mChosen) {
            craft->mLeaves = true;
            HangarCraftSwayStart(craft, true);
            HangarCraftMakePilots(craft);
            HangarCraftMakeEngines(craft);
        }
    } else if (craft->mSways && craft->mChosen) {
        StandStill(craft);
    }
    return true;
}

void HangarCraftSetChosen(ObjHangarCraft* craft, bool chosen) { craft->mChosen = chosen; }

void HangarCraftMakePilots(ObjHangarCraft* craft) {
    const PilotBone* const bones = kHangarPilotBones[craft->mCraft];
    if (!bones) return;
    for (s32 i = 0; i < ObjHangarCraft::kPilots; i++) {
        const s16 bone = craft->mCalamari ? bones[i].mCalamariBone : bones[i].mBone;
        if (bone != -1) {
            craft->mPilotBones[i] = bone;
            craft->mPilots[i] = ModelNew("PilotPlayer", 0);
            ModelPose(craft->mPilots[i]);
        }
    }
}

void HangarCraftCallback(ObjHangarCraft* craft, ModelDrawPart* part) { HangarCraftLight(craft, part); }

void HangarCraftLight(ObjHangarCraft* craft, ModelDrawPart* part) {
    fn_7FD61330(craft, craft->mChosen, craft->mCalamari, craft->mCraft, part);
}

#define SHOWN_IF(condition, matrix)                                                                 \
    if (condition) {                                                                                \
        *reinterpret_cast<Mtx34*>(part->x0c_) = *(matrix);                                          \
    } else {                                                                                        \
        return false;                                                                               \
    }                                                                                               \
    return true

bool CockpitLightXWing(ModelDrawPart* part, bool calamari, bool lit, const Mtx34* matrix) {
    if (!calamari) {
        switch (part->x10_) {
        case 3: case 8: case 14: case 19: case 33: case 35: case 38: case 40: case 44: case 46: case 49: case 51:
            SHOWN_IF(lit, matrix);
        case 4: case 9: case 15: case 20: case 34: case 36: case 39: case 41: case 45: case 47: case 50: case 52:
            SHOWN_IF(!lit, matrix);
        }
    } else {
        switch (part->x10_) {
        case 3: case 8: case 14: case 19: case 33: case 35: case 38: case 40: SHOWN_IF(lit, matrix);
        case 4: case 9: case 15: case 20: case 34: case 36: case 39: case 41: SHOWN_IF(!lit, matrix);
        }
    }
    return false;
}

bool CockpitLightAWing(ModelDrawPart* part, bool calamari, bool lit, const Mtx34* matrix) {
    if (!calamari) {
        switch (part->x10_) {
        case 9: case 10: case 13: case 17: case 23: case 24: case 27: case 29: case 34: case 36: case 39: case 42:
            SHOWN_IF(lit, matrix);
        case 5: case 6: case 14: case 18: case 21: case 22: case 26: case 30: case 33: case 35: case 38: case 41:
            SHOWN_IF(!lit, matrix);
        }
    } else {
        switch (part->x10_) {
        case 9: case 10: case 14: case 17: case 22: case 24: case 27: case 30: SHOWN_IF(lit, matrix);
        case 7: case 8: case 13: case 18: case 21: case 23: case 26: case 29: SHOWN_IF(!lit, matrix);
        }
    }
    return false;
}

bool CockpitLightBWing(ModelDrawPart* part, bool calamari, bool lit, const Mtx34* matrix) {
    if (!calamari) {
        switch (part->x10_) {
        case 15: case 23: case 29: SHOWN_IF(lit, matrix);
        case 14: case 24: case 30: SHOWN_IF(!lit, matrix);
        }
    } else {
        switch (part->x10_) {
        case 7: case 23: SHOWN_IF(lit, matrix);
        case 8: case 24: SHOWN_IF(!lit, matrix);
        }
    }
    return false;
}

#define MOVED_UNLESS(condition, matrix)                                                             \
    if (condition) {                                                                                \
        fn_7FC8FC80(reinterpret_cast<Mtx34*>(part->x0c_));                                          \
    } else {                                                                                        \
        *reinterpret_cast<Mtx34*>(part->x0c_) = *(matrix);                                          \
    }                                                                                               \
    return true

bool fn_7FD61330(const WObject* object, bool lit, bool calamari, u32 ship, ModelDrawPart* part) {
    if (!object || !gObjectCamera) return false;
    // Everything with this matrix lands far behind the camera
    Mtx34 away;
    Vec3 behind;
    PlacementMatrix(&object->mPlace, &away);
    fn_7FC904DC(&away, &away);
    VecAddScaled(&behind, &gObjectCamera->mPlace.mPos, &gObjectCamera->mPlace.mAxis.z, -4000.0f);
    fn_7FC8F9F0(&behind, &away, &behind);
    fn_7FC8FEFC(&away, &behind);
    switch (ship) {
    case kHangarXWing: return CockpitLightXWing(part, calamari, lit, &away);
    case kHangarYWing:
        switch (part->x10_) {
        case 12: case 16: SHOWN_IF(lit, &away);
        case 11: case 17: SHOWN_IF(!lit, &away);
        }
        return false;
    case kHangarAWing: return CockpitLightAWing(part, calamari, lit, &away);
    case kHangarBWing: return CockpitLightBWing(part, calamari, lit, &away);
    case kHangarFalcon:
        switch (part->x10_) {
        case 3: case 43: SHOWN_IF(lit, &away);
        case 2: case 42: SHOWN_IF(!lit, &away);
        }
        return false;
    case kHangarShuttle:
        switch (part->x10_) {
        case 36: SHOWN_IF(lit, &away);
        case 31: SHOWN_IF(!lit, &away);
        }
        return false;
    case kHangarTie:
        switch (part->x10_) {
        case 2: case 3: MOVED_UNLESS(lit, &away);
        }
        return false;
    case kHangarVader:
        switch (part->x10_) {
        case 0: case 1: case 2: case 3: MOVED_UNLESS(lit, &away);
        }
        return false;
    case kHangarSlave:
        switch (part->x10_) {
        case 11: case 33: SHOWN_IF(lit, &away);
        case 12: case 32: SHOWN_IF(!lit, &away);
        }
        return false;
    }
    return false;
}

const u32* HangarNsfFlamesBones(ShipFlames*) { return kHangarNsfEngines; }
const u32* HangarNsfGlowBones(ShipGlow*) { return kHangarNsfEngines; }
const u32* HangarShuttleFlamesBones(ShipFlames*) { return kHangarShuttleFlames; }
const u32* HangarShuttleGlowBones(ShipGlow*) { return kHangarShuttleEngines; }
const u32* HangarSkyhopperFlamesBones(ShipFlames*) { return kHangarSkyhopperEngines; }
const u32* HangarSkyhopperGlowBones(ShipGlow*) { return kHangarSkyhopperEngines; }
const u32* HangarSlaveWideFlamesBones(ShipFlames*) { return kHangarSlaveWideEngines; }
const u32* HangarSlaveFlamesBones(ShipFlames*) { return kHangarSlaveEngines; }
const u32* HangarSlaveWideGlowBones(ShipGlow*) { return kHangarSlaveWideEngines; }
const u32* HangarSlaveGlowBones(ShipGlow*) { return kHangarSlaveEngines; }
const u32* HangarCloudCarFlamesBones(ShipFlames*) { return kHangarCloudCarEngines; }
const u32* HangarCloudCarGlowBones(ShipGlow*) { return kHangarCloudCarEngines; }
const u32* HangarFalconFlamesBones(ShipFlames*) { return kHangarFalconEngines; }
const u32* HangarFalconGlowBones(ShipGlow*) { return kHangarFalconEngines; }
const u32* HangarBWingFlamesBones(ShipFlames* flames) { return kHangarBWingEngines[flames->mKind]; }
const u32* HangarBWingGlowBones(ShipGlow* glow) { return kHangarBWingEngines[glow->mKind]; }
const u32* HangarAWingFlamesBones(ShipFlames* flames) { return kHangarAWingEngines[flames->mKind]; }
const u32* HangarAWingGlowBones(ShipGlow* glow) { return kHangarAWingEngines[glow->mKind]; }
const u32* HangarYWingFlamesBones(ShipFlames*) { return kHangarYWingEngines; }
const u32* HangarYWingGlowBones(ShipGlow*) { return kHangarYWingEngines; }
const u32* HangarXWingFlamesBones(ShipFlames* flames) { return kHangarXWingEngines[flames->mKind]; }
const u32* HangarXWingGlowBones(ShipGlow* glow) { return kHangarXWingEngines[glow->mKind]; }
const u32* HangarXWingInnerGlowBones(ShipGlow* glow) { return kHangarXWingEngines[glow->mKind]; }
