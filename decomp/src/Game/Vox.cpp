#include "Game/Vox.hpp"

#include "Game/Craft.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Game.hpp"
#include "Game/Voice.hpp"
#include "System/Arrays.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"

// The tables of virtual functions
extern const u32 lbl_7FDBEE98[];
extern const u32 lbl_7FDBEE88[];
extern const u32 lbl_7FDBEE5C[];
extern const u32 lbl_7FDBEE30[];
extern const u32 lbl_7FDBEE04[];

enum { kNoVoice = 0xFFFFFFFF };

const f32 kLongAgo = 10000.0f;
const u8 kMiddle = 0x40;

volatile u32 kLukeLines0[] = { 0x611, 0x612, 0x613, kNoVoice };
volatile u32 kLukeLines1[] = { 0x60E, 0x60F, 0x610, kNoVoice };
volatile u32 kLukeLines4[] = { 0x607, 0x608, 0x609, 0x60A, 0x60B, 0x60C, 0x60D, kNoVoice };
volatile u32 kR2Lines4[] = { 0x7C0, 0x7C1, 0x7C2, kNoVoice };
volatile u32 kWedgeLines0[] = { 0xF4B, 0xF4C, 0xF4D, kNoVoice };
volatile u32 kWedgeLines1[] = { 0xF4E, 0xF4F, 0xF50, kNoVoice };
volatile u32 kWedgeLines4[] = { 0xF44, 0xF45, 0xF46, 0xF47, 0xF48, 0xF49, 0xF4A, kNoVoice };
volatile u32 kLines2[2] = { 0xA57, kNoVoice };          // two of the pilots share it
volatile u32 kVaderLines0[2] = { 0xB6B, kNoVoice };
volatile u32 kVaderLines1[2] = { 0xAF2, kNoVoice };
volatile u32 kVaderLines4[1] = { kNoVoice };

// The compiler's form of destructors: how says whether to free the memory as well.
template <class T>
static inline void Free(VoxArray<T>* array) {
    if (array) {
        if (array->mData) {
            MemDeleteArray(array->mData);
            array->mData = nullptr;
        }
        array->mCount = 0;
        array->mCapacity = 0;
    }
}

VoxRequests* VoxRequestsDtor(VoxRequests* requests, s16 how) {
    if (requests) {
        if (requests->mData) {
            MemDeleteArray(requests->mData);
            requests->mData = nullptr;
        }
        requests->mCount = 0;
        requests->mCapacity = 0;
        if (how > 0) MemDelete(requests);
    }
    return requests;
}

VoxLines* VoxLinesDtor(VoxLines* lines, s16 how) {
    if (lines) {
        if (lines->mData) {
            MemDeleteArray(lines->mData);
            lines->mData = nullptr;
        }
        lines->mCount = 0;
        lines->mCapacity = 0;
        if (how > 0) MemDelete(lines);
    }
    return lines;
}

VoxLines* VoxLinesCtor(VoxLines* lines) {
    lines->mCount = 0;
    lines->mCapacity = 0;
    lines->mGrow = 16;
    lines->mData = nullptr;
    return lines;
}

Vox* VoxDtor(Vox* vox, s16 how) {
    if (vox) {
        SetTable(vox, 0, lbl_7FDBEE98);
        VoxClear(vox);
        Free(&vox->mRequests);
        fn_8004D768(vox->mLines, DestructFn(VoxLinesDtor), sizeof(VoxLines), Vox::kNumKinds);
        if (how > 0) MemDelete(vox);
    }
    return vox;
}

void VoxInit(Vox* vox) {
    for (u32 i = 0; i < Vox::kNumKinds; i++) vox->mLines[i].Clear();
    VoxRequestsReserve(&vox->mRequests, 5, false);
    vox->mRequests.mGrow = 2;
    for (u32 i = 0; i < Vox::kNumKinds; i++) {
        VoxLinesReserve(&vox->mLines[i], 5, false);
        vox->mLines[i].mGrow = 1;
    }
    vox->AddLines();
    VoxReset(vox);
}

static inline u32 Min(u32 a, u32 b) { return a < b ? a : b; }

template <class T>
static inline void Reserve(VoxArray<T>* array, u32 capacity, bool keep) {
    if (capacity == array->mCapacity) return;
    if (!array->mData) {
        array->mData = static_cast<T*>(MemNewArray(capacity * sizeof(T)));
        array->mCapacity = capacity;
        array->mCount = 0;
        return;
    }
    u32 count;
    T* data;
    data = static_cast<T*>(MemNewArray(capacity * sizeof(T)));
    count = 0;
    if (keep) {
        u32 kept;
        count = kept = Min(array->mCount, capacity);
        for (u32 i = 0; i < kept; i++) data[i] = array->mData[i];
        MemDeleteArray(array->mData);       // so the old memory is lost if nothing is kept
    }
    array->mData = data;
    array->mCount = count;
    array->mCapacity = capacity;
}

void VoxLinesReserve(VoxLines* lines, u32 capacity, bool keep) { Reserve(lines, capacity, keep); }

void VoxRequestsReserve(VoxRequests* requests, u32 capacity, bool keep) { Reserve(requests, capacity, keep); }

u32 VoxAddLines(Vox*) { return 0; }

static inline void Clear(Vox* vox) {
    for (u32 i = 0; i < Vox::kNumKinds; i++) vox->mLines[i].Clear();
    vox->mRequests.Clear();
}

void VoxClear(Vox* vox) { Clear(vox); }

void VoxReset(Vox* vox) {
    for (u32 kind = 0; kind < Vox::kNumKinds; kind++) {
        for (u32 i = 0; i < vox->mLines[kind].mCount; i++) {
            vox->mLines[kind].mData[i].mFlags &= ~VoxLine::kPlayed;
            vox->mLines[kind].mData[i].mSince = kLongAgo;
        }
    }
    vox->mRequests.mCount = 0;
    vox->mSince = kLongAgo;
}

template <class T>
static inline u32 Size(const VoxArray<T>* array) {
    const u32 count = array->mCount;
    return count;
}

static inline f32 Since(const Vox* vox) {
    const f32 since = vox->mSince;
    return since;
}

static inline void Tick(VoxLines* lines, f32 dt) {
    for (u32 i = 0; i < Size(lines); i++) lines->At(i).Tick(dt);
}

static inline void Highest(VoxRequests* requests, s32& highest) {
    highest = requests->At(0);
    for (u32 i = 1; i < Size(requests); i++) {
        if (requests->At(i) > highest) highest = requests->At(i);
    }
}

void VoxUpdate(Vox* vox, f32 dt) {
    for (u32 kind = 0; kind < Vox::kNumKinds; kind++) {
        Tick(&vox->mLines[kind], dt);
    }
    vox->mSince += dt;
    const s32 state = gCraftManager.GetCraft()->mState;
    if (state != 0 && state != 1) {
        vox->mRequests.Clear();
        return;
    }
    if (vox->mRequests.Count() == 0) return;
    s32 kind;
    Highest(&vox->mRequests, kind);
    if ((state != 1 || kind == Vox::kUrgentKind) && (kind > 1 || Since(vox) > 2.0f)) VoxPlayKind(vox, kind);
    vox->mRequests.Clear();
}

static inline void AddRequest(VoxRequests* requests, const s32& kind) {
    if (requests->mCount == requests->mCapacity) VoxRequestsReserve(requests, requests->mGrow + requests->mCapacity, true);
    requests->At(requests->Count()) = kind;
    requests->mCount++;
}

void VoxRequest(Vox* vox, s32 kind) {
    AddRequest(&vox->mRequests, kind);
}

void VoxPlay(Vox* vox, VoxLine* line) {
    bool play = true;
    line->mFlags |= VoxLine::kPlayed;
    line->mSince = 0.0f;
    if (line->mFlags & VoxLine::kUrgent) {
        for (u32 category = 0; category < 7; category++) {
            if (category != 1 && (VoicePlayingCategory(category) || VoiceQueuedCategory(category))) {
                play = false;
                break;
            }
        }
        VoiceUnqueueCategory(1);
        VoiceStopCategory(1);
    } else if (!VoiceQueueEmpty() || VoicePlaying()) {
        play = false;
    }
    if (play) VoiceEnqueue(line->mVoice, kMiddle, 1);
    vox->mSince = 0.0f;
}

static inline u32 CountDue(VoxLines& lines) {
    u32 due = 0;
    for (u32 i = 0; i < lines.Count(); i++) {
        if (lines.At(i).IsDue()) due++;
    }
    return due;
}

// The dice are thrown again for each line in the second loop, so now and then nothing is said.
void VoxPlayKind(Vox* vox, u32 kind) {
    if (vox->mLines[kind].Count() == 0) return;
    const u32 due = CountDue(vox->mLines[kind]);
    if (due == 0) return;
    s32 skip = 0;
    if (due > 1) skip = RandomUpTo(due - 1);
    bool played = false;
    for (u32 i = 0; i < vox->mLines[kind].Count(); i++) {
        if (vox->mLines[kind].At(i).IsDue()) {
            if (skip == 0) {
                VoxPlay(vox, &vox->mLines[kind].At(i));
                played = true;
                break;
            }
            skip--;
        }
    }
    if (played) {
        for (u32 i = 0; i < vox->mLines[kind].Count(); i++) vox->mLines[kind].At(i).mSince = 0.0f;
    }
}

#ifdef __MWERKS__
inline Vox::Vox() : mRequests(0) { VoxInit(this); }
#else
inline Vox::Vox() {
    SetTable(this, 0, lbl_7FDBEE98);
    fn_8004D7E0(mLines, ConstructFn(VoxLinesCtor), DestructFn(VoxLinesDtor), sizeof(VoxLines), kNumKinds);
    VoxRequestsCtor(&mRequests, 0);
    VoxInit(this);
}
#endif

static inline void Destroy(Vox* vox) {
    Clear(vox);
    if (vox) {
        SetTable(vox, 0, lbl_7FDBEE98);
        Clear(vox);
        VoxRequestsDtor(&vox->mRequests, -1);
        fn_8004D768(vox->mLines, DestructFn(VoxLinesDtor), sizeof(VoxLines), Vox::kNumKinds);
    }
}

static inline void AddLine(VoxLines* lines, const VoxLine& line) {
    if (lines->mCount == lines->mCapacity) VoxLinesReserve(lines, lines->mGrow + lines->mCapacity, true);
    lines->At(lines->Count()) = line;
    lines->mCount++;
}

// The same with one accessor less. The game's stack frames show one such among the loops of Luke, Wedge and Vader, not
// which.
static inline void AddFirstLine(VoxLines* lines, const VoxLine& line) {
    if (lines->mCount == lines->mCapacity) VoxLinesReserve(lines, lines->mGrow + lines->mCapacity, true);
    lines->At(lines->mCount) = line;
    lines->mCount++;
}

VoxLuke::VoxLuke() {
#ifndef __MWERKS__
    SetTable(this, 0, lbl_7FDBEE88);
#endif
}

VoxRequests* VoxRequestsCtor(VoxRequests* requests, u32 capacity) {
    requests->mCount = 0;
    requests->mCapacity = capacity;
    requests->mGrow = 16;
    if (capacity != 0)
        requests->mData = static_cast<s32*>(MemNewArray(requests->mCapacity * sizeof(s32)));
    else
        requests->mData = nullptr;
    return requests;
}

Vox* VoxLukeDtor(Vox* vox, s16 how) {
    if (vox) {
        SetTable(vox, 0, lbl_7FDBEE88);
        Destroy(vox);
        if (how > 0) MemDelete(vox);
    }
    return vox;
}

// The flags of the ordinary lines are never set: they are whatever was on the stack.
u32 VoxLukeAddLines(Vox* vox) {
    VoxLine line;
    volatile u32* voice;
    VoxLines* lines;
    u32 added = 0;
    lines = &vox->mLines[0];
    for (voice = kLukeLines0; *voice != kNoVoice; voice++) {
        line.mKind = 0;
        line.mVoice = *voice;
        line.mMinWait = 20.0f;
        line.mChance = 0.1f;
        AddFirstLine(lines, line);
        added++;
    }
    lines = &vox->mLines[1];
    for (voice = kLukeLines1; *voice != kNoVoice; voice++) {
        line.mKind = 1;
        line.mVoice = *voice;
        line.mMinWait = 20.0f;
        line.mChance = 0.3f;
        AddLine(lines, line);
        added++;
    }
    if (gGame.mMission == 2) {
        lines = &vox->mLines[2];
        for (voice = kLines2; *voice != kNoVoice; voice++) {
            line.mKind = 2;
            line.mMinWait = 30.0f;
            line.mVoice = *voice;
            line.mChance = 0.2f;
            AddLine(lines, line);
            added++;
        }
    }
    lines = &vox->mLines[4];
    for (volatile u32* urgent = kLukeLines4; *urgent != kNoVoice; urgent++) {
        line.mKind = 4;
        line.mFlags |= VoxLine::kOnce | VoxLine::kUrgent;
        line.mVoice = *urgent;
        line.mMinWait = 0.0f;
        line.mChance = 1.0f;
        AddLine(lines, line);
        added++;
    }
    return added;
}

VoxWedge::VoxWedge() {
#ifndef __MWERKS__
    SetTable(this, 0, lbl_7FDBEE5C);
#endif
}

Vox* VoxWedgeDtor(Vox* vox, s16 how) {
    if (vox) {
        SetTable(vox, 0, lbl_7FDBEE5C);
        Destroy(vox);
        if (how > 0) MemDelete(vox);
    }
    return vox;
}

u32 VoxWedgeAddLines(Vox* vox) {
    VoxLine line;
    volatile u32* voice;
    VoxLines* lines;
    u32 added = 0;
    lines = &vox->mLines[0];
    for (voice = kWedgeLines0; *voice != kNoVoice; voice++) {
        line.mKind = 0;
        line.mVoice = *voice;
        line.mMinWait = 20.0f;
        line.mChance = 0.1f;
        AddFirstLine(lines, line);
        added++;
    }
    lines = &vox->mLines[1];
    for (voice = kWedgeLines1; *voice != kNoVoice; voice++) {
        line.mKind = 1;
        line.mVoice = *voice;
        line.mMinWait = 20.0f;
        line.mChance = 0.3f;
        AddLine(lines, line);
        added++;
    }
    if (gGame.mMission == 9) {
        lines = &vox->mLines[2];
        for (voice = kLines2; *voice != kNoVoice; voice++) {
            line.mKind = 2;
            line.mMinWait = 30.0f;
            line.mChance = 0.2f;
            line.mVoice = *voice;
            AddLine(lines, line);
            added++;
        }
    }
    lines = &vox->mLines[4];
    for (volatile u32* urgent = kWedgeLines4; *urgent != kNoVoice; urgent++) {
        line.mKind = 4;
        line.mFlags |= VoxLine::kOnce | VoxLine::kUrgent;
        line.mVoice = *urgent;
        line.mMinWait = 0.0f;
        line.mChance = 1.0f;
        AddLine(lines, line);
        added++;
    }
    return added;
}

VoxVader::VoxVader() {
#ifndef __MWERKS__
    SetTable(this, 0, lbl_7FDBEE30);
#endif
}

Vox* VoxVaderDtor(Vox* vox, s16 how) {
    if (vox) {
        SetTable(vox, 0, lbl_7FDBEE30);
        Destroy(vox);
        if (how > 0) MemDelete(vox);
    }
    return vox;
}

u32 VoxVaderAddLines(Vox* vox) {
    VoxLine line;
    volatile u32* voice;
    VoxLines* lines;
    u32 added = 0;
    lines = &vox->mLines[0];
    for (voice = kVaderLines0; *voice != kNoVoice; voice++) {
        line.mKind = 0;
        line.mVoice = *voice;
        line.mMinWait = 20.0f;
        line.mChance = 0.1f;
        AddFirstLine(lines, line);
        added++;
    }
    lines = &vox->mLines[1];
    for (voice = kVaderLines1; *voice != kNoVoice; voice++) {
        line.mKind = 1;
        line.mVoice = *voice;
        line.mMinWait = 20.0f;
        line.mChance = 0.3f;
        AddLine(lines, line);
        added++;
    }
    lines = &vox->mLines[4];
    for (voice = kVaderLines4; *voice != kNoVoice; voice++) {
        line.mKind = 4;
        line.mFlags |= VoxLine::kOnce | VoxLine::kUrgent;
        line.mVoice = *voice;
        line.mMinWait = 0.0f;
        line.mChance = 1.0f;
        AddLine(lines, line);
        added++;
    }
    return added;
}

VoxR2::VoxR2() {
#ifndef __MWERKS__
    SetTable(this, 0, lbl_7FDBEE04);
#endif
}

Vox* VoxR2Dtor(Vox* vox, s16 how) {
    if (vox) {
        SetTable(vox, 0, lbl_7FDBEE04);
        Destroy(vox);
        if (how > 0) MemDelete(vox);
    }
    return vox;
}

u32 VoxR2AddLines(Vox* vox) {
    VoxLines* lines = &vox->mLines[4];
    u32 added = 0;
    for (u32 i = 0; kR2Lines4[i] != kNoVoice; i++) {
        VoxLine line;
        line.mKind = 4;
        line.mFlags |= VoxLine::kOnce;
        line.mMinWait = 0.0f;
        line.mVoice = kR2Lines4[i];
        line.mChance = 1.0f;
        AddLine(lines, line);
        added++;
    }
    return added;
}
