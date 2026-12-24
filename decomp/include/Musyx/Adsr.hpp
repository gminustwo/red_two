#pragma once

#include "types.h"

// The envelope of a voice: how its volume rises, falls, stays and fades. Worked out once for every millisecond that is
// made, five in a turn.
struct Adsr {
    enum { kLinear, kDecibel };                                 // mMode
    enum { kStart, kAttack, kDecay, kSustain, kRelease };       // mState: what it does now

    u8 mMode;
    u8 mState;
    u32 mCount;                     // +0x04: steps left in this state
    s32 mVolume;                    // +0x08: 16.16
    s32 mIndex;                     // +0x0C: 16.16, in the table of decibels
    s32 mDelta;                     // +0x10: for each step
    u32 mAttackTime;
    u32 mDecayTime;
    u16 mSustainLevel;              // +0x1C
    u32 mReleaseTime;               // +0x20
    u16 x24_;
    u8 x26_;                        // the attack is made in decibels too
};
CHECK_OFFSETOF(Adsr, mSustainLevel, 0x1C);
CHECK_SIZEOF(Adsr, 0x28);

extern const u8 lbl_80062D04[0x400];                          // how many of 193 steps a volume, its upper 10 bits, is below the full one

u32 fn_8001B6AC(s32 time);
u32 fn_8001B974(Adsr* adsr);                                   // starts it; true: it is over at once
u32 fn_8001B99C(Adsr* adsr, u32 time);                         // release within so many steps
u32 fn_8001BAF0(Adsr* adsr);                                   // release
u32 fn_8001BB34(Adsr* adsr, u16* volume, u16* delta);          // the next step; true: it is over
u32 fn_8001BCD4(Adsr* adsr, u16* volume, u16* delta);          // 15 steps at once
