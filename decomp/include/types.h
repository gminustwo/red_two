#pragma once

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long long u64;
typedef signed char s8;
typedef short s16;
#ifdef LONG_WORDS           // MusyX was written with long for its 32-bit numbers, which other registers show
typedef unsigned long u32;
typedef long s32;
#else
typedef unsigned int u32;
typedef int s32;
#endif
typedef long long s64;
typedef float f32;
typedef double f64;
typedef unsigned int uint;

#ifdef __MWERKS__           // the game's own compiler, for tools/match.py: C++ of 1998
#define CHECK_SIZEOF(T, n)
#define CHECK_OFFSETOF(T, m, n)
#define nullptr 0
#else
#define CHECK_SIZEOF(T, n) static_assert(sizeof(T) == (n), #T " has the wrong size")
#define CHECK_OFFSETOF(T, m, n) static_assert(__builtin_offsetof(T, m) == (n), #T "::" #m " is misplaced")
#endif
