#include "Game/MemoryCard.hpp"

#include "Game/Packages.hpp"
#include "Sdk/CARD.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Str.hpp"
#include "System/Thread.hpp"
#include "System/Zlib.hpp"

CardState gCard;
bool gCardReady;

enum { kSectorSize = 0x2000, kWorkSize = 0xA000, kLookEvery = 30 };


static inline u8 ByteAt(const u64& value, int i) { return reinterpret_cast<const u8*>(&value)[i]; }
void CardInit() {
    gCard.mStatus = kStatusFine;
    gCard.mSaveSlot = -1;
    gCard.mSlot = -1;
    gCard.mBusy = 0;
    gCard.mSaving = false;
    gCard.mIgnoreNoCard = false;
    gCard.mIgnoreFailed = false;
    gCard.mIgnoreForeign = false;
    gCard.mIgnoreOther = false;
    gCard.mNothingLoaded = true;
    gCard.mUseOther = false;
    gCard.mUntilLook = 10;
    gCard.mLooks = 0;
    gCard.mMissed = 0;
    gCard.mPictureFiles[1] = nullptr;
    gCard.mPictureFiles[0] = nullptr;
    MemClear(&gCard.mSave, sizeof(CardSave));
    gCard.mFile = static_cast<CardFile*>(HeapAlloc(CardFile::kSize, 0));
    MemClear(gCard.mFile, CardFile::kSize);
    gCard.mWork = HeapAlloc(kWorkSize, 0);
    MemClear(gCard.mWork, kWorkSize);
    const u64 now = OSGetTime();
    gCard.mStamp.mTime[0] = ByteAt(now, 0);
    gCard.mStamp.mTime[1] = ByteAt(now, 1);
    gCard.mStamp.mTime[2] = ByteAt(now, 2);
    gCard.mStamp.mTime[3] = ByteAt(now, 3);
    gCard.mStamp.mTime[4] = ByteAt(now, 4);
    gCard.mStamp.mTime[5] = ByteAt(now, 5);
    gCard.mStamp.mTime[6] = ByteAt(now, 6);
    gCard.mStamp.mTime[7] = ByteAt(now, 7);
    gCard.mStamp.mSaves[0] = 0;
    gCard.mStamp.mSaves[1] = 0;
    gCard.mStamp.mSaves[2] = 0;
    gCard.mStamp.mSaves[3] = 0;
    gCard.mIcon = nullptr;
    fn_7FD59D30("overlays/memcard", 0, 0, 0, 8, reinterpret_cast<FileLoaded>(CardIconLoaded), 0);
    fn_7FD59D30("overlays/mcTexA", 0, 0, 1, 0, CardPictureLoaded, 0);
    fn_7FD59D30("overlays/mcTexB", 0, 0, 1, 0, CardPictureLoaded, 1);
    CARDInit();
    gCard.mJobs = MessageQueueCreate(0x40);
    gCard.x0fd0_ = MessageQueueCreate(0x40);
    ThreadStart(ThreadCreate(2, 0x4000, 10, reinterpret_cast<Thread::Entry>(CardThread)), nullptr);
    gCardReady = true;
}

s32 CardGetStatus() {
    if (!gCardReady) return kStatusFine;
    if (--gCard.mUntilLook <= 0) {
        if (gCard.mLooks == 0) {
            static CardJob look;
            gCard.mLooks++;
            look.mKind = CardJob::kLook;
            look.mKeep = true;
            MessageQueueSend(gCard.mJobs, &look, kSendWait);
        }
        gCard.mUntilLook = kLookEvery;
    }
    return gCard.mStatus;
}

bool CardBusy() { return gCard.mBusy > 0; }

s32 CardGetSlot() {
    const s32* slot = &gCard.mSaveSlot;
    return *slot >= 0 ? *slot : gCard.mSlot;
}

void CardSetData(const void* data, u32 size, u8 version) {
    MemClear(&gCard.mSave, sizeof(CardSave));
    MemCopy(gCard.mSave.mData, data, size);
    gCard.mSave.mSum = adler32(0, nullptr, 0);
    gCard.mSave.mSum = adler32(gCard.mSave.mSum, gCard.mSave.mData, CardSave::kDataSize);
    gCard.mSave.mSize = size;
    gCard.mSave.mVersion = version;
    MemCopy(&gCard.mSave.mStamp, &gCard.mStamp, sizeof(CardStamp));
}

void CardLoad(CardLoaded loaded, void* argument) {
    gCard.mStatus = kStatusWorking;
    CardJob* job = static_cast<CardJob*>(HeapAlloc(sizeof(CardJob), kHeapPaged));
    job->mKind = CardJob::kLoad;
    job->mKeep = false;
    job->mLoaded = loaded;
    job->mArgument = argument;
    MessageQueueSend(gCard.mJobs, job, kSendWait);
}

void CardStartSave() {
    gCard.mSaving = true;
    gCard.mStatus = kStatusWorking;
    CardJob* job = static_cast<CardJob*>(HeapAlloc(sizeof(CardJob), kHeapPaged));
    job->mKind = CardJob::kSave;
    job->mKeep = false;
    MessageQueueSend(gCard.mJobs, job, kSendWait);
}

void CardStartFormat() {
    gCard.mStatus = kStatusWorking;
    CardJob* job = static_cast<CardJob*>(HeapAlloc(sizeof(CardJob), kHeapPaged));
    job->mKind = CardJob::kFormat;
    job->mKeep = false;
    MessageQueueSend(gCard.mJobs, job, kSendWait);
}

void CardUseOther() {
    if (gCard.mStatus != kStatusWorking) gCard.mStatus = kStatusFine;
    gCard.mUseOther = true;
}

void CardIgnore() {
    gCard.mIgnoreNoCard = true;
    gCard.mNothingLoaded = false;
    switch (gCard.mStatus) {
        case kStatusFailed: gCard.mIgnoreFailed = true; break;
        case kStatusForeign: gCard.mIgnoreForeign = true; break;
        case kStatusOther: gCard.mIgnoreOther = true; break;
    }
    if (gCard.mStatus != kStatusWorking) gCard.mStatus = kStatusFine;
}

bool CardNothingLoaded() { return gCard.mNothingLoaded; }

bool CardSaving() { return gCard.mSaving; }

GXTexObj* CardGetPicture(u16* width, u16* height) {
    const s32 slot = gCard.mSlot <= 0 ? 0 : 1;
    if (!gCardReady || !gCard.mPictureFiles[slot]) return nullptr;
    if (width) *width = gCard.mPictureFiles[slot]->mWidth;
    if (height) *height = gCard.mPictureFiles[slot]->mHeight;
    return &gCard.mPictures[slot];
}

void CardIconLoaded(void* data) { gCard.mIcon = data; }

void CardPictureLoaded(void* data, u32, u32 slot) {
    gCard.mPictureFiles[slot] = static_cast<PictureFile*>(data);
    fn_7FCC9840(&gCard.mPictures[slot], nullptr, gCard.mPictureFiles[slot], gCard.mPictureFiles[slot]->mColors, true);
}

void CardBuildFile(CardFile* file) {
    while (!gCard.mIcon) fn_8003C448();
    MemSet(file, 0, CardFile::kSize);
    MemCopy(file->mPictures, gCard.mIcon, 0x3000);
    u16* color = file->mPalette;
    for (int i = 0; i < 0x100; i++) {       // black becomes transparent
        if (*color == 0x8000) *color = 0;
        color++;
    }
    StrCopy(file->mTitle, "Star Wars: Rogue Leader");
    StrCopy(file->mText, "Save Data");
    MemCopy(&file->mSave, &gCard.mSave, sizeof(CardSave));
    MemCopy(&file->mCopy, &gCard.mSave, sizeof(CardSave));
}

bool CardReadFile() {
    const CardSave* save;
    int i;
    for (i = 0; i < 2; i++) {
        if (i == 0) {
            save = &gCard.mFile->mSave;
        } else {
            save = &gCard.mFile->mCopy;
        }
        u32 sum = adler32(0, nullptr, 0);
        sum = adler32(sum, save->mData, CardSave::kDataSize);
        if (sum == save->mSum) break;
    }
    if (i >= 2) return false;
    if (save->mVersion != gCard.mSave.mVersion || save->mSize != gCard.mSave.mSize) return false;
    MemCopy(&gCard.mSave, save, sizeof(CardSave));
    MemCopy(&gCard.mStamp, &save->mStamp, sizeof(CardStamp));
    return true;
}

s32 CardIsSame() {
    const CardSave* save;
    int i;
    for (i = 0; i < 2; i++) {
        if (i == 0) {
            save = &gCard.mFile->mSave;
        } else {
            save = &gCard.mFile->mCopy;
        }
        u32 sum = adler32(0, nullptr, 0);
        sum = adler32(sum, save->mData, CardSave::kDataSize);
        if (sum == save->mSum) break;
    }
    if (i >= 2 || save->mVersion != gCard.mSave.mVersion || save->mSize != gCard.mSave.mSize) return -1;
    if (MemCompare(&save->mStamp, &gCard.mStamp, sizeof(CardStamp)) == 0) return 1;
    return 0;
}

s32 CardFormatSlot() {
    s32 megabits, sectorSize;
    if (gCard.mSlot < 0) return kCardOk;
    s32 result = CARDProbeEx(gCard.mSlot, &megabits, &sectorSize);
    if (result == kCardReady && sectorSize != kSectorSize) return kCardNoMemoryCard;
    if (result == kCardNoCard) return kCardGone;
    if (result != kCardReady) return kCardNoMemoryCard;
    void* work = gCard.mWork;
    result = CARDMount(gCard.mSlot, work, nullptr);
    switch (result) {
        case kCardReady:
        case kCardBroken:
        case kCardEncoding:
            gCard.mBusy++;
            result = CARDFormat(gCard.mSlot);
            CARDUnmount(gCard.mSlot);
            gCard.mBusy--;
            break;
        case kCardNoFile:
        case kCardFatal:
            break;
    }
    if (result != kCardReady) return kCardNoMemoryCard;
    return kCardOk;
}

// Counts one more save.
static inline void NextStamp(CardStamp* stamp) {
    u32 saves;
    u8* bytes = reinterpret_cast<u8*>(&saves);
    for (int i = 0; i < 4; i++) bytes[i] = stamp->mSaves[i];
    saves++;
    for (int i = 0; i < 4; i++) stamp->mSaves[i] = bytes[i];
}
s32 CardWriteFile(s32 slot, bool create) {
    s32 megabits, sectorSize;
    CARDFileInfo file;
    CARDStat stat;
    s32 result = kCardOk;
    gCard.mSlot = slot;
    void* work = gCard.mWork;
    s32 error = CARDProbeEx(slot, &megabits, &sectorSize);
    if (error == kCardReady && sectorSize != kSectorSize) {
        result = kCardNoMemoryCard;
    } else if (error == kCardNoCard) {
        result = kCardGone;
    } else if (error != kCardReady) {
        result = kCardFailed;
    } else {
        error = CARDMount(slot, work, nullptr);
        if (error == kCardEncoding) {
            result = kCardForeign;
        } else if (error == kCardBroken || error == kCardReady) {
            gCard.mBusy++;
            error = CARDCheck(slot);
            if (error == kCardBroken) {
                result = kCardDamaged;
            } else if (error != kCardReady) {
                result = kCardFailed;
            } else {
                error = CARDOpen(slot, "RogueLeader", &file);
                if (error == kCardNoFile) {
                    if (create) error = CARDCreate(slot, "RogueLeader", CardFile::kSize, &file);
                    if (error != kCardReady) {
                        if (error == kCardNoSpace) {
                            result = kCardFull;
                        } else {
                            result = kCardFailed;
                        }
                    }
                }
                if (error == kCardReady && result == kCardOk) {
                    NextStamp(&gCard.mStamp);
                    MemCopy(&gCard.mSave.mStamp, &gCard.mStamp, sizeof(CardStamp));
                    CardBuildFile(gCard.mFile);
                    DCFlushRange(gCard.mFile, CardFile::kSize);
                    error = CARDWrite(&file, gCard.mFile, CardFile::kSize, 0);
                    if (error == kCardReady) {
                        if (CARDGetStatus(slot, file.mNumber, &stat) == kCardReady) {
                            stat.mCommentAt = 0;
                            stat.mIconAt = 0x40;
                            stat.mBannerFormat = (stat.mBannerFormat & ~3) | 1;
                            stat.mBannerFormat = stat.mBannerFormat & ~4;
                            for (int i = 0; i < 8; i++) {
                                stat.mIconFormat = (stat.mIconFormat & ~(3 << 2 * i)) | (1 << 2 * i);
                                stat.mIconSpeed = (stat.mIconSpeed & ~(3 << 2 * i)) | (1 << 2 * i);
                            }
                            if (CARDSetStatus(slot, file.mNumber, &stat) != kCardReady) {
                                result = kCardFailed;
                            } else {
                                gCard.mSaving = false;
                            }
                        } else {
                            result = kCardFailed;
                        }
                    } else if (error != kCardReady) {
                        result = kCardFailed;
                    }
                }
            }
            CARDUnmount(slot);
            gCard.mBusy--;
        }
    }
    return result;
}

s32 CardCheckSlot(s32 slot, bool create, bool load, bool needsCard) {
    s32 megabits, sectorSize;
    CARDFileInfo file;
    s32 bytes, files;
    s32 state, result;
    void* work;
    CardFile* data;
    bool again;
    bool mounted;               // the game's own mistake: not set when the card is gone at the first try
    int tries = 0;
    result = kCardGone;
    state = kCardGone;
    gCard.mSlot = slot;
    work = gCard.mWork;
    data = gCard.mFile;
    for (; state == kCardGone && tries < 3; tries++) {
        bool damaged = false;
        again = false;
        s32 error = CARDProbeEx(slot, &megabits, &sectorSize);
        if (error == kCardReady && sectorSize != kSectorSize) {
            result = kCardNoMemoryCard;
            state = kCardNoMemoryCard;
        } else if (error == kCardNoCard) {
            if (!needsCard) break;
            again = true;
        } else if (error != kCardReady) {
            again = true;
        } else {
            switch (CARDMount(slot, work, nullptr)) {
                case kCardBusy:
                case kCardWrongDevice:
                case kCardNoCard:
                case kCardIoError:
                case kCardFatal:
                    result = kCardNoMemoryCard;
                    again = true;
                    break;
                case kCardEncoding:
                    result = kCardForeign;
                    state = kCardForeign;
                    mounted = true;
                    break;
                case kCardReady:
                case kCardBroken:
                    mounted = true;
                    error = CARDCheck(slot);
                    if (error == kCardBroken) {
                        damaged = true;
                    } else if (error != kCardReady) {
                        damaged = true;
                    } else {
                        switch (CARDOpen(slot, "RogueLeader", &file)) {
                            case kCardBusy:
                            case kCardNoCard:
                            case kCardBroken:
                            case kCardNoPermission:
                            case kCardFatal:
                                again = true;
                                break;
                            case kCardReady:
                                result = kCardOk;
                                state = kCardOk;
                                break;
                            case kCardNoFile:
                                result = kCardNoSave;
                                state = kCardNoSave;
                                break;
                        }
                    }
                    break;
            }
            if (damaged) {
                result = kCardDamaged;
                state = kCardDamaged;
            }
        }

        if (state == kCardOk) {
            gCard.mBusy++;
            switch (CARDRead(&file, data, CardFile::kSize, 0)) {
                case kCardBusy:
                case kCardNoCard:
                case kCardNoFile:
                case kCardIoError:
                case kCardNoPermission:
                case kCardCanceled:
                case kCardFatal:
                    CARDClose(&file);
                    again = true;
                    result = kCardGone;
                    state = kCardGone;
                    break;
                case kCardLimit:
                    CARDClose(&file);
                    CARDDelete(slot, "RogueLeader");
                    again = true;
                    result = kCardGone;
                    state = kCardGone;
                    break;
                case kCardReady:
                    if (load) {
                        if (!CardReadFile()) {
                            result = kCardNoSave;
                            state = kCardNoSave;
                        } else {
                            result = kCardOk;
                            state = kCardOk;
                        }
                    } else if (!gCard.mUseOther) {
                        if (CardIsSame() == 0) {
                            result = kCardOther;
                            state = kCardOther;
                        }
                    }
                    CARDClose(&file);
                    if (state != kCardOk && state != kCardOther) CARDDelete(slot, "RogueLeader");
                    break;
                default:
                    again = true;
                    result = kCardGone;
                    state = kCardGone;
                    break;
            }
            gCard.mBusy--;
        } else if (state == kCardNoSave) {
            if (CARDFreeBlocks(slot, &bytes, &files) != kCardReady) {
                again = true;
                result = kCardGone;
                state = kCardGone;
            } else if (files < 1 || u32(bytes) < CardFile::kSize) {
                result = kCardFull;
                state = kCardFull;
            }
        }
        if (mounted) CARDUnmount(0);    // a mistake as well: always the first slot
        if (again) {
            for (int i = 0; i < 5; i++) fn_8003C448();
        }
    }
    if (state == kCardNoSave && create) return CardWriteFile(slot, true);
    return result;
}

s32 CardFindSlot(bool load) {
    s32 results[2];
    volatile s32 ranks[2];
    int i = gCard.mSaveSlot < 0 ? 0 : gCard.mSaveSlot;
    ranks[0] = ranks[1] = 1000;
    for (; i < 2; i++) {
        results[i] = CardCheckSlot(i, false, load, true);
        switch (results[i]) {
            case kCardOk: ranks[i] = 0; break;
            case kCardNoSave: ranks[i] = 1; break;
            case kCardGone: ranks[i] = 20; break;
            case kCardFull: ranks[i] = 8; break;
            case kCardDamaged: ranks[i] = 8; break;
            case kCardForeign: ranks[i] = 8; break;
            case kCardFailed: ranks[i] = 10; break;
            case kCardNoMemoryCard: ranks[i] = 10; break;
            case kCardOther: ranks[i] = 1; break;
            default: ranks[i] = 10; break;
        }
        if (ranks[i] == 0 || gCard.mSaveSlot >= 0) break;
    }
    s32 best;
    if (ranks[0] <= ranks[1]) {
        best = 0;
    } else {
        best = 1;
    }
    gCard.mSlot = best;
    if (ranks[0] >= 20 && ranks[1] >= 20) gCard.mSlot = -1;
    if (ranks[best] == 0 && gCard.mSaveSlot < 0) gCard.mSaveSlot = best;
    const s32& result = results[best];
    if (result == kCardNoSave) return CardCheckSlot(best, true, false, true);
    return result;
}

void CardDoLoad(const CardJob* job) {
    gCard.mStatus = kStatusWorking;
    const s32 result = CardFindSlot(true);
    switch (result) {
        case kCardOk: gCard.mStatus = kStatusFine; break;
        case kCardNoMemoryCard: gCard.mStatus = gCard.mIgnoreNoCard ? kStatusFine : kStatusNoMemoryCard; break;
        case kCardGone: gCard.mStatus = gCard.mIgnoreNoCard ? kStatusFine : kStatusNoCard; break;
        case kCardFull: gCard.mStatus = gCard.mIgnoreNoCard ? kStatusFine : kStatusFull; break;
        case kCardDamaged: gCard.mStatus = gCard.mIgnoreFailed ? kStatusFine : kStatusFailed; break;
        case kCardForeign: gCard.mStatus = gCard.mIgnoreForeign ? kStatusFine : kStatusForeign; break;
        case kCardOther: gCard.mStatus = gCard.mIgnoreOther ? kStatusFine : kStatusOther; break;
        case kCardFailed: gCard.mStatus = kStatusFailed; break;
        case kCardNoSave: break;
    }
    if (result == kCardOk && job->mLoaded) {
        gCard.mNothingLoaded = false;
        job->mLoaded(gCard.mSave.mData, job->mArgument);
    }
}

void CardDoSave() {
    s32 result = CardFindSlot(false);
    if (result == kCardOk || result == kCardNoSave) result = CardWriteFile(gCard.mSlot, true);
    switch (result) {
        case kCardOk: gCard.mStatus = kStatusFine; break;
        case kCardNoMemoryCard: gCard.mStatus = gCard.mIgnoreNoCard ? kStatusFine : kStatusNoMemoryCard; break;
        case kCardGone: gCard.mStatus = gCard.mIgnoreNoCard ? kStatusFine : kStatusNoCard; break;
        case kCardFull: gCard.mStatus = gCard.mIgnoreNoCard ? kStatusFine : kStatusFull; break;
        case kCardDamaged: gCard.mStatus = gCard.mIgnoreFailed ? kStatusFine : kStatusFailed; break;
        case kCardForeign: gCard.mStatus = gCard.mIgnoreForeign ? kStatusFine : kStatusForeign; break;
        case kCardOther: gCard.mStatus = gCard.mIgnoreOther ? kStatusFine : kStatusOther; break;
        case kCardFailed: gCard.mStatus = kStatusFailed; break;
        case kCardNoSave: break;
    }
    if (result == kCardOk && gCard.mSaveSlot < 0) gCard.mSaveSlot = gCard.mSlot;
    gCard.mUseOther = false;
}

void* CardThread() {
    for (;;) {
        CardJob* job = static_cast<CardJob*>(MessageQueueReceive(gCard.mJobs));
        switch (job->mKind) {
            case CardJob::kLoad: CardDoLoad(job); break;
            case CardJob::kSave: CardDoSave(); break;
            case CardJob::kFormat:
                switch (CardFormatSlot()) {
                    case kCardOk: gCard.mStatus = kStatusFine; break;
                    case kCardNoMemoryCard: gCard.mStatus = kStatusNoMemoryCard; break;
                    case kCardGone: gCard.mStatus = kStatusNoCard; break;
                    case kCardFailed: gCard.mStatus = kStatusFailed; break;
                }
                break;
            case CardJob::kLook: {
                s32 megabits, sectorSize;
                const s32 first = CARDProbeEx(0, &megabits, &sectorSize);
                const s32 second = CARDProbeEx(1, &megabits, &sectorSize);
                bool gone = false;
                if (gCard.mSaveSlot == 0 && first == kCardNoCard && ++gCard.mMissed == 4) {
                    gone = true;
                } else if (gCard.mSaveSlot == 1 && second == kCardNoCard && ++gCard.mMissed == 4) {
                    gone = true;
                } else if (gCard.mSaveSlot == 0 && first != kCardNoCard) {
                    gCard.mMissed = 0;
                } else if (gCard.mSaveSlot == 1 && second != kCardNoCard) {
                    gCard.mMissed = 0;
                }
                if (gone) {         // ask again about what the player had chosen to ignore
                    gCard.mIgnoreFailed = false;
                    gCard.mIgnoreForeign = false;
                    gCard.mIgnoreNoCard = false;
                    gCard.mIgnoreOther = false;
                }
                gCard.mLooks--;
                break;
            }
        }
        if (!job->mKeep) HeapFree(job);
    }
}
