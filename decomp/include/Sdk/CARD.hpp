#pragma once

#include "types.h"

// The SDK's memory card functions, as far as the game uses them.

enum {
    kCardReady = 0,
    kCardBusy = -1,
    kCardWrongDevice = -2,
    kCardNoCard = -3,
    kCardNoFile = -4,
    kCardIoError = -5,
    kCardBroken = -6,
    kCardExists = -7,
    kCardNoEntry = -8,
    kCardNoSpace = -9,
    kCardNoPermission = -10,
    kCardLimit = -11,
    kCardNameTooLong = -12,
    kCardEncoding = -13,
    kCardCanceled = -14,
    kCardFatal = -128
};

struct CARDFileInfo {
    s32 mSlot;
    s32 mNumber;            // +0x04
    s32 mOffset;
    s32 mLength;
    u16 mBlock;
};
CHECK_SIZEOF(CARDFileInfo, 0x14);

struct CARDStat {
    char mFileName[32];
    u32 mLength;            // +0x20
    u32 mTime;
    u8 mGameName[4];        // +0x28
    u8 mCompany[2];
    u8 mBannerFormat;       // +0x2E: 1 for colors with a palette, 4 for icons back and forth
    u32 mIconAt;            // +0x30: where the pictures are in the file
    u16 mIconFormat;        // +0x34: two bits for each of 8 icons
    u16 mIconSpeed;         // +0x36
    u32 mCommentAt;         // +0x38
    u32 mBannerAt;          // +0x3C: here and below 0xFFFFFFFF for none
    u32 mBannerPaletteAt;
    u32 mIconsAt[8];        // +0x44
    u32 mIconPaletteAt;     // +0x64
    u32 mDataAt;            // +0x68: what comes after the pictures
};
CHECK_OFFSETOF(CARDStat, mIconAt, 0x30);
CHECK_SIZEOF(CARDStat, 0x6C);

void CARDInit();
s32 CARDProbeEx(s32 slot, s32* megabits, s32* sectorSize);
s32 CARDMount(s32 slot, void* workArea, void (*detached)(s32 slot, s32 result));
s32 CARDUnmount(s32 slot);
s32 CARDCheck(s32 slot);
s32 CARDFormat(s32 slot);
s32 CARDFreeBlocks(s32 slot, s32* bytes, s32* files);
s32 CARDOpen(s32 slot, const char* name, CARDFileInfo* file);
s32 CARDClose(CARDFileInfo* file);
s32 CARDCreate(s32 slot, const char* name, u32 size, CARDFileInfo* file);
s32 CARDDelete(s32 slot, const char* name);
s32 CARDRead(CARDFileInfo* file, void* data, s32 size, s32 offset);
s32 CARDWrite(CARDFileInfo* file, const void* data, s32 size, s32 offset);
s32 CARDGetStatus(s32 slot, s32 number, CARDStat* stat);
s32 CARDSetStatus(s32 slot, s32 number, const CARDStat* stat);
