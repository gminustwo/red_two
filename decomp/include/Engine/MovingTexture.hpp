#pragma once

#include "Sdk/GX.hpp"
#include "System/Heap.hpp"
#include "types.h"

// (0x7FD40030 to 0x7FD405C7) Textures made of several pictures that follow each other, like water.

struct MovingTexture : GXTexObj {
    void** mFrames;                 // +0x20: the pixels of each picture
    u32 mFrameSize;
    f32 mRate;                      // +0x28: pictures a second
    f32 mTime;                      // +0x2C: in pictures
    f32 mNumFrames;                 // +0x30
    u8 x34_;
    u16 mWidth;                     // +0x36
    u16 mHeight;
    s32 mFormat;                    // +0x3C
    u8 mMaxLevel;                   // +0x40: the number of the smallest copy, 0 for no copies
    f32 mMaxLod;                    // +0x44
    s32 mWrapS;
    s32 mWrapT;
    s32 mMinFilter;                 // +0x50
    s32 mMagFilter;
    f32 mMinLod;                    // +0x58
    f32 mBias;
    u8 mClampBias;                  // +0x60
    u8 mEdgeLod;
    s32 mAnisotropy;                // +0x64

    MovingTexture();
#ifndef __MWERKS__
    static void* operator new(unsigned long size) noexcept { return MemNew(size); }    // what new is in the game
#endif
};
CHECK_OFFSETOF(MovingTexture, mWidth, 0x36);
CHECK_OFFSETOF(MovingTexture, mClampBias, 0x60);
CHECK_SIZEOF(MovingTexture, 0x68);

struct MovingTextures {
    enum { kMax = 64 };

    u32 mCount;
    MovingTexture* mItems[kMax];
};
CHECK_SIZEOF(MovingTextures, 0x104);
extern MovingTextures* lbl_80096228;

void fn_7FD40030();                                             // makes the list
MovingTexture* fn_7FD400F8(MovingTexture* texture, s16 how);     // the destructor; how > 0: frees it as well
void fn_7FD401D0(MovingTexture* texture, u8* pixels);           // all pictures, one after another with their smaller copies
void fn_7FD4039C(MovingTexture* texture, u16 width, u16 height, s32 format, s32 wrapS, s32 wrapT, u8 maxLevel, u32 frames);
void fn_7FD40424(MovingTexture* texture, s32 minFilter, s32 magFilter, f32 minLod, f32 maxLod, f32 bias, u8 clampBias,
                 u8 edgeLod, s32 anisotropy);
void fn_7FD40448(MovingTexture* texture, u8 r4, f32 rate);      // starts it
GXTexObj* fn_7FD404B4(GXTexObj* texture);                       // the picture to use now
void fn_7FD404B8(f32 delta);                                    // moves all of them on
