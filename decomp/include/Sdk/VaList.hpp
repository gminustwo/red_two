#pragma once

#include "types.h"

// Arguments after `...`: CodeWarrior's own way, and clang's, which lays the list out alike.
struct VaList {
    char mGeneral, mFloat;
    char x02_[2];
    char* mOverflow;
    char* mRegisters;
};
void* fn_8004D520(VaList* list, u8 kind);          // __va_arg: where the next one is; kind 1: 4 bytes, 2: 8 bytes, 3: a double
#ifdef __MWERKS__
typedef VaList va_list[1];
#define va_start(list, last) ((void)last, __builtin_va_info(&list))
#define va_end(list) ((void)0)
#define VA_NEXT(list, type, kind) (*static_cast<type*>(fn_8004D520(list, kind)))
#else
typedef __builtin_va_list va_list;
#define va_start(list, last) __builtin_va_start(list, last)
#define va_end(list) __builtin_va_end(list)
#define VA_NEXT(list, type, kind) (*static_cast<type*>(fn_8004D520(reinterpret_cast<VaList*>(list), kind)))
#endif
#define VA_WORD(list, type) VA_NEXT(list, type, 1)
#define VA_LONG_LONG(list) VA_NEXT(list, s64, 2)
#define VA_DOUBLE(list) VA_NEXT(list, double, 3)
