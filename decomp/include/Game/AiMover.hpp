#pragma once

#include "Engine/Spline.hpp"
#include "Engine/Vec.hpp"
#include "Game/AreaTrigger.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// How objects move: along a path of the level (AiMover), in a flock, by themselves (Game/AiMoving.hpp) or falling. AiMove, in
// Game/WObject.hpp, is the part of the object that knows which; the game's name for it is AIMOVE.

struct LevelObject;

// A path in the level's data: class 3.
struct LevelPathEvent {
    f32 mLength;                // where on the path it happens
    u32 mWhat;                  // number of a level object, a LevelEvent
};
struct LevelPathNext {          // a path that may come after another
    StateRef mFlag;             // it must be set
    StateRef mCounter;
    s32 mTest;                  // +0x08: how the counter is compared: >=, >, ==, !=, <, <=
    s32 mValue;
    u32 mPath;                  // +0x10: number of the path, 0 or 0xFFFF for none
};
struct LevelPath {
    enum { kClass = 3, kMostNext = 4 };

    u8 x00_[0x10];
    Vec3 mPos;                  // +0x10: where the spline's origin is
    u32 mNumPoints;             // +0x1C
    u8 x20_[4];
    const f32* mLengths;        // +0x24: mNumPoints - 2 of them, then a pointer to the SplineSegments
    s32 mNumEvents;             // +0x28
    LevelPathEvent* mEvents;    // +0x2C: by length
    u8 x30_[0x14];
    StateRef mCounter;          // +0x44: these five are for its end
    s32 mAmount;                // +0x48: added to the counter
    StateRef mFlag;             // +0x4C
    s32 mFlagOp;                // +0x50: 0 clears, 1 sets, 2 toggles
    u32 mScript;                // +0x54: distance from here to the script, 0 for none
    s32 x58_;                   // no path comes after this one if it isn't 0
    LevelPathNext mNext[kMostNext];     // +0x5C
};

// What happens on the way: level objects without a place of their own but for the angles of kEventTurn.
enum LevelEventKinds {
    kEventState = 0x1A,
    kEventSpeed = 0x1B,
    kEventWalk = 0x1C,          // for the AT-ATs, AT-STs and AT-PTs
    kEventTurn = 0x1D
};
struct LevelEvent {
    u16 mKind;
    u8 mClass;                  // +0x02: 0, as LevelObject's
    u8 x03_[0x19];
    Vec3 mAngles;               // +0x1C: degrees
    u8 x28_[0x2C];
    StateRef mFlag;             // +0x54: only while this is set
    StateRef mCounter;          // +0x58: and this has mLeast at least
    s32 mLeast;
};
struct LevelEventState : LevelEvent {
    StateRef mChangeFlag;       // +0x60
    s32 mFlagOp;                // +0x64: as LevelPath's
    StateRef mAddTo;            // +0x68
    s32 mAmount;                // +0x6C
    volatile u32 mScript;       // +0x70: distance from here to the script, 0 for none; the game reads it twice
};
struct LevelEventChange : LevelEvent {
    union {
        f32 mSpeed;             // +0x60: kEventSpeed
        s32 mBack;              // kEventTurn: to the way the path goes; otherwise to the angles of the event
    };
    s32 x64_;                   // kEventSpeed: mSpeed is a factor. kEventTurn: it doesn't turn at all
    f32 mSeconds;               // +0x68: that it takes
    u32 mUntil;                 // +0x6C: or it is done by the time it comes to this event, 0 for none
};
CHECK_SIZEOF(LevelEventChange, 0x70);
CHECK_SIZEOF(LevelEvent, 0x60);
CHECK_SIZEOF(LevelEventState, 0x74);
CHECK_OFFSETOF(LevelPath, mNumEvents, 0x28);
CHECK_OFFSETOF(LevelPath, mCounter, 0x44);

// Parts of a level object.
struct LevelMovement {
    u32 mPath;                  // number of the path, 0 or 0xFFFF for none
    StateRef mFlag;             // +0x04: it waits for this flag
    u8 x08_[4];
    f32 x0c_;
    f32 x10_;
    f32 mStart;                 // +0x14: where on the path it begins, 0 to 1
    f32 mHeight;                // +0x18: over the ground, 0 for as the path has it
    f32 mBob;                   // +0x1C: up and down by as much
};
CHECK_SIZEOF(LevelMovement, 0x20);
struct LevelSpeed {
    f32 mTurn;                  // degrees a second: AiGenericMove's mMostTurn
    f32 mBank;                  // +0x04: degrees, its mMostBank
    f32 mSpeed;                 // +0x08
    f32 mLowSpeed;              // +0x0C
    f32 mHighSpeed;             // +0x10
    f32 mAcceleration;          // +0x14
};

struct AiMover {
    WObject* mObject;
    const LevelObject* mRecord;
    Spline mSpline;             // +0x08
    SplinePlace mAt;            // +0x14
    s32 x58_;
    const LevelPath* mPath;     // +0x5C
    const LevelPath* mNextPath; // +0x60: null for none
    f32 mSpeed;                 // +0x64
    f32 mLength;                // +0x68: how far along the path it is
    f32 mSpeedFrom;             // +0x6C: while the speed changes
    f32 mSpeedTo;               // +0x70
    f32 mSpeedPart;             // +0x74: 0 to 1, or the length where the change began
    f32 mSpeedRate;             // +0x78: for each second, or the length it takes
    u8 mSpeedByLength;          // +0x7C
    u8 mSpeedChanges;           // +0x7D
    u8 x7e_[2];
    u8 mTurns;                  // +0x80: it turns away from the path, or back
    u8 mTurnsBack;              // +0x81
    u8 mTurnBegins;             // +0x82
    u8 mTurnByLength;           // +0x83
    Vec4 mTurnFrom;             // +0x84
    Vec4 mTurnTo;               // +0x94
    f32 mTurnPart;              // +0xA4: as mSpeedPart
    f32 mTurnRate;              // +0xA8
    f32 mHeight;                // +0xAC: LevelMovement's
    f32 mBob;
    f32 mBobRate;               // +0xB4
    f32 mBobPart;               // +0xB8: of one time up and down
    f32 mBobFrom;               // +0xBC
    f32 mBobTo;                 // +0xC0
    u8 mFlag;                   // +0xC4: number of the flag it waits for, 0 for none; level flags have 0x80 added
    s32 mLaps;                  // +0xC8: ends of paths it came to
    s32 mEvent;                 // +0xCC: number of the next one
    f32 mEventLength;           // +0xD0
    u8 xd4_[4];
    f32 xd8_;
    f32 xdc_;
};
CHECK_OFFSETOF(AiMover, mPath, 0x5C);
CHECK_OFFSETOF(AiMover, mTurns, 0x80);
CHECK_OFFSETOF(AiMover, mFlag, 0xC4);
CHECK_SIZEOF(AiMover, 0xE0);

enum AiMoveModes {
    kMovePath,
    kMoveFlock,
    kMoveFree,                  // whatever AiGenericMove does
    kMoveForward,               // for as long as nothing else is said, a guess
    kMoveFall,
    kMoveNone
};

void AiMoveInit(AiMove* move, WObject* object, const LevelObject* record);
void AiMoveDestroy(AiMove* move);
void AiMoveUpdate(AiMove* move, f32 dt);

// Puts it on a path. start: 0 to 1; x0c and x10: LevelMovement's, not used here.
bool AiMoverSetPath(AiMover* mover, const LevelPath* path, f32 speed, f32 start, f32 x0c, f32 x10, f32 lean);
bool AiMoverWanted(const LevelObject* record);              // whether its level object names a path
bool AiMoverInit(AiMover* mover, WObject* object, const LevelObject* record);
void AiMoverUpdate(AiMover* mover, f32 dt);                 // deletes the object at the end of its last path

bool AiMoverNextPath(AiMover* mover);                       // which way it goes at the end of its path; false for nowhere
void AiMoverEvent(AiMover* mover, u32 number);              // it has come to a LevelEvent
// until: seconds, or the length along the path where it has that speed
void AiMoverSetSpeed(AiMover* mover, u8 byLength, f32 speed, f32 until);
// Puts it where the path is nearest to pos. out: that place, with the object's axes.
void AiMoverPlaceNear(AiMover* mover, const Vec3* pos, Placement* out);
void AiMoverWaitFor(AiMover* mover, s32 flag, f32 unused);  // stops it until the flag is set, unless it is
f32 AiMoverEventLength(const AiMover* mover, u32 number);   // where the event is on its path, -1 if it isn't
