#pragma once

#include "Game/CraftParts.hpp"
#include "Game/GlowLights.hpp"
#include "Game/ObjShips.hpp"
#include "Game/SimpleObjects.hpp"
#include "Game/Sounds.hpp"
#include "Game/WObject.hpp"
#include "Game/Wingmen.hpp"
#include "types.h"

// Craft that stand around in a level, and the cones over them: who flies into the cone gets that craft, and the old one
// is left at the best of the places that the cone's level object lists.

struct LevelCraftPlace;

// A craft that waits (OBJcraftSelectCraft)
struct ObjSelectCraft : ObjSimple {
    EngineSound mEngine;            // +0x11C
    CraftClass mClass;              // +0x1F0
    LevelObject* mHome;             // +0x1F4: what it was made from
    bool mAtHome;                   // +0x1F8: it stands where the level put it
    bool mChanged;                  // +0x1F9: not drawn until its place was out of sight once
    bool mNewSound;                 // +0x1FA: starts its sound then
    LevelCraftPlace* mAt;           // +0x1FC: the place it stands at if it isn't at home
    CraftGlow* mGlow;               // +0x200
    CraftGlow* mGlow2;              // +0x204: a second one, always null
    GlowLights* mLights;            // +0x208: the shuttle's
    BonePose* mPose;                // +0x20C: the B-wing's
    const ModelAnim* mAnim;         // +0x210
    f32 mShield;                    // +0x214: 0 to 1, over 1 with the upgrade
    u32 mMissiles;                  // +0x218: CraftHealth::x18_
};
CHECK_OFFSETOF(ObjSelectCraft, mClass, 0x1F0);
CHECK_OFFSETOF(ObjSelectCraft, mAt, 0x1FC);
CHECK_SIZEOF(ObjSelectCraft, 0x21C);

// A level object that is a place for a craft
struct LevelCraftPlace {
    enum { kMostCraft = 6 };

    u8 x00_[0x10];
    Vec3 mPos;                      // +0x10
    Vec3 mAngles;
    u8 x28_[0x20];
    s32 mTaken;                     // +0x48
    u8 x4c_[0x30];
    s32 mCraft[kMostCraft];         // +0x7C: the classes that may stand here, a LevelCraftClass
};
CHECK_OFFSETOF(LevelCraftPlace, mTaken, 0x48);
CHECK_OFFSETOF(LevelCraftPlace, mCraft, 0x7C);

// The level data's own numbers
enum LevelCraftClass {
    kLevelCraftNone,
    kLevelCraftXWing,
    kLevelCraftBWing,
    kLevelCraftAWing,
    kLevelCraftCloudCar,
    kLevelCraftSnowspeeder,
    kLevelCraftYWing,
    kLevelCraftFalcon,
    kLevelCraft8,
    kLevelCraftTie,
    kLevelCraftVader,
    kLevelCraftSkyhopper,
    kLevelCraftShuttle,
    kLevelCraftSlave,
    kLevelCraftNsf,
    kLevelCraftRudi
};

enum CraftSelectState {
    kSelectOff,
    kSelectWaits,                   // for the player
    kSelectReading,                 // the new craft from the disc
    kSelectComing,                  // the player's craft goes to its new place
    kSelectChanged,                 // the player has the new one, and leaves
    kSelectOnlyScript               // the script ran, there is no craft; until the player leaves
};

enum CraftSelectFade { kConeAway, kConeComes, kConeThere, kConeGoes };

// The cone (OBJcraftSelect)
struct ObjCraftSelect : WObject {
    enum { kNumParts = 7 };

    bool mGreen;                    // +0xE0: the script's: the cone's other color
    u8 xe1_[3];
    ObjectSphere mSphere;           // +0xE4
    const LevelObject* mRecord;     // +0xF4: a LevelCraftSelect, what it was made from
    s32 mState;                     // +0xF8: a CraftSelectState
    const LevelObject* mCarrier;    // +0xFC: what all of it moves with; may be null
    Mtx34 mOffsets[kNumParts];      // +0x100: from the carrier to the cone, its craft and the places
    LevelCraftPlace* mPlaceFor;     // +0x250: where the player's old craft goes; null for its home
    bool mNoPlace;                  // +0x254: there was none, it stays here
    bool mHidden;                   // +0x255
    bool mTurnOff;                  // +0x256: as soon as it only waits
    f32 mRange;                     // +0x258: the cone shows from here on
    f32 mRangeFactor;               // +0x25C: how much farther it goes away again
    s32 mFadeState;                 // +0x260: a CraftSelectFade
    f32 mFade;                      // +0x264: 0 to 1
    f32 mTurn;                      // +0x268: degrees
    u8 x26c_[4];
    f32 mBlink;                     // +0x270: seconds, for the radar
    bool mHasCraft;                 // +0x274: else only a script runs; the cone with one is blue and moves out of the way
    u8 x275_[3];

    s32 GetState() const { return mState; }
};
CHECK_OFFSETOF(ObjCraftSelect, mRecord, 0xF4);
CHECK_OFFSETOF(ObjCraftSelect, mOffsets, 0x100);
CHECK_OFFSETOF(ObjCraftSelect, mPlaceFor, 0x250);
CHECK_OFFSETOF(ObjCraftSelect, mHasCraft, 0x274);
CHECK_SIZEOF(ObjCraftSelect, 0x278);

// The same for a call through its own part of the table: match.py wants the table in the struct itself.
struct CraftSelectFace;
struct CraftSelectFaceTable {
    const TypeInfo* mType;
    s32 mOffset;
    u8 x08_[0x4C];                  // as WObject's
    bool (*SetUp)(CraftSelectFace*, LevelObject* record);   // +0x54: CraftSelectInit
};
struct CraftSelectFace {
    u8 x00_[0x80];
    CraftSelectFaceTable* mTable;   // +0x80

    bool SetUp(LevelObject* record) { return mTable->SetUp(this, record); }
};
CHECK_OFFSETOF(CraftSelectFace, mTable, 0x80);

void SelectCraftSetGlow(ObjSelectCraft* craft);             // makes the glow of its class
CraftClass SelectCraftClass(const LevelObject* record);     // by its kind
const char* SelectCraftModel(CraftClass type);              // the one the wingmen have too; null for none
bool SelectCraftLoad(LevelObject* record);                  // false: nothing to wait for
WObject* SelectCraftNew();
void SelectCraftDestroy(ObjSelectCraft* craft);
bool SelectCraftInit(WObject* craft, LevelObject* record);
ObjCraftSelect* CraftSelectNew();
void CraftSelectDestroy(ObjCraftSelect* select);
bool CraftSelectLoad();                                     // the files of the player's class, as an object can be made from them
void CraftSelectUnload();
bool CraftSelectInit(ObjCraftSelect* select, LevelObject* record);

ObjSelectCraft* SelectCraftDelete(ObjSelectCraft* craft, s16 how);
void SelectCraftUpdate(ObjSelectCraft* craft);
void SelectCraftDraw(ObjSelectCraft* craft, s32 pass);
void SelectCraftSet(ObjSelectCraft* craft, CraftClass type);                            // becomes another one
void SelectCraftSetAt(ObjSelectCraft* craft, CraftClass type, LevelCraftPlace* place);  // and stands there; null: at home

ObjCraftSelect* CraftSelectDelete(ObjCraftSelect* select, s16 how);
void CraftSelectCarry(ObjCraftSelect* select);              // puts all parts where they belong on the carrier
void CraftSelectGetOffset(ObjCraftSelect* select, Mtx34* out, u32 number, const LevelObject* carrier);
void CraftSelectPutPart(ObjCraftSelect* select, const Mtx34* offset, u32 number, const Mtx34* carrier);
void CraftSelectUpdate(ObjCraftSelect* select);
void CraftSelectDraw(ObjCraftSelect* select, s32 pass);
bool CraftSelectFindPlace(ObjCraftSelect* select, Placement* out);      // for the player's craft; false: none fits
f32 CraftSelectFit(ObjCraftSelect* select, const LevelCraftPlace* place);   // 0 to 1
ObjSelectCraft* CraftSelectCraft(ObjCraftSelect* select);   // the one that waits here, may be null
bool CraftSelectFindSphere(ObjCraftSelect* select, ObjectSphere* out);
const ObjectSphere* CraftSelectGetSphere(ObjCraftSelect* select);
void CraftSelectSetSphere(ObjCraftSelect* select);
void CraftSelectStartView(ObjCraftSelect* select);          // watches the craft go to its place
void CraftSelectSetView(ObjCraftSelect* select, ObjectId id);   // looks at that object; kNoObject: from it, at the player
void CraftSelectTurnView(ObjCraftSelect* select);           // around the craft while it turns
void CraftSelectSetState(ObjCraftSelect* select, s32 state);
