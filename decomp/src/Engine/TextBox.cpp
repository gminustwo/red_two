#include "Engine/TextBox.hpp"

#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"
#include "Engine/Renderer.hpp"
#include "Sdk/Printf.hpp"
#include "Sdk/String.hpp"
#include "Sdk/VaList.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"


enum { kWidth = 640, kHeight = 480, kBufferSize = 0x400 };
#define kUnit 16.0f                                             // the sixteenths that characters are placed in

#ifndef __MWERKS__              // operator new is MemNew, which may return null
void* operator new(unsigned long size) { return MemNew(size); }
#endif

// fn_7FD3F140 has the constructor inside.
#ifdef __MWERKS__
#define EXPANDED inline
#define WIDE_TEXT static
#else
#define EXPANDED [[clang::always_inline]]
#define WIDE_TEXT extern         // so that tools/check.py finds it
#endif

WIDE_TEXT u16 gWideText[kBufferSize];

void fn_7FD3DFA8() {
    TextBoxes* boxes = static_cast<TextBoxes*>(HeapAlloc(sizeof(TextBoxes), 0));
    MemClear(boxes, sizeof(TextBoxes));
    fn_8002FF74(&boxes->mProjection, 0.0f, 480.0f, 0.0f, 640.0f, 0.0f, 1000.0f);
    boxes->mNextId = 1;
    lbl_80096220 = boxes;
}

void fn_7FD3E010(u16* to, const char* from) {
    const u32 length = fn_800531C8(from);
    u32 i;
    for (i = 0; i < length; i++) to[i] = from[i];
    to[i] = 0;
}

EXPANDED TextBox::TextBox() {
    TextBoxes* boxes = lbl_80096220;
    MemClear(this, sizeof(TextBox));
    mAlpha = mStretch = 1.0f;
    mScale = 1.0f;
    mShown = true;
    for (u32 i = 0; i < 4; i++) {
        mColors[i].r = 255;
        mColors[i].g = 255;
        mColors[i].b = 255;
        mColors[i].a = 255;
    }
    if (boxes->mCount < TextBoxes::kMax) boxes->mItems[boxes->mCount++] = this;
}


TextBox* fn_7FD3E1F8(TextBox* box, s16 how) {
    if (box) {
        u32 i;
        TextFade* fade;
        TextBoxes* boxes = lbl_80096220;
        fade = boxes->mFades;
        for (i = 0; i < TextBoxes::kNumFades; i++, fade++) {
            if (fade->mBox == box) fn_7FD3F29C(fade, false);
        }
        for (i = 0; i < u32(boxes->mCount); i++) {
            if (boxes->mItems[i] == box) {
                boxes->mItems[i] = i == u32(boxes->mCount) - 1 ? nullptr : boxes->mItems[boxes->mCount - 1];
                break;
            }
        }
        if (i != u32(boxes->mCount)) boxes->mCount--;
        if (box->mText) HeapFree(box->mText);
        if (box->mGlyphs) HeapFree(box->mGlyphs);
        if (how > 0) MemDelete(box);
    }
    return box;
}

void fn_7FD3E304(TextBox* box, const TextBox* from, bool text) {
    box->mLayer = from->mLayer;
    box->mShown = from->mShown;
    box->mFont = from->mFont;
    box->mAlign = from->mAlign;
    box->mX = from->mX;
    box->mY = from->mY;
    box->mAlpha = from->mAlpha;
    box->mLetterSpace = from->mLetterSpace;
    box->mLineSpace = from->mLineSpace;
    box->mScale = from->mScale;
    box->mStretch = from->mStretch;
    box->mShadowX = from->mShadowX;
    box->mShadowY = from->mShadowY;
    box->mShadowAlpha = from->mShadowAlpha;
    for (u32 i = 0; i < 4; i++) box->mColors[i] = from->mColors[i];
    if (text) {
        box->mTextRoom = from->mTextRoom;
        box->mLength = from->mLength;
        if (box->mText) HeapFree(box->mText);
        box->mText = static_cast<u16*>(HeapAlloc(box->mTextRoom * sizeof(u16), 0));
        MemCopy(box->mText, from->mText, box->mTextRoom * sizeof(u16));
    }
}

void fn_7FD3E418(TextBox* box, const char* text) { fn_7FD3E454(box, fn_7FD3FB5C(text)); }

void fn_7FD3E454(TextBox* box, const u16* text) {
    box->mLength = 0;
    while (text[box->mLength] != 0) box->mLength++;
    box->mLength++;
    if (box->mText == nullptr || box->mTextRoom < box->mLength) {
        if (box->mText) HeapFree(box->mText);
        box->mTextRoom = box->mLength;
        box->mText = static_cast<u16*>(HeapAlloc(box->mTextRoom * sizeof(u16), 0));
    }
    for (s32 i = 0; i < box->mLength; i++) box->mText[i] = text[i];
}


void fn_7FD3E534(TextBox* box) {
    const u16* text;
    s32 color, i, length, count, lineStart;
    f32 x, y;
    lineStart = 0;
    count = 0;
    color = 0;
    x = box->mX;
    y = box->mY;
    text = box->mText;
    length = box->mLength;
    if (box->mGlyphs == nullptr || box->mGlyphsRoom < length) {
        if (box->mGlyphs) HeapFree(box->mGlyphs);
        box->mGlyphsRoom = length;
        box->mGlyphs = static_cast<TextGlyph*>(HeapAlloc(length * sizeof(TextGlyph), 0));
    }
    for (i = 0; i < length; i++) {
        const u16 code = *text++;
        switch (code) {
            case 1:
            case 2:
            case 3:
            case 4: color = code - 1; break;
            case 16:
            case 17:
            case 18:
            case 19:
            case 20:
            case 21:
            case 22:
            case 23:
            case 24:
            case 25:
            case 26:
            case 27: {
                const s32 number = code - kTextIcon;
                const FontIcon* icon = fn_7FD2C30C(box->mFont, number);
                x += f32(icon->mBefore);
                TextGlyph* glyph = &box->mGlyphs[count++];
                glyph->mX = s16(kUnit * x);
                glyph->mY = s16(kUnit * y);
                glyph->mGlyph = number | TextGlyph::kIcon;
                glyph->mColor = color;
                x += f32(icon->mAfter);
                break;
            }
            case kTextSkip: break;
            case ' ':
                if (!box->mWraps || !(x - box->mX > box->mWrapWidth)) goto character;
            case kTextNewLine:
            case 0:
                if (box->mAlign >= 2) {         // moves the line to the left
                    f32 back = x - box->mX;
                    back *= box->mAlign == 2 ? kUnit / 2.0f : kUnit;
                    for (s32 j = lineStart; j < count; j++) box->mGlyphs[j].mX -= back;
                }
                lineStart = count;
                if (s32(code) != 0) {
                    y += box->mScale * (f32(box->mFont->mInfo->mLineHeight) + box->mLineSpace);
                    x = box->mX;
                }
                break;
            default:
            character: {
                TextGlyph* glyph = &box->mGlyphs[count++];
                glyph->mGlyph = fn_7FD2C1A8(box->mFont, code);
                const Glyph* info = fn_7FD2C194(box->mFont, glyph->mGlyph);
                x += box->mStretch * (f32(info->mBefore) * box->mScale);
                glyph->mX = s16(kUnit * x);
                glyph->mY = s16(kUnit * y);
                glyph->mColor = color;
                x += box->mStretch * (box->mScale * (box->mLetterSpace + f32(info->mWidth + info->mAfter)));
                if (info->mPairs != -1 && *text != 0) {
                    x += box->mStretch * (box->mScale * f32(fn_7FD2C218(box->mFont, info, *text)));
                }
                break;
            }
        }
    }
    box->mNumGlyphs = count;
}

void fn_7FD3E990(TextBox* box, Mtx34* matrix) { box->mMatrix = matrix; }

void fn_7FD3E998(TextBox* box, f32 letterSpace, f32 lineSpace) {
    box->mLetterSpace = letterSpace;
    box->mLineSpace = lineSpace;
}

void fn_7FD3E9A4(TextBox* box, f32 x, f32 y) {
    box->mX = x;
    box->mY = y;
}

void fn_7FD3E9B0(TextBox* box, u8 layer) { box->mLayer = layer; }

void fn_7FD3E9B8(TextBox* box, s32 shown) { box->mShown = shown; }

void fn_7FD3E9C0(TextBox* box, s32 align) { box->mAlign = align; }

void fn_7FD3E9C8(TextBox* box, s32 wraps, f32 width) {
    box->mWraps = wraps;
    box->mWrapWidth = width;
}

void fn_7FD3E9D4(TextBox* box, bool on, f32 x, f32 y, f32 alpha) {
    if (on) {
        box->mShadowX = x;
        box->mShadowY = y;
        box->mShadowAlpha = alpha;
    } else {
        box->mShadowAlpha = 0.0f;
    }
}

void fn_7FD3E9F8(TextBox* box, f32 alpha) { box->mAlpha = alpha; }

void fn_7FD3EA00(TextBox* box, s32 which, u8 r, u8 g, u8 b, u8 a) {
    box->mColors[which].r = r;
    box->mColors[which].g = g;
    box->mColors[which].b = b;
    box->mColors[which].a = a;
}

void fn_7FD3EA1C(TextBox* box, f32 scale) { box->mScale = scale; }

void fn_7FD3EA24(TextBox* box, f32 stretch) { box->mStretch = stretch; }

void fn_7FD3EA2C(TextBox* box, Font* font) { box->mFont = font; }

void fn_7FD3EA34(TextBox* box, f32 x, f32 y) {
    box->mX += x;
    box->mY += y;
}

u8 fn_7FD3EA50(const TextBox* box) { return box->mShown; }

void fn_7FD3EA58(const TextBox* box, f32* x, f32* y) {
    if (box->mMatrix) {
        Vec3 place;
        place.x = box->mX;
        place.y = box->mY;
        place.z = 0.0f;
        fn_7FC8F9F0(&place, box->mMatrix, &place);
        *x = place.x;
        *y = place.y;
    } else {
        *x = box->mX;
        *y = box->mY;
    }
}

void fn_7FD3EAE8(const TextBox* box, s32 which, u8* r, u8* g, u8* b, u8* a) {
    *r = box->mColors[which].r;
    *g = box->mColors[which].g;
    *b = box->mColors[which].b;
    *a = box->mColors[which].a;
}

s32 fn_7FD3EB14(const TextBox* box) { return box->mAlign; }

void fn_7FD3EB1C(TextBox* box, f32* left, f32* right, f32* top, f32* bottom) {
    f32 minX, minY, maxX, maxY;
    s32 i;
    const TextGlyph* glyph;
    fn_7FD3E534(box);
    minX = minY = 1e9f;
    maxX = maxY = -1e9f;
    glyph = box->mGlyphs;
    for (i = 0; i < box->mNumGlyphs; i++, glyph++) {
        if (glyph->mGlyph & TextGlyph::kIcon) continue;
        const Glyph* info = fn_7FD2C194(box->mFont, glyph->mGlyph);
        s32 x = glyph->mX;
        s32 y = glyph->mY;
        s32 endX = x;
        endX += s32(kUnit * (box->mStretch * (box->mScale * f32(info->mRight - info->mLeft)))) + 16;
        y -= kUnit * (box->mScale * f32(info->mRise));
        s32 endY = y;
        endY += s32(kUnit * (box->mScale * f32(info->mBottom - info->mTop))) + 16;
        if (f32(x) < minX) minX = f32(x);
        if (f32(endX) > maxX) maxX = f32(endX);
        if (f32(y) < minY) minY = f32(y);
        if (f32(endY) > maxY) maxY = f32(endY);
    }
    if (left) *left = minX / kUnit;
    if (right) *right = maxX / kUnit;
    if (top) *top = minY / kUnit;
    if (bottom) *bottom = maxY / kUnit;
}

#pragma auto_inline off         // the later functions call it
TextFade* fn_7FD3EDAC(TextBox* box, u32 flags) {
    TextBoxes* boxes = lbl_80096220;
    TextFade* fade = boxes->mFades;
    for (u32 i = 0; i < TextBoxes::kNumFades; i++, fade++) {
        if (fade->mBox == nullptr) {
            fade->mBox = box;
            fade->mFlags = flags;
            fade->mTime = 0.0f;
            fade->mId = boxes->mNextId++;
            if (boxes->mNextId == 0) boxes->mNextId = 1;
            return fade;
        }
    }
    return nullptr;
}

#pragma auto_inline on

void fn_7FD3EE14(TextBox* box, TextFade* fade, f32 delta) {
    bool done = false;
    if ((fade->mTime += delta * fade->mRate) > 1.0f) {
        if (fade->mFlags & TextFade::kLoops) {
            fade->mTime -= 1.0f;
        } else {
            fade->mTime = 1.0f;
            done = true;
        }
    }
    const f32 from = 0.5f + 0.5f * fn_80053884(3.1415927f * (2.0f * fade->mTime));
    const f32 to = 1.0f - from;
    switch (fade->mKind) {
        case TextFade::kColor:
            box->mColors[fade->mColor].r = u8(fade->mTo.r * to + fade->mFrom.r * from);
            box->mColors[fade->mColor].g = u8(fade->mTo.g * to + fade->mFrom.g * from);
            box->mColors[fade->mColor].b = u8(fade->mTo.b * to + fade->mFrom.b * from);
            box->mColors[fade->mColor].a = u8(fade->mTo.a * to + fade->mFrom.a * from);
            break;
        case TextFade::kScale: box->mScale = fade->mScaleFrom + to * fade->mScaleRange; break;
        case TextFade::kText: {
            const f32 shown = EaseInOut(fade->mTime);
            fn_7FD3E304(fade->mOther, box, false);
            fade->mOther->mAlpha = shown;
            box->mAlpha = 1.0f - shown;
            if (done) {
                fn_7FD3E304(box, fade->mOther, true);
                fn_7FD3E1F8(fade->mOther, 1);
            }
            break;
        }
    }
    if (done) {
        fade->mBox = nullptr;
        fade->mId = 0;
    }
}

u32 fn_7FD3F0C0(TextBox* box, s32 which, const GXColor* from, const GXColor* to, u32 flags, f32 rate) {
    TextFade* fade = fn_7FD3EDAC(box, flags);
    if (fade) {
        fade->mKind = TextFade::kColor;
        fade->mRate = rate;
        fade->mTo = *to;
        fade->mFrom = *from;
        fade->mColor = which;
    }
    return fade->mId;
}

u32 fn_7FD3F140(TextBox* box, const u16* text, f32 rate) {
    TextFade* fade = fn_7FD3EDAC(box, 0);
    if (fade) {
        fade->mKind = TextFade::kText;
        fade->mRate = rate;
        TextBox* other = fade->mOther = new TextBox;
        fn_7FD3E304(other, box, false);
        fn_7FD3E454(other, text);
        other->mAlpha = 0.0f;
    }
    return fade->mId;
}

void fn_7FD3F260(u32 id, u8 finish) {
    TextFade* fade = fn_7FD3FA50(id);
    if (fade) fn_7FD3F29C(fade, finish);
}

void fn_7FD3F29C(TextFade* fade, u8 finish) {
    fade->mFlags &= ~TextFade::kLoops;
    if (!finish) {
        fade->mTime = 1.001f;
        fn_7FD3EE14(fade->mBox, fade, 0.0f);
    }
}

TextBox* fn_7FD3F2E4(u32 id) {
    TextFade* fade = fn_7FD3FA50(id);
    if (fade && fade->mKind == TextFade::kText) return fade->mOther;
    return nullptr;
}

static inline bool IsVisible(const TextBox* box) {
    return box->mShown && box->mFont && box->mLength != 0 && box->mAlpha > 0.0f;
}

void fn_7FD3F324(f32 delta, u8 firstLayer, u8 lastLayer) {
    u32 i;
    bool started;
    TextBoxes* boxes = lbl_80096220;
    if (boxes->mCount == 0) return;
    for (u32 i = 0; i < TextBoxes::kNumFades; i++) {
        if (boxes->mFades[i].mBox) fn_7FD3EE14(boxes->mFades[i].mBox, &boxes->mFades[i], delta);
    }
    started = false;
    for (i = 0; i < u32(boxes->mCount); i++) {
        TextBox* box = boxes->mItems[i];
        if (box->mLayer >= firstLayer && box->mLayer <= lastLayer && IsVisible(box)) {
            if (!started) {
                fn_7FD3FCA4();
                started = true;
            }
            fn_7FD3E534(box);
            fn_7FD3F46C(box);
        }
    }
}

void fn_7FD3F46C(TextBox* box) {
    if (box->mFont->mTexture != lbl_80096220->mTexture) {
        fn_80035284(box->mFont->mTexture, 0);
        lbl_80096220->mTexture = box->mFont->mTexture;
    }
    const s32 shadow = s32(255.0f * box->mShadowAlpha * box->mAlpha);
    if (box->mMatrix) {
        fn_8003777C(box->mMatrix, 0);
        fn_8003785C(0);
    }
    if (u8(shadow)) fn_7FD3F54C(box, true, box->mShadowX, box->mShadowY);
    fn_7FD3F54C(box, false, 0.0f, 0.0f);
    if (box->mMatrix) fn_8003785C(60);
}

void fn_7FD3F54C(TextBox* box, bool shadow, f32 dx, f32 dy) {
    const TextGlyph* glyphs = box->mGlyphs;
    for (s32 i = 0; i < box->mNumGlyphs; i++) {
        const TextGlyph* glyph = &glyphs[i];
        if (glyph->mColor != -1) {              // always so: a u8
            GXColor color;
            if (shadow) {
                color.r = color.g = color.b = 0;
                color.a = u8(s32(box->mShadowAlpha * box->mColors[glyph->mColor].a));
            } else {
                color = box->mColors[glyph->mColor];
            }
            color.a = u8(s32(color.a * box->mAlpha));
            fn_800366EC(1, color);
        }
        if (glyph->mGlyph & TextGlyph::kIcon) {
            s32 x, y, width, height;
            const FontIcon* icon = fn_7FD2C30C(box->mFont, glyph->mGlyph & 15);
            if (shadow && !icon->mShadow) continue;
            fn_80035284(icon->mTexture, 0);
            width = s32(kUnit * (box->mStretch * (box->mScale * (icon->mWidth * icon->mScale))));
            height = s32(kUnit * (box->mScale * (icon->mHeight * icon->mScale)));
            x = s32(f32(glyph->mX) + kUnit * dx - f32((width + 16) / 2));
            y = s32(f32(glyph->mY) + kUnit * (dy + f32(icon->mY)) - f32((height + 16) / 2));
            s32 endX = x;
            s32 endY = y;
            endX += width + 16;
            endY += height + 16;
            fn_80033130(0x80, 0, 4);
            GXPosition3s16(x, y, -500);
            GXTexCoord2s16(0, 0);
            GXPosition3s16(endX, y, -500);
            GXTexCoord2s16(0x400, 0);
            GXPosition3s16(endX, endY, -500);
            GXTexCoord2s16(0x400, 0x400);
            GXPosition3s16(x, endY, -500);
            GXTexCoord2s16(0, 0x400);
            fn_80035284(lbl_80096220->mTexture, 0);
        } else {
            s32 x, y, width, height, endX, endY;
            const Glyph* info = fn_7FD2C194(box->mFont, glyph->mGlyph);
            width = s32(kUnit * (box->mStretch * (box->mScale * f32(info->mRight - info->mLeft))));
            height = s32(kUnit * (box->mScale * f32(info->mBottom - info->mTop)));
            x = s32(f32(glyph->mX) + kUnit * dx);
            y = s32(f32(glyph->mY) + kUnit * dy);
            y -= kUnit * (box->mScale * f32(info->mRise));
            width += 16;
            height += 16;
            endX = x + width;
            endY = y + height;
            const s16 top = info->mTop * box->mFont->mAspect;
            const s16 bottom = info->mBottom * box->mFont->mAspect;
            fn_80037BB4(0);
            fn_80033130(0x80, 0, 4);
            GXPosition3s16(x, y, -500);
            GXTexCoord2s16(info->mLeft, top);
            GXPosition3s16(endX, y, -500);
            GXTexCoord2s16(info->mRight, top);
            GXPosition3s16(endX, endY, -500);
            GXTexCoord2s16(info->mRight, bottom);
            GXPosition3s16(x, endY, -500);
            GXTexCoord2s16(info->mLeft, bottom);
        }
    }
}

TextFade* fn_7FD3FA50(u32 id) {
    if (id == 0) return nullptr;
    TextFade* fade = lbl_80096220->mFades;
    for (u32 i = 0; i < TextBoxes::kNumFades; i++, fade++) {
        if (fade->mId == id) return fade;
    }
    return nullptr;
}

u16* fn_7FD3FB5C(const char* text) {
    if (fn_800531C8(text) < kBufferSize) {
        fn_7FD3E010(gWideText, text);
        return gWideText;
    }
    return nullptr;
}

void fn_7FD3FCA4() {
    fn_7FD33BDC(lbl_80096200);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 3, 4);
    fn_80032340(0, 13, 1, 2, 10);
    fn_8003785C(60);
    fn_8003761C(&lbl_80096220->mProjection, 1);
    fn_80037A9C(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    fn_80037AC0(0, 0, kWidth, kHeight);
    fn_80032AA4(1);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80036AEC(0, 0, 0, 255);
    fn_80036468(0, 15, 8, 2, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 4, 1, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036F74(1, 4, 5, 5);
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_80036A18(7, 0, 0, 7, 0);
    lbl_80096220->mTexture = nullptr;
}

static inline void Append(u16*& to, const char* from) {
    for (; *from != 0; from++) *to++ = u8(*from);
}

static inline void AppendWide(u16*& to, const u16* from) {
    while (*from != 0) *to++ = *from++;
}

u16* fn_7FD3FE64(u16* to, const u16* format, ...) {
    va_list arguments;
    char number[128];
    u16* out = to;
    va_start(arguments, format);
    while (*const_cast<u16*>(format) != 0) {        // the game reads it again below: so another type, a guess
        const u16 code = *format;
        switch (code) {
            case '%':
                switch (*++format) {
                    case 'd': {
                        fn_80051498(number, "%d", VA_WORD(arguments, s32));
                        Append(out, number);
                        format++;
                        break;
                    }
                    case 'f': {
                        fn_80051498(number, "%f", VA_DOUBLE(arguments));
                        Append(out, number);
                        format++;
                        break;
                    }
                    case 's': {
                        AppendWide(out, VA_WORD(arguments, const u16*));
                        format++;
                        break;
                    }
                    default: format++; break;
                }
                break;
            default:
                *out = code;
                format++;
                out++;
                break;
        }
    }
    *out = 0;
    va_end(arguments);
    return to;
}
