#pragma once

#include "Musyx/Sound.hpp"
#include "Sdk/DVD.hpp"
#include "types.h"

// Sounds too long for the sound memory (MusyX's virtual samples): they come from the disc while they play, in halves.
struct SampleStream {
    enum { kMost = 6, kHalfBytes = 0x4780, kHalfSamples = 0x7D20 };     // 8 bytes for 14 samples
    enum { kFree, kPlays, kOver };          // kOver: MusyX still has it

    u8 mState;
    u16 mInstance;                  // +0x02: MusyX's number for it
    u8* mBuffer;                    // +0x04: both halves
    DVDFileInfo mFile;              // +0x08: its mUserData is mInstance
    u32 mOffset;                    // +0x44: in the file
    volatile u32 mLength;           // +0x48
    volatile u32 mRead;             // +0x4C: what was asked for so far
    u8 mHalf;                       // +0x50: the one that is read next, 0 or 1
    bool mReading;                  // +0x51
    bool mCopied;                   // +0x52: MusyX has got samples that it hasn't given back
    bool mFirst;                    // +0x53: nothing was read since the first half
    volatile bool mEnded;           // +0x54
};
CHECK_OFFSETOF(SampleStream, mOffset, 0x44);
CHECK_SIZEOF(SampleStream, 0x58);

extern SampleStream gSampleStreams[SampleStream::kMost];

void SampleStreamRead(s32 result, DVDFileInfo* file);
u32 SampleStreamCallback(u8 reason, const VirtualSampleInfo* info);
bool SampleStreamInit();
