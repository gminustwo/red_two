#pragma once

#include "Engine/Vec.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// The lights of a frame: added again for each one, sent to the chip's memory in fn_7FD2E924. Before a thing is drawn, one of
// the last functions picks up to eight of them.
struct PointLight {
    enum { kDirectional = 1, kPoint = 2, kCone = 3 };                   // mKind
    enum { kSun = 1, kMainPart = 2, kFirst = 4 };                       // mFlags; the last one goes before others

    s32 mKind;
    s32 mFlags;                         // +0x04
    u32 mSets;                          // +0x08: which LevelLights it belongs to
    u16 mIndex;                         // +0x0C: its own
    Vec3 mPos;                          // +0x10
    Vec3 mViewPos;                      // +0x1C: as the camera sees it
    Vec3 mWay;                          // +0x28
    Vec3 mViewWay;                      // +0x34
    f32 mRange;                         // +0x40
    f32 mOrder;                         // +0x44: small ones go first: how far its edge is from the camera
    GXColor mColor;                     // +0x48
    f32 mAngle;                         // +0x4C: of the cone
};
CHECK_SIZEOF(PointLight, 0x50);
extern s32 lbl_800961B0;                // the number of the sun among the chosen lights, or -1

void fn_7FD2E6F8(f32 range, s32 buffers, s32 reserved);     // sets up; range: where lights start to fade
void fn_7FD2E900();                                         // a new frame, without lights
const PointLight* fn_7FD2E90C(u32* count);
void fn_7FD2E924();
void fn_7FD2EBDC(s32 most);                                 // how many of the chip's lights may be used
void fn_7FD2EBE4(u32 lights, s32 flags, const GXColor* color, const Vec3* direction);           // adds a sun
s32 fn_7FD2F0E4(s32 lights, Vec3* ways, GXColor* colors, u32 most);         // the suns of a set, as the camera sees them
void fn_7FD2F168();                                         // chooses the suns only
void fn_7FD2F26C(const Vec3* middle, f32 radius);           // and what shines on this ball
void fn_7FD2F3D4(const Mtx34* view);                        // the suns, seen by another camera
