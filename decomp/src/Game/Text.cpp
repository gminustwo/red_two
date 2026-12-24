#include "Game/Text.hpp"

#include "Game/Packages.hpp"
#include "Sdk/Printf.hpp"
#include "Sdk/String.hpp"
#include "System/Heap.hpp"
#include "System/Str.hpp"

Text gText;

static inline void ForgetFont(int font) {
    for (int i = 0; i < Text::kNumFonts; i++) {
        if (gText.mFontSlots[i] == font) gText.mFontSlots[i] = -1;
    }
}

static inline bool IsLower(char c) { return c >= 'a' && c <= 'z'; }

static inline u32 ToUpper(char c) { return IsLower(c) ? c - 0x20 : c; }

static inline int Find(const char* name) {
    for (int i = 0; i < gText.mCount; i++) {
        if (TextCompareNames(gText.mEntries[i]->mName, name) == 0) return i;
    }
    return -1;
}

static inline const TextEntry* Get(int index) {
    if (index < 0 || index > gText.mCount) return &gText.mUnknown;      // mCount itself gets through
    return gText.mEntries[index];
}

// Tells whether a language was set before.
static inline bool SetLanguage(s32 language) {
    const s32 old = gText.mLanguage;
    gText.mLanguage = language;
    return old != 0;
}

void TextInit() {
    gText.mLanguage = 0;
    StrCopy(gText.mUnknown.mName, "unknown");
    gText.mUnknown.mFont = 0;
    gText.mUnknown.mScale = 1.0f;
    gText.mUnknown.mPlace = 0;
    gText.mUnknown.x86_ = 0;
    gText.mUnknown.x88_ = 0;
    gText.mUnknown.x8a_ = 0;
    gText.mUnknown.x8b_ = 1;
    gText.mUnknown.mTextLength = StrLength(gText.mUnknown.mName);     // its text is its name
    gText.mUnknown.x8e_ = 0;
    gText.mUnknown.x90_ = 0;
    fn_7FD3E010(gText.mUnknown.mText, gText.mUnknown.mName);
    for (int i = 0; i < Text::kNumFonts; i++) gText.mFonts[i].mFont = nullptr;
    for (int i = 0; i < Text::kNumFonts; i++) gText.mFontSlots[i] = -1;
}

// Called once the file TextLoad asks for is there.
void TextLoaded() {
    gText.mTable = (FontTable*)fn_7FD5A93C("txtTables", nullptr);
    gText.mEntries = (TextEntry**)&gText.mTable->mFonts[gText.mTable->mCount];
    gText.mData = (u8*)fn_7FD5A93C("txtData", nullptr);
    gText.mCount = *(s32*)gText.mEntries;
    gText.mEntries++;
    // the table holds offsets into the data
    for (int i = 0; i < gText.mCount; i++) gText.mEntries[i] = (TextEntry*)(gText.mData + (u32)gText.mEntries[i]);
    gText.mLoaded = true;
}

void TextLoad() {
    char path[80];
    char name[32];
    SetLanguage(1);
    switch (gText.mLanguage) {
    case 1:
        fn_80051498(path, "text/English");
        fn_80051498(name, "txtEnglish");
        break;
    }
    gText.mLoaded = false;
    fn_7FD5A0B4(path, name, 6, TextLoaded);
}

// Case doesn't count, and '/' is the same as '_'.
int TextCompareNames(const char* a, const char* b) {
    for (;; a++, b++) {
        if (*a == 0 && *b == 0) return 0;
        if (*a == *b) continue;
        int p = ToUpper(*a);
        int q = ToUpper(*b);
        if (p == '/') p = '_';
        if (q == '/') q = '_';
        if (p != q) return p < q ? -1 : 1;
    }
}

int TextFind(const char* name) {
    for (int i = 0; i < gText.mCount; i++) {
        if (TextCompareNames(gText.mEntries[i]->mName, name) == 0) return i;
    }
    return -1;
}

const TextEntry* TextGet(int index) { return Get(index); }

const TextEntry* TextGetByName(const char* name) { return Get(Find(name)); }

TextBox* TextMakeBox(const TextEntry* entry, f32 x, f32 y) {
    TextBox* box = new TextBox;
    TextSetUpBox(entry, box, false, x, y);
    return box;
}

void TextSetUpBox(const TextEntry* entry, TextBox* box, bool mirrored, f32 x, f32 y) {
    int font = gText.mFontSlots[entry->mFont];
    if (font < 0) {         // not loaded: any other
        int i = 0;
        while (i < Text::kNumFonts && gText.mFontSlots[i] < 0) i++;
        font = gText.mFontSlots[i];
    }
    fn_7FD3EA2C(box, gText.mFonts[font].mFont);
    if (entry->mPlace & TextEntry::kLeft) {
        fn_7FD3E9C0(box, 0);
    } else if (entry->mPlace & TextEntry::kRight) {
        fn_7FD3E9C0(box, 3);
    } else {
        fn_7FD3E9C0(box, 2);
    }
    fn_7FD3EA1C(box, entry->mScale);
    fn_7FD3E454(box, entry->mText);
    TextPlaceBox(box, entry, mirrored, x, y);
}

TextBox* TextMakeAlignedBox(const TextEntry* entry, int align, f32 x, f32 y) {
    TextBox* box = new TextBox;
    int font = gText.mFontSlots[entry->mFont];
    if (font < 0) {         // not loaded: any other
        int i = 0;
        while (i < Text::kNumFonts && gText.mFontSlots[i] < 0) i++;
        font = gText.mFontSlots[i];
    }
    fn_7FD3EA2C(box, gText.mFonts[font].mFont);
    fn_7FD3E9C0(box, align);
    fn_7FD3EA1C(box, entry->mScale);
    fn_7FD3E454(box, entry->mText);
    TextMoveBox(box, entry, align, x, y);
    return box;
}

// Moves a box so that the point of it the entry's place names is at x, y. With mirrored only kTop counts, and the text
// ends up above y instead of below it, as if y grew upwards; the front end's menus ask for that.
void TextPlaceBox(TextBox* box, const TextEntry* entry, bool mirrored, f32 x, f32 y) {
    f32 left, right, top, bottom;
    fn_7FD3E9A4(box, 0.0f, 0.0f);
    fn_7FD3EB1C(box, &left, &right, &top, &bottom);

    if (entry->mPlace & TextEntry::kCenter) {
        x = x - left - 0.5f * (right - left);
    } else if (entry->mPlace & TextEntry::kRight) {
        x -= right;
    }

    if (mirrored) {
        if (entry->mPlace & TextEntry::kTop) y -= top + bottom;
    } else if (entry->mPlace & TextEntry::kMiddle) {
        y = y - top - 0.5f * (bottom - top);
    } else if (entry->mPlace & TextEntry::kBottom) {
        y -= bottom;
    }
    fn_7FD3E9A4(box, x, y);
}

void TextMoveBox(TextBox* box, const TextEntry*, int, f32 x, f32 y) { fn_7FD3E9A4(box, x, y); }

// Font resources are named family_size_weight_I or _N. The callers ask for sizes 24 and 12 and always for weight 400, the
// usual number for a normal one.
Font* FontLoadStyle(const char* family, int size, int weight, bool italic, void* info, void* map) {
    char name[64];
    fn_80051498(name, "%s_%d_%d_%c", family, size, weight, italic ? 'I' : 'N');
    return FontLoad(name, info, map);
}

// The font of that name, loaded once however many ask for it. Without info it finds the resources itself.
Font* FontLoad(const char* name, void* info, void* map) {
    int i;
    for (i = 0; i < Text::kNumFonts; i++) {
        if (gText.mFonts[i].mFont && fn_80052FAC(reinterpret_cast<const char*>(gText.mFonts[i].mFont), name) == 0) {
            gText.mFonts[i].mUsers++;
            return gText.mFonts[i].mFont;
        }
    }

    // when all are taken this ends past the last one, and nothing checks it
    for (i = 0; i < Text::kNumFonts; i++) {
        if (!gText.mFonts[i].mFont) break;
    }

    if (!info) {
        char path[128];
        fn_80051498(path, "%s/info", name);
        info = fn_7FD5A93C(path, nullptr);
        fn_80051498(path, "%s/map", name);
        map = fn_7FD5A93C(path, nullptr);
    }
    gText.mFonts[i].mFont = fn_7FD2BD10(name, info, map);
    gText.mFonts[i].mUsers = 1;

    u32 font;
    for (font = 0; font < gText.mTable->mCount; font++) {
        if (StrCompareNoCase(name, gText.mTable->mFonts[font].mName) == 0) break;
    }
    gText.mFontSlots[font] = i;
    return gText.mFonts[i].mFont;
}

void FontRelease(Font* font) {
    for (int i = 0; i < Text::kNumFonts; i++) {
        if (gText.mFonts[i].mFont && gText.mFonts[i].mFont == font && --gText.mFonts[i].mUsers == 0) {
            gText.mFonts[i].mFont = nullptr;
            fn_7FD2C040(font);
            ForgetFont(i);
        }
    }
}

void FontLoadAll() {
    for (u32 i = 0; i < gText.mTable->mCount; i++) FontLoad(gText.mTable->mFonts[i].mName, nullptr, nullptr);
}

void FontReleaseAll() {
    for (int i = 0; i < Text::kNumFonts; i++) {
        if (gText.mFonts[i].mFont) {
            fn_7FD2C040(gText.mFonts[i].mFont);
            gText.mFonts[i].mFont = nullptr;
            ForgetFont(i);
        }
    }
}
