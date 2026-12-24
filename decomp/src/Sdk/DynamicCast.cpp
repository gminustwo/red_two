#include "Sdk/Exceptions.hpp"

#include "System/Runtime.hpp"

#ifdef __MWERKS__
namespace std {
class bad_cast : public exception {
public:
    bad_cast() throw() {}
    virtual ~bad_cast() throw() {}
    virtual const char* what() const throw() { return "bad_cast"; }
};

class bad_typeid : public exception {
public:
    bad_typeid() throw() {}
    virtual ~bad_typeid() throw();
    virtual const char* what() const throw();
};
}
#endif

// What the compiler writes about a class: its name and its bases, those of its bases included.
struct ClassInfo;

struct BasePlace {
    const ClassInfo* mClass;
    s32 mOffset;
};

struct BaseInfo {
    static const u32 kSeveral = 0x80000000;     // in mOffset: the class is a base more than once, and all of its places follow

    const ClassInfo* mClass;                    // null: the end of the list
    u32 mOffset;
};

struct SeveralInfo : BaseInfo {                 // with kSeveral
    s32 mCount;
    BasePlace mPlaces[1];
};

struct ClassInfo {
    const char* mName;
    const BaseInfo* mBases;
};

struct ObjectTable {                            // how each table of virtual functions begins
    const ClassInfo* mClass;
    s32 mOffset;                                // from the part of the object that has this table to its start
};

static inline int CompareNames(const char* a, const char* b) {
    while (*a == *b) {
        if (*a == '\0') return 0;
        a++;
        b++;
    }
    return *reinterpret_cast<const volatile u8*>(a) - *reinterpret_cast<const volatile u8*>(b);    // the game reads both again
}

void* fn_8004DDF8(void* object, s32 tableOffset, const void* to, const void* from, s16 reference) {
    if (object == nullptr) return nullptr;

    char* start = static_cast<char*>(object);
    const ObjectTable* const table = *reinterpret_cast<const ObjectTable**>(start + tableOffset);
    const ClassInfo* const wanted = static_cast<const ClassInfo*>(to);
    if (table->mClass) {
        const s32 offset = table->mOffset;
        start += offset;
        if (wanted == nullptr || CompareNames(table->mClass->mName, wanted->mName) == 0) return start;
        const BaseInfo* base = table->mClass->mBases;
        if (base) {
            while (base->mClass) {
                const u32 at = base->mOffset;
                if (at & BaseInfo::kSeveral) {
                    const s32 count = static_cast<const SeveralInfo*>(base)->mCount;
                    if (s32(offset + (at & ~BaseInfo::kSeveral)) == 0 && CompareNames(base->mClass->mName, wanted->mName) == 0) {
                        const BasePlace* place = static_cast<const SeveralInfo*>(base)->mPlaces;
                        for (s32 i = 0; i < count; i++, place++) {
                            if (offset + place->mOffset == 0 && CompareNames(place->mClass->mName, static_cast<const ClassInfo*>(from)->mName) == 0) {
                                return start + place->mOffset;
                            }
                        }
                        break;
                    }
                    base = reinterpret_cast<const BaseInfo*>(static_cast<const SeveralInfo*>(base)->mPlaces);
                    base += count - 1;
                } else if (CompareNames(base->mClass->mName, wanted->mName) == 0) {
                    return start + at;
                }
                base++;
            }
        }
    }

    if (reference) {
#ifdef __MWERKS__
        throw std::bad_cast();
#else
        const void* exception = lbl_800674F0;
        fn_8004E1E0("!std::exception!!std::bad_cast!!", &exception, fn_8004E05C);
#endif
    }
    return nullptr;
}

#ifdef __MWERKS__
// Whatever threw this one, typeid of a null pointer, is not in the game. MemDelete is what frees them all.
std::bad_typeid::~bad_typeid() throw() {}

const char* std::bad_typeid::what() const throw() { return "bad_typeid"; }
#endif
