#pragma once

#include "Game/Ai.hpp"
#include "Game/CraftParts.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// Objects that move by themselves. The game's names for the classes: AiGenericMovingObject, AiGenericMovingFiringObject,
// AiGenericMovingFiringObjectWithWings, and AiGenericMove for what moves them; soldiers and AT-STs have classes of their own
// instead of that one.

struct ModelAnim;
struct RayHit;

// AiGenericMovingObject
struct AiMovingObject : AiObject {
    AiMove mMoving;                 // +0x10C
};
CHECK_SIZEOF(AiMovingObject, 0x128);

// AiGenericMovingFiringObject
struct AiFiringObject : AiMovingObject {
    AiGun mGun;                     // +0x128
};
CHECK_SIZEOF(AiFiringObject, 0x1DC);

// AiGenericMovingFiringObjectWithWings: like the X-wing and the B-wing
struct AiWingedObject : AiFiringObject {
    enum { kMostParts = 3 };

    BonePose* mWingPose;            // +0x1DC
    const ModelAnim* mWingAnim;     // +0x1E0
    u8 mWingParts[kMostParts];      // +0x1E4: which of the anim's
    u8 mNumWingParts;               // +0x1E7
    f32 mWingsTo;                   // +0x1E8: 0 closed, 1 open
    f32 mWings;                     // +0x1EC: what they are now
    f32 mWingsWait;                 // +0x1F0: seconds until they begin
};
CHECK_OFFSETOF(AiWingedObject, mWingsTo, 0x1E8);
CHECK_SIZEOF(AiWingedObject, 0x1F4);

// All of these as their own table sees them
struct AiMovingFace;
struct AiMovingFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    AiMovingObject* (*Delete)(AiMovingFace*, s16 how);      // +0x08
    void (*Update)(AiMovingFace*);
    void (*UpdateAsleep)(AiMovingFace*);        // +0x10
    void (*Draw)(AiMovingFace*, s32 pass);
    s32 (*Damage)(AiMovingFace*, HitInfo* hit);             // +0x18
    u8 x1c_[0x24];
    bool (*GetPoint)(AiMovingFace*, s32 which, Vec3* out);  // +0x40
    bool (*x44_)(AiMovingFace*, bool on, s32, s32, s32);    // goes to AiGenericMoveTable's x2c_
    s32 (*SceneCue)(AiMovingFace*, u32, u32 cue, u32 value, f32 time);      // +0x48
    s32 (*x4c_)(AiMovingFace*);
    void (*Destroy)(AiMovingFace*);             // +0x50
    void (*x54_)(AiMovingFace*, s32, ObjectId);
    void (*x58_)(AiMovingFace*, s32, s32 kind); // +0x58
    void (*x5c_)(AiMovingFace*, s32, s32);
    bool (*Stunned)(AiMovingFace*, HitInfo* hit);           // +0x60
    void (*Recover)(AiMovingFace*);
    void (*HitTurn)(AiMovingFace*, f32* least, f32* most);  // +0x68: degrees that a hit turns it by, between these two
    void (*OpenWings)(AiMovingFace*, s32 now, f32 mostWait); // +0x6C: nothing without wings
    void (*CloseWings)(AiMovingFace*, s32 now, f32 mostWait);            // +0x70
    void (*Turning)(AiMovingFace*, f32 turn);   // +0x74: each frame, for what shows it; nothing here
    void (*x78_)(AiMovingFace*, f32 faster);    // +0x78: each frame, by how much its speed changed
    void (*x7c_)(AiMovingFace*, f32);           // a flock gives each member a random number
    f32 (*x80_)(AiMovingFace*);                 // +0x80: 0 here
    void (*UpdateStunned)(AiMovingFace*);       // +0x84
    void (*UpdateDodge)(AiMovingFace*);         // +0x88: each frame of what Dodge began
    void (*DeathSound)(AiMovingFace*);
    void (*HitSound)(AiMovingFace*, HitInfo* hit);          // +0x90
    void (*FallSound)(AiMovingFace*);           // +0x94: it was shot down and begins to fall
    void (*Dodge)(AiMovingFace*);               // +0x98: a hit may make it swerve
    void (*WingsOpened)(AiMovingFace*);         // +0x9C: only with wings from here on; they begin to move now
    void (*WingsClosed)(AiMovingFace*);         // +0xA0
};
CHECK_OFFSETOF(AiMovingFaceTable, GetPoint, 0x40);
CHECK_OFFSETOF(AiMovingFaceTable, WingsOpened, 0x9C);
struct AiMovingFace {
    u8 x00_[0x80];
    AiMovingFaceTable* mTable;
    Placement mPlace;               // +0x84
    u8 xc8_[0x60];

    void Delete(s16 how) { mTable->Delete(this, how); }
    void OpenWings(s32 now, f32 mostWait) { mTable->OpenWings(this, now, mostWait); }
    void Turning(f32 turn) { mTable->Turning(this, turn); }
    void UpdateStunned() { mTable->UpdateStunned(this); }
    void UpdateDodge() { mTable->UpdateDodge(this); }
    bool x44_(bool on, s32 r5, s32 r6, s32 r7) { return mTable->x44_(this, on, r5, r6, r7); }
    void CloseWings(s32 now, f32 mostWait) { mTable->CloseWings(this, now, mostWait); }
    void x78_(f32 faster) { mTable->x78_(this, faster); }
    void HitTurn(f32* least, f32* most) { mTable->HitTurn(this, least, most); }
    void DeathSound() { mTable->DeathSound(this); }
    void HitSound(HitInfo* hit) { mTable->HitSound(this, hit); }
    void FallSound() { mTable->FallSound(this); }
    void x7c_(f32 value) { mTable->x7c_(this, value); }
    f32 x80_() { return mTable->x80_(this); }
    void Dodge() { mTable->Dodge(this); }
    void WingsOpened() { mTable->WingsOpened(this); }
    void WingsClosed() { mTable->WingsClosed(this); }
};

enum AiMoveFlags {
    kMoveAvoid = 0x1,               // it looks ahead for what it could fly into
    kMoveUnstick = 0x2,             // counts the time that it turns after its target without getting there
    kMoveLevel = 0x4,               // on the ground: no banking, no wobble
    kMoveNoFall = 0x8,              // it blows up at once when it is shot down
    kMoveNoSparks = 0x10,           // no sparks and no debris when it is hit
    kMoveNoHits = 0x20,             // Update leaves out what it runs into
    kMoveJustGone = 0x40,           // it only vanishes when it is shot down
    kMoveHalts = 0x80,              // it stands, as a soldier while he shoots
    kMoveHover = 0x100,             // the object has an AiGenericHoverModule
    kMoveNoFire = 0x200,            // its guns wait
    kMoveDodging = 0x400,
    kMoveSolid = 0x800              // a soldier that rays can hit; he keeps his model
};

enum AiGenericMoveModes {           // what Update does, all but the first in the next file
    kAiMoveNothing,
    kAiNumMoveModes = 8
};

struct AiGenericMove;
struct AiGenericMoveTable {
    const TypeInfo* mType;
    s32 mOffset;
    void (*Init)(AiGenericMove*, AiMovingObject* object, s32 xe0, u8 mode);     // +0x08
    void (*Delete)(AiGenericMove*);             // +0x0C: frees it too
    void (*Update)(AiGenericMove*, f32 dt);     // +0x10
    void (*SetMode)(AiGenericMove*, u8 mode);
    void (*SetModeLater)(AiGenericMove*, u8 mode, f32 seconds);     // +0x18
    void (*WobbleOff)(AiGenericMove*, Placement* place);            // +0x1C: back to where it is without that
    void (*WobbleOn)(AiGenericMove*, Placement* place, f32* turn, f32* pitch);  // +0x20
    f32 (*x24_)(AiGenericMove*);                // 0 here
    f32 (*Ground)(AiGenericMove*, Vec3* normal, f32 x, f32 y, f32 z);           // +0x28: height; normal may be null
    bool (*x2c_)(AiGenericMove*, bool on, bool, s32, s32);  // true here
    void (*DeathSound)(AiGenericMove*, const Placement* place);     // +0x30
};
CHECK_SIZEOF(AiGenericMoveTable, 0x34);

struct AiGenericMove {
    f32 mMostTurn;                  // radians in a 60th of a second
    f32 mMostBank;                  // +0x04: radians
    f32 mBankFactor;                // +0x08
    f32 mTurnSpeed;                 // +0x0C: while the target is behind it, a guess
    f32 mLowSpeed;                  // +0x10
    f32 mHighSpeed;                 // +0x14
    f32 mAcceleration;              // +0x18: units a second, in a 60th of a second
    f32 mTurn;                      // +0x1C: as mMostTurn, what it does now
    f32 mWobbleWait;                // +0x20: seconds until mWobbleTo changes
    f32 mWobble;                    // +0x24: how much, 0 to 2, or 100
    Vec3 mWobbleBy;                 // +0x28: what WobbleOn added to the place
    Vec3 mWobbleTo;                 // +0x34
    Vec3 mWobbleSpeed;              // +0x40: x and z are how it spins while it falls
    f32 mWobbleSize;                // +0x4C: 0 for none; the seconds left while it falls
    ObjectId mTarget;               // +0x50
    AiMovingObject* mObject;        // +0x54
    u16 mFlags;                     // +0x58: AiMoveFlags
    f32 mStuckTime;                 // +0x5C
    f32 x60_;
    f32 x64_;
    f32 x68_;                       // these three may be a point that it flies to
    f32 mSlide;                     // +0x6C: while it isn't 0 the way it goes only follows slowly where it points
    f32 mSlideFollow;               // +0x70: how much of the way in a 60th of a second
    AiGenericMoveTable* mTable;     // +0x74
    u8 mMode;                       // +0x78: AiGenericMoveModes
    u8 mNextMode;
    f32 mModeTime;                  // +0x7C
    Placement mTargetPlace;         // +0x80
    f32 mTargetPitch;               // +0xC4
    f32 mTargetHeading;             // +0xC8
    f32 mTargetPitchRate;           // +0xCC
    f32 mTargetHeadingRate;         // +0xD0
    f32 xd4_;
    f32 xd8_;
    f32 xdc_;
    s32 xe0_;

    void Init(AiMovingObject* object, s32 xe0, u8 mode) { mTable->Init(this, object, xe0, mode); }
    void Delete() { mTable->Delete(this); }
    void SetMode(u8 mode) { mTable->SetMode(this, mode); }
    bool x2c_(bool on, bool r5, s32 r6, s32 r7) { return mTable->x2c_(this, on, r5, r6, r7); }
    void Update(f32 dt) { mTable->Update(this, dt); }
    void WobbleOff(Placement* place) { mTable->WobbleOff(this, place); }
    void WobbleOn(Placement* place, f32* turn, f32* pitch) { mTable->WobbleOn(this, place, turn, pitch); }
    void DeathSound(const Placement* place) { mTable->DeathSound(this, place); }
};
CHECK_OFFSETOF(AiGenericMove, mObject, 0x54);
CHECK_OFFSETOF(AiGenericMove, mTable, 0x74);
CHECK_OFFSETOF(AiGenericMove, mTargetPlace, 0x80);
CHECK_SIZEOF(AiGenericMove, 0xE4);

extern const u32 lbl_7FDCD2F0[];        // AiGenericMove's table
struct MoveFront {                      // an AiGenericMove as its constructor sees it
    u8 x00_[0x74];
    const u32* mTable;
};

// AiGenericHoverModule
struct AiHover {
    f32 mSlope;
    f32 mPitch;                     // +0x04: added to the object's
    f32 mRoll;
};
CHECK_SIZEOF(AiHover, 0xC);

// src/Game/AiMoving.cpp: AiGenericMovingObject
bool AiMovingInit(AiMovingObject* object, const char* name, const char* model, const LevelObject* record, s32 anims);
void AiMovingDestroy(AiMovingObject* object);
AiMovingObject* AiMovingDelete(AiMovingObject* object, s16 how);
void AiMovingUpdate(AiMovingObject* object);
void AiMovingUpdateAsleep(AiMovingObject* object);
void AiMovingDraw(AiMovingObject* object, s32 pass);
void AiMovingDeathSound(AiMovingObject* object);
void AiMovingHitSound(AiMovingObject* object, HitInfo* hit);
void AiMovingFallSound(AiMovingFace* object);               // the death sound
s32 AiMovingDamage(AiMovingObject* object, HitInfo* hit);   // the health left; -1 for no matter, also while it falls
void AiMovingDodge(AiMovingObject* object);
void AiMovingHitTurn(AiMovingObject* object, f32* least, f32* most);
void AiMovingOpenWings(AiMovingFace* object, s32 now, f32 mostWait);        // these five do nothing
void AiMovingCloseWings(AiMovingFace* object, s32 now, f32 mostWait);
void AiMovingTurning(AiMovingFace* object, f32 turn);
void AiMovingX78(AiMovingFace* object, f32 faster);
void AiMovingX7c(AiMovingFace* object, f32);
f32 AiMovingX80(AiMovingFace* object);
bool AiMovingX44(AiMovingObject* object, bool on, bool r5, s32 r6, s32 r7);   // true without an AiGenericMove
s32 AiMovingSceneCue(AiMovingObject* object, u32 r4, u32 cue, u32 value, f32 time);
bool AiMovingStunned(AiMovingObject* object, HitInfo* hit);     // true
void AiMovingRecover(AiMovingObject* object);
void AiMovingUpdateStunned(AiMovingObject* object);         // it tumbles
void AiMovingUpdateDodge(AiMovingObject* object);

// src/Game/AiFiring.cpp. name: not used, "" everywhere
bool AiFiringInit(AiFiringObject* object, const char* name, const char* model, const LevelObject* record, AiGunFire fire,
                  s32 anims);
bool AiFiringStunned(AiFiringObject* object, HitInfo* hit); // true
void AiFiringUpdate(AiFiringObject* object);
s32 AiFiringSceneCue(AiFiringObject* object, u32 r4, u32 cue, u32 value, f32 time);
AiFiringObject* AiFiringDelete(AiFiringObject* object, s16 how);
// Numbers of an object as a level object has them behind mFlags
struct AiModelInfo {
    u32 mFlags;
    u8 x04_[0xC];
    const char* mModel;             // +0x10
};
bool AiWingedInit(AiWingedObject* object, const char* name, const char* model, const LevelObject* record, AiGunFire fire,
                  const AiModelInfo* info, u8 part);
void AiWingedAddPart(AiWingedObject* object, u8 part);      // another part of the anim that moves with the wings
void AiWingedOpen(AiWingedObject* object, s32 now, f32 mostWait);
void AiWingedOpened(AiWingedObject* object);                // nothing
void AiWingedClose(AiWingedObject* object, s32 now, f32 mostWait);
void AiWingedClosed(AiWingedObject* object);                // nothing
void AiWingedUpdate(AiWingedObject* object);
void AiWingedDestroy(AiWingedObject* object);
AiWingedObject* AiWingedDelete(AiWingedObject* object, s16 how);

// src/Game/AiGenericMove.cpp. A place's heading is 0 where it points along z and pi / 2 at -x.
void AiGenericMoveInit(AiGenericMove* move, AiMovingObject* object, s32 xe0, u8 mode);
void AiGenericMoveDelete(AiGenericMove* move);
// Turns the place around y by a part of the way between two headings, at most `most` in a 60th of a second; that is left in
// `turned`.
f32 AiTurnHeading(AiGenericMove* move, Placement* place, f32* turned, f32 from, f32 to, f32 rate, f32 most);
f32 AiTurnPitch(AiGenericMove* move, Placement* place, f32 pitch, f32 rate, f32 most);     // the same up and down
// Turns towards a point, with bank and wobble. -> how far ahead it is. mostTurn: -123 for the usual. away: how far off the
// direction is, the sine of the angle; avoided: whether it had to go around something.
f32 AiSteer(AiGenericMove* move, Placement* place, const Vec3* at, f32* away, bool* avoided, bool wobbled, s32* what,
            f32 ahead, f32 mostTurn);       // what, ahead: AiAvoid's
void AiGenericMoveWobbleOff(AiGenericMove* move, Placement* place);
void AiGenericMoveWobbleOn(AiGenericMove* move, Placement* place, f32* turn, f32* pitch);
void AiBankFromAxes(AiGenericMove* move, Placement* place, f32 turn);       // the roll taken from the x axis
void AiBank(AiGenericMove* move, Placement* place, f32 turn, f32 roll);     // as a turn needs it
void AiSpeedUp(AiGenericMove* move, Placement* place, f32 speed);           // or slows down; with its own acceleration
void AiSpeedUpBy(AiGenericMove* move, Placement* place, f32 speed, f32 acceleration);
void AiSetVelocity(AiGenericMove* move, Placement* place);  // from where it points and its speed
f32 AiGenericMoveX24(AiGenericMove* move);
// Follows its target as closely as mMode lets it: mode 0 here, 6 in another file. Straight on without one. exact: it may fly
// slower than 40 behind the player's craft. plane: AiGround's; ahead: AiAvoid's.
void AiGenericMoveTowards(AiGenericMove* move, s32 exact, s32 plane, f32 dt, f32 ahead, f32 mostTurn);
void AiVelocityAlong(AiGenericMove* move, const Vec3* normal);              // the ground
void AiStandUp(AiGenericMove* move);                        // y up
void AiGenericMoveUpdate(AiGenericMove* move, f32 dt);
void AiGenericMoveSetMode(AiGenericMove* move, u8 mode);
void AiGenericMoveSetModeLater(AiGenericMove* move, u8 mode, f32 seconds);
// Turns away from what is less than 150 units ahead; ahead is added to its own size. what: gets RayHit::mWhat, may be null.
bool AiAvoid(AiGenericMove* move, Placement* place, f32* turn, f32* pitch, s32* what, f32 ahead);
void AiAvoidDepth(AiGenericMove* move, Placement* place, f32* pitch, f32 height);       // up again below this height
void AiAvoidBox(AiGenericMove* move, Placement* place, f32* turn, f32* pitch, const RayHit* hit, f32 ahead);
void AiAvoidSurface(AiGenericMove* move, Placement* place, f32* turn, f32* pitch, const RayHit* hit, f32 ahead);
void AiAvoidObject(AiGenericMove* move, Placement* place, f32* turn, f32* pitch, const RayHit* hit, f32 ahead);
void AiHoverUpdate(AiGenericMove* move);                    // nothing without an AiHover
// Whether the object runs into something in this frame, and what that does to it. dir: null for where it points; becomes the
// way it is thrown. normal: of what it hit, may be null.
enum AiRunIntoResults { kAiRanFree, kAiRanInto, kAiRanDead };       // the last: it has no health left
s32 AiRunInto(AiMovingObject* object, Vec3* dir, Vec3* normal);
void AiBounce(const Vec3* pos, const Vec3* dir, const RayHit* hit, Vec3* out);      // the direction after the hit
void AiGenericMoveDeathSound(AiGenericMove* move, const Placement* place);
void AiGenericMoveFall(AiGenericMove* move, f32 dt);        // until it hits the ground or mWobbleSize has run out
f32 AiGenericMoveGround(AiGenericMove* move, Vec3* normal, f32 x, f32 y, f32 z);
f32 AiGround(Vec3* normal, s32 plane, f32 x, f32 y, f32 z); // the ground or the plane of AiShared, -1 for none; y isn't used
void AiHoverInit(AiHover* hover);
bool AiGenericMoveX2c(AiGenericMove* move);                 // true
void AiGenericMoveStay(AiGenericMove* move, f32 dt);        // nothing

// Angles from 0 to 2 pi
f32 AiAngleTo(f32 from, f32 to);                            // the short way, with its sign
f32 AiAngleTowards(f32 from, f32 to, f32 most);
f32 AiPlaceHeading(const Placement* place);
f32 AiHeading(f32 x, f32 z);
f32 AiPlacePitch(const Placement* place);
f32 AiPitch(f32 x, f32 y, f32 z);
