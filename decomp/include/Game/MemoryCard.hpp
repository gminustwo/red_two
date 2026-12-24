#pragma once

#include "Game/Picture.hpp"
#include "types.h"

struct MessageQueue;

// What came of a try with a card.
enum CardResult {
    kCardOk,
    kCardGone,
    kCardFull,
    kCardDamaged,           // to be formatted
    kCardForeign,           // formatted for another language
    kCardFailed,
    kCardNoMemoryCard,      // something else, or of another sector size
    kCardNoSave,
    kCardOther              // the save on it isn't the one the game knows
};

// What the player is asked about.
enum CardStatus {
    kStatusFine,
    kStatusNoCard,
    kStatusWorking,
    kStatusFull,
    kStatusNoMemoryCard,
    kStatusForeign,
    kStatusFailed = 7,      // or damaged
    kStatusOther
};

// Tells one save from all others: when the game was started, and how many it has written since.
struct CardStamp {
    u8 mTime[8];
    u8 mSaves[4];
};

struct CardSave {
    enum { kSize = 0xFC0, kDataSize = kSize - 0x14 };

    u8 mVersion;
    u8 x01_;
    u16 mSize;              // +0x02
    u32 mSum;               // +0x04: Adler-32 of mData
    CardStamp mStamp;       // +0x08
    u8 mData[kDataSize];    // +0x14
};
CHECK_SIZEOF(CardSave, 0xFC0);

// The file: three blocks, the save twice.
struct CardFile {
    enum { kSize = 0x6000 };

    char mTitle[0x20];
    char mText[0x20];
    u8 mPictures[0xC00];    // +0x0040: banner
    u16 mPalette[0x100];    // +0x0C40: of the banner
    u8 mIcons[0x2200];      // +0x0E40
    CardSave mSave;         // +0x3040
    u8 x4000_[0x1040];
    CardSave mCopy;         // +0x5040
};
CHECK_OFFSETOF(CardFile, mPalette, 0xC40);
CHECK_OFFSETOF(CardFile, mSave, 0x3040);
CHECK_SIZEOF(CardFile, CardFile::kSize);

typedef void (*CardLoaded)(const void* data, void* argument);

// A message to the thread.
struct CardJob {
    enum { kLoad, kSave, kFormat, kLook };

    s32 mKind;
    bool mKeep;             // +0x04: not to be freed
    CardLoaded mLoaded;     // +0x08
    void* mArgument;        // +0x0C
};
CHECK_SIZEOF(CardJob, 0x10);

struct CardState {
    CardFile* mFile;
    const void* mIcon;      // +0x0004: "overlays/memcard"
    void* mWork;            // +0x0008: 40 KB for the SDK
    CardSave mSave;         // +0x000C: what is written next or was read last
    MessageQueue* mJobs;    // +0x0FCC
    MessageQueue* x0fd0_;
    u8 x0fd4_[4];
    s32 mStatus;            // +0x0FD8: a CardStatus
    s32 mBusy;              // +0x0FDC
    s32 mSlot;              // +0x0FE0: looked at last, -1 for none
    s32 mSaveSlot;          // +0x0FE4: of the save, -1 before there is one
    s32 mMissed;            // +0x0FE8: how often the card was gone when it was looked for
    bool mUseOther;         // +0x0FEC
    bool mSaving;           // +0x0FED
    bool mIgnoreNoCard;     // +0x0FEE: these four are set by CardIgnore
    bool mIgnoreFailed;     // +0x0FEF
    bool mIgnoreForeign;    // +0x0FF0
    bool mIgnoreOther;      // +0x0FF1
    bool mNothingLoaded;    // +0x0FF2
    s32 mUntilLook;         // +0x0FF4: calls of CardGetStatus until the card is looked for again
    volatile s32 mLooks;             // +0x0FF8: how many of these jobs wait
    PictureFile* mPictureFiles[2];      // +0x0FFC
    GXTexObj mPictures[2];              // +0x1004: for each slot
    CardStamp mStamp;       // +0x1044
};
CHECK_OFFSETOF(CardState, mStatus, 0xFD8);
CHECK_OFFSETOF(CardState, mStamp, 0x1044);
CHECK_SIZEOF(CardState, 0x1050);

extern CardState gCard;
extern bool gCardReady;

void CardInit();
s32 CardGetStatus();
bool CardBusy();
s32 CardGetSlot();
void CardSetData(const void* data, u32 size, u8 version);
void CardLoad(CardLoaded loaded, void* argument);
void CardStartSave();
void CardStartFormat();
void CardUseOther();
void CardIgnore();
bool CardNothingLoaded();
bool CardSaving();
GXTexObj* CardGetPicture(u16* width, u16* height);       // null until it is loaded
void CardIconLoaded(void* data);
void CardPictureLoaded(void* data, u32 size, u32 slot);
void CardBuildFile(CardFile* file);
bool CardReadFile();
s32 CardIsSame();                                           // -1 when neither copy is whole
s32 CardFormatSlot();
s32 CardWriteFile(s32 slot, bool create);
s32 CardCheckSlot(s32 slot, bool create, bool load, bool needsCard);
s32 CardFindSlot(bool load);
void CardDoLoad(const CardJob* job);
void CardDoSave();
void* CardThread();
