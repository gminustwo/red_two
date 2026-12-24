#pragma once

#include "Game/AiMover.hpp"
#include "Game/WObject.hpp"
#include "System/Runtime.hpp"
#include "types.h"

// What the AT-AT and the AT-ST have in common.

// The game keeps the function that moves a walker as a pointer to a member function; this is how its compiler makes one.
template <class T>
struct WalkerState {
    s32 mOffset;
    s32 mVirtual;               // -1 for a function that isn't
    void (*mUpdate)(T*);

    void Call(T* walker) {
#ifdef __MWERKS__
        typedef void (T::*Method)();
        (walker->**reinterpret_cast<Method*>(this))();
#else
        mUpdate(walker);
#endif
    }
};

// How often the player has hit a walker lately; many hits make one go on that waits.
struct WalkerHits {
    enum { kMany = 4 };

    f32 mLast;                  // when, in Game::mTime
    f32 mLeft;                  // +0x04: seconds until they are forgotten
    s32 mCount;                 // +0x08: only hits within 2 seconds of the one before
    bool mMany;                 // +0x0C
};
CHECK_SIZEOF(WalkerHits, 0x10);

// kEventWalk: the walker stops there until one of these has happened.
struct LevelEventWalk : LevelEvent {
    u32 mScript;                // +0x60: distance from here to the script it runs then, 0 for none
    f32 mSeconds;               // +0x64: 0 for no end
    s32 mUntilHits;             // +0x68: WalkerHits::mMany
    StateRef mUntilFlag;        // +0x6C: is set
    StateRef mUntilCounter;     // +0x70: has mUntilLeast at least
    s32 mUntilLeast;
    StateRef mFirst;            // +0x78: two counters that are compared
    s32 mTest;                  // +0x7C: ==, !=, >, >=, <, <=
    StateRef mSecond;           // +0x80
};
CHECK_SIZEOF(LevelEventWalk, 0x84);

// The level object of a walker.
struct LevelWalker {
    u8 x00_[4];
    u16 mNumber;                // +0x04
    u8 x06_[0x36];
    u32 mFlags;                 // +0x3C
    u8 x40_[4];
    s32 mFall;                  // +0x44: the number of the animation it fell with
    s32 mRuined;                // +0x48: the wreck was destroyed too
    const char* mModel;         // +0x4C
    u32 mFrameScript;           // +0x50: distance to a script that runs in every frame, 0 for none
};
CHECK_OFFSETOF(LevelWalker, mFlags, 0x3C);
CHECK_OFFSETOF(LevelWalker, mFrameScript, 0x50);
