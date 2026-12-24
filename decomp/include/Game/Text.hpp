#pragma once

#include "Engine/TextBox.hpp"
#include "types.h"

// One of the game's texts, as the resource "txtData" holds them.
struct TextEntry {
    enum {
        // The point of the text that goes to x, y: a bit for each of nine, three to a row (left, right, center).
        kLeft = 0x049,
        kRight = 0x092,
        kCenter = 0x124,
        kTop = 0x007,
        kMiddle = 0x038,
        kBottom = 0x1C0,
    };

    char mName[0x7F];                 // +0x00: what the code asks for, such as a path
    u8 mFont;                       // +0x7F: index into Text::mFontSlots
    f32 mScale;                     // +0x80
    u16 mPlace;                     // +0x84: one bit, see above
    u16 x86_;
    u16 x88_;
    u8 x8a_;
    u8 x8b_;
    u16 mTextLength;                // +0x8C: without the 0 at its end
    u16 x8e_;
    u16 x90_;
    u16 x92_;
    u16 mText[64];                  // +0x94: the resource's are as long as they need to be; Text has room for 66 at most
};

CHECK_OFFSETOF(TextEntry, mPlace, 0x84);
CHECK_OFFSETOF(TextEntry, mText, 0x94);

struct FontName {
    char mName[0x3C];
};

// The resource "txtTables": the fonts, then the number of texts and where each one is in "txtData".
struct FontTable {
    u32 mCount;
    FontName mFonts[1];             // mCount of them
};

struct LoadedFont {
    Font* mFont;
    s32 mUsers;
};

struct Text {
    enum { kNumFonts = 8 };

    s32 mLanguage;                  // +0x00: 1 is English, the only one in this version
    bool mLoaded;                   // +0x04
    FontTable* mTable;              // +0x08
    s32 mCount;                     // +0x0C
    TextEntry** mEntries;           // +0x10
    u8* mData;                      // +0x14
    LoadedFont mFonts[kNumFonts];   // +0x18
    s32 mFontSlots[kNumFonts];      // +0x58: for each font of the table, where it is in mFonts, or -1
    TextEntry mUnknown;             // +0x78: stands in for a text that is not there
};
CHECK_OFFSETOF(Text, mFonts, 0x18);
CHECK_OFFSETOF(Text, mUnknown, 0x78);

extern Text gText;

void TextInit();
void TextLoaded();
void TextLoad();
int TextCompareNames(const char* a, const char* b);
int TextFind(const char* name);
const TextEntry* TextGet(int index);
const TextEntry* TextGetByName(const char* name);
TextBox* TextMakeBox(const TextEntry* entry, f32 x, f32 y);
void TextSetUpBox(const TextEntry* entry, TextBox* box, bool mirrored, f32 x, f32 y);
TextBox* TextMakeAlignedBox(const TextEntry* entry, int align, f32 x, f32 y);
void TextPlaceBox(TextBox* box, const TextEntry* entry, bool mirrored, f32 x, f32 y);
void TextMoveBox(TextBox* box, const TextEntry* entry, int align, f32 x, f32 y);
Font* FontLoadStyle(const char* family, int size, int weight, bool italic, void* info, void* map);
Font* FontLoad(const char* name, void* info, void* map);
void FontRelease(Font* font);
void FontLoadAll();
void FontReleaseAll();
