#pragma once

#include "types.h"

// (0x7FD40CF0 to 0x7FD4124B) The pixels that materials name: files with many pictures, each found by a 20-byte number (as long
// as a SHA-1 of it, a guess), so that models share them.

struct ImageHash {
    u8 mBytes[20];
};
CHECK_SIZEOF(ImageHash, 20);

struct ImageList {
    enum { kTwice = 0x02000000 };

    struct Item {
        ImageHash mHash;
        u32 mPlace;                 // +0x14: in the pixels, with kTwice in it when it is twice as large as the material says
    };

    u32 x00_;
    u32 mCount;
    Item mItems[1];                 // +0x08: mCount of them
};
CHECK_OFFSETOF(ImageList, mItems[0].mPlace, 0x1C);

struct ImageBank {
    u8 mUsed;
    u32 mOwned;                     // +0x04: the two are freed with it; nothing sets it
    u8* mPixels;                    // +0x08
    const ImageList* mList;
    char mName[0x40];               // +0x10
};
CHECK_OFFSETOF(ImageBank, mName, 0x10);
CHECK_SIZEOF(ImageBank, 0x50);
extern ImageBank gImageBanks[32];               // 7FE0B948

// Somebody who wants to know about some pictures whenever a bank with them is there.
typedef void (*ImageFound)(const ImageHash* image, u8* pixels);
extern ImageHash gImagesWanted[4];              // 7FE0C348
extern u8 lbl_80096238;                         // how many of them
extern ImageFound lbl_8009623C;

void fn_7FD40CF0();                                             // forgets everything
u32 fn_7FD40D34(const char* name, const ImageList* list, u8* pixels);       // its number, 0 if the list is empty or no room is left
void fn_7FD40DF8(u32 bank);
u8* fn_7FD40E68(const ImageHash* image, bool* twice);           // its pixels, null if it isn't there
void fn_7FD40F38(ImageFound function);
void fn_7FD40F40(const ImageHash* image);                       // adds one to those wanted
void fn_7FD40FDC(const ImageBank* bank);                        // calls the function for them
const char* fn_7FD410A0(const ImageHash* image);                // as text, until the next call
