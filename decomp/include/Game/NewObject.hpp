#pragma once

#include "Game/ObjectRegistry.hpp"

// The objects as their constructors see them; reinterpret_cast gives the struct that everything else uses. The game's
// compiler sets the tables by itself where the class has virtual functions, clang's would point into its own.
// A file whose copy of the game calls WObject's constructor defines CALLED for clang before it includes this.

#ifndef CALLED
#define CALLED
#endif

#ifdef __MWERKS__
#define TABLE(name) virtual ~name();
#define SET_TABLE(table)
struct NewFront {
    u8 x00_[0x80];
};
#else
#define TABLE(name)
#define SET_TABLE(table) mTable = table
struct NewFront {
    u8 x00_[0x80];
    const u32* mTable;
};
#endif

extern const u32 lbl_7FDBC4B0[];        // WObject's table

struct NewObject : NewFront {
    TABLE(NewObject)
    u8 x84_[0x5C];

    CALLED NewObject() {
        SET_TABLE(lbl_7FDBC4B0);
        WObjectInit(reinterpret_cast<WObject*>(this));
    }
    static void* operator new(unsigned long size)              // only declared, as in Craft
#ifdef __MWERKS__
        ;
#else
        noexcept { return WObjectNew(size); }
#endif
};
CHECK_SIZEOF(NewObject, sizeof(WObject));

// And as their destructors do, after the last table that is still written.
struct ObjectFront {
    u8 x00_[0x80];
    const u32* mTable;
};
