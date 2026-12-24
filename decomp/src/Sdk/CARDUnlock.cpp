#include "Sdk/CARDPriv.hpp"

#include "Sdk/EXI.hpp"
#include "Sdk/Mem.hpp"
#include "Sdk/Random.hpp"

// A memory card gives its contents only to somebody who answers its question. What it says until then is covered with
// pseudorandom bits, whose state both sides count on for every bit sent; the answer is worked out by the sound processor.

const u32 kUnlockAddress = 0x7FEC8000;      // a read around here starts it
const u32 kUnlockMask = 0xFFFFF000;
enum { kStatusUnlocked = 0x40 };
enum { kMailStart = 0xFF000000 };

struct CardQuestion {           // for the sound processor
    u32* mInput;
    u32 mInputBytes;
    u32 mAramAddress;
    u32* mOutput;
};

extern u8 gCardDspProgram[0x160];

#define ALIGN_32(address) (((address) + 31) & ~31)
#define QUESTION_INPUT(question) reinterpret_cast<u32*>(ALIGN_32(reinterpret_cast<u32>((question) + 1)))

// One bit further, down or up
static inline u32 ScrambleDown(u32 state, u32 bits) {
    u32 mix;
    u32 i;
    for (i = 0; i < bits; i++) {
        mix = ~(state ^ (state >> 7) ^ (state >> 15) ^ (state >> 23));
        state = (state >> 1) | ((mix << 30) & 0x40000000);
    }
    return state;
}

static inline u32 ScrambleUp(u32 from, u32 bits) {
    u32 state;
    u32 mix;
    u32 i;
    state = from;
    for (i = 0; i < bits; i++) {
        mix = ~(state ^ (state << 7) ^ (state << 15) ^ (state << 23));
        state = (state << 1) | ((mix >> 30) & 2);
    }
    return state;
}

u32 CardReverseBits(u32 bits) {
    u32 bit;
    u32 out;
    u32 i;
    u32 up;
    u32 down;
    up = 0;
    down = 1;
    out = 0;
    for (i = 0; i < 32; i++) {
        if (i > 15) {
            if (i == 31) {
                out |= (bits >> 31) & 1;
            } else {
                bit = (bits & (1 << i)) >> down;
                out |= bit;
                down += 2;
            }
        } else {
            bit = (bits & (1 << i)) << (31 - i - up);
            out |= bit;
            up++;
        }
    }
    return out;
}

s32 CardReadLocked(s32 slot, u32 address, void* to, s32 size, s32 mode) {
    CARDControl* card;
    BOOL failed;
    u8 command[5];
    card = &gCards[slot];
    if (!EXISelect(slot, 0, 4)) return kCardNoCard;
    address &= kUnlockMask;
    fn_80005298(command, 0, 5);
    command[0] = 0x52;
    if (mode == 0) {
        command[1] = (address >> 29) & 3;
        command[2] = (address >> 21) & 0xFF;
        command[3] = (address >> 19) & 3;
        command[4] = (address >> 12) & 0x7F;
    } else {
        command[1] = (address >> 24) & 0xFF;
        command[2] = (address >> 16) & 0xFF;
    }
    failed = !EXIImmEx(slot, command, 5, kEXIWrite);
    failed |= !EXIImmEx(slot, card->mWorkArea + sizeof(CARDIdBlock), card->mLatency, kEXIWrite);
    failed |= !EXIImmEx(slot, to, size, kEXIRead);
    failed |= !EXIDeselect(slot);
    return failed ? kCardNoCard : kCardReady;
}

// How many bytes to read for nothing: 4 to 32
s32 CardRandomLength() {
    u32 tick;
    s32 length;
    u32 shift = 1;
    u32 tries = 0;
    tick = OSGetTick();
    fn_80052E9C(tick);
    length = fn_80052EA4();
    length = (length & 31) + 1;
    while (length < 4 && tries < 10) {
        tick = OSGetTick();
        length = tick << shift;
        shift++;
        if (shift > 16) shift = 1;
        fn_80052E9C(length);
        length = fn_80052EA4();
        length = (length & 31) + 1;
        tries++;
    }
    if (length < 4) length = 4;
    return length;
}

void CardDspStarted(DSPTask* task);
void CardDspDone(DSPTask* task);

// The address of the first read is where the bits start
static inline u32 CardFirstAddress() {
    u32 tick;
    u32 address;
    tick = OSGetTick();
    fn_80052E9C(tick);
    address = kUnlockAddress;
    address |= fn_80052EA4();
    address &= kUnlockMask;
    return address;
}

s32 CARDUnlock(s32 slot, u8* id) {
    u32 address;
    u32 state;
    u32 bit;
    u32 idC, idA, idB;
    u32 asked[2];
    s32 length;
    s32 size;
    u8 buffer[64];
    CARDControl* card = &gCards[slot];
    DSPTask* task = &card->mTask;
    CardQuestion* question = reinterpret_cast<CardQuestion*>(card->mWorkArea);
    u8* input;
    u8* output;
    const u32* words;

    input = reinterpret_cast<u8*>(question) + sizeof(CardQuestion);
    input = reinterpret_cast<u8*>(ALIGN_32(reinterpret_cast<u32>(input)));
    output = input + 32;

    address = CardFirstAddress();
    length = CardRandomLength();
    size = length;
    if (CardReadLocked(slot, address, buffer, size, 0) < 0) return kCardNoCard;
    size = (length << 3) + 1;
    address = ScrambleDown(address, size);
    bit = ~(address ^ (address >> 7) ^ (address >> 15) ^ (address >> 23));
    card->mScramble = address | (bit << 31);
    card->mScramble = CardReverseBits(card->mScramble);

    length = CardRandomLength();
    size = length + 20;
    if (CardReadLocked(slot, 0, buffer, size, 1) < 0) return kCardNoCard;
    words = reinterpret_cast<const u32*>(buffer);
    idA = *words++;
    idB = *words++;
    idC = *words++;
    asked[0] = *words++;
    asked[1] = *words++;

    idA ^= card->mScramble;
    state = ScrambleUp(card->mScramble, 32);
    bit = ~(state ^ (state << 7) ^ (state << 15) ^ (state << 23));
    card->mScramble = state | (bit >> 31);
    idB ^= card->mScramble;
    state = ScrambleUp(card->mScramble, 32);
    bit = ~(state ^ (state << 7) ^ (state << 15) ^ (state << 23));
    card->mScramble = state | (bit >> 31);
    idC ^= card->mScramble;
    state = ScrambleUp(card->mScramble, 32);
    bit = ~(state ^ (state << 7) ^ (state << 15) ^ (state << 23));
    card->mScramble = state | (bit >> 31);
    asked[0] ^= card->mScramble;
    state = ScrambleUp(card->mScramble, 32);
    bit = ~(state ^ (state << 7) ^ (state << 15) ^ (state << 23));
    card->mScramble = state | (bit >> 31);
    asked[1] ^= card->mScramble;
    size = length << 3;
    state = ScrambleUp(card->mScramble, size);
    bit = ~(state ^ (state << 7) ^ (state << 15) ^ (state << 23));
    card->mScramble = state | (bit >> 31);
    state = ScrambleUp(card->mScramble, 33);
    bit = ~(state ^ (state << 7) ^ (state << 15) ^ (state << 23));
    card->mScramble = state | (bit >> 31);

    reinterpret_cast<u32*>(input)[0] = asked[0];
    reinterpret_cast<u32*>(input)[1] = asked[1];
    question->mInput = reinterpret_cast<u32*>(input);
    question->mInputBytes = 8;
    question->mOutput = reinterpret_cast<u32*>(output);
    question->mAramAddress = 0;
    DCFlushRange(input, 8);
    DCInvalidateRange(reinterpret_cast<u32>(output), 4);
    DCFlushRange(question, sizeof(CardQuestion));

    task->mPriority = 255;
    task->mCode = reinterpret_cast<u32>(gCardDspProgram) - 0x80000000;
    task->mCodeLength = sizeof(gCardDspProgram);
    task->mCodeAddress = 0;
    task->mInitVector = 16;
    task->mOnInit = CardDspStarted;
    task->mOnResume = nullptr;
    task->mOnDone = CardDspDone;
    task->mOnRequest = nullptr;
    DSPAddTask(task);

    u32* const number = reinterpret_cast<u32*>(id);
    number[0] = idA;
    number[1] = idB;
    number[2] = idC;
    return kCardReady;
}

void CardDspStarted(DSPTask* task) {
    s32 slot;
    CARDControl* card;
    CardQuestion* question;
    for (slot = 0; slot < kCardSlots; slot++) {
        card = &gCards[slot];
        if (&card->mTask == task) break;
    }
    question = reinterpret_cast<CardQuestion*>(card->mWorkArea);
    DSPSendMailToDSP(kMailStart);
    while (DSPCheckMailToDSP()) {}
    DSPSendMailToDSP(reinterpret_cast<u32>(question));
    while (DSPCheckMailToDSP()) {}
}

// Two reads, whose addresses carry the answer
void CardDspDone(DSPTask* task) {
    u8 buffer[64];
    u8 status;
    u32 address;
    u32 state;
    s32 length;
    s32 size;
    s32 result;
    s32 slot;
    u32 answer;
    CARDControl* card;
    u32 bit;
    CardQuestion* question;
    u32* input;
    u32* output;

    for (slot = 0; slot < kCardSlots; slot++) {
        card = &gCards[slot];
        if (&card->mTask == task) break;
    }
    question = reinterpret_cast<CardQuestion*>(card->mWorkArea);
    input = QUESTION_INPUT(question);
    output = input + 8;
    answer = *output;

    length = CardRandomLength();
    size = length;
    address = (answer ^ card->mScramble) & 0xFFFF0000;
    if (CardReadLocked(slot, address, buffer, size, 1) < 0) {
        EXIUnlock(slot);
        CARDMountCallback(slot, kCardNoCard);
        return;
    }
    state = ScrambleUp(card->mScramble, ((4 + length + card->mLatency) << 3) + 1);
    bit = ~(state ^ (state << 7) ^ (state << 15) ^ (state << 23));
    card->mScramble = state | (bit >> 31);

    length = CardRandomLength();
    size = length;
    address = ((answer << 16) ^ card->mScramble) & 0xFFFF0000;
    if (CardReadLocked(slot, address, buffer, size, 1) < 0) {
        EXIUnlock(slot);
        CARDMountCallback(slot, kCardNoCard);
        return;
    }
    result = CARDReadStatus(slot, &status);
    if (!EXIProbe(slot)) {
        EXIUnlock(slot);
        CARDMountCallback(slot, kCardNoCard);
        return;
    }
    if (result == kCardReady && !(status & kStatusUnlocked)) {
        EXIUnlock(slot);
        result = kCardIoError;
    }
    CARDMountCallback(slot, result);
}
