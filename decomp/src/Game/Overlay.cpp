#include "Game/Overlay.hpp"

#include "Engine/DrawFifo.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Vec.hpp"
#include "Engine/Video.hpp"
#include "Game/Controls.hpp"
#include "Game/Game.hpp"
#include "Game/MemoryCard.hpp"
#include "Game/Packages.hpp"
#include "Game/PauseMenu.hpp"
#include "Game/Progress.hpp"
#include "Game/Rumble.hpp"
#include "Sdk/DVD.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Pad.hpp"
#include "System/Reset.hpp"
#include "System/System.hpp"

enum {
    kUp = OverlayItem::kUp, kDown = OverlayItem::kDown, kRight = OverlayItem::kRight, kLeft = OverlayItem::kLeft,
    kLeftAligned = OverlayItem::kLeftAligned, kLeftHalf = OverlayItem::kLeftHalf,
    kRightHalf = OverlayItem::kRightHalf, kSameLine = OverlayItem::kSameLine
};

// The texts, as they are stored: the size in tiles, a bit for each 8x8 tile that isn't empty, then the 4-bit pixels,
// compressed. Their contents are left to the game; CodeWarrior only has to see that the arrays belong to this file.
#ifdef __MWERKS__
#define PICTURE(name, size) static const u8 name[size] = { 0 }
#else
#define PICTURE(name, size) extern const u8 name[size]
#endif
PICTURE(kPictureCloseCover, 0xAC4);         // "Please close the Disc Cover."
PICTURE(kPictureError, 0x3120);             // "An error has occurred. Turn the power off ..."
PICTURE(kPictureInsertDisc, 0x1540);        // "Please insert the ... Game Disc."
PICTURE(kPictureUnreadable, 0x2D54);        // "The Game Disc could not be read. ..."
PICTURE(kPictureContinue, 0x62C);           // "Continue without save"
PICTURE(kPictureFormat, 0x614);             // "Format Memory Card"
PICTURE(kPictureManage, 0x678);             // "Manage Memory Card"
PICTURE(kPictureInsertOriginal, 0x84C);     // "Insert original Memory Card"
PICTURE(kPictureOverwrite, 0x838);          // "Overwrite existing File Data"
PICTURE(kPictureRetry, 0x1C8);              // "Retry"
PICTURE(kPictureNoSaving, 0x1268);          // "If you continue now you will not be able to save."
PICTURE(kPictureCorrupted, 0x1B08);         // "This Memory Card contains corrupted data and needs to be formatted."
PICTURE(kPictureOtherFile, 0x1DBC);         // "This Memory Card contains different ... File Data."
PICTURE(kPictureTerritory, 0x190C);         // "This Memory Card is formatted for use in a different territory."
PICTURE(kPictureUnformatted, 0x1074);       // "This Memory Card needs to be formatted."
PICTURE(kPictureUnusable, 0x1474);          // "This Memory Card cannot be used with this game."
PICTURE(kPictureNoCard, 0xBB0);             // "Memory Card is not inserted."
PICTURE(kPictureFull, 0x34B8);              // "Not enough free space on Memory Card. ..."
PICTURE(kPictureSlotA, 0x8CC);              // "Memory Card Slot A:"; in the lists it stands for the slot in question
PICTURE(kPictureSlotB, 0x8D8);
PICTURE(kPictureProgressive, 0x1640);        // "Do you want to display the game in progressive mode?"
PICTURE(kPictureYes, 0x108);
PICTURE(kPictureNo, 0xC8);

OverlayItem kTextDiscCloseCover[] = {
    { kPictureCloseCover, 0, kOverlayNone, 0 },
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextDiscError[] = {
    { kPictureError, 0, kOverlayNone, 0 },
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextDiscInsert[] = {
    { kPictureInsertDisc, 0, kOverlayNone, 0 },
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextDiscUnreadable[] = {
    { kPictureUnreadable, 0, kOverlayNone, 0 },
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextCardMissing[] = {
    { kPictureSlotA, 8, kOverlayNone, 0 },
    { kPictureNoCard, 0, kOverlayWarn, 0 },
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextCardFull[] = {
    { kPictureSlotA, 8, kOverlayNone, 0 },
    { kPictureFull, 0, kOverlayWarn, 0 },
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextCardUnusable[] = {
    { kPictureSlotA, 8, kOverlayNone, 0 },
    { kPictureUnusable, 0, kOverlayWarn, 0 },
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextCardUnformatted[] = {
    { kPictureSlotA, 8, kOverlayNone, 0 },
    { kPictureTerritory, 0, kOverlayAskFormat, 0 },
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextCardAskFormat[] = {
    { kPictureSlotA, 8, kOverlayNone, 0 },
    { kPictureUnformatted, 16, kOverlayNone, 0 },
    { kPictureFormat, 4, kOverlayFormat, kDown | kLeftAligned },
    { kPictureRetry, 4, kOverlayRetry, kUp | kDown | kLeftAligned },
    { kPictureContinue, 4, kOverlayContinue, kUp | kLeftAligned },
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextCardCorrupted[] = {
    { kPictureSlotA, 8, kOverlayNone, 0 },
    { kPictureCorrupted, 16, kOverlayNone, 0 },
    { kPictureFormat, 4, kOverlayFormat, kDown | kLeftAligned },
    { kPictureRetry, 4, kOverlayRetry, kUp | kDown | kLeftAligned },
    { kPictureContinue, 4, kOverlayContinue, kUp | kLeftAligned },
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextCardOtherFile[] = {
    { kPictureSlotA, 8, kOverlayNone, 0 },
    { kPictureOtherFile, 16, kOverlayNone, 0 },
    { kPictureInsertOriginal, 4, kOverlayRetry, kDown | kLeftAligned },
    { kPictureOverwrite, 4, kOverlayOverwrite, kUp | kDown | kLeftAligned },
    { kPictureContinue, 4, kOverlayContinue, kUp | kLeftAligned },
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextCardNoSaving[] = {
    { kPictureNoSaving, 16, kOverlayNone, 0 },
    { kPictureManage, 4, kOverlayManage, kDown | kLeftAligned },
    { kPictureRetry, 4, kOverlayRetry, kUp | kDown | kLeftAligned },
    { kPictureContinue, 4, kOverlayContinue, kUp | kLeftAligned },
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextCardNoSavingPlain[] = {
    { kPictureNoSaving, 16, kOverlayNone, 0 },
    { kPictureRetry, 4, kOverlayRetry, kDown | kLeftAligned },
    { kPictureContinue, 4, kOverlayContinue, kUp | kLeftAligned },
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextEmpty[] = {
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextCardFormatting[] = {
    { kPictureFormat, 0, kOverlayNone, 0 },
    { nullptr, 0, kOverlayNone, 0 },
};
OverlayItem kTextProgressive[] = {
    { kPictureProgressive, 16, kOverlayNone, 0 },
    { kPictureYes, 0, kOverlayYes, kRight | kLeftHalf | kSameLine },
    { kPictureNo, 0, kOverlayNo, kLeft | kRightHalf },
    { nullptr, 0, kOverlayNone, 0 },
};

Overlay gOverlay;

void OverlayInit() {
    gOverlay.mMode = Overlay::kOther;
    gOverlay.mOpen = false;
    gOverlay.mDiscTrouble = false;
    gOverlay.mCardTrouble = false;
    gOverlay.mQuestion.mAsking = false;
    gOverlay.mQuestion.mAsked = false;
    gOverlay.mQuestion.mMayAsk = false;
    gOverlay.mQuestion.mProgressive = false;
    gOverlay.mFade = 0.0f;
    gOverlay.mItemsFade = 0.0f;
    gOverlay.mItems = nullptr;
    gOverlay.mNextItems = nullptr;
    gOverlay.mBusyFade = 0.0f;
}

void OverlaySetMode(s32 mode) { gOverlay.mMode = mode; }

static inline void SaveOrLoad() {
    if (CardSaving())
        CardStartSave();
    else
        ProgressLoad(&gProgress);
}

u8 OverlayUpdate() {
    if (!gOverlay.mQuestion.mAsked && gOverlay.mQuestion.mMayAsk) {
        gOverlay.mQuestion.mCable = fn_8003D274() != 0;
        gOverlay.mQuestion.mWasProgressive = OSGetProgressiveMode() == 1;
        PADStatus* status;
        bool wants = false;
        if (!gOverlay.mQuestion.mWasProgressive && gOverlay.mQuestion.mCable) {
            // Is B held on the first controller?
            fn_7FD599E0(true);
            status = static_cast<PADStatus*>(HeapAlloc(4 * sizeof(PADStatus), 0));
            fn_8003C448();
            fn_8003C448();
            PADRead(status);
            if (status->mError == 0 && status->mButtons & kPadB) wants = true;
            HeapFree(status);
            fn_7FD599E0(false);
        } else {
            wants = false;
        }
        if (gOverlay.mQuestion.mCable && (gOverlay.mQuestion.mWasProgressive || wants)) {
            gOverlay.mQuestion.mAsking = true;
            gOverlay.mQuestion.mTimeLeft = 10.0f;
            OverlayOpen();
            gOverlay.mQuestion.mLastChosen = gOverlay.mChosen;
        }
        gOverlay.mQuestion.mAsked = true;
        if (!gOverlay.mQuestion.mCable) {
            OSSetProgressiveMode(0);
            SysSetProgressive(false);
        }
    }

    gOverlay.mDiscStatus = fn_8003AFC0();
    bool trouble;
    switch (gOverlay.mDiscStatus) {
    case -1:
    case 4:
    case 5:
    case 6:
    case 11:
        trouble = true;
        break;
    default:
        trouble = false;
        break;
    }
    if (!(gOverlay.mDiscTrouble | gOverlay.mQuestion.mAsking) && trouble) {
        gOverlay.mDiscTrouble = true;
        OverlayOpen();
    } else if (gOverlay.mDiscTrouble && !trouble) {
        gOverlay.mDiscTrouble = false;
        if (gOverlay.mCardTrouble) OverlayOpen();
    }

    gOverlay.mCardStatus = CardGetStatus();
    if (!gOverlay.mCardTrouble && !(trouble | gOverlay.mQuestion.mAsking)) {
        switch (gOverlay.mCardStatus) {
        case 1:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            gOverlay.mCardTrouble = true;
            OverlayOpen();
            break;
        }
    }

    if (CardBusy() && gOverlay.mBusyFade < 1.0f) {
        if ((gOverlay.mBusyFade += 8.0f * gGame.mDelta) > 1.0f) gOverlay.mBusyFade = 1.0f;
    }
    if (!CardBusy() && gOverlay.mBusyFade > 0.0f) {
        if ((gOverlay.mBusyFade -= 8.0f * gGame.mDelta) < 0.0f) gOverlay.mBusyFade = 0.0f;
    }

    if (gOverlay.mQuestion.mAsking) {
        if ((gOverlay.mQuestion.mTimeLeft -= gGame.mDelta) <= 0.0f) {
            gOverlay.mQuestion.mTimeLeft = 0.0f;
            gOverlay.mQuestion.mAsking = false;
            gOverlay.mQuestion.mProgressive =
                (gOverlay.mItems + gOverlay.mChosen)->mAction == kOverlayYes ? true : false;
            if (gOverlay.mQuestion.mProgressive) {
                OSSetProgressiveMode(1);
                SysSetProgressive(true);
                VideoSetProgressive(true);
            } else {
                OSSetProgressiveMode(0);
                SysSetProgressive(false);
            }
        }
    }
    if (gOverlay.mQuestion.mAsking && gOverlay.mQuestion.mLastChosen != gOverlay.mChosen) {
        gOverlay.mQuestion.mLastChosen = gOverlay.mChosen;
        if (gOverlay.mQuestion.mTimeLeft < 5.0f) gOverlay.mQuestion.mTimeLeft = 5.0f;
    }

    if (gOverlay.mOpen && !gOverlay.mQuestion.mAsking && !gOverlay.mDiscTrouble && !gOverlay.mCardTrouble
        && gOverlay.mFade > 0.0f) {
        if ((gOverlay.mFade -= 4.0f * gGame.mDelta) <= 0.0f) {
            OverlayClose();
            gOverlay.mOpen = false;
        }
    } else if (gOverlay.mOpen && (gOverlay.mQuestion.mAsking || gOverlay.mDiscTrouble || gOverlay.mCardTrouble)
               && gOverlay.mFade < 1.0f) {
        if ((gOverlay.mFade += 4.0f * gGame.mDelta) > 1.0f) gOverlay.mFade = 1.0f;
    } else if (gOverlay.mOpen && gOverlay.mNextItems && gOverlay.mItemsFade < 1.0f) {
        if ((gOverlay.mItemsFade += 4.0f * gGame.mDelta) >= 1.0f) {
            gOverlay.mItemsFade = 1.0f;
            OverlayShow(gOverlay.mNextItems);
        }
    } else if (gOverlay.mOpen && !gOverlay.mNextItems && gOverlay.mItemsFade > 0.0f) {
        if ((gOverlay.mItemsFade -= 4.0f * gGame.mDelta) <= 0.0f) gOverlay.mItemsFade = 0.0f;
    }

    if (gOverlay.mOpen && gOverlay.mFade == 1.0f && gOverlay.mItemsFade == 0.0f) {
        if ((gOverlay.mItems + gOverlay.mChosen)->mAction != kOverlayNone
            && ((!((gOverlay.mItems + gOverlay.mChosen)->mFlags & OverlayItem::kCanMove) ? ControlsPressed(kPadA | kPadStart)
                                                                                    : ControlsPressed(kPadA)))) {
            switch ((gOverlay.mItems + gOverlay.mChosen)->mAction) {
            case kOverlayWarn:
                OverlayShow(CardNothingLoaded() ? kTextCardNoSaving : kTextCardNoSavingPlain);
                break;
            case kOverlayAskFormat:
                OverlayShow(kTextCardAskFormat);
                break;
            case kOverlayRetry:
                OverlayShow(kTextEmpty);
                SaveOrLoad();
                break;
            case kOverlayFormat:
                OverlayShow(kTextCardFormatting);
                CardStartFormat();
                break;
            case kOverlayManage:
                ResetConsole(true, true);
                break;
            case kOverlayOverwrite:
                OverlayShow(kTextEmpty);
                CardUseOther();
                CardStartSave();
                break;
            case kOverlayContinue:
                CardIgnore();
                gOverlay.mCardTrouble = false;
                break;
            case kOverlayYes:
                gOverlay.mQuestion.mAsking = false;
                gOverlay.mQuestion.mProgressive = true;
                OSSetProgressiveMode(1);
                SysSetProgressive(true);
                VideoSetProgressive(true);
                break;
            case kOverlayNo:
                gOverlay.mQuestion.mAsking = false;
                gOverlay.mQuestion.mProgressive = false;
                OSSetProgressiveMode(0);
                SysSetProgressive(false);
                break;
            }
        }
        if ((gOverlay.mItems + gOverlay.mChosen)->mFlags & OverlayItem::kDown && OverlayStickDown(gGame.mDelta))
            gOverlay.mChosen++;
        if ((gOverlay.mItems + gOverlay.mChosen)->mFlags & OverlayItem::kRight && OverlayStickRight(gGame.mDelta))
            gOverlay.mChosen++;
        if ((gOverlay.mItems + gOverlay.mChosen)->mFlags & OverlayItem::kUp && OverlayStickUp(gGame.mDelta))
            gOverlay.mChosen--;
        if ((gOverlay.mItems + gOverlay.mChosen)->mFlags & OverlayItem::kLeft && OverlayStickLeft(gGame.mDelta))
            gOverlay.mChosen--;
        if (gOverlay.mItems == kTextEmpty || gOverlay.mItems == kTextCardFormatting) {
            switch (gOverlay.mCardStatus) {
            case 1:
                OverlayShow(kTextCardMissing);
                break;
            case 3:
                OverlayShow(kTextCardFull);
                break;
            case 4:
                OverlayShow(kTextCardUnusable);
                break;
            case 6:
                OverlayShow(kTextCardUnusable);
                break;
            case 7:
                OverlayShow(kTextCardCorrupted);
                break;
            case 5:
                OverlayShow(kTextCardUnformatted);
                break;
            case 8:
                OverlayShow(kTextCardOtherFile);
                break;
            case 0:
                if (gOverlay.mItems == kTextCardFormatting) {
                    OverlayShow(kTextEmpty);
                    SaveOrLoad();
                } else {
                    gOverlay.mCardTrouble = false;
                }
                break;
            }
        }
    }
    if (gOverlay.mOpen) gGame.mDelta = 0.000001f;       // the game all but stands still
    return gOverlay.mOpen;
}

static inline void Position(f32 x, f32 y) {
    gGxFifo.mF32 = x;
    gGxFifo.mF32 = y;
}

static inline void TexCoord(f32 s, f32 t) {
    gGxFifo.mF32 = s;
    gGxFifo.mF32 = t;
}

// White text; the picture says where it is opaque.
static inline void TextSetUp() {
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_80036AEC(0, 0, 0, 255);
    fn_80036468(0, 15, 2, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 1, 4, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_8003477C(0);
    fn_80032AA4(1);
    fn_80036C8C(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80032340(0, 13, 1, 4, 0);
}

static inline void DrawPicture(f32 x, f32 y, f32 width, f32 height) {
    Position(x, y);
    TexCoord(0.0f, 0.0f);
    Position(x + width, y);
    TexCoord(1.0f, 0.0f);
    Position(x + width, y + height);
    TexCoord(1.0f, 1.0f);
    Position(x, y + height);
    TexCoord(0.0f, 1.0f);
}

void OverlayDraw(u16 marginX, u16 marginY) {
    Mtx44 projection;
    GXColor color;
    f32 x, y, w, h;
    if (gOverlay.mBusyFade > 0.0f) {
        u16 width, height;
        GXTexObj* picture = CardGetPicture(&width, &height);
        if (picture) {
            fn_8002FF74(&projection, 0.0f, gGame.mHeight, 0.0f, gGame.mWidth, 0.0f, 1.0f);
            fn_8003761C(&projection, 1);
            fn_8003785C(60);
            fn_80037A9C(0.0f, 0.0f, gGame.mWidth, gGame.mHeight, 0.0f, 1.0f);
            fn_80037AC0(0, 0, gGame.mWidth, gGame.mHeight);
            TextSetUp();
            fn_80035284(picture, 0);
            color.r = color.g = color.b = 255;
            color.a = 255.0f * gOverlay.mBusyFade;
            if (marginY > 24)
                y = 8.0f;
            else
                y = 32.0f;
            w = width;
            h = height;
            fn_800366EC(1, color);
            fn_80037BB4(0);
            fn_80033130(0x80, 0, 4);
            DrawPicture(32.0f, y, w, h);
        }
    }
    if (!gOverlay.mOpen) return;

    if (lbl_80096200) fn_7FD33BDC(lbl_80096200);
    fn_8003785C(60);
    fn_8002FF74(&projection, 0.5f * -gGame.mHeight, 0.5f * gGame.mHeight, 0.5f * -gGame.mWidth,
                0.5f * gGame.mWidth, 0.0f, 1.0f);
    fn_8003761C(&projection, 1);
    fn_80037A9C(0.0f, 0.0f, gGame.mWidth, gGame.mHeight, 0.0f, 1.0f);
    fn_80037AC0(0, 0, gGame.mWidth, gGame.mHeight);
    fn_80032AA4(0);
    fn_800360B4(0);
    fn_80036C8C(1);
    fn_8003477C(1);
    fn_800347C8(4, 0, 0, 0, 0, 0, 2);
    color.r = color.g = color.b = 0;
    color.a = 192.0f * gOverlay.mFade;
    fn_800366EC(1, color);
    fn_80036AEC(0, 255, 255, 4);
    fn_80036468(0, 15, 15, 15, 2);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 7, 7, 1);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(0, 7, 0);
    fn_800333A4(0);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    Position(0.5f * -gGame.mWidth, 0.5f * -gGame.mHeight);
    Position(0.5f * gGame.mWidth, 0.5f * -gGame.mHeight);
    Position(0.5f * gGame.mWidth, 0.5f * gGame.mHeight);
    Position(0.5f * -gGame.mWidth, 0.5f * gGame.mHeight);
    TextSetUp();

    y = 0.0f;
    f32 left = 0.0f;
    int i;
    for (i = 0; i < Overlay::kMaxItems && gOverlay.mItems[i].mPicture; i++) {
        if (!gOverlay.mTextures[i].mPixels) continue;
        if (!(gOverlay.mItems[i].mFlags & OverlayItem::kSameLine))
            y += gOverlay.mTextures[i].mHeight + gOverlay.mItems[i].mGap;
        if (gOverlay.mItems[i].mFlags & OverlayItem::kLeftAligned && f32(gOverlay.mTextures[i].mWidth) > left)
            left = gOverlay.mTextures[i].mWidth;
    }
    y = 0.5f * -y - marginY;
    if (left > 0.0f) left = 0.5f * -left;
    f32 chosenY;
    for (i = 0; i < Overlay::kMaxItems && gOverlay.mItems[i].mPicture; i++) {
        if (!gOverlay.mTextures[i].mPixels) continue;
        fn_80035284(&gOverlay.mTextures[i].mTexture, 0);
        color.r = color.g = color.b = 255;
        color.a = 255.0f * gOverlay.mFade * (1.0f - gOverlay.mItemsFade);
        const u8 flags = gOverlay.mItems[i].mFlags;
        if (flags & OverlayItem::kLeftHalf)
            x = -32 - gOverlay.mTextures[i].mWidth - marginX;
        else if (flags & OverlayItem::kRightHalf)
            x = 32 - marginX;
        else if (flags & OverlayItem::kLeftAligned)
            x = left;
        else
            x = -gOverlay.mTextures[i].mWidth / 2 - marginX;
        w = gOverlay.mTextures[i].mWidth;
        h = gOverlay.mTextures[i].mHeight;
        fn_800366EC(1, color);
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        DrawPicture(x, y, w, h);
        if (i == gOverlay.mChosen) {
            left = x;       // where the frame goes
            chosenY = y;
        }
        if (!(gOverlay.mItems[i].mFlags & OverlayItem::kSameLine)) y += h + gOverlay.mItems[i].mGap;
    }

    if (!((gOverlay.mItems + gOverlay.mChosen)->mFlags & OverlayItem::kCanMove)) return;
    fn_800347C8(4, 0, 0, 0, 0, 2, 1);
    fn_8003477C(1);
    fn_800333A4(0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80032340(0, 9, 0, 4, 0);
    fn_80036468(0, 15, 10, 12, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 7, 7, 1);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 255, 255, 4);
    fn_80032AA4(0);
    fn_80036C8C(1);
    fn_80033294(6, 0);
    fn_80034614(4, color);
    fn_800366EC(1, color);
    fn_80037BB4(0);
    fn_80033130(0xB0, 0, 5);
    Position(left - 2.0f, chosenY);
    Position(left + gOverlay.mTextures[gOverlay.mChosen].mWidth + 2.0f, chosenY);
    Position(left + gOverlay.mTextures[gOverlay.mChosen].mWidth + 2.0f,
             chosenY + gOverlay.mTextures[gOverlay.mChosen].mHeight);
    Position(left - 2.0f, chosenY + gOverlay.mTextures[gOverlay.mChosen].mHeight);
    Position(left - 2.0f, chosenY);
}

void OverlayAllowQuestion() { gOverlay.mQuestion.mMayAsk = true; }

bool OverlayStickDown(f32 dt) {
    static f32 wait = -1.0f;
    f32 much = 0.0f;
    f32 stick;
    ControlsAxisValue(&stick, kAxisStickY);
    if (ControlsHeld(kPadDown))
        much = 1.0f;
    else if (stick > 0.25f)
        much = FAbs(stick);
    else
        wait = -1.0f;
    if (much != 0.0f) {
        if (wait < 0.0f) {
            wait = 1.0f;
            return true;
        }
        if ((wait -= much * dt) <= 0.0f) {
            wait = 0.25f;
            return true;
        }
    }
    return false;
}

bool OverlayStickRight(f32 dt) {
    static f32 wait = -1.0f;
    f32 much = 0.0f;
    f32 stick;
    ControlsAxisValue(&stick, kAxisStickX);
    if (ControlsHeld(kPadRight))
        much = 1.0f;
    else if (stick > 0.25f)
        much = FAbs(stick);
    else
        wait = -1.0f;
    if (much != 0.0f) {
        if (wait < 0.0f) {
            wait = 1.0f;
            return true;
        }
        if ((wait -= much * dt) <= 0.0f) {
            wait = 0.25f;
            return true;
        }
    }
    return false;
}

bool OverlayStickUp(f32 dt) {
    static f32 wait = -1.0f;
    f32 much = 0.0f;
    f32 stick;
    ControlsAxisValue(&stick, kAxisStickY);
    if (ControlsHeld(kPadUp))
        much = 1.0f;
    else if (stick < -0.25f)
        much = FAbs(stick);
    else
        wait = -1.0f;
    if (much != 0.0f) {
        if (wait < 0.0f) {
            wait = 1.0f;
            return true;
        }
        if ((wait -= much * dt) <= 0.0f) {
            wait = 0.25f;
            return true;
        }
    }
    return false;
}

bool OverlayStickLeft(f32 dt) {
    static f32 wait = -1.0f;
    f32 much = 0.0f;
    f32 stick;
    ControlsAxisValue(&stick, kAxisStickX);
    if (ControlsHeld(kPadLeft))
        much = 1.0f;
    else if (stick < -0.25f)
        much = FAbs(stick);
    else
        wait = -1.0f;
    if (much != 0.0f) {
        if (wait < 0.0f) {
            wait = 1.0f;
            return true;
        }
        if ((wait -= much * dt) <= 0.0f) {
            wait = 0.25f;
            return true;
        }
    }
    return false;
}

static inline bool Replaces(const OverlayItem* items) {
    bool replaces = false;
    if (gOverlay.mItems && items) replaces = true;
    return replaces;
}
static inline bool Fades(const OverlayItem* items) {
    bool fades = false;
    if (Replaces(items) && gOverlay.mItemsFade == 0.0f) fades = true;
    return fades;
}
static inline const u8* Picture(const u8* picture) {
    if (picture != kPictureSlotA) return picture;
    switch (CardGetSlot()) {
    case 0:
        return kPictureSlotA;
    case 1:
        return kPictureSlotB;
    default:
        return nullptr;
    }
}
static inline void Free(void* memory) {
    switch (gOverlay.mMemory) {
    case Overlay::kSpareMemory:
        break;
    case Overlay::kFrameMemory:
        fn_7FCDC248(memory);
        break;
    case Overlay::kHeap:
        HeapFree(memory);
        break;
    }
}
void OverlayShow(const OverlayItem* items) {
    int i;
    const bool fades = Fades(items);
    if (fades) {
        gOverlay.mNextItems = items;
        gOverlay.mItemsFade = 0.0001f;
        return;
    }
    VideoWait(false);
    if (gOverlay.mItems) {
        for (i = 0; i < Overlay::kMaxItems && gOverlay.mItems[i].mPicture; i++) {
            if (!gOverlay.mTextures[i].mPixels) continue;
            if (lbl_80096200) fn_7FD34584(lbl_80096200, &gOverlay.mTextures[i].mTexture);
            Free(gOverlay.mTextures[i].mPixels);
        }
        gOverlay.mNextItems = nullptr;
        gOverlay.mItems = nullptr;
    }
    if (!items) return;
    gOverlay.mItems = items;
    gOverlay.mNextItems = nullptr;
    gOverlay.mChosen = 0;
    for (i = 0; i < Overlay::kMaxItems && items[i].mPicture; i++) {
        const u8* picture;
        if (!(picture = Picture(items[i].mPicture))) {
            gOverlay.mTextures[i].mPixels = nullptr;
            continue;
        }
        u16 width, height;
        OverlayPictureSize(picture, &width, &height);
        const u32 size = width / 8 * (height / 8) * 32;
        u8* pixels = nullptr;
        switch (gOverlay.mMemory) {
        case Overlay::kSpareMemory:
            pixels = gOverlay.mBuffer + gOverlay.mBufferUsed;
            gOverlay.mBufferUsed = gOverlay.mBufferUsed + size + 31 & ~31;
            break;
        case Overlay::kFrameMemory:
            pixels = static_cast<u8*>(fn_7FCDC170(size));
            break;
        case Overlay::kHeap:
            pixels = static_cast<u8*>(HeapAlloc(size, 0));
            break;
        }
        gOverlay.mTextures[i].mPixels = pixels;
        gOverlay.mTextures[i].mWidth = width;
        gOverlay.mTextures[i].mHeight = height;
        OverlayUnpack(gOverlay.mTextures[i].mPixels, picture);
        fn_80034C34(&gOverlay.mTextures[i].mTexture, gOverlay.mTextures[i].mPixels, width, height, 0, 0, 0, 0);
        if (gOverlay.mChosen == 0 && items[i].mAction != kOverlayNone) gOverlay.mChosen = i;
    }
}

static inline Rumble* TheRumble() { return &gRumble; }

static inline void StopRumble(Rumble* rumble) {
    for (u32 pad = 0; pad < Rumble::kNumPads; pad++) RumbleStop(rumble, pad);
    rumble->mPaused = true;
}

void OverlayOpen() {
    const OverlayItem* items = nullptr;
    if (gOverlay.mOpen) OverlayClose();
    fn_7FD599E0(true);
    if (gRumbleReady) StopRumble(TheRumble());
    switch (gOverlay.mMode) {
    case Overlay::kPlay:
        gOverlay.mMemory = Overlay::kSpareMemory;
        break;
    case Overlay::kPaused:
        gOverlay.mMemory = Overlay::kFrameMemory;
        break;
    default:
        gOverlay.mMemory = Overlay::kHeap;
        break;
    }
    if (gOverlay.mMemory == Overlay::kSpareMemory) {
        VideoWait(false);
        gOverlay.mBuffer = fn_7FD2BA18(&gOverlay.mBufferSize);
        gOverlay.mBufferUsed = 0;
    }
    if (gOverlay.mQuestion.mAsking) {
        items = kTextProgressive;
    } else if (gOverlay.mDiscTrouble) {
        switch (gOverlay.mDiscStatus) {
        case 5:
            items = kTextDiscCloseCover;
            break;
        case 4:
        case 6:
            items = kTextDiscInsert;
            break;
        case 11:
            items = kTextDiscUnreadable;
            break;
        case -1:
            items = kTextDiscError;
            break;
        default:
            items = nullptr;
            break;
        }
    } else if (gOverlay.mCardTrouble) {
        switch (gOverlay.mCardStatus) {
        case 1:
            items = kTextCardMissing;
            break;
        case 3:
            items = kTextCardFull;
            break;
        case 4:
            items = kTextCardUnusable;
            break;
        case 6:
            items = kTextCardUnusable;
            break;
        case 7:
            items = kTextCardCorrupted;
            break;
        case 5:
            items = kTextCardUnformatted;
            break;
        case 8:
            items = kTextCardOtherFile;
            break;
        }
    }
    OverlayShow(items);
    gOverlay.mOpen = true;
    gGame.mHalted = true;
}

void OverlayClose() {
    OverlayShow(nullptr);
    if (gOverlay.mMemory == Overlay::kSpareMemory) fn_7FD2BAA4();
    fn_7FD599E0(false);
    gGame.mHalted = false;
}

void OverlayPictureSize(const u8* picture, u16* width, u16* height) {
    *width = picture[0] * 8;
    *height = picture[1] * 8;
}

// The 4-bit pixels are stored tile by tile, each as the difference from the one before. A count goes in front of every
// group: with the highest bit set 2 to 9 equal pixels follow, else 1 to 8 differences.
static inline u8 Nibble(const u8* data, int& at) {
    const u8 both = data[at >> 1];
    at++;
    if (at & 1) return both >> 4;
    return both & 15;
}

// After the size and the bits of the tiles.
static inline int FirstNibble(int tiles) { return ((tiles + 7) / 8 + 2) * 2; }

void OverlayUnpack(u8* out, const u8* picture) {
    int at;
    int tiles;
    long i;
    int tile;
    u8 pixel;
    int equal;
    int differences;
    u8 high;
    differences = 0;
    pixel = 0;
    const int width = picture[0] * 8;
    const int height = picture[1] * 8;
    tiles = width / 8 * (height / 8);
    at = FirstNibble(tiles);
    equal = 0;
    for (tile = 0; tile < tiles; tile++) {
        u8* to = out + tile * 32;
        if (!(picture[(tile >> 3) + 2] & 1 << (tile & 7))) {
            for (i = 0; i < 32; i++) to[i] = 0;
        } else {
            for (i = 0; i < 64; i++) {
                if (equal == 0 && differences == 0) {
                    const int count = Nibble(picture, at);
                    if (count & 8)
                        equal = (count & 7) + 2;
                    else
                        differences = count + 1;
                }
                if (equal > 0) {
                    equal--;
                } else {
                    differences--;
                    pixel = pixel - Nibble(picture, at) & 15;
                }
                if (!(i & 1))
                    high = pixel << 4;
                else
                    to[i >> 1] = high | pixel;
            }
        }
    }
    DCFlushRange(out, tiles * 32);
}
