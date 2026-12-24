#pragma once

#include "Musyx/Sound.hpp"
#include "Sdk/DVD.hpp"
#include "types.h"

typedef u8 VoiceFormat;
enum {
    kVoiceFormat0,                  // the game does nothing with the other two
    kVoiceAdpcm,
    kVoiceFormat2
};

// A line in "audio/voiceDir". The samples are in the big file next to it.
struct VoiceEntry {
    VoiceFormat mFormat;            // +0x00: the game has code for one only
    u8 x01_;
    u16 mRate;                      // +0x02: samples per second
    u32 mOffset;                    // +0x04: in the file
    u32 x08_;
    u32 mLength;                    // +0x0C: bytes
    u8 x10_[8];
    SoundAdpcm mAdpcm;              // +0x18
};
CHECK_OFFSETOF(VoiceEntry, mAdpcm, 0x18);
CHECK_SIZEOF(VoiceEntry, 0x38);

struct VoiceDir {
    enum { kNumLines = 3947 };

    u32 mCount;                     // of tables: 3 on the disc, one for each language at a guess
    VoiceEntry* mTables[3];         // +0x04: kNumLines each; offsets until VoiceDirLoaded. Only the first is used here
};
CHECK_SIZEOF(VoiceDir, 0x10);

// One of the two lines that can play at once; the callbacks change it behind the main loop's back. The buffer has two
// halves, read in turn from the disc.
struct VoiceStream {
    enum State { kFree, kTaken, kLoading, kPlaying };
    enum { kBufferSize = 0x6B40 };

    volatile u8 mState;             // +0x00: a State
    u32 mId;                        // +0x04
    u16 mVoice;                     // +0x08: index into the directory
    u8 mVolume;                     // +0x0A
    u8 mPan;                        // +0x0B
    s32 mCategory;                  // +0x0C
    DVDFileInfo mFile;              // +0x10
    bool mOpen;                     // +0x4C: mFile is
    u32 mSound;                     // +0x50: MusyX's stream
    volatile u32 mRead;             // +0x54: bytes read so far
    volatile u32 mLength;           // +0x58
    u8* mBuffer;                    // +0x5C
    u32 mBufferSize;                // +0x60
    u32 mSamples;                   // +0x64: that fit the buffer
    u8 mSecondHalf;                 // +0x68: 0 or 1, the half to be filled next
    bool mTail;                     // +0x69: a silent half is still to be played after the end
    bool mStopped;                  // +0x6A: by VoiceStreamStop
    bool mReading;                  // +0x6B: the disc is busy with it
    bool mFreeWhenRead;             // +0x6C
};
CHECK_OFFSETOF(VoiceStream, mSound, 0x50);
CHECK_SIZEOF(VoiceStream, 0x70);

struct VoiceRequest {
    u16 mVoice;
    u8 mPan;                        // +0x02
    s32 mCategory;                  // +0x04
};

// The lines still to be played.
struct VoiceQueue {
    enum { kSize = 16 };

    u8 mFirst;                      // the next line
    u8 mEnd;                        // +0x01: behind the last line
    u8 mNumBlocked;                 // +0x02
    s32 mBlocked[8];                // +0x04: categories that can't be queued; the size is a guess
    u32 mCurrent;                   // +0x24: the id of the line from the queue that plays, or -1
    VoiceRequest mRequests[kSize];  // +0x28
};
CHECK_OFFSETOF(VoiceQueue, mRequests, 0x28);

struct VoiceManager {
    enum { kNumStreams = 2 };

    VoiceStream mStreams[kNumStreams];
    u32 mNextId;                    // +0x0E0
    s32 mInterrupts;                // +0x0E4: whether they were on when the lock was taken
    u32 mLocks;                     // +0x0E8
};
CHECK_OFFSETOF(VoiceManager, mLocks, 0xE8);
CHECK_SIZEOF(VoiceManager, 0xEC);

extern VoiceManager gVoices;
extern VoiceQueue gVoiceQueue;
extern VoiceDir* gVoiceDir;

u32 VoicePlay(VoiceManager* voices, u16 voice, u8 volume, u8 pan, s32 category);
void VoiceStreamStop(VoiceManager* voices, VoiceStream* stream);
bool VoiceStreamsBusy(VoiceManager* voices);
void VoiceStreamFill(VoiceStream* stream);
u32 VoiceStreamPlayed(void* first, u32 firstLength, void* second, u32 secondLength, VoiceStream* stream);
void VoiceStreamRead(s32 result, DVDFileInfo* file);
void VoiceDirLoaded(VoiceDir* dir, u32 size);
void VoiceInit();
void VoiceUpdate();
u32 VoiceFind(const VoiceManager* voices, u32 id);
u32 VoiceStart(u16 voice, u8 pan, s32 category);
void VoiceStopAll();
void VoiceStopCategory(s32 category);
bool VoicePlaying();
bool VoicePlayingCategory(s32 category);
void VoiceShutdown();
void VoiceBlockCategories(const s32* categories, u32 count);
bool VoiceEnqueue(u16 voice, u8 pan, s32 category);
void VoiceUnqueueCategory(s32 category);
void VoiceClearQueue();
bool VoiceQueueEmpty();
bool VoiceQueuedCategory(s32 category);
