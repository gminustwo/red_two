#pragma once

#include "types.h"

// The C library's functions for texts and for comparing memory, 0x8005106C and around 0x80053000.
int fn_80050D2C(int c);                                      // tolower
s32 fn_8005106C(const void* a, const void* b, u32 size);        // memcmp
const void* fn_800510B0(const void* data, int value, u32 size);         // memchr
void* fn_800510DC(void* to, const void* from, u32 size);        // memmove
void fn_800511B8(void* to, const void* from, u32 size);         // its four copies: from the end, words put together
void fn_80051268(void* to, const void* from, u32 size);         // from the start, the same
void fn_8005132C(void* to, const void* from, u32 size);         // from the end, whole words
void fn_800513D8(void* to, const void* from, u32 size);         // from the start, the same
int fn_80051030(char* out, const u16* text, u32 size);          // wcstombs
const char* fn_80052F7C(const char* text, int c);               // strchr
int fn_80052FAC(const char* a, const char* b);                  // strcmp
char* fn_800530D0(char* to, const char* from, u32 size);        // strncpy
char* fn_80053114(char* to, const char* from);                  // strcpy
u32 fn_800531C8(const char* text);                              // strlen
