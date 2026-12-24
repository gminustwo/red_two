#pragma once

#include "Sdk/GX.hpp"
#include "types.h"

// The messages that lie over the game: disc and memory card trouble, and the question about progressive scan. Their
// texts are pictures in the program itself, so that they show without the disc.

enum OverlayAction {
    kOverlayNone,
    kOverlayRetry,
    kOverlayContinue,               // without saving
    kOverlayWarn,                   // that there will be no saving
    kOverlayManage,                 // leaves the game for the console's own memory card menu
    kOverlayAskFormat,
    kOverlayFormat,
    kOverlayOverwrite,
    kOverlayYes,
    kOverlayNo
};

// A line of a message, from top to bottom; the list ends with one without a picture.
struct OverlayItem {
    enum {
        kUp = 0x01,                 // where the stick leads
        kDown = 0x02,
        kRight = 0x04,
        kLeft = 0x08,
        kCanMove = 0x0F,
        kLeftAligned = 0x10,        // with the longest of these lines in the middle
        kLeftHalf = 0x20,
        kRightHalf = 0x40,
        kSameLine = 0x80            // the next one is beside it
    };

    const u8* mPicture;
    s8 mGap;                        // +0x04: pixels below it
    s32 mAction;                    // +0x08: what it does when chosen; 0 for plain text
    u8 mFlags;                      // +0x0C
};
CHECK_SIZEOF(OverlayItem, 0x10);

struct OverlayTexture {
    GXTexObj mTexture;
    u8* mPixels;                    // +0x20
    u16 mWidth;                     // +0x24
    u16 mHeight;                    // +0x26
};
CHECK_SIZEOF(OverlayTexture, 0x28);

// Whether to use progressive scan, asked once at the start.
struct OverlayQuestion {
    bool mMayAsk;
    bool mAsking;                   // +0x01
    bool mAsked;                    // +0x02
    bool mCable;                    // +0x03: the one that progressive scan needs
    bool mWasProgressive;           // +0x04
    bool mProgressive;              // +0x05: the answer
    u8 mLastChosen;                 // +0x06
    f32 mTimeLeft;                  // +0x08: seconds to answer
};
CHECK_SIZEOF(OverlayQuestion, 0xC);

struct Overlay {
    enum { kMaxItems = 5 };
    enum Mode { kPlay, kLoading, kPaused, kOther };
    enum Memory { kSpareMemory, kFrameMemory, kHeap };      // where the pictures go; the first two are guesses

    s32 mMode;                      // +0x000: set by OverlaySetMode
    bool mOpen;                     // +0x004
    s32 mMemory;                    // +0x008
    u8* mBuffer;                    // +0x00C: for kSpareMemory
    u32 mBufferSize;                // +0x010
    u32 mBufferUsed;                // +0x014
    s32 mDiscStatus;                // +0x018: the SDK's
    bool mDiscTrouble;              // +0x01C
    s32 mCardStatus;                // +0x020
    bool mCardTrouble;              // +0x024
    OverlayQuestion mQuestion;      // +0x028
    const OverlayItem* mItems;      // +0x034
    const OverlayItem* mNextItems;  // +0x038: when the old ones have faded out
    OverlayTexture mTextures[kMaxItems];    // +0x03C
    u8 mChosen;                     // +0x104
    f32 mFade;                      // +0x108: 1 for all there
    f32 mItemsFade;                 // +0x10C: 1 for all gone
    f32 mBusyFade;                  // +0x110: of the picture for a busy memory card
};
CHECK_OFFSETOF(Overlay, mQuestion, 0x28);
CHECK_OFFSETOF(Overlay, mTextures, 0x3C);
CHECK_OFFSETOF(Overlay, mFade, 0x108);
CHECK_SIZEOF(Overlay, 0x114);

void OverlayInit();
void OverlaySetMode(s32 mode);
u8 OverlayUpdate();                                         // whether a message is open
void OverlayDraw(u16 marginX, u16 marginY);
void OverlayAllowQuestion();                                // about progressive scan
bool OverlayStickDown(f32 dt);                              // these four: once, then again and again while held
bool OverlayStickRight(f32 dt);
bool OverlayStickUp(f32 dt);
bool OverlayStickLeft(f32 dt);
void OverlayShow(const OverlayItem* items);                 // null: takes the message away
void OverlayOpen();
void OverlayClose();
void OverlayPictureSize(const u8* picture, u16* width, u16* height);
void OverlayUnpack(u8* out, const u8* picture);
