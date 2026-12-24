#include "Engine/TextureCache.hpp"

#include "System/Heap.hpp"
#include "System/Memory.hpp"

TextureCache* fn_7FD405C8() {
    TextureCache* cache = static_cast<TextureCache*>(HeapAlloc(sizeof(TextureCache), 0));
    MemClear(cache, sizeof(TextureCache));
    LruList* order = static_cast<LruList*>(MemNew(sizeof(LruList)));
    if (order) LruListInit(order, TextureCache::kMaxRegions);
    cache->mOrder = order;
    lbl_80096230 = cache;
    return cache;
}

void fn_7FD40634(TextureCache* cache, GXTexObj* texture) {
    for (u32 i = 0; i < TextureCache::kMaxKept; i++) {
        if (cache->mKept[i] == nullptr) {
            cache->mKept[i] = texture;
            break;
        }
    }
    cache->mNumKept++;
}

void fn_7FD4067C(TextureCache* cache, GXTexObj* texture) {
    for (u32 i = 0; i < TextureCache::kMaxKept; i++) {
        if (cache->mKept[i] == texture) {
            cache->mKept[i] = nullptr;
            break;
        }
    }
    cache->mNumKept--;
}

// The chip has two halves of 512 KB; what is kept is taken from their ends, 32-bit textures half from each.
enum { kHalf = 0x80000, kRegion = 0x8000 };

// Where region i lies in the two halves of the chip's texture memory.
static inline u32 LowHalf(u32 i) { return i * kRegion; }
static inline u32 HighHalf(u32 i) { return kHalf + i * kRegion; }

void fn_7FD406C8(TextureCache* cache) {
    enum { kPalettes = 0x2000 };
    u32 i, low, high;
    GXTexObj* texture;
    s32 format;
    fn_80032D70();
    low = high = kHalf;
    high -= kPalettes;
    fn_8003556C(&cache->mPalettes, kHalf + high, 16);
    for (i = 0; i < TextureCache::kMaxKept; i++) {
        if ((texture = cache->mKept[i]) != nullptr) {
            format = fn_800350A0(texture);
            u32 size = (fn_80034A10(fn_80035080(texture), fn_80035090(texture), format, 0, 0) + 31) & ~31;
            u32 even, evenSize, odd, oddSize;
            if (format == 6) {
                size >>= 1;
                oddSize = evenSize = size;
                low -= size;
                high -= size;
                even = low;
                evenSize = oddSize;
                odd = kHalf + high;
            } else {
                if (low > high) {
                    low -= size;
                    even = low;
                } else {
                    high -= size;
                    even = kHalf + high;
                }
                evenSize = size;
                odd = 0;
                oddSize = 0;
            }
            fn_800354DC(&cache->mKeptRegions[i], even, evenSize, odd, oddSize);
            fn_80035064(cache->mKept[i], kTextureKept | i);
        }
    }
    const u32 lowRegions = low & ~(kRegion - 1);
    u32 regions = high & ~(kRegion - 1);
    if (lowRegions < regions) regions = lowRegions;
    cache->mNumRegions = regions / kRegion;
    for (i = 0; i < cache->mNumRegions; i++) {
        const u32 even = LowHalf(i);
        const u32 odd = HighHalf(i);
        fn_800353BC(&cache->mRegions[i], 0, even, 0, odd, 0);
    }
    for (i = 0; i < TextureCache::kMaxRegions; i++) {
        if (cache->mTextures[i]) {
            fn_80035064(cache->mTextures[i], 0);
            cache->mTextures[i] = nullptr;
        }
    }
    LruListReset(cache->mOrder, cache->mNumRegions);
    fn_7FD40B10(0);
    fn_8003571C(TextureCachePalettes);
    fn_800356C0();
}

void fn_7FD408AC(GXTexObj* texture) { fn_80035730(texture, fn_7FD408E4(texture)); }

GXTexRegion* fn_7FD408E4(const GXTexObj* texture) { return &lbl_80096230->mKeptRegions[fn_8003506C(texture)]; }

void fn_7FD40914(GXTexObj* texture) {
    TextureCache* cache = lbl_80096230;
    const u32 data = fn_8003506C(texture);
    if ((data & kTextureFixed) == kTextureInRegion) fn_800355B4(&cache->mRegions[(data & kTextureRegion) >> 16]);
    if ((s32(data) & s32(kTextureFixed)) != kTextureKept) {
        const u32 stale = data | 0xFFFF;
        fn_80035064(texture, stale);
    }
}

void fn_7FD40994(GXTexObj* texture) {
    const u32 data = fn_8003506C(texture);
    if ((data & kTextureFixed) == kTextureInRegion) {
        TextureCache* cache = lbl_80096230;
        const u32 region = (data & kTextureRegion) >> 16;
        LruList* order = cache->mOrder;
        LruListRemove(order, region);
        fn_80035064(lbl_80096230->mTextures[region], 0);
        lbl_80096230->mTextures[region] = nullptr;
    }
}

void fn_7FD40A08(GXTexObj* texture, void* pixels, u16 width, u16 height, s32 format, s32 wrapS, s32 wrapT, u8 mipmap) {
    const u32 data = fn_8003506C(texture);
    fn_80034C34(texture, pixels, width, height, format, wrapS, wrapT, mipmap);
    fn_80035064(texture, data);
}

void fn_7FD40A84(TextureCache* cache) {
    fn_80032D70();
    fn_800356C0();
    for (u32 i = 0; i < TextureCache::kMaxRegions; i++) {
        if (cache->mTextures[i]) {
            LruListRemove(cache->mOrder, i);
            fn_80035064(cache->mTextures[i], 0);
            cache->mTextures[i] = nullptr;
        }
    }
}

void fn_7FD40B10(s32 byIndex) {
    lbl_80096230->mByIndex = byIndex;
    fn_80035708(byIndex == 0 ? TextureCacheRegion : TextureCacheRegionByIndex);
}

void fn_7FD40B54(GXTexObj* texture, u32 region) { fn_80035064(texture, region | kTextureFixed); }

GXTexRegion* TextureCacheRegion(GXTexObj* texture, s32) {
    u32 data, before;
    TextureCache* cache = lbl_80096230;
    u32 i;
    GXTexRegion* region;
    LruList* order;
    data = before = fn_8003506C(texture);
    order = cache->mOrder;
    if ((data & kTextureFixed) == 0) {
        if (LruListCount(order) < cache->mNumRegions) {
            for (i = 0; i < cache->mNumRegions; i++) {
                if (cache->mTextures[i] == nullptr) break;
            }
            LruListAdd(order, i);
        } else {
            i = LruListOldest(order);
            LruListTouch(order, i);
            GXTexObj* old = cache->mTextures[i];
            fn_80035064(old, fn_8003506C(old) & 0xFFFF);
        }
        data = kTextureInRegion | (i << 16) | (data & 0xFFFF);
        cache->mTextures[i] = texture;
    } else {
        i = (data & kTextureRegion) >> 16;
        LruListTouch(order, i);
    }
    const u32 bit = 1 << i;
    region = &cache->mRegions[i];
    if (data & bit) {
        data ^= bit;
        fn_800355B4(region);
    }
    if (data != before) fn_80035064(texture, data);
    return region;
}

GXTexRegion* TextureCacheRegionByIndex(GXTexObj* texture, s32) { return &lbl_80096230->mRegions[fn_8003506C(texture)]; }

GXTlutRegion* TextureCachePalettes(u32) { return &lbl_80096230->mPalettes; }
