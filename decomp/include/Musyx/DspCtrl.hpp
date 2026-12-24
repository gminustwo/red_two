#pragma once

#include "Musyx/Adsr.hpp"
#include "types.h"

// The lists of commands for the sound processor: one for every 5 milliseconds, made from the voices and the studios.

// The sound processor's own description of a voice, in halfwords (AX's parameter block).
struct DspMix {                     // a volume and what is added to it for each sample
    u16 mVolume;
    u16 mDelta;
};

struct DspVoiceBlock {
    enum { kMixAuxA = 1, kMixAuxB = 2, kMixSurround = 4, kMixRamps = 8, kMixAuxBOnly2 = 0x10 };     // mMixer

    u16 mNext[2];                   // address of the next one, high and low half
    u16 mSelf[2];
    u16 mSrcType;                   // +0x08: 2: play at 32000 Hz as it is
    u16 mSrcCoef;
    u16 mMixer;                     // +0x0C: kMix*, which buses count
    u16 mState;                     // +0x0E: 1: runs
    u16 mType;                      // +0x10: 1: a stream
    DspMix mLeft;                   // +0x12
    DspMix mRight;
    DspMix mAuxALeft;               // +0x1A
    DspMix mAuxARight;
    DspMix mAuxBLeft;               // +0x22
    DspMix mAuxBRight;
    DspMix mAuxBSurround;           // +0x2A
    DspMix mSurround;
    DspMix mAuxASurround;           // +0x32
    u16 mItdOn;                     // +0x36: a difference in time between the ears
    u16 mItdBuffer[2];
    u16 mItdShiftLeft;              // +0x3C
    u16 mItdShiftRight;
    u16 mItdTargetLeft;             // +0x40
    u16 mItdTargetRight;
    u16 mUpdates[5];                // +0x44: how many changes there are at each of the five milliseconds
    u16 mUpdateData[2];             // +0x4E
    s16 mLastLeft;                  // +0x52: what the voice played last, for each bus
    s16 mLastAuxALeft;
    s16 mLastAuxBLeft;
    s16 mLastRight;                 // +0x58
    s16 mLastAuxARight;
    s16 mLastAuxBRight;
    s16 mLastSurround;              // +0x5E
    s16 mLastAuxASurround;
    s16 mLastAuxBSurround;
    u16 mVolume;                    // +0x64: the envelope's
    u16 mVolumeDelta;
    u16 x68_[3];
    u16 mLoops;                     // +0x6E
    u16 mFormat;                    // +0x70: 0: ADPCM, 0xA: 16 bits, 0x19: 8 bits
    u16 mLoopStart[2];              // +0x72
    u16 mEnd[2];                    // +0x76
    u16 mNow[2];                    // +0x7A
    u16 mCoefs[8][2];               // +0x7E
    u16 mGain;                      // +0x9E
    u16 mPredScale;                 // +0xA0
    u16 mHistory1;
    u16 mHistory2;                  // +0xA4
    u16 mRatio[2];                  // +0xA6: 16.16
    u16 mFraction;                  // +0xAA
    u16 mLastSamples[4];
    u16 mLoopPredScale;             // +0xB4
    u16 mLoopHistory1;
    u16 mLoopHistory2;              // +0xB8
    u16 mStreamLoops;               // +0xBA
};
CHECK_OFFSETOF(DspVoiceBlock, mItdOn, 0x36);
CHECK_OFFSETOF(DspVoiceBlock, mUpdates, 0x44);
CHECK_OFFSETOF(DspVoiceBlock, mVolume, 0x64);
CHECK_OFFSETOF(DspVoiceBlock, mCoefs, 0x7E);
CHECK_OFFSETOF(DspVoiceBlock, mRatio, 0xA6);
CHECK_SIZEOF(DspVoiceBlock, 0xBC);

struct DspStudio;

// What comes before a sample that is packed as ADPCM: 14 samples in 16 nibbles
struct AdpcmLoopPoint {
    u16 mHistory2;
    u16 mHistory1;
    u8 mPredScale;
};
CHECK_SIZEOF(AdpcmLoopPoint, 6);

struct AdpcmInfo {
    u16 x00_;
    u8 mPredScale;                  // +0x02
    u8 mLoopPredScale;
    u16 mLoopHistory2;              // +0x04
    u16 mLoopHistory1;
    u16 mCoefs[8][2];               // +0x08
    AdpcmLoopPoint mPoints[1];      // +0x28: at the start of each 14 samples
};
CHECK_OFFSETOF(AdpcmInfo, mPoints, 0x28);

struct SampleInfo {
    enum { kAdpcm, kAdpcmPoints, kPcm16, kPcm8, kAdpcmStream, kAdpcmVirtual };

    u32 mInfo;
    u32 mAddress;                   // +0x04: in the sound memory
    AdpcmInfo* mAdpcm;
    u32 mOffset;                    // +0x0C: the sample it starts with
    u32 mLength;
    u32 mLoop;                      // +0x14
    u32 mLoopLength;
    u8 mFormat;                     // +0x1C
};
CHECK_SIZEOF(SampleInfo, 0x20);

struct DspVoice {
    enum { kFree, kStarting, kRuns };                           // mState
    // mChanged
    enum {
        kVolumes = 1,
        kAuxAVolumes = 2,
        kAuxBVolumes = 4,
        kPitch = 8,
        kEnvelope = 0x10,
        kBreak = 0x20,
        kKeyOff = 0x40,
        kSrcCoef = 0x80,
        kSrcType = 0x100,
        kItdShifts = 0x200
    };

    DspVoiceBlock* mBlock;
    u16* mUpdates;                  // +0x04: numbers of halfwords of the block and their new values
    void* mItdBuffer;
    DspVoice* mNext;                // +0x0C: in the studio's list
    DspVoice* mPrev;
    DspVoice* mNextLeft;            // +0x14: voices that were moved to another studio
    u32 mMessageArg;
    u32 mPriority;                  // +0x1C
    u32 mAddress;                   // +0x20: what plays now, in the sound memory
    u32 mChanged[5];                // +0x24: at each of the five milliseconds
    u32 mPitch[5];                  // +0x38
    u16 mVolumeLeft;                // +0x4C
    u16 mVolumeRight;
    u16 mVolumeSurround;
    u16 mAuxALeft;                  // +0x52
    u16 mAuxARight;
    u16 mAuxASurround;
    u16 mAuxBLeft;                  // +0x58
    u16 mAuxBRight;
    u16 mAuxBSurround;
    u16 mLastLeft;                  // +0x5E: what the sound processor has reached of these
    u16 mLastRight;
    u16 mLastSurround;
    u16 mLastAuxALeft;              // +0x64
    u16 mLastAuxARight;
    u16 mLastAuxASurround;
    u16 mLastAuxBLeft;              // +0x6A
    u16 mLastAuxBRight;
    u16 mLastAuxBSurround;
    u16 mSample;                    // +0x70
    SampleInfo mInfo;               // +0x74
    u32 mStreamAddress;             // +0x94: of the buffer that a virtual sample plays from
    u32 mStreamLength;
    u8 mInStream;                   // +0x9C
    u8 x9d_[3];
    u8 mStreamPredScale;            // +0xA0
    Adsr mAdsr;                     // +0xA4
    u16 mSrcType;                   // +0xCC
    u16 mSrcCoef;
    u16 mItdLeft;                   // +0xD0
    u16 mItdRight;
    u8 mStart;                      // +0xD4: the millisecond that it starts at
    u32 mPosition;                  // +0xD8: samples, and the part of one
    u32 mPositionLow;
    u32 mPlayPitch;                 // +0xE0
    u8 mSetPitch;                   // +0xE4: the millisecond of the last change, 0xFF: none
    u8 mSetVolumes;
    u8 mSetAuxA;
    u8 mSetAuxB;
    u32 mVirtual;                   // +0xE8: the number of the virtual sample, or -1
    u8 mState;                      // +0xEC
    u8 mBreaks;
    u8 mStudio;                     // +0xEE
    u32 mFlags;                     // +0xF0: 0x80000000: mItd* count
};
CHECK_OFFSETOF(DspVoice, mPitch, 0x38);
CHECK_OFFSETOF(DspVoice, mLastLeft, 0x5E);
CHECK_OFFSETOF(DspVoice, mInfo, 0x74);
CHECK_OFFSETOF(DspVoice, mAdsr, 0xA4);
CHECK_OFFSETOF(DspVoice, mPosition, 0xD8);
CHECK_OFFSETOF(DspVoice, mVirtual, 0xE8);
CHECK_SIZEOF(DspVoice, 0xF4);

// One studio's output goes into another.
struct DspStudioInput {
    u8 mVolume;                     // 0 to 0x7F
    u8 mVolumeA;
    u8 mVolumeB;
    u8 mStudio;
};
CHECK_SIZEOF(DspStudioInput, 4);

struct DspStudioFeed {
    u8 mStudio;
    u16 mVolume;                    // +0x02
    u16 mVolumeA;
    u16 mVolumeB;
    DspStudioInput* mInput;         // +0x08
};
CHECK_SIZEOF(DspStudioFeed, 0xC);

typedef void (*DspAuxCallback)(u8 reason, s32** buffers, void* user);

struct DspSum {
    s32 mLeft;
    s32 mRight;
    s32 mSurround;
};
CHECK_SIZEOF(DspSum, 0xC);

// A mixer with an output and two effects.
struct DspStudio {
    enum { kMostFeeds = 7 };

    u16* mRamps;                    // a value and its step for each of 9 buses, 6 bytes each: the sums that follow
    DspSum mCut;                    // +0x04: where voices that were cut off had been: fades within 5 ms or slower
    DspSum mCutA;
    DspSum mCutB;                   // +0x1C
    s32* mMain[2];                  // +0x28: 5 ms of samples each
    s32* mAuxA[3];                  // +0x30
    s32* mAuxB[3];                  // +0x3C
    DspVoice* mVoices;              // +0x48
    DspVoice* mLeft;                // +0x4C: voices that were moved elsewhere
    u8 mActive;                     // +0x50
    u8 mIsMaster;                   // its output is heard
    u8 mFeedCount;
    s32 mType;                      // +0x54: 0: with a second effect
    DspStudioFeed mFeeds[kMostFeeds];
    DspAuxCallback mCallbackA;      // +0xAC
    DspAuxCallback mCallbackB;
    void* mUserA;                   // +0xB4
    void* mUserB;
};
CHECK_OFFSETOF(DspStudio, mVoices, 0x48);
CHECK_OFFSETOF(DspStudio, mFeeds, 0x58);
CHECK_SIZEOF(DspStudio, 0xBC);

enum { kMostStudios = 8, kMostDspVoices = 64 };
enum {
    kBusSamples = 160,                                          // 5 milliseconds
    kBusBytes = kBusSamples * 4,
    kBusesSamples = 3 * kBusSamples,                            // left, right and surround
    kBusesBytes = kBusesSamples * 4
};

enum { kDspVoiceOver, kDspVoiceStolen, kDspVirtualStart, kDspVirtualEnd };      // reasons
typedef u32 (*DspMessageCallback)(u32 reason, u32 arg);

extern DspStudio gDspStudios[kMostStudios];
extern u32 gDspZeros;                                           // zeros in the sound memory
extern u8* gDspItdBuffers;
extern DspVoice* gDspVoices;                                    // [gDspVoiceCount]
extern DspMessageCallback gDspMessageCallback;
extern u16* gDspList;                                           // the commands
extern u16 gDspListFirstSize;                                   // of their first part
extern u32 gDspSurroundOn;
extern u8 gDspStudioCount;
extern u8 gDspVoiceCount;
extern u8 gDspFrame;                                            // 0 to 2: which part of the effects' buffers
extern u8 gDspAuxFrame;                                         // 0 or 1

u32 DspInit(u8 voices, u8 studios, u32 defaultType);           // false: no memory
void DspClearSurroundHistory();
void DspStudioActivate(u8 studio, u32 master, s32 type);
void DspStudioDeactivate(u8 studio);
void salBuildCommandList(s16* out, u32 delay);
u32 DspMessage(DspVoice* voice, u32 reason);
void DspVoiceActivate(DspVoice* voice, u8 studio);
void DspVoiceDeactivate(DspVoice* voice);
void DspVoiceMove(DspVoice* voice, u8 studio);
u32 DspStudioAddInput(DspStudio* studio, DspStudioInput* input);
u32 DspStudioRemoveInput(DspStudio* studio, DspStudioInput* input);
void DspRunAuxCallbacks();
