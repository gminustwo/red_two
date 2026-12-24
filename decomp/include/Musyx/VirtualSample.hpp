#pragma once

#include "Musyx/Sound.hpp"

// Samples too long for the sound memory: each plays round and round in a buffer that the game fills as it goes.

struct VirtualBuffer {
    enum { kFree, kPlays, kEnds };

    u8 mState;
    u8 mBuffer;                     // of the hardware part
    u8 mFormat;                     // SampleInfo::mFormat
    u8 mVoice;
    u32 mLast;                      // +0x04: samples: the game was asked for what lies before this
    s32 mLeft;                      // +0x08: when it ends: good samples that are left,
    u32 mLastEnd;                   // counted from here
    VirtualSampleInfo mInfo;        // +0x10
};
CHECK_OFFSETOF(VirtualBuffer, mInfo, 0x10);
CHECK_SIZEOF(VirtualBuffer, 0x24);

struct VirtualSamples {
    enum { kMost = 64, kNone = 0xFF };

    u8 mCount;
    u32 mSamples;                   // +0x004: in each buffer
    VirtualBuffer mBuffers[kMost];
    u8 mOfVoice[kMost];             // +0x908: each voice's buffer
    u16 mNextInstance;              // +0x948
    VirtualSampleCallback mCallback;
};
CHECK_OFFSETOF(VirtualSamples, mOfVoice, 0x908);
CHECK_SIZEOF(VirtualSamples, 0x950);

extern VirtualSamples gVirtualSamples;

void VirtualSamplesInit();
u32 VirtualSampleStart(u8 voice);                               // instance << 8 | voice, or -1
void VirtualSampleStop(u32 sample);                             // what that returned
void VirtualBufferUpdate(VirtualBuffer* buffer, u32 at);         // at: the sample that plays now
void VirtualSamplesUpdate();
void VirtualBufferCopied(u32 buffer);
