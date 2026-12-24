#pragma once

#include "Game/AiMover.hpp"
#include "Game/AiMoving.hpp"
#include "Game/Craft.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// The player's two wingmen. They are objects like all others that fly by themselves, but what moves them is an
// AiWingmanMove (the game's name), and Wingmen knows both.

enum WingmanStates {                // AiWingmanMove::mState
    kWingmanAttacks,
    kWingmanTurnsAway,
    kWingmanSearches,               // its gun has no target
    kWingmanClimbs,
    kWingmanFollows,                // from here on: in formation
    kWingmanJoins,                  // put at its place at once
    kWingmanCovers                  // falls back behind the player
};

struct AiWingmanMove : AiGenericMove {
    enum Modes {                    // mMode
        kFormation = 1,
        kTurn,                      // rolls away before it attacks
        kAttack,
        kRetreat
    };

    Vec3 mFormation;                // +0xE4: its place, as the player's craft sees it
    u8 xf0_[0xC];
    ObjectId mFound;                // +0xFC: what it flies to while its gun has no target
    f32 mCoverX;                    // +0x100: what covering does to its place: x is multiplied, 0 is right behind the player
    f32 mCoverY;                    // +0x104: these are added
    f32 mCoverZ;
    u8 mState;                      // +0x10C: WingmanStates
    s32 mFullHealth;                // +0x110

    s32 GetState() const { return mState; }
    bool IsState(s32 state) const { return mState == state; }
    s32 GetMode() const { return mMode; }
    long GetNextMode() const { return mNextMode; }
};
CHECK_OFFSETOF(AiWingmanMove, mFormation, 0xE4);
CHECK_OFFSETOF(AiWingmanMove, mState, 0x10C);
CHECK_SIZEOF(AiWingmanMove, 0x114);

// The level object of an ObjCraftSelect.
struct LevelCraftSelect : LevelObject {
    enum { kKind = 10 };

    u32 mPlaces[5];                 // +0x80: numbers of the places where the player's old craft may go
    u32 mCarrier;                   // +0x94: number of the object it all moves with
    u32 mChangedScript;             // +0x98: distance to the script that runs as the player changes, 0 for none
    u32 mWingman;                   // +0x9C: number of the level object that makes a wingman with the same craft

    u32 GetPartner() const { return mScript; }      // the same place holds the number of a second one here
};
CHECK_OFFSETOF(LevelCraftSelect, mWingman, 0x9C);

struct Wingmen {
    enum { kMost = 2 };

    f32 mSearchWait;                // seconds until they look for what is behind the player
    f32 mStateTime;                 // +0x04: see mState
    f32 mVoiceWait;                 // +0x08: seconds until they complain again when the player hits them
    u8 mCount;                      // +0x0C
    u8 x0d_;
    u8 mCovers;                     // +0x0E: number of the one that covers the player
    u8 mWide;                       // +0x0F: 1: they stay far away, while the player changes to another craft
    bool mPaused;                   // +0x10: new ones begin like that
    bool mRetreat;                  // +0x11
    u8 mState;                      // +0x12: 1: in formation, 2: one covers the player, 0: neither for a while
    const ObjCraftSelect* mSelect;  // +0x14: where the player changes craft
    ObjectId mIds[kMost];           // +0x18
    ObjectId mBehind;               // +0x20: what is behind the player; they shoot at it
    const LevelObject* mStart;      // +0x24: "player_StartPosition"

    s32 GetWide() const { return mWide; }
};
CHECK_OFFSETOF(Wingmen, mSelect, 0x14);
CHECK_SIZEOF(Wingmen, 0x28);
extern Wingmen gWingmen;

// AiGenericMoveTable's functions
void WingmanMoveInit(AiWingmanMove* move, AiMovingObject* object, s32 xe0, u8 mode);
void WingmanMoveDelete(AiWingmanMove* move);
void WingmanMoveUpdate(AiWingmanMove* move, f32 dt);
void WingmanMoveSetMode(AiWingmanMove* move, u8 mode);
void WingmanMoveSetModeLater(AiWingmanMove* move, u8 mode, f32 seconds);        // not while it retreats
void WingmanMoveWobbleOff(AiWingmanMove* move, Placement* place);
void WingmanMoveWobbleOn(AiWingmanMove* move, Placement* place, f32* turn, f32* pitch);
f32 WingmanMoveX24(AiWingmanMove* move);
bool WingmanMovePause(AiWingmanMove* move, bool pause, bool leave);
void WingmanSetState(AiWingmanMove* move, s32 state);

// A frame of each mode, from the table of AiGenericMoveUpdate
void WingmanFormation(AiGenericMove* move);
void WingmanTurn(AiGenericMove* move);
void WingmanAttack(AiGenericMove* move);
void WingmanRetreat(AiGenericMove* move);

void WingmenOpen(s32 r3);                                   // for the level; the argument isn't used
void WingmenInit(Wingmen* wingmen);
void WingmenAdd(Wingmen* wingmen, AiFiringObject* object, AiGun* gun);      // nothing if there are two already
void WingmenRemove(Wingmen* wingmen, ObjectId id);
void WingmenFormUp(Wingmen* wingmen);                       // these three are the player's orders
void WingmenRetreat(Wingmen* wingmen);
void WingmenAttack(Wingmen* wingmen, s32 kind);             // the objects of this kind
void WingmenSetMode(Wingmen* wingmen, u8 mode);
void WingmenUpdate(Wingmen* wingmen);                       // each frame
void WingmenUpdateState(Wingmen* wingmen);
bool WingmenIsFollowed(Wingmen* wingmen);                   // whether something is behind the player
void WingmenEndWide(Wingmen* wingmen);                      // once the player has another craft
void WingmenStartWide(Wingmen* wingmen, const ObjCraftSelect* select);
void WingmenReplace(Wingmen* wingmen);                      // both by the kind that goes with the new craft
void WingmenReplaceOne(Wingmen* wingmen, u32 number, s32 which);     // by one made from this level object, at the same place
void WingmenSetPaused(Wingmen* wingmen, bool paused);
void WingmenAim(Wingmen* wingmen, const WObject* object, Placement* muzzle);    // a wingman's shot, at mBehind
void WingmenEndRetreat(Wingmen* wingmen);
bool WingmenHas(const Wingmen* wingmen, ObjectId id);
void WingmenHit(Wingmen* wingmen, const WObject* object, const HitInfo* hit);   // says something if it was the player
