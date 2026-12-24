#pragma once

#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "types.h"

// (0x7FD436D4 to 0x7FD47FFF) The way of a picture from the graphics chip to the
// screen. The game writes up to two frames ahead of the chip; interrupts of the chip and of the screen let it go on with the next
// one (a breakpoint in its commands stops it) and show what is done.

enum VideoMode {
    kVideoNormal,
    kVideoWide,                 // black bars and smooth edges: 264 lines are drawn, stretched to 304
    kVideoHalves                // smooth edges in the whole picture: it is drawn twice, half of it at a time
};

// A picture for the screen.
struct VideoBuffer {
    enum State {
        kDone,                  // waits to be shown
        kShown,
        kFree,
        kDrawing
    };

    s32 mState;
    s32 mMode;                  // the VideoMode it was drawn in
};

// The commands for one picture.
struct VideoFrame {
    enum State {
        kWaiting,               // for a free buffer
        kWritten,
        kStarted                // or never used
    };

    s32 mState;
    void* mEnd;                 // +0x04: where its commands end
    s32 mBuffer;
    u32 mTick;                  // +0x0C: when the chip began
    s32 mMode;
    u8 mStatus[5];              // +0x14: what fn_800315C4 said
};
CHECK_SIZEOF(VideoFrame, 0x1C);

struct VideoModeData {
    enum { kMaxBuffers = 3 };

    void* mPixels[kMaxBuffers];         // the last one is extra: see VideoInit
    GXRenderModeObj mDrawn;             // +0x0C
    GXRenderModeObj mShown;             // +0x48
};
CHECK_SIZEOF(VideoModeData, 0x84);

// Everything that the interrupts touch is volatile.
struct Video {
    enum { kMaxBuffers = 2, kNumModes = 3 };

    bool mInFrame;                      // between VideoBeginFrame and VideoEndFrame
    s32 mPauses;                        // +0x04: these two let the screen stand still for a while, a guess; never set
    u32 mPauseLeft;
    volatile VideoBuffer mBuffers[kMaxBuffers];         // +0x0C
    volatile VideoFrame mFrames[kMaxBuffers + 1];       // +0x1C
    s32 mNextMode;                      // +0x70: VideoMode wanted
    s32 mMode;                          // +0x74: and the one the game draws in
    volatile s32 mShownMode;            // +0x78
    VideoModeData mModes[kNumModes];    // +0x7C
    f32 mStretch;                       // +0x208: of the lines while they are copied out
    s32 mBlack;                         // +0x20C: so many more pictures stay black
    volatile bool mClear;               // +0x210: the next picture has to clear the chip's memory itself
    u8 x211_[3];
    volatile bool mKeep;                // +0x214: keep the picture as a texture
    volatile bool mKept;                // +0x215: done
    GXTexObj mKeptTexture;              // +0x218
    u16 mKeptTop;                       // +0x238
    u16 mKeptHeight;
    u16 mKeptLeft;
    u16 mKeptWidth;
    void* volatile mKeptHalf;           // +0x240: half of the picture for kVideoHalves
    s32 mNumBuffers;                    // +0x244
    volatile bool mOneByOne;            // +0x248: the chip finishes a picture before it is given the next, for kVideoHalves
    volatile bool mHold;                // +0x249: no new picture is shown
    volatile s32 mDrawnFrame;           // +0x24C: the place in mFrames that the chip is at
    volatile s32 mWrittenFrame;         // +0x250: and the game
    volatile s32 mWrittenBuffer;        // +0x254: the place in mBuffers that the game draws for
    volatile s32 mInWork;               // +0x258: pictures that the chip isn't through with
    volatile s32 mNextShown;            // +0x25C: the place in mBuffers to show next
    volatile s32 mDrawnBuffer;          // +0x260: that the chip draws for
    volatile s32 mShownBuffer;          // +0x264: on the screen; -1 before the first
    volatile bool mStopped;             // +0x268: the interrupts do nothing
    volatile bool mBreakpoint;          // +0x269
    u32 mFramesLate;                    // +0x26C: so many frames are not measured, as after loading
    volatile u32 mNumShown;             // +0x270
    volatile u32 mNumWritten;           // +0x274
    volatile u32 mNumDrawn;             // +0x278
    volatile u32 mShownTick;            // +0x27C
    volatile u32 mNumWritten2;          // +0x280
    volatile u32 mNumDrawn2;            // +0x284
    volatile f32 mLoad;                 // +0x288: of the chip, 1 when it is too slow
    volatile f32 mLost;                 // +0x28C: frames in a second fewer than the screen shows
    volatile u32 mLateTick;             // +0x290
    u32 mEndTick;                       // +0x294
    u32 mWaitTicks;                     // +0x298: how long the game waited for the chip
    volatile u32 mDrawTicks;            // +0x29C: how long the chip took
    void* volatile mMemory;             // +0x2A0: all pictures
    volatile s32 mSize;                 // +0x2A4: of one
    volatile s32 mWideSize;             // +0x2A8: in kVideoWide
    GXTexObj mWideTexture;              // +0x2AC: what was drawn in kVideoWide
    void* volatile mCommands;           // +0x2CC
    GXRenderModeObj* mDrawn;            // +0x2D0: of mMode
    GXRenderModeObj* volatile mShown;   // +0x2D4: of mShownMode
    u16 mTop;                           // +0x2D8: mShown's own, without the game's margins
    u16 mHeight;
    OSThreadQueue mWaiting;             // +0x2DC: for a picture to be drawn
};
CHECK_OFFSETOF(Video, mFrames, 0x1C);
CHECK_OFFSETOF(Video, mModes, 0x7C);
CHECK_OFFSETOF(Video, mKeptHalf, 0x240);
CHECK_OFFSETOF(Video, mShownTick, 0x27C);
CHECK_OFFSETOF(Video, mWideTexture, 0x2AC);
CHECK_OFFSETOF(Video, mWaiting, 0x2DC);
CHECK_SIZEOF(Video, 0x2E4);
extern Video gVideo;

void VideoInit(s32 buffers, s32 width);                     // starts the chip and the screen
void VideoReset(bool oneByOne);                             // starts over with an empty screen
void VideoSetSize(s32 width, s32 height, bool own, s32 r6); // drawing for a texture of that height; own false: for the screen again
void VideoSetSizeInFrame(bool own, s32 height, f32 stretch);// the same within a frame
void VideoSetPart();                                        // the part of the picture that is drawn to
void VideoSetView(bool nearer);                             // moves what is drawn a little to the front
void VideoSetMargins(s32 r3);                               // tells the screen its margins
void VideoNoSmoothEdges();                                  // the picture without smooth edges
void VideoBeginFrame();                                     // a new frame: first textures and shadows are drawn
void VideoSmoothEdges();                                    // smooth edges as the mode says
void VideoBeginPicture(bool world);                         // then the picture itself; world: with the game's camera
void VideoWaitForRoom();                                    // waits until there is room for another frame
void VideoDrawBlack();                                      // everything black
void VideoDrawLast();                                       // what comes last in every picture: the overlay
void VideoCopyOut();                                        // copies the picture out
void VideoEndFrame();                                       // the frame's end
void VideoSkipTimes();                                      // the next ten frames take a normal time, whatever they take
void VideoWait(bool black);                                 // waits until all is drawn; black: and the screen is empty
void VideoNextFrame();                                      // the chip goes on with the next picture
void VideoDrawDone();                                       // called when the chip is through with one
void VideoBeforeRetrace(u32 count);                         // called when the screen begins a new picture
void VideoAfterRetrace(u32 count);                          // and when it has begun
void VideoChangeMode();                                     // changes over to mNextMode
void VideoSetWide(bool on);                                 // asks for kVideoWide or kVideoNormal
bool VideoIsWide();                                         // whether kVideoWide is asked for
void VideoSetHalves();                                      // asks for kVideoHalves
void VideoDropKept();                                       // gives the kept picture up, and the screen goes on
void VideoKeep();                                           // keeps the next picture and holds the screen
void* VideoGetKept(s32* width, s32* height, s32* y, s32* x);// the kept picture's texture, null before it is done
void VideoBetweenHalves();                                  // between the halves of kVideoHalves
void VideoSetProgressive(bool progressive);                 // 480p, or 480i again
void VideoCopyPicture(void* pixels, s32 half);              // the picture drawn so far; half: the second half of it
void VideoCopyPart(void* pixels, s32 x, s32 y, s32 width, s32 height, s32 format);
