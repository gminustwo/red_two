#pragma once

#include "Engine/VertexMesh.hpp"
#include "Game/GlowLights.hpp"
#include "Game/RayCast.hpp"
#include "Game/SimpleObjects.hpp"
#include "Game/Sounds.hpp"
#include "Game/Turret.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The Prisons of the Maw: its buildings and rails (OBJmawBase), the train (OBJmawTrainEngine), two guns (OBJmawGunTower,
// OBJmawGunSphere), and the force field (OBJmawShieldCore) with its generators (OBJmawShieldGen).

struct MawBase : ObjSimpleAi {
    GlowLights* mLights;            // +0x140: null for none
    LoopSound mFireSound;           // +0x144
    ObjectId mFire;                 // +0x1AC: kNoObject while it doesn't burn
    s32 mFireBone;                  // +0x1B0
    f32 mFireWait;                  // +0x1B4: seconds until it begins or ends
    bool mHasFire;                  // +0x1B8: only the top of the refinery
};
CHECK_OFFSETOF(MawBase, mFire, 0x1AC);
CHECK_SIZEOF(MawBase, 0x1BC);

struct MawTrain : AiObject {
    AiMove mMoving;                 // +0x10C
    GlowLights mLights;             // +0x128
    bool mLightsOn;                 // +0x1B8
};
CHECK_OFFSETOF(MawTrain, mLights, 0x128);
CHECK_SIZEOF(MawTrain, 0x1BC);

struct MawGun : Turret {            // both kinds
    enum { kNumBarrels = 4, kBurst = 4 };

    s32 mBarrel;                    // +0x348: the one that fires next
};
CHECK_SIZEOF(MawGun, 0x34C);

struct MawShieldGen : ObjSimpleAi {
    enum { kMostOthers = 3 };

    GlowLights mLights;             // +0x140
    const LevelObject* mOthers[kMostOthers];    // +0x1D0: the generators that it has a beam to
    bool mDrawn[kMostOthers];       // +0x1DC: the other one has drawn that beam in this frame
    u8 mAlpha;                      // +0x1DF: of the beams

    // Where the beam from that generator ends here, and that it needs no other one.
    bool TakeBeam(const LevelObject* from, Vec3* out);
};
CHECK_OFFSETOF(MawShieldGen, mOthers, 0x1D0);
CHECK_SIZEOF(MawShieldGen, 0x1E0);

// The force field: a panel between every two neighbors of the generators around it.
struct MawShieldCore : WObject {
    enum { kMostPanels = 6, kSpare = 3 };

    s32 mCount;                     // +0xE0: of the generators, and of the panels
    const LevelObject* mGenerators[kMostPanels];    // +0xE4
    bool mDown;                     // +0xFC: too few of them work
    MawShieldCore* mPrev;           // +0x100
    MawShieldCore* mNext;           // +0x104: in the list of all
    VertexMesh* mPanels[kMostPanels];   // +0x108
    Vec3 mCorners[kMostPanels][3];  // +0x120: of the panels: the middle and two neighbors
    bool mOff[kMostPanels];         // +0x1F8: the generator is stunned
    u8 mAlpha;                      // +0x1FE: less near the camera
};
CHECK_OFFSETOF(MawShieldCore, mDown, 0xFC);
CHECK_OFFSETOF(MawShieldCore, mPanels, 0x108);
CHECK_OFFSETOF(MawShieldCore, mOff, 0x1F8);
CHECK_SIZEOF(MawShieldCore, 0x200);

// The lights, by the model: gfxbase02biglanding, gfxmawrail01 to 04, gfxMawRailHub, gfxMawDisharraytop, gfxRefinerytop
const GlowGroup* MawLandingGroups(GlowLights* lights, u32* count);
const u32* MawLandingBones(GlowLights* lights, u32 group);
const GlowGroup* MawRailGroups(GlowLights* lights, u32* count);     // the first three
const u32* MawRail1Bones(GlowLights* lights, u32 group);
const u32* MawRail2Bones(GlowLights* lights, u32 group);
const u32* MawRail3Bones(GlowLights* lights, u32 group);
const GlowGroup* MawRail4Groups(GlowLights* lights, u32* count);    // and the hub
const u32* MawRail4Bones(GlowLights* lights, u32 group);
const u32* MawRailHubBones(GlowLights* lights, u32 group);
const GlowGroup* MawDishArrayGroups(GlowLights* lights, u32* count);
const u32* MawDishArrayBones(GlowLights* lights, u32 group);
const GlowGroup* MawRefineryGroups(GlowLights* lights, u32* count);
const u32* MawRefineryBones(GlowLights* lights, u32 group);

WObject* MawBaseNew();
void MawBaseDestroy(MawBase* base);
void MawBaseMakeLights(MawBase* base, const char* model);
void MawBaseUpdateFire(MawBase* base, f32 dt);
MawBase* MawBaseDelete(MawBase* base, s16 how);
bool MawBaseInit(MawBase* base, const LevelObject* record);
void MawBaseUpdate(MawBase* base);
void MawBasePlace(MawBase* base);
void MawBaseDraw(MawBase* base, s32 pass);
s32 MawBaseDamage(MawBase* base, HitInfo* hit);
bool MawBaseWreck(MawBase* base, const HitInfo* hit);
void MawBaseDeathSound(MawBase* base, const HitInfo* hit);

WObject* MawTrainNew();
void MawTrainDestroy(MawTrain* train);
bool MawTrainInit(MawTrain* train, LevelObject* record);
const GlowGroup* MawTrainGroups(MawTrain* train, u32* count);
const u32* MawTrainBones(MawTrain* train, u32 group);
MawTrain* MawTrainDelete(MawTrain* train, s16 how);
void MawTrainUpdate(MawTrain* train);
void MawTrainDraw(MawTrain* train, s32 pass);
s32 MawTrainDamage(MawTrain* train, HitInfo* hit);
bool MawTrainWreck(MawTrain* train, const HitInfo* hit);    // false: it goes away
void MawTrainHitEffect(MawTrain* train, const HitInfo* hit);
void MawTrainHitSound(MawTrain* train, const HitInfo* hit);
void MawTrainDeathSound(MawTrain* train, const HitInfo* hit);

bool MawGunTowerLoad();             // false
WObject* MawGunTowerNew();
void MawGunTowerDestroy(MawGun* gun);
bool MawGunTowerInit(MawGun* gun, LevelObject* record);
MawGun* MawGunTowerDelete(MawGun* gun, s16 how);
void MawGunTowerUpdate(MawGun* gun);
s32 MawGunTowerDamage(MawGun* gun, HitInfo* hit);
void MawGunTowerFire(WObject* object, AiGun* which);
void MawGunTowerDeathSound(MawGun* gun, const HitInfo* hit);
void MawGunTowerTurning(MawGun* gun, const Placement* place, f32 heading, f32 pitch);

bool MawShieldGenLoad();            // false
WObject* MawShieldGenNew();
void MawShieldGenDestroy(MawShieldGen* generator);
bool MawShieldGenInit(MawShieldGen* generator, LevelObject* record);
// Goes on around a ring of generators from the last one in it, always turning the way that up says; -> how many it has then.
// It is closed when its last one is its first one.
s32 MawShieldGenRing(LevelObject** ring, s32 count, const Vec3* up);
// For all generators of the level at once: works out which beam goes where, and makes the force fields. generator: any one,
// for its model.
void MawShieldGensLink(MawShieldGen* generator);
const GlowGroup* MawShieldGenGroups(MawShieldGen* generator, u32* count);
const u32* MawShieldGenBones(MawShieldGen* generator, u32 group);
MawShieldGen* MawShieldGenDelete(MawShieldGen* generator, s16 how);
void MawShieldGenUpdate(MawShieldGen* generator);
void MawShieldGenDraw(MawShieldGen* generator, s32 pass);
void MawShieldGenDrawBeams(MawShieldGen* generator);
bool MawShieldGenStunned(MawShieldGen* generator, HitInfo* hit);

WObject* MawShieldCoreNew();
void MawShieldCoreDestroy(MawShieldCore* core);
bool MawShieldCoreInit(MawShieldCore* core, LevelObject** ring, s32 count);     // around the generators of a ring
MawShieldCore* MawShieldCoreDelete(MawShieldCore* core, s16 how);
void MawShieldCoreUpdate(MawShieldCore* core);
void MawShieldCoreDraw(MawShieldCore* core, s32 pass);
// A ray against the triangle of three points. *distance in lengths of way, *partA and *partB: where in it, 0 to 1.
bool MawShieldPanelHit(const Vec3* from, const Vec3* way, const Vec3* center, const Vec3* a, const Vec3* b, f32* distance,
                       f32* partB, f32* partA, Vec3* normal);
bool MawShieldCollide(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length);        // a GroundRay
bool MawShieldCollideBall(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length, f32 radius);

bool MawGunSphereLoad();            // false
WObject* MawGunSphereNew();
void MawGunSphereDestroy(MawGun* gun);
bool MawGunSphereInit(MawGun* gun, LevelObject* record);
MawGun* MawGunSphereDelete(MawGun* gun, s16 how);
void MawGunSphereDeathSound(MawGun* gun, const HitInfo* hit);
void MawGunSphereTurning(MawGun* gun, const Placement* place, f32 heading, f32 pitch);
void MawGunSphereUpdate(MawGun* gun);
void MawGunSphereFire(WObject* object, AiGun* which);
