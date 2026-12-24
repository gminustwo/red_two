#pragma once

#include "Sdk/GX.hpp"

// How the library's own files write to the chip, and what they call of each other

// gGxFifo's commands
enum { kLoadCp = 0x08, kLoadXf = 0x10, kLoadBp = 0x61 };

#define SetBits(bits, mask, value)              \
    do {                                        \
        (bits) = ((bits) & ~(mask)) | (value);  \
    } while (0)
#define SetNumber(bits, number) SetBits(bits, 0xFF000000, (number) << 24)
#define Put8(value)                             \
    do {                                        \
        gGxFifo.mU8 = (value);                  \
    } while (0)
#define Put32(value)                            \
    do {                                        \
        gGxFifo.mU32 = (value);                 \
    } while (0)
#define SendBp(value)                           \
    do {                                        \
        Put8(kLoadBp);                          \
        Put32(value);                           \
    } while (0)
// The same for a number made for it, which is worked out before anything is sent
#define SendNewBp(value)                        \
    do {                                        \
        u32 number_ = (value);                  \
        SendBp(number_);                        \
    } while (0)
#define SendCp(place, value)                    \
    do {                                        \
        Put8(kLoadCp);                          \
        Put8(place);                            \
        Put32(value);                           \
    } while (0)
#define SendXf(place, value)                    \
    do {                                        \
        u32 number_ = (value);                  \
        Put8(kLoadXf);                          \
        Put32(place);                           \
        Put32(number_);                         \
    } while (0)

void fn_800362A0();                                         // makes the textures' unit finish what came before
void fn_80033024();                                         // GXMisc: takes over the interrupts of the last stage
void fn_80037BDC(s32 attribute);                             // GXTransform: sends the half of mMatrixLow and mMatrixHigh that holds it
void GXSendVertexParts();                                   // GXAttr: what mDirty's bit 3 stands for
void GXSendVertexFormats();                                 // and bit 4
void GXSendEmptyVertices();                                 // GXGeometry: so that the chip takes a change in
void GXSendGenMode();                                       // GXGeometry
void GXSendTexSizes();                                      // GXTexture
void GXSendIndirectMask();                                  // GXBump
void GXTileShifts(s32 format, u32* across, u32* down);
void GXCountTiles(s32 format, u16 width, u16 height, u32* across, u32* down, u32* planes);      // GXTexture
void fn_8003740C(f32 nearZ, f32 width);                     // empty: something about the fog and the viewport
void GXSendMatrix4x3(const Mtx34* m, volatile void* to);     // GXTransform: these three write to gGxFifo
void GXSendMatrix3x3(const Mtx34* m, volatile void* to);
void GXSendMatrix4x2(const Mtx34* m, volatile void* to);
