#include "Game/HudTexts.hpp"

#include "Engine/Font.hpp"
#include "Engine/TextBox.hpp"
#include "Engine/Math.hpp"
#include "Game/Game.hpp"
#include "Game/GameSetup.hpp"
#include "Game/Level.hpp"
#include "Game/MissionTables.hpp"
#include "Game/Stats.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"

enum { kNumCounters = 128 };
enum { kNameSize = 256, kTextSize = 128, kNumberSize = 64 };

#ifndef __MWERKS__              // operator new is MemNew, which may return null
void* operator new(unsigned long size) { return MemNew(size); }
#endif

extern const Color kHudTextColor;
extern const f32 kHudTimerTop;              // pixels
extern const f32 kHudCounterTop;

// The offset counts from behind itself.
#define NAME_OF(action) &reinterpret_cast<const char*>(&(action)->mName + 1)[(action)->mName]

#ifdef __MWERKS__
static inline f32 Abs(register f32 x) {
    asm { fabs x, x }
    return x;
}
#else
static inline f32 Abs(f32 x) { return __builtin_fabsf(x); }
#endif

HudTexts* HudTextsNew(HudTexts* texts) {
    texts->mFont = FontLoadStyle("FranklinGotCdITC", 24, 400, false, nullptr, nullptr);
    fn_7FD2C108(texts->mFont, 'j', 4);
    for (int i = 0; i < HudTexts::kNumLines; i++) {
        texts->mLines[i].mBox = new TextBox;
        fn_7FD3EA2C(texts->mLines[i].mBox, texts->mFont);
        texts->mLines[i].mTime = 0.0f;
        texts->mLines[i].mState = kHudTextOff;
        texts->mLines[i].mWidth = 0;
    }
    return texts;
}

HudTexts* HudTextsDelete(HudTexts* texts, s16 how) {
    if (texts) {
        for (int i = 0; i < HudTexts::kNumLines; i++) fn_7FD3E1F8(texts->mLines[i].mBox, true);
        FontRelease(texts->mFont);
        if (how > 0) MemDelete(texts);
    }
    return texts;
}

void HudTextsUpdate(HudTexts* texts, f32 dt) {
    const f32 step = 2.0f * dt;
    for (int i = 0; i < HudTexts::kNumLines; i++) {
        if (texts->mLines[i].mState == kHudTextOff) continue;
        if (texts->mLines[i].mState == kHudTextComes) {
            if ((texts->mLines[i].mShown += step) >= 1.0f) {
                texts->mLines[i].mShown = 1.0f;
                texts->mLines[i].mState = kHudTextOn;
            }
        } else if (texts->mLines[i].mState == kHudTextGoes) {
            if ((texts->mLines[i].mShown -= step) <= 0.0f) {
                texts->mLines[i].mShown = 0.0f;
                texts->mLines[i].mState = kHudTextOff;
                fn_7FD3E9B8(texts->mLines[i].mBox, 0);
            }
        } else if (texts->mLines[i].mState == kHudTextOn) {
            if (texts->mLines[i].mTime > 0.0f) {
                if ((texts->mLines[i].mTime -= step) <= 0.0f) texts->mLines[i].mState = kHudTextGoes;
            }
        }
    }
    if (texts->mLines[HudTexts::kTimer].mState != kHudTextOff) HudTextsUpdateTimer(texts);
    if (texts->mLines[HudTexts::kCounter].mState != kHudTextOff) HudTextsUpdateCounter(texts);
}

void HudTextsDraw(HudTexts* texts, f32 alpha) {
    for (int i = 0; i < HudTexts::kNumLines; i++) {
        if (texts->mLines[i].mState != kHudTextOff) fn_7FD3E9F8(texts->mLines[i].mBox, texts->mLines[i].mShown * alpha);
    }
    fn_7FD3F324(gGame.mDelta, 0, 0);
}

void HudTextsAction(HudTexts* texts, const HudTextAction* action) {
    switch (action->mKind) {
    case 3: HudTextsSetMessage(texts, action); break;
    case 4: HudTextsSetCounter(texts, action); break;
    case 5: HudTextsSetTimer(texts, action); break;
    }
}

// A line's look; it starts invisible.
#define START_BOX(box)                                                                                          \
    fn_7FD3EA00(box, 0, kHudTextColor.r, kHudTextColor.g, kHudTextColor.b, kHudTextColor.a);                     \
    fn_7FD3E9D4(box, true, 1.5f, 1.0f, 0.5f);                                                                   \
    fn_7FD3E9F8(box, 0.0f);                                                                                     \
    fn_7FD3E9B8(box, 1)

void HudTextsSetTimer(HudTexts* texts, const HudTextAction* action) {
    if (texts->mLines[HudTexts::kTimer].mState != kHudTextOff && !action->mValue.mShow) {
        texts->mLines[HudTexts::kTimer].mState = kHudTextGoes;
        return;
    }
    if (action->mValue.mNumber >= kNumTimers) return;
    texts->mTimer = action->mValue.mNumber;
    char name[kNameSize];
    fn_80051498(name, "InGame/%s", NAME_OF(action));
    const int index = TextFind(name);
    if (index >= 0) {
        const TextEntry* const entry = TextGet(index);
        texts->mLines[HudTexts::kTimer].mText = entry->mText;
        fn_7FD3EA1C(texts->mLines[HudTexts::kTimer].mBox, entry->mScale);
    } else {
        texts->mLines[HudTexts::kTimer].mText = nullptr;
        fn_7FD3EA1C(texts->mLines[HudTexts::kTimer].mBox, 1.0f);
    }
    START_BOX(texts->mLines[HudTexts::kTimer].mBox);
    texts->mLines[HudTexts::kTimer].mShown = 0.0f;
    texts->mLines[HudTexts::kTimer].mTime = 0.0f;
    texts->mLines[HudTexts::kTimer].mState = kHudTextComes;
    HudTextsUpdateTimer(texts);
}

void HudTextsUpdateTimer(HudTexts* texts) {
    if (texts->mLines[HudTexts::kTimer].mState == kHudTextOff) return;
    f32 seconds = gTimers[texts->mTimer];
    if (seconds < 0.0f) seconds = 0.0f;
    char number[kNumberSize];
    u16 text[kTextSize];
    f32 left, right, top, bottom;
    const s32 part = 100.0f * fn_7FC8E90C(seconds, 1.0f);
    fn_80051498(number, "%d:%02d.%02d", s32(seconds / 60.0f), s32(fn_7FC8E90C(seconds, 60.0f)), part);
    if (!texts->mLines[HudTexts::kTimer].mText)
        fn_7FD3E010(text, number);
    else
        HudTextsInsert(texts, text, texts->mLines[HudTexts::kTimer].mText, number);
    fn_7FD3E9A4(texts->mLines[HudTexts::kTimer].mBox, 0.0f, 0.0f);
    fn_7FD3E9C0(texts->mLines[HudTexts::kTimer].mBox, 0);
    fn_7FD3E454(texts->mLines[HudTexts::kTimer].mBox, text);
    fn_7FD3EB1C(texts->mLines[HudTexts::kTimer].mBox, &left, &right, &top, &bottom);
    const f32 width = right - left;
    if (Abs(width - texts->mLines[HudTexts::kTimer].mWidth) > 10.0f) texts->mLines[HudTexts::kTimer].mWidth = width;
    fn_7FD3E9A4(texts->mLines[HudTexts::kTimer].mBox, (gGame.mWidth - texts->mLines[HudTexts::kTimer].mWidth) / 2.0f,
                kHudTimerTop - top);
}

void HudTextsSetCounter(HudTexts* texts, const HudTextAction* action) {
    if (texts->mLines[HudTexts::kCounter].mState != kHudTextOff && !action->mValue.mShow) {
        texts->mLines[HudTexts::kCounter].mState = kHudTextGoes;
        return;
    }
    if (action->mValue.mNumber >= kNumCounters) return;
    texts->mCounter = action->mValue.mNumber;
    char name[kNameSize];
    fn_80051498(name, "InGame/%s", NAME_OF(action));
    const int index = TextFind(name);
    if (index >= 0) {
        const TextEntry* const entry = TextGet(index);
        texts->mLines[HudTexts::kCounter].mText = entry->mText;
        fn_7FD3EA1C(texts->mLines[HudTexts::kCounter].mBox, entry->mScale);
    } else {
        texts->mLines[HudTexts::kCounter].mText = nullptr;
        fn_7FD3EA1C(texts->mLines[HudTexts::kCounter].mBox, 1.0f);
    }
    START_BOX(texts->mLines[HudTexts::kCounter].mBox);
    texts->mLines[HudTexts::kCounter].mShown = 0.0f;
    texts->mLines[HudTexts::kCounter].mTime = 0.0f;
    texts->mLines[HudTexts::kCounter].mState = kHudTextComes;
    HudTextsUpdateCounter(texts);
}

static inline s32 GetCounter(s32 n) {
    const s32 v = lbl_7FDE82A4[n & 0x7F];
    return v;
}
void HudTextsUpdateCounter(HudTexts* texts) {
    if (texts->mLines[HudTexts::kCounter].mState == kHudTextOff) return;
    char number[kNumberSize];
    u16 text[kTextSize];
    f32 left, right, top, bottom;
    fn_80051498(number, "%d", GetCounter(texts->mCounter));
    if (!texts->mLines[HudTexts::kCounter].mText)
        fn_7FD3E010(text, number);
    else
        HudTextsInsert(texts, text, texts->mLines[HudTexts::kCounter].mText, number);
    fn_7FD3E9A4(texts->mLines[HudTexts::kCounter].mBox, 0.0f, 0.0f);
    fn_7FD3E9C0(texts->mLines[HudTexts::kCounter].mBox, 2);
    fn_7FD3E454(texts->mLines[HudTexts::kCounter].mBox, text);
    fn_7FD3EB1C(texts->mLines[HudTexts::kCounter].mBox, &left, &right, &top, &bottom);
    fn_7FD3E9A4(texts->mLines[HudTexts::kCounter].mBox, gGame.mWidth / 2.0f, kHudCounterTop - top);
}

void HudTextsSetMessage(HudTexts* texts, const HudTextAction* action) {
    int last, next;
    if (!action->mShow) {
        if (texts->mLines[HudTexts::kMessage].mState != kHudTextOff) texts->mLines[HudTexts::kMessage].mState = kHudTextGoes;
        if (texts->mLines[HudTexts::kMessage2].mState != kHudTextOff) texts->mLines[HudTexts::kMessage2].mState = kHudTextGoes;
        return;
    }
    if (texts->mLines[HudTexts::kMessage].mState == kHudTextOff)
        next = HudTexts::kMessage;
    else
        next = HudTexts::kMessage2;
    last = texts->mLines[HudTexts::kMessage].mState != kHudTextOff    ? HudTexts::kMessage
           : texts->mLines[HudTexts::kMessage2].mState != kHudTextOff ? HudTexts::kMessage2
                                                                      : -1;
    char name[kNameSize];
    f32 left, right, top, bottom;
    fn_80051498(name, "InGame/%s", NAME_OF(action));
    const TextEntry* const entry = TextGetByName(name);
    texts->mLines[next].mText = entry->mText;
    fn_7FD3EA1C(texts->mLines[next].mBox, entry->mScale);
    START_BOX(texts->mLines[next].mBox);
    fn_7FD3E9C8(texts->mLines[next].mBox, 1, 400.0f);
    texts->mLines[next].mShown = 0.0f;
    texts->mLines[next].mTime = action->mTime;
    texts->mLines[next].mState = kHudTextComes;
    fn_7FD3E9A4(texts->mLines[next].mBox, 0.0f, 0.0f);
    fn_7FD3E9C0(texts->mLines[next].mBox, 2);
    fn_7FD3E454(texts->mLines[next].mBox, entry->mText);
    fn_7FD3EB1C(texts->mLines[next].mBox, &left, &right, &top, &bottom);
    fn_7FD3E9A4(texts->mLines[next].mBox, gGame.mWidth / 2.0f, (gGame.mHeight - (bottom - top)) / 2.0f - top);
    if (last >= 0 && texts->mLines[last].mState != kHudTextGoes) texts->mLines[last].mState = kHudTextGoes;
}

void HudTextsInsert(HudTexts*, u16* out, const u16* text, const char* number) {
    for (; *text; text++) {
        if (*text == '@') {
            fn_7FD3E010(out, number);
            while (*out) out++;
        } else {
            *out++ = *text;
        }
    }
    *out = 0;
}
