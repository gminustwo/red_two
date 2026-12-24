#include "Musyx/DspCtrl.hpp"

#include "Musyx/Hardware.hpp"
#include "Sdk/OS.hpp"

#define HIGH(address) (u32(address) >> 16)
#define LOW(address) (u32(address))

enum {
    kListBytes = 0x800,
    kPartBytes = 0x180,                                         // what the sound processor loads at a time
    kItdBytes = 0x40,
    kUpdateBytes = 0x80,
    kRampBytes = 9 * 6,
    kStudioBytes = 8 * kBusesBytes,
    kHistoryBytes = 0x100
};

enum {
    kCmdStudio,                     // the ramps
    kCmdAddStudio,                  // mixes in the output of another studio
    kCmdVoices,                     // the first voice's block
    kCmdProcess,
    kCmdAuxA,                       // the buffer for the effect, and the one that it is done with
    kCmdAuxB,
    kCmdStoreMain,
    kCmdOutput = 9,                 // adds a studio to what is heard
    kCmdNextPart = 0xD,             // the address of the next part, and its size
    kCmdMix,
    kCmdEnd,
    kCmdAuxBOnly2,
    kCmdClear
};

// Cycles for each way to mix, and for the ways to change the pitch: rows for up to 1, up to 2, more.
const u16 kDspMixCycles[32] = {
    0x5BE, 0xB7C, 0xB7C, 0x113A, 0x8B6, 0x116C, 0x116C, 0x1A22, 0x9A6, 0x134C, 0x134C, 0x1CF2, 0xE97, 0x1D2E, 0x1D2E, 0x2BC5,
    0xB7C, 0xD3A, 0xB7C, 0xD3A, 0xB7C, 0xD3A, 0xB7C, 0xD3A, 0x134C, 0x1637, 0x134C, 0x1637, 0x134C, 0x1637, 0x134C, 0x1637,
};
u16 gDspPitchCycles[3][3] = {{0xBAE, 0xBAE, 0x45B}, {0xCE4, 0xCE4, 0x45B}, {0xE74, 0xE74, 0x45B}};
// The bits of a ramp's millisecond: which halfwords of the block they are.
const u16 kDspDeltas[9] = {0xA, 0xC, 0x18, 0xE, 0x10, 0x1A, 0x12, 0x14, 0x16};

DspStudio gDspStudios[kMostStudios];
DspVoice* gDspSortedVoices[kMostDspVoices];       // of one studio, the most important ones last

u32 gDspZeros;
u16* gDspListPart;
u16* gDspListPartStart;
u16 gDspListPartSize;
u16* gDspListStart;
u16* gDspListEnd;
u16* gDspListAt;
u16 gDspListFirstSize;
u16* gDspList;
void* gDspSurroundHistory;
s32* gDspSurroundBuffer;
u8* gDspItdBuffers;
DspVoice* gDspVoices;

u32 DspInit(u8 voices, u8 studios, u32 defaultType) {
    u32 i;
    u32 ms;
    u32 itd;
    gDspVoiceCount = voices;
    gDspStudioCount = studios;
    gDspZeros = fn_80026618();
    if ((gDspList = static_cast<u16*>(fn_80026E50(kListBytes))) != nullptr) {
        if ((gDspSurroundBuffer = static_cast<s32*>(fn_80026E50(kBusBytes))) != nullptr) {
            fn_80005298(gDspSurroundBuffer, 0, kBusBytes);
            DCFlushRange(gDspSurroundBuffer, kBusBytes);
            if ((gDspVoices = static_cast<DspVoice*>(fn_80026E50(gDspVoiceCount * sizeof(DspVoice)))) != nullptr) {
                if ((gDspItdBuffers = static_cast<u8*>(fn_80026E50(gDspVoiceCount * kItdBytes))) != nullptr) {
                    DCInvalidateRange(u32(gDspItdBuffers), gDspVoiceCount * kItdBytes);
                    itd = u32(gDspItdBuffers);
                    for (i = 0; i < gDspVoiceCount; i++) {
                        gDspVoices[i].mState = DspVoice::kFree;
                        gDspVoices[i].mBreaks = 0;
                        gDspVoices[i].mSetPitch = 0xFF;
                        gDspVoices[i].mSetVolumes = 0xFF;
                        gDspVoices[i].mSetAuxA = 0xFF;
                        gDspVoices[i].mSetAuxB = 0xFF;
                        gDspVoices[i].mBlock = static_cast<DspVoiceBlock*>(fn_80026E50(sizeof(DspVoiceBlock)));
                        fn_80005298(gDspVoices[i].mBlock, 0, sizeof(DspVoiceBlock));
                        gDspVoices[i].mUpdates = static_cast<u16*>(fn_80026E50(kUpdateBytes));
                        gDspVoices[i].mBlock->mSelf[0] = HIGH(gDspVoices[i].mBlock);
                        gDspVoices[i].mBlock->mSelf[1] = LOW(gDspVoices[i].mBlock);
                        gDspVoices[i].mBlock->mUpdateData[0] = HIGH(gDspVoices[i].mUpdates);
                        gDspVoices[i].mBlock->mUpdateData[1] = LOW(gDspVoices[i].mUpdates);
                        gDspVoices[i].mBlock->mItdBuffer[0] = HIGH(itd);
                        gDspVoices[i].mBlock->mItdBuffer[1] = LOW(itd);
                        gDspVoices[i].mItdBuffer = reinterpret_cast<void*>(itd);
                        itd += kItdBytes;
                        gDspVoices[i].mVirtual = 0xFFFFFFFF;
                        DCStoreRangeNoSync(gDspVoices[i].mBlock, sizeof(DspVoiceBlock));
                        for (ms = 0; ms < 5; ms++) gDspVoices[i].mChanged[ms] = 0;
                    }
                    for (i = 0; i < gDspStudioCount; i++) {
                        gDspStudios[i].mActive = 0;
                        if ((gDspStudios[i].mRamps = static_cast<u16*>(fn_80026E50(kRampBytes))) == nullptr) return 0;
                        if ((gDspStudios[i].mMain[0] = static_cast<s32*>(fn_80026E50(kStudioBytes))) == nullptr)
                            return 0;
                        fn_80005298(gDspStudios[i].mMain[0], 0, kStudioBytes);
                        DCFlushRangeNoSync(gDspStudios[i].mMain[0], kStudioBytes);
                        gDspStudios[i].mMain[1] = gDspStudios[i].mMain[0] + kBusesSamples;
                        gDspStudios[i].mAuxA[0] = gDspStudios[i].mMain[1] + kBusesSamples;
                        gDspStudios[i].mAuxA[1] = gDspStudios[i].mAuxA[0] + kBusesSamples;
                        gDspStudios[i].mAuxA[2] = gDspStudios[i].mAuxA[1] + kBusesSamples;
                        gDspStudios[i].mAuxB[0] = gDspStudios[i].mAuxA[2] + kBusesSamples;
                        gDspStudios[i].mAuxB[1] = gDspStudios[i].mAuxB[0] + kBusesSamples;
                        gDspStudios[i].mAuxB[2] = gDspStudios[i].mAuxB[1] + kBusesSamples;
                        fn_80005298(gDspStudios[i].mRamps, 0, kRampBytes);
                        gDspStudios[i].mCut.mLeft = gDspStudios[i].mCut.mRight = gDspStudios[i].mCut.mSurround = 0;
                        gDspStudios[i].mCutA.mLeft = gDspStudios[i].mCutA.mRight = gDspStudios[i].mCutA.mSurround = 0;
                        gDspStudios[i].mCutB.mLeft = gDspStudios[i].mCutB.mRight = gDspStudios[i].mCutB.mSurround = 0;
                        DCFlushRangeNoSync(gDspStudios[i].mRamps, kRampBytes);
                    }
                    DspStudioActivate(0, 1, defaultType ? 1 : 0);
                    if ((gDspSurroundHistory = fn_80026E50(kHistoryBytes)) == nullptr) return 0;
                    DspClearSurroundHistory();
                    return 1;
                }
            }
        }
    }
    return 0;
}

void DspClearSurroundHistory() {
    fn_80005298(gDspSurroundHistory, 0, kHistoryBytes);
    DCFlushRangeNoSync(gDspSurroundHistory, kHistoryBytes);
}

void DspStudioActivate(u8 studio, u32 master, s32 type) {
    fn_80005298(gDspStudios[studio].mMain[0], 0, kStudioBytes);
    DCFlushRangeNoSync(gDspStudios[studio].mMain[0], kStudioBytes);
    fn_80005298(gDspStudios[studio].mRamps, 0, kRampBytes);
    gDspStudios[studio].mCut.mLeft = gDspStudios[studio].mCut.mRight = gDspStudios[studio].mCut.mSurround = 0;
    gDspStudios[studio].mCutA.mLeft = gDspStudios[studio].mCutA.mRight = gDspStudios[studio].mCutA.mSurround = 0;
    gDspStudios[studio].mCutB.mLeft = gDspStudios[studio].mCutB.mRight = gDspStudios[studio].mCutB.mSurround = 0;
    DCFlushRangeNoSync(gDspStudios[studio].mRamps, kRampBytes);
    fn_80005298(gDspStudios[studio].mAuxA[0], 0, kBusesBytes);
    DCFlushRangeNoSync(gDspStudios[studio].mAuxA[0], kBusesBytes);
    fn_80005298(gDspStudios[studio].mAuxB[0], 0, kBusesBytes);
    DCFlushRangeNoSync(gDspStudios[studio].mAuxB[0], kBusesBytes);
    gDspStudios[studio].mVoices = nullptr;
    gDspStudios[studio].mLeft = nullptr;
    gDspStudios[studio].mActive = 1;
    gDspStudios[studio].mIsMaster = master;
    gDspStudios[studio].mFeedCount = 0;
    gDspStudios[studio].mType = type;
    gDspStudios[studio].mCallbackB = nullptr;
    gDspStudios[studio].mCallbackA = nullptr;
}

void DspStudioDeactivate(u8 studio) { gDspStudios[studio].mActive = 0; }

// The step for each sample to bring a volume to `to`, in whole milliseconds of 32 samples; the block's change is taken
// back at the millisecond whose bit is set.
u32 DspRampVolume(u16* delta, u16* now, u16 to, u16* bits, u32 bit) {
    if (to != *now) {
        s16 way = s16(to) - s16(*now);
        if (way >= 32 && way < 5 * 32) {
            s16 ms = way >> 5;
            if (ms < 5) bits[ms] |= bit;
            *delta = 1;
            *now += ms << 5;
            return 1;
        }
        if (way <= -32 && way > -5 * 32) {
            s16 ms = -way >> 5;
            if (ms < 5) bits[ms] |= bit;
            *delta = 0xFFFF;
            *now -= ms << 5;
            return 1;
        }
    }
    *delta = 0;
    return 0;
}

#define ADD_CUT(sum, last)                                                                                               \
    sum += last;                                                                                                         \
    sum = sum > 0x7FFFFF ? 0x7FFFFF : sum < -0x7FFFFF ? -0x7FFFFF : sum

void DspCutVoice(DspStudio* studio, DspVoice* voice) {
    voice->mBreaks = 0;
    voice->mBlock->mState = 0;
    DspVoiceBlock* block = voice->mBlock;
    ADD_CUT(studio->mCut.mLeft, block->mLastLeft);
    ADD_CUT(studio->mCut.mRight, block->mLastRight);
    if (block->mMixer & DspVoiceBlock::kMixSurround) {
        ADD_CUT(studio->mCut.mSurround, block->mLastSurround);
    }
    if (block->mMixer & DspVoiceBlock::kMixAuxA) {
        ADD_CUT(studio->mCutA.mLeft, block->mLastAuxALeft);
        ADD_CUT(studio->mCutA.mRight, block->mLastAuxARight);
        if (block->mMixer & (DspVoiceBlock::kMixSurround | DspVoiceBlock::kMixAuxBOnly2)) {
            ADD_CUT(studio->mCutA.mSurround, block->mLastAuxASurround);
        }
    }
    if (block->mMixer & (DspVoiceBlock::kMixAuxB | DspVoiceBlock::kMixAuxBOnly2)) {
        ADD_CUT(studio->mCutB.mLeft, block->mLastAuxBLeft);
        ADD_CUT(studio->mCutB.mRight, block->mLastAuxBRight);
        if (block->mMixer & DspVoiceBlock::kMixSurround) {
            ADD_CUT(studio->mCutB.mSurround, block->mLastAuxBSurround);
        }
    }
}

void DspSortVoices(DspVoice** list, s32 first, s32 last) {
    if (first >= last) return;
    s32 kept;
    s32 i;
    DspVoice* one;
    const s32 middle = (first + last) / 2;
    one = list[first];
    list[first] = list[middle];
    list[middle] = one;
    kept = first;
    for (i = first + 1; i <= last; i++) {
        if (list[i]->mPriority < list[first]->mPriority) {
            kept++;
            one = list[kept];
            list[kept] = list[i];
            list[i] = one;
        }
    }
    one = list[first];
    list[first] = list[kept];
    list[kept] = one;
    DspSortVoices(list, first, kept - 1);
    DspSortVoices(list, kept + 1, last);
}

// Room for so many halfwords in the list: if there is none, it goes on in the next part.
static inline void ListReserve(u32 count) {
    if (gDspListAt + count > gDspListEnd - 4) {
        gDspListAt[0] = kCmdNextPart;
        gDspListAt[1] = HIGH(gDspListEnd);
        gDspListAt[2] = LOW(gDspListEnd);
        const u32 size = u32(gDspListAt + 4) - u32(gDspListStart) + 3 & 0xFFFC;
        if (gDspListPart != nullptr) {
            gDspListPart[3] = size;
            DCStoreRangeNoSync(gDspListPartStart, gDspListPartSize);
        } else {
            gDspListFirstSize = size;
        }
        gDspListPart = gDspListAt;
        gDspListPartSize = size;
        gDspListPartStart = gDspListStart;
        gDspListStart = gDspListAt = gDspListEnd;
        gDspListEnd = gDspListAt + kPartBytes / 2;
    }
}

// Where a sample is, counted in nibbles from the start of the data: 14 samples follow 2 nibbles.
static inline u32 AdpcmPlace(u32 sample) {
    u32 place = (sample / 14) * 16;
    place += 2;
    place += sample % 14;
    return place;
}

static inline s32 SortStudio(DspVoice* voice) {
    s32 count;
    for (count = 0; voice != nullptr; voice = voice->mNext) {
        gDspSortedVoices[count] = voice;
        count++;
    }
    DspSortVoices(gDspSortedVoices, 0, count - 1);
    return count;
}

// How far a voice gets in a millisecond of 32 samples.
static inline void Advance(DspVoice* voice) {
    if (voice->mInfo.mLoopLength == 0) {
        const u32 way = voice->mBlock->mSrcType != 2 ? voice->mPlayPitch << 5 : 32 << 16;
        const u32 old = voice->mPositionLow;
        voice->mPositionLow += way << 16;
        if (old > voice->mPositionLow)
            voice->mPosition += (way >> 16) + 1;
        else
            voice->mPosition += way >> 16;
    }
}

#define COPY_COEFS(block, info)                                                                                          \
    block->mCoefs[0][0] = info->mCoefs[0][0];                                                                            \
    block->mCoefs[0][1] = info->mCoefs[0][1];                                                                            \
    block->mCoefs[1][0] = info->mCoefs[1][0];                                                                            \
    block->mCoefs[1][1] = info->mCoefs[1][1];                                                                            \
    block->mCoefs[2][0] = info->mCoefs[2][0];                                                                            \
    block->mCoefs[2][1] = info->mCoefs[2][1];                                                                            \
    block->mCoefs[3][0] = info->mCoefs[3][0];                                                                            \
    block->mCoefs[3][1] = info->mCoefs[3][1];                                                                            \
    block->mCoefs[4][0] = info->mCoefs[4][0];                                                                            \
    block->mCoefs[4][1] = info->mCoefs[4][1];                                                                            \
    block->mCoefs[5][0] = info->mCoefs[5][0];                                                                            \
    block->mCoefs[5][1] = info->mCoefs[5][1];                                                                            \
    block->mCoefs[6][0] = info->mCoefs[6][0];                                                                            \
    block->mCoefs[6][1] = info->mCoefs[6][1];                                                                            \
    block->mCoefs[7][0] = info->mCoefs[7][0];                                                                            \
    block->mCoefs[7][1] = info->mCoefs[7][1]

#define CLEAR_COEFS(block)                                                                                               \
    block->mCoefs[0][0] = 0;                                                                                             \
    block->mCoefs[0][1] = 0;                                                                                             \
    block->mCoefs[1][0] = 0;                                                                                             \
    block->mCoefs[1][1] = 0;                                                                                             \
    block->mCoefs[2][0] = 0;                                                                                             \
    block->mCoefs[2][1] = 0;                                                                                             \
    block->mCoefs[3][0] = 0;                                                                                             \
    block->mCoefs[3][1] = 0;                                                                                             \
    block->mCoefs[4][0] = 0;                                                                                             \
    block->mCoefs[4][1] = 0;                                                                                             \
    block->mCoefs[5][0] = 0;                                                                                             \
    block->mCoefs[5][1] = 0;                                                                                             \
    block->mCoefs[6][0] = 0;                                                                                             \
    block->mCoefs[6][1] = 0;                                                                                             \
    block->mCoefs[7][0] = 0;                                                                                             \
    block->mCoefs[7][1] = 0

// A volume that changes within the 5 milliseconds: the rest of the division stays for the next time.
#define SLIDE(mix, last, to)                                                                                             \
    mix.mDelta = (s16(to) - s16(last)) / kBusSamples;                                                                    \
    last += s16(mix.mDelta) * kBusSamples

// What was cut off fades out: at most 20 less for each sample.
#define RAMP(ramp, sum)                                                                                                  \
    if (sum <= -kBusSamples)                                                                                             \
        (ramp)[2] = s16(sum <= -20 * kBusSamples ? 20 : s16(-sum / kBusSamples));                                        \
    else if (sum >= kBusSamples)                                                                                         \
        (ramp)[2] = s16(sum >= 20 * kBusSamples ? -20 : s16(-sum / kBusSamples));                                        \
    else                                                                                                                 \
        (ramp)[2] = 0;                                                                                                   \
    *reinterpret_cast<s32*>(ramp) = sum;                                                                                 \
    sum += s16((ramp)[2]) * kBusSamples

#define BUS_CLOCK (*reinterpret_cast<u32*>(0x800000F8))

// Makes the commands for the next 5 milliseconds: `out` gets the samples, `delay` is how late it is. Voices that the
// sound processor would have no time for end, the least important ones first.
void salBuildCommandList(s16* out, u32 delay) {
    u8 studioIndex;
    u8 ms;
    DspStudio* studio;
    DspVoice* voice;
    DspVoice* next;
    DspVoiceBlock* block;
    DspVoiceBlock* last;            // of the voice before
    u16* at;
    u32 cycles;
    u32 mostCycles;
    u32 i;
    s32 count;
    u32 any;
    u32 over;
    u32 ramps;
    u32 change;
    u32 starts;
    u32 place;
    u32 base;
    u32 loop;
    u32 end;
    u8 start;
    u16 bits[5];                    // which of the ramps end at each millisecond
    u16 volume;
    u16 delta;
    u16 lastDelta;

    gDspListPart = nullptr;
    gDspListStart = gDspListAt = gDspList;
    gDspListEnd = gDspListAt + kPartBytes / 2;
    if (delay < 200)
        cycles = 10430;
    else
        cycles = (delay - 200) * (BUS_CLOCK / 400 / 5000) + 10430;
    if (gDspSurroundOn != 0) cycles += 45000;
    mostCycles = BUS_CLOCK / 400;
    bits[0] = 0;
    for (studioIndex = 0; studioIndex < gDspStudioCount; studioIndex++) {
        if (gDspStudios[studioIndex].mActive != 1) continue;
        studio = &gDspStudios[studioIndex];
        for (voice = gDspStudios[studioIndex].mVoices; voice != nullptr; voice = next) {
            next = voice->mNext;
            if (voice->mBreaks != 0 || (voice->mChanged[0] & DspVoice::kBreak)) {
                DspCutVoice(studio, voice);
                if (voice->mVirtual != 0xFFFFFFFF) DspMessage(voice, kDspVirtualEnd);
                if (voice->mState != DspVoice::kStarting) DspVoiceDeactivate(voice);
            }
        }
        for (voice = gDspStudios[studioIndex].mLeft; voice != nullptr; voice = voice->mNextLeft) DspCutVoice(studio, voice);
        gDspStudios[studioIndex].mLeft = nullptr;

        ListReserve(3);
        gDspListAt[0] = kCmdStudio;
        gDspListAt[1] = HIGH(gDspStudios[studioIndex].mRamps);
        gDspListAt[2] = LOW(gDspStudios[studioIndex].mRamps);
        gDspListAt += 3;
        cycles += 11362;
        for (i = 0; i < studio->mFeedCount; i++) {
            ListReserve(6);
            cycles += 10573;
            gDspListAt[0] = kCmdAddStudio;
            gDspListAt[1] = HIGH(gDspStudios[gDspStudios[studioIndex].mFeeds[i].mStudio].mMain[gDspAuxFrame ^ 1]);
            gDspListAt[2] = LOW(gDspStudios[gDspStudios[studioIndex].mFeeds[i].mStudio].mMain[gDspAuxFrame ^ 1]);
            gDspListAt[3] = gDspStudios[studioIndex].mFeeds[i].mVolume;
            gDspListAt[4] = gDspStudios[studioIndex].mFeeds[i].mVolumeA;
            gDspListAt[5] = gDspStudios[studioIndex].mFeeds[i].mVolumeB;
            gDspListAt += 6;
        }

        last = nullptr;
        count = SortStudio(gDspStudios[studioIndex].mVoices);
        any = 0;
        for (; count > 0; count--) {
            voice = gDspSortedVoices[count - 1];
            if (voice->mState == DspVoice::kFree) continue;
            block = voice->mBlock;
            bits[1] = 0;
            bits[2] = 0;
            bits[3] = 0;
            bits[4] = 0;
            if (voice->mState == DspVoice::kStarting) {
                voice->mVirtual = 0xFFFFFFFF;
                voice->mBlock->mVolumeDelta = 0x8000;
                if (fn_8001B974(&voice->mAdsr)) {
                    DspMessage(voice, kDspVoiceOver);
                    DspVoiceDeactivate(voice);
                    continue;
                }
                voice->mVirtual = 0xFFFFFFFF;
                switch (voice->mInfo.mFormat) {
                case SampleInfo::kAdpcmVirtual:
                    voice->mStreamLength = 0;
                    voice->mVirtual = DspMessage(voice, kDspVirtualStart);
                    if (voice->mStreamLength == 0) {
                        DspMessage(voice, kDspVoiceStolen);
                        DspVoiceDeactivate(voice);
                        continue;
                    }
                    break;
                }
                block->mFraction = 0;
                block->mLastSamples[0] = 0;
                block->mLastSamples[1] = 0;
                block->mLastSamples[2] = 0;
                block->mLastSamples[3] = 0;
                if ((voice->mFlags & 0x80000000) != 0) {
                    fn_80005298(voice->mItdBuffer, 0, kItdBytes);
                    DCFlushRange(voice->mItdBuffer, kItdBytes);
                    block->mItdTargetLeft = voice->mItdLeft;
                    block->mItdShiftLeft = voice->mItdLeft;
                    block->mItdTargetRight = voice->mItdRight;
                    block->mItdShiftRight = voice->mItdRight;
                    block->mItdOn = 1;
                } else {
                    block->mItdOn = 0;
                }

                switch (voice->mInfo.mFormat) {
                case SampleInfo::kAdpcm:
                case SampleInfo::kAdpcmStream:
                case SampleInfo::kAdpcmVirtual: {
                    block->mFormat = 0;
                    block->mGain = 0;
                    AdpcmInfo* const info = voice->mInfo.mAdpcm;
                    block->mHistory2 = 0;
                    block->mHistory1 = 0;
                    block->mPredScale = info->mPredScale;
                    COPY_COEFS(block, info);
                    place = (base = voice->mInfo.mAddress << 1) + 2;
                    voice->mPositionLow = 0;
                    voice->mPosition = 0;
                    if (voice->mInfo.mFormat == SampleInfo::kAdpcmStream || voice->mInfo.mFormat == SampleInfo::kAdpcmVirtual) {
                        block->mType = 1;
                    } else {
                        block->mLoopHistory2 = info->mLoopHistory2;
                        block->mLoopHistory1 = info->mLoopHistory1;
                        block->mLoopPredScale = info->mLoopPredScale;
                        block->mType = 0;
                    }
                    break;
                }
                case SampleInfo::kAdpcmPoints: {
                    block->mFormat = 0;
                    block->mGain = 0;
                    const u32 point = (voice->mInfo.mOffset + 13) / 14;
                    place = point * 16 + 2;
                    AdpcmInfo* const info = voice->mInfo.mAdpcm;
                    block->mHistory2 = info->mPoints[point].mHistory2;
                    block->mHistory1 = info->mPoints[point].mHistory1;
                    block->mPredScale = info->mPoints[point].mPredScale;
                    block->mLoopHistory2 = info->mLoopHistory2;
                    block->mLoopHistory1 = info->mLoopHistory1;
                    block->mLoopPredScale = info->mLoopPredScale;
                    COPY_COEFS(block, info);
                    place += (base = voice->mInfo.mAddress << 1);
                    voice->mPosition = point * 14;
                    voice->mPositionLow = 0;
                    break;
                }
                case SampleInfo::kPcm8:
                    block->mFormat = 0x19;
                    block->mGain = 0x100;
                    CLEAR_COEFS(block);
                    base = voice->mInfo.mAddress;
                    place = (voice->mPosition = voice->mInfo.mOffset) + base;
                    voice->mPositionLow = 0;
                    break;
                case SampleInfo::kPcm16:
                    block->mFormat = 0xA;
                    block->mGain = 0x800;
                    CLEAR_COEFS(block);
                    base = voice->mInfo.mAddress / 2;
                    place = (voice->mPosition = voice->mInfo.mOffset) + base;
                    voice->mPositionLow = 0;
                    break;
                }
                block->mNow[0] = HIGH(place);
                block->mNow[1] = LOW(place);
                voice->mAddress = place;

                if (voice->mInfo.mLoopLength != 0) {
                    u32 from;
                    u32 to;
                    block->mLoops = 1;
                    switch (voice->mInfo.mFormat) {
                    case SampleInfo::kAdpcm:
                    case SampleInfo::kAdpcmPoints:
                    case SampleInfo::kAdpcmStream:
                        to = voice->mInfo.mLoopLength - 1;
                        to = voice->mInfo.mLoop + to;
                        from = base + AdpcmPlace(voice->mInfo.mLoop);
                        to = base + AdpcmPlace(to);
                        break;
                    case SampleInfo::kAdpcmVirtual:
                        from = voice->mStreamAddress * 2 + 2;
                        to = voice->mInfo.mLoopLength - 1;
                        to = voice->mInfo.mLoop + to;
                        to = base + AdpcmPlace(to);
                        voice->mInStream = 0;
                        break;
                    default:
                        from = base + voice->mInfo.mLoop;
                        to = from - 1;
                        to += voice->mInfo.mLoopLength;
                        break;
                    }
                    block->mLoopStart[0] = HIGH(from);
                    block->mLoopStart[1] = LOW(from);
                    block->mEnd[0] = HIGH(to);
                    block->mEnd[1] = LOW(to);
                    block->mStreamLoops = 0;
                } else {
                    block->mLoops = 0;
                    switch (voice->mInfo.mFormat) {
                    case SampleInfo::kAdpcm:
                    case SampleInfo::kAdpcmPoints:
                    case SampleInfo::kAdpcmStream:
                    case SampleInfo::kAdpcmVirtual:
                        loop = gDspZeros * 2 + 2;
                        end = base + AdpcmPlace(voice->mInfo.mLength);
                        break;
                    case SampleInfo::kPcm8:
                        loop = gDspZeros;
                        end = base + voice->mInfo.mLength;
                        break;
                    case SampleInfo::kPcm16:
                        loop = gDspZeros / 2;
                        end = base + voice->mInfo.mLength;
                        break;
                    }
                    block->mLoopStart[0] = HIGH(loop);
                    block->mLoopStart[1] = LOW(loop);
                    block->mEnd[0] = HIGH(end);
                    block->mEnd[1] = LOW(end);
                }

                block->mSrcType = voice->mSrcType;
                block->mSrcCoef = voice->mSrcCoef;
                block->mState = (start = voice->mStart) != 0 ? 0 : 1;
                block->mLeft.mVolume = voice->mLastLeft = voice->mVolumeLeft;
                block->mRight.mVolume = voice->mLastRight = voice->mVolumeRight;
                block->mSurround.mVolume = voice->mLastSurround = voice->mVolumeSurround;
                block->mAuxALeft.mVolume = voice->mLastAuxALeft = voice->mAuxALeft;
                block->mAuxARight.mVolume = voice->mLastAuxARight = voice->mAuxARight;
                block->mAuxASurround.mVolume = voice->mLastAuxASurround = voice->mAuxASurround;
                block->mMixer = (block->mAuxALeft.mVolume | block->mAuxARight.mVolume | block->mAuxASurround.mVolume) != 0
                                    ? DspVoiceBlock::kMixAuxA
                                    : 0;
                block->mAuxBLeft.mVolume = voice->mLastAuxBLeft = voice->mAuxBLeft;
                block->mAuxBRight.mVolume = voice->mLastAuxBRight = voice->mAuxBRight;
                block->mAuxBSurround.mVolume = voice->mLastAuxBSurround = voice->mAuxBSurround;
                block->mLeft.mDelta = 0;
                block->mRight.mDelta = 0;
                block->mSurround.mDelta = 0;
                block->mAuxALeft.mDelta = 0;
                block->mAuxARight.mDelta = 0;
                block->mAuxASurround.mDelta = 0;
                block->mAuxBLeft.mDelta = 0;
                block->mAuxBRight.mDelta = 0;
                block->mAuxBSurround.mDelta = 0;
                if (studio->mType == 0) {
                    if ((block->mAuxBLeft.mVolume | block->mAuxBRight.mVolume | block->mAuxBSurround.mVolume) != 0)
                        block->mMixer |= DspVoiceBlock::kMixAuxB;
                    if ((block->mSurround.mVolume | block->mAuxASurround.mVolume | block->mAuxBSurround.mVolume) != 0)
                        block->mMixer |= DspVoiceBlock::kMixSurround;
                } else {
                    if ((block->mAuxBLeft.mVolume | block->mAuxBRight.mVolume | block->mAuxASurround.mVolume) != 0)
                        block->mMixer |= DspVoiceBlock::kMixAuxBOnly2;
                }
                voice->mState = DspVoice::kRuns;
                starts = 1;
            } else {
                if (voice->mInfo.mFormat == SampleInfo::kAdpcmStream || voice->mInfo.mFormat == SampleInfo::kAdpcmVirtual) {
                    block->mLoopPredScale = voice->mStreamPredScale;
                    if (voice->mInfo.mFormat == SampleInfo::kAdpcmVirtual && voice->mInStream == 0 &&
                        block->mStreamLoops != 0) {
                        voice->mInfo.mAddress = voice->mStreamAddress;
                        end = voice->mInfo.mAddress * 2;
                        end += AdpcmPlace(voice->mStreamLength - 1);
                        voice->mInStream = 1;
                        block->mEnd[0] = HIGH(end);
                        block->mEnd[1] = LOW(end);
                    }
                }
                if (voice->mInfo.mLoopLength == 0 && voice->mPosition >= voice->mInfo.mLength) {
                    DspMessage(voice, kDspVoiceOver);
                    DspVoiceDeactivate(voice);
                    continue;
                }
                if ((voice->mChanged[0] & DspVoice::kEnvelope) && fn_8001B974(&voice->mAdsr)) {
                    DspMessage(voice, kDspVoiceOver);
                    DspVoiceDeactivate(voice);
                    continue;
                }

                if (voice->mChanged[0] & DspVoice::kVolumes) {
                    SLIDE(block->mLeft, voice->mLastLeft, voice->mVolumeLeft);
                    SLIDE(block->mRight, voice->mLastRight, voice->mVolumeRight);
                    SLIDE(block->mSurround, voice->mLastSurround, voice->mVolumeSurround);
                    ramps = 1;
                } else {
                    ramps = DspRampVolume(&block->mLeft.mDelta, &voice->mLastLeft, voice->mVolumeLeft, bits, 1);
                    ramps |= DspRampVolume(&block->mRight.mDelta, &voice->mLastRight, voice->mVolumeRight, bits, 2);
                    ramps |= DspRampVolume(&block->mSurround.mDelta, &voice->mLastSurround, voice->mVolumeSurround, bits, 4);
                }

                if (voice->mChanged[0] & DspVoice::kAuxAVolumes) {
                    SLIDE(block->mAuxALeft, voice->mLastAuxALeft, voice->mAuxALeft);
                    SLIDE(block->mAuxARight, voice->mLastAuxARight, voice->mAuxARight);
                    SLIDE(block->mAuxASurround, voice->mLastAuxASurround, voice->mAuxASurround);
                    if ((block->mAuxALeft.mDelta | block->mAuxARight.mDelta | block->mAuxASurround.mDelta) != 0) {
                        block->mMixer |= DspVoiceBlock::kMixAuxA;
                        ramps = 1;
                    } else if ((block->mAuxALeft.mVolume | block->mAuxARight.mVolume | block->mAuxASurround.mVolume) != 0) {
                        block->mMixer |= DspVoiceBlock::kMixAuxA;
                    } else {
                        block->mMixer &= ~DspVoiceBlock::kMixAuxA;
                    }
                } else if (block->mMixer & DspVoiceBlock::kMixAuxA) {
                    change = DspRampVolume(&block->mAuxALeft.mDelta, &voice->mLastAuxALeft, voice->mAuxALeft, bits, 8);
                    change |= DspRampVolume(&block->mAuxARight.mDelta, &voice->mLastAuxARight, voice->mAuxARight, bits, 0x10);
                    change |= DspRampVolume(&block->mAuxASurround.mDelta, &voice->mLastAuxASurround, voice->mAuxASurround,
                                            bits, 0x20);
                    if ((change | (block->mAuxALeft.mVolume | block->mAuxARight.mVolume | block->mAuxASurround.mVolume)) == 0)
                        block->mMixer &= ~DspVoiceBlock::kMixAuxA;
                    else
                        ramps = 1;
                } else {
                    block->mAuxALeft.mDelta = 0;
                    block->mAuxARight.mDelta = 0;
                    block->mAuxASurround.mDelta = 0;
                }

                if (voice->mChanged[0] & DspVoice::kAuxBVolumes) {
                    if (studio->mType == 0) {
                        SLIDE(block->mAuxBLeft, voice->mLastAuxBLeft, voice->mAuxBLeft);
                        SLIDE(block->mAuxBRight, voice->mLastAuxBRight, voice->mAuxBRight);
                        SLIDE(block->mAuxBSurround, voice->mLastAuxBSurround, voice->mAuxBSurround);
                        if ((block->mAuxBLeft.mDelta | block->mAuxBRight.mDelta | block->mAuxBSurround.mDelta) != 0) {
                            block->mMixer |= DspVoiceBlock::kMixAuxB;
                            ramps = 1;
                        } else if ((block->mAuxBLeft.mVolume | block->mAuxBRight.mVolume | block->mAuxBSurround.mVolume) !=
                                   0) {
                            block->mMixer |= DspVoiceBlock::kMixAuxB;
                        } else {
                            block->mMixer &= ~DspVoiceBlock::kMixAuxB;
                        }
                    } else {
                        SLIDE(block->mAuxBLeft, voice->mLastAuxBLeft, voice->mAuxBLeft);
                        SLIDE(block->mAuxBRight, voice->mLastAuxBRight, voice->mAuxBRight);
                        if ((block->mAuxBLeft.mDelta | block->mAuxBRight.mDelta) != 0) {
                            block->mMixer |= DspVoiceBlock::kMixAuxBOnly2;
                            ramps = 1;
                        } else if ((block->mAuxBLeft.mVolume | block->mAuxBRight.mVolume) != 0) {
                            block->mMixer |= DspVoiceBlock::kMixAuxBOnly2;
                        } else {
                            block->mMixer &= ~DspVoiceBlock::kMixAuxBOnly2;
                        }
                    }
                } else if (studio->mType == 0) {
                    if (block->mMixer & DspVoiceBlock::kMixAuxB) {
                        change = DspRampVolume(&block->mAuxBLeft.mDelta, &voice->mLastAuxBLeft, voice->mAuxBLeft, bits, 0x40);
                        change |= DspRampVolume(&block->mAuxBRight.mDelta, &voice->mLastAuxBRight, voice->mAuxBRight, bits,
                                                0x80);
                        change |= DspRampVolume(&block->mAuxBSurround.mDelta, &voice->mLastAuxBSurround, voice->mAuxBSurround,
                                                bits, 0x100);
                        if ((change |
                             (block->mAuxBLeft.mVolume | block->mAuxBRight.mVolume | block->mAuxBSurround.mVolume)) == 0)
                            block->mMixer &= ~DspVoiceBlock::kMixAuxB;
                        else
                            ramps = 1;
                    } else {
                        block->mAuxBLeft.mDelta = 0;
                        block->mAuxBRight.mDelta = 0;
                        block->mAuxBSurround.mDelta = 0;
                    }
                } else {
                    if (block->mMixer & DspVoiceBlock::kMixAuxBOnly2) {
                        change = DspRampVolume(&block->mAuxBLeft.mDelta, &voice->mLastAuxBLeft, voice->mAuxBLeft, bits, 0x40);
                        change |= DspRampVolume(&block->mAuxBRight.mDelta, &voice->mLastAuxBRight, voice->mAuxBRight, bits,
                                                0x80);
                        if ((change | (block->mAuxBLeft.mVolume | block->mAuxBRight.mVolume)) == 0) {
                            if ((block->mAuxASurround.mVolume | block->mAuxASurround.mDelta) == 0)
                                block->mMixer &= ~DspVoiceBlock::kMixAuxBOnly2;
                        } else {
                            ramps = 1;
                        }
                    } else {
                        block->mAuxBLeft.mDelta = 0;
                        block->mAuxBRight.mDelta = 0;
                    }
                }

                if (ramps != 0)
                    block->mMixer |= DspVoiceBlock::kMixRamps;
                else
                    block->mMixer &= ~DspVoiceBlock::kMixRamps;
                if (studio->mType == 0) {
                    if (block->mSurround.mVolume != 0 || block->mSurround.mDelta != 0 || block->mAuxASurround.mVolume != 0 ||
                        block->mAuxASurround.mDelta != 0 || block->mAuxBSurround.mVolume != 0 ||
                        block->mAuxBSurround.mDelta != 0)
                        block->mMixer |= DspVoiceBlock::kMixSurround;
                    else
                        block->mMixer &= ~DspVoiceBlock::kMixSurround;
                }
                if (voice->mChanged[0] & DspVoice::kItdShifts) {
                    block->mItdTargetLeft = voice->mItdLeft;
                    block->mItdTargetRight = voice->mItdRight;
                }
                if (voice->mChanged[0] & DspVoice::kSrcType) block->mSrcType = voice->mSrcType;
                if (voice->mChanged[0] & DspVoice::kSrcCoef) block->mSrcCoef = voice->mSrcCoef;
                voice->mAddress = block->mNow[0] << 16 | block->mNow[1];
                start = 0;
                starts = 0;
            }

            if (voice->mChanged[start] & DspVoice::kKeyOff) fn_8001BAF0(&voice->mAdsr);
            if (voice->mChanged[start] & DspVoice::kPitch) {
                block->mRatio[0] = HIGH(voice->mPitch[start]);
                block->mRatio[1] = LOW(voice->mPitch[start]);
                voice->mPlayPitch = voice->mPitch[start];
            }
            over = fn_8001BB34(&voice->mAdsr, &block->mVolume, &block->mVolumeDelta);
            lastDelta = block->mVolumeDelta;
            for (ms = 0; ms < 5; ms++) block->mUpdates[ms] = 0;
            at = voice->mUpdates;
            if (start != 0) {
                at[0] = 7;
                at[1] = 1;
                at += 2;
                block->mUpdates[start]++;
            }
            Advance(voice);
            for (ms = start + 1; ms < 5; ms++) {
                if (over) {
                    at[0] = 7;
                    at[1] = 0;
                    at += 2;
                    block->mUpdates[ms]++;
                    DspMessage(voice, kDspVoiceOver);
                    DspVoiceDeactivate(voice);
                    break;
                }
                if (bits[ms] != 0) {
                    for (u8 k = 0; k < 9; k++) {
                        if (bits[ms] & 1 << k) {
                            at[0] = kDspDeltas[k];
                            at[1] = 0;
                            at += 2;
                            block->mUpdates[ms]++;
                        }
                    }
                }
                if (voice->mChanged[ms] & DspVoice::kBreak) {
                    fn_8001B99C(&voice->mAdsr, 10);
                    voice->mBreaks = 1;
                } else if (voice->mBreaks == 0) {
                    if (voice->mChanged[ms] & DspVoice::kKeyOff) fn_8001BAF0(&voice->mAdsr);
                    if (voice->mChanged[ms] & DspVoice::kPitch) {
                        at[0] = 0x53;
                        at[1] = HIGH(voice->mPitch[ms]);
                        at[2] = 0x54;
                        at[3] = LOW(voice->mPitch[ms]);
                        at += 4;
                        block->mUpdates[ms] += 2;
                        voice->mPlayPitch = voice->mPitch[ms];
                    }
                }
                const s32 step = voice->mAdsr.mDelta;
                over = fn_8001BB34(&voice->mAdsr, &volume, &delta);
                if (lastDelta == delta) {
                    if (step != 0) {
                        at[0] = 0x32;
                        at[1] = volume;
                        at += 2;
                        block->mUpdates[ms]++;
                    }
                } else {
                    at[0] = 0x32;
                    at[1] = volume;
                    at[2] = 0x33;
                    at[3] = delta;
                    at += 4;
                    block->mUpdates[ms] += 2;
                    lastDelta = delta;
                }
                Advance(voice);
            }
            if (over) {
                DspMessage(voice, kDspVoiceOver);
                DspVoiceDeactivate(voice);
            }
            DCStoreRangeNoSync(voice->mUpdates, u32(at) - u32(voice->mUpdates));

            cycles += kDspMixCycles[block->mMixer];
            cycles += 1278;
            switch (s32(block->mRatio[0])) {
            case 0:
            case 1:
                cycles += gDspPitchCycles[block->mRatio[0]][block->mSrcType];
                break;
            default:
                cycles += gDspPitchCycles[2][block->mSrcType];
                break;
            }
            for (ms = 0; ms < 5; ms++) cycles += block->mUpdates[ms] * 4;

            if (cycles > mostCycles) {
                if (starts == 0 && !over) DspCutVoice(studio, voice);
                DspVoiceDeactivate(voice);
                DspMessage(voice, kDspVoiceStolen);
                for (count--; count > 0; count--) {
                    if (gDspSortedVoices[count - 1]->mState == DspVoice::kRuns) DspCutVoice(studio, gDspSortedVoices[count - 1]);
                    DspVoiceDeactivate(gDspSortedVoices[count - 1]);
                    DspMessage(gDspSortedVoices[count - 1], kDspVoiceStolen);
                }
                for (u8 other = studioIndex + 1; other < gDspStudioCount; other++) {
                    if (gDspStudios[other].mActive != 1) continue;
                    DspVoice* following;
                    for (DspVoice* its = gDspStudios[other].mVoices; its != nullptr; its = following) {
                        following = its->mNext;
                        if (its->mState == DspVoice::kRuns) DspCutVoice(&gDspStudios[other], its);
                        DspVoiceDeactivate(its);
                        DspMessage(its, kDspVoiceStolen);
                    }
                }
                break;
            }

            if (last == nullptr) {
                ListReserve(3);
                gDspListAt[0] = kCmdVoices;
                gDspListAt[1] = HIGH(block);
                gDspListAt[2] = LOW(block);
                gDspListAt += 3;
                any = 1;
            } else {
                last->mNext[0] = HIGH(block);
                last->mNext[1] = LOW(block);
                any = 1;
                DCFlushRangeNoSync(last, sizeof(DspVoiceBlock));
            }
            last = block;
        }

        if (any != 0) {
            ListReserve(1);
            *gDspListAt++ = kCmdProcess;
        }
        if (last != nullptr) {
            last->mNext[0] = 0;
            last->mNext[1] = 0;
            DCFlushRangeNoSync(last, sizeof(DspVoiceBlock));
        }

        const u8 done = (gDspFrame + 1) % 3;
        if (gDspStudios[studioIndex].mCallbackA != nullptr) {
            ListReserve(5);
            gDspListAt[0] = kCmdAuxA;
            gDspListAt[1] = HIGH(gDspStudios[studioIndex].mAuxA[gDspFrame]);
            gDspListAt[2] = LOW(gDspStudios[studioIndex].mAuxA[gDspFrame]);
            gDspListAt[3] = HIGH(gDspStudios[studioIndex].mAuxA[done]);
            gDspListAt[4] = LOW(gDspStudios[studioIndex].mAuxA[done]);
            gDspListAt += 5;
        }
        if (gDspStudios[studioIndex].mType == 0) {
            if (gDspStudios[studioIndex].mCallbackB != nullptr) {
                ListReserve(5);
                gDspListAt[0] = kCmdAuxB;
                gDspListAt[1] = HIGH(gDspStudios[studioIndex].mAuxB[gDspFrame]);
                gDspListAt[2] = LOW(gDspStudios[studioIndex].mAuxB[gDspFrame]);
                gDspListAt[3] = HIGH(gDspStudios[studioIndex].mAuxB[done]);
                gDspListAt[4] = LOW(gDspStudios[studioIndex].mAuxB[done]);
                gDspListAt += 5;
            }
        } else {
            ListReserve(5);
            gDspListAt[0] = kCmdAuxBOnly2;
            gDspListAt[1] = HIGH(gDspStudios[studioIndex].mAuxB[gDspAuxFrame]);
            gDspListAt[2] = LOW(gDspStudios[studioIndex].mAuxB[gDspAuxFrame]);
            gDspListAt[3] = HIGH(gDspStudios[studioIndex].mAuxB[gDspAuxFrame ^ 1]);
            gDspListAt[4] = LOW(gDspStudios[studioIndex].mAuxB[gDspAuxFrame ^ 1]);
            gDspListAt += 5;
        }

        ListReserve(3);
        gDspListAt[0] = kCmdStoreMain;
        gDspListAt[1] = HIGH(gDspStudios[studioIndex].mMain[gDspAuxFrame]);
        gDspListAt[2] = LOW(gDspStudios[studioIndex].mMain[gDspAuxFrame]);
        gDspListAt += 3;

        u16* const values = gDspStudios[studioIndex].mRamps;
        RAMP(values, gDspStudios[studioIndex].mCut.mLeft);
        RAMP(values + 3, gDspStudios[studioIndex].mCut.mRight);
        RAMP(values + 6, gDspStudios[studioIndex].mCut.mSurround);
        RAMP(values + 9, gDspStudios[studioIndex].mCutA.mLeft);
        RAMP(values + 12, gDspStudios[studioIndex].mCutA.mRight);
        RAMP(values + 15, gDspStudios[studioIndex].mCutA.mSurround);
        RAMP(values + 18, gDspStudios[studioIndex].mCutB.mLeft);
        RAMP(values + 21, gDspStudios[studioIndex].mCutB.mRight);
        RAMP(values + 24, gDspStudios[studioIndex].mCutB.mSurround);
        DCFlushRangeNoSync(values, kRampBytes);
    }

    ListReserve(3);
    gDspListAt[0] = kCmdClear;
    gDspListAt[1] = HIGH(gDspSurroundBuffer);
    gDspListAt[2] = LOW(gDspSurroundBuffer);
    gDspListAt += 3;
    for (ms = 0; ms < gDspStudioCount; ms++) {
        if (gDspStudios[ms].mActive == 1 && gDspStudios[ms].mIsMaster) {
            ListReserve(3);
            gDspListAt[0] = kCmdOutput;
            gDspListAt[1] = HIGH(gDspStudios[ms].mMain[gDspAuxFrame]);
            gDspListAt[2] = LOW(gDspStudios[ms].mMain[gDspAuxFrame]);
            gDspListAt += 3;
        }
    }
    ListReserve(5);
    gDspListAt[0] = kCmdMix;
    gDspListAt[1] = HIGH(gDspSurroundBuffer);
    gDspListAt[2] = LOW(gDspSurroundBuffer);
    gDspListAt[3] = HIGH(out);
    gDspListAt[4] = LOW(out);
    gDspListAt += 5;
    *gDspListAt++ = kCmdEnd;
    const u32 size = u32(gDspListAt) - u32(gDspListStart) + 3 & 0xFFFC;
    if (gDspListPart != nullptr) {
        gDspListPart[3] = size;
        DCStoreRangeNoSync(gDspListPartStart, gDspListPartSize);
    } else {
        gDspListFirstSize = size;
    }
    DCStoreRangeNoSync(gDspListStart, u32(gDspListAt) - u32(gDspListStart));
}


u32 DspMessage(DspVoice* voice, u32 reason) {
    if (gDspMessageCallback == nullptr) return 0;
    return gDspMessageCallback(reason, voice->mMessageArg);
}

void DspVoiceActivate(DspVoice* voice, u8 studio) {
    if (voice->mState != DspVoice::kFree) {
        DspVoiceDeactivate(voice);
        voice->mChanged[0] |= DspVoice::kBreak;
    }
    voice->mBreaks = 0;
    if ((voice->mNext = gDspStudios[studio].mVoices) != nullptr) voice->mNext->mPrev = voice;
    voice->mPrev = nullptr;
    gDspStudios[studio].mVoices = voice;
    voice->mState = DspVoice::kStarting;
    voice->mStudio = studio;
}

void DspVoiceDeactivate(DspVoice* voice) {
    if (voice->mState == DspVoice::kFree) return;
    if (voice->mPrev != nullptr)
        voice->mPrev->mNext = voice->mNext;
    else
        gDspStudios[voice->mStudio].mVoices = voice->mNext;
    if (voice->mNext != nullptr) voice->mNext->mPrev = voice->mPrev;
    voice->mState = DspVoice::kFree;
}

void DspVoiceMove(DspVoice* voice, u8 studio) {
    if (voice->mState != DspVoice::kFree) {
        if (voice->mPrev != nullptr)
            voice->mPrev->mNext = voice->mNext;
        else
            gDspStudios[voice->mStudio].mVoices = voice->mNext;
        if (voice->mNext != nullptr) voice->mNext->mPrev = voice->mPrev;
        if ((voice->mNext = gDspStudios[studio].mVoices) != nullptr) voice->mNext->mPrev = voice;
        voice->mPrev = nullptr;
        gDspStudios[studio].mVoices = voice;
        if (voice->mState == DspVoice::kRuns) {
            voice->mNextLeft = gDspStudios[voice->mStudio].mLeft;
            gDspStudios[voice->mStudio].mLeft = voice;
        }
    }
    voice->mStudio = studio;
}

u32 DspStudioAddInput(DspStudio* studio, DspStudioInput* input) {
    if (studio->mFeedCount < DspStudio::kMostFeeds) {
        studio->mFeeds[studio->mFeedCount].mStudio = input->mStudio;
        studio->mFeeds[studio->mFeedCount].mVolume = input->mVolume << 8 | input->mVolume << 1;
        studio->mFeeds[studio->mFeedCount].mVolumeA = input->mVolumeA << 8 | input->mVolumeA << 1;
        studio->mFeeds[studio->mFeedCount].mVolumeB = input->mVolumeB << 8 | input->mVolumeB << 1;
        studio->mFeeds[studio->mFeedCount].mInput = input;
        studio->mFeedCount++;
        return 1;
    }
    return 0;
}

u32 DspStudioRemoveInput(DspStudio* studio, DspStudioInput* input) {
    for (s32 i = 0; i < studio->mFeedCount; i++) {
        if (studio->mFeeds[i].mInput == input) {
            for (; i <= studio->mFeedCount - 2; i++) studio->mFeeds[i] = studio->mFeeds[i + 1];
            studio->mFeedCount--;
            return 1;
        }
    }
    return 0;
}

void DspRunAuxCallbacks() {
    u8 i;
    DspStudio* studio;
    for (i = 0, studio = gDspStudios; i < gDspStudioCount; i++, studio++) {
        if (studio->mActive == 1) {
            s32* buffers[3];        // left, right, surround
            if (studio->mCallbackA != nullptr) {
                s32* const samples = studio->mAuxA[(gDspFrame + 2) % 3];
                buffers[0] = samples;
                buffers[1] = samples + kBusSamples;
                buffers[2] = samples + 2 * kBusSamples;
                studio->mCallbackA(0, buffers, studio->mUserA);
                DCFlushRangeNoSync(samples, kBusesBytes);
            }
            if (studio->mType == 0 && studio->mCallbackB != nullptr) {
                s32* const samples = studio->mAuxB[(gDspFrame + 2) % 3];
                buffers[0] = samples;
                buffers[1] = samples + kBusSamples;
                buffers[2] = samples + 2 * kBusSamples;
                studio->mCallbackB(0, buffers, studio->mUserB);
                DCFlushRangeNoSync(samples, kBusesBytes);
            }
        }
    }
}
