#include "Sdk/GXCommand.hpp"
#include "Sdk/Mem.hpp"

#ifdef __MWERKS__
#pragma bool off                         // it was C
#endif

// Textures, their palettes, and the chip's memory that both are loaded into.

// The commands for each of the eight textures at a time
static u8 sTexMode0Ids[8] = {0x80, 0x81, 0x82, 0x83, 0xA0, 0xA1, 0xA2, 0xA3};
static u8 sTexMode1Ids[8] = {0x84, 0x85, 0x86, 0x87, 0xA4, 0xA5, 0xA6, 0xA7};
static u8 sTexImage0Ids[8] = {0x88, 0x89, 0x8A, 0x8B, 0xA8, 0xA9, 0xAA, 0xAB};
static u8 sTexImage1Ids[8] = {0x8C, 0x8D, 0x8E, 0x8F, 0xAC, 0xAD, 0xAE, 0xAF};
static u8 sTexImage2Ids[8] = {0x90, 0x91, 0x92, 0x93, 0xB0, 0xB1, 0xB2, 0xB3};
static u8 sTexImage3Ids[8] = {0x94, 0x95, 0x96, 0x97, 0xB4, 0xB5, 0xB6, 0xB7};
static u8 sTexTlutIds[8] = {0x98, 0x99, 0x9A, 0x9B, 0xB8, 0xB9, 0xBA, 0xBB};
static u8 sMinFilterBits[6] = {0, 4, 1, 5, 2, 6};

// The formats by the size of their tiles. Those above 15 are only for copies and depths
#define TILES_8_BY_8 0x00: case 0x08: case 0x0E: case 0x20: case 0x30
#define TILES_8_BY_4                                                                                                      \
    0x01: case 0x02: case 0x09: case 0x11: case 0x22: case 0x27: case 0x28: case 0x29: case 0x2A: case 0x39: case 0x3A
#define TILES_4_BY_4                                                                                                      \
    0x03: case 0x04: case 0x05: case 0x06: case 0x0A: case 0x13: case 0x16: case 0x23: case 0x2B: case 0x2C: case 0x3C

#define TilesOf(size, shift) (((size) + (1 << (shift)) - 1) >> (shift))
#define Log2(x) (31 - __cntlzw(x))

#ifndef __MWERKS__
static inline s32 __cntlzw(u32 x) { return x ? __builtin_clz(x) : 32; }
#endif

void GXTileShifts(s32 format, u32* across, u32* down) {
    switch (format) {
    case TILES_8_BY_8:
        *across = 3;
        *down = 3;
        break;
    case TILES_8_BY_4:
        *across = 3;
        *down = 2;
        break;
    case TILES_4_BY_4:
        *across = 2;
        *down = 2;
        break;
    default:
        *across = *down = 0;
        break;
    }
}

u32 fn_80034A10(u16 width, u16 height, s32 format, u8 mipmap, u8 maxLod) {
    u32 across, down;
    switch (format) {
    case TILES_8_BY_8:
        across = 3;
        down = 3;
        break;
    case TILES_8_BY_4:
        across = 3;
        down = 2;
        break;
    case TILES_4_BY_4:
        across = 2;
        down = 2;
        break;
    default:
        across = down = 0;
        break;
    }
    u32 bytes;
    if (u32(format) == 6 || u32(format) == 0x16) bytes = 64;
    else bytes = 32;
    u32 size, columns, rows;
    if (mipmap == 1) {
        size = 0;
        for (u32 level = 0; level < maxLod; level++) {
            columns = TilesOf(width, across);
            rows = TilesOf(height, down);
            size += bytes * (columns * rows);
            if (width == 1 && height == 1) break;
            width = width > 1 ? width >> 1 : 1;
            height = height > 1 ? height >> 1 : 1;
        }
    } else {
        columns = TilesOf(width, across);
        rows = TilesOf(height, down);
        size = bytes * (columns * rows);
    }
    return size;
}

void GXCountTiles(s32 format, u16 width, u16 height, u32* across, u32* down, u32* planes) {
    u32 shiftX, shiftY;
    switch (format) {
    case TILES_8_BY_8:
        shiftX = 3;
        shiftY = 3;
        break;
    case TILES_8_BY_4:
        shiftX = 3;
        shiftY = 2;
        break;
    case TILES_4_BY_4:
        shiftX = 2;
        shiftY = 2;
        break;
    default:
        shiftX = shiftY = 0;
        break;
    }
    if (width == 0) width = 1;
    if (height == 0) height = 1;
    *across = TilesOf(width, shiftX);
    *down = TilesOf(height, shiftY);
    *planes = format == 6 || format == 0x16 ? 2 : 1;
}

void fn_80034C34(void* object, void* pixels, u16 width, u16 height, s32 format, s32 wrapS, s32 wrapT, u8 mipmap) {
    GXTexObj* const texture = static_cast<GXTexObj*>(object);
    u16 across, down;
    fn_80005298(texture, 0, sizeof(GXTexObj));
    SetBits(texture->mMode0, 3, wrapS);
    SetBits(texture->mMode0, 0xC, wrapT << 2);
    SetBits(texture->mMode0, 0x10, 1 << 4);
    if (mipmap) {
        texture->mFlags |= 1;
        SetBits(texture->mMode0, 0xE0, 6 << 5);
        u32 levels;
        if (width > height) levels = Log2(width);
        else levels = Log2(height);
        SetBits(texture->mMode1, 0xFF00, u8(16.0f * levels) << 8);
    } else {
        SetBits(texture->mMode0, 0xE0, 4 << 5);
    }
    texture->mFormat = format;
    SetBits(texture->mImage0, 0x3FF, width - 1);
    SetBits(texture->mImage0, 0xFFC00, (height - 1) << 10);
    SetBits(texture->mImage0, 0xF00000, (format & 0xF) << 20);
    const u32 at = reinterpret_cast<u32>(pixels) >> 5 & 0x1FFFFFF;
    SetBits(texture->mImage3, 0x1FFFFF, at);
    switch (format & 0xF) {
    case 0:
    case 8:
        texture->mTileKind = 1;
        across = 3;
        down = 3;
        break;
    case 1:
    case 2:
    case 9:
        texture->mTileKind = 2;
        across = 3;
        down = 2;
        break;
    case 3:
    case 4:
    case 5:
    case 10:
        texture->mTileKind = 2;
        across = 2;
        down = 2;
        break;
    case 6:
        texture->mTileKind = 3;
        across = 2;
        down = 2;
        break;
    case 14:
        texture->mTileKind = 0;
        across = 3;
        down = 3;
        break;
    default:
        texture->mTileKind = 2;
        across = 2;
        down = 2;
        break;
    }
    const u32 columns = TilesOf(width, across);
    const u32 rows = TilesOf(height, down);
    texture->mTiles = columns * rows & 0x7FFF;
    texture->mFlags |= 2;
}

void fn_80034E88(void* object, void* pixels, u16 width, u16 height, s32 format, s32 wrapS, s32 wrapT, u8 mipmap,
                 u32 palette) {
    fn_80034C34(object, pixels, width, height, format, wrapS, wrapT, mipmap);
    GXTexObj* const texture = static_cast<GXTexObj*>(object);
    texture->mFlags &= ~2;
    texture->mPalette = palette;
}

void fn_80034ED0(void* object, s32 minFilter, s32 magFilter, f32 minLod, f32 maxLod, f32 bias, u8 clampBias, u8 edgeLod,
                 s32 anisotropy) {
    GXTexObj* const texture = static_cast<GXTexObj*>(object);
    if (bias < -4.0f) bias = -4.0f;
    else if (bias >= 4.0f) bias = 3.99f;
    SetBits(texture->mMode0, 0x1FE00, u8(s32(32.0f * bias)) << 9);
    SetBits(texture->mMode0, 0x10, (magFilter == 1 ? 1 : 0) << 4);
    SetBits(texture->mMode0, 0xE0, sMinFilterBits[minFilter] << 5);
    SetBits(texture->mMode0, 0x100, (edgeLod ? 0 : 1) << 8);
    SetBits(texture->mMode0, 0x20000, 0);
    SetBits(texture->mMode0, 0x40000, 0);
    SetBits(texture->mMode0, 0x180000, anisotropy << 19);
    SetBits(texture->mMode0, 0x200000, clampBias << 21);
    if (minLod < 0.0f) minLod = 0.0f;
    else if (minLod > 10.0f) minLod = 10.0f;
    const u8 nearest = u8(16.0f * minLod);
    if (maxLod < 0.0f) maxLod = 0.0f;
    else if (maxLod > 10.0f) maxLod = 10.0f;
    SetBits(texture->mMode1, 0xFF, nearest);
    const u8 farthest = u8(16.0f * maxLod);
    SetBits(texture->mMode1, 0xFF00, farthest << 8);
}

void fn_80035064(GXTexObj* texture, u32 data) { texture->mUserData = data; }

u32 fn_8003506C(const GXTexObj* texture) { return texture->mUserData; }

void* fn_80035074(const GXTexObj* texture) { return reinterpret_cast<void*>((texture->mImage3 & 0x1FFFFF) << 5); }

u16 fn_80035080(const GXTexObj* texture) { return (texture->mImage0 & 0x3FF) + 1; }

u16 fn_80035090(const GXTexObj* texture) { return (texture->mImage0 >> 10 & 0x3FF) + 1; }

s32 fn_800350A0(const GXTexObj* texture) { return texture->mFormat; }

f32 fn_800350A8(const GXTexObj* texture) { return (texture->mMode1 >> 8 & 0xFF) / 16.0f; }

void fn_800350DC(GXTexObj* texture, GXTexRegion* region, s32 map) {
    SetNumber(texture->mMode0, sTexMode0Ids[map]);
    SetNumber(texture->mMode1, sTexMode1Ids[map]);
    SetNumber(texture->mImage0, sTexImage0Ids[map]);
    SetNumber(region->mEven, sTexImage1Ids[map]);
    SetNumber(region->mOdd, sTexImage2Ids[map]);
    SetNumber(texture->mImage3, sTexImage3Ids[map]);
    SendBp(texture->mMode0);
    SendBp(texture->mMode1);
    SendBp(texture->mImage0);
    SendBp(region->mEven);
    SendBp(region->mOdd);
    SendBp(texture->mImage3);
    if (!(texture->mFlags & 2)) {
        GXTlutRegion* const palette = gGx->mTlutRegionCallback(texture->mPalette);
        SetNumber(palette->mPalette.mFormat, sTexTlutIds[map]);
        SendBp(palette->mPalette.mFormat);
    }
    gGx->mTexImages[map] = texture->mImage0;
    gGx->mTexModes[map] = texture->mMode0;
    gGx->mDirty |= 1;
    gGx->mNoFlush = 1;
}

void fn_80035284(void* texture, s32 map) {
    GXTexRegion* const region = gGx->mTexRegionCallback(static_cast<GXTexObj*>(texture), map);
    fn_800350DC(static_cast<GXTexObj*>(texture), region, map);
}

void fn_800352D8(GXTlutObj* palette, void* colors, s32 format, u16 count) {
    palette->mFormat = 0;
    SetBits(palette->mFormat, 0xC00, format << 10);
    SetBits(palette->mAddress, 0x1FFFFF, (reinterpret_cast<u32>(colors) & 0x3FFFFFFF) >> 5);
    SetNumber(palette->mAddress, 0x64);
    palette->mCount = count;
}

void fn_80035320(GXTlutObj* palette, u32 name) {
    GXTlutRegion* const region = gGx->mTlutRegionCallback(name);
    fn_800362A0();
    SendBp(palette->mAddress);
    SendBp(region->mPlace);
    fn_800362A0();
    const u32 place = region->mPlace & 0x3FF;
    SetBits(palette->mFormat, 0x3FF, place);
    region->mPalette = *palette;
}

void fn_800353BC(GXTexRegion* region, u8 is32Bit, u32 even, s32 evenSize, u32 odd, s32 oddSize) {
    u32 size;
    switch (evenSize) {
    case 0: size = 3; break;            // 32 KB
    case 1: size = 4; break;            // 128
    case 2: size = 5; break;            // 512
    }
    region->mEven = 0;
    SetBits(region->mEven, 0x7FFF, even >> 5);
    SetBits(region->mEven, 0x38000, size << 15);
    SetBits(region->mEven, 0x1C0000, size << 18);
    SetBits(region->mEven, 0x200000, 0);
    switch (oddSize) {
    case 0: size = 3; break;
    case 1: size = 4; break;
    case 2: size = 5; break;
    case 3: size = 0; break;            // none
    }
    region->mOdd = 0;
    SetBits(region->mOdd, 0x7FFF, odd >> 5);
    SetBits(region->mOdd, 0x38000, size << 15);
    SetBits(region->mOdd, 0x1C0000, size << 18);
    region->mIs32Bit = is32Bit;
    region->mIsCache = 1;
}

void fn_800354DC(GXTexRegion* region, u32 even, u32 evenSize, u32 odd, u32 oddSize) {
    region->mEven = 0;
    SetBits(region->mEven, 0x7FFF, even >> 5);
    SetBits(region->mEven, 0x38000, 0);
    SetBits(region->mEven, 0x1C0000, 0);
    SetBits(region->mEven, 0x200000, 1 << 21);
    region->mOdd = 0;
    SetBits(region->mOdd, 0x7FFF, odd >> 5);
    SetBits(region->mOdd, 0x38000, 0);
    SetBits(region->mOdd, 0x1C0000, 0);
    region->mIs32Bit = 0;
    region->mIsCache = 0;
    region->mEvenSize = evenSize >> 5;
    region->mOddSize = oddSize >> 5;
}

void fn_8003556C(GXTlutRegion* region, u32 address, s32 size) {
    region->mPlace = 0;
    address -= 0x80000;
    SetBits(region->mPlace, 0x3FF, address >> 9);
    SetBits(region->mPlace, 0x1FFC00, size << 10);
    SetNumber(region->mPlace, 0x65);
}

void fn_800355B4(GXTexRegion* region) {
    s32 evenWidth = (region->mEven >> 15 & 7) - 1;
    s32 evenHeight = (region->mEven >> 18 & 7) - 1;
    s32 oddWidth = (region->mOdd >> 15 & 7) - 1;
    s32 oddHeight = (region->mOdd >> 18 & 7) - 1;
    if (evenWidth < 0) evenWidth = 0;
    if (evenHeight < 0) evenHeight = 0;
    if (oddWidth < 0) oddWidth = 0;
    if (oddHeight < 0) oddHeight = 0;
    s32 count = evenWidth + evenHeight;
    if (region->mIs32Bit) count += oddWidth + oddHeight - 2;
    u32 even = 0;
    SetBits(even, 0x1FF, region->mEven >> 6 & 0x1FF);
    SetBits(even, 0x1E00, count << 9);
    SetNumber(even, 0x66);
    u32 odd;
    if (oddWidth != 0) {
        count = oddWidth + oddHeight;
        if (region->mIs32Bit) count += evenWidth + evenHeight - 2;
        odd = (region->mOdd >> 6 & 0x1FF) | count << 9;
        SetNumber(odd, 0x66);
    }
    fn_800362A0();
    SendBp(even);
    if (oddWidth != 0) SendBp(odd);
    fn_800362A0();
}

void fn_800356C0() {
    fn_800362A0();
    SendBp(0x66001000);
    SendBp(0x66001100);
    fn_800362A0();
}

GXTexRegionCallback fn_80035708(GXTexRegionCallback function) {
    const GXTexRegionCallback before = gGx->mTexRegionCallback;
    gGx->mTexRegionCallback = function;
    return before;
}

GXTlutRegionCallback fn_8003571C(GXTlutRegionCallback function) {
    const GXTlutRegionCallback before = gGx->mTlutRegionCallback;
    gGx->mTlutRegionCallback = function;
    return before;
}

static inline u32 Tiles(s32 format, u16 width, u16 height) {
    u32 columns, rows;
    u32 across, down;
    GXTileShifts(format, &across, &down);
    if (width == 0) width = 1;
    if (height == 0) height = 1;
    columns = TilesOf(width, across);
    rows = TilesOf(height, down);
    return columns * rows;
}

// Levels go to the two halves of the chip's memory in turns, 32-bit ones to both
void fn_80035730(const GXTexObj* texture, GXTexRegion* region) {
    u32 countWord;
    u32 width, height;
    u32 maxLevel = 0;
    u32 fromWord, evenWord, oddWord;
    u32 from = texture->mImage3 & 0x1FFFFF;
    u32 even = region->mEven & 0x7FFF;
    const u8 is32Bit = (texture->mImage0 >> 20 & 0xF) == 6;
    u32 odd = region->mOdd & 0x7FFF;
    u32 count = texture->mTiles;
    fromWord = 0;
    SetBits(fromWord, 0x1FFFFF, from);
    SetNumber(fromWord, 0x60);
    evenWord = 0;
    SetBits(evenWord, 0x7FFF, even);
    SetNumber(evenWord, 0x61);
    oddWord = 0;
    SetBits(oddWord, 0x7FFF, odd);
    SetNumber(oddWord, 0x62);
    countWord = 0;
    SetNumber(countWord, 0x63);
    SetBits(countWord, 0x7FFF, count);
    SetBits(countWord, 0x18000, texture->mTileKind << 15);
    if ((texture->mFlags & 1) == 1) {
        width = (texture->mImage0 & 0x3FF) + 1;
        height = (texture->mImage0 >> 10 & 0x3FF) + 1;
        if (width > height) maxLevel = u16(Log2(width));
        else maxLevel = u16(Log2(height));
    }
    fn_800362A0();
    SendBp(fromWord);
    SendBp(evenWord);
    SendBp(oddWord);
    SendBp(countWord);
    if (maxLevel != 0) {
        u32 evenAt = even, oddAt = odd;
        for (u32 i = 0; i < maxLevel; i++) {
            if (is32Bit) {
                from += count * 2;
                evenAt += count;
                oddAt += count;
            } else {
                from += count;
                if (i & 1) oddAt += count;
                else evenAt += count;
            }
            const u32 first = i & 1 ? evenAt : oddAt;
            const u32 second = i & 1 ? oddAt : evenAt;
            count = Tiles(texture->mFormat, width >> (i + 1), height >> (i + 1));
            SetBits(fromWord, 0x1FFFFF, from);
            SetBits(evenWord, 0x7FFF, first);
            SetBits(oddWord, 0x7FFF, second);
            SetBits(countWord, 0x7FFF, count);
            SendBp(fromWord);
            SendBp(evenWord);
            SendBp(oddWord);
            SendBp(countWord);
        }
    }
    fn_800362A0();
}

// A texture's size for a pair of coordinates, which runs from 0 to 1
void GXSendTexSize(u32 map, u32 coord) {
    const u32 width = gGx->mTexImages[map] & 0x3FF;
    const u32 height = gGx->mTexImages[map] >> 10 & 0x3FF;
    SetBits(gGx->mTexSizeS[coord], 0xFFFF, width);
    SetBits(gGx->mTexSizeT[coord], 0xFFFF, height);
    const u8 repeatS = (gGx->mTexModes[map] & 3) == 1;
    const u8 repeatT = (gGx->mTexModes[map] >> 2 & 3) == 1;
    SetBits(gGx->mTexSizeS[coord], 0x10000, repeatS << 16);
    SetBits(gGx->mTexSizeT[coord], 0x10000, repeatT << 16);
    SendBp(gGx->mTexSizeS[coord]);
    SendBp(gGx->mTexSizeT[coord]);
    gGx->mNoFlush = 1;
}

void GXSendTexSizes() {
    if (gGx->mTexCoordsByHand == 0xFF) return;
    const u32 stages = (gGx->mGenMode >> 10 & 0xF) + 1;
    const u32 indirect = gGx->mGenMode >> 16 & 7;
    u32 i, map, coord;
    for (i = 0; i < indirect; i++) {
        switch (i) {
        case 0:
            map = gGx->mIndirectOrder & 7;
            coord = gGx->mIndirectOrder >> 3 & 7;
            break;
        case 1:
            map = gGx->mIndirectOrder >> 6 & 7;
            coord = gGx->mIndirectOrder >> 9 & 7;
            break;
        case 2:
            map = gGx->mIndirectOrder >> 12 & 7;
            coord = gGx->mIndirectOrder >> 15 & 7;
            break;
        case 3:
            map = gGx->mIndirectOrder >> 18 & 7;
            coord = gGx->mIndirectOrder >> 21 & 7;
            break;
        }
        if (!(gGx->mTexCoordsByHand & 1 << coord)) GXSendTexSize(map, coord);
    }
    for (i = 0; i < stages; i++) {
        const u32* const order = &gGx->mTevOrder[i / 2];
        const u32 full = gGx->mTexMaps[i];
        map = full & ~0x100;
        if (i & 1) coord = *order >> 15 & 7;
        else coord = *order >> 3 & 7;
        if (map != 0xFF && !(gGx->mTexCoordsByHand & 1 << coord)) GXSendTexSize(map, coord);
    }
}
