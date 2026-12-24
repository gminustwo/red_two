#include "Game/ObjScroller.hpp"

#include "Engine/Math.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/ScreenFade.hpp"
#include "Engine/Vec.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/MissionTables.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Picture.hpp"
#include "Game/Text.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"

extern const u32 lbl_7FDE041C[];    // OBJscroller

static inline GXTexObj* TextureOf(Picture* picture) { return &picture->mTexture; }

bool ObjScrollerInit(ObjScroller* scroller) {
    WObjectAddKind(scroller, 0);
    WObjectAddKind(scroller, 0x37);
    scroller->mFont = FontLoadStyle("FranklinGothicNo2", 24, 400, false, nullptr, nullptr);
    fn_7FD2C108(scroller->mFont, 'g', 2);
    ObjScrollerSetText(scroller, TextGetByName("Scrollers/SWScroller"));
    scroller->mTime = 0.0f;
    scroller->mDone = false;
    fn_7FCC9A64(&scroller->mLogo, "extra/StarWars", true);
    scroller->mLogoTexture = TextureOf(&scroller->mLogo);
    fn_7FCC9A64(&scroller->mLongTime, "extra/longtime", true);
    scroller->mLongTimeTexture = TextureOf(&scroller->mLongTime);
    scroller->mClosing = 0;
    scroller->mAlpha = 0xFF;
    scroller->mEnd = 95.0f;
    return true;
}

static inline void Drop(WObject* object) {
    WObject* const it = object;
    if (it) it->mTable->Delete(it, 1);
}

static inline void Close(ObjScroller* scroller) {
    FontRelease(scroller->mFont);
    fn_7FCC9E20(&scroller->mLongTime);
    fn_7FCC9E20(&scroller->mLogo);
    HeapFree(scroller->mLetters);
    Drop(scroller);
}

void ObjScrollerDestroy(ObjScroller* scroller) {
    if (scroller->mFlags & ObjScroller::kDestroyNow) {
        Close(scroller);
    } else {
        scroller->mFlags &= ~kObjectDeleting;
        scroller->mClosing = ObjScroller::kFramesToClose;
    }
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjScroller* ObjScrollerDelete(ObjScroller* scroller, s16 how) {
    if (scroller) {
        SetTable(scroller, 0x80, lbl_7FDE041C);
        WObjectDelete(scroller, 0);
        if (how > 0) WObjectFree(scroller);
    }
    return scroller;
}

bool ObjScrollerIsDone(const ObjScroller* scroller) { return scroller->mDone; }

const f32 kLogoStarts = 5.5f;       // seconds
const f32 kTextStarts = 16.0f;

void ObjScrollerUpdate(ObjScroller* scroller) {
    if (scroller->mClosing > 0 && --scroller->mClosing == 0) {
        Close(scroller);
        return;
    }
    scroller->mTime += gGame.mDelta;
    scroller->mZ = 300.0f * -(scroller->mTime - kLogoStarts) - 150.0f;
    scroller->mY = 32.5f * (scroller->mTime - kTextStarts) - 400.0f;
    if (scroller->mTime <= kLogoStarts) scroller->mZ = 500.0f;
    if (scroller->mTime > scroller->mEnd) scroller->mDone = true;
}

static inline void DrawPicture(f32 left, f32 top, f32 right, f32 bottom) {
    fn_80033130(0x80, 0, 4);
    GXPosition3f32(left, top, 0.0f);
    GXTexCoord2s16(0, 0);
    GXPosition3f32(right, top, 0.0f);
    GXTexCoord2s16(0x400, 0);
    GXPosition3f32(right, bottom, 0.0f);
    GXTexCoord2s16(0x400, 0x400);
    GXPosition3f32(left, bottom, 0.0f);
    GXTexCoord2s16(0, 0x400);
}

static inline void DrawCorner(const ScrollerLetter* letter, s32 i) {
    GXPosition3f32(letter->mCorners[i].x, letter->mCorners[i].y, letter->mCorners[i].z);
    GXTexCoord2s16(letter->mPicture[i][0], letter->mPicture[i][1]);
}

void ObjScrollerDraw(ObjScroller* scroller, s32 pass) {
    GXColor color;
    GXColor fog;
    Mtx34 matrix;
    Mtx44 projection;
    if (scroller->mClosing == 0 && pass == 2 && !scroller->mDone) {
        ScrollerSetUpDraw(scroller->mLogoTexture);
        MTXPerspective(&projection, 40.0f, gGame.mCamera.mAspect, gGame.mCamera.mNear, gGame.mCamera.mFar);
        fn_8003761C(&projection, 0);
        fn_8003785C(0);

        fn_7FC8FF44(&matrix, 0.0f, 0.0f, scroller->mZ);
        fn_8003777C(&matrix, 0);
        fog.r = 0;
        fog.g = 0;
        fog.b = 0;
        fog.a = 0;
        fn_80036CC0(4, 2400.0f, 3250.0f, gGame.mCamera.mNear, gGame.mCamera.mFar, fog);
        color.r = 0xFF;
        color.g = 0xFF;
        color.b = 0xFF;
        color.a = scroller->mAlpha;
        fn_800366EC(1, color);
        fn_80037BB4(0);
        DrawPicture(-210.0f, 100.0f, 210.0f, -100.0f);

        f32 light;                  // from here on, how much of something is to be seen
        if (scroller->mTime <= 1.0f)
            light = scroller->mTime;
        else if (scroller->mTime <= 4.5f)
            light = 1.0f;
        else if (scroller->mTime <= kLogoStarts)
            light = 1.0f - (scroller->mTime - 4.5f);
        else
            light = 0.0f;
        if (scroller->mTime <= kLogoStarts) {
            fn_7FC8FE8C(&matrix, 1.83f, 1.55f, 1.0f);
            fn_7FC907F8(&matrix, 0.0f, -4.0f, -300.0f);
            fn_8003777C(&matrix, 0);
            fn_80035284(scroller->mLongTimeTexture, 0);
            color.r = color.g = color.b = u8(255.0f * light);
            color.a = scroller->mAlpha;
            fn_800366EC(1, color);
            DrawPicture(-126.0f, 100.0f, 126.0f, -100.0f);
        }

        fn_7FC8FF44(&matrix, 0.0f, scroller->mY, 0.0f);
        fn_7FC90820(&matrix, -67.7f);
        fn_7FC907F8(&matrix, 2.7f, 15.0f, -765.0f);
        fn_8003777C(&matrix, 0);
        fn_80035284(scroller->mFont->mTexture, 0);
        fog.r = 0;
        fog.g = 0;
        fog.b = 0;
        fog.a = 0;
        fn_80036CC0(4, 1900.0f, 2500.0f, gGame.mCamera.mNear, gGame.mCamera.mFar, fog);
        if (scroller->mTime > 90.0f) {
            light = 1.0f - 0.2f * (scroller->mTime - 90.0f);
            light = FClamp(light, 0.0f, 1.0f);
        } else {
            light = 1.0f;
        }
        color.r = 0xC7;
        color.g = 0xB7;
        color.b = 0x69;
        color.a = u8(scroller->mAlpha * light);
        fn_800366EC(1, color);
        const ScrollerLetter* letter = scroller->mLetters;
        fn_80037BB4(0);
        fn_80033130(0x80, 0, u16(scroller->mNumLetters * 4));
        for (u32 i = 0; i < scroller->mNumLetters; i++, letter++) {
            DrawCorner(letter, 0);
            DrawCorner(letter, 1);
            DrawCorner(letter, 2);
            DrawCorner(letter, 3);
        }
        MissionFogOn(1.0f);
        RestoreLens();
    }
}

static inline f32 Before(f32 scale) { return 0.5f * (scale - 1.0f); }

// '*' centers a line, '{' and '}' make it large or small; the others are stretched to the whole width.
f32 ObjScrollerSetText(ObjScroller* scroller, const TextEntry* entry) {
    const f32 kWidth = 640.0f;
    u32 spaces[18];                 // the first letter behind each
    f32 x, y, scaleX, scaleY;
    bool centered;
    u16 code;
    const u16* text = entry->mText;
    const u16* lineEnd;             // where to end a line that was too long
    const u16* start;
    u32 numSpaces;
    u32 first;
    u32 i;
    scroller->mLetters = static_cast<ScrollerLetter*>(HeapAlloc(entry->mTextLength * sizeof(ScrollerLetter), 0));
    y = 0.0f;
    scroller->mNumLetters = 0;
    lineEnd = nullptr;
    do {
        x = 0.0f;
        start = text;
        scaleX = 1.0f;
        centered = false;
        scaleY = 1.1f;
        first = scroller->mNumLetters;
        numSpaces = 0;
        bool any = false;
        for (;;) {
            code = *text++;
            if (code == 13) continue;
            if (code == '\n' || code == '\0' || lineEnd == text || (x > 592.0f && code == ' ')) {
                lineEnd = nullptr;
                if (any) {
                    const f32 right = scroller->mLetters[scroller->mNumLetters - 1].mCorners[1].x;
                    if (centered) {
                        const f32 move = 0.5f * (kWidth - right);
                        for (i = first; i < scroller->mNumLetters; i++) ScrollerLetterMove(&scroller->mLetters[i], move);
                    } else {
                        if ((x = (kWidth - right) / numSpaces) < -2.0f) {             // once more, without the last word
                            lineEnd = text - 2;
                            while (*lineEnd != ' ') lineEnd--;
                            scroller->mNumLetters = first;
                            text = start;
                            lineEnd++;
                            break;
                        }
                        if (code != '\n' && code != '\0') {
                            for (i = 0; i < numSpaces; i++)
                                for (u32 k = spaces[i]; k < scroller->mNumLetters; k++) ScrollerLetterMove(&scroller->mLetters[k], x);
                        }
                    }
                    for (i = first; i < scroller->mNumLetters; i++) ScrollerLetterMove(&scroller->mLetters[i], -320.0f);
                }
                y -= 61.0f;
                break;
            }
            switch (code) {
            case ' ':
                spaces[numSpaces++] = scroller->mNumLetters;
                x += 20.0f;
                break;
            case '*': centered = true; break;
            case '{':
                y -= 30.5f;
                scaleX = 1.2f;
                scaleY = 2.7f;
                x = Before(1.2f);
                break;
            case '}':
                scaleX = 1.0f / 1.15f;
                scaleY = 1.1f / 1.3f;
                x = Before(1.0f / 1.15f);
                break;
            default:
                x += ScrollerLetterSet(scroller->mFont, &scroller->mLetters[scroller->mNumLetters++], code, x, y, scaleX, scaleY);
                any = true;
                x += 4.0f;
                break;
            }
        }
    } while (code != '\0');
    return y;
}

f32 ScrollerLetterSet(const Font* font, ScrollerLetter* letter, u16 character, f32 x, f32 y, f32 scaleX, f32 scaleY) {
    FontCorners(font, character, letter->mPicture);
    const Glyph* glyph = FontFind(font, character);
    const f32 width = scaleX * (glyph->mRight - glyph->mLeft);
    const f32 height = scaleY * (glyph->mBottom - glyph->mTop);
    x += glyph->mBefore * scaleX;
    y += glyph->mRise * scaleY;
    letter->mCorners[0].x = x;
    letter->mCorners[0].y = y;
    letter->mCorners[1].x = x + width;
    letter->mCorners[1].y = y;
    letter->mCorners[2].x = x + width;
    letter->mCorners[2].y = y - height;
    letter->mCorners[3].x = x;
    letter->mCorners[3].y = y - height;
    letter->mCorners[0].z = letter->mCorners[1].z = letter->mCorners[2].z = letter->mCorners[3].z = 0.0f;
    return scaleX * (glyph->mWidth + glyph->mAfter);
}

void ScrollerLetterMove(ScrollerLetter* letter, f32 x) {
    letter->mCorners[0].x += x;
    letter->mCorners[1].x += x;
    letter->mCorners[2].x += x;
    letter->mCorners[3].x += x;
}

void ScrollerSetUpDraw(GXTexObj* texture) {
    fn_7FD33BDC(lbl_80096200);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 2, 10);
    fn_8003785C(0);
    fn_80035284(texture, 0);
    fn_80032AA4(1);
    fn_800327D4(0, 1, 4, 0x3C, 0, 0x7D);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80036AEC(0, 0, 0, 0xFF);
    fn_80036468(0, 15, 8, 2, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 4, 1, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036F74(1, 4, 5, 5);
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_80036A18(7, 0, 0, 7, 0);
}
