#pragma once

#include "Game/CameraView.hpp"
#include "Game/CraftWeapons.hpp"
#include "Game/WObject.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// The bolts of all lasers. They are no objects: ten groups of 32, the first two for the player's, updated and turned into
// display lists in the locked cache, a group at a time.

enum BoltColor {            // each has a texture for the bolt and one for the flash at the gun
    kBoltGreen,
    kBoltRed,
    kBoltBlue,              // of the ion cannons, it has a trail of its own
    kBoltPinkyRed,
    kBoltDeepRed,
    kNumBoltColors
};

struct Bolt {
    enum { kGlows = 0x1, kHit = 0x2, kPlayers = 0x4 };

    s16 mDamage;
    u8 mFlags;              // +0x02
    u8 mColor;              // +0x03
    u8 mAlpha;              // +0x04: it fades near the end of its range
    s8 mNumExcept;          // +0x05: 1, it can't hit its owner
    ObjectId mOwner;        // +0x08
    u8 x0c_[0xC];
    f32 mGround;            // +0x18: how far it is to what doesn't move
    Vec3 mPos;              // +0x1C
    Vec3 mDir;              // +0x28
    f32 mSpeed;             // +0x34
    f32 mFrom;              // +0x38: the part of the texture that is left when it goes into something
    f32 mTo;                // +0x3C: and that is out of the gun
    f32 mWidth;             // +0x40
    f32 mLength;            // +0x44: now
    f32 mDistance;          // +0x48: from the camera
    f32 mRange;             // +0x4C
    f32 mFullLength;        // +0x50
    f32 mOwnSpeed;          // +0x54: the shooter's
    f32 mSpeedUp;           // +0x58: units a second, each second
    f32 mSpeedUpFrom;       // +0x5C: after that distance
    f32 mDone;              // +0x60: how far it is
    f32 mAge;               // +0x64: seconds
    f32 mFree;              // +0x68: so far there is nothing in its way
    f32 mInside;            // +0x6C: how much of it is in what it hit
    f32 mLate;              // +0x70: its first step is longer by that part
};
CHECK_OFFSETOF(Bolt, mGround, 0x18);
CHECK_OFFSETOF(Bolt, mRange, 0x4C);
CHECK_SIZEOF(Bolt, 0x74);

enum {
    kBoltsInGroup = 32,
    kNumBoltGroups = 10,
    kFirstOtherGroup = 2,   // the ones before it are for the player's bolts
    kNoBolt = 0xFFFF
};

// A weapon of an object, from the tables of its class.
struct WeaponData {
    f32 mWidth;
    f32 mLength;
    f32 mSpeed;
    s32 mDamage;
    f32 mFlashSize;         // +0x10
    f32 mFlashLength;
    f32 mFlashOffset;       // +0x18
};

struct LaserImage;
struct LaserImageTable {
    u8 x00_[8];
    LaserImage* (*Delete)(LaserImage*, s16 how);    // +0x08: the destructor; how > 0 frees the memory too
    u8 x0c_[0x48];
    u8* (*GetReady)(LaserImage*);                   // +0x54: which textures have been set up in this frame
    GXTexObj* (*GetTexture)(LaserImage*, u32 color);    // +0x58
};
CHECK_OFFSETOF(LaserImageTable, GetReady, 0x54);

// WPNlaserImage: a strip that is turned to the camera. Begins like every WObject.
struct LaserImage {
    u32 mFlags;
    u32 mFrame;
    s32 mSide;
    u32 mSlot;
    u32 mNode;
    ObjectId mId;           // +0x14
    u32 mNodes[12];
    s32 mKinds[12];
    u8 mPriority;
    u8 mNumLists;
    s16 mPaused;
    s16 x7c_;
    LaserImageTable* mTable;    // +0x80
    Placement mPlace;       // +0x84
    u32 mModel;
    f32 mDistance;
    Vec3 mToCamera;
    bool xdc_;
    u32 mType;              // +0xE0: a BoltColor
    GXColor mColor;         // +0xE4: only its alpha counts
    f32 mSize;              // +0xE8
    f32 mLength;            // +0xEC
    f32 mFrom;              // +0xF0: the texture's ends
    f32 mTo;                // +0xF4

    LaserImage* Delete(s16 how) { return mTable->Delete(this, how); }
    u8* GetReady() { return mTable->GetReady(this); }
    GXTexObj* GetTexture(u32 color) { return mTable->GetTexture(this, color); }
};
CHECK_OFFSETOF(LaserImage, mTable, 0x80);
CHECK_OFFSETOF(LaserImage, mColor, 0xE4);
CHECK_SIZEOF(LaserImage, 0xF8);

// WPNlaserNozzle: the flash at the gun.
struct LaserNozzle : LaserImage {
    f32 mTimeLeft;          // +0xF8: seconds
    f32 mOffset;            // +0xFC: how far in front of the gun
    ObjectId mOwner;        // +0x100
    u32 mOwnerModel;        // +0x104: with another one it is gone
    s32 mBone;              // +0x108: -1 for none
};
CHECK_SIZEOF(LaserNozzle, 0x10C);

// WPNIonRearFX: the rings behind the bolt of an ion cannon.
struct IonRear : WObject {
    f32 mAge;               // +0xE0: seconds
    ObjectId mOwner;        // +0xE4
    f32 mOwnSpeed;          // +0xE8: the owner's
    f32 mLength;            // +0xEC
    f32 mSize;              // +0xF0
};
CHECK_SIZEOF(IonRear, 0xF4);

void BoltsLoad();
void BoltsDrop();
void BoltsClear();
void BoltsClearSolids();
void BoltsAddSolid(ObjectId object);                                // something that lets no bolt through, at most 16
void BoltsUpdate(f32 dt);
void BoltsDraw();

// BoltFire and MuzzleFlash are in CraftWeapons.hpp. These are for everybody else.
void WeaponFire(const Placement* muzzle, s32 kind, const WeaponData* data, ObjectId owner, bool glows, f32 ownSpeed);
void BoltShow(const Placement* muzzle, f32 width, f32 length, s32 kind, bool glows, f32 speed, f32 ownSpeed,
              f32 late);   // it does nothing
LaserNozzle* WeaponFlash(ObjectId owner, s32 bone, s32 kind, const WeaponData* data);
