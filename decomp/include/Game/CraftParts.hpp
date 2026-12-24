#pragma once

#include "Game/Craft.hpp"
#include "Engine/Math.hpp"
#include "Game/CraftBase.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Sounds.hpp"
#include "Musyx/Sound.hpp"
#include "Sdk/GX.hpp"
#include "System/Runtime.hpp"
#include "types.h"

// The parts the classes of craft are put together from. The names of the game's own classes are in its type information:
// PLAYERcraftAWing, PLAYERcockpitAWing, PLAYERcraftAWingGlowFX and so on.

// Constructors and destructors set the pointer to the table of virtual functions. The game's compiler keeps that field to
// itself (see GUIDE.md), so it goes by its offset here.
inline void SetTable(void* object, u32 offset, const void* table) {
    *reinterpret_cast<const void**>(reinterpret_cast<u8*>(object) + offset) = table;
}

// A craft has two: the one of the weapons' part lies inside the first.
inline void SetCraftTables(Craft* craft, const u32* table) {
    SetTable(craft, 0x80, table);
    SetTable(craft, 0x1A0, table + 0x54 / 4);
}

// The inside of a craft, a kind of WObject.
struct Cockpit;
struct CockpitTable {
    u8 x00_[8];
    void (*Delete)(Cockpit*, s32 how);      // +0x08: the destructor; how > 0 frees the memory too
    u8 x0c_[0x48];
    bool (*Init)(Cockpit*);         // +0x54: after the constructor
    void (*Close)(Cockpit*);        // +0x58: from the destructor
    void (*Reset)(Cockpit*);        // +0x5C
    void (*SetCraft)(Cockpit*, Craft* craft);   // +0x60
    void (*LoadModel)(Cockpit*);    // +0x64
    void (*TurnHead)(Cockpit*);     // +0x68: by the stick that looks around
    void (*x6c_)(Cockpit*);         // does nothing here
    void (*PoseModel)(Cockpit*);    // +0x70: turns the model's moving parts
    void (*x74_)(Cockpit*);         // once a frame, nothing here
    void (*Shake)(Cockpit*, f32 seconds, const Vec3* rates, f32 size);      // +0x78
    void (*StopShake)(Cockpit*);    // +0x7C
    bool (*UpdateShake)(Cockpit*, Vec3* out);       // +0x80: where the shake moves the head; false for no shake
    void (*ShakeFromHit)(Cockpit*, const Vec3* way, s32 r5, f32 damage);    // +0x84: only the damage counts
};
CHECK_OFFSETOF(CockpitTable, UpdateShake, 0x80);
CHECK_OFFSETOF(CockpitTable, PoseModel, 0x70);
struct Cockpit {
    u8 x000_[0x14];
    u32 mId;                        // +0x014
    u8 x018_[0x68];
    CockpitTable* mTable;
    Placement mPlace;               // +0x084
    u32 mModel;                     // +0x0C8: a handle
    u8 x0cc_[0x10];
    bool x0dc_;
    s32 mClass;                     // +0x0E0: a CraftClass
    u32* mPose;                     // +0x0E4: the first word is a model's handle
    struct ModelAnim* mPoseAnim;    // +0x0E8: "plCockpit_an"
    u32 mFlags;                     // +0x0EC: 1: the head doesn't turn
    CraftData* mData;               // +0x0F0
    CraftInput* mInput;             // +0x0F4
    Vec3 mHeadAngles;               // +0x0F8: degrees; no z
    Vec3 x104_;                     // where the pilot's eyes are, a guess
    f32 mSwaySpeed;                 // +0x110: how the head moves when the craft turns
    Vec3 mSwayLimit;                // +0x114
    Vec3 mSway;                     // +0x120
    Turn mHeadTurn;                 // +0x12C: where the pilot looks
    bool mShaking;                  // +0x1AC
    Vec3 mShakeRates;               // +0x1B0: radians a second
    f32 mShakeSize;                 // +0x1BC
    f32 mShakeTime;                 // +0x1C0: seconds
    f32 mShakeElapsed;
    f32 mShakePhase;                // +0x1C8

    Cockpit();                      // 7FC2E048
    ~Cockpit();
    static void* operator new(unsigned long size)              // only declared: that is how the game has it
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }                          // check.py cannot look up a name with a space
#endif

    u32 GetId() const { return mId; }
    const Placement& GetPlace() const { return mPlace; }
    Vec3* GetHeadAngles() { return &mHeadAngles; }
    const Vec3* X104() const { return &x104_; }

    void Delete(s32 how) { mTable->Delete(this, how); }
    bool Init() { return mTable->Init(this); }
    void Close() { mTable->Close(this); }
    void Reset() { mTable->Reset(this); }
    void SetCraft(Craft* craft) { mTable->SetCraft(this, craft); }
    void LoadModel() { mTable->LoadModel(this); }
    void TurnHead() { mTable->TurnHead(this); }
    void x74_() { mTable->x74_(this); }
    void ShakeFromHit(const Vec3* way, s32 r5, f32 damage) { mTable->ShakeFromHit(this, way, r5, damage); }
    void Shake(f32 seconds, const Vec3* rates, f32 size) { mTable->Shake(this, seconds, rates, size); }
    void StopShake() { mTable->StopShake(this); }
    bool UpdateShake(Vec3* out) { return mTable->UpdateShake(this, out); }
    void PoseModel() { mTable->PoseModel(this); }
};
CHECK_OFFSETOF(Cockpit, x104_, 0x104);
CHECK_OFFSETOF(Cockpit, mHeadTurn, 0x12C);
CHECK_OFFSETOF(Cockpit, mShakeRates, 0x1B0);
void CockpitHeadPosition(const Cockpit* cockpit, Vec3* out);
CHECK_SIZEOF(Cockpit, 0x1CC);

// The missiles of a craft as its constructor sees them, which sets a table for each class in turn.
struct NewMissiles {
    u8 x000_[0x524];
    const u32* mTable;              // +0x524
    u8 mTube;
};
CHECK_SIZEOF(NewMissiles, 0x52C);

// The same where they are a virtual base class (SlaveMissiles, SnowspeederMissiles).
struct NewBaseMissiles {
    u8 x000_[0x524];
    const u32* mTable;              // +0x524
    s32 mOffset;                    // +0x528
};
CHECK_SIZEOF(NewBaseMissiles, 0x52C);

struct GlowParams;                  // see Game/EngineGlow.hpp
struct PlasmaParams {               // of the flames; what goes to the puff as the craft speeds up keeps its number
    u32 x00_;                       // how many flames, one at each bone
    f32 mWidth;                     // +0x04: across the flame, near the camera's
    f32 mLength;                    // +0x08
    f32 mFlicker;                   // +0x0C: longer by up to this
    f32 x10_;                       // the radius
    f32 x14_;                       // x to y
    f32 mBack;                      // +0x18: how far it is moved along z
    f32 x1c_;
    f32 x20_;
    f32 mRise;                      // +0x24: how much of it comes and goes a second
    f32 mFall;                      // +0x28
    f32 x2c_;                       // +0x2C: how much faster it must get, of 1
    u16 mSides;                     // +0x30
    u16 x32_;
    bool x34_;
    GXColor mColors[3][4];          // +0x35: at rest, at half and at full; two for the outside, two for the inside
};
CHECK_OFFSETOF(PlasmaParams, x2c_, 0x2C);
CHECK_OFFSETOF(PlasmaParams, x34_, 0x34);

// The glow behind the engines.
struct CraftGlow {
    u8 x000_[0x24C];
    const void* mTable;             // +0x24C: its functions return a GlowParams and the bones
    bool x250_;
};
CHECK_SIZEOF(CraftGlow, 0x254);

// The flames of the engines.
struct CraftFlames {
    u8 x00_[0x24];
    const void* mTable;             // +0x24: as in CraftGlow
    u8 x28_;
    bool x29_;
    f32 x2c_;
};
CHECK_SIZEOF(CraftFlames, 0x30);
struct CraftPlasma : CraftFlames {
    f32 x30_;                       // these two are set every frame, the first to the craft's x6cc_
    f32 x34_;
};
CHECK_SIZEOF(CraftPlasma, 0x38);

void fn_7FC3DA7C(CraftGlow* glow, u32 model, u32 r5, bool r6);
void fn_7FC3DAAC(CraftGlow* glow);
void fn_7FC3DACC(CraftGlow* glow, const Placement* place, u32 r5);
void fn_7FC3DB28(CraftFlames* plasma, Craft* craft);
void fn_7FC3DB8C(CraftFlames* plasma, Craft* craft);
void fn_7FC3DBE8(CraftFlames* plasma, Craft* craft, bool r5);
void fn_7FC3DD88(CraftFlames* plasma, const Placement* place, u32 r5);

// Counts down after each shot.
struct ShotTimer {
    f32 mLeft;                      // seconds
    f32 mTime;                      // where it starts

    void Set(f32 seconds) {
        mLeft = 0.0f;
        mTime = seconds;
    }
    void Start() { mLeft = mTime; }
    void Tick(f32 dt) { mLeft -= dt; }
    bool IsDone() const { return mLeft <= 0.0f; }
};

// The lasers.
struct CraftLasers {
    Craft* mCraft;
    ShotTimer mWait;                // +0x04: until a press fires again
    ShotTimer mPause;               // +0x0C: between shots while the button is held
    f32 x14_;                       // 0 to 1: the charge, a guess
    u32 mSound;                     // +0x18: or -1
    bool mFiring;                   // +0x1C
    bool x1d_;                      // the weapons are disabled
    u8 x1e_;                        // above 0: the better bolts
};
CHECK_SIZEOF(CraftLasers, 0x20);

CraftLasers* LasersInit(CraftLasers* lasers, Craft* craft);        // the constructor
CraftLasers* LasersDelete(CraftLasers* lasers, s16 kind);            // the destructor
void LasersReset(CraftLasers* lasers, u8 link);                    // link: x1e_
u32 LasersBolt(const CraftLasers* lasers, u8 strong);               // the kind of bolt

// What a missile flies to.
struct MissileTarget {
    u32 mObject;                    // -1 for none
    s32 mPoint;                     // +0x04: which of the points the object has for this

    bool operator==(const MissileTarget& other) const {
        bool same = false;
        if (mObject == other.mObject && mPoint == other.mPoint) same = true;
        return same;
    }
    bool operator!=(const MissileTarget& other) const {
        bool differs = true;
        if (mObject == other.mObject && mPoint == other.mPoint) differs = false;
        return differs;
    }
};

// One of the targets a missile is already locked on to.
struct TargetLock {
    MissileTarget mTarget;
    bool mStays;                    // +0x08: a guess, others go when mTime has run down
    f32 mTime;                      // +0x0C
};

// A target the computer looked at.
struct TargetSeen {
    MissileTarget mTarget;
    f32 mAge;                       // +0x08: seconds since
};

// The marks on what a missile may fly to, and the targeting computer with its own way of looking ahead.
struct MissileTargeting {
    enum { kNumSprites = 7, kMaxLocks = 4, kNumSamples = 8, kMaxSeen = 4 };

    bool mHeld;                     // the button
    f32 mHeldTime;                  // +0x004
    HudSprite mSprites[kNumSprites];        // +0x008
    MissileTarget mWanted;          // +0x13C: what the lock is closing on
    TargetLock mLocks[kMaxLocks];   // +0x144
    u16 mNumLocks;                  // +0x184
    u16 mMaxLocks;                  // +0x186
    MissileTarget mLastWanted;      // +0x188
    MissileTarget mLastFound;       // +0x190
    bool mLooking;                  // +0x198
    bool mHidReticle;               // +0x199: it hid the reticle, which it has to show again
    bool mHidden;                   // +0x19A
    bool mLocked;                   // +0x19B: the weapon is, so there are no marks
    bool mCharging;                 // +0x19C: the button is held for a stronger shot instead
    f32 mFade;                      // +0x1A0: 0 to 1, for all of it
    f32 mCrossFade;                 // +0x1A4: and for the cross ahead
    f32 mLookTime;                  // +0x1A8
    f32 mWantedTime;                // +0x1AC: mWanted is locked on to after 0.75 s
    f32 mFoundTime;                 // +0x1B0: another target takes its place after 0.4 s
    f32 mLostTime;                  // +0x1B4: and it is given up 1 s after it was last in the middle
    bool mComputer;                 // +0x1B8: it is on
    f32 mStickX[kNumSamples];       // +0x1BC: the C-stick in the last frames
    f32 mStickY[kNumSamples];       // +0x1DC
    u8 mNumSamples;                 // +0x1FC
    u8 mNextSample;                 // +0x1FD
    f32 mSpotX;                     // +0x200: where on the screen it looks, about -1 to 1
    f32 mSpotY;
    f32 mPitch;                     // +0x208: degrees, where the turn is now
    f32 mYaw;
    u8 x210_[4];
    Turn mTurn;                     // +0x214: the way it looks, seen from the camera
    Placement mPlace;               // +0x294: the camera's, turned that way
    bool mBetter;                   // +0x2D8: it notes the last targets, with one of the upgrades
    TargetSeen mSeen[kMaxSeen];     // +0x2DC
    u32 mNumSeen;                   // +0x30C
    MissileTarget mLookingAt;       // +0x310
    f32 mLookedFor;                 // +0x318: seconds
    f32 mLookNeeded;                // +0x31C: until it counts as seen
    bool mBlink;                    // +0x320
    f32 mBlinkTime;                 // +0x324
};
CHECK_OFFSETOF(MissileTargeting, mNumLocks, 0x184);
CHECK_OFFSETOF(MissileTargeting, mComputer, 0x1B8);
CHECK_OFFSETOF(MissileTargeting, mTurn, 0x214);
CHECK_OFFSETOF(MissileTargeting, mSeen, 0x2DC);
CHECK_SIZEOF(MissileTargeting, 0x328);

// Where the turret's sight is.
struct MissileSight {
    enum { kNumSamples = 8 };

    u8 mHidden;                     // counts
    u8 x01_[3];
    f32 mFade;                      // +0x04: 0 to 1
    bool mTurret;                   // +0x08: the stick moves it
    bool mLocked;                   // +0x09
    u8 x0a_[2];
    Placement mMuzzle;              // +0x0C
    f32 mSpeed;                     // +0x50: of the missile
    f32 mYaw;                       // +0x54: degrees
    f32 mPitch;                     // +0x58
    f32 mStickX[kNumSamples];       // +0x5C: the C-stick in the last frames
    f32 mStickY[kNumSamples];       // +0x7C
    u8 mNumSamples;                 // +0x9C
    u8 mNextSample;                 // +0x9D
    HudSprite mSprites[1];          // +0xA0
};
CHECK_OFFSETOF(MissileSight, mSprites, 0xA0);
CHECK_SIZEOF(MissileSight, 0xCC);

// The torpedoes, missiles and so on.
struct CraftMissiles;
struct CraftMissilesTable {
    u8 x00_[8];
    void (*Unlock)(CraftMissiles*);         // +0x08
    void (*Lock)(CraftMissiles*);           // +0x0C
    void (*x10_)(CraftMissiles*, u32 r4, void* r5, f32 r6, f32 r7);      // draws the marks
    u32 (*Muzzle)(CraftMissiles*, Placement* out, Craft* craft, bool stay);     // +0x14: the bone it leaves from
    void (*PlaySound)(CraftMissiles*, const Placement* place);                  // +0x18
};
struct CraftMissiles {
    enum { kEndless = 0xFFFFFFFF, kMaxQueued = 32 };

    u32 mCount;                     // left; or kEndless
    u32 mMax;
    f32 mReload;                    // +0x008: seconds until the turret's count goes up by one
    bool mLocked;                   // +0x00C
    bool mPressed;                  // +0x00D
    bool mHeld;                     // +0x00E: long enough to look for targets
    f32 mHeldTime;                  // +0x010
    bool mAiming;                   // +0x014: the turret is in use
    bool mAimInCockpit;             // +0x015
    bool x016_;                     // the craft's x708_ when that began
    MissileTargeting mTargeting;    // +0x018
    MissileSight mSight;            // +0x340
    bool x40c_;                     // what fn_7FCD84A4 and fn_7FCD84E0 said last
    bool x40d_;
    MissileTarget mQueue[32];       // +0x410: a missile each
    s32 mQueued;                    // +0x510
    f32 mQueueWait;                 // +0x514
    f32 x518_;
    bool mCanHold;                  // +0x51C
    u32 mSlot;                      // +0x520: the kind
    CraftMissilesTable* mTable;     // +0x524

    u32 X016() const { return x016_; }
    void Lock() { mTable->Lock(this); }
    void Unlock() { mTable->Unlock(this); }
    void x10_(u32 a, void* b, f32 c, f32 d) { mTable->x10_(this, a, b, c, d); }
    u32 Muzzle(Placement* out, Craft* craft, bool stay) { return mTable->Muzzle(this, out, craft, stay); }
    void PlaySound(const Placement* place) { mTable->PlaySound(this, place); }
};
CHECK_OFFSETOF(CraftMissiles, mSight, 0x340);
CHECK_OFFSETOF(CraftMissiles, mQueue, 0x410);
CHECK_OFFSETOF(CraftMissiles, mTable, 0x524);

void WeaponInit(CraftMissiles* missiles, Craft* craft, u32 slot);
void MissilesLoad(CraftMissiles* missiles, Craft* craft, u32 slot);
void MissilesDrop(CraftMissiles* missiles, Craft* craft);
void MissilesDisable(CraftMissiles* missiles, Craft* craft);
void MissilesEnable(CraftMissiles* missiles, Craft* craft);
void MissilesSetSlot(CraftMissiles* missiles, u32 slot);
s32 MissilesSlot(CraftMissiles* missiles);                           // the slot
bool MissilesTargets(CraftMissiles* missiles, u32* targets, u32* count);  // what is locked on to, a guess
void MissilesForgetTargets(CraftMissiles* missiles);                          // forgets it
void MissilesUpdate(CraftMissiles* missiles, Craft* craft);

// The craft itself: what the classes add to.
Craft* _ZN5CraftC2Ev(Craft* craft);                                   // the constructor
Craft* CraftDtor(Craft* craft, s16 kind);                         // the destructor
void CraftReset(Craft* craft, u32 what);                           // Reset
void CraftRumble(Craft* craft, s32 r4);                             // the pad's rumble, a guess
Cockpit* _ZN7CockpitC2Ev(Cockpit* cockpit);                             // the constructor
Cockpit* fn_7FC2E090(Cockpit* cockpit, s16 kind);                   // the destructor
bool fn_7FC2E0F4(Cockpit* cockpit);
void fn_7FC2E27C(Cockpit* cockpit);

// The part of the craft that the weapons belong to; ReticleLoad and the like in config/symbols.txt
void CraftWeaponsLoad(CraftHealth* weapons);
void CraftWeaponsReset(CraftHealth* weapons);
void CraftWeaponsDrop(CraftHealth* weapons);
void CraftWeaponsShow(CraftHealth* weapons);
void CraftWeaponsHide(CraftHealth* weapons);
void CraftWeaponsUpdate(CraftHealth* weapons, f32 dt);
bool CraftWeaponsDisable(CraftHealth* weapons);
bool CraftWeaponsEnable(CraftHealth* weapons);
void CraftWeaponsDraw(CraftHealth* weapons, u32 r4);

// Models, animation and sound
// Moves the parts of a model that nothing else moves. Craft and Cockpit keep it as a u32*.
struct BonePose {
    u32 mModel;                     // a handle
    void* mUser;
    const struct ModelAnim* mAnim;

    BonePose(void* user, u32 model);        // 7FC999FC
};
CHECK_SIZEOF(BonePose, 0xC);
void BonePoseInit(u32* pose, void* user, u32 model, const ModelAnim* anim);     // the constructor and fn_7FC99A74
void fn_7FC99AC0(u32* pose, u32 anim, f32 time);
void fn_7FC99AE8(u32* pose);
void* fn_7FC99A08(u32* pose, s16 kind);                             // the destructor
void fn_7FC99A74(u32* pose, const ModelAnim* anim);
void fn_7FC684C0(CraftData* data, u32 group);                       // the weapons' numbers

// Tells the kind of an object: dynamic_cast

CraftData* fn_7FC2F1AC(CraftData* data, s16 kind);                  // the destructor of the numbers

// The tables of the parts' base classes, which their constructors set first.
extern const u32 lbl_7FDBF3B0[], lbl_7FDBF3C0[];                    // of CraftFlames
extern const u32 lbl_7FDBF3FC[], lbl_7FDBF40C[];                    // of CraftGlow
extern const u32 lbl_7FDBE8D4[];                                    // of CraftMissiles

void CockpitUpdate(Cockpit* cockpit);
void CockpitAnglesOf(const Vec3* dir, f32* pitch, f32* yaw);       // Game/Cockpit.cpp
