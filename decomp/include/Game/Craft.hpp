#pragma once

#include "Engine/Turn.hpp"
#include "Engine/Vec.hpp"
#include "Game/EngineSound.hpp"
#include "Game/Reticle.hpp"
#include "types.h"

enum CraftClass {
    kCraftXWing,
    kCraftBWing,
    kCraftAWing,
    kCraftCloudCar,
    kCraftSnowspeeder,
    kCraftYWing,
    kCraftFalcon,
    kCraftFalconGun,
    kCraftTie,
    kCraftVader,
    kCraftSkyhopper,
    kCraftShuttle,
    kCraftSlave,
    kCraftNsf,          // the file name's own word
    kCraftRudi,         // the same: the hidden car
    kNumCraftClasses,
    kCraftNone = kNumCraftClasses
};

// The missions, by the numbers of their levels on the disc and the names the disc has for them.
enum MissionId {
    kMissionTatooine,   // l00; this name is not the disc's
    kMissionDs1,
    kMissionIson,
    kMissionHoth,
    kMissionMaw,
    kMissionRazor,
    kMissionKothlis,
    kMissionPrefsbelt,
    kMissionBespin,
    kMissionEndor,
    kMissionDs2,
    kMissionEscape,
    kMissionAsteroids,
    kMissionEndurance,
    kMissionDefence,
    kMissionYavin,
    kMission16,         // both of these are flown in Vader's craft
    kMission17,
    kNumMissionSlots = 26
};

// Where something is, which way it points and how large it is.
struct Placement {
    union {
        f32 mAxes[3][3];    // the matrix' columns, without the scale
        struct {
            Vec3 x, y, z;   // z points ahead
        } mAxis;            // the same: &place->mAxis.z matches where a cast of mAxes[2] does not
    };
    Vec3 mPos;              // +0x24
    Vec3 x30_;              // +0x30: a speed, guessed from what the craft keeps with it
    f32 x3c_;
    f32 mScale;             // +0x40
};
CHECK_SIZEOF(Placement, 0x44);

// An object of the level data. Probably the same thing as the LevelRecord of Stats.hpp.
struct LevelObject {
    u16 mKind;              // +0x00: which class of object it makes; LevelObjectHealthPart and its kind switch on it
    u8 mClass;              // +0x02: 0 for objects, 3 for paths
    u8 x03_;
    u16 mNumber;            // +0x04: 0xFFFF for none, then the level keeps no list of what it made from this
    u8 x06_[6];
    const char* mName;      // +0x0C: these three are distances from here until LevelDataLoad; may be null
    Vec3 mPos;              // +0x10
    Vec3 mAngles;           // +0x1C: degrees
    u8 x28_[0xC];
    u32* mTriggers;         // +0x34: numbers of area triggers, in Game/AreaTrigger.hpp
    struct LevelInstance* mInstances;   // +0x38: the objects made from this, in Game/WObject.hpp
    u32 mFlags;             // +0x3C
    u8 x40_[0xC];
    const char* mModel;     // +0x4C: not a name at all with the flag 2
    u8 x50_[4];
    u32 mSpawn;             // +0x54: number of another object, 0 for none
    u8 x58_[0xC];
    u32 mSceneScript;       // +0x64: distance to the script SceneStartOfMission runs, 0 for none
    u8 x68_[0x14];
    u32 mScript;            // +0x7C: distance from here to the script, 0 for none
};
CHECK_OFFSETOF(LevelObject, mSpawn, 0x54);
CHECK_OFFSETOF(LevelObject, mScript, 0x7C);

// The level object "player_StartPosition" holds two boxes as well, with y and z the other way round.
struct LevelBox {
    f32 mMinX, mMaxX;
    f32 mMinY, mMaxY;
    f32 mMinZ, mMaxZ;
};
struct LevelStart : LevelObject {
    u8 x80_[4];
    u32 mOrderScript;       // +0x84: distance to the script that runs when the player gives the wingmen an order
    LevelBox mBounds;       // +0x88
    LevelBox mLimits;       // +0xA0: all 0 if the level has none of its own
};
CHECK_SIZEOF(LevelStart, 0xB8);

// The part of a craft that health is kept in; it has a table of virtual functions of its own.
struct CraftHealth;
struct CraftHealthTable {
    u8 x00_[8];
    void (*Load)(CraftHealth*, s32 slot, bool link);    // +0x08
    void (*Drop)(CraftHealth*);         // +0x0C
    u8 x10_[4];
    void (*x14_)(CraftHealth*, u32);
    u32 (*x18_)(CraftHealth*);          // what x14_ sets
    u8 x1c_[4];
    s32 (*GetSlot)(CraftHealth*);       // +0x20: the missiles' in the craft's data
    void (*Show)(CraftHealth*);         // +0x24
    void (*Hide)(CraftHealth*);         // +0x28
    void (*Reset)(CraftHealth*, s32 slot, bool link);   // +0x2C
    void (*Update)(CraftHealth*, f32 dt);   // +0x30
    void (*x34_)(CraftHealth*);
    void (*x38_)(CraftHealth*);
    void (*x3c_)(CraftHealth*);         // these two set mShown and clear it
    void (*x40_)(CraftHealth*);
    void (*x44_)(CraftHealth*);         // counts mHidden down
    void (*x48_)(CraftHealth*, bool);   // counts it up
    void (*x4c_)(CraftHealth*, f32 x, f32 y, u32 pass, bool);   // draws something there on the targeting screen, a guess
    void (*x50_)(CraftHealth*, u32 pass);
    f32 (*x54_)(CraftHealth*);          // 0 to 1: the upper bar next to the HUD's picture of the missiles
    f32 (*GetHealth)(CraftHealth*);    // +0x58: the name is a guess, 1.0 is a full one
    // The missiles: the objects they are locked on, and what forgets them. *count: the room, then how many there are
    void (*GetLocked)(CraftHealth*, u32* out, u32* count);      // +0x5C
    void (*DropLocked)(CraftHealth*);   // +0x60
    void (*x64_)(CraftHealth*, bool);   // while the HUD shows the second picture of them
    bool (*x68_)(CraftHealth*);         // there is something of what the next one asks for, a guess
    bool (*x6c_)(CraftHealth*);         // the lasers go on while the button is held
    void (*HoldStart)(CraftHealth*);    // +0x70: the missiles' button is held down
    void (*HoldEnd)(CraftHealth*, bool fired);  // +0x74
    void (*Hold)(CraftHealth*, f32 time);       // +0x78: every frame while it is
    u32 (*BombMuzzle)(CraftHealth*, Placement* out);    // +0x7C: where the next bomb would leave; 0 without bombs, a guess
    u32 (*x80_)(CraftHealth*);          // starts the sound of the lasers charging
};
CHECK_OFFSETOF(CraftHealthTable, GetHealth, 0x58);
struct CraftHealth : Reticle {
    bool mDisabled;         // +0xBC
    u8 xbd_[3];
    CraftHealthTable* mTable;

    void SetDisabled(bool disabled) { mDisabled = disabled; }
    void Load(s32 slot, bool link) { mTable->Load(this, slot, link); }
    void Drop() { mTable->Drop(this); }
    s32 GetSlot() { return mTable->GetSlot(this); }
    void Show() { mTable->Show(this); }
    void Hide() { mTable->Hide(this); }
    void Reset(s32 slot, bool link) { mTable->Reset(this, slot, link); }
    void x14_(u32 value) { mTable->x14_(this, value); }
    u32 x18_() { return mTable->x18_(this); }
    void Update(f32 dt) { mTable->Update(this, dt); }
    bool x68_() { return mTable->x68_(this); }
    bool x6c_() { return mTable->x6c_(this); }
    void x34_() { mTable->x34_(this); }
    void x38_() { mTable->x38_(this); }
    void x3c_() { mTable->x3c_(this); }
    void x40_() { mTable->x40_(this); }
    void x44_() { mTable->x44_(this); }
    void x48_(bool on) { mTable->x48_(this, on); }
    void x4c_(f32 x, f32 y, u32 pass, bool on) { mTable->x4c_(this, x, y, pass, on); }
    void x50_(u32 pass) { mTable->x50_(this, pass); }
    f32 x54_() { return mTable->x54_(this); }
    f32 GetHealth() { return mTable->GetHealth(this); }
    void GetLocked(u32* out, u32* count) { mTable->GetLocked(this, out, count); }
    void DropLocked() { mTable->DropLocked(this); }
    void x64_(bool on) { mTable->x64_(this, on); }
    void HoldStart() { mTable->HoldStart(this); }
    void HoldEnd(bool fired) { mTable->HoldEnd(this, fired); }
    void Hold(f32 time) { mTable->Hold(this, time); }
    u32 BombMuzzle(Placement* out) { return mTable->BombMuzzle(this, out); }
    u32 x80_() { return mTable->x80_(this); }
};
CHECK_OFFSETOF(CraftHealthTable, x80_, 0x80);
CHECK_OFFSETOF(CraftHealth, mTable, 0xC0);

// Where the camera sits for one of its views of the craft.
struct ViewOffset {
    s32 mKind;              // a bit for each of the parts below that is set
    Vec3 mPos;
    Vec3 mTarget;           // +0x10: a guess
    f32 x1c_;
    Vec3 x20_;              // the B-wing puts its pilot's eyes here
    f32 x2c_;
    f32 x30_;               // what x30c_ of the craft returns
    s32 mBone;              // +0x34
    s32 mTargetBone;        // +0x38
};
CHECK_OFFSETOF(ViewOffset, x30_, 0x30);
CHECK_SIZEOF(ViewOffset, 0x3C);

// What a class of craft is like, from the game's data.
struct CraftData;
struct CraftDataTable {
    u8 x00_[8];
    void (*Delete)(CraftData*, s32 how);    // +0x08: the destructor; how > 0 frees the memory too
    void (*Load)(CraftData*);       // +0x0C: fills it in; the game's name for the class is PLAYERconfigEntry
};
struct CraftData {
    CraftDataTable* mTable;
    f32 mScale;             // +0x004
    s32 mSide;              // +0x008: CraftSide
    f32 mMinSpeed;          // +0x00C
    f32 mMaxSpeed;          // +0x010
    f32 mBoostSpeed;        // +0x014
    f32 x018_;
    f32 x01c_;
    f32 x020_;
    f32 x024_;
    f32 x028_;
    f32 x02c_;
    f32 x030_;              // degrees
    f32 x034_;
    f32 x038_;
    f32 x03c_;
    f32 x040_;
    f32 x044_;
    f32 x048_;
    f32 x04c_;
    f32 x050_;
    f32 x054_;
    f32 x058_;
    f32 x05c_;
    f32 x060_;
    f32 x064_;
    f32 x068_;
    f32 x06c_;
    f32 x070_;
    f32 x074_;
    f32 x078_;
    f32 x07c_;
    bool mAboveGround;      // +0x080: a guess: the craft is put above x50c_
    u8 x081_[3];
    f32 x084_;              // a height over the ground
    f32 x088_;
    f32 x08c_;
    f32 x090_;
    f32 x094_;
    f32 x098_;
    f32 x09c_;
    f32 x0a0_;
    f32 x0a4_;
    f32 x0a8_;
    f32 x0ac_;
    f32 x0b0_;
    f32 x0b4_;
    f32 x0b8_;
    f32 x0bc_;
    f32 x0c0_;
    f32 x0c4_;
    f32 x0c8_;
    f32 x0cc_;
    f32 x0d0_;
    f32 x0d4_;
    f32 x0d8_;
    f32 x0dc_;
    f32 x0e0_;
    u8 x0e4_;
    f32 x0e8_;
    f32 x0ec_;
    f32 mTurnRate;          // +0x0F0: radians a second
    f32 x0f4_;
    f32 x0f8_;
    u8 x0fc_;               // where x6f8_ of the craft starts
    bool x0fd_;
    f32 x100_;
    f32 x104_;
    f32 x108_;
    f32 x10c_;
    f32 mLaserPause;        // +0x110: seconds between shots while the button is held
    f32 mLaserWait;         // +0x114: and between two presses
    u32 mBolts[2][2];       // +0x118: kinds: strong or not, then with the upgrade or without
    f32 mBoltTime;          // +0x128: these five go to BoltFire; the names are guesses
    f32 mBoltLength;        // +0x12C
    f32 mBoltWidth;         // +0x130
    f32 x134_;
    f32 x138_;
    f32 mMissileSpeed[4];   // +0x13C: for each slot
    s32 mMissileCount[4];   // +0x14C
    f32 x15c_;
    u32 mMissileDamage[4];  // +0x160
    u32 x170_;
    f32 mBombRadius[4];     // +0x174: these two as BombDrop takes them
    f32 mBombSize;          // +0x184
    f32 mChargeTime;        // +0x188: seconds until a shot of the B-wing's ion cannons is at its strongest
    f32 mChargeWidth[2];    // +0x18C: these go to fn_7FC6EF8C, for no charge and a full one (fn_7FC68F98)
    f32 mChargeLength[2];   // +0x194
    f32 mChargeBoltTime[2]; // +0x19C
    s32 mChargeKind[2];     // +0x1A4
    char mName[32];         // +0x1AC
    s32 x1cc_;
    s32 x1d0_;
    f32 x1d4_;
    f32 x1d8_;
    f32 x1dc_;
    f32 x1e0_;
    f32 x1e4_;
    f32 x1e8_;
    f32 x1ec_;
    f32 mChaserFindRange;   // +0x1F0: these six go to ChaserView
    f32 mChaserKeepRange;
    f32 mChaserFindAngle;
    f32 mChaserKeepAngle;
    f32 mChaserMinTime;     // +0x200
    f32 mChaserStayTime;
    f32 x208_;
    f32 x20c_;

    CraftData();
    ~CraftData();

    void Delete(s32 how) { mTable->Delete(this, how); }
    void Load() { mTable->Load(this); }

    f32 GetMinSpeed() const { return mMinSpeed; }
    f32 GetMaxSpeed() const { return mMaxSpeed; }
    f32 GetBoostSpeed() const { return mBoostSpeed; }
    f32 X05c() const { return x05c_; }
    f32 GetTurnRate() const { return mTurnRate; }
    f32 GetBoltTime() const { return mBoltTime; }
    f32 GetBoltLength() const { return mBoltLength; }
    f32 GetBoltWidth() const { return mBoltWidth; }
    f32 X134() const { return x134_; }
    f32 X138() const { return x138_; }
    u32 GetBolt(u32 strong, bool better) const { return mBolts[strong][better]; }
    f32 GetLaserPause() const { return mLaserPause; }
    f32 GetLaserWait() const { return mLaserWait; }
    f32 X15c() const { return x15c_; }
    u32 X170() const { return x170_; }
    f32 GetBombRadius(u32 slot) const { return mBombRadius[slot]; }
    f32 GetBombSize() const { return mBombSize; }
    f32 GetMissileSpeed(u32 slot) const { return mMissileSpeed[slot]; }
    s32 GetMissileCount(u32 slot) const { return mMissileCount[slot]; }
    f32 GetChargeTime() const { return mChargeTime; }
    f32 GetChargeWidth(u32 full) const { return mChargeWidth[full]; }
    f32 GetChargeLength(u32 full) const { return mChargeLength[full]; }
    f32 GetChargeBoltTime(u32 full) const { return mChargeBoltTime[full]; }
    s32 GetChargeKind(u32 full) const { return mChargeKind[full]; }
    f32 X01c() const { return x01c_; }
    f32 X028() const { return x028_; }
    f32 X0f8() const { return x0f8_; }
    f32 X100() const { return x100_; }
    f32 X104() const { return x104_; }
    f32 X030() const { return x030_; }
    f32 X038() const { return x038_; }
    f32 X03c() const { return x03c_; }
    f32 X048() const { return x048_; }
    f32 X04c() const { return x04c_; }
    f32 X07c() const { return x07c_; }
    f32 X094() const { return x094_; }
    f32 X0e0() const { return x0e0_; }
    u8 X0e4() const { return x0e4_; }
    f32 X084() const { return x084_; }
    f32 X098() const { return x098_; }
    f32 X0c4() const { return x0c4_; }
    f32 X1d4() const { return x1d4_; }
    s32 GetSide() const { return mSide; }
    f32 X0f4() const { return x0f4_; }
    f32 X108() const { return x108_; }
    f32 X10c() const { return x10c_; }
    u8 X0fc() const { return x0fc_; }
    f32 X0ac() const { return x0ac_; }
    f32 X0b0() const { return x0b0_; }
    f32 X0b4() const { return x0b4_; }
    f32 X0b8() const { return x0b8_; }
    f32 X0bc() const { return x0bc_; }
    f32 X0c0() const { return x0c0_; }
    f32 X08c() const { return x08c_; }
    f32 X090() const { return x090_; }
    f32 X060() const { return x060_; }
    f32 X0a0() const { return x0a0_; }
    f32 X09c() const { return x09c_; }
    f32 X0a4() const { return x0a4_; }
    f32 X20c() const { return x20c_; }
    f32 X208() const { return x208_; }
    f32 X078() const { return x078_; }
    f32 X074() const { return x074_; }
    f32 X070() const { return x070_; }
    f32 X06c() const { return x06c_; }
    f32 X068() const { return x068_; }
    f32 X064() const { return x064_; }
    f32 X0a8() const { return x0a8_; }
    bool IsAboveGround() const { return mAboveGround; }
    f32 X0c8() const { return x0c8_; }
    f32 X0cc() const { return x0cc_; }
    f32 X0d0() const { return x0d0_; }
    f32 X0d4() const { return x0d4_; }
    f32 X0dc() const { return x0dc_; }
    f32 X0e8() const { return x0e8_; }
    f32 X0ec() const { return x0ec_; }
    f32 X088() const { return x088_; }
    f32 GetChaserFindRange() const { return mChaserFindRange; }
    f32 GetChaserKeepRange() const { return mChaserKeepRange; }
    f32 GetChaserFindAngle() const { return mChaserFindAngle; }
    f32 GetChaserKeepAngle() const { return mChaserKeepAngle; }
    f32 GetChaserMinTime() const { return mChaserMinTime; }
    f32 GetChaserStayTime() const { return mChaserStayTime; }
};
CHECK_OFFSETOF(CraftData, mTurnRate, 0xF0);
CHECK_OFFSETOF(CraftData, mBolts, 0x118);
CHECK_OFFSETOF(CraftData, mMissileDamage, 0x160);
CHECK_OFFSETOF(CraftData, mName, 0x1AC);
CHECK_OFFSETOF(CraftData, mChaserFindRange, 0x1F0);
CHECK_OFFSETOF(CraftData, x104_, 0x104);
CHECK_OFFSETOF(CraftData, x0e8_, 0xE8);
CHECK_SIZEOF(CraftData, 0x210);
CHECK_OFFSETOF(CraftData, x09c_, 0x9C);
CHECK_OFFSETOF(CraftData, x0fc_, 0xFC);

// The data of all classes of craft.
struct CraftDataList {
    u32 mCount;
    CraftData** mData;      // by CraftClass

    CraftData* Get(u32 craft) const { return mData[craft]; }
};
CHECK_SIZEOF(CraftDataList, 8);

extern CraftDataList gCraftData;
void CraftDataLoad(CraftData* data);
void CraftDataListFill(CraftDataList* list, u32 count);
void CraftDataListClear(CraftDataList* list);

// A gun that turns by itself.
struct CraftTurret {
    f32 mPitch;             // degrees; which of the two is which is a guess
    f32 mYaw;
    f32 mWantedPitch;       // +0x08
    f32 mWantedYaw;
    u32 mBone;              // +0x10: of the muzzle
    f32 mLimit;             // +0x14: radians
    f32 x18_;
    s32 x1c_;
    u32 mPitchBone;         // +0x20
    u32 mYawBone;           // +0x24
    f32 mSpeed;             // +0x28: degrees a second
    s32 x2c_;
};
CHECK_SIZEOF(CraftTurret, 0x30);

// What the buttons and axes are for. Only a few of the uses are known.
enum CraftButton { kButtonLasers = 10, kButtonMissiles = 11, kButtonWings = 14, kNumCraftButtons = 23 };
enum CraftAxis { kNumCraftAxes = 10 };

// What the pad asks of the craft. Game/CraftInput.cpp has its functions.
struct CraftInput {
    enum { kNumAxes = 8, kNumButtons = 16, kNoAxis = 0xFFFF };

    u32 mPad;               // the controller, always the first
    u32 mButtons;           // +0x004: new in this frame, or held and in mRepeat
    f32 mAxes[kNumAxes];    // +0x008: by ControlsAxis
    f32 mLastAxes[kNumAxes];        // +0x028: a frame ago
    f32 mMoveTime[kNumAxes];        // +0x048: seconds of slow movement, counted back otherwise
    f32 mSmoothAxes[kNumAxes];      // +0x068
    f32 mSideTime[kNumAxes];        // +0x088: seconds on one side of the middle
    f32 mMoveMin;           // +0x0A8: these two are the change in a frame that counts as slow
    f32 mMoveMax;
    u32 mMasks[13];         // +0x0B0: by CraftButton; it goes on until x108_
    u32 x0e4_;
    u32 mWingsMask;         // +0x0E8: the button that moves the wings
    u32 x0ec_[6];           // [5]: the button of the lasers, a guess
    u32 x104_;
    u32 x108_;
    u32 x10c_;              // the first of the axes, by CraftAxis: a ControlsAxis or kNoAxis
    u32 mAxis;              // +0x110
    u32 x114_[8];
    f32 mButtonTime[kNumButtons];   // +0x134: seconds each button is held
    f32 mAxisTime[kNumAxes];        // +0x174: seconds each axis is off the middle
    u32 mRepeat;            // +0x194: the buttons that stay in mButtons while they are held
    u32 mHeldBefore;        // +0x198: held since CraftInputHold; they don't count in mButtons
    u32 mHeld;              // +0x19C
    u8 x1a0_[0x20];
    u32 mPressed;           // +0x1C0: new in this frame
    u32 x1c4_;              // the same
    u32 x1c8_;              // the same as mHeld
    bool mInverted[kNumAxes];       // +0x1CC
    f32 mIdleTime;          // +0x1D4: seconds since anything was touched

    u32 GetPad() const { return mPad; }
    u32 GetPressed() const { return mPressed; }
    u32 GetLaserMask() const { return x0ec_[5]; }
    f32 Button(u32 mask) const { return mButtons & mask; }
    f32 Pressed(u32 mask) const { return x1c4_ & mask; }
    f32 Held(u32 mask) const { return x1c8_ & mask; }
    f32 Axis(u32 axis) const {
        if (axis == kNoAxis) return 0.0f;
        return mAxes[axis];
    }
};
CHECK_OFFSETOF(CraftInput, mWingsMask, 0xE8);
CHECK_OFFSETOF(CraftInput, x104_, 0x104);
CHECK_OFFSETOF(CraftInput, mAxis, 0x110);
CHECK_OFFSETOF(CraftInput, mRepeat, 0x194);
CHECK_OFFSETOF(CraftInput, x1c4_, 0x1C4);
CHECK_SIZEOF(CraftInput, 0x1D8);

CraftInput* CraftInputGet();
void CraftInputReset(CraftInput* input);
void CraftInputUpdate(CraftInput* input, f32 dt);
u32 LowestBit(void*, u32 mask);                                     // the number of the lowest bit that is set
void CraftInputHold(CraftInput* input);                             // what is held now no longer counts, until it is let go
f32 fn_7FC2EA70(const CraftInput* input, u32 axis);                 // CraftInput::Axis by itself: 0 for axis 0xFFFF
// Where x is between low and high, 0 to 1, bent by one of nine curves (0: straight), with the sign of x. scaled: low to high.
f32 fn_7FC68038(u32 curve, f32 x, f32 low, f32 high, bool scaled);

// What an object fits into.
struct HitInfo;
struct ObjectSphere {
    Vec3 mCenter;
    f32 mRadius;            // +0x0C
};

struct Cockpit;
struct Craft;
struct CraftTable {
    u8 x000_[8];
    void* (*Delete)(Craft*, s16 how);               // +0x008: the destructor; how > 0 frees the memory too
    void (*Update)(Craft*);                         // +0x00C
    u8 x010_[4];
    void (*Draw)(Craft*, s32 pass);                 // +0x014
    s32 (*TakeHit)(Craft*, const HitInfo* hit);      // +0x018: every WObject has it; what is left of the shield
    void (*Move)(Craft*);                           // +0x01C: one frame along its velocity
    u8 x020_[4];
    bool (*FindSphere)(Craft*, ObjectSphere* out);  // +0x024: around the model, where it is now
    const ObjectSphere* (*GetSphere)(Craft*);       // +0x028: every WObject has it
    u8 x02c_[4];
    bool (*GetBox)(Craft*, struct ModelCorners* out);       // +0x030: around the model, in its own space
    u8 x034_[0xA4];
    void (*Init)(Craft*);                           // +0x0D8: after the constructor
    void (*Shutdown)(Craft*);                       // +0x0DC: before the destructor, a guess
    void (*LoadModel)(Craft*);                      // +0x0E0
    void (*ResetInput)(Craft*);                     // +0x0E4
    void (*MakeCockpit)(Craft*);                    // +0x0E8
    void (*DropCockpit)(Craft*);                    // +0x0EC
    void (*MakeChaser)(Craft*);                     // +0x0F0
    void (*DropChaser)(Craft*);                     // +0x0F4
    void (*x0f8_)(Craft*);                          // makes the object at +0x388 by the manager's x0c_
    void (*x0fc_)(Craft*);                          // drops it
    void (*StartSound)(Craft*);                     // +0x100
    void (*StopSound)(Craft*);                      // +0x104
    const Placement* (*x108_)(Craft*);              // +0x108: what the lasers are aimed along
    void (*Reset)(Craft*, u32 what);                // +0x10C: a bit for each thing to reset
    void (*x110_)(Craft*);                          // once a frame, before the world is drawn
    void (*x114_)(Craft*, const Vec4*);             // sets the rotation from a quaternion
    void (*SetRotation)(Craft*, const Mtx34*);      // +0x118
    void (*TurnLike)(Craft*, const Placement*);     // +0x11C: the same from a placement's axes
    void (*SetPosition)(Craft*, const Vec3*);       // +0x120
    void (*MoveToPlace)(Craft*, const Placement*);  // +0x124: rotation and position
    void (*MoveToMatrix)(Craft*, const Mtx34*);     // +0x128: the same from a matrix
    f32 (*x12c_)(Craft*);                           // below 1 the ground counts as level
    void (*x130_)(Craft*);
    f32 (*x134_)(Craft*, f32);
    f32 (*GetShield)(Craft*);                       // +0x138
    void (*SetShield)(Craft*, f32);                 // +0x13C
    f32 (*ShieldPart)(Craft*);                      // +0x140: 0 to 1, how much of it is left
    f32 (*FullShield)(Craft*);                      // +0x144: with the pilot's upgrades
    u8 (*x148_)(Craft*);
    void (*x14c_)(Craft*, u8);                      // sets what x148_ gets
    bool (*x150_)(Craft*);                          // whether the shield comes back by itself
    s32 (*x154_)(Craft*);
    void (*x158_)(Craft*, s32);                     // sets what x154_ gets
    f32 (*x15c_)(Craft*);                           // seconds that no hit counts, and what sets them
    void (*x160_)(Craft*, f32);
    f32 (*x164_)(Craft*);                           // seconds it flies, a guess
    void (*x168_)(Craft*, f32);
    f32 (*BoostCharge)(Craft*);                     // +0x16C: 0 to 1
    bool (*x170_)(Craft*);
    bool (*IsTowing)(Craft*);                       // +0x174: a snowspeeder with its cable out
    void (*Throttle)(Craft*);                       // +0x178: sets x6cc_, the speed it goes for
    void (*x17c_)(Craft*);                          // the class's own button: a boost, moving wings
    void (*AimStart)(Craft*);                       // +0x180: the missiles' sight; the next one ends it
    void (*x184_)(Craft*, bool, bool);
    void (*AimControl)(Craft*);                     // +0x188: by the button
    void (*x18c_)(Craft*);                          // what the class adds to a frame
    void (*Steer)(Craft*);                          // +0x190: the turns, from the stick
    f32 (*YawFactor)(Craft*);                       // +0x194
    f32 (*PitchFactor)(Craft*);                     // +0x198
    bool (*x19c_)(Craft*);
    f32 (*TurnBackHeight)(Craft*, const Placement* place);  // +0x1A0: the least one over the ground if it turns back there
    void (*TurnBackPos)(Craft*, Vec3* out, f32 part);// a point of an arc, a guess
    bool (*TurnBackDone)(Craft*, u32 unused);       // +0x1A8
    f32 (*Ceiling)(Craft*);                         // +0x1AC: how high it may fly
    f32 (*x1b0_)(Craft*);                           // a share of the pitching, a guess
    bool (*OutOfBounds)(Craft*, const Vec3* min, const Vec3* max, bool turnBack);  // +0x1B4
    bool (*AtEdge)(Craft*);                         // +0x1B8: a frame at the level's edge; whether it is being turned back
    bool (*TurnBackStep)(Craft*);                   // +0x1BC: false at the end of the turn
    bool (*x1c0_)(Craft*);                          // keeps it from flying too high or too low; always false
    bool (*LevelsPitch)(Craft*);                    // +0x1C4: whether it goes back to level by itself now
    bool (*LevelsBank)(Craft*);                     // +0x1C8
    f32 (*LevelPitchSpeed)(Craft*);                 // +0x1CC: degrees a second
    f32 (*LevelBankSpeed)(Craft*);                  // +0x1D0
    void (*x1d4_)(Craft*);
    void (*x1d8_)(Craft*, const Placement* home, u32 object, u8 r6, bool r7);
    void (*x1dc_)(Craft*, const Vec3* up, Vec4* rotation);
    void (*x1e0_)(Craft*, const Vec3* up, Vec4* rotation);
    void (*x1e4_)(Craft*, const Vec3* up, Vec4* rotation);
    void (*x1e8_)(Craft*);
    void (*x1ec_)(Craft*, u32 what, const Placement* to);
    void (*Hold)(Craft*);                           // +0x1F0: lets it stand still
    bool (*x1f4_)(Craft*);
    void (*SendOnto)(Craft*, u32 object, const Placement* to);     // +0x1F8: see CraftSendOnto
    void (*SetGoTo)(Craft*, const Placement* to);   // +0x1FC
    void (*GoStep)(Craft*);                         // +0x200: a frame of being sent, held and turned
    void (*HoldStep)(Craft*);
    void (*TurnStep)(Craft*);
    void (*Free)(Craft*);                           // +0x20C: the player flies it again
    void (*ClearTurns)(Craft*);                     // +0x210
    u8 x214_[4];
    void (*x218_)(Craft*);                          // leaves out turns the craft must not make
    u32 (*NumForces)(Craft*);                       // +0x21C
    bool (*AddForce)(Craft*, const struct CraftForce* force);   // +0x220
    void (*DropForce)(Craft*, u32 index);           // +0x224
    void (*DropForces)(Craft*);                     // +0x228
    u32 (*CountForces)(Craft*, s32 kind);           // +0x22C
    bool (*ApplyForces)(Craft*, Vec3* move, Vec4* rotation);    // +0x230
    f32 (*x234_)(Craft*);                           // the ends of a range that the speed is in, guesses
    f32 (*x238_)(Craft*);                           // without throttle or brake
    f32 (*x23c_)(Craft*);
    void (*Fly)(Craft*);                            // +0x240: the frame's turn, speed and step
    f32 (*LookAhead)(Craft*, const Vec3* push, struct CraftHit* hit, f32 strength, f32 seconds, f32 step);  // +0x244
    u8 x248_[8];
    void (*x250_)(Craft*);                          // sets the damage each level of a hit does
    void (*RandomSpot)(Craft*, Vec3* own, Vec3* out);       // +0x254: on its hull, in its own space and in the world
    void (*HitSparks)(Craft*, const HitInfo* hit);   // +0x258
    bool (*x25c_)(Craft*, const HitInfo* hit);
    void (*SetEngines)(Craft*);                     // +0x260
    u32 (*NumEngines)(Craft*);                      // +0x264
    struct CraftEngine* (*GetEngine)(Craft*, u32 engine);   // +0x268
    f32 (*EnginePos)(Craft*, Vec3* out, u32 engine, const Placement* place, const Mtx34* m);    // +0x26C: -> its radius
    void (*NoteEngines)(Craft*, const Placement* place);    // +0x270: where they are, null for the craft's own place
    bool (*IsImmune)(Craft*, const HitInfo* hit);    // +0x274
    f32 (*CrashShare)(Craft*, const struct RayHit* hit);    // +0x278: 0.2 to 1, less for small things
    f32 (*CrashDamage)(Craft*, const struct RayHit* hit);   // +0x27C
    f32 (*DamageToOther)(Craft*, const struct RayHit* hit); // +0x280
    bool (*TurnBy)(Craft*, struct CraftForce* force, const Vec3* axis, f32 degrees);        // +0x284
    void (*x288_)(Craft*, Vec4* rotation, f32 degrees);     // turns the nose to where it goes, up to so far
    bool (*Crash)(Craft*, const struct RayHit* hit, bool hard);     // +0x28C: false if that broke what was in the way
    bool (*SweepLevel)(Craft*, const Vec3* from, const Vec3* move, struct CraftHit* hit, f32 more);     // +0x290
    bool (*SweepOthers)(Craft*, const Vec3* from, const Vec3* move, struct CraftHit* hit, f32 radius);  // +0x294
    bool (*x298_)(Craft*, const Vec3* from, const Vec3* move, struct CraftHit* hit, f32 radius);   // hits something
    bool (*Sweep)(Craft*, const Vec3* from, const Vec3* move, struct CraftHit* hit);    // +0x29C: all of its spheres
    bool (*x2a0_)(Craft*);                          // stops the frame's turn where it hits something; true then
    bool (*x2a4_)(Craft*);                          // the frame's way: slides along what it hits; true then
    bool (*x2a8_)(Craft*);                          // whether it may tumble as it falls, a guess
    bool (*x2ac_)(Craft*);                          // whether it bounces as it falls, a guess
    void (*StartFall)(Craft*);                      // +0x2B0
    void (*Destroy)(Craft*, const HitInfo* hit);     // +0x2B4
    void (*Die)(Craft*);                            // +0x2B8
    void (*Explode)(Craft*, const struct RayHit* hit);      // +0x2BC: what it flew into, or null
    void (*x2c0_)(Craft*);                          // a frame of its explosion
    void (*x2c4_)(Craft*);
    f32 (*WingPosition)(Craft*);                    // +0x2C8: 0 to 1; what moves may be the S-foils, landing gear...
    bool (*WingsOpen)(Craft*);                      // +0x2CC
    bool (*WingsClosed)(Craft*);                    // +0x2D0
    bool (*WingsMoving)(Craft*);                    // +0x2D4: neither open nor closed
    bool (*x2d8_)(Craft*);                          // may fire with the wings closed, a guess; the wingmen open theirs then
    bool (*x2dc_)(Craft*);                          // and close them for this one
    void (*PoseModel)(Craft*);                      // +0x2E0: turns the model's moving parts
    u32 (*NumTurrets)(Craft*);                      // +0x2E4
    u32 (*TurretTarget)(Craft*, const Placement* muzzle, u32 turret);       // +0x2E8: an object's id
    void (*TurretAim)(Craft*, u32 target, const Placement* muzzle, const Placement* base, Vec3* angles);    // +0x2EC
    void (*TurretMuzzle)(Craft*, u32 turret, Placement* out);               // +0x2F0
    CraftTurret* (*GetTurret)(Craft*, u32 turret);  // +0x2F4
    void (*StartView)(Craft*, s32 view, bool flyIn, f32 time);     // +0x2F8: view 0 is the one used last
    bool (*ViewPos)(Craft*, Vec3* out, s32 view);   // +0x2FC: false for the usual one
    bool (*ViewTarget)(Craft*, Vec3* out, s32 view);    // +0x300
    void (*x304_)(Craft*);                          // the last thing in a frame
    f32 (*x308_)(Craft*);
    f32 (*x30c_)(Craft*);
    void (*x310_)(Craft*, ViewOffset*);             // these fill in one camera view each
    void (*x314_)(Craft*, ViewOffset*);
    void (*x318_)(Craft*, ViewOffset*);
    void (*x31c_)(Craft*, ViewOffset*);
    void (*x320_)(Craft*, ViewOffset*);
    void (*x324_)(Craft*, ViewOffset*);
    void (*x328_)(Craft*, ViewOffset*);
    u32 (*ViewSeat)(Craft*);                        // +0x32C: the object the camera sits on
    u32 (*ViewTargetObject)(Craft*);                // +0x330: and the one it looks at
    bool (*x334_)(Craft*);                          // whether the cockpit view may be left or entered
    bool (*x338_)(Craft*);                          // whether the C stick may change the view
    u8 x33c_[4];
    void (*x340_)(Craft*);                          // as the camera of its death begins
    void (*x344_)(Craft*);                          // and ends
    void (*x348_)(Craft*);                          // these three do nothing here
    void (*x34c_)(Craft*);
    void (*x350_)(Craft*);
    void (*EffectsUpdate)(Craft*);                  // +0x354
    void (*EffectsDraw)(Craft*, s32 pass);          // +0x358
    u8 x35c_[4];
    void (*WeaponsReset)(Craft*, s32 slot, u8 link);        // +0x360
    void (*WeaponsUnlock)(Craft*);                  // +0x364: counts back what the next one counts up
    void (*WeaponsLock)(Craft*);                    // +0x368: no firing
    u8 x36c_[8];
    bool (*WeaponsDisable)(Craft*);                 // +0x374: false if they were already
    bool (*WeaponsEnable)(Craft*);                  // +0x378
};
CHECK_OFFSETOF(CraftTable, Reset, 0x10C);
CHECK_OFFSETOF(CraftTable, SetEngines, 0x260);
CHECK_OFFSETOF(CraftTable, x2a0_, 0x2A0);
CHECK_OFFSETOF(CraftTable, x250_, 0x250);
CHECK_OFFSETOF(CraftTable, x30c_, 0x30C);
CHECK_OFFSETOF(CraftTable, FullShield, 0x144);
CHECK_OFFSETOF(CraftTable, x184_, 0x184);
CHECK_OFFSETOF(CraftTable, OutOfBounds, 0x1B4);
CHECK_OFFSETOF(CraftTable, x218_, 0x218);
CHECK_OFFSETOF(CraftTable, Die, 0x2B8);
CHECK_OFFSETOF(CraftTable, StartView, 0x2F8);
CHECK_OFFSETOF(CraftTable, EnginePos, 0x26C);
CHECK_OFFSETOF(CraftTable, TurnStep, 0x208);
CHECK_OFFSETOF(CraftTable, EffectsUpdate, 0x354);
CHECK_OFFSETOF(CraftTable, x328_, 0x328);
CHECK_OFFSETOF(CraftTable, WeaponsEnable, 0x378);

enum CraftState {
    kCraftFlying = 0,
    kCraftExploding = 1,
    kCraftDead = 2,
    kCraftGoing = 3,        // to mGoTo
    kCraftTurning = 4,      // the way mGoTo is turned
    kCraftHeld = 5,         // stands still, a guess
    kCraftAtEdge = 6,       // turned back at the level's edge
    kCraftInScene = 7,      // these two from Red Two's notes: a cutscene or the fly-in has the craft
    kCraftFlyIn = 8
};

enum CraftSide {
    kSideRebels = 1,
    kSideEmpire = 2
};

// One of the spheres a craft touches things with (the name is an older guess: engines). A list of them ends with mBone = 0xFFFFFFFF.
struct CraftEngine {
    s32 x00_;               // 0 at a bone, 1 around the whole model, 2 at a point of its own
    u32 mBone;
    f32 mSize;              // +0x08: a guess
    Vec3 x0c_[2];           // that point, and where it was last
    bool x24_;
    bool x25_;
};
CHECK_SIZEOF(CraftEngine, 0x28);
const u32 kNoBone = 0xFFFFFFFF;

void* _ZN7CockpitnwEm(u32 size);     // of WObject: operator new

struct Craft {
    u8 x000_[8];
    CraftSide mSide;        // +0x008
    u8 x00c_[8];
    u32 mId;                // +0x014
    u8 x018_[0x68];
    CraftTable* mTable;     // +0x080
    Placement mPlace;       // +0x084
    u32 mModel;             // +0x0C8: a handle
    u8 x0cc_[0x10];
    bool mInSight;          // +0x0DC: its model was drawn
    CraftHealth mHealth;    // +0x0E0
    CraftEngineSound mEngine;       // +0x1A4
    CraftClass mClass;      // +0x368
    s32 x36c_;              // which voice speaks for the player: 1 Wedge, 2 Vader, else Luke
    CraftState mState;      // +0x370
    CraftState mLastState;  // +0x374
    u32 mStatus;            // +0x378: 0x2000 the turret moved
    CraftData* mData;       // +0x37C
    CraftInput* mInput;     // +0x380
    Cockpit* mCockpit;      // +0x384
    struct Vox* mVox;       // +0x388: the pilot's voice, in Game/Vox.hpp; null in mission 12
    struct Vox* mVoxR2;     // +0x38C: null if the craft has no droid
    u32 mPlayerNode;        // +0x390: in the lists of kinds 1, 0x19 or 0x1C by the side, and 9
    u32 mSideNode;
    u32 mNode9;
    struct QuadItem* mTreeItem;     // its item in the tree of objects for rays (Game/RayTests)
    Vec3 x3a0_;             // added to x3ac_ by the camera
    Vec3 x3ac_;             // how far the craft is from the camera that follows it, set while a blend is on
    Vec3 mMove;             // +0x3B8: the way it goes this frame
    Vec4 mRotation;         // +0x3C4: a quaternion
    u8 x3d4_[0x18];         // a Placement begins here, and x3ec_ is its z
    Vec3 x3ec_;             // compared with where the nose points, so probably where it did before
    u8 x3f8_[0x20];
    Vec3 mNextVelocity;     // +0x418
    u8 x424_[0xC];
    Vec4 mNextRotation;     // +0x430
    f32 mPitch;             // +0x440: degrees, these three
    f32 x444_;
    f32 mBank;              // +0x448
    bool x44c_;
    Vec3 mTurn;             // +0x450: about each axis; the sum of the next two
    Vec3 mSteerTurn;        // +0x45C
    Vec3 mOtherTurn;        // +0x468
    Vec4 x474_;             // rotations
    f32 x484_;
    f32 x488_;
    f32 x48c_;
    Vec3 x490_;
    Placement x49c_;
    Vec3 x4e0_;
    bool x4ec_;
    bool mWasAiming;        // +0x4ED: x708_ before the craft was turned back at the edge
    u8 x4ee_[2];
    bool x4f0_;             // Reset clears from here to x5bc_
    u8 x4f1_[3];
    Vec3 x4f4_;             // the ground's normal below the middle, now and a frame ago
    Vec3 x500_;
    f32 x50c_;              // the height of the ground, a guess
    f32 x510_;              // a frame ago
    f32 x514_;
    Vec3 mGroundNormal;     // +0x518
    Vec3 x524_;             // a frame ago
    f32 x530_;              // heights
    f32 x534_;
    f32 x538_;
    Turn x53c_;
    Placement x5bc_;        // what counts as level: up is the way away from the ground
    Placement x600_;        // the craft as seen from there
    LevelObject* mHome;     // +0x644: the craft is turned back when it gets too far from here
    f32 mHomeRange;         // +0x648
    u32 x64c_;
    Placement mGoTo;        // +0x650: x1ec_ sends the craft here
    f32 mFromSpeed;         // +0x694: how it was when it was sent
    Vec3 mFromPos;          // +0x698
    Vec4 mFromRotation;     // +0x6A4
    f32 x6b4_;
    Vec4 x6b8_;
    f32 mTurnTime;          // +0x6C8: how long the turn takes
    f32 x6cc_;
    u8 x6d0_[4];
    s32 mNumForces;         // +0x6D4
    struct CraftForce* mForces;     // +0x6D8: 5, in Game/CraftForce.hpp
    f32 x6dc_;
    f32 x6e0_;
    s32 mNumEngines;        // +0x6E4: a guess
    const CraftEngine* mEngines;    // +0x6E8
    u32* mPose;             // +0x6EC: the first word is a model's handle
    struct ModelAnim* mAnim;    // +0x6F0: "plCraft_an"
    f32 mShield;            // +0x6F4
    u8 x6f8_;
    bool x6f9_;
    bool x6fa_;
    bool x6fb_;
    bool x6fc_;
    bool x6fd_;
    bool x6fe_;             // the turns are about the level, a guess
    bool x6ff_;             // it is on its way back home, a guess
    bool x700_;
    bool x701_;
    f32 x704_;
    bool x708_;
    bool x709_;
    bool x70a_;             // the pilot has upgrade 6: the lasers go on while the button is held
    u8 x70b_[1];
    s32 x70c_;
    f32 x710_;
    bool x714_;             // the camera may look for something behind
    u8 x715_;
    u8 x716_;
    f32 x718_;
    f32 x71c_;
    f32 x720_;
    f32 x724_;
    f32 x728_;
    bool x72c_;
    bool x72d_;
    bool x72e_;
    Vec3 x730_;
    s32 x73c_;              // how it goes down: 1 falls, 2 has exploded
    s32 x740_;              // 1 while the fall leaves smoke
    bool x744_;
    bool x745_;
    struct ChaserView* mChaser;     // +0x748: in Game/ChaserView.hpp
    bool x74c_;
    bool x74d_;
    bool x74e_;
    bool x74f_;
    bool x750_;
    bool x751_;
    u32 mRumbleId;          // +0x754: of the effect that runs, or -1
    s32 mRumble;            // +0x758: which one it is
    CraftTurret* mTurrets;  // +0x75C
    u32 x760_;

    Craft();                // 7FC2F954
    ~Craft();
    static void* operator new(unsigned long size)              // only declared: that is how the game has it
#ifdef __MWERKS__
        ;
#else
        { return _ZN7CockpitnwEm(size); }                          // check.py cannot look up a name with a space
#endif

    // the virtual functions
    void* Delete(s16 how) { return mTable->Delete(this, how); }
    void Init() { mTable->Init(this); }
    void Shutdown() { mTable->Shutdown(this); }
    void LoadModel() { mTable->LoadModel(this); }
    void ResetInput() { mTable->ResetInput(this); }
    void MakeCockpit() { mTable->MakeCockpit(this); }
    void DropCockpit() { mTable->DropCockpit(this); }
    void MakeChaser() { mTable->MakeChaser(this); }
    void DropChaser() { mTable->DropChaser(this); }
    void StartSound() { mTable->StartSound(this); }
    void StopSound() { mTable->StopSound(this); }
    bool AddForce(const struct CraftForce* force) { return mTable->AddForce(this, force); }
    void DropForces() { mTable->DropForces(this); }
    void x250_() { mTable->x250_(this); }
    void SetEngines() { mTable->SetEngines(this); }
    void x348_() { mTable->x348_(this); }
    void x34c_() { mTable->x34c_(this); }
    void x350_() { mTable->x350_(this); }
    bool x170_() { return mTable->x170_(this); }
    bool IsTowing() { return mTable->IsTowing(this); }
    bool x19c_() { return mTable->x19c_(this); }
    bool x1f4_() { return mTable->x1f4_(this); }
    void Move() { mTable->Move(this); }
    void x114_(const Vec4* rotation) { mTable->x114_(this, rotation); }
    f32 x134_(f32 x) { return mTable->x134_(this, x); }
    f32 x1b0_() { return mTable->x1b0_(this); }
    bool x1c0_() { return mTable->x1c0_(this); }
    void TurnLike(const Placement* place) { mTable->TurnLike(this, place); }
    void MoveToPlace(const Placement* place) { mTable->MoveToPlace(this, place); }
    f32 TurnBackHeight(const Placement* place) { return mTable->TurnBackHeight(this, place); }
    bool TurnBackDone(u32 unused) { return mTable->TurnBackDone(this, unused); }
    bool AtEdge() { return mTable->AtEdge(this); }
    bool TurnBackStep() { return mTable->TurnBackStep(this); }
    bool LevelsPitch() { return mTable->LevelsPitch(this); }
    bool LevelsBank() { return mTable->LevelsBank(this); }
    f32 LevelPitchSpeed() { return mTable->LevelPitchSpeed(this); }
    f32 LevelBankSpeed() { return mTable->LevelBankSpeed(this); }
    void Hold() { mTable->Hold(this); }
    void SendOnto(u32 object, const Placement* to) { mTable->SendOnto(this, object, to); }
    void SetGoTo(const Placement* to) { mTable->SetGoTo(this, to); }
    void MoveToMatrix(const Mtx34* m) { mTable->MoveToMatrix(this, m); }
    void Free() { mTable->Free(this); }
    void x1d8_(const Placement* home, u32 object, u8 a, bool b) { mTable->x1d8_(this, home, object, a, b); }
    void x1dc_(const Vec3* up, Vec4* rotation) { mTable->x1dc_(this, up, rotation); }
    void x1e0_(const Vec3* up, Vec4* rotation) { mTable->x1e0_(this, up, rotation); }
    void x1e4_(const Vec3* up, Vec4* rotation) { mTable->x1e4_(this, up, rotation); }
    void x1e8_() { mTable->x1e8_(this); }
    void x218_() { mTable->x218_(this); }
    u32 NumForces() { return mTable->NumForces(this); }
    void DropForce(u32 index) { mTable->DropForce(this, index); }
    bool ApplyForces(Vec3* move, Vec4* rotation) { return mTable->ApplyForces(this, move, rotation); }
    void x288_(Vec4* rotation, f32 degrees) { mTable->x288_(this, rotation, degrees); }
    bool x298_(const Vec3* from, const Vec3* move, struct CraftHit* hit, f32 radius) {
        return mTable->x298_(this, from, move, hit, radius);
    }
    bool x2a0_() { return mTable->x2a0_(this); }
    bool x2a4_() { return mTable->x2a4_(this); }
    f32 x234_() { return mTable->x234_(this); }
    f32 x23c_() { return mTable->x23c_(this); }
    f32 WingPosition() { return mTable->WingPosition(this); }
    bool WingsOpen() { return mTable->WingsOpen(this); }
    bool WingsClosed() { return mTable->WingsClosed(this); }
    bool WingsMoving() { return mTable->WingsMoving(this); }
    void PoseModel() { mTable->PoseModel(this); }
    u32 NumTurrets() { return mTable->NumTurrets(this); }
    u32 TurretTarget(const Placement* muzzle, u32 turret) { return mTable->TurretTarget(this, muzzle, turret); }
    void TurretAim(u32 target, const Placement* muzzle, const Placement* base, Vec3* angles) {
        mTable->TurretAim(this, target, muzzle, base, angles);
    }
    void TurretMuzzle(u32 turret, Placement* out) { mTable->TurretMuzzle(this, turret, out); }
    CraftTurret* GetTurret(u32 turret) { return mTable->GetTurret(this, turret); }
    bool ViewPos(Vec3* out, s32 view) { return mTable->ViewPos(this, out, view); }
    bool ViewTarget(Vec3* out, s32 view) { return mTable->ViewTarget(this, out, view); }
    f32 x30c_() { return mTable->x30c_(this); }
    void WeaponsReset(s32 slot, u8 link) { mTable->WeaponsReset(this, slot, link); }
    void WeaponsUnlock() { mTable->WeaponsUnlock(this); }
    void WeaponsLock() { mTable->WeaponsLock(this); }
    bool WeaponsDisable() { return mTable->WeaponsDisable(this); }
    bool WeaponsEnable() { return mTable->WeaponsEnable(this); }
    void Update() { mTable->Update(this); }
    s32 TakeHit(const HitInfo* hit) { return mTable->TakeHit(this, hit); }
    bool FindSphere(ObjectSphere* out) { return mTable->FindSphere(this, out); }
    bool GetBox(struct ModelCorners* out) { return mTable->GetBox(this, out); }
    f32 ShieldPart() { return mTable->ShieldPart(this); }
    f32 BoostCharge() { return mTable->BoostCharge(this); }
    bool x150_() { return mTable->x150_(this); }
    f32 x15c_() { return mTable->x15c_(this); }
    f32 LookAhead(const Vec3* push, struct CraftHit* hit, f32 strength, f32 seconds, f32 step) {
        return mTable->LookAhead(this, push, hit, strength, seconds, step);
    }
    void RandomSpot(Vec3* own, Vec3* out) { mTable->RandomSpot(this, own, out); }
    void HitSparks(const HitInfo* hit) { mTable->HitSparks(this, hit); }
    bool x25c_(const HitInfo* hit) { return mTable->x25c_(this, hit); }
    CraftEngine* GetEngine(u32 engine) { return mTable->GetEngine(this, engine); }
    void NoteEngines(const Placement* place) { mTable->NoteEngines(this, place); }
    bool IsImmune(const HitInfo* hit) { return mTable->IsImmune(this, hit); }
    f32 CrashShare(const struct RayHit* hit) { return mTable->CrashShare(this, hit); }
    f32 CrashDamage(const struct RayHit* hit) { return mTable->CrashDamage(this, hit); }
    f32 DamageToOther(const struct RayHit* hit) { return mTable->DamageToOther(this, hit); }
    u32 CountForces(s32 kind) { return mTable->CountForces(this, kind); }
    bool TurnBy(struct CraftForce* force, const Vec3* axis, f32 degrees) { return mTable->TurnBy(this, force, axis, degrees); }
    bool Crash(const struct RayHit* hit, bool hard) { return mTable->Crash(this, hit, hard); }
    bool SweepOthers(const Vec3* from, const Vec3* move, struct CraftHit* hit, f32 radius) {
        return mTable->SweepOthers(this, from, move, hit, radius);
    }
    bool Sweep(const Vec3* from, const Vec3* move, struct CraftHit* hit) { return mTable->Sweep(this, from, move, hit); }
    bool x2a8_() { return mTable->x2a8_(this); }
    bool x2ac_() { return mTable->x2ac_(this); }
    void StartFall() { mTable->StartFall(this); }
    void Destroy(const HitInfo* hit) { mTable->Destroy(this, hit); }
    void Explode(const struct RayHit* hit) { mTable->Explode(this, hit); }
    f32 x308_() { return mTable->x308_(this); }
    void Draw(s32 pass) { mTable->Draw(this, pass); }
    f32 x12c_() { return mTable->x12c_(this); }
    f32 x164_() { return mTable->x164_(this); }
    void Throttle() { mTable->Throttle(this); }
    void x17c_() { mTable->x17c_(this); }
    void AimStart() { mTable->AimStart(this); }
    void AimControl() { mTable->AimControl(this); }
    void x18c_() { mTable->x18c_(this); }
    void Steer() { mTable->Steer(this); }
    f32 YawFactor() { return mTable->YawFactor(this); }
    f32 PitchFactor() { return mTable->PitchFactor(this); }
    f32 Ceiling() { return mTable->Ceiling(this); }
    void x1d4_() { mTable->x1d4_(this); }
    void GoStep() { mTable->GoStep(this); }
    void HoldStep() { mTable->HoldStep(this); }
    void TurnStep() { mTable->TurnStep(this); }
    void ClearTurns() { mTable->ClearTurns(this); }
    f32 x238_() { return mTable->x238_(this); }
    void Fly() { mTable->Fly(this); }
    u32 NumEngines() { return mTable->NumEngines(this); }
    f32 EnginePos(Vec3* out, u32 engine, const Placement* place, const Mtx34* m) {
        return mTable->EnginePos(this, out, engine, place, m);
    }
    void x2c0_() { mTable->x2c0_(this); }
    void x2c4_() { mTable->x2c4_(this); }
    bool x2d8_() { return mTable->x2d8_(this); }
    bool x2dc_() { return mTable->x2dc_(this); }
    void x304_() { mTable->x304_(this); }
    void EffectsUpdate() { mTable->EffectsUpdate(this); }
    void EffectsDraw(s32 pass) { mTable->EffectsDraw(this, pass); }
    const ObjectSphere* GetSphere() { return mTable->GetSphere(this); }
    u32 ViewSeat() { return mTable->ViewSeat(this); }
    u32 ViewTargetObject() { return mTable->ViewTargetObject(this); }
    bool x334_() { return mTable->x334_(this); }
    bool x338_() { return mTable->x338_(this); }
    void x340_() { mTable->x340_(this); }
    void x344_() { mTable->x344_(this); }
    void x0f8_() { mTable->x0f8_(this); }
    void x0fc_() { mTable->x0fc_(this); }
    const Placement* x108_() { return mTable->x108_(this); }
    void Reset(u32 what) { mTable->Reset(this, what); }
    void x110_() { mTable->x110_(this); }
    void SetRotation(const Mtx34* m) { mTable->SetRotation(this, m); }
    void SetPosition(const Vec3* pos) { mTable->SetPosition(this, pos); }
    void x130_() { mTable->x130_(this); }
    f32 GetShield() { return mTable->GetShield(this); }
    void SetShield(f32 value) { mTable->SetShield(this, value); }
    f32 FullShield() { return mTable->FullShield(this); }
    u8 x148_() { return mTable->x148_(this); }
    void x14c_(u8 value) { mTable->x14c_(this, value); }
    s32 x154_() { return mTable->x154_(this); }
    void x158_(s32 value) { mTable->x158_(this, value); }
    void x160_(f32 value) { mTable->x160_(this, value); }
    void x168_(f32 value) { mTable->x168_(this, value); }
    void x184_(bool a, bool b) { mTable->x184_(this, a, b); }
    bool OutOfBounds(const Vec3* min, const Vec3* max, bool turnBack) {
        return mTable->OutOfBounds(this, min, max, turnBack);
    }
    void Die() { mTable->Die(this); }
    void StartView(s32 view, bool flyIn, f32 time) { mTable->StartView(this, view, flyIn, time); }
    void x310_(ViewOffset* out) { mTable->x310_(this, out); }
    void x314_(ViewOffset* out) { mTable->x314_(this, out); }
    void x318_(ViewOffset* out) { mTable->x318_(this, out); }
    void x31c_(ViewOffset* out) { mTable->x31c_(this, out); }
    void x320_(ViewOffset* out) { mTable->x320_(this, out); }
    void x324_(ViewOffset* out) { mTable->x324_(this, out); }
    void x328_(ViewOffset* out) { mTable->x328_(this, out); }

    u32 GetId() const { return mId; }
    u32 GetModel() const { return mModel; }
    CraftState GetState() const { return mState; }
    u32 GetStatus() const { return mStatus; }
    CraftClass GetClass() const { return mClass; }
    const CraftData* GetData() const { return mData; }
    const Placement& GetPlace() const { return mPlace; }
    const Vec3& GetPosition() const { return GetPlace().mPos; }
    f32 GetSpeed() const { return GetPlace().x3c_; }
    f32 X484() const { return x484_; }
    f32 GetEngineVolume() const { return mEngine.mInsideVolume; }
    CraftInput* GetInput() const { return mInput; }
    Cockpit* GetCockpit() const { return mCockpit; }
    struct ChaserView* GetChaser() const { return mChaser; }
    struct Vox* GetVox() const { return mVox; }
    const Vec3* X3a0() const { return &x3a0_; }
    bool X714() const { return x714_; }
    f32 X50c() const { return x50c_; }
    f32 X514() const { return x514_; }
    f32 X538() const { return x538_; }
    f32 GetPitch() const { return mPitch; }
    f32 GetBank() const { return mBank; }
    u32 X760() const { return x760_; }
    f32 X610() const { return x600_.mAxes[1][1]; }
    f32 X61c() const { return x600_.mAxes[2][1]; }
    bool IsAboveGround() const { return GetData()->mAboveGround; }
    u32 GetMissileDamage(s32 slot) const { return mData->mMissileDamage[slot]; }
    f32 X09c() const { return GetData()->x09c_; }
    f32 X0a0() const { return GetData()->x0a0_; }
    u8 X0fc() const { return GetData()->x0fc_; }
};
CHECK_OFFSETOF(Craft, mPlace, 0x84);
CHECK_OFFSETOF(Craft, mHealth, 0xE0);
CHECK_OFFSETOF(Craft, mEngine, 0x1A4);
CHECK_OFFSETOF(Craft, mClass, 0x368);
CHECK_OFFSETOF(Craft, mData, 0x37C);
CHECK_OFFSETOF(Craft, x4f0_, 0x4F0);
CHECK_OFFSETOF(Craft, x50c_, 0x50C);
CHECK_OFFSETOF(Craft, mHome, 0x644);
CHECK_OFFSETOF(Craft, x708_, 0x708);
CHECK_OFFSETOF(Craft, x484_, 0x484);
CHECK_OFFSETOF(Craft, x530_, 0x530);
CHECK_OFFSETOF(Craft, x6dc_, 0x6DC);
CHECK_OFFSETOF(Craft, mTurnTime, 0x6C8);
CHECK_OFFSETOF(Craft, x6fb_, 0x6FB);
CHECK_OFFSETOF(Craft, x5bc_, 0x5BC);
CHECK_OFFSETOF(Craft, x600_, 0x600);
CHECK_OFFSETOF(Craft, mShield, 0x6F4);
CHECK_OFFSETOF(Craft, x718_, 0x718);
CHECK_OFFSETOF(Craft, mChaser, 0x748);
CHECK_OFFSETOF(Craft, mRumbleId, 0x754);
CHECK_SIZEOF(Craft, 0x764);

// What is kept of a craft while the player has another one.
struct CraftSave {
    bool mUsed;
    Placement mPlace;       // +0x04
    f32 mShield;            // +0x48
    u8 x4c_;
    u32 x50_;
    s32 x54_;
};
CHECK_SIZEOF(CraftSave, 0x58);

struct ModelAnim;           // an animation in a model file

struct AnimRange {
    ModelAnim* mAnim;
    f32 mStart;
    f32 mEnd;
};

enum CraftTextures {
    kTexturesNone,
    kTexturesCraft,
    kTexturesCockpit
};

// Makes the player's craft and loads its files.
struct CraftManager {
    enum { kMaxObjects = 20, kNoId = -1 };

    Craft* mCraft;
    u32 mCraftId;           // +0x004
    CraftClass mClass;      // +0x008
    s32 x00c_;              // 3 for what fn_7FC441A8 finds right for the mission
    LevelStart* mStart;     // +0x010
    LevelObject* mHome;     // +0x014
    f32 mHomeRange;         // +0x018
    u32 mObjectCount;       // +0x01C
    LevelObject* mObjects[kMaxObjects];     // +0x020: added by the mission's script
    Placement mPlace;       // +0x070: where the next craft starts
    LevelObject* mSpawn;    // +0x0B4: or the place of the first thing this one made
    void* mModelBuffer;     // +0x0B8
    void* mTextureBuffer;   // +0x0BC
    u32 mModelSize;         // +0x0C0
    u32 mTextureSize;       // +0x0C4
    CraftClass mReadAhead;  // +0x0C8: the class whose files are in ARAM
    char mName[32];         // +0x0CC: of the files that are loaded, "" for none
    CraftTextures mTextures;    // +0x0EC: what the texture buffer holds
    s32 x0f0_;
    bool x0f4_;             // the boxes below are set
    Vec3 mLimitsMin;        // +0x0F8: the craft is turned back at this box (CraftAtEdge)
    Vec3 mLimitsMax;        // +0x104
    Vec3 mBoundsMin;        // +0x110: outside this one PlayerOutOfBounds tells the HUD so
    Vec3 mBoundsMax;        // +0x11C
    f32 x128_;
    f32 x12c_;
    s32 x130_;
    u8 x134_[0x60];
    u32 mRollModel;         // +0x194: handle of "tbXWing", whose animation moves the craft in its rolls
    ModelAnim* mRollAnim;   // +0x198
    AnimRange mRoll;        // +0x19C
    CraftSave mSaves[kNumCraftClasses];     // +0x1A8
    bool mRestore;          // +0x6D0: a new craft gets back what is in mSaves
    bool mPaused;           // +0x6D1
    bool x6d2_;             // the cockpit was in view when the pause began
    bool mRespawn;          // +0x6D3: to be done by the next update
    bool mRespawnFlyIn;     // +0x6D4
    bool x6d5_;             // cleared once the player lost a craft
    bool x6d6_;
    bool x6d7_;

    Craft* GetCraft() const { return mCraft; }
    f32 X128() const { return x128_; }
    f32 X12c() const { return x12c_; }
    const Vec3* GetBoundsMin() const { return &mBoundsMin; }
    const Vec3* GetBoundsMax() const { return &mBoundsMax; }
};
CHECK_OFFSETOF(CraftManager, mPlace, 0x70);
CHECK_OFFSETOF(CraftManager, mReadAhead, 0xC8);
CHECK_OFFSETOF(CraftManager, mTextures, 0xEC);
CHECK_OFFSETOF(CraftManager, mBoundsMin, 0x110);
CHECK_OFFSETOF(CraftManager, mRollModel, 0x194);
CHECK_OFFSETOF(CraftManager, mSaves, 0x1A8);
CHECK_OFFSETOF(CraftManager, mRestore, 0x6D0);
CHECK_SIZEOF(CraftManager, 0x6D8);

extern CraftManager gCraftManager;

void* fn_7FC43678(CraftManager* manager, s16 kind);
bool CraftManagerInit(CraftManager* manager);
void CraftMakeBuffers(CraftManager* manager);
void CraftManagerReset(CraftManager* manager);
void CraftFindStart(CraftManager* manager);
void CraftManagerClose(CraftManager* manager);
void fn_7FC44144(CraftManager* manager, s32 x0c, bool apply);
s32 fn_7FC441A8(const CraftManager* manager);
void CraftDrop(CraftManager* manager);
bool CraftCreate(CraftManager* manager, CraftClass type);
const char* CraftName(CraftClass type);
void CraftReadAhead(CraftManager* manager, CraftClass type);
bool CraftReadAheadDone(const CraftManager* manager);
void CraftLoadModel(CraftManager* manager, const char* name);
void CraftUnload(CraftManager* manager, bool unused);
void CraftLoadTextures(CraftManager* manager);
void CraftLoadCockpit(CraftManager* manager);
void CraftLoadForView(CraftManager* manager);
bool CraftLendTextures(CraftManager* manager, void** buffer, u32* size);
void fn_7FC44FC0(CraftManager* manager);
s32 fn_7FC44FC4(const CraftManager* manager);      // lives left
void CraftSetPlace(CraftManager* manager, const Placement* place);
void CraftSetStart(CraftManager* manager, const LevelObject* start);
void CraftRespawn(CraftManager* manager, bool flyIn);
void CraftMoveTo(CraftManager* manager, const Placement* place, bool keepState);
void CraftClearSaves(CraftManager* manager);
void fn_7FC45568(CraftManager* manager);
void CraftStore(CraftManager* manager, CraftSave* save);
void CraftRestore(CraftManager* manager, CraftSave* save, u32 what);
void CraftChange(CraftManager* manager, CraftClass type, bool startView);
void CraftSetPaused(CraftManager* manager, bool paused);
void PlayerDeathCheck(CraftManager* manager, bool respawn);
void CraftManagerUpdate(CraftManager* manager, f32 dt);
void fn_7FC45D8C(CraftManager* manager, LevelObject* object);
void CraftGetView(CraftManager* manager, s32 view, ViewOffset* out);
CraftClass MissionCraft(u32 mission);
CraftClass CraftChoose(const CraftManager* manager, MissionId mission);
void PlayerCreate(CraftManager* manager, MissionId mission);
void CraftLoadRoll(CraftManager* manager);
void CraftFreeRoll(CraftManager* manager);
void CraftRollMatrix(CraftManager* manager, Mtx34* out, const Placement* base, u32 bone, f32 time);
bool PlayerOutOfBounds(CraftManager* manager);
void fn_7FC46478();
