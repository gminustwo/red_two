#pragma once

#include "types.h"

// The larger of the two reverbs for an auxiliary bus. Each channel goes through three combs side by side and three
// all-pass filters, the last of them behind a low-pass.

struct ReverbDelay {
    s32 mIn;                    // offsets into the line, in bytes
    s32 mOut;
    s32 mBytes;                 // where both start over
    f32* mLine;
    f32 mLast;                  // +0x10: what came out last
};
CHECK_SIZEOF(ReverbDelay, 0x14);

struct ReverbHi {
    ReverbDelay mAllPass[3][3]; // the first index is the channel: left, right, surround
    ReverbDelay mComb[3][3];    // +0xB4
    f32 mAllPassGain;           // +0x168
    f32 mCombGain[3][3];
    f32 mLowPass[3];            // +0x190: what came out last
    f32 mLevel;                 // +0x19C
    f32 mDamping;               // +0x1A0
    s32 mPreDelaySize;          // +0x1A4: in samples, 0 for none
    f32 mCrosstalk;             // +0x1A8: between left and right, 0 to 1
    f32* mPreDelayLine[3];
    f32* mPreDelayAt[3];        // +0x1B8
};
CHECK_OFFSETOF(ReverbHi, mAllPassGain, 0x168);
CHECK_SIZEOF(ReverbHi, 0x1C4);

void ReverbHiCrosstalk(s32* left, s32* right, f32 other, f32 own);
void ReverbHiChannel(s32* samples, ReverbHi* reverb, s32 channel);
void ReverbHiProcess(s32* left, s32* right, s32* surround, ReverbHi* reverb);       // 160 samples each, in place
// Makes its lines. time: seconds for 60 dB, 0.01 to 10; preDelay: seconds, up to 0.1; the others 0 to 1. false: out of range
bool ReverbHiCreate(ReverbHi* reverb, f32 coloration, f32 time, f32 mix, f32 damping, f32 preDelay, f32 crosstalk);
