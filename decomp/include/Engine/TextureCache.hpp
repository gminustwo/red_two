#pragma once

#include "Engine/LruList.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// (0x7FD405C8 to 0x7FD40CEF) Where textures lie in the graphics chip's memory: up to 8 are kept there whole, the rest of it goes
// to 32 KB regions, whose textures take turns.

struct TextureCache {
    enum { kMaxRegions = 16, kMaxKept = 8 };

    s32 mNumKept;
    u32 mNumRegions;
    GXTexRegion mRegions[kMaxRegions];      // +0x008
    GXTexRegion mKeptRegions[kMaxKept];     // +0x108
    GXTlutRegion mPalettes;                 // +0x188
    GXTexObj* mKept[kMaxKept];              // +0x198
    GXTexObj* mTextures[kMaxRegions];       // +0x1B8: the last one in each region
    LruList* mOrder;                        // +0x1F8: of the regions
    s32 mByIndex;                           // +0x1FC
};
CHECK_OFFSETOF(TextureCache, mRegions, 0x8);
CHECK_OFFSETOF(TextureCache, mKept, 0x198);
CHECK_SIZEOF(TextureCache, 0x200);
extern TextureCache* lbl_80096230;

// A texture's user data: the region's number from bit 16 on, below it a bit for each region that must forget the old pixels
// first, and in the highest two bits:
enum TextureUserData {
    kTextureInRegion = 0x80000000,
    kTextureKept = 0x40000000,
    kTextureFixed = 0xC0000000,      // both: see fn_7FD40B54
    kTextureRegion = 0xF0000
};

TextureCache* fn_7FD405C8();                                    // makes it
void fn_7FD40634(TextureCache* cache, GXTexObj* texture);       // to be kept, after fn_7FD406C8
void fn_7FD4067C(TextureCache* cache, GXTexObj* texture);       // no longer
void fn_7FD406C8(TextureCache* cache);                          // divides the chip's memory up again
void fn_7FD408AC(GXTexObj* texture);                            // sends a kept texture there
GXTexRegion* fn_7FD408E4(const GXTexObj* texture);              // a kept texture's place
void fn_7FD40914(GXTexObj* texture);                            // its pixels are new
void fn_7FD40994(GXTexObj* texture);                            // forgets it
// GXInitTexObj without losing the user data.
void fn_7FD40A08(GXTexObj* texture, void* pixels, u16 width, u16 height, s32 format, s32 wrapS, s32 wrapT, u8 mipmap);
void fn_7FD40A84(TextureCache* cache);                          // empties the regions
void fn_7FD40B10(s32 byIndex);                                  // not 0: textures say themselves which region is theirs
void fn_7FD40B54(GXTexObj* texture, u32 region);                // and this tells them
GXTexRegion* TextureCacheRegion(GXTexObj* texture, s32 map);    // what the SDK calls for a texture's region
GXTexRegion* TextureCacheRegionByIndex(GXTexObj* texture, s32 map);
GXTlutRegion* TextureCachePalettes(u32 palette);
