#include "Sdk/EXI.hpp"
#include "Sdk/OSReset.hpp"

// The console's settings, in the chip with the clock. A copy in memory is changed and then written from the first changed
// byte on; when the bus is taken, that happens as soon as it is free.

const u32 kSramSize = 64;
enum { kClockDevice = 1, kClockFrequency = 3 };

struct Sram {
    u8 mBytes[kSramSize];
    u32 mUnwritten;                 // +0x40: from this byte on; 64 if all is written
    BOOL mEnabled;                  // +0x44: whether interrupts were on before it was taken
    BOOL mTaken;                    // +0x48
    BOOL mWritten;                  // +0x4C
    void (*mCallback)();            // +0x50: nothing uses it
};
CHECK_OFFSETOF(Sram, mWritten, 0x4C);

Sram gSram;

BOOL SramWrite(void* from, u32 offset, u32 size);

void SramWritten(s32 channel, OSContext* context) {
    gSram.mWritten = SramWrite(gSram.mBytes + gSram.mUnwritten, gSram.mUnwritten, kSramSize - gSram.mUnwritten);
    if (gSram.mWritten) gSram.mUnwritten = kSramSize;
}

static inline BOOL SramRead(void* to) {
    DCInvalidateRange(reinterpret_cast<u32>(to), kSramSize);
    if (!EXILock(0, kClockDevice, nullptr)) return false;
    if (!EXISelect(0, kClockDevice, kClockFrequency)) {
        EXIUnlock(0);
        return false;
    }
    u32 command = 0x20000100;
    BOOL failed = !EXIImm(0, &command, 4, kEXIWrite, nullptr);
    failed |= !EXISync(0);
    failed |= !EXIDma(0, to, kSramSize, kEXIRead, nullptr);
    failed |= !EXISync(0);
    failed |= !EXIDeselect(0);
    EXIUnlock(0);
    return !failed;
}

BOOL SramWrite(void* from, u32 offset, u32 size) {
    if (!EXILock(0, kClockDevice, SramWritten)) return false;
    if (!EXISelect(0, kClockDevice, kClockFrequency)) {
        EXIUnlock(0);
        return false;
    }
    offset <<= 6;
    u32 command = (offset + 0x100) | 0xA0000000;
    BOOL failed = !EXIImm(0, &command, 4, kEXIWrite, nullptr);
    failed |= !EXISync(0);
    failed |= !EXIImmEx(0, from, size, kEXIWrite);
    failed |= !EXIDeselect(0);
    EXIUnlock(0);
    return !failed;
}

void OSInitSram() {
    gSram.mTaken = gSram.mEnabled = false;
    gSram.mWritten = SramRead(gSram.mBytes);
    gSram.mUnwritten = kSramSize;
}

static inline void* SramLock(u32 offset) {
    const BOOL enabled = OSDisableInterrupts();
    if (gSram.mTaken) {
        OSRestoreInterrupts(enabled);
        return nullptr;
    }
    gSram.mEnabled = enabled;
    gSram.mTaken = true;
    return gSram.mBytes + offset;
}

OSSram* OSLockSram() { return static_cast<OSSram*>(SramLock(0)); }

OSSramEx* OSLockSramEx() { return static_cast<OSSramEx*>(SramLock(sizeof(OSSram))); }

BOOL SramUnlock(BOOL changed, u32 offset) {
    if (changed) {
        if (offset == 0) {
            OSSram* const sram = reinterpret_cast<OSSram*>(gSram.mBytes);
            if ((sram->mFlags & 3u) > 2) sram->mFlags &= ~3;
            sram->mSum = sram->mSumOfInverse = 0;
            for (u16* p = reinterpret_cast<u16*>(&sram->mCounterBias); p < reinterpret_cast<u16*>(gSram.mBytes + sizeof(OSSram));
                 p++) {
                sram->mSum += *p;
                sram->mSumOfInverse += ~*p;
            }
        }
        if (offset < gSram.mUnwritten) gSram.mUnwritten = offset;
        gSram.mWritten = SramWrite(gSram.mBytes + gSram.mUnwritten, gSram.mUnwritten, kSramSize - gSram.mUnwritten);
        if (gSram.mWritten) gSram.mUnwritten = kSramSize;
    }
    gSram.mTaken = false;
    OSRestoreInterrupts(gSram.mEnabled);
    return gSram.mWritten;
}

BOOL OSUnlockSram(BOOL changed) { return SramUnlock(changed, 0); }

BOOL OSUnlockSramEx(BOOL changed) { return SramUnlock(changed, sizeof(OSSram)); }

BOOL OSSyncSram() { return gSram.mWritten; }

u32 OSGetSoundMode() {
    const OSSram* const sram = OSLockSram();
    const u32 mode = (sram->mFlags & OSSram::kStereo) ? 1 : 0;
    OSUnlockSram(false);
    return mode;
}

u32 OSGetProgressiveMode() {
    const OSSram* const sram = OSLockSram();
    const u32 mode = (sram->mFlags & OSSram::kProgressive) ? 1 : 0;
    OSUnlockSram(false);
    return mode;
}

void OSSetProgressiveMode(u32 on) {
    on <<= 7;
    on &= OSSram::kProgressive;
    OSSram* const sram = OSLockSram();
    if (on == (sram->mFlags & OSSram::kProgressive)) {
        OSUnlockSram(false);
        return;
    }
    sram->mFlags &= ~OSSram::kProgressive;
    sram->mFlags |= on;
    OSUnlockSram(true);
}
