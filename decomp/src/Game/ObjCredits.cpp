#include "Game/ObjCredits.hpp"

#include "Engine/Font.hpp"
#include "Engine/Geometry.hpp"
#include "Engine/ScreenFade.hpp"
#include "Engine/ScreenSprite.hpp"
#include "Engine/TextBox.hpp"
#include "Engine/Video.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Picture.hpp"
#include "Game/Text.hpp"
#include "System/Heap.hpp"

extern const u32 lbl_7FDE1EBC[];    // OBJcredits
extern const u8* gCreditsText;
extern const f32 kCreditsScales[3];

#ifndef __MWERKS__
void* operator new(unsigned long size) { return MemNew(size); }
#endif

bool ObjCreditsInit(ObjCredits* credits) {
    WObjectAddKind(credits, 0);
    WObjectAddKind(credits, 0x37);
    credits->mState = ObjCredits::kShowing;
    credits->mPageState = ObjCredits::kNextPage;
    credits->mFade = 1.0f;
    credits->mDone = false;
    credits->mLast = false;
    credits->mText = gCreditsText;
    credits->mNext = credits->mText;
    credits->mScroll = 0.0f;
    credits->mSpeed = 14.9f;
    credits->mCircle = 1.0f;
    for (u32 i = 0; i < ObjCredits::kNumShortLines; i++) credits->mLines[2 + i] = static_cast<u16*>(HeapAlloc(0x100, 0));
    credits->mLines[0] = static_cast<u16*>(HeapAlloc(0x2000, 0));
    credits->mLines[1] = static_cast<u16*>(HeapAlloc(0x2000, 0));
    credits->mFont = FontLoadStyle("FranklinGothicNo2", 24, 400, false, nullptr, nullptr);
    for (u32 i = 0; i < ObjCredits::kNumBoxes; i++) {
        TextBox* const box = new TextBox;
        credits->mBoxes[i] = box;
        fn_7FD3EA2C(box, credits->mFont);
        fn_7FD3EA24(box, 1.045f);
        fn_7FD3EA00(box, 0, 122, 178, 255, 255);
        fn_7FD3E9D4(box, true, 2.0f, 2.0f, 0.9f);
        fn_7FD3E998(box, 3.25f, 0.0f);
        fn_7FD3E9B0(box, 1);
    }
    fn_7FCC9A64(&credits->mCirclePicture, "extra/Circle", true);
    credits->mCircleTexture = &credits->mCirclePicture.mTexture;
    ScreenSprite* const sprite = static_cast<ScreenSprite*>(MemNew(sizeof(ScreenSprite)));
    if (sprite) fn_7FD331A0(sprite);
    credits->mCircleSprite = sprite;
    fn_7FD33388(credits->mCircleSprite, 320.0f, 132.0f);
    fn_7FD332FC(credits->mCircleSprite, credits->mCircleTexture);
    fn_7FD3339C(credits->mCircleSprite, 0, 0, 0, 255);
    fn_7FD333B8(credits->mCircleSprite, 1.3333334f);
    return true;
}

static inline void Drop(WObject* object) {
    WObject* const it = object;
    if (it) it->mTable->Delete(it, 1);
}

void ObjCreditsDestroy(ObjCredits* credits) {
    for (u32 i = 0; i < ObjCredits::kNumBoxes; i++) fn_7FD3E1F8(credits->mBoxes[i], 1);
    HeapFree(credits->mLines[0]);
    HeapFree(credits->mLines[1]);
    for (u32 i = 0; i < ObjCredits::kNumShortLines; i++) HeapFree(credits->mLines[2 + i]);
    FontRelease(credits->mFont);
    fn_7FD3322C(credits->mCircleSprite, 1);
    fn_7FCC9E20(&credits->mCirclePicture);
    Drop(credits);
}

// The compiler's form of destructors: how > 0 frees the memory as well.
ObjCredits* ObjCreditsDelete(ObjCredits* credits, s16 how) {
    if (credits) {
        SetTable(credits, 0x80, lbl_7FDE1EBC);
        WObjectDelete(credits, 0);
        if (how > 0) WObjectFree(credits);
    }
    return credits;
}

void ObjCreditsDraw(ObjCredits*, s32 pass) {
    if (pass == 2) {
        fn_7FD3F324(gGame.mDelta, 1, 1);
        fn_7FD333C0(gGame.mDelta);
        RestoreLens();
        VideoSetPart();
        VideoSetView(false);
    }
}

bool ObjCreditsIsDone(const ObjCredits* credits) { return credits->mDone; }

void ObjCreditsUpdate(ObjCredits* credits) {
    const f32 delta = gGame.mDelta;
    switch (credits->mState) {
    case ObjCredits::kShowing:
        if ((credits->mCircle -= 1.5f * delta) < 0.0f) credits->mCircle = 0.0f;
        if (credits->mLast) credits->mState = ObjCredits::kEnding;
        break;
    case ObjCredits::kEnding:
        credits->mFade -= delta;
        if (credits->mFade < 0.0f) {
            credits->mFade = 0.0f;
            credits->mDone = true;
        }
        break;
    }
    ObjCreditsUpdatePage(credits, credits->mFade, delta);
    if (credits->mCircle > 0.05f)
        fn_7FD333B0(credits->mCircleSprite, 2.35f * EaseInOut(credits->mCircle));
    else
        fn_7FD33394(credits->mCircleSprite, false);
}

void ObjCreditsUpdatePage(ObjCredits* credits, f32 alpha, f32 delta) {
    switch (credits->mPageState) {
    case ObjCredits::kNextPage:
        credits->mFade = 0.0f;
        if (ObjCreditsMakePage(credits)) {
            for (s32 i = 0; i < ObjCredits::kNumLines; i++) fn_7FD3E9B8(credits->mBoxes[i], credits->mShown & 1 << i ? 1 : 0);
            credits->mPageState = ObjCredits::kPageComes;
        } else {
            credits->mPageState = ObjCredits::kRolling;
            break;
        }
    case ObjCredits::kPageComes:
        if ((credits->mFade += 3.0f * delta) > 1.0f) {
            credits->mFade = 1.0f;
            credits->mPageState = ObjCredits::kPageStays;
        }
        break;
    case ObjCredits::kPageStays:
        if ((credits->mWait -= delta) < 0.0f && !credits->mLast) credits->mPageState = ObjCredits::kPageGoes;
        break;
    case ObjCredits::kPageGoes:
        if ((credits->mFade -= 3.0f * delta) < 0.0f) {
            credits->mFade = 0.0f;
            credits->mPageState = ObjCredits::kNextPage;
        }
        break;
    case ObjCredits::kRolling:
        if ((credits->mFade += 0.333f * delta) > 1.0f) credits->mFade = 1.0f;
        if (ObjCreditsRoll(credits, delta)) {
            while (*credits->mNext++ != '~') {}
            credits->mFade = 0.0f;
            credits->mPageState = ObjCredits::kNextPage;
        }
        break;
    }
    for (s32 i = 0; i < ObjCredits::kNumLines; i++)
        if (credits->mShown & 1 << i) fn_7FD3E9F8(credits->mBoxes[i], credits->mFade * alpha);
}

bool ObjCreditsMakePage(ObjCredits* credits) {
    u16 text[256];
    f32 bottom;
    f32 lineTop;
    f32 lineBottom;
    s32 line = -1;
    bool done = false;
    f32 y = 0.0f;
    s32 length = -1;
    s32 column = 0;
    f32 top;
    s32 lastSize;
    f32 x;
    s32 size = 0;
    s32 columns = -1;
    s32 align = 2;
    s32 i;
    f32 groupY;
    while (!done) {
        const s32 code = u8(s32(*credits->mNext++));
        if (code == 0) {
            credits->mNext = credits->mText;
            credits->mWait = 5.0f;
            credits->mState = ObjCredits::kShowing;
            credits->mPageState = ObjCredits::kNextPage;
            break;
        }
        if (code == '#') {
            switch (*credits->mNext++) {
            case 's':
                lastSize = size;
                credits->mNext++;               // the colon
                size = char(*credits->mNext++) - '0';
            write:
                if (line != -1) {
                    TextBox* const box = credits->mBoxes[line];
                    x = 320.0f;
                    if (columns == 2 && column == 1) x -= 128.0f;
                    if (columns == 2 && column == 2) x += 128.0f;
                    if (columns == 3 && column == 1) x -= 213.33334f;
                    if (columns == 3 && column == 3) x += 213.33334f;
                    fn_7FD3E9C0(box, align);
                    fn_7FD3E9A4(box, x, y);
                    fn_7FD3EA1C(box, kCreditsScales[lastSize]);
                    fn_7FD3E454(box, text);
                    fn_7FD3EB1C(box, nullptr, nullptr, nullptr, &bottom);
                    y = bottom + kCreditsScales[size] * credits->mFont->mInfo->mLineHeight;
                }
                length = 0;
                line++;
                break;
            case 'p':
                credits->mNext++;
                y += 0.5f * (24.0f * (char(*credits->mNext++) - '0'));
                break;
            case 'g':
                groupY = y;
                credits->mNext++;
                columns = char(*credits->mNext++) - '0';
                break;
            case 'e':
                y = groupY;
                credits->mNext++;
                column = char(*credits->mNext++) - '0';
                break;
            case 'l':
                align = 0;
                column = 0;
                break;
            case 'c':
                align = 2;
                column = 0;
                break;
            case 'r':
                align = 3;
                column = 0;
                break;
            case 'q': credits->mLast = true; break;
            case 'm':
                credits->mNext++;
                if (*credits->mNext++ == '1') {
                    credits->mShown = 0;
                    return false;
                }
                break;
            case '#': {
                s32 seconds = 0;
                credits->mNext++;
                for (;;) {
                    const u16 digit = char(*credits->mNext++);
                    if (digit < '0' || digit > '9') {
                        credits->mNext--;
                        break;
                    }
                    seconds = seconds * 10 + u8(digit - '0');
                }
                credits->mWait = seconds;
                lastSize = size;
                done = true;
                goto write;
            }
            case 'd': break;
            }
        } else {
            text[length] = code;
            length++;
            text[length] = 0;
        }
    }
    bool any = false;
    if (line != 0 && line != -1) any = true;
    credits->mShown = any ? (1 << line) - 1 : 0;

    top = 1e9f;
    bottom = -1e9f;
    for (i = 0; i < ObjCredits::kNumLines; i++) {
        if (credits->mShown & 1 << i) {
            fn_7FD3EB1C(credits->mBoxes[i], nullptr, nullptr, &lineTop, &lineBottom);
            if (lineTop < top) top = lineTop;
            if (lineBottom > bottom) bottom = lineBottom;
        }
    }
    for (i = 0; i < ObjCredits::kNumLines; i++)
        if (credits->mShown & 1 << i) fn_7FD3EA34(credits->mBoxes[i], 0.0f, 132.0f - 0.5f * (bottom - top));
    return true;
}

bool ObjCreditsRoll(ObjCredits* credits, f32 delta) {
    u16* lines[ObjCredits::kNumLines];
    s32 lengths[ObjCredits::kNumLines];
    f32 lineY[ObjCredits::kNumLines];
    bool below;
    u32 i;
    bool visible;
    u8 code;
    bool any;
    TextBox* box;
    const u8* next;
    u32 used;
    u32 line;
    u32 shown;
    lines[0] = credits->mLines[0];
    lines[1] = credits->mLines[1];
    for (i = 2; i < ObjCredits::kNumLines; i++) lines[i] = credits->mLines[i];
    for (i = 0; i < ObjCredits::kNumLines; i++) {
        lines[i][0] = 0;
        lengths[i] = 0;
        fn_7FD3E9B8(credits->mBoxes[i], 0);
    }
    f32 y = -credits->mScroll;
    f32 firstY = 0.0f;
    next = credits->mNext;
    shown = 2;
    line = 0;
    used = 2;
    visible = false;
    any = false;
    below = false;
    while (!below) {
        code = *next++;
        switch (code) {
        case 0: break;
        case '~': return true;
        case '\t': line = 1; break;
        case '#':
            line = used;
            if (visible) shown = ++used;
            lineY[line] = y;
            break;
        case '\n': {
            if (visible) {
                lines[0][lengths[0]++] = '\n';
                lines[0][lengths[0]] = 0;
                lines[1][lengths[1]++] = '\n';
                lines[1][lengths[1]] = 0;
            }
            line = 0;
            const f32 height = credits->mFont->mInfo->mLineHeight;
            const f32 step = 0.9f * (0.35f * height);
            y += step;
            if (y >= 0.0f && y <= 284.0f) {
                if (!any) {
                    firstY = y;
                    any = true;
                }
                visible = true;
            } else {
                visible = false;
                if (y > 284.0f) below = true;
            }
            break;
        }
        default:
            if (visible) {
                lines[line][lengths[line]++] = code;
                lines[line][lengths[line]] = 0;
            }
            break;
        }
    }

    box = credits->mBoxes[0];
    fn_7FD3E9C0(box, 3);
    fn_7FD3E9A4(box, 313.0f, firstY);
    fn_7FD3EA1C(box, 0.9f * 0.35f);
    fn_7FD3E9B8(box, 1);
    fn_7FD3E454(box, credits->mLines[0]);
    box = credits->mBoxes[1];
    fn_7FD3E9C0(box, 0);
    fn_7FD3E9A4(box, 327.0f, firstY);
    fn_7FD3EA1C(box, 0.9f * 0.35f);
    fn_7FD3E9B8(box, 1);
    fn_7FD3E454(box, credits->mLines[1]);
    for (i = 2; i < used; i++) {
        box = credits->mBoxes[i];
        fn_7FD3E9C0(box, 2);
        fn_7FD3EA1C(box, 0.9f * 0.475f);
        fn_7FD3E9A4(box, 320.0f, lineY[i]);
        fn_7FD3E9B8(box, 1);
        fn_7FD3E454(box, credits->mLines[i]);
    }
    credits->mShown = (1 << shown) - 1;
    credits->mScroll += 1.1775f * (delta * credits->mSpeed);
    return false;
}
