#pragma once

#include "Engine/Placement.hpp"
#include "Game/Listener.hpp"
#include "Game/Sounds.hpp"
#include "types.h"

// The sounds that play once at a place: at most 48. A new one takes the place of an old one that matters less.

struct PooledSound {
    enum { kMoves = 1 };

    PooledSound* mNext;
    PooledSound* mPrev;
    SoundEmitter mEmitter;          // +0x08
    u8 mFlags;                      // +0x58; the rest is only for kMoves
    u8 mVolume;                     // +0x59
    Vec3 mPos;                      // +0x5C
    Vec3 mDir;                      // +0x68
    f32 mSpeed;                     // +0x74
};
CHECK_SIZEOF(PooledSound, 0x78);

struct SoundPool {
    enum { kMost = 48, kNumPriorities = 3 };

    PooledSound mItems[kMost];
    PooledSound* mFirst[kNumPriorities];    // +0x1680: the newest of each priority; 2 matters most
    PooledSound* mLast[kNumPriorities];     // +0x168C
    PooledSound* mFree;                     // +0x1698
};
CHECK_OFFSETOF(SoundPool, mFree, 0x1698);
CHECK_SIZEOF(SoundPool, 0x169C);

extern SoundPool gSoundPool;

void SoundPoolReset(SoundPool* pool);
void SoundPoolStop(SoundPool* pool);
void SoundPoolMove(SoundPool* pool);
void SoundPoolRelease(SoundPool* pool, PooledSound* sound, s32 priority);
PooledSound* SoundPoolTake(SoundPool* pool, s32 priority);      // null if all others matter more

void fn_7FD4EA9C(u32 number, const Placement* place, bool noDelay, u8 flags, u32 priority);     // plays it there
void SoundPoolInit();
void SoundPoolUpdate();
void SoundPoolStopAll();
// One of several sounds by the distance to the listener; the last one is for all that is farther.
u32 fn_7FD4ED5C(const Placement* place, u32 count, const u32* numbers, const f32* distances);
