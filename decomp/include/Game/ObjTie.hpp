#pragma once

#include "Engine/ModelPackage.hpp"
#include "Game/AiMoving.hpp"
#include "Game/CameraView.hpp"
#include "Game/Sounds.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The enemy's TIE fighters and the wings that they lose. The class names are the game's: OBJtieFighter, and made from it
// OBJtieVader, OBJtieBomber and OBJtieInterceptor.

enum TieKind { kTieFighter, kTieInterceptor, kTieBomber, kTieVader };

// ObjTie::mDying
enum TieDying {
    kTieSpins = 1,                  // straight on around its own axis until its time is over
    kTieFalls = 2                   // it burns and falls
};

struct ObjTie : AiFiringObject {
    EngineSound mEngine;            // +0x1DC
    s32 mKind;                      // +0x2B0: a TieKind
    ModelHandle mDetailed;          // +0x2B4: drawn in place of the other one if it isn't 0
    bool mCalamari;                 // +0x2B8: always false; the rebels' ships say with it who flies them
    bool mFallSound;                // +0x2B9: the engine's sound is the one of falling
    f32 mFallPitch;                 // +0x2BC: of that sound; it rises
    s32 mDying;                     // +0x2C0: a TieDying
    Vec4 mTumble;                   // +0x2C4: kTieSpins: a rotation in each frame, also of the way it flies
    Vec3 mSpinAxis;                 // +0x2D4
    f32 mSpin;                      // +0x2E0: degrees a second
    f32 mNextBlast;                 // +0x2E4: seconds
    f32 mTimeLeft;                  // +0x2E8: seconds until it blows up
    bool mInSpace;                  // +0x2EC: nothing falls here, and its wings don't smoke
    u8 x2ed_[3];
    u8 mBarrel;                     // +0x2F0: 0 or 1, the one that fires next
};
CHECK_OFFSETOF(ObjTie, mKind, 0x2B0);
CHECK_OFFSETOF(ObjTie, mTumble, 0x2C4);
CHECK_OFFSETOF(ObjTie, mBarrel, 0x2F0);
CHECK_SIZEOF(ObjTie, 0x2F4);

struct ObjTieBomber : ObjTie {
    AiGun mBombGun;                 // +0x2F4: the other one fires its missiles
    u8 x3a8_;
};
CHECK_SIZEOF(ObjTieBomber, 0x3AC);

// A wing or a piece of one that flies on by itself.
struct TieWing : WObject {
    ObjectId mSparks;               // +0xE0: an IonSparks
    Vec3 mAxis;                     // +0xE4: what it turns around
    f32 mSpin;                      // +0xF0: degrees a second
    Vec4 mTumble;                   // +0xF4: as ObjTie's
    f32 mTimeLeft;                  // +0x104: it fades in its last second
    f32 mSparksAt;                  // +0x108: they begin when less time than this is left; -1 for never
    QuadItem* mRays;                // +0x10C
    bool mTumbles;                  // +0x110: else it falls
    bool mSmokes;                   // +0x111
};
CHECK_OFFSETOF(TieWing, mRays, 0x10C);
CHECK_SIZEOF(TieWing, 0x114);

// Each of them makes one, or sets up what was made; Init is always true. info: the level object's, or a wingman's own.
WObject* ObjTieNew();
void ObjTieDestroy(ObjTie* tie);
bool ObjTieInit(ObjTie* tie, const AiModelInfo* info, const LevelObject* record);
WObject* ObjTieInterceptorNew();
bool ObjTieInterceptorInit(ObjTie* tie, const LevelObject* record);
WObject* ObjTieBomberNew();
bool ObjTieBomberInit(ObjTieBomber* tie, const LevelObject* record);
WObject* ObjTieVaderNew();
bool ObjTieVaderInit(ObjTie* tie, const LevelObject* record);

void ObjTieUpdate(ObjTie* tie);
void ObjTieHitGround(ObjTie* tie, const RayHit* hit);       // the mark that it leaves, or what the water does
bool ObjTieBreakWings(ObjTie* tie);                         // false for the kinds without broken wings
void ObjTieUpdateDying(ObjTie* tie);
void ObjTieDraw(ObjTie* tie, s32 pass);
void ObjTieDeathSound(ObjTie* tie);
void ObjTieFallSound(ObjTie* tie);
void ObjTieMoveSound(ObjTie* tie, const Placement* place, u8 volume);
void ObjTieFire(ObjTie* tie, AiGun* gun);
void ObjTieUpdateAsleep(ObjTie* tie);
bool ObjTieX44(ObjTie* tie, bool on);
s32 ObjTieSceneCue(ObjTie* tie, u32 r4, u32 cue, u32 value, f32 time);
bool ObjTieSetDetailed(ObjTie* tie, s32, const char* model);        // for a scene that comes close to it
void ObjTieDrawCallback(ObjTie* tie, ModelDrawPart* part);
s32 ObjTieDamage(ObjTie* tie, HitInfo* hit);
ObjTie* ObjTieDelete(ObjTie* tie, s16 how);
void ObjTieInterceptorFire(ObjTie* tie, AiGun* gun);
void ObjTieBomberFire(ObjTieBomber* tie, AiGun* gun);
void ObjTieBomberDrop(ObjTieBomber* tie, AiGun* gun);
void ObjTieBomberHitTurn(ObjTieBomber* tie, f32* least, f32* most);
s32 ObjTieBomberSceneCue(ObjTieBomber* tie, u32 r4, u32 cue, u32 value, f32 time);
void ObjTieVaderFire(ObjTie* tie, AiGun* gun);
void ObjTieVaderDrawCallback(ObjTie* tie, ModelDrawPart* part);
ObjTie* ObjTieVaderDelete(ObjTie* tie, s16 how);
ObjTieBomber* ObjTieBomberDelete(ObjTieBomber* tie, s16 how);
ObjTie* ObjTieInterceptorDelete(ObjTie* tie, s16 how);

TieWing* TieWingNew();
void TieWingDestroy(TieWing* wing);
TieWing* TieWingDelete(TieWing* wing, s16 how);
void TieWingUpdate(TieWing* wing);
void TieWingUpdateAsleep(TieWing* wing);
void TieWingDraw(TieWing* wing, s32 pass);
void TieWingInit(TieWing* wing, const Placement* place, s32 which, bool tumbles, bool smokes, f32 seconds, f32 sparksAt);
