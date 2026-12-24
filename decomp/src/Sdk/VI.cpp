#include "Sdk/GX.hpp"
#include "Sdk/Hardware.hpp"
#include "Sdk/OS.hpp"
#include "Sdk/OSReset.hpp"

// Sends the picture to the television. A new setting is worked out in a copy of the registers and gets into them between two
// pictures.

struct ViTiming {
    u8 mSync;                       // half lines of the first, second and third part of the vertical sync
    u16 mLines;                     // +0x02: of the picture, in one field
    u16 mBeforeOdd;                 // +0x04: half lines without a picture before and after it, for each field
    u16 mBeforeEven;
    u16 mAfterOdd;
    u16 mAfterEven;
    u8 mBurstStart[4];              // +0x0C
    u16 mBurstEnd[4];               // +0x10
    u16 mHalfLines;                 // +0x18: of a whole picture
    u16 mHalfLine;                  // +0x1A: its width
    u8 mSyncWidth;                  // +0x1C
    u8 mColorStart;
    u8 mColorEnd;                   // +0x1E
    u8 mBlankEnd;
    u16 mBlankStart;                // +0x20
    u8 mDigitalBlankEnd;
    u16 mDigitalBlankStart;         // +0x24
};
CHECK_SIZEOF(ViTiming, 0x26);

struct ViPicture {                  // what the game asked for, and that moved to fit the screen
    u16 mLeft;
    u16 mTop;
    u16 mWidth;                     // +0x04
    u16 mHeight;
    u16 mFitLeft;                   // +0x08
    u16 mFitTop;
    u16 mFitHeight;                 // +0x0C
    u16 mFitFrom;
    u16 mFitLines;                  // +0x10
    u16 mBufferWidth;
    u16 mBufferHeight;              // +0x14
    u16 mFromX;                     // the part of the buffer that is shown
    u16 mFromY;                     // +0x18
    u16 mLineWidth;
    u16 mLines;                     // +0x1C
    s32 mFields;                    // +0x20: GXRenderModeObj::mFields
    u32 mScan;                      // +0x24: 0 two fields, 1 one of them again and again, 2 all lines at once
    u32 mTv;                        // +0x28
    u8 mWordsPerLine;               // +0x2C: words of 32 bytes
    u8 mWordsToNext;
    u8 mWordsToRead;
    u32 mBuffer;                    // +0x30
    u32 mTopField;                  // +0x34
    u32 mBottomField;
    u8 mFirstPixel;                 // +0x3C: of the first word
    BOOL mBlack;                    // +0x40
    BOOL mIs3D;                     // +0x44: then there is a buffer for the right eye
    u32 mRightBuffer;               // +0x48
    u32 mRightTopField;
    u32 mRightBottomField;          // +0x50
    const ViTiming* mTiming;        // +0x54
};
CHECK_SIZEOF(ViPicture, 0x58);

enum { kViRegs = 59 };
enum { kProgressive = 2 };

ViTiming gViTimings[7] = {
    {6, 240, 24, 25, 3, 2, {12, 13, 12, 13}, {520, 519, 520, 519}, 525, 429, 64, 71, 105, 162, 373, 122, 412},
    {6, 240, 24, 24, 4, 4, {12, 12, 12, 12}, {520, 520, 520, 520}, 526, 429, 64, 71, 105, 162, 373, 122, 412},
    {5, 287, 35, 36, 1, 0, {13, 12, 11, 10}, {619, 618, 617, 620}, 625, 432, 64, 75, 106, 172, 380, 133, 420},
    {5, 287, 35, 35, 2, 2, {13, 11, 13, 11}, {619, 621, 619, 621}, 626, 432, 64, 75, 106, 172, 380, 133, 420},
    {6, 240, 24, 25, 3, 2, {16, 15, 14, 13}, {518, 517, 516, 519}, 525, 429, 64, 78, 112, 162, 373, 122, 412},
    {6, 240, 24, 24, 4, 4, {16, 14, 16, 14}, {518, 520, 518, 520}, 526, 429, 64, 78, 112, 162, 373, 122, 412},
    {12, 480, 48, 48, 6, 6, {24, 24, 24, 24}, {1038, 1038, 1038, 1038}, 1050, 429, 64, 71, 105, 162, 373, 122, 412},
};
u16 gViFilter[25] = {496, 476, 430, 372, 297, 219, 142, 70, 12, 226, 203, 192, 196,
                     207, 222, 236, 252, 8,   15,  19,  19, 15, 12, 8,   1};

u16 gViNext[kViRegs];
u16 gViFlushed[kViRegs];
ViPicture gViPicture;

volatile u32 gViRetraces;
u32 gViModeChanges;
volatile u32 gViIsFlushed;
OSThreadQueue gViQueue;
VIRetraceCallback gViBefore;
VIRetraceCallback gViAfter;
u32 gViEncoder;
s16 gViMoveX;
s16 gViMoveY;
volatile u64 gViChanged;
volatile u64 gViFlushedChanged;
u32 gViHasBuffer;

#define BIT_OF(index) (1ull << (63 - (index)))
#define SET_NEXT(index, value)                                          \
    gViNext[index] = (value);                                           \
    gViChanged |= BIT_OF(index)

#ifdef __MWERKS__
#define CountZeros(word) __cntlzw(word)
#else
static inline int CountZeros(u32 word) { return word == 0 ? 32 : __builtin_clz(word); }
#endif

u32 ViIsFirstHalf();

static int FirstOf(u64 bits) {
    u32 high;
    u32 low;
    int zeros;
    high = u32(bits >> 32);
    low = u32(bits & 0xFFFFFFFF);
    zeros = CountZeros(high);
    if (zeros < 32) return zeros;
    return 32 + CountZeros(low);
}

static BOOL WriteRegs() {
    int reg;
    if (!(gViModeChanges == 1 && ViIsFirstHalf() == 0)) {
        while (gViFlushedChanged != 0) {
            reg = FirstOf(gViFlushedChanged);
            gViRegs[reg] = gViFlushed[reg];
            gViFlushedChanged &= ~BIT_OF(reg);
        }
        gViModeChanges = 0;
        return true;
    }
    return false;
}

void ViInterrupt(s16, OSContext* context) {
    OSContext own;
    u16 reg;
    u32 from = 0;
    reg = gViRegs[24];
    if (reg & 0x8000) {
        gViRegs[24] = reg & ~0x8000;
        from |= 1;
    }
    reg = gViRegs[26];
    if (reg & 0x8000) {
        gViRegs[26] = reg & ~0x8000;
        from |= 2;
    }
    reg = gViRegs[28];
    if (reg & 0x8000) {
        gViRegs[28] = reg & ~0x8000;
        from |= 4;
    }
    reg = gViRegs[30];
    if (reg & 0x8000) {
        gViRegs[30] = reg & ~0x8000;
        from |= 8;
    }
    if ((from & 4) || (from & 8)) {
        OSSetCurrentContext(context);
        return;
    }
    gViRetraces++;
    OSClearContext(&own);
    OSSetCurrentContext(&own);
    if (gViBefore) gViBefore(gViRetraces);
    if (gViIsFlushed) {
        if (WriteRegs()) gViIsFlushed = false;
    }
    if (gViAfter) {
        OSClearContext(&own);
        gViAfter(gViRetraces);
    }
    OSWakeupThread(&gViQueue);
    OSClearContext(&own);
    OSSetCurrentContext(context);
}

VIRetraceCallback fn_8003BD3C(VIRetraceCallback function) {
    BOOL enabled;
    VIRetraceCallback old;
    old = gViBefore;
    enabled = OSDisableInterrupts();
    gViBefore = function;
    OSRestoreInterrupts(enabled);
    return old;
}

VIRetraceCallback fn_8003BD80(VIRetraceCallback function) {
    BOOL enabled;
    VIRetraceCallback old;
    old = gViAfter;
    enabled = OSDisableInterrupts();
    gViAfter = function;
    OSRestoreInterrupts(enabled);
    return old;
}

const ViTiming* ViTimingOf(u32 mode) {
    switch (mode) {                 // the television times 4 and the scan
    case 0: return &gViTimings[0]; break;
    case 1: return &gViTimings[1]; break;
    case 4: return &gViTimings[2]; break;
    case 5: return &gViTimings[3]; break;
    case 8: return &gViTimings[4]; break;
    case 9: return &gViTimings[5]; break;
    case 2: return &gViTimings[6]; break;
    }
    return nullptr;
}

void ViStart(s32 mode) {
    volatile u32 i;
    const ViTiming* timing;
    u32 scan;
    u32 tv;
    u32 line;
    u32 across;
    scan = mode & 2;
    tv = u32(mode) >> 2;
    *reinterpret_cast<u32*>(0x800000CC) = tv;
    timing = ViTimingOf(mode);

    gViRegs[1] = 2;
    for (i = 0; i < 1000; i++) {}
    gViRegs[1] = 0;
    gViRegs[3] = timing->mHalfLine;
    gViRegs[2] = timing->mColorEnd | timing->mColorStart << 8;
    gViRegs[5] = timing->mSyncWidth | timing->mBlankEnd << 7;
    gViRegs[4] = timing->mBlankStart << 1;
    gViRegs[0] = timing->mSync;
    gViRegs[7] = timing->mBeforeOdd + timing->mLines * 2 - 2;
    gViRegs[6] = timing->mAfterOdd + 2;
    gViRegs[9] = timing->mBeforeEven + timing->mLines * 2 - 2;
    gViRegs[8] = timing->mAfterEven + 2;
    gViRegs[11] = timing->mBurstStart[0] | timing->mBurstEnd[0] << 5;
    gViRegs[10] = timing->mBurstStart[2] | timing->mBurstEnd[2] << 5;
    gViRegs[13] = timing->mBurstStart[1] | timing->mBurstEnd[1] << 5;
    gViRegs[12] = timing->mBurstStart[3] | timing->mBurstEnd[3] << 5;
    gViRegs[36] = 0x2828;
    gViRegs[27] = 1;
    gViRegs[26] = 0x1001;
    line = timing->mHalfLines / 2 + 1;
    across = timing->mHalfLine + 1;
    gViRegs[25] = across;
    gViRegs[24] = line | 0x1000;
    if (mode != kProgressive) {
        gViRegs[1] = scan << 2 | 1 | (u32(mode) >> 2) << 8;
        gViRegs[54] = 0;
    } else {
        gViRegs[1] = (u32(mode) >> 2) << 8 | 5;
        gViRegs[54] = 1;
    }
}

#define CLAMPED(x, low, high) ((x) > (high) ? (high) : (x) < (low) ? (low) : (x))
#define LARGER(a, b) ((a) > (b) ? (a) : (b))
#define SMALLER(a, b) ((a) < (b) ? (a) : (b))

// Moves the picture as far as the console's owner set it, and cuts off what is then beside the screen
static void Fit(u16 lines) {
    s32 divisor;
    s32 half;
    s32 move;
    gViPicture.mFitLeft = CLAMPED(s16(gViPicture.mLeft) + gViMoveX, 0, 720 - gViPicture.mWidth);
    if (gViPicture.mFields == 0) divisor = 2;
    else divisor = 1;
    half = gViPicture.mTop & 1;
    move = gViMoveY;
    gViPicture.mFitTop = LARGER(s16(gViPicture.mTop) + move, half);
    gViPicture.mFitHeight = gViPicture.mHeight + SMALLER(s16(gViPicture.mTop) + move - half, 0L) -
                            LARGER(s16(gViPicture.mTop) + s16(gViPicture.mHeight) + move - (s16(lines) * 2 - half), 0L);
    gViPicture.mFitFrom = gViPicture.mFromY - SMALLER(s16(gViPicture.mTop) + move - half, 0L) / divisor;
    gViPicture.mFitLines =
        gViPicture.mLines + SMALLER(s16(gViPicture.mTop) + move - half, 0L) / divisor -
        LARGER(s16(gViPicture.mTop) + s16(gViPicture.mHeight) + move - (s16(lines) * 2 - half), 0L) / divisor;
}

static void ReadMove() {
    OSSram* const sram = OSLockSram();
    gViMoveX = sram->mDisplayOffset;
    gViMoveY = 0;
    OSUnlockSram(false);
}

void VIInit() {
    u16 config;
    u32 tv;
    gViEncoder = 1;
    if (!(gViRegs[1] & 1)) ViStart(0);
    gViRetraces = 0;
    gViChanged = 0;
    gViFlushedChanged = 0;
    gViModeChanges = 0;
    gViIsFlushed = false;

    gViRegs[39] = gViFilter[0] | (gViFilter[1] & 0x3F) << 10;
    gViRegs[38] = gViFilter[1] >> 6 | gViFilter[2] << 4;
    gViRegs[41] = gViFilter[3] | (gViFilter[4] & 0x3F) << 10;
    gViRegs[40] = gViFilter[4] >> 6 | gViFilter[5] << 4;
    gViRegs[43] = gViFilter[6] | (gViFilter[7] & 0x3F) << 10;
    gViRegs[42] = gViFilter[7] >> 6 | gViFilter[8] << 4;
    gViRegs[45] = gViFilter[9] | gViFilter[10] << 8;
    gViRegs[44] = gViFilter[11] | gViFilter[12] << 8;
    gViRegs[47] = gViFilter[13] | gViFilter[14] << 8;
    gViRegs[46] = gViFilter[15] | gViFilter[16] << 8;
    gViRegs[49] = gViFilter[17] | gViFilter[18] << 8;
    gViRegs[48] = gViFilter[19] | gViFilter[20] << 8;
    gViRegs[51] = gViFilter[21] | gViFilter[22] << 8;
    gViRegs[50] = gViFilter[23] | gViFilter[24] << 8;
    gViRegs[56] = 640;

    ReadMove();
    gViPicture.mWidth = 640;
    gViPicture.mHeight = 480;
    gViPicture.mLeft = (720 - gViPicture.mWidth) / 2;
    gViPicture.mTop = (480 - gViPicture.mHeight) / 2;
    Fit(240);
    gViPicture.mBufferWidth = 640;
    gViPicture.mBufferHeight = 480;
    gViPicture.mFromX = 0;
    gViPicture.mFromY = 0;
    gViPicture.mLineWidth = 640;
    gViPicture.mLines = 480;
    gViPicture.mFields = 0;
    config = gViRegs[1];
    gViPicture.mScan = config >> 2 & 1;
    gViPicture.mTv = config >> 8 & 3;
    tv = gViPicture.mTv == 3 ? 0 : gViPicture.mTv;
    gViPicture.mTiming = ViTimingOf((tv << 2) + gViPicture.mScan);
    gViNext[1] = config;
    gViPicture.mWordsPerLine = 40;
    gViPicture.mWordsToNext = 40;
    gViPicture.mWordsToRead = 40;
    gViPicture.mFirstPixel = 0;
    gViPicture.mBlack = true;
    gViPicture.mIs3D = false;

    OSInitThreadQueue(&gViQueue);
    gViRegs[24] = gViRegs[24] & 0x7FFF;
    gViRegs[26] = gViRegs[26] & 0x7FFF;
    gViBefore = nullptr;
    gViAfter = nullptr;
    OSSetInterruptHandler(0x18, ViInterrupt);
    OSUnmaskInterrupts(0x80);
}

void fn_8003C448() {
    BOOL enabled;
    u32 now;
    enabled = OSDisableInterrupts();
    now = gViRetraces;
    do {
        OSSleepThread(&gViQueue);
    } while (now == gViRetraces);
    OSRestoreInterrupts(enabled);
}

// Where the two fields of a buffer begin
static void FieldsOf(u32 buffer, u16 fromX, u16 fromY, u8 wordsPerLine, s32 fields, u16 top, u32* topField, u32* bottomField) {
    u32 across;
    u32 size;
    u32 other;
    across = u32(fromX) / 16;
    size = wordsPerLine << 5;
    *topField = buffer + across * 32 + size * fromY;
    *bottomField = fields == 0 ? *topField : *topField + size;
    if (top % 2 == 1) {
        other = *topField;
        *topField = *bottomField;
        *bottomField = other;
    }
    *topField &= 0x3FFFFFFF;
    *bottomField &= 0x3FFFFFFF;
}

void ViSetBuffers(ViPicture* picture, u32* topField, u32* bottomField, u32* rightTopField, u32* rightBottomField) {
    u32 isFar;
    FieldsOf(picture->mBuffer, picture->mFromX, picture->mFitFrom, picture->mWordsPerLine, picture->mFields, picture->mFitTop,
             topField, bottomField);
    if (picture->mIs3D) {
        FieldsOf(picture->mRightBuffer, picture->mFromX, picture->mFitFrom, picture->mWordsPerLine, picture->mFields,
                 picture->mFitTop, rightTopField, rightBottomField);
    }
    if (*topField < 0x1000000 && *bottomField < 0x1000000 && *rightTopField < 0x1000000 && *rightBottomField < 0x1000000)
        isFar = 0;
    else
        isFar = 1;
    if (isFar) {
        *topField >>= 5;
        *bottomField >>= 5;
        *rightTopField >>= 5;
        *rightBottomField >>= 5;
    }
    SET_NEXT(15, *topField & 0xFFFF);
    SET_NEXT(14, *topField >> 16 | picture->mFirstPixel << 8 | isFar << 12);
    SET_NEXT(19, *bottomField & 0xFFFF);
    SET_NEXT(18, *bottomField >> 16);
    if (picture->mIs3D) {
        SET_NEXT(17, *rightTopField & 0xFFFF);
        SET_NEXT(16, *rightTopField >> 16);
        SET_NEXT(21, *rightBottomField & 0xFFFF);
        SET_NEXT(20, *rightBottomField >> 16);
    }
}

void ViSetLines(u16 top, u16 height, u8 sync, u16 lines, u16 beforeOdd, u16 beforeEven, u16 afterOdd, u16 afterEven, BOOL black) {
    u16 firstBefore;
    u16 secondBefore;
    u16 firstAfter;
    u16 shown;
    u16 secondAfter;
    u16 perField;
    u16 perLine;
    if (sync >= 10) {
        perField = 1;
        perLine = 2;
    } else {
        perField = 2;
        perLine = 1;
    }
    if (top % 2 == 0) {
        firstBefore = beforeOdd + perLine * top;
        firstAfter = afterOdd + perLine * (perField * lines - height - top);
        secondBefore = beforeEven + perLine * top;
        secondAfter = afterEven + perLine * (perField * lines - height - top);
    } else {
        firstBefore = beforeEven + perLine * top;
        firstAfter = afterEven + perLine * (perField * lines - height - top);
        secondBefore = beforeOdd + perLine * top;
        secondAfter = afterOdd + perLine * (perField * lines - height - top);
    }
    shown = height / perField;
    if (black) {
        firstBefore += shown * 2 - 2;
        firstAfter += 2;
        secondBefore += shown * 2 - 2;
        secondAfter += 2;
        shown = 0;
    }
    SET_NEXT(0, sync | shown << 4);
    SET_NEXT(7, firstBefore);
    SET_NEXT(6, firstAfter);
    SET_NEXT(9, secondBefore);
    SET_NEXT(8, secondAfter);
}

static void SetInterrupt(const ViTiming* timing) {
    u16 line;
    u16 across;
    u16 odd;
    line = timing->mHalfLines / 2;
    odd = timing->mHalfLines % 2;
    across = odd ? timing->mHalfLine : u16(0);
    line++;
    across++;
    SET_NEXT(25, across);
    SET_NEXT(24, line | 0x1000);
}

static void SetClock(s32 mode) {
    u16 reg;
    reg = gViNext[54];
    if (mode != kProgressive) reg = reg & ~1;
    else reg = (reg & ~1) | 1;
    SET_NEXT(54, reg);
}

static void SetWidth(u16 from, u16 to, BOOL is3D) {
    u32 scale;
    from = is3D ? from * 2 : from;
    if (from < to) {
        scale = (256 * u32(from) + to - 1) / to;
        SET_NEXT(37, scale | 0x1000);
        SET_NEXT(56, from);
    } else {
        SET_NEXT(37, 0x100);
    }
}

static void SetAcross(const ViTiming* timing, u16 left, u16 width) {
    u32 end;
    u32 start;
    SET_NEXT(3, timing->mHalfLine);
    SET_NEXT(2, timing->mColorEnd | timing->mColorStart << 8);
    end = timing->mBlankEnd - 40 + left;
    start = timing->mBlankStart + 40 + left - (720 - width);
    SET_NEXT(5, timing->mSyncWidth | (end & 0x1FF) << 7);
    SET_NEXT(4, end >> 9 | start << 1);
}

static void SetBursts(const ViTiming* timing) {
    SET_NEXT(11, timing->mBurstStart[0] | timing->mBurstEnd[0] << 5);
    SET_NEXT(10, timing->mBurstStart[2] | timing->mBurstEnd[2] << 5);
    SET_NEXT(13, timing->mBurstStart[1] | timing->mBurstEnd[1] << 5);
    SET_NEXT(12, timing->mBurstStart[3] | timing->mBurstEnd[3] << 5);
}

static void SetReading(u16 bufferWidth, s32 fields, u16 fromX, u16 width, u8* wordsPerLine, u8* toNext, u8* toRead, u8* first) {
    *wordsPerLine = (bufferWidth + 15) / 16;
    *toNext = fields == 0 ? *wordsPerLine : u8(*wordsPerLine * 2);
    *first = fromX % 16;
    *toRead = (*first + width + 15) / 16;
    SET_NEXT(36, *toNext | *toRead << 8);
}

void fn_8003C910(const GXRenderModeObj* mode) {
    u32 reg;
    BOOL enabled;
    const ViTiming* timing;
    u32 scan;
    enabled = OSDisableInterrupts();
    if (s32(mode->mTvMode) == kProgressive) {
        gViPicture.mScan = 2;
        gViModeChanges = 1;
    } else {
        scan = mode->mTvMode & 1;
        if (gViPicture.mScan != scan) gViModeChanges = 1;
        gViPicture.mScan = scan;
    }
    gViPicture.mTv = fn_8003D268();
    gViPicture.mLeft = mode->mLeft;
    gViPicture.mTop = gViPicture.mScan == 1 ? u16(mode->mTop * 2) : mode->mTop;
    gViPicture.mWidth = mode->mShownWidth;
    gViPicture.mBufferWidth = mode->mWidth;
    gViPicture.mBufferHeight = mode->mCopiedHeight;
    gViPicture.mFields = mode->mFields;
    gViPicture.mLineWidth = gViPicture.mBufferWidth;
    gViPicture.mLines = gViPicture.mBufferHeight;
    gViPicture.mFromX = 0;
    gViPicture.mFromY = 0;
    gViPicture.mHeight = gViPicture.mScan == 2      ? gViPicture.mLines
                         : gViPicture.mFields == 0 ? u16(gViPicture.mLines * 2)
                                                    : gViPicture.mLines;
    timing = ViTimingOf(mode->mTvMode);
    gViPicture.mTiming = timing;
    Fit(timing->mLines);
    if (gViEncoder == 0) gViPicture.mTv = 3;
    SetInterrupt(timing);
    reg = gViNext[1];
    if (gViPicture.mScan == kProgressive) reg = (reg & ~4) | 4;
    else reg = (reg & ~4) | (gViPicture.mScan & 1) << 2;
    reg = (reg & ~0x300) | gViPicture.mTv << 8;
    SET_NEXT(1, reg);
    SetClock(mode->mTvMode);
    SetWidth(gViPicture.mLineWidth, gViPicture.mWidth, gViPicture.mIs3D);
    SetAcross(timing, gViPicture.mFitLeft, gViPicture.mWidth);
    SetBursts(timing);
    SetReading(gViPicture.mBufferWidth, gViPicture.mFields, gViPicture.mFromX, gViPicture.mLineWidth, &gViPicture.mWordsPerLine,
               &gViPicture.mWordsToNext, &gViPicture.mWordsToRead, &gViPicture.mFirstPixel);
    if (gViHasBuffer) {
        ViSetBuffers(&gViPicture, &gViPicture.mTopField, &gViPicture.mBottomField, &gViPicture.mRightTopField,
                     &gViPicture.mRightBottomField);
    }
    ViSetLines(gViPicture.mFitTop, gViPicture.mFitHeight, timing->mSync, timing->mLines, timing->mBeforeOdd, timing->mBeforeEven,
               timing->mAfterOdd, timing->mAfterEven, gViPicture.mBlack);
    OSRestoreInterrupts(enabled);
}

void fn_8003CFC0() {
    BOOL enabled;
    int reg;
    enabled = OSDisableInterrupts();
    gViFlushedChanged |= gViChanged;
    while (gViChanged != 0) {
        reg = FirstOf(gViChanged);
        gViFlushed[reg] = gViNext[reg];
        gViChanged &= ~BIT_OF(reg);
    }
    gViIsFlushed = true;
    OSRestoreInterrupts(enabled);
}

void fn_8003D0C4(void* pixels) {
    BOOL enabled;
    enabled = OSDisableInterrupts();
    gViPicture.mBuffer = reinterpret_cast<u32>(pixels);
    gViHasBuffer = true;
    ViSetBuffers(&gViPicture, &gViPicture.mTopField, &gViPicture.mBottomField, &gViPicture.mRightTopField,
                 &gViPicture.mRightBottomField);
    OSRestoreInterrupts(enabled);
}

void fn_8003D130(BOOL black) {
    BOOL enabled;
    const ViTiming* timing;
    enabled = OSDisableInterrupts();
    gViPicture.mBlack = black;
    timing = gViPicture.mTiming;
    ViSetLines(gViPicture.mFitTop, gViPicture.mHeight, timing->mSync, timing->mLines, timing->mBeforeOdd, timing->mBeforeEven,
               timing->mAfterOdd, timing->mAfterEven, gViPicture.mBlack);
    OSRestoreInterrupts(enabled);
}

static u32 ReadPlace() {
    u32 before;
    u32 line;
    const ViTiming* current;
    u32 across;
    current = gViPicture.mTiming;
    line = gViRegs[22] & 0x7FF;
    do {
        before = line;
        across = gViRegs[23] & 0x7FF;           // the game's compiler swaps these two reads
        line = gViRegs[22] & 0x7FF;
    } while (before != line);
    return (line - 1) * 2 + (across - 1) / current->mHalfLine;
}

u32 ViIsFirstHalf() {
    const ViTiming* timing;
    u32 halfLines;
    u32 config;
    u32 tv;
    if (gViRegs[54] & 1) {
        timing = ViTimingOf(2);
    } else {
        config = gViRegs[1];
        tv = (config >> 8 & 3) * 4;
        tv += config >> 2 & 1;
        timing = ViTimingOf(tv);
    }
    halfLines = timing->mHalfLines;
    return ReadPlace() < halfLines ? 1 : 0;
}

u32 fn_8003D268() { return *reinterpret_cast<u32*>(0x800000CC); }

u32 fn_8003D274() {
    BOOL enabled;
    u32 status;
    enabled = OSDisableInterrupts();
    status = gViRegs[55] & 3;
    OSRestoreInterrupts(enabled);
    return status & 1;
}
