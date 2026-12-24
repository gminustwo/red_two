#pragma once

#include "types.h"

// The console library's movie pictures (THP): one JPEG each, unpacked 16 lines at a time in the locked cache.

struct THPHuffman {
    u8 mSymbols[32];        // what the next five bits of the stream stand for, 0xFF: the code is longer
    u8 mLengths[32];        // how many of them the code takes
    u8* mValues;            // 0x40, the symbols in the order of their codes; they stay in the file
    s32 mHighest[18];       // 0x44, by length: the highest code; the last one ends every search
    s32 mOffset[18];        // 0x8C, by length: added to a code gives its place in mValues
    s32 xd4_;
    u8* mCounts;            // 0xD8, in the file: how many codes there are of each length from 1 to 16
    s8* mSizes;             // 0xDC, the lengths of all codes, a 0 behind them
    s32* mCodes;            // 0xE0, all codes
    s32 mNumCodes;
    u16 mNumValues;         // 0xE8
    u8 xea_[2];
};
CHECK_SIZEOF(THPHuffman, 0xEC);
CHECK_OFFSETOF(THPHuffman, mOffset, 0x8C);

struct THPComponent {       // Y, U and V
    u8 mId;
    u8 mColumns;            // sampling factors
    u8 mRows;
    u8 mQuantizer;          // 0x3
    u8 mDcTable;
    u8 mAcTable;
    s16 mLastDc;            // 0x6, each block only holds the difference
    s32 mWidth;             // 0x8, in the picture, all in pixels
    s32 mHeight;
    u8* mPlane;             // 0x10, its place in the work memory; the lines go to the planes of the decoder instead
    s32 mBlocksWide;        // 0x14, in a macroblock
    s32 mBlocksHigh;
    s32 mNumBlocks;         // 0x1C
    s32 mPixelsWide;
    s32 mBlockRows;         // 0x24, in the picture
    s32 mBlockColumns;
};
CHECK_SIZEOF(THPComponent, 0x2C);

struct THPDecoder {
    union {
        u32* mStream;       // the word that mWord was read from
        u8* mBytes;         // while the headers are read
    };
    u32 mWord;
    u32 mBit;               // 0x8, the next bit of mWord, 1 to 32; 33: none left
    u8* mFile;
    s16* mBlocks[16];       // 0x10, 64 coefficients each; six are used: four Y, U and V
    u16 mPictureWidth;      // 0x50, as the player says
    u16 mPictureHeight;
    u8 x54_[0x18];
    u8* mPacked;            // 0x6C, the codes behind the headers
    u16 mWidth;             // 0x70, as the file says
    u16 mHeight;
    u16 mScanWidth;         // 0x74, the player's again
    u16 mScanHeight;
    u8 mHasHuffman;         // 0x78, a bit for each table
    u8 mHasQuantizer;
    u8 mMostColumns;        // 0x7A, of the components' sampling factors
    u8 mMostRows;
    u8 mNumComponents;      // 0x7C, 1 or 3
    u8 x7d_[0xB];
    THPHuffman mHuffman[4];         // 0x88
    f32 mQuantizers[4][64];         // 0x438
    THPComponent mComponents[3];    // 0x838
    u8 mBlockOwners[16];            // 0x8BC, the component of each block of a macroblock
    u16 mMacroblocksPerRow;         // 0x8CC
    u16 mNumBlocks;                 // 0x8CE, in a macroblock
    u16 mMacroblockRows;
    u16 x8d2_;
    u16 mLinesPerRow;               // 0x8D4
    u8 x8d6_[0x12];
    u16 x8e8_;
    u16 mFirstLine;                 // 0x8EA, always 0
    u16 x8ec_;
    u16 mLine;                      // 0x8EE
    u8* mPlanes[3];         // 0x8F0, where the next lines of Y, U and V go
    u16 mRestartInterval;   // 0x8FC, in macroblocks
    u16 mUntilRestart;
    u8 mRestarts;           // 0x900
    u8 x901_[3];
    u8* mWork;              // 0x904, the first free byte of the work memory
    u8 x908_[0x18];
};
CHECK_OFFSETOF(THPDecoder, mQuantizers, 0x438);
CHECK_OFFSETOF(THPDecoder, mComponents, 0x838);
CHECK_OFFSETOF(THPDecoder, mMacroblocksPerRow, 0x8CC);
CHECK_OFFSETOF(THPDecoder, mPlanes, 0x8F0);
CHECK_OFFSETOF(THPDecoder, mWork, 0x904);
CHECK_SIZEOF(THPDecoder, 0x920);

struct ThpPicture {                 // what the decoder wants to know of it
    u16 mWidth;
    u16 mHeight;
    u8 x04_;
    u8 x05_[0x17];
};
struct ThpInfo {
    u32 mMostBytes;                 // of a packed picture, a guess: is added to the work memory
    u16 mWidth;
    u16 mHeight;
    u8 mSampling;                   // +0x08: 4 for 4:2:0, the only one it knows
};
CHECK_SIZEOF(ThpInfo, 0xC);

// Small variables of the decoder (Sdk/THPMacroblocks and the part of the file before it), 32 bytes apart in the game.
extern THPHuffman* gThpDcY;         // 80096900
extern THPHuffman* gThpDcU;
extern THPHuffman* gThpDcV;
extern THPHuffman* gThpAcY;
extern THPHuffman* gThpAcU;         // 80096980
extern THPHuffman* gThpAcV;
extern u8* gThpPlane;               // 800969C0, for the transforms: the lines in the locked cache,
extern u32 gThpWidth;               // their width
extern f32* gThpQuantizer;          // and the quantizers

extern u8* gThpLines512[3];          // set by THPInit: Y, U and V of 16 lines in the locked cache
extern u8* gThpLines640[3];

#ifndef THP_OWN_ORDER       // its own file defines it without `extern`, which this compiler needs to put it with the constants
extern const u8 kThpOrder[80];      // 80061EB0, the zigzag order of the coefficients
#endif

void THPInit();
u32 fn_800547A4(const ThpInfo* info, u16 height);       // how much memory it needs to work in; 0: can't unpack it
// Reads the headers of a picture. Null if it can't, with the reason in `error`
THPDecoder* fn_8005481C(const ThpPicture* picture, u8* error, void* work, const void* data, const ThpInfo* info);
void fn_80055DA0(THPDecoder* decoder, u8* y, u8* u, u8* v);             // unpacks the picture, 512 wide,
void fn_80055E30(THPDecoder* decoder, u8* y, u8* u, u8* v);             // 640,
void fn_80055EC0(THPDecoder* decoder, u8* y, u8* u, u8* v, u32 width);  // or as wide as told
void fn_80054500(THPDecoder* decoder);                  // before the first row: the quick Huffman tables
void fn_80055F60(THPDecoder* decoder);                  // 16 lines of a picture 512 wide
void THPRow640(THPDecoder* decoder);                    // 80057970, 16 lines of a picture 640 wide
void THPRow(THPDecoder* decoder, u32 width);            // 80059380, of any width
void THPReadBlockY(THPDecoder* decoder, s16* block);    // 8005AD80
void THPReadBlockU(THPDecoder* decoder, s16* block);
void THPReadBlockV(THPDecoder* decoder, s16* block);
// The inverse transform that the rows expand for each block (80055F60 does the same) is in Sdk/THPCosine.hpp.
