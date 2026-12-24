#include "System/Str.hpp"

static inline bool IsLower(char c) { return c >= 'a' && c <= 'z'; }

static inline int ToUpper(char c) { return IsLower(c) ? c - 0x20 : c; }

int StrLength(const char* text) {
    int length = 0;
    while (*text++) length++;
    return length;
}

char* StrCopy(char* to, const char* from) {
    char* out = to;
    while (*out++ = *from++) {}
    return to;
}

int StrCompare(const char* a, const char* b) {
    for (;;) {
        if (*a == 0 && *b == 0) return 0;
        if (*a < *b) return -1;
        if (*a > *b) return 1;
        a++;
        b++;
    }
}

int StrCompareNoCase(const char* a, const char* b) {
    for (;;) {
        if (*a == 0 && *b == 0) return 0;
        if (*a != *b) {
            const int x = ToUpper(*a), y = ToUpper(*b);
            if (x != y) return x < y ? -1 : 1;
        }
        a++;
        b++;
    }
}

int StrCompareNoCaseN(const char* a, const char* b, int count) {
    for (int i = 0; i < count; i++) {
        if (*a == 0 && *b == 0) return 0;
        if (*a == 0 && *b == 0) return 0;
        if (*a != *b) {
            const int x = ToUpper(*a), y = ToUpper(*b);
            if (x != y) return x < y ? -1 : 1;
        }
        a++;
        b++;
    }
    return 0;
}

char* StrAppend(char* to, const char* from) {
    char* end = to;
    while (*end) end++;
    StrCopy(end, from);
    return to;
}

char* StrFindChar(const char* text, char c) {
    do {
        if (*text == c) return const_cast<char*>(text);
    } while (*text++);
    return nullptr;
}

char* StrFindLastChar(const char* text, char c) {
    const char* p = &text[StrLength(text) - 1];
    do {
        if (*p == c) return const_cast<char*>(p);
    } while (p-- != text);
    return nullptr;
}

char* StrCopyN(char* to, const char* from, int count) {
    char* out = to;
    for (int i = 0; i < count; i++) *out++ = *from ? *from++ : '\0';
    return to;
}

char* StrFindNoCase(const char* text, const char* part) {
    const int length = StrLength(part);
    while (*text) {
        if (StrCompareNoCaseN(text, part, length) == 0) return const_cast<char*>(text);
        text++;
    }
    return nullptr;
}
