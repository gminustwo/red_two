#pragma once

#include "types.h"

// The C++ library's exceptions, and what the compiler calls for them: src/Sdk/Exceptions.cpp, DynamicCast.cpp and
// ThrowException.cpp. The game itself throws none. Names in its texts begin and end with '!'; the letters before one say
// what the type is, as "P" for a pointer.

typedef void (*Handler)();
typedef void* (*ExceptionDtor)(void* exception, s16 how);

char fn_8004DAA0(const char* thrown, const char* caught, s32* offset);   // whether the one is caught by the other
void fn_8004DCCC();                             // std::unexpected
void fn_8004DCF4();                             // std::terminate
void fn_8004DD1C();                             // the first handler of either: unexpected goes on to terminate,
void fn_8004DD44();                             // terminate to abort

struct CatchInfo {                              // what a catch block knows, on its function's stack
    void* mObject;
    const char* mType;
    ExceptionDtor mDtor;
    void* mCaught;                              // what the block's variable is made from
    void* mPointer;                             // where that is a pointer
    const struct CatchSpecification* mSpecification;
};
CHECK_SIZEOF(CatchInfo, 0x18);

#ifdef __MWERKS__
// Real classes for the game's compiler: it writes their tables, their descriptions and the destructors.
extern "C" void __throw(const char* type, void* object, ExceptionDtor destruct);
namespace std {
class exception {
public:
    exception() throw() {}
    virtual ~exception() throw() {}
    virtual const char* what() const throw() { return "exception"; }
};

class bad_exception : public exception {
public:
    bad_exception() throw() {}
    virtual ~bad_exception() throw() {}
    virtual const char* what() const throw() { return "bad_exception"; }
};
}
#else
void fn_8004E1E0(const char* type, void* object, ExceptionDtor destruct);       // __throw
void* fn_8004E05C(void* exception, s16 how);    // std::bad_cast::~bad_cast
void* fn_8004E8F0(void* exception, s16 how);    // std::bad_exception::~bad_exception
extern const u32 lbl_800674F0[4];               // std::bad_cast's table
extern const u32 lbl_800675E8[4];               // std::bad_exception's table
#endif
