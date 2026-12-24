#include "Engine/Font.hpp"

#include "Engine/TextureCache.hpp"
#include "Engine/Textures.hpp"
#include "Sdk/Printf.hpp"
#include "Sdk/String.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Str.hpp"

enum { kMaxFonts = 8, kNoGlyph = 0xFFFF };

Font** gFonts;

void fn_7FD2BCD0() {
    Font** const fonts = static_cast<Font**>(HeapAlloc(kMaxFonts * sizeof(Font*), 0));
    MemClear(fonts, kMaxFonts * sizeof(Font*));
    gFonts = fonts;
}

Font* fn_7FD2BD10(const char* name, void* info, void* map) {
    u32 i;
    for (i = 0; i < kMaxFonts; i++) {
        if (gFonts[i] && StrCompareNoCase(gFonts[i]->mName, name) == 0) return nullptr;
    }

    Font* const font = static_cast<Font*>(HeapAlloc(sizeof(Font), 0));
    MemClear(font, sizeof(Font));
    if (info) {
        font->mInfo = static_cast<FontInfo*>(info);
        font->mTexture = &font->mOwnTexture;
        fn_7FD2C894(font->mTexture, static_cast<ImageHeader*>(map), static_cast<ImageHeader*>(map) + 1, 0);
        font->mForeign = 1;
    } else {
        char path[128];
        fn_80051498(path, "fonts/%s/info", name);
        font->mInfo = static_cast<FontInfo*>(FileLoad(path, nullptr));
        fn_80051498(path, "fonts/%s/map", name);
        font->mTexture = TextureLoad(path, 0);
    }
    font->mWidth = fn_80035080(font->mTexture);
    font->mHeight = fn_80035090(font->mTexture);
    font->mAspect = font->mWidth / font->mHeight;
    fn_80053114(font->mName, name);
    const f32 maxLod = fn_800350A8(font->mTexture);
    fn_80034ED0(font->mTexture, 5, 1, 0.0f, maxLod, -1.0f, 0, 0, 2);

    FontInfo* const file = font->mInfo;
    for (i = 0; i < file->mNumGlyphs; i++) {
        const u16 code = file->mGlyphs[i].mCode;
        const s32 page = code >> 8;
        if (!font->mPages[page]) {
            font->mPages[page] = static_cast<u16*>(HeapAlloc(256 * sizeof(u16), 0));
            MemSet(font->mPages[page], 0xFF, 256 * sizeof(u16));
        }
        font->mPages[page][code & 0xFF] = i;
        file->mGlyphs[i].mPairs = -1;
    }
    for (i = 0; i < kMaxFonts; i++) {
        if (!gFonts[i]) {
            gFonts[i] = font;
            break;
        }
    }

    // The pairs come after the glyphs. They are sorted by their first character, and its glyph gets to know where they start.
    file->mPairs = reinterpret_cast<GlyphPair*>(&file->mGlyphs[file->mNumGlyphs]);
    GlyphPair* pairs = file->mPairs;
    const u32 numPairs = file->mNumPairs;
    for (i = 0; i < numPairs; i++) {
        for (u32 j = i + 1; j < numPairs; j++) {
            if (pairs[i].mFirst > pairs[j].mFirst) {
                const GlyphPair pair = pairs[i];
                pairs[i] = pairs[j];
                pairs[j] = pair;
            }
        }
    }
    u16 last = 0;
    for (i = 0; i < file->mNumPairs; i++, pairs++) {
        if (pairs->mFirst > last) {
            last = pairs->mFirst;
            if (FontHas(font, last)) {
                const u16 glyph = fn_7FD2C1A8(font, last);
                file->mGlyphs[glyph].mPairs = i;
            }
        }
    }
    return font;
}

void fn_7FD2C040(Font* font) {
    fn_7FD40994(font->mTexture);
    if (!font->mForeign) {
        HeapFree(font->mTexture);
        HeapFree(font->mInfo);
    }
    for (u32 i = 0; i < 256; i++) {
        if (font->mPages[i]) HeapFree(font->mPages[i]);
    }
    HeapFree(font);
    for (u32 i = 0; i < kMaxFonts; i++) {
        if (gFonts[i] == font) {
            gFonts[i] = nullptr;
            break;
        }
    }
}

void fn_7FD2C108(Font* font, u16 character, s32 count) {
    FontInfo* const info = font->mInfo;
    Glyph* glyph = info->mGlyphs;
    for (u32 i = 0; i < info->mNumGlyphs; i++, glyph++) {
        if (glyph->mCode == character) {
            glyph->mBefore += count;
            glyph->mAfter -= count;
            break;
        }
    }
}

const Glyph* FontFind(const Font* font, u16 code) { return &font->mInfo->mGlyphs[fn_7FD2C1A8(font, code)]; }

const Glyph* fn_7FD2C194(const Font* font, u16 glyph) { return &font->mInfo->mGlyphs[glyph]; }

u16 fn_7FD2C1A8(const Font* font, u16 code) {
    const u16* const page = font->mPages[code >> 8];
    if (!page) return 0;
    const u32 glyph = page[code & 0xFF];
    if (glyph == kNoGlyph) return 0;
    return glyph;
}

bool FontHas(const Font* font, u16 code) {
    const u16* const page = font->mPages[code >> 8];
    if (!page || page[code & 0xFF] == kNoGlyph) return false;
    return true;
}

s32 fn_7FD2C218(const Font* font, const Glyph* glyph, u16 next) {
    u32 i = glyph->mPairs;
    if (i != -1) {
        const FontInfo* const info = font->mInfo;
        const GlyphPair* pair = &info->mPairs[i];
        const u16 first = pair->mFirst;
        while (pair->mFirst == first) {
            if (pair->mSecond == next) return pair->mDistance;
            i++;
            pair++;
            if (i >= info->mNumPairs) break;
        }
    }
    return 0;
}

void fn_7FD2C284(Font* font, s32 character, GXTexObj* texture, s16 before, s16 after, s16 y, u8 shadow, f32 scale) {
    const u16 code = character;
    FontIcon* const icon = &font->mIcons[code - 0x10];
    icon->mTexture = texture;
    icon->mWidth = fn_80035080(texture);
    icon->mHeight = fn_80035090(texture);
    icon->mY = y;
    icon->mScale = scale;
    icon->mBefore = before;
    icon->mAfter = after;
    icon->mShadow = shadow;
}

const FontIcon* fn_7FD2C30C(const Font* font, s32 icon) { return &font->mIcons[icon]; }

void FontCorners(const Font* font, u16 code, s16 (*corners)[2]) {
    const Glyph* const glyph = &font->mInfo->mGlyphs[fn_7FD2C1A8(font, code)];
    corners[0][0] = glyph->mLeft;
    corners[0][1] = glyph->mTop * font->mAspect;
    corners[1][0] = glyph->mRight;
    corners[1][1] = glyph->mTop * font->mAspect;
    corners[2][0] = glyph->mRight;
    corners[2][1] = glyph->mBottom * font->mAspect;
    corners[3][0] = glyph->mLeft;
    corners[3][1] = glyph->mBottom * font->mAspect;
}
