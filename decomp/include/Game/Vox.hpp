#pragma once

#include "System/Random.hpp"
#include "types.h"

// The player's own comments ("PLAYERvox" in the game's type information): Luke, Wedge, Vader or R2 says something when
// the craft was hit, an enemy went down and so on. Voice.hpp plays the lines.

// A list that grows; System has none of its own (Engine/Physics.hpp has another copy of the same).
template <class T>
struct VoxArray {
    T* mData;
    u32 mCount;
    u32 mCapacity;
    u32 mGrow;              // +0x0C: by how many

#ifdef __MWERKS__
    // The game's compiler constructs and destroys arrays with functions of its own: for the others src/Game/Vox.cpp calls
    // those by hand.
    VoxArray();
    VoxArray(u32 capacity);
    ~VoxArray();
#endif
    u32 Count() const { return mCount; }
    void Clear() { mCount = 0; }
    bool IsFull() const { return mCount == mCapacity; }
    bool IsEmpty() const { return mCount == 0; }
    T& At(u32 i) { return mData[i]; }
};

struct VoxLine {
    enum {
        kPlayed = 1,
        kOnce = 2,          // not again in this mission
        kUrgent = 4         // stops the other voices
    };

    u16 mFlags;
    u16 mKind;
    u32 mVoice;             // +0x04: number of the voice line
    f32 mSince;             // +0x08: seconds since the last one of its kind
    f32 mMinWait;           // +0x0C
    f32 mChance;            // +0x10: 0 to 1

    VoxLine() {}
    void Tick(f32 dt) { mSince += dt; }
    bool IsDue() const {
        if ((!(mFlags & kOnce) || !(mFlags & kPlayed)) && mMinWait <= mSince && RandomFloat() <= mChance) return true;
        return false;
    }
};
CHECK_SIZEOF(VoxLine, 0x14);

typedef VoxArray<VoxLine> VoxLines;
typedef VoxArray<s32> VoxRequests;

struct Vox;
struct VoxTable {
    u8 x00_[8];
    void (*Delete)(Vox*, s32 how);      // +0x08: the destructor; how > 0 frees the memory too
    u32 (*AddLines)(Vox*);              // +0x0C: returns their number
};

struct Vox {
    enum { kNumKinds = 5, kUrgentKind = 4 };

    VoxTable* mTable;
    VoxLines mLines[kNumKinds];         // +0x04
    VoxRequests mRequests;              // +0x54: kinds asked for in this frame; the highest one is played
    f32 mSince;                         // +0x64: seconds since the last line

    Vox();
    ~Vox();
    void Delete(s32 how) { mTable->Delete(this, how); }
    u32 AddLines() { return mTable->AddLines(this); }
};
CHECK_OFFSETOF(Vox, mRequests, 0x54);
CHECK_SIZEOF(Vox, 0x68);

struct VoxLuke : Vox {
    VoxLuke();
};
struct VoxWedge : Vox {
    VoxWedge();
};
struct VoxVader : Vox {
    VoxVader();
};
struct VoxR2 : Vox {
    VoxR2();
};

VoxRequests* VoxRequestsDtor(VoxRequests* requests, s16 how);
VoxLines* VoxLinesDtor(VoxLines* lines, s16 how);
VoxLines* VoxLinesCtor(VoxLines* lines);
VoxRequests* VoxRequestsCtor(VoxRequests* requests, u32 capacity);
void VoxLinesReserve(VoxLines* lines, u32 capacity, bool keep);
void VoxRequestsReserve(VoxRequests* requests, u32 capacity, bool keep);

Vox* VoxDtor(Vox* vox, s16 how);
Vox* VoxLukeDtor(Vox* vox, s16 how);
Vox* VoxWedgeDtor(Vox* vox, s16 how);
Vox* VoxVaderDtor(Vox* vox, s16 how);
Vox* VoxR2Dtor(Vox* vox, s16 how);
u32 VoxAddLines(Vox* vox);
u32 VoxLukeAddLines(Vox* vox);
u32 VoxWedgeAddLines(Vox* vox);
u32 VoxVaderAddLines(Vox* vox);
u32 VoxR2AddLines(Vox* vox);

void VoxInit(Vox* vox);
void VoxClear(Vox* vox);
void VoxReset(Vox* vox);                        // for a new mission
void VoxUpdate(Vox* vox, f32 dt);
void VoxRequest(Vox* vox, s32 kind);
void VoxPlay(Vox* vox, VoxLine* line);
void VoxPlayKind(Vox* vox, u32 kind);           // a line of that kind, if one is due
