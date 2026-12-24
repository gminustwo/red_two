#pragma once

#include "types.h"

// The game's own string functions; nothing here uses the C library's. "NoCase": A-Z and a-z are alike.
int StrLength(const char* text);
char* StrCopy(char* to, const char* from);
int StrCompare(const char* a, const char* b);                       // -1, 0 or 1, by signed characters
int StrCompareNoCase(const char* a, const char* b);
int StrCompareNoCaseN(const char* a, const char* b, int count);
char* StrAppend(char* to, const char* from);
char* StrFindChar(const char* text, char c);                        // null if there is none
char* StrFindLastChar(const char* text, char c);
char* StrCopyN(char* to, const char* from, int count);              // the rest is zeros; no end if `from` is longer
char* StrFindNoCase(const char* text, const char* part);
