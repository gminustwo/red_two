#ifdef __MWERKS__
#define THP_OWN_ORDER
#endif
#include "Sdk/THP.hpp"

#include "Sdk/OS.hpp"
#include "Sdk/THPCosine.hpp"

// The first half of the THP decoder: a picture's headers, those of a baseline JPEG file, and the loops over its rows of
// macroblocks. The second half is Sdk/THPMacroblocks.

enum {                          // the reasons why a picture can't be unpacked
    kFine = 0,
    kBadStart = 3,              // no 0xFF, or not "JFIF"
    kHasThumbnail = 7,
    kBadLength = 8,
    kBadPrecision = 10,
    kUnknownMarker = 11,
    kBadComponents = 12,
    kNoHuffmanTable = 15,
    kTooManyBlocks = 17
};

enum { kMarker = 0xFF, kQuickBits = 5, kMostCodeLength = 16, kNoWord = 33, kBlockSize = 64 * sizeof(s16), kMostBlocks = 16 };

// The next two bytes of the file
#define WORD(at) u16((at)[0] << 8 | (at)[1])
#define READ_WORD(to) (to = WORD(decoder->mBytes), decoder->mBytes += 2)

#ifdef __MWERKS__
#define SET_GQR(number, value) { asm { li r3, value; oris r3, r3, value; mtspr number, r3 } }
#else
#define SET_GQR(number, value) __builtin_ppc_mtspr(number, (value) << 16 | (value))
#endif

// JPEG's zigzag order, with a row more, which broken files run into
const u8 kThpOrder[80] = {
     0,  1,  8, 16,  9,  2,  3, 10, 17, 24, 32, 25, 18, 11,  4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13,  6,  7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
    63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63, 63,
};

// AAN's factors of the cosine transform
static const f64 kScales[8] = {1.0, 1.3870398998260498, 1.3065630197525024, 1.1758755445480347,
                               1.0, 0.78569495677948, 0.5411961078643799, 0.27589938044548035};

void SetUpBlocks(THPDecoder* decoder);
u8 ReadStart(THPDecoder* decoder);
u8 SkipSegment(THPDecoder* decoder);
u8 ReadFrame(THPDecoder* decoder);
u8 ReadQuantizers(THPDecoder* decoder);
u8 ReadHuffman(THPDecoder* decoder);
u8 ReadScan(THPDecoder* decoder);
u8 ListSizes(THPDecoder* decoder, u8 table, const u8* counts);
u8 ListCodes(THPDecoder* decoder, u8 table);
u8 FindHighest(THPDecoder* decoder, u8 table);
u8 SetUpScan(THPDecoder* decoder);
u8 ReadRestartInterval(THPDecoder* decoder);

void fn_80054500(THPDecoder* decoder) {
    // The bits are read a word at a time from here on.
    u32* const word = reinterpret_cast<u32*>(u32(decoder->mStream) & ~3);
    const u32 odd = u32(decoder->mStream) & 3;
    if (decoder->mBit != kNoWord)
        decoder->mBit -= (3 - odd) * 8;
    else
        decoder->mBit = odd * 8 + 1;
    decoder->mStream = word;
    decoder->mWord = *word;

    for (u32 i = 0; i < 4; i++) {
        if (!(decoder->mHasHuffman & 1 << i)) continue;
        for (u32 bits = 0; bits < 1 << kQuickBits; bits++) {
            decoder->mHuffman[i].mSymbols[bits] = 0xFF;
            for (u32 more = 0; more < kQuickBits; more++) {
                const s32 code = bits >> (kQuickBits - 1 - more);
                if (code <= decoder->mHuffman[i].mHighest[more + 1]) {
                    decoder->mHuffman[i].mSymbols[bits] =
                        decoder->mHuffman[i].mValues[u32(code + decoder->mHuffman[i].mOffset[more + 1])];
                    decoder->mHuffman[i].mLengths[bits] = more + 1;
                    more = 99;
                }
            }
        }
    }

    u32 dcY = decoder->mComponents[0].mDcTable * 2;
    u32 dcU = decoder->mComponents[1].mDcTable * 2;
    u32 dcV = decoder->mComponents[2].mDcTable * 2;
    u32 acY = decoder->mComponents[0].mAcTable * 2 + 1;
    u32 acU = decoder->mComponents[1].mAcTable * 2 + 1;
    u32 acV = decoder->mComponents[2].mAcTable * 2 + 1;
    gThpDcY = &decoder->mHuffman[dcY];
    gThpDcU = &decoder->mHuffman[dcU];
    gThpDcV = &decoder->mHuffman[dcV];
    gThpAcY = &decoder->mHuffman[acY];
    gThpAcU = &decoder->mHuffman[acU];
    gThpAcV = &decoder->mHuffman[acV];
}

u32 fn_800547A4(const ThpInfo* info, u16 height) {
    u32 size = info->mMostBytes + 0x4028;
    if (info->mSampling != 4) {
        OSReport("ERROR: THP only supports 4:2:0!!!\n");
        return 0;
    }
    size += info->mWidth * height + info->mWidth / 2 * (height / 2) * 2;
    return size;
}

THPDecoder* fn_8005481C(const ThpPicture* picture, u8* error, void* work, const void* data, const ThpInfo*) {
    u8 trouble, done;
    THPDecoder* decoder = static_cast<THPDecoder*>(work);
    DCZeroRange(decoder, sizeof(THPDecoder));
    decoder->mWork = reinterpret_cast<u8*>(decoder);
    decoder->mWork += sizeof(THPDecoder);
    decoder->mPictureWidth = picture->mWidth;
    decoder->mPictureHeight = picture->mHeight;
    decoder->mBytes = decoder->mPacked;
    decoder->mBit = kNoWord;
    decoder->x8ec_ = 0;
    decoder->mLine = 0;
    decoder->x8d2_ = 0;
    decoder->x8e8_ = 0;
    decoder->mFirstLine = 0;
    decoder->x7d_[0] = 0;
    decoder->mFile = static_cast<u8*>(const_cast<void*>(data));
    SetUpBlocks(decoder);
    decoder->mBytes = decoder->mFile;

    done = 0;
    do {
        if (*decoder->mBytes++ != kMarker) goto badStart;
        while (*decoder->mBytes == kMarker) decoder->mBytes++;

        u8* const at = decoder->mBytes;
        decoder->mBytes = at + 1;
        const u8 marker = *at;
        if (marker <= 0xD7) {
            if (marker == 0xC4) {
                if ((trouble = ReadHuffman(decoder)) != 0) goto failed;
            } else if (marker == 0xC0) {
                if ((trouble = ReadFrame(decoder)) != 0) goto failed;
            } else {
                *error = kUnknownMarker;
                return nullptr;
            }
        } else if (marker >= 0xD8 && marker <= 0xDF) {
            if (marker == 0xDD) {
                ReadRestartInterval(decoder);
            } else if (marker == 0xDB) {
                if ((trouble = ReadQuantizers(decoder)) != 0) goto failed;
            } else if (marker == 0xDA) {
                if ((trouble = ReadScan(decoder)) != 0) goto failed;
                done = 1;
                decoder->mPacked = decoder->mBytes;
            } else if (marker != 0xD8) {
                *error = kUnknownMarker;
                return nullptr;
            }
        } else if (marker >= 0xE0) {
            if (marker == 0xE0) {
                if ((trouble = ReadStart(decoder)) != 0) goto failed;
            } else if (marker >= 0xE1 && marker <= 0xEF) {
                SkipSegment(decoder);
            } else if (marker == 0xFE) {                    // a comment
                u32 length = decoder->mBytes[0] << 8 | decoder->mBytes[1];
                decoder->mBytes += 2;
                for (u32 i = 0; i < length - 2; i++) decoder->mBytes++;
            } else {
                *error = kUnknownMarker;
                return nullptr;
            }
        }
    } while (!done);
    *error = kFine;
    return decoder;

badStart:
    *error = kBadStart;
    goto none;
failed:
    *error = trouble;
none:
    return nullptr;
}

void SetUpBlocks(THPDecoder* decoder) {
    u8* block = reinterpret_cast<u8*>((u32(decoder->mWork) + 31) & ~31);
    decoder->mWork = block + kMostBlocks * kBlockSize;
    for (u8 i = 0; i < kMostBlocks; i++) {
        decoder->mBlocks[i] = reinterpret_cast<s16*>(block);
        block += kBlockSize;
    }
}

u8 ReadStart(THPDecoder* decoder) {
    char id[5] = "JFIF";
    u16 length;
    READ_WORD(length);
    int i;
    for (i = 0; i < 5; i++) {
        if (*decoder->mBytes++ != u8(id[i])) return kBadStart;
    }
    decoder->mBytes += 2;               // the version
    decoder->mBytes++;                          // the unit of the two that follow
    for (i = 0; i < 4; i++) decoder->mBytes++;
    const u8 width = *decoder->mBytes++;
    const u8 height = *decoder->mBytes++;
    if (width != 0 || height != 0) return kHasThumbnail;
    if (length + 4u != u32(decoder->mBytes - decoder->mFile)) return kBadLength;
    return kFine;
}

u8 SkipSegment(THPDecoder* decoder) {
    const u16 length = WORD(decoder->mBytes);
    for (u32 i = 0; i < length; i++) decoder->mBytes++;
    return kFine;
}

u8 ReadFrame(THPDecoder* decoder) {
    u8 i;
    decoder->mBytes += 2;
    if (*decoder->mBytes++ != 8) return kBadPrecision;
    READ_WORD(decoder->mHeight);
    READ_WORD(decoder->mWidth);
    decoder->mNumComponents = *decoder->mBytes++;
    if (decoder->mNumComponents != 3 && decoder->mNumComponents != 1) return kBadComponents;

    for (i = 0; i < decoder->mNumComponents; i++) {
        decoder->mComponents[i].mId = *decoder->mBytes++;
        const u8 factors = *decoder->mBytes++;
        decoder->mComponents[i].mColumns = factors >> 4;
        decoder->mComponents[i].mRows = factors & 0xF;
        decoder->mComponents[i].mQuantizer = *decoder->mBytes++;
    }

    decoder->mMostColumns = 1;
    decoder->mMostRows = 1;
    for (i = 0; i < decoder->mNumComponents; i++) {
        THPComponent* const component = &decoder->mComponents[i];
        decoder->mMostColumns = decoder->mMostColumns > component->mColumns ? decoder->mMostColumns : component->mColumns;
        decoder->mMostRows = decoder->mMostRows > component->mRows ? decoder->mMostRows : component->mRows;
    }

    const int rows = (decoder->mMostRows * 8 - 1 + decoder->mHeight) / (decoder->mMostRows * 8);
    decoder->mLinesPerRow = (rows - 1 + decoder->mHeight) / rows;
    u8 k;
    for (k = 0; k < decoder->mNumComponents; k++) {
        decoder->mComponents[k].mWidth =
            (decoder->mMostColumns - 1 + decoder->mWidth * decoder->mComponents[k].mColumns) / decoder->mMostColumns;
        decoder->mComponents[k].mHeight =
            (decoder->mMostRows - 1 + decoder->mHeight * decoder->mComponents[k].mRows) / decoder->mMostRows;
    }
    return kFine;
}

u8 ReadQuantizers(THPDecoder* decoder) {
    u16 column;
    f32 values[64];
    u16 length;
    u8 number;
    u16 row, i;
    READ_WORD(length);
    length -= 2;
    do {
        number = *decoder->mBytes++;
        for (i = 0; i < 64; i++) values[kThpOrder[i]] = *decoder->mBytes++;
        decoder->mHasQuantizer |= 1 << number;
        // The transform leaves these factors to the quantizers.
        i = 0;
        for (row = 0; row < 8; row++) {
            for (column = 0; column < 8; column++) {
                decoder->mQuantizers[number][i] = values[i] * kScales[row] * kScales[column];
                i++;
            }
        }
        length -= 65;
    } while (length);
    return kFine;
}

u8 ReadHuffman(THPDecoder* decoder) {
    u8 kind, id;
    u8 number;
    u16 length;
    u16 total;
    u8 which;
    u8 trouble;
    u8 i;
    u8* counts;
    READ_WORD(length);
    length -= 2;
    do {
        which = *decoder->mBytes++;
        total = 0;
        kind = which >> 4;
        id = which & 0xF;
        number = (id << 1) + kind;
        counts = decoder->mBytes;
        for (i = 0; i < kMostCodeLength; i++) total += *decoder->mBytes++;
        decoder->mHuffman[number].mCounts = counts;
        decoder->mHuffman[number].mValues = decoder->mBytes;
        decoder->mHuffman[number].mNumValues = total;
        decoder->mBytes += total;
        if (trouble = ListSizes(decoder, number, counts)) return trouble;
        if (trouble = ListCodes(decoder, number)) return trouble;
        FindHighest(decoder, number);
        length -= total + 17;
        decoder->mHasHuffman |= 1 << number;
    } while (length);
    return kFine;
}

u8 ReadScan(THPDecoder* decoder) {
    decoder->mBytes += 2;
    const u8 count = *decoder->mBytes++;
    if (count != decoder->mNumComponents) return kBadComponents;
    for (u8 i = 0; i < count; i++) {
        decoder->mBytes++;                                          // the component's number
        const u8 tables = *decoder->mBytes++;
        decoder->mComponents[i].mDcTable = tables >> 4;
        decoder->mComponents[i].mAcTable = tables & 0xF;
        if (!(decoder->mHasHuffman & 1 << (tables >> 4))) return kNoHuffmanTable;
        if (!(decoder->mHasHuffman & 1 << ((tables & 0xF) + 1))) return kNoHuffmanTable;
        decoder->mScanWidth = decoder->mPictureWidth;
        decoder->mScanHeight = decoder->mPictureHeight;
        u16 lines, width, high;
        width = decoder->mComponents[i].mWidth;
        lines = (decoder->mLinesPerRow - 1 + decoder->mScanHeight) / decoder->mLinesPerRow;
        lines += decoder->mScanHeight % decoder->mLinesPerRow == 0 ? 0 : 1;
        high = lines * decoder->mLinesPerRow;
        lines = high >> (decoder->mMostRows - decoder->mComponents[i].mRows);
        decoder->mComponents[i].mPlane = decoder->mWork;
        decoder->mWork += width * lines;
    }
    decoder->mBytes += 3;
    return SetUpScan(decoder);
}

u8 ListSizes(THPDecoder* decoder, u8 number, const u8* counts) {
    long at;
    long size;
    long i;
    long left;
    s32 total;
    total = 0;
    for (i = 1; i <= kMostCodeLength; i++) total += counts[i - 1];
    decoder->mHuffman[number].mSizes = reinterpret_cast<s8*>(decoder->mWork);
    at = 0;
    decoder->mWork += total + 1;
    for (size = 1; size <= kMostCodeLength; size++) {
        left = counts[size - 1];
        while (left-- != 0) {
            decoder->mHuffman[number].mSizes[at] = size;
            at++;
        }
    }
    decoder->mHuffman[number].mSizes[at] = 0;
    decoder->mHuffman[number].mNumCodes = at;
    return kFine;
}

u8 ListCodes(THPDecoder* decoder, u8 number) {
#define TABLE decoder->mHuffman[number]
    s32 size, at;
    size = TABLE.mSizes[0];
    at = 0;
    while (TABLE.mSizes[at]) {
        while (size == TABLE.mSizes[at]) at++;
        size++;
    }
    TABLE.mCodes = reinterpret_cast<s32*>(decoder->mWork);
    decoder->mWork += at * sizeof(s32);
    at = 0;
    s32 code = 0;
    size = TABLE.mSizes[0];
    while (TABLE.mSizes[at]) {
        while (size == TABLE.mSizes[at]) {
            TABLE.mCodes[at++] = code;
            code++;
        }
        code <<= 1;
        size++;
    }
    return kFine;
#undef TABLE
}

u8 FindHighest(THPDecoder* decoder, u8 number) {
    THPHuffman* const table = &decoder->mHuffman[number];
    s32 at = 0;
    for (s32 size = 1; size <= kMostCodeLength; size++) {
        if (table->mCounts[size - 1]) {
            table->mOffset[size] = at - table->mCodes[at];
            at += table->mCounts[size - 1];
            table->mHighest[size] = table->mCodes[at - 1];
        } else {
            table->mHighest[size] = -1;
            table->mOffset[size] = -1;
        }
    }
    table->mHighest[17] = 0xFFFFF;
    return kFine;
}

u8 SetUpScan(THPDecoder* decoder) {
    decoder->mMacroblocksPerRow = (decoder->mMostColumns * 8 - 1 + decoder->mWidth) / (decoder->mMostColumns * 8);
    decoder->mMacroblockRows = (decoder->mMostRows * 8 - 1 + decoder->mHeight) / (decoder->mMostRows * 8);
    decoder->mNumBlocks = 0;
    for (u32 i = 0; i < decoder->mNumComponents; i++) {
        THPComponent* const component = &decoder->mComponents[i];
        component->mBlockColumns =
            (decoder->mMostColumns * 8 - 1 + decoder->mWidth * component->mColumns) / (decoder->mMostColumns * 8);
        component->mBlockRows = (decoder->mMostRows * 8 - 1 + decoder->mHeight * component->mRows) / (decoder->mMostRows * 8);
        component->mBlocksWide = component->mColumns;
        component->mBlocksHigh = component->mRows;
        component->mNumBlocks = component->mBlocksWide * component->mBlocksHigh;
        component->mPixelsWide = component->mBlocksWide * 8;
        s32 left = component->mNumBlocks;
        if (decoder->mNumBlocks + left > kMostBlocks) return kTooManyBlocks;
        while (left-- > 0) decoder->mBlockOwners[decoder->mNumBlocks++] = i;
        if (decoder->mNumBlocks > 6) {
            OSReport("THP does not support anything other than 4:2:0!\n");
            return kFine;
        }
        component->mLastDc = 0;
    }
    return kFine;
}

u8 ReadRestartInterval(THPDecoder* decoder) {
    decoder->mRestarts = 1;
    decoder->mBytes += 2;
    READ_WORD(decoder->mRestartInterval);
    decoder->mUntilRestart = decoder->mRestartInterval;
    return kFine;
}

#define UNPACK(row)                                             \
    decoder->mPlanes[0] = y;                                    \
    decoder->mPlanes[1] = u;                                    \
    decoder->mPlanes[2] = v;                                    \
    SET_GQR(917, 7);                                            \
    SET_GQR(918, 0x3D04);                                       \
    fn_80054500(decoder);                                       \
    while (decoder->mLine < decoder->mFirstLine + decoder->mScanHeight) { \
        row;                                                    \
        decoder->mLine += decoder->mLinesPerRow;                \
    }

void fn_80055DA0(THPDecoder* decoder, u8* y, u8* u, u8* v) { UNPACK(fn_80055F60(decoder)) }

void fn_80055E30(THPDecoder* decoder, u8* y, u8* u, u8* v) { UNPACK(THPRow640(decoder)) }

void fn_80055EC0(THPDecoder* decoder, u8* y, u8* u, u8* v, u32 width) { UNPACK(THPRow(decoder, width)) }

// Sixteen lines of a picture 512 wide, macroblock by macroblock, in the locked cache and from there to the planes
void fn_80055F60(THPDecoder* decoder) {
    u8 column;
    u32 left;
    LCQueueWait(3);
    for (column = 0; column < decoder->mMacroblocksPerRow; column++) {
        THPReadBlockY(decoder, decoder->mBlocks[0]);
        THPReadBlockY(decoder, decoder->mBlocks[1]);
        THPReadBlockY(decoder, decoder->mBlocks[2]);
        THPReadBlockY(decoder, decoder->mBlocks[3]);
        THPReadBlockU(decoder, decoder->mBlocks[4]);
        THPReadBlockV(decoder, decoder->mBlocks[5]);

        gThpPlane = gThpLines512[0];
        gThpWidth = 512;
        left = column * 16;
        gThpQuantizer = decoder->mQuantizers[decoder->mComponents[0].mQuantizer];
        Transform(decoder->mBlocks[0], left);
        Transform(decoder->mBlocks[1], left + 8);
        TransformLow(decoder->mBlocks[2], left);
        TransformLow(decoder->mBlocks[3], left + 8);

        gThpPlane = gThpLines512[1];
        gThpWidth = 256;
        left /= 2;
        gThpQuantizer = decoder->mQuantizers[decoder->mComponents[1].mQuantizer];
        Transform(decoder->mBlocks[4], left);

        gThpPlane = gThpLines512[2];
        gThpQuantizer = decoder->mQuantizers[decoder->mComponents[2].mQuantizer];
        Transform(decoder->mBlocks[5], left);

        if (decoder->mRestarts) {
            if (--decoder->mUntilRestart == 0) {
                decoder->mUntilRestart = decoder->mRestartInterval;
                // The codes go on at the next byte.
                decoder->mBit = ((decoder->mBit + 6) & ~7) + 1;
                if (decoder->mBit > kNoWord) decoder->mBit = kNoWord;
                decoder->mComponents[0].mLastDc = 0;
                decoder->mComponents[1].mLastDc = 0;
                decoder->mComponents[2].mLastDc = 0;
            }
        }
    }

    LCStoreData(decoder->mPlanes[0], gThpLines512[0], 512 * 16);
    LCStoreData(decoder->mPlanes[1], gThpLines512[1], 256 * 8);
    LCStoreData(decoder->mPlanes[2], gThpLines512[2], 256 * 8);
    decoder->mPlanes[0] += 512 * 16;
    decoder->mPlanes[1] += 256 * 8;
    decoder->mPlanes[2] += 256 * 8;
}
