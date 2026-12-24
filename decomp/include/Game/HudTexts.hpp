#pragma once

#include "Game/Text.hpp"
#include "types.h"

// The texts of the head-up display that a level's script puts there, on Tatooine and Yavin: a timer, a counter and
// messages, of which a new one takes the place of the last.

enum HudTextState { kHudTextOff, kHudTextComes, kHudTextOn, kHudTextGoes };

struct HudTextLine {
    TextBox* mBox;
    const u16* mText;               // +0x04: with a @ where the number goes; null for the number alone
    f32 mTime;                      // +0x08: until it goes away, in half seconds; 0 for no end
    f32 mShown;                     // +0x0C: 0 to 1
    s32 mWidth;                     // +0x10: the timer's; it only changes by more than 10, so that the text stands still
    s32 mState;                     // +0x14: a HudTextState
};
CHECK_SIZEOF(HudTextLine, 0x18);

struct HudTexts {
    enum { kTimer, kCounter, kMessage, kMessage2, kNumLines };

    Font* mFont;
    HudTextLine mLines[kNumLines];
    s32 mTimer;                     // +0x64: which of gTimers
    s32 mCounter;                   // +0x68: which of the level's counters
};
CHECK_OFFSETOF(HudTexts, mTimer, 0x64);
CHECK_SIZEOF(HudTexts, 0x6C);

// What the script gives, as ActionStart: kind 3 for a message, 4 for the counter, 5 for the timer
struct HudTextAction {
    u8 mKind;
    u8 x01_;
    u16 mName;                      // +0x02: where the name of its text is, from +0x04 on
    union {
        f32 mTime;                  // +0x04: a message's
        struct {
            u8 mShow;               // the others': 0 takes them away again
            u8 mNumber;             // +0x05: of the timer or the counter
        } mValue;
    };
    u8 mShow;                       // +0x08: a message's
};
CHECK_OFFSETOF(HudTextAction, mShow, 0x08);

HudTexts* HudTextsNew(HudTexts* texts);                     // the constructor
HudTexts* HudTextsDelete(HudTexts* texts, s16 how);
void HudTextsUpdate(HudTexts* texts, f32 dt);
void HudTextsDraw(HudTexts* texts, f32 alpha);
void HudTextsAction(HudTexts* texts, const HudTextAction* action);
void HudTextsSetTimer(HudTexts* texts, const HudTextAction* action);
void HudTextsUpdateTimer(HudTexts* texts);
void HudTextsSetCounter(HudTexts* texts, const HudTextAction* action);
void HudTextsUpdateCounter(HudTexts* texts);
void HudTextsSetMessage(HudTexts* texts, const HudTextAction* action);
void HudTextsInsert(HudTexts* texts, u16* out, const u16* text, const char* number);     // number in place of each @
