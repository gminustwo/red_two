#include "Sdk/Exceptions.hpp"

#include "Sdk/Fragments.hpp"

// How an exception finds who catches it. For each function there is a record of what the compiler wrote about it: the
// registers it saves, and for each range of its code the list of what is to be done when an exception comes through.

// The kinds of actions. The top bit of the byte says that an action is the last of its list.
enum {
    kActionEnd = 0,
    kActionBranch = 1,
    kActionLocal = 2,
    kActionLocalIf = 3,
    kActionPointer = 4,
    kActionArray = 5,
    kActionBase = 6,
    kActionMember = 7,
    kActionMemberIf = 8,
    kActionMemberArray = 9,
    kActionDelete = 10,
    kActionDeleteIf = 11,
    kActionCatch = 12,
    kActionCaught = 13,                         // inside of a catch block
    kActionTerminate = 14,
    kActionSpecification = 15,                  // the function promises to throw nothing else
    kActionFarCatch = 16,
    kActionMask = 0x7F,
    kActionLast = 0x80
};

struct Action {
    u8 mKind;
    u8 mFlags;                                  // the top bit: the first of its places is a register, the next: the second
    s16 mPlace;                                 // on the stack from the function's frame, or the register
};

struct BranchAction {
    u8 mKind;
    u8 x01_;
    u16 mTarget;                                // from the function's record
};

struct LocalAction {
    u8 mKind;
    u8 x01_;
    s16 mLocal;
    ExceptionDtor mDtor;
};

struct LocalIfAction {
    u8 mKind;
    u8 mFlags;
    s16 mCondition;
    s16 mLocal;
    u16 x06_;
    ExceptionDtor mDtor;
};

struct PointerAction {
    u8 mKind;
    u8 mFlags;
    s16 mPointer;
    ExceptionDtor mDtor;
};

struct ArrayAction {
    u8 mKind;
    u8 x01_;
    s16 mLocal;
    u16 mCount;
    u16 mSize;
    ExceptionDtor mDtor;
};

struct MemberAction {
    u8 mKind;
    u8 mFlags;
    s16 mPointer;
    u32 mOffset;
    ExceptionDtor mDtor;
};

struct MemberIfAction {
    u8 mKind;
    u8 mFlags;
    s16 mCondition;
    s16 mPointer;
    u16 x06_;
    u32 mOffset;
    ExceptionDtor mDtor;
};

struct MemberArrayAction {
    u8 mKind;
    u8 mFlags;
    s16 mPointer;
    u32 mOffset;
    u32 mCount;
    u32 mSize;
    ExceptionDtor mDtor;
};

typedef void (*DeleteFn)(void* memory);

struct DeleteAction {
    u8 mKind;
    u8 mFlags;
    s16 mPointer;
    DeleteFn mDelete;
};

struct DeleteIfAction {
    u8 mKind;
    u8 mFlags;
    s16 mCondition;
    s16 mPointer;
    u16 x06_;
    DeleteFn mDelete;
};

struct CatchAction {
    u8 mKind;
    u8 x01_[3];
    const char* mType;
    u16 mCode;                                  // from the function's start
    s16 mInfo;                                  // the block's CatchInfo, from the function's frame
};

struct FarCatchAction {
    u8 mKind;
    u8 x01_[3];
    const char* mType;
    u32 mCode;
    s32 mInfo;
};

struct CaughtAction {
    u8 mKind;
    u8 x01_;
    s16 mInfo;
};

struct CatchSpecification {
    u8 mKind;
    u8 x01_;
    u16 mCount;
    u32 mCode;
    s32 mInfo;
    const char* mTypes[1];
};

struct FunctionRecord {
    u16 mFlags;                                 // see below; the list of ranges follows
};
#define SAVED_GPRS(record) ((record)->mFlags >> 11)
#define SAVED_FPRS(record) (((record)->mFlags >> 6) & 0x1F)
#define HAS_FRAME(record) (((record)->mFlags >> 4) & 1)         // r31 keeps the frame
#define HAS_FAR_RANGES(record) (((record)->mFlags >> 3) & 1)

struct CodeRange {
    u16 mStart;                                 // from the function's start; 0 ends the list
    u16 mEnd;
    u16 mAction;                                // from the function's record
};

struct FarCodeRange {
    u32 mStart;
    u16 mWords;
    u16 mAction;
};

// Where a return address belongs to
struct CodePlace {
    const FunctionRecord* mRecord;              // null: nothing is known about it
    char* mFunction;
    const u8* mAction;                          // the first one for this place, null for none
    char* mCodeBase;                            // the fragment's three bases
    char* mDataBase;
    void* mToc;
};

// Goes over all actions between the throw and who catches
struct ActionWalk {
    CodePlace mPlace;
    char* mStack;
    char* mFrame;
    u32 mR31;
};

struct ThrowContext {                           // __throw's registers
    f64 mFpr[32];
    u32 mGpr[32];
    u32 mCr;
    char* mStack;                               // of the function that is looked at, or taken down
    char* mFrame;
    char* mThrowStack;
    char* mReturn;
    const char* mType;                          // what was thrown; null: again what the catch block caught
    void* mObject;
    ExceptionDtor mDtor;
    CatchInfo* mCaught;                         // that catch block's
};
CHECK_SIZEOF(ThrowContext, 0x1A8);

Fragment gFragments[1];

s32 fn_8004F594(ExceptionTable* tables, void* toc) {
    Fragment* fragment = gFragments;
    for (s32 i = 0; i < 1; i++, fragment++) {
        if (fragment->mUsed == 0) {
            fragment->mTables = tables;
            fragment->mToc = toc;
            fragment->mUsed = 1;
            return i;
        }
    }
    return -1;
}

void fn_8004F560(s32 id) {
    if (id >= 0 && id < 1) {
        Fragment* const fragment = &gFragments[id];
        fragment->mTables = nullptr;
        fragment->mToc = nullptr;
        fragment->mUsed = 0;
    }
}

s32 fn_8004F4C8(char* address, FragmentInfo* info) {
    Fragment* fragment = gFragments;
    for (s32 i = 0; i < 1; i++, fragment++) {
        if (fragment->mUsed) {
            ExceptionTable* table = fragment->mTables;
            while (true) {
                if (table->mCodeSize == 0) break;
                if (address >= table->mCode && address < table->mCode + table->mCodeSize) {
                    info->mFirst = table->mFirst;
                    info->mEnd = table->mEnd;
                    info->mCodeBase = nullptr;
                    info->x0C_ = 0;
                    info->mDataBase = nullptr;
                    info->x14_ = 0;
                    info->mToc = fragment->mToc;
                    info->mUsed = fragment->mUsed;
                    return 1;
                }
                table++;
            }
        }
    }
    return 0;
}

void fn_8004F2F4(char* address, CodePlace* place) {
    const FarCodeRange* far;
    const CodeRange* range;
    const FunctionEntry* entry;
    FragmentInfo fragment;
    place->mRecord = nullptr;
    place->mAction = nullptr;
    if (!fn_8004F4C8(address, &fragment)) return;

    place->mCodeBase = fragment.mCodeBase;
    place->mDataBase = fragment.mDataBase;
    place->mToc = fragment.mToc;

    const u32 offset = address - fragment.mCodeBase;
    s32 low = 0;
    s32 high = fragment.mEnd - fragment.mFirst;
    while (true) {
        if (low > high) return;
        const s32 middle = (low + high) / 2;
        entry = &fragment.mFirst[middle];
        if (offset < entry->mStart) {
            high = middle - 1;
        } else if (offset > entry->mStart + (entry->mSize & 0x7FFFFFFF)) {
            low = middle + 1;
        } else {
            break;
        }
    }

    place->mFunction = place->mCodeBase + entry->mStart;
    place->mRecord = reinterpret_cast<const FunctionRecord*>(entry->mSize >> 31 ? reinterpret_cast<const char*>(&entry->mRecord)
                                                                               : fragment.mDataBase + entry->mRecord);
    const u32 inside = offset - entry->mStart;
    const char* const record = reinterpret_cast<const char*>(place->mRecord);
    if (HAS_FAR_RANGES(place->mRecord)) {
        for (far = reinterpret_cast<const FarCodeRange*>(record + 4); far->mStart; far++) {
            const u32 end = far->mStart + far->mWords * 4;
            if (far->mStart <= inside && end >= inside) {
                place->mAction = reinterpret_cast<const u8*>(record + far->mAction);
                break;
            }
        }
    } else {
        for (range = reinterpret_cast<const CodeRange*>(record + 2); range->mStart; range++) {
            if (range->mStart <= inside && range->mEnd >= inside) {
                place->mAction = reinterpret_cast<const u8*>(record + range->mAction);
                break;
            }
        }
    }
}

static inline u8 KindOf(const u8* action) { return *action & kActionMask; }

static inline u8 CurrentAction(const ActionWalk* walk) {
    if (walk->mPlace.mAction == nullptr) return kActionEnd;
    return *walk->mPlace.mAction & kActionMask;
}

u8 fn_8004F0D8(ActionWalk* walk) {
    while (true) {
        if (walk->mPlace.mAction == nullptr || (*walk->mPlace.mAction & kActionLast)) {
            // the next function: whoever called this one
            char* const caller = *reinterpret_cast<char**>(walk->mStack);
            if (SAVED_GPRS(walk->mPlace.mRecord)) {
                const s32 fprs = SAVED_FPRS(walk->mPlace.mRecord);
                char* saved = caller - fprs * 8;
                if (fprs & 1) saved -= 8;
                walk->mR31 = *reinterpret_cast<u32*>(saved - 4);
            }
            fn_8004F2F4(*reinterpret_cast<char**>(caller + 4), &walk->mPlace);
            if (walk->mPlace.mRecord == nullptr) fn_8004DCF4();
            walk->mStack = caller;
            walk->mFrame = HAS_FRAME(walk->mPlace.mRecord) ? reinterpret_cast<char*>(walk->mR31) : walk->mStack;
            if (walk->mPlace.mAction == nullptr) continue;
        } else {
            switch (*walk->mPlace.mAction) {
            case kActionLocal: walk->mPlace.mAction += sizeof(LocalAction); break;
            case kActionLocalIf: walk->mPlace.mAction += sizeof(LocalIfAction); break;
            case kActionPointer: walk->mPlace.mAction += sizeof(PointerAction); break;
            case kActionArray: walk->mPlace.mAction += sizeof(ArrayAction); break;
            case kActionBase:
            case kActionMember: walk->mPlace.mAction += sizeof(MemberAction); break;
            case kActionMemberIf: walk->mPlace.mAction += sizeof(MemberIfAction); break;
            case kActionMemberArray: walk->mPlace.mAction += sizeof(MemberArrayAction); break;
            case kActionDelete: walk->mPlace.mAction += sizeof(DeleteAction); break;
            case kActionDeleteIf: walk->mPlace.mAction += sizeof(DeleteIfAction); break;
            case kActionCatch: walk->mPlace.mAction += sizeof(CatchAction); break;
            case kActionFarCatch: walk->mPlace.mAction += sizeof(FarCatchAction); break;
            case kActionCaught: walk->mPlace.mAction += sizeof(CaughtAction); break;
            case kActionSpecification:
                walk->mPlace.mAction += reinterpret_cast<const CatchSpecification*>(walk->mPlace.mAction)->mCount * 4 + 12;
                break;
            default: fn_8004DCF4();
            }
        }
        break;
    }

    u8 action = KindOf(walk->mPlace.mAction);
    if (action == kActionBranch) {
        walk->mPlace.mAction = reinterpret_cast<const u8*>(walk->mPlace.mRecord) + reinterpret_cast<const BranchAction*>(walk->mPlace.mAction)->mTarget;
        action = KindOf(walk->mPlace.mAction);
    }
    return action;
}

// Takes a function's stack frame down: its caller's registers come back. The answer is where that goes on.
char* fn_8004EEE8(ThrowContext* context, const CodePlace* place) {
    char* caller = *reinterpret_cast<char**>(context->mStack);
    s32 n = SAVED_FPRS(place->mRecord);
    char* saved = caller - n * 8;
    s32 i, j;
    for (i = 32 - n, j = 0; i < 32; i++, j++) context->mFpr[i] = reinterpret_cast<f64*>(saved)[j];
    n = SAVED_GPRS(place->mRecord);
    saved -= n * 4;
    for (i = 32 - n, j = 0; i < 32; i++, j++) context->mGpr[i] = reinterpret_cast<u32*>(saved)[j];
    context->mStack = caller;
    return *reinterpret_cast<char**>(caller + 4);
}

template <class T>
static inline void DestroyArray(char* one, const T* array) {
    const s32 size = array->mSize;
    s32 count = array->mCount;
    one += size * count;
    for (; count > 0; count--) {
        one -= size;
        array->mDtor(one, -1);
    }
}

// Destroys everything on the way to the catch block or specification that stands at `until`
void fn_8004E974(ThrowContext* context, CodePlace* place, const void* until) {
    while (true) {
        const u8* const action = place->mAction;
        if (action == nullptr) {
            fn_8004F2F4(fn_8004EEE8(context, place), place);
            if (place->mRecord == nullptr) fn_8004DCF4();
            context->mFrame = HAS_FRAME(place->mRecord) ? reinterpret_cast<char*>(context->mGpr[31]) : context->mStack;
            continue;
        }

        const u8 kind = *action;
        switch (kind & kActionMask) {
        case kActionBranch:
            place->mAction = reinterpret_cast<const u8*>(place->mRecord) + reinterpret_cast<const BranchAction*>(action)->mTarget;
            break;

        case kActionLocal: {
            const LocalAction* const local = reinterpret_cast<const LocalAction*>(action);
            local->mDtor(context->mFrame + local->mLocal, -1);
            place->mAction += sizeof(LocalAction);
            break;
        }

        case kActionLocalIf: {
            const LocalIfAction* const local = reinterpret_cast<const LocalIfAction*>(action);
            const char made = local->mFlags >> 7 ? char(context->mGpr[local->mCondition]) : *(context->mFrame + local->mCondition);
            if (made) local->mDtor(context->mFrame + local->mLocal, -1);
            place->mAction += sizeof(LocalIfAction);
            break;
        }

        case kActionPointer: {
            const PointerAction* const pointer = reinterpret_cast<const PointerAction*>(action);
            pointer->mDtor(pointer->mFlags >> 7 ? reinterpret_cast<void*>(context->mGpr[pointer->mPointer])
                                                : *reinterpret_cast<void**>(context->mFrame + pointer->mPointer), -1);
            place->mAction += sizeof(PointerAction);
            break;
        }

        case kActionArray: {
            const ArrayAction* const array = reinterpret_cast<const ArrayAction*>(action);
            DestroyArray(context->mFrame + array->mLocal, array);
            place->mAction += sizeof(ArrayAction);
            break;
        }

        case kActionBase: {
            const MemberAction* const member = reinterpret_cast<const MemberAction*>(action);
            char* const object = member->mFlags >> 7 ? reinterpret_cast<char*>(context->mGpr[member->mPointer])
                                                     : *reinterpret_cast<char**>(context->mFrame + member->mPointer);
            member->mDtor(object + member->mOffset, 0);
            place->mAction += sizeof(MemberAction);
            break;
        }

        case kActionMember: {
            const MemberAction* const member = reinterpret_cast<const MemberAction*>(action);
            char* const object = member->mFlags >> 7 ? reinterpret_cast<char*>(context->mGpr[member->mPointer])
                                                     : *reinterpret_cast<char**>(context->mFrame + member->mPointer);
            member->mDtor(object + member->mOffset, -1);
            place->mAction += sizeof(MemberAction);
            break;
        }

        case kActionMemberIf: {
            const MemberIfAction* const member = reinterpret_cast<const MemberIfAction*>(action);
            char* const object = (member->mFlags >> 6) & 1 ? reinterpret_cast<char*>(context->mGpr[member->mPointer])
                                                           : *reinterpret_cast<char**>(context->mFrame + member->mPointer);
            const s16 made = member->mFlags >> 7 ? s16(context->mGpr[member->mCondition])
                                                 : *reinterpret_cast<s16*>(context->mFrame + member->mCondition);
            if (made) member->mDtor(object + member->mOffset, 0);
            place->mAction += sizeof(MemberIfAction);
            break;
        }

        case kActionMemberArray: {
            const MemberArrayAction* const array = reinterpret_cast<const MemberArrayAction*>(action);
            char* const object = array->mFlags >> 7 ? reinterpret_cast<char*>(context->mGpr[array->mPointer])
                                                    : *reinterpret_cast<char**>(context->mFrame + array->mPointer);
            DestroyArray(object + array->mOffset, array);
            place->mAction += sizeof(MemberArrayAction);
            break;
        }

        case kActionDelete: {
            const DeleteAction* const memory = reinterpret_cast<const DeleteAction*>(action);
            memory->mDelete(memory->mFlags >> 7 ? reinterpret_cast<void*>(context->mGpr[memory->mPointer])
                                                : *reinterpret_cast<void**>(context->mFrame + memory->mPointer));
            place->mAction += sizeof(DeleteAction);
            break;
        }

        case kActionDeleteIf: {
            const DeleteIfAction* const memory = reinterpret_cast<const DeleteIfAction*>(action);
            void* const object = (memory->mFlags >> 6) & 1 ? reinterpret_cast<void*>(context->mGpr[memory->mPointer])
                                                           : *reinterpret_cast<void**>(context->mFrame + memory->mPointer);
            const char made = memory->mFlags >> 7 ? char(context->mGpr[memory->mCondition]) : *(context->mFrame + memory->mCondition);
            if (made) memory->mDelete(object);
            place->mAction += sizeof(DeleteIfAction);
            break;
        }

        case kActionCatch:
            if (until == action) return;
            place->mAction += sizeof(CatchAction);
            break;

        case kActionFarCatch:
            if (until == action) return;
            place->mAction += sizeof(FarCatchAction);
            break;

        case kActionCaught: {
            CatchInfo* const caught = reinterpret_cast<CatchInfo*>(context->mFrame + reinterpret_cast<const CaughtAction*>(action)->mInfo);
            if (caught->mDtor) {
                if (context->mObject == caught->mObject) {
                    context->mDtor = caught->mDtor;     // it goes on: whoever catches it next is to destroy it
                } else {
                    caught->mDtor(caught->mObject, -1);
                }
            }
            place->mAction += sizeof(CaughtAction);
            break;
        }

        case kActionSpecification:
            if (until == action) return;
            place->mAction += reinterpret_cast<const CatchSpecification*>(action)->mCount * 4 + 12;
            break;

        default: fn_8004DCF4();
        }
        if (kind & kActionLast) place->mAction = nullptr;
    }
}

static inline s32 IsPromised(const char* type, const CatchSpecification* specification) {
    s32 offset;
    for (s32 i = 0; i < specification->mCount; i++) {
        if (fn_8004DAA0(type, specification->mTypes[i], &offset)) return 1;
    }
    return 0;
}

#ifdef __MWERKS__

extern "C" void __unexpected(CatchInfo* info) {
    const CatchSpecification* const specification = info->mSpecification;
#pragma exception_magic
    try {
        fn_8004DCCC();
    } catch (...) {
        if (IsPromised(reinterpret_cast<CatchInfo*>(&__exception_magic)->mType, specification)) throw;
        if (IsPromised("!bad_exception!!", specification)) throw std::bad_exception();
        if (IsPromised("!std::bad_exception!!", specification)) throw std::bad_exception();
    }
    fn_8004DCF4();
}


// Assembly in the game, like __throw below: the test runs know nothing of the two.
asm void fn_8004E16C(ThrowContext* context, void* toc, char* to);

#else

void fn_8004E16C(ThrowContext* context, void* toc, char* to);

#endif

static inline void SetCaught(ThrowContext* context, CatchInfo* info, const s32& offset) {
    info->mObject = context->mObject;
    info->mType = context->mType;
    info->mDtor = context->mDtor;
    if (*context->mType == '*') {
        info->mCaught = &info->mPointer;
        info->mPointer = *static_cast<char**>(context->mObject) + offset;
    } else {
        info->mCaught = static_cast<char*>(context->mObject) + offset;
    }
}

static inline void BreakPromise(ThrowContext* context, CodePlace* place, const CatchSpecification* promise) {
    fn_8004E974(context, place, promise);
    CatchInfo* const info = reinterpret_cast<CatchInfo*>(context->mFrame + promise->mInfo);
    info->mObject = context->mObject;
    info->mType = context->mType;
    info->mDtor = context->mDtor;
    info->mSpecification = promise;
    fn_8004E16C(context, place->mToc, place->mFunction + promise->mCode);
}

void fn_8004E2D8(ThrowContext* context) {
    ActionWalk walk;
    CodePlace place;
    s32 offset;
    u8 action;

    fn_8004F2F4(context->mReturn, &place);
    if (place.mRecord == nullptr) fn_8004DCF4();
    context->mFrame = HAS_FRAME(place.mRecord) ? reinterpret_cast<char*>(context->mGpr[31]) : context->mStack;

    if (context->mType == nullptr) {            // again: look for the catch block it comes from
        walk.mPlace = place;
        walk.mStack = context->mStack;
        walk.mFrame = context->mFrame;
        walk.mR31 = context->mGpr[31];
        action = CurrentAction(&walk);
        while (true) {
            switch (action) {
            default: fn_8004DCF4(); break;
            case kActionEnd:
            case kActionLocal:
            case kActionLocalIf:
            case kActionPointer:
            case kActionArray:
            case kActionBase:
            case kActionMember:
            case kActionMemberIf:
            case kActionMemberArray:
            case kActionDelete:
            case kActionDeleteIf:
            case kActionCatch:
            case kActionSpecification:
            case kActionFarCatch: action = fn_8004F0D8(&walk); continue;
            case kActionCaught: break;
            }
            break;
        }
        CatchInfo* const caught = reinterpret_cast<CatchInfo*>(walk.mFrame + reinterpret_cast<const CaughtAction*>(walk.mPlace.mAction)->mInfo);
        context->mType = caught->mType;
        context->mObject = caught->mObject;
        context->mDtor = nullptr;
        context->mCaught = caught;
    } else {
        context->mCaught = nullptr;
    }

    walk.mPlace = place;
    walk.mStack = context->mStack;
    walk.mFrame = context->mFrame;
    walk.mR31 = context->mGpr[31];
    for (action = CurrentAction(&walk);; action = fn_8004F0D8(&walk)) {
        switch (action) {
        case kActionFarCatch:
            if (fn_8004DAA0(context->mType, reinterpret_cast<const FarCatchAction*>(walk.mPlace.mAction)->mType, &offset)) break;
            continue;
        case kActionCatch:
            if (fn_8004DAA0(context->mType, reinterpret_cast<const CatchAction*>(walk.mPlace.mAction)->mType, &offset)) break;
            continue;
        case kActionSpecification:
            if (!IsPromised(context->mType, reinterpret_cast<const CatchSpecification*>(walk.mPlace.mAction))) {
                BreakPromise(context, &place, reinterpret_cast<const CatchSpecification*>(walk.mPlace.mAction));
            }
            continue;
        case kActionEnd:
        case kActionLocal:
        case kActionLocalIf:
        case kActionPointer:
        case kActionArray:
        case kActionBase:
        case kActionMember:
        case kActionMemberIf:
        case kActionMemberArray:
        case kActionDelete:
        case kActionDeleteIf:
        case kActionCaught: continue;
        default: fn_8004DCF4(); break;
        }
        break;
    }

    if (action == kActionFarCatch) {
        const FarCatchAction* const block = reinterpret_cast<const FarCatchAction*>(walk.mPlace.mAction);
        fn_8004E974(context, &place, block);
        SetCaught(context, reinterpret_cast<CatchInfo*>(context->mFrame + block->mInfo), offset);
        fn_8004E16C(context, place.mToc, place.mFunction + block->mCode);
    } else {
        const CatchAction* const block = reinterpret_cast<const CatchAction*>(walk.mPlace.mAction);
        fn_8004E974(context, &place, block);
        SetCaught(context, reinterpret_cast<CatchInfo*>(context->mFrame + block->mInfo), offset);
        fn_8004E16C(context, place.mToc, place.mFunction + block->mCode);
    }
}

void fn_8004E294(CatchInfo* info) {
    if (info->mObject && info->mDtor) info->mDtor(info->mObject, -1);
}

#ifdef __MWERKS__

asm void __throw(const char* type, void* object, ExceptionDtor destruct) {
    nofralloc
    mflr r0
    stw r0, 4(r1)
    stwu r1, -0x1C0(r1)
    stw r3, 8(r1)
    stw r4, 0xc(r1)
    stw r5, 0x10(r1)
    stmw r13, 0x18+ThrowContext.mGpr[13](r1)
    stfd f14, 0x18+ThrowContext.mFpr[14](r1)
    stfd f15, 0x18+ThrowContext.mFpr[15](r1)
    stfd f16, 0x18+ThrowContext.mFpr[16](r1)
    stfd f17, 0x18+ThrowContext.mFpr[17](r1)
    stfd f18, 0x18+ThrowContext.mFpr[18](r1)
    stfd f19, 0x18+ThrowContext.mFpr[19](r1)
    stfd f20, 0x18+ThrowContext.mFpr[20](r1)
    stfd f21, 0x18+ThrowContext.mFpr[21](r1)
    stfd f22, 0x18+ThrowContext.mFpr[22](r1)
    stfd f23, 0x18+ThrowContext.mFpr[23](r1)
    stfd f24, 0x18+ThrowContext.mFpr[24](r1)
    stfd f25, 0x18+ThrowContext.mFpr[25](r1)
    stfd f26, 0x18+ThrowContext.mFpr[26](r1)
    stfd f27, 0x18+ThrowContext.mFpr[27](r1)
    stfd f28, 0x18+ThrowContext.mFpr[28](r1)
    stfd f29, 0x18+ThrowContext.mFpr[29](r1)
    stfd f30, 0x18+ThrowContext.mFpr[30](r1)
    stfd f31, 0x18+ThrowContext.mFpr[31](r1)
    mfcr r3
    stw r3, 0x18+ThrowContext.mCr(r1)
    lwz r3, 0(r1)
    lwz r4, 4(r3)
    stw r3, 0x18+ThrowContext.mStack(r1)
    stw r3, 0x18+ThrowContext.mThrowStack(r1)
    stw r4, 0x18+ThrowContext.mReturn(r1)
    lwz r3, 8(r1)
    stw r3, 0x18+ThrowContext.mType(r1)
    lwz r3, 0xc(r1)
    stw r3, 0x18+ThrowContext.mObject(r1)
    lwz r3, 0x10(r1)
    stw r3, 0x18+ThrowContext.mDtor(r1)
    addi r3, r1, 0x18
    bl fn_8004E2D8
    nop
    lwz r0, 0x1C4(r1)
    addi r1, r1, 0x1C0
    mtlr r0
    blr
}

// Assembly in the game, like __throw above: the test runs know nothing of the two.
asm void fn_8004E16C(ThrowContext* context, void* toc, char* to) {
    nofralloc
    mr r8, r5
    mr r2, r4
    lwz r0, ThrowContext.mCr(r3)
    mtcr r0
    lmw r13, ThrowContext.mGpr[13](r3)
    lfd f14, ThrowContext.mFpr[14](r3)
    lfd f15, ThrowContext.mFpr[15](r3)
    lfd f16, ThrowContext.mFpr[16](r3)
    lfd f17, ThrowContext.mFpr[17](r3)
    lfd f18, ThrowContext.mFpr[18](r3)
    lfd f19, ThrowContext.mFpr[19](r3)
    lfd f20, ThrowContext.mFpr[20](r3)
    lfd f21, ThrowContext.mFpr[21](r3)
    lfd f22, ThrowContext.mFpr[22](r3)
    lfd f23, ThrowContext.mFpr[23](r3)
    lfd f24, ThrowContext.mFpr[24](r3)
    lfd f25, ThrowContext.mFpr[25](r3)
    lfd f26, ThrowContext.mFpr[26](r3)
    lfd f27, ThrowContext.mFpr[27](r3)
    lfd f28, ThrowContext.mFpr[28](r3)
    lfd f29, ThrowContext.mFpr[29](r3)
    lfd f30, ThrowContext.mFpr[30](r3)
    lfd f31, ThrowContext.mFpr[31](r3)
    mtlr r8
    lwz r1, ThrowContext.mThrowStack(r3)
    lwz r3, ThrowContext.mStack(r3)
    lwz r3, 0(r3)
    stw r3, 0(r1)
    blr
}

#endif
