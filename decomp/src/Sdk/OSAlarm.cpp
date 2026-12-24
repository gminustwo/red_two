#include "Sdk/OSThread.hpp"
#include "Sdk/SaveRegisters.hpp"

struct OSAlarmQueue {
    OSAlarm* mFirst;                    // sorted by time
    OSAlarm* mLast;
};

extern OSAlarmQueue gAlarmQueue;

enum { kDecrementerException = 8 };

void AlarmDecrementerException(u8 exception, OSContext* context);

// Lets the decrementer run out when the alarm is due.
static inline void SetTimer(OSAlarm* alarm) {
    const s64 left = alarm->mTime - OSGetTime();
    if (left < 0)
        PPCMtdec(0);
    else if (left < 0x80000000LL)
        PPCMtdec(u32(left));
    else
        PPCMtdec(0x7FFFFFFF);
}

void OSInitAlarm() {
    if (OSGetExceptionHandler(kDecrementerException) != AlarmDecrementerException) {
        gAlarmQueue.mFirst = gAlarmQueue.mLast = nullptr;
        OSSetExceptionHandler(kDecrementerException, AlarmDecrementerException);
    }
}

void OSCreateAlarm(OSAlarm* alarm) { alarm->mHandler = nullptr; }

void AlarmInsert(OSAlarm* alarm, s64 time, OSAlarmHandler handler) {
    OSAlarm* next;
    OSAlarm* prev;

    if (0 < alarm->mPeriod) {
        const s64 now = OSGetTime();
        time = alarm->mStart;
        if (alarm->mStart < now) time += alarm->mPeriod * ((now - alarm->mStart) / alarm->mPeriod + 1);
    }
    alarm->mHandler = handler;
    alarm->mTime = time;

    for (next = gAlarmQueue.mFirst; next; next = next->mNext) {
        if (next->mTime <= time) continue;
        alarm->mPrev = next->mPrev;
        next->mPrev = alarm;
        alarm->mNext = next;
        prev = alarm->mPrev;
        if (prev) {
            prev->mNext = alarm;
        } else {
            gAlarmQueue.mFirst = alarm;
            SetTimer(alarm);
        }
        return;
    }
    alarm->mNext = nullptr;
    prev = gAlarmQueue.mLast;
    gAlarmQueue.mLast = alarm;
    alarm->mPrev = prev;
    if (prev) {
        prev->mNext = alarm;
    } else {
        gAlarmQueue.mFirst = gAlarmQueue.mLast = alarm;
        SetTimer(alarm);
    }
}

void OSSetAlarm(OSAlarm* alarm, s64 ticks, OSAlarmHandler handler) {
    const BOOL enabled = OSDisableInterrupts();
    alarm->mPeriod = 0;
    AlarmInsert(alarm, OSGetTime() + ticks, handler);
    OSRestoreInterrupts(enabled);
}

void OSSetAbsAlarm(OSAlarm* alarm, s64 time, OSAlarmHandler handler) {
    const BOOL enabled = OSDisableInterrupts();
    alarm->mPeriod = 0;
    AlarmInsert(alarm, time, handler);
    OSRestoreInterrupts(enabled);
}

void OSCancelAlarm(OSAlarm* alarm) {
    const BOOL enabled = OSDisableInterrupts();
    if (!alarm->mHandler) {
        OSRestoreInterrupts(enabled);
        return;
    }
    OSAlarm* const next = alarm->mNext;
    if (!next)
        gAlarmQueue.mLast = alarm->mPrev;
    else
        next->mPrev = alarm->mPrev;
    if (alarm->mPrev) {
        alarm->mPrev->mNext = next;
    } else {
        gAlarmQueue.mFirst = next;
        if (next) SetTimer(next);
    }
    alarm->mHandler = nullptr;
    OSRestoreInterrupts(enabled);
}

void AlarmExpire(u8 exception, OSContext* context) {
    const s64 now = OSGetTime();
    OSAlarm* const alarm = gAlarmQueue.mFirst;
    if (!alarm) OSLoadContext(context);
    if (now < alarm->mTime) {
        SetTimer(alarm);
        OSLoadContext(context);
    }

    OSAlarm* const next = alarm->mNext;
    gAlarmQueue.mFirst = next;
    if (!next)
        gAlarmQueue.mLast = nullptr;
    else
        next->mPrev = nullptr;

    const OSAlarmHandler handler = alarm->mHandler;
    alarm->mHandler = nullptr;
    if (0 < alarm->mPeriod) AlarmInsert(alarm, 0, handler);
    if (gAlarmQueue.mFirst) SetTimer(gAlarmQueue.mFirst);

    OSDisableScheduler();
    handler(alarm, context);
    OSEnableScheduler();
    OSReschedule();
    OSLoadContext(context);
}

#ifdef __MWERKS__
asm void AlarmDecrementerException(register u8 exception, register OSContext* context) {
    nofralloc
    SAVE_REGISTERS(context)
    b AlarmExpire
}
#else
void AlarmDecrementerException(u8 exception, OSContext* context) { AlarmExpire(exception, context); }   // a stand-in: saves nothing
#endif
