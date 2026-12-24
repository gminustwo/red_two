#pragma once

#include "types.h"

// What is left of the developers' menu to change values while the game runs: the code that reads the controller. Nothing in
// the finished game makes items, chooses one or draws them.
struct TuneItem {
    enum Kind {
        kMenu = 0,
        kS8 = 2,
        kS16,
        kS32,
        kU8,
        kU16,
        kU32,
        kBit,
        kBool,
        kF32,
        kFunction
    };
    enum What {
        kRaise = 1,
        kLower = 2,
        kPress = 4
    };
    typedef bool (*Function)(TuneItem* item, s32 what, s32);

    u8 x00_[8];
    TuneItem* mParent;              // +0x08
    u8 x0c_[4];
    s32 mKind;                      // +0x10
    bool mFixed;                    // +0x14: can't be changed
    s32 mChanged;                   // +0x18: in which frame; the ones above it too
    u8 x1c_[0x20];
    bool mOpen;                     // +0x3C: for a menu
    u8 x40_[8];
    union {
        struct {
            s32 mMin;               // +0x48
            s32 mMax;
            s32 mStep;              // for one, a step goes from 0.1 to 19 times as far
        } mInt;
        struct {
            u32 mMin;
            u32 mMax;
            s32 mStep;
        } mUnsigned;
        struct {
            f32 mMin;
            f32 mMax;
            f32 mStep;
        } mFloat;
    };
    union {
        void* mValue;               // +0x54
        s8* mS8;
        s16* mS16;
        s32* mS32;
        u8* mU8;
        u16* mU16;
        u32* mU32;
        f32* mF32;
    };
    union {
        s32 mBit;                   // +0x58: its number
        Function mFunction;         // or null
    };
};
CHECK_OFFSETOF(TuneItem, mOpen, 0x3C);
CHECK_OFFSETOF(TuneItem, mInt, 0x48);
CHECK_OFFSETOF(TuneItem, mBit, 0x58);

bool TuneRaise(TuneItem* item, f32 steps);      // whether that changed it
bool TuneLower(TuneItem* item, f32 steps);
bool TuneStickDown(f32 dt);                     // these repeat while it is held
bool TuneStickUp(f32 dt);
f32 TuneStickLeft(f32 dt);                      // how many steps
f32 TuneStickRight(f32 dt);
void TuneMenuUpdate(f32 dt);
