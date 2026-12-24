#include "Engine/Video.hpp"

#include "Engine/MaterialStages.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/ScreenFade.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/Game.hpp"
#include "Game/GameSetup.hpp"
#include "Game/Overlay.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Reset.hpp"
#include "System/System.hpp"

#define BUS_CLOCK (*reinterpret_cast<const u32*>(0x800000F8))       // of the memory; a tick is 4 of its beats
#define TICKS_PER_SECOND (BUS_CLOCK / 4)

// The SDK's modes
extern "C" {
extern GXRenderModeObj lbl_80066600;                // 240 lines, smooth edges
extern GXRenderModeObj lbl_80066678;                // the same with smooth edges, drawn as two halves
extern GXRenderModeObj lbl_800666B4;                // 480 lines, progressive
extern GXRenderModeObj lbl_800666F0;                // the same with smooth edges, drawn as two halves
extern GXRenderModeObj lbl_80066768;                // 264 lines, smooth edges
}

enum {
    kWideHeight = 304,                              // lines on the screen in kVideoWide
    kWideDrawnHeight = 264,
    kStripSize = 0x9600,                            // of the extra buffer for the halves: lines that nobody sees
    kCommandsSize = 0x10000
};

Video gVideo;

static inline void ForgetRenderer() {
    if (lbl_80096200) fn_7FD33BDC(lbl_80096200);
}

static inline void Advance(volatile s32* place, s32 count) { *place = (*place + 1) % count; }

// The places in a ring around one.
#define NEXT(PLACE) (((PLACE) + 1) % gVideo.mNumBuffers)
#define BEFORE(PLACE) (((PLACE) + gVideo.mNumBuffers - 1) % gVideo.mNumBuffers)

static inline void PartOfScreen() {
    fn_80037AC0(0, gGame.x27c_, gVideo.mDrawn->mWidth, gVideo.mDrawn->mHeight - (gGame.x27c_ + gGame.x27e_));
}

static inline void WholeView(const GXRenderModeObj* mode) {
    fn_80037A9C(0.0f, 0.0f, mode->mWidth, mode->mHeight, 0.0f, 1.0f);
}

// What of the drawn picture is copied to the screen's buffer.
static inline void CopyPart() {
    const u16 top = gGame.x27c_ & 0xFFFE;
    const u16 height = (gVideo.mDrawn->mHeight - (top + gGame.x27e_)) & 0xFFFE;
    fn_8003345C(0, top, gVideo.mDrawn->mWidth, height);
    fn_800335DC(gVideo.mShown->mWidth, height);
}

static inline void CopyFilter() {
    fn_8003395C(gVideo.mDrawn->mAntialias, gVideo.mDrawn->mPattern, true, gVideo.mShown->mFilter);
}

static inline void SetPixels(const GXRenderModeObj* mode) {
    if (mode->mAntialias) {
        fn_800371B0(2, 3);
        fn_800372C0(1);
    } else {
        fn_800371B0(1, 0);
        fn_800372C0(1);
    }
}

static inline void SetView(bool nearer) {
    f32 nearZ = 5e-05f;
    f32 farZ = 1.0f;
    if (nearer) {
        farZ -= nearZ;
        nearZ = 0.0f;
    }
    const f32 height = gVideo.mMode == kVideoHalves ? gVideo.mDrawn->mCopiedHeight : gVideo.mDrawn->mHeight;
    fn_80037A9C(0.0f, 0.0f, gVideo.mDrawn->mWidth, height, nearZ, farZ);
}

static inline void SmoothEdges() {
    SetPixels(gVideo.mDrawn);
    CopyFilter();
}

static inline void TellGame() {
    const GXRenderModeObj* mode = gVideo.mDrawn;
    gGame.mWidth = mode->mWidth;
    gGame.mHeight = mode->mHeight;
    gGame.mAspect = 1.3333334f;
}

static inline void SetWhole(const GXRenderModeObj& mode) {
    gVideo.mModes[0].mDrawn = mode;
    gVideo.mModes[0].mShown = mode;
    gVideo.mModes[1].mDrawn = lbl_80066768;
    gVideo.mModes[1].mShown = mode;
}

static inline void SetHalves(const GXRenderModeObj& mode) {
    gVideo.mModes[2].mDrawn = mode;
    gVideo.mModes[2].mShown = mode;
}

static inline s32 Max(s32 a, s32 b) { return a > b ? a : b; }

static inline s32 PixelsSize(s32 width, s32 height) { return width * height * 2; }

void VideoInit(s32 buffers, s32 width) {
    s32 i;
    GXColor black = {0, 0, 0, 0};
    MemClear(&gVideo, sizeof(gVideo));
    gVideo.mStopped = true;
    gVideo.mNumBuffers = buffers;
    gVideo.mOneByOne = false;
    gVideo.mHold = false;

    gVideo.mSize = ((528 - (gGame.x27c_ + gGame.x27e_) + 3) & ~3) * (width * 2);
    const s32 normal = gVideo.mSize * buffers;
    gVideo.mSize = (width * 2) * ((528 - (gGame.x27c_ + gGame.x27e_) + 3) & ~3);
    gVideo.mWideSize = PixelsSize(width, 334);
    const s32 wide = gVideo.mWideSize * buffers + width * kWideDrawnHeight * 2;
    gVideo.mWideSize = PixelsSize(width, kWideHeight);
    const s32 size = Max(normal, wide);
    gVideo.mMemory = HeapAlloc(size, 0x30002);
    DCInvalidateRange(reinterpret_cast<u32>(gVideo.mMemory), size);
    gVideo.mModes[0].mPixels[0] = gVideo.mMemory;
    gVideo.mModes[0].mPixels[1] = static_cast<u8*>(gVideo.mMemory) + gVideo.mSize;
    gVideo.mModes[0].mPixels[2] = nullptr;
    gVideo.mModes[1].mPixels[0] = gVideo.mMemory;
    gVideo.mModes[1].mPixels[1] = static_cast<u8*>(gVideo.mMemory) + gVideo.mWideSize;
    gVideo.mModes[1].mPixels[2] = static_cast<u8*>(gVideo.mMemory) + gVideo.mWideSize * 2;
    gVideo.mModes[2].mPixels[0] = gVideo.mMemory;
    gVideo.mModes[2].mPixels[1] = static_cast<u8*>(gVideo.mMemory) + gVideo.mSize;
    gVideo.mModes[2].mPixels[2] = HeapAlloc(kStripSize, 0);
    DCInvalidateRange(reinterpret_cast<u32>(gVideo.mModes[2].mPixels[2]), kStripSize);

    for (i = 0; i < buffers; i++) gVideo.mBuffers[i].mState = VideoBuffer::kFree;
    for (i = 0; i < buffers + 1; i++) gVideo.mFrames[i].mState = VideoFrame::kStarted;
    gVideo.mDrawnBuffer = 0;
    gVideo.mNextShown = 0;
    gVideo.mShownBuffer = -1;
    gVideo.mWrittenFrame = 0;
    gVideo.mDrawnFrame = 0;
    gVideo.mWrittenBuffer = 0;
    gVideo.mKeep = false;
    gVideo.mKept = false;
    gVideo.mKeptHalf = nullptr;
    gVideo.mCommands = HeapAlloc(kCommandsSize + 0x40, 0x30002);
    DCInvalidateRange(reinterpret_cast<u32>(gVideo.mCommands), kCommandsSize + 0x40);
    fn_800300AC(gVideo.mCommands, kCommandsSize);

    if (SysIsProgressive()) {
        SetWhole(lbl_800666B4);
        SetHalves(lbl_800666F0);
        MemCopy(gVideo.mModes[0].mShown.mFilter, lbl_8006663C.mFilter, sizeof(lbl_8006663C.mFilter));
        MemCopy(gVideo.mModes[1].mShown.mFilter, lbl_8006663C.mFilter, sizeof(lbl_8006663C.mFilter));
        MemCopy(gVideo.mModes[2].mShown.mFilter, lbl_8006663C.mFilter, sizeof(lbl_8006663C.mFilter));
    } else {
        SetWhole(lbl_8006663C);
        SetHalves(lbl_80066678);
    }
    gVideo.mModes[2].mShown.mTop += gGame.x27c_;
    gVideo.mModes[2].mShown.mShownHeight -= (gGame.x27c_ + gGame.x27e_) & 0xFFFE;
    gVideo.mModes[2].mShown.mCopiedHeight = gVideo.mModes[2].mShown.mShownHeight;
    gVideo.mShownMode = kVideoNormal;
    gVideo.mMode = kVideoNormal;
    gVideo.mNextMode = gVideo.mMode;
    gVideo.mDrawn = &gVideo.mModes[0].mDrawn;
    gVideo.mShown = &gVideo.mModes[0].mShown;
    gVideo.mTop = gVideo.mShown->mTop;
    gVideo.mHeight = gVideo.mShown->mShownHeight;
    gVideo.mModes[1].mShown.mTop += (gVideo.mModes[1].mShown.mShownHeight - kWideHeight) >> 1;
    gVideo.mModes[1].mShown.mShownHeight = kWideHeight;
    gVideo.mModes[1].mShown.mCopiedHeight = kWideHeight;
    TellGame();
    fn_80034C34(&gVideo.mWideTexture, gVideo.mModes[1].mPixels[2], gVideo.mModes[1].mDrawn.mWidth,
                gVideo.mModes[1].mDrawn.mHeight, 4, 0, 0, 0);
    VideoSetMargins(0);
    CopyPart();
    if ((gVideo.mStretch = gVideo.mShown->mCopiedHeight / gVideo.mDrawn->mHeight) < 1.0f) gVideo.mStretch = 1.0f;
    fn_80033838(gVideo.mStretch);
    fn_80033B84(0);
    fn_800338F4(black, 0xFFFFFF);
    fn_800356C0();
    fn_800327C4();
    fn_80032AEC(2, 0);
    OSInitThreadQueue(&gVideo.mWaiting);
    fn_80032F5C(VideoDrawDone);
    fn_8003BD3C(VideoBeforeRetrace);
    fn_8003BD80(VideoAfterRetrace);
    ResetVideoReady();
}

void VideoReset(bool oneByOne) {
    s32 i;
    gVideo.mStopped = true;
    for (i = 0; i < gVideo.mNumBuffers; i++) gVideo.mBuffers[i].mState = VideoBuffer::kFree;
    for (i = 0; i < gVideo.mNumBuffers + 1; i++) gVideo.mFrames[i].mState = VideoFrame::kStarted;
    gVideo.mDrawnBuffer = 0;
    gVideo.mNextShown = 0;
    gVideo.mShownBuffer = -1;
    gVideo.mWrittenFrame = 0;
    gVideo.mDrawnFrame = 0;
    gVideo.mWrittenBuffer = 0;
    gVideo.mNumWritten = 0;
    gVideo.mNumShown = 0;
    gVideo.mOneByOne = oneByOne;
    gVideo.mShownMode = kVideoNormal;
    gVideo.mMode = kVideoNormal;
    gVideo.mNextMode = gVideo.mMode;
    gVideo.mDrawn = &gVideo.mModes[0].mDrawn;
    gVideo.mShown = &gVideo.mModes[0].mShown;
    gVideo.mNumDrawn = 0;
    gVideo.mLateTick = OSGetTick();
    gVideo.mLost = 0.0f;
    gVideo.mFramesLate = 10;
    gVideo.mBlack = 0;
    gVideo.mClear = false;
    gVideo.mNumWritten2 = 0;
    gVideo.mNumDrawn2 = 0;
    gVideo.mPauseLeft = 0;
    gVideo.mPauses = 0;
    gVideo.mStopped = false;
    for (i = 0; i < gVideo.mNumBuffers; i++) {
        gVideo.mBlack = 3;
        VideoWaitForRoom();
        fn_8003738C(false, false);
        VideoSmoothEdges();
        WholeView(gVideo.mDrawn);
        fn_80037B70(0, 0);
        PartOfScreen();
        VideoEndFrame();
    }
}

void VideoSetSize(s32 width, s32 height, bool own, s32 r6) {
    if (!own) {
        if (SysIsProgressive()) {
            gVideo.mModes[0].mDrawn = lbl_800666B4;
        } else {
            gVideo.mModes[0].mDrawn = lbl_8006663C;
        }
    } else if (height == 240) {
        gVideo.mModes[0].mDrawn = lbl_80066600;
        if (SysIsProgressive()) {
            gVideo.mModes[0].mShown = lbl_800666B4;
            MemCopy(gVideo.mModes[0].mShown.mFilter, lbl_8006663C.mFilter, sizeof(lbl_8006663C.mFilter));
        } else {
            gVideo.mModes[0].mShown = lbl_8006663C;
        }
        gVideo.mModes[0].mShown.mTop = 120;
        gVideo.mModes[0].mShown.mShownHeight = 240;
        gVideo.mModes[0].mShown.mCopiedHeight = 240;
        gVideo.mTop = gVideo.mModes[0].mShown.mTop;
        gVideo.mHeight = gVideo.mModes[0].mShown.mShownHeight;
    } else {
        gVideo.mModes[0].mDrawn = lbl_80066768;
    }
    TellGame();
    VideoSetMargins(1);
    CopyPart();
    CopyFilter();
    fn_80033838(gVideo.mStretch);
    fn_80033B84(0);
}

void VideoSetSizeInFrame(bool own, s32 height, f32 stretch) {
    if (own) {
        if (height == 240) {
            gVideo.mModes[0].mDrawn = lbl_80066600;
        } else {
            gVideo.mModes[0].mDrawn = lbl_80066768;
        }
        fn_80037AC0(0, 0, gVideo.mDrawn->mWidth, gVideo.mDrawn->mHeight);
    } else {
        gVideo.mModes[0].mDrawn = lbl_8006663C;
        PartOfScreen();
    }
    TellGame();
    if (gVideo.mDrawn->mAntialias) {
        fn_800371B0(2, 3);
        fn_800372C0(1);
    } else {
        VideoNoSmoothEdges();
    }
    fn_8003738C(false, false);
    VideoSetView(false);
    gVideo.mStretch = stretch;
    CopyPart();
    fn_80033838(gVideo.mStretch);
    CopyFilter();
}

void VideoSetPart() {
    switch (gVideo.mMode) {
    case kVideoWide:
        PartOfScreen();
        break;
    default:
        PartOfScreen();
        break;
    }
}

void VideoSetView(bool nearer) { SetView(nearer); }

void VideoSetMargins(s32 r3) {
    gVideo.mShown->mTop = gVideo.mTop + gGame.x27c_;
    gVideo.mShown->mShownHeight = (gVideo.mHeight - (gGame.x27c_ + gGame.x27e_)) & 0xFFFE;
    GXRenderModeObj* shown = gVideo.mShown;
    shown->mCopiedHeight = shown->mShownHeight;
    fn_8003C448();
    fn_8003C910(gVideo.mShown);
    fn_8003CFC0();
    fn_8003C448();
    fn_8003C448();
}

void VideoNoSmoothEdges() {
    fn_800371B0(1, 0);
    fn_800372C0(1);
}

void VideoBeginFrame() {
    fn_800371B0(0, 0);
    fn_8003738C(false, false);
    fn_800372C0(1);
    fn_80037B70(0, 0);
    gVideo.mInFrame = true;
}

void VideoSmoothEdges() { SmoothEdges(); }

// One color over the whole picture.
static const GXColor kBlack = {0, 0, 0, 255};

static inline void FillState(const GXColor* color) {
    fn_80032AA4(0);
    fn_800360B4(0);
    fn_80036C8C(1);
    fn_8003477C(1);
    fn_800347C8(4, false, 0, 0, 0, 0, 2);
    fn_800366EC(1, *color);
    fn_80036AEC(0, kNoCoord, kNoMap, 4);
    fn_80036468(0, kColorZero, kColorZero, kColorZero, kColor0);
    fn_8003656C(0, kTevAdd, kNoBias, kTimes1, true, kToPrev);
    fn_800364E8(0, kAZero, kAZero, kAZero, kA0);
    fn_8003662C(0, kTevAdd, kNoBias, kTimes1, true, kToPrev);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80032340(0, 9, 1, 4, 0);
}

void VideoBeginPicture(bool world) {
    if (world) {
        fn_7FC153C0();
        CameraGet(&gGame.mCamera);
    }
    fn_8003738C(false, false);
    SmoothEdges();
    SetView(false);
    fn_80037B70(0, 0);
    const s32 mode = gVideo.mMode;
    if (mode == kVideoNormal) {
        PartOfScreen();
    } else if (mode == kVideoWide) {
        fn_80037AC0(0, 0, gVideo.mDrawn->mWidth, gVideo.mDrawn->mHeight);
    } else {
        fn_80037AC0(0, gGame.x27c_, gVideo.mDrawn->mWidth, gVideo.mDrawn->mCopiedHeight / 2 + 2);
    }
    if (gVideo.mClear) {
        ForgetRenderer();
        Mtx44 flat;
        GXColor color;
        color.r = color.g = color.b = 0;
        color.a = 255;
        fn_8003785C(60);
        fn_8002FF74(&flat, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, -1.0f);
        fn_8003761C(&flat, 1);
        FillState(&color);
        fn_80036F74(0, 1, 0, 0);
        fn_800370F8(true, 7, true);
        fn_800333A4(0);
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        GXPosition3f32(0.0f, 0.0f, 0.9999999f);
        GXPosition3f32(1.0f, 0.0f, 0.9999999f);
        GXPosition3f32(1.0f, 1.0f, 0.9999999f);
        GXPosition3f32(0.0f, 1.0f, 0.9999999f);
        gVideo.mClear = false;
        RestoreLens();
    }
}

void VideoWaitForRoom() {
    PPCSync();
    u32 start = OSGetTick();
    if (gVideo.mInWork > gVideo.kMaxBuffers) {
        OSSleepThread(&gVideo.mWaiting);
        gVideo.mWaitTicks = OSGetTick() - start;
    } else {
        gVideo.mWaitTicks = 0;
    }
    if (gVideo.mFrames[gVideo.mWrittenFrame].mState != VideoFrame::kStarted) {
        start = OSGetTick();
        while (gVideo.mFrames[gVideo.mWrittenFrame].mState != VideoFrame::kStarted) fn_8003C448();
        const u32 now = OSGetTick();
        gVideo.mWaitTicks += now - start;
    }
    VideoChangeMode();
}

void VideoDrawBlack() {
    ForgetRenderer();
    Mtx44 flat;
    fn_8003785C(60);
    fn_8002FF74(&flat, 1.0f, -1.0f, -1.0f, 1.0f, 0.0f, 1.0f);
    fn_8003761C(&flat, 1);
    FillState(&kBlack);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(false, 7, false);
    fn_800333A4(0);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    GXPosition3f32(-1.01f, 1.01f, -0.5f);
    GXPosition3f32(1.01f, 1.01f, -0.5f);
    GXPosition3f32(1.01f, -1.01f, -0.5f);
    GXPosition3f32(-1.01f, -1.01f, -0.5f);
}

void VideoDrawLast() {
    switch (gVideo.mMode) {
    case kVideoNormal:
        if (gVideo.mBlack != 0) {
            VideoDrawBlack();
        } else {
            OverlayDraw(0, 0);
        }
        break;
    case kVideoWide: {
        ForgetRenderer();
        if (gVideo.mBlack != 0) {
            SetPixels(&gVideo.mModes[0].mDrawn);
            fn_8003738C(false, false);
            WholeView(&gVideo.mModes[0].mDrawn);
            fn_80037AC0(0, 0, gVideo.mModes[0].mDrawn.mWidth, gVideo.mModes[0].mDrawn.mHeight);
            VideoDrawBlack();
            break;
        }

        // The picture becomes a texture, which is drawn again a little higher
        CopyPart();
        fn_800370F8(true, 3, true);
        fn_8003351C(0, 0, gVideo.mDrawn->mWidth, kWideDrawnHeight);
        fn_80033620(gVideo.mDrawn->mWidth, kWideDrawnHeight, 4, false);
        fn_8003395C(true, gVideo.mModes[1].mDrawn.mPattern, false, nullptr);
        fn_80033D10(gVideo.mModes[1].mPixels[2], true);
        fn_80032D4C();
        SetPixels(&gVideo.mModes[0].mDrawn);
        Mtx44 flat;
        fn_8002FF74(&flat, 0.0f, gVideo.mModes[0].mDrawn.mCopiedHeight, 0.0f, gVideo.mModes[0].mDrawn.mWidth, 0.0f, 1.0f);
        fn_8003761C(&flat, 1);
        if (lbl_80096200) fn_7FD34560(lbl_80096200, &gVideo.mWideTexture);
        fn_8003738C(false, false);
        WholeView(&gVideo.mModes[0].mDrawn);
        fn_80037AC0(0, 0, gVideo.mModes[0].mDrawn.mWidth, gVideo.mModes[0].mDrawn.mHeight);
        fn_8003477C(0);
        fn_80035284(&gVideo.mWideTexture, 0);
        fn_80032AA4(1);
        fn_800327D4(0, kCoord2, kFromTexture, kAsItIs, false, kNotAfter);
        fn_80036C8C(1);
        fn_80036AEC(0, 0, 0, kNoLight);
        fn_80036468(0, kColorZero, kColorOne, kColorTexture, kColorZero);
        fn_8003656C(0, kTevAdd, kNoBias, kTimes1, true, kToPrev);
        fn_800364E8(0, kAZero, kAZero, kAZero, kAZero);
        fn_8003662C(0, kTevAdd, kNoBias, kTimes1, true, kToPrev);
        fn_80036A18(7, 0, 0, 7, 0);
        fn_80036F74(0, 1, 0, 0);
        fn_800370F8(false, 7, false);
        fn_80037170(1);
        fn_800333A4(0);
        fn_8003785C(60);
        fn_800322F4();
        fn_80031E54(9, 1);
        fn_80031E54(13, 1);
        fn_80032340(0, 9, 0, 4, 0);
        fn_80032340(0, 13, 1, 0, 0);
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        GXPosition2f32(0.0f, 0.0f);
        GXTexCoord2u8(0, 0);
        GXPosition2f32(640.0f, 0.0f);
        GXTexCoord2u8(1, 0);
        GXPosition2f32(640.0f, 304.0f);
        GXTexCoord2u8(1, 1);
        GXPosition2f32(0.0f, 304.0f);
        GXTexCoord2u8(0, 1);
        if (gVideo.mBlack == 0) OverlayDraw(0, (gGame.mHeight - kWideHeight) / 2);
        break;
    }
    case kVideoHalves:
        if (gVideo.mBlack != 0) {
            VideoDrawBlack();
        } else {
            OverlayDraw(0, 0);
        }
        break;
    }
}

void VideoCopyOut() {
    ForgetRenderer();
    CopyPart();
    switch (gVideo.mMode) {
    case kVideoNormal:
        fn_800370F8(true, 3, true);
        CopyFilter();
        fn_800370B8(true);
        if (gVideo.mKeep && !gVideo.mKept) {
            fn_80033BA0(gVideo.mModes[gVideo.mMode].mPixels[gVideo.mWrittenBuffer], false);
            const u16 top = gGame.x27c_ & 0xFFFE;
            const u16 height = (gVideo.mDrawn->mHeight - (top + gGame.x27e_)) & 0xFFFE;
            fn_800370F8(true, 3, true);
            fn_8003351C(0, top, gVideo.mDrawn->mWidth, height);
            fn_80033620(gVideo.mShown->mWidth, height, 4, false);
            fn_80033D10(gVideo.mModes[gVideo.mMode].mPixels[NEXT(gVideo.mWrittenBuffer)], true);
            fn_80034C34(&gVideo.mKeptTexture, gVideo.mModes[gVideo.mMode].mPixels[NEXT(gVideo.mWrittenBuffer)],
                        gVideo.mDrawn->mWidth, height, 4, 0, 0, 0);
            gVideo.mKeptTop = top;
            gVideo.mKeptHeight = height;
            gVideo.mKeptLeft = 0;
            gVideo.mKeptWidth = gVideo.mDrawn->mWidth;
            gVideo.mKept = true;
        } else {
            fn_80033BA0(gVideo.mModes[gVideo.mMode].mPixels[gVideo.mWrittenBuffer], true);
        }
        break;
    case kVideoWide:
        fn_800370F8(true, 3, true);
        fn_8003395C(false, gVideo.mDrawn->mPattern, true, gVideo.mShown->mFilter);
        fn_8003345C(0, 0, gVideo.mModes[0].mDrawn.mWidth, kWideHeight);
        fn_800335DC(gVideo.mModes[0].mDrawn.mWidth, kWideHeight);
        fn_80033838(1.0f);
        fn_800370B8(true);
        fn_80033BA0(gVideo.mModes[gVideo.mMode].mPixels[gVideo.mWrittenBuffer], true);
        break;
    case kVideoHalves: {
        // The lower half; two lines of it are in both
        const s32 lines = gVideo.mDrawn->mHeight - 2 - (gGame.x27e_ & 0xFFFE);
        const u16 width = gVideo.mDrawn->mWidth + 15;
        const s32 above = (width & ~15) * (lines - 2) * 2;
        if (gVideo.mKeep && !gVideo.mKept && gVideo.mKeptHalf) {
            fn_800370F8(false, 3, false);
            fn_8003351C(0, 2, gVideo.mDrawn->mWidth, lines);
            fn_80033620(gVideo.mShown->mWidth, lines, 4, false);
            fn_800370B8(true);
            fn_800337BC(2);
            fn_80033D10(static_cast<u8*>(gVideo.mKeptHalf) + above, false);
            fn_80032D4C();
            fn_80032B44();
            gVideo.mKept = true;
        }
        fn_800370F8(true, 7, true);
        CopyFilter();
        fn_800370B8(true);
        fn_800337BC(2);
        fn_8003345C(0, 2, gVideo.mDrawn->mWidth, lines);
        fn_800335DC(gVideo.mShown->mWidth, lines);
        fn_80033BA0(static_cast<u8*>(gVideo.mModes[gVideo.mMode].mPixels[gVideo.mWrittenBuffer]) + above, true);
        fn_800337BC(3);
        // and the rest is only cleared
        fn_8003345C(0, 0, gVideo.mDrawn->mWidth, 2);
        fn_80033BA0(gVideo.mModes[2].mPixels[2], true);
        fn_8003345C(0, lines, gVideo.mDrawn->mWidth, gVideo.mDrawn->mHeight - lines);
        fn_80033BA0(gVideo.mModes[2].mPixels[2], true);
        break;
    }
    }
}

void VideoEndFrame() {
    void* read;
    void* write;
    gVideo.mEndTick = OSGetTick();
    const BOOL enabled = OSDisableInterrupts();
    if (!gVideo.mOneByOne) {
        // The chip stops before it overwrites a buffer that may still be shown
        VideoDrawLast();
        fn_80032CAC();
        fn_80031628(fn_80031A34(), &read, &write);
        if (!gVideo.mBreakpoint) {
            fn_800316D0(write);
            gVideo.mBreakpoint = true;
        }
        gVideo.mFrames[gVideo.mWrittenFrame].mState = VideoFrame::kWritten;
        gVideo.mFrames[gVideo.mWrittenFrame].mEnd = write;
        gVideo.mFrames[gVideo.mWrittenFrame].mBuffer = gVideo.mWrittenBuffer;
        gVideo.mFrames[gVideo.mWrittenFrame].mMode = gVideo.mMode;
        gVideo.mNumWritten2++;
        Advance(&gVideo.mWrittenFrame, gVideo.mNumBuffers + 1);
        gGxFifo.mU8 = 0;
        gGxFifo.mU8 = 0;
        gGxFifo.mU8 = 0;
        gGxFifo.mU8 = 0;
        fn_80032B44();
        VideoCopyOut();
        fn_80032B44();
    } else {
        VideoDrawLast();
        VideoCopyOut();
        fn_80032CAC();
        fn_80031628(fn_80031A34(), &read, &write);
        if (!gVideo.mBreakpoint) {
            fn_800316D0(write);
            gVideo.mBreakpoint = true;
        }
        gVideo.mFrames[gVideo.mWrittenFrame].mState = VideoFrame::kWritten;
        gVideo.mFrames[gVideo.mWrittenFrame].mEnd = write;
        gVideo.mFrames[gVideo.mWrittenFrame].mBuffer = gVideo.mWrittenBuffer;
        gVideo.mFrames[gVideo.mWrittenFrame].mMode = gVideo.mMode;
        Advance(&gVideo.mWrittenFrame, gVideo.mNumBuffers + 1);
        gGxFifo.mU8 = 0;
        gGxFifo.mU8 = 0;
        gGxFifo.mU8 = 0;
        gGxFifo.mU8 = 0;
        fn_80032B44();
    }
    if (!gVideo.mHold) Advance(&gVideo.mWrittenBuffer, gVideo.mNumBuffers);
    gVideo.mInWork++;
    gVideo.mNumWritten++;
    OSRestoreInterrupts(enabled);
    gVideo.mInFrame = false;
}

f32 GameFrameDelta() {
    if (gVideo.mFramesLate != 0) {
        gVideo.mFramesLate--;
        gVideo.mLost = 0.0f;
        return 0.016683351f;
    }
    f32 lost = gVideo.mLost;
    if (lost >= 29.97f) lost = 29.97f;
    return 1.0f / (59.94f - lost);
}

void VideoSkipTimes() { gVideo.mFramesLate = 10; }

static inline void WaitUntilShown() {
    for (;;) {
        if (gVideo.mNextShown == gVideo.mDrawnBuffer &&
            gVideo.mBuffers[BEFORE(gVideo.mNextShown)].mState == VideoBuffer::kShown) {
            break;
        }
        fn_8003C448();
    }
}

void VideoWait(bool black) {
    if (black) {
        gVideo.mNextMode = kVideoNormal;
        for (s32 i = 0; i < gVideo.mNumBuffers + 1; i++) {
            gVideo.mBlack = 2;
            VideoWaitForRoom();
            VideoChangeMode();
            fn_8003738C(false, false);
            SmoothEdges();
            WholeView(gVideo.mDrawn);
            fn_80037B70(0, 0);
            PartOfScreen();
            VideoEndFrame();
        }
    }
    while (gVideo.mInWork > 0) OSSleepThread(&gVideo.mWaiting);
    WaitUntilShown();
    if (gVideo.mKeep && gVideo.mKept && gVideo.mKeptHalf) {
        // Both halves are there: the kept picture moves to the buffer that isn't shown
        gVideo.mStopped = true;
        gVideo.mHold = true;
        gVideo.mOneByOne = false;
        gVideo.mNextMode = kVideoNormal;
        gVideo.mMode = kVideoNormal;
        gVideo.mDrawn = &gVideo.mModes[gVideo.mMode].mDrawn;
        gVideo.mWrittenBuffer = gVideo.mShownBuffer;
        gVideo.mNextShown = gVideo.mDrawnBuffer = gVideo.mWrittenBuffer;
        gVideo.mBuffers[BEFORE(gVideo.mNextShown)].mState = VideoBuffer::kShown;
        const s32 lines = (((gVideo.mModes[0].mDrawn.mHeight - (gGame.x27c_ + gGame.x27e_)) & 0xFFFE) + 3) & ~3;
        DCInvalidateRange(reinterpret_cast<u32>(gVideo.mKeptHalf), lines * gVideo.mDrawn->mWidth * 2);
        MemCopy(gVideo.mModes[gVideo.mMode].mPixels[NEXT(gVideo.mWrittenBuffer)], gVideo.mKeptHalf,
                lines * gVideo.mDrawn->mWidth * 2);
        DCFlushRange(gVideo.mModes[gVideo.mMode].mPixels[NEXT(gVideo.mWrittenBuffer)], lines * gVideo.mDrawn->mWidth * 2);
        HeapFree(gVideo.mKeptHalf);
        gVideo.mKeptHalf = nullptr;
        gVideo.mKeptTop = gGame.x27c_ & 0xFFFE;
        gVideo.mKeptHeight = gVideo.mModes[2].mDrawn.mHeight * 2 - gVideo.mKeptTop - 2 - (gGame.x27e_ & 0xFFFE);
        gVideo.mKeptLeft = 0;
        gVideo.mKeptWidth = gVideo.mModes[2].mDrawn.mWidth;
        fn_80034C34(&gVideo.mKeptTexture, gVideo.mModes[gVideo.mMode].mPixels[NEXT(gVideo.mWrittenBuffer)], gVideo.mKeptWidth,
                    gVideo.mKeptHeight, 4, 0, 0, 0);
        gVideo.mStopped = false;
    }
    if (lbl_80096200) fn_7FD345A8(lbl_80096200);
}

void VideoNextFrame() {
    const s32 mode = gVideo.mFrames[gVideo.mDrawnFrame].mMode;
    gVideo.mFrames[gVideo.mDrawnFrame].mState = VideoFrame::kStarted;
    fn_800315C4(const_cast<u8*>(&gVideo.mFrames[gVideo.mDrawnFrame].mStatus[0]),
                const_cast<u8*>(&gVideo.mFrames[gVideo.mDrawnFrame].mStatus[1]),
                const_cast<u8*>(&gVideo.mFrames[gVideo.mDrawnFrame].mStatus[2]),
                const_cast<u8*>(&gVideo.mFrames[gVideo.mDrawnFrame].mStatus[3]),
                const_cast<u8*>(&gVideo.mFrames[gVideo.mDrawnFrame].mStatus[4]));
    gVideo.mDrawnFrame = (gVideo.mDrawnFrame + 1) % (gVideo.mNumBuffers + 1);
    gVideo.mFrames[gVideo.mDrawnFrame].mTick = OSGetTick();
    if (gVideo.mDrawnFrame != gVideo.mWrittenFrame) {
        fn_800316D0(gVideo.mFrames[gVideo.mDrawnFrame].mEnd);
        gVideo.mBreakpoint = true;
    } else {
        fn_80031768();
        gVideo.mBreakpoint = false;
    }
    if (!gVideo.mOneByOne) {
        gVideo.mBuffers[gVideo.mDrawnBuffer].mState = VideoBuffer::kDone;
        gVideo.mBuffers[gVideo.mDrawnBuffer].mMode = mode;
        if (!gVideo.mHold) gVideo.mDrawnBuffer = NEXT(gVideo.mDrawnBuffer);
    }
}

// How much of the time between two pictures of the screen the chip took; 1 when it was too slow.
static inline f32 Load() {
    f32 load;
    if (gVideo.mBuffers[gVideo.mDrawnBuffer].mState == VideoBuffer::kFree && !gVideo.mHold) {
        VideoNextFrame();
        const s32 ticks = OSGetTick() - gVideo.mShownTick;
        load = 1.0f - 59.94f * f32(ticks) / f32(TICKS_PER_SECOND);
        if (load < 0.0f) load = 0.0f;
    } else {
        gVideo.mFrames[gVideo.mDrawnFrame].mState = VideoFrame::kWaiting;
        load = 1.0f;
    }
    return load;
}

void VideoDrawDone() {
    gVideo.mNumDrawn++;
    gVideo.mNumDrawn2++;
    gVideo.mInWork--;
    OSWakeupThread(&gVideo.mWaiting);
    if (gVideo.mStopped) return;
    gVideo.mDrawTicks = OSGetTick() - gVideo.mFrames[gVideo.mDrawnFrame].mTick;
    if (gVideo.mOneByOne) {
        gVideo.mBuffers[gVideo.mDrawnBuffer].mState = VideoBuffer::kDone;
        gVideo.mBuffers[gVideo.mDrawnBuffer].mMode = gVideo.mFrames[gVideo.mDrawnFrame].mMode;
        gVideo.mDrawnBuffer = NEXT(gVideo.mDrawnBuffer);
        if (gVideo.mBuffers[gVideo.mDrawnBuffer].mState == VideoBuffer::kFree) {
            gVideo.mBuffers[gVideo.mDrawnBuffer].mState = VideoBuffer::kDrawing;
            VideoNextFrame();
            OSGetTick();
        } else {
            gVideo.mFrames[gVideo.mDrawnFrame].mState = VideoFrame::kWaiting;
        }
        return;
    }
    gVideo.mLoad = Load();
}

void VideoBeforeRetrace(u32 count) {
    if (gVideo.mStopped) return;
    const u32 now = OSGetTick();
    const s32 ticks = now - gVideo.mLateTick;
    if (gVideo.mPauseLeft != 0) {
        if (--gVideo.mPauseLeft == 0) {
            if (--gVideo.mPauses != 0) gVideo.mPauseLeft = 30;
        } else {
            return;
        }
    }
    if (gVideo.mHold && gVideo.mFrames[gVideo.mDrawnFrame].mState == VideoFrame::kWaiting) {
        gVideo.mBuffers[gVideo.mNextShown].mState = VideoBuffer::kDone;
    }
    if (gVideo.mBuffers[gVideo.mNextShown].mState == VideoBuffer::kDone) {
        if (gVideo.mShownBuffer < 0) fn_8003D130(false);
        if (gVideo.mShownMode != gVideo.mBuffers[gVideo.mNextShown].mMode) {
            gVideo.mShownMode = gVideo.mBuffers[gVideo.mNextShown].mMode;
            gVideo.mShown = &gVideo.mModes[gVideo.mShownMode].mShown;
            fn_8003C910(gVideo.mShown);
        }
        fn_8003D0C4(gVideo.mModes[gVideo.mShownMode].mPixels[gVideo.mNextShown]);
        fn_8003CFC0();
        gVideo.mBuffers[gVideo.mNextShown].mState = VideoBuffer::kShown;
        gVideo.mNumShown++;
        gVideo.mShownTick = now;
        const f32 rate = f32(TICKS_PER_SECOND) / f32(ticks);
        if (rate < gVideo.mLost) {
            gVideo.mLost = rate;
            if (rate <= 1.0f) {
                gVideo.mLost = 0.0f;
                gVideo.mLateTick = now - TICKS_PER_SECOND;
            }
        }
        if (gVideo.mHold && gVideo.mFrames[gVideo.mDrawnFrame].mState == VideoFrame::kWaiting) {
            VideoNextFrame();
            gVideo.mBuffers[gVideo.mNextShown].mState = VideoBuffer::kShown;
        }
    } else if (gVideo.mFramesLate == 0) {
        // Nothing new to show: how far apart such moments are says how many frames are lost
        gVideo.mLateTick = now;
        gVideo.mLost = f32(TICKS_PER_SECOND) / f32(ticks);
    }
}

void VideoAfterRetrace(u32 count) {
    if (gVideo.mStopped) return;
    if (gVideo.mBuffers[gVideo.mNextShown].mState == VideoBuffer::kShown && !gVideo.mHold) {
        if (gVideo.mShownBuffer >= 0) gVideo.mBuffers[gVideo.mShownBuffer].mState = VideoBuffer::kFree;
        gVideo.mShownBuffer = gVideo.mNextShown;
        gVideo.mNextShown = NEXT(gVideo.mNextShown);
        if (gVideo.mFrames[gVideo.mDrawnFrame].mState == VideoFrame::kWaiting) VideoNextFrame();
    } else if (gVideo.mBuffers[gVideo.mNextShown].mState == VideoBuffer::kShown && gVideo.mHold) {
        gVideo.mShownBuffer = gVideo.mNextShown;
    }
}

static inline void ChangeMode() {
    gVideo.mMode = gVideo.mNextMode;
    gVideo.mDrawn = &gVideo.mModes[gVideo.mMode].mDrawn;
    gVideo.mClear = true;
}

void VideoChangeMode() {
    if (gVideo.mBlack > 0) {
        if (--gVideo.mBlack == 0) gVideo.mClear = true;
    }
    if (gVideo.mNextMode == gVideo.mMode) return;
    if (gVideo.mMode == kVideoNormal && gVideo.mNextMode == kVideoWide) {
        if (gVideo.mWrittenBuffer != 0) {
            gVideo.mBlack = 1;
        } else {
            gVideo.mBlack = 5;
            ChangeMode();
        }
    } else if (gVideo.mMode == kVideoWide && gVideo.mNextMode == kVideoNormal) {
        if (gVideo.mWrittenBuffer != 1) {
            gVideo.mBlack = 1;
        } else {
            gVideo.mBlack = 2;
            ChangeMode();
        }
    } else if (gVideo.mMode == kVideoNormal && gVideo.mNextMode == kVideoHalves) {
        WaitUntilShown();
        gVideo.mOneByOne = true;
        ChangeMode();
    } else if (gVideo.mMode == kVideoHalves && gVideo.mNextMode == kVideoNormal) {
        WaitUntilShown();
        gVideo.mOneByOne = false;
        ChangeMode();
    } else {
        gVideo.mBlack = 2;
        gVideo.mClear = true;
        gVideo.mMode = gVideo.mNextMode;
        gVideo.mDrawn = &gVideo.mModes[gVideo.mMode].mDrawn;
    }
}

void VideoSetWide(bool on) { gVideo.mNextMode = on ? kVideoWide : kVideoNormal; }

bool VideoIsWide() { return gVideo.mNextMode == kVideoWide; }

void VideoSetHalves() { gVideo.mNextMode = kVideoHalves; }

void VideoDropKept() {
    gVideo.mNextMode = kVideoNormal;
    if (gVideo.mHold) {
        VideoWait(false);
        if (gVideo.mFrames[gVideo.mDrawnFrame].mState == VideoFrame::kWaiting) VideoNextFrame();
        gVideo.mBuffers[gVideo.mShownBuffer].mState = VideoBuffer::kShown;
        gVideo.mStopped = true;
        gVideo.mNextShown = gVideo.mDrawnBuffer = NEXT(gVideo.mShownBuffer);
        gVideo.mBuffers[gVideo.mDrawnBuffer].mState = VideoBuffer::kFree;
        gVideo.mWrittenBuffer = gVideo.mDrawnBuffer;
        gVideo.mHold = false;
        gVideo.mStopped = false;
    }
    gVideo.mKeep = false;
}

void VideoKeep() {
    if (gVideo.mNextMode != gVideo.mMode || gVideo.mBlack != 0) return;
    gVideo.mNextMode = gVideo.mMode;
    if (gVideo.mKeep) return;
    gVideo.mKeep = true;
    gVideo.mKept = false;
    if (gVideo.mMode != kVideoNormal) return;
    VideoWait(false);
    gVideo.mHold = true;
}

void* VideoGetKept(s32* width, s32* height, s32* y, s32* x) {
    if (!gVideo.mKeep || !gVideo.mKept) return nullptr;
    *y = gVideo.mKeptTop;
    *height = gVideo.mKeptHeight;
    *x = gVideo.mKeptLeft;
    *width = gVideo.mKeptWidth;
    return &gVideo.mKeptTexture;
}

void VideoBetweenHalves() {
    if (gVideo.mMode != kVideoHalves) return;
    const u16 top = gGame.x27c_ & 0xFFFE;
    const u16 lines = (gVideo.mDrawn->mHeight - top) & 0xFFFE;
    ForgetRenderer();
    if (gVideo.mBlack != 0) VideoDrawBlack();
    if (gVideo.mKeep && !gVideo.mKept && !gVideo.mKeptHalf) {
        const s32 all = (lines * 2 + 3) & ~3;
        gVideo.mKeptHalf = HeapAlloc(gVideo.mDrawn->mWidth * all * 2, 0);
        DCInvalidateRange(reinterpret_cast<u32>(gVideo.mKeptHalf), gVideo.mDrawn->mWidth * all * 2);
        fn_800370F8(false, 7, false);
        fn_8003351C(0, top, gVideo.mDrawn->mWidth, lines);
        fn_80033620(gVideo.mShown->mWidth, lines, 4, false);
        fn_80033D10(gVideo.mKeptHalf, false);
        fn_80032D4C();
    }
    if (gVideo.mBlack == 0) {
        OverlayDraw(0, 0);
        SetView(false);
        RestoreLens();
    }
    fn_8003345C(0, top, gVideo.mDrawn->mWidth, lines);
    fn_800335DC(gVideo.mShown->mWidth, lines);
    fn_800370F8(false, 7, true);
    CopyFilter();
    fn_800370B8(true);
    fn_80033BA0(gVideo.mModes[gVideo.mMode].mPixels[gVideo.mWrittenBuffer], true);
    fn_8003345C(0, 0, gVideo.mDrawn->mWidth, top);
    fn_80033BA0(gVideo.mModes[2].mPixels[2], true);
    fn_80037AC0(0, gVideo.mDrawn->mCopiedHeight / 2 - 2, gVideo.mDrawn->mWidth, gVideo.mDrawn->mCopiedHeight / 2 + 2);
    fn_80037B70(0, gVideo.mDrawn->mCopiedHeight / 2 - 2);
}

void VideoSetProgressive(bool progressive) {
    if (progressive) {
        gVideo.mModes[0].mDrawn = lbl_800666B4;
        gVideo.mModes[0].mShown = lbl_800666B4;
        gVideo.mModes[1].mDrawn = lbl_80066768;
        gVideo.mModes[1].mShown = lbl_800666B4;
        gVideo.mModes[2].mDrawn = lbl_800666F0;
        gVideo.mModes[2].mShown = lbl_800666F0;
        MemCopy(gVideo.mModes[0].mShown.mFilter, lbl_8006663C.mFilter, sizeof(lbl_8006663C.mFilter));
        MemCopy(gVideo.mModes[1].mShown.mFilter, lbl_8006663C.mFilter, sizeof(lbl_8006663C.mFilter));
        MemCopy(gVideo.mModes[2].mShown.mFilter, lbl_8006663C.mFilter, sizeof(lbl_8006663C.mFilter));
    } else {
        gVideo.mModes[0].mDrawn = lbl_8006663C;
        gVideo.mModes[0].mShown = lbl_8006663C;
        gVideo.mModes[1].mDrawn = lbl_80066768;
        gVideo.mModes[1].mShown = lbl_8006663C;
        gVideo.mModes[2].mDrawn = lbl_80066678;
        gVideo.mModes[2].mShown = lbl_80066678;
    }
    gVideo.mModes[0].mShown.mTop = gVideo.mTop + gGame.x27c_;
    gVideo.mModes[0].mShown.mShownHeight = (gVideo.mHeight - (gGame.x27c_ + gGame.x27e_)) & 0xFFFE;
    gVideo.mModes[0].mShown.mCopiedHeight = gVideo.mModes[0].mShown.mShownHeight;
    gVideo.mModes[2].mShown.mTop += gGame.x27c_;
    gVideo.mModes[2].mShown.mShownHeight -= (gGame.x27c_ + gGame.x27e_) & 0xFFFE;
    gVideo.mModes[2].mShown.mCopiedHeight = gVideo.mModes[2].mShown.mShownHeight;
    gVideo.mModes[1].mShown.mTop += (gVideo.mModes[1].mShown.mShownHeight - kWideHeight) >> 1;
    gVideo.mModes[1].mShown.mShownHeight = kWideHeight;
    gVideo.mModes[1].mShown.mCopiedHeight = kWideHeight;
    gVideo.mShown->mTop = gVideo.mTop + gGame.x27c_;
    gVideo.mShown->mShownHeight = (gVideo.mHeight - (gGame.x27c_ + gGame.x27e_)) & 0xFFFE;
    GXRenderModeObj* const shown = gVideo.mShown;
    shown->mCopiedHeight = shown->mShownHeight;
    fn_8003C448();
    fn_8003C910(gVideo.mShown);
    fn_8003CFC0();
    fn_8003C448();
    fn_8003C448();
    switch (gVideo.mMode) {
    case kVideoWide: PartOfScreen(); break;
    default: PartOfScreen(); break;
    }
}

void VideoCopyPicture(void* pixels, s32 half) {
    ForgetRenderer();
    u16 height;
    u16 y;
    if (half) {
        height = gGame.mHeight / 2;
        pixels = static_cast<u8*>(pixels) + gGame.mWidth * height * 2;
        y = 0;
    } else {
        height = gGame.mHeight;
        y = 0;
    }
    fn_8003351C(0, y, gGame.mWidth, gGame.mHeight);
    fn_80033620(gGame.mWidth, height, 4, false);
    CopyFilter();
    fn_800370F8(false, 7, true);
    fn_800370B8(true);
    fn_80033D10(pixels, true);
    fn_80032D4C();
}

void VideoCopyPart(void* pixels, s32 x, s32 y, s32 width, s32 height, s32 format) {
    ForgetRenderer();
    fn_8003351C(x, y, width, height);
    fn_80033620(width, height, format, false);
    CopyFilter();
    fn_800370F8(false, 7, true);
    fn_800370B8(true);
    fn_80033D10(pixels, true);
    fn_80032D4C();
}
