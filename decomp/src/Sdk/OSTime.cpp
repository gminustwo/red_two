#include "Sdk/OSTime.hpp"

enum { kDaysPerYear = 365, kDaysPerWeek = 7, kMonths = 12, kSecondsPerDay = 86400, kDaysTo2000 = 0xB2575 };

// The test runs have no time base of their own: these two were compared by their instructions only.
#ifdef __MWERKS__
asm s64 OSGetTime() {
    nofralloc
again:
    mftbu r3
    mftb r4, 268
    mftbu r5
    cmpw r3, r5
    bne again
    blr
}

asm u32 OSGetTick() {
    nofralloc
    mftb r3, 268
    blr
}
#else
u32 OSGetTick() {
    u32 low;
    asm volatile("mftb %0" : "=r"(low));
    return low;
}

s64 OSGetTime() {
    u32 high, low, again;
    do {
        asm volatile("mftbu %0" : "=r"(high));
        low = OSGetTick();
        asm volatile("mftbu %0" : "=r"(again));
    } while (high != again);
    return s64(u64(high) << 32 | low);
}
#endif

s64 OSGetSystemTime() {
    s64* correction = reinterpret_cast<s64*>(0x800030D8);
    const BOOL enabled = OSDisableInterrupts();
    const s64 time = *correction + OSGetTime();
    OSRestoreInterrupts(enabled);
    return time;
}

// The days of the year before each month
s32 sYearDays[kMonths] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
s32 sLeapYearDays[kMonths] = {0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335};

static inline BOOL IsLeapYear(s32 year) { return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0; }

static inline s32 LeapDaysBefore(s32 year) {
    if (year < 1) return 0;
    return (year + 3) / 4 - (year - 1) / 100 + (year - 1) / 400;
}

// Days since the first of January of the year 0
#ifdef __MWERKS__
#pragma auto_inline off
#endif
void DaysToDate(s32 days, OSCalendarTime* out) {
    out->mWeekday = (days + 6) % kDaysPerWeek;
    s32 year;
    s32 before;
    for (year = days / kDaysPerYear; days < (before = year * kDaysPerYear + LeapDaysBefore(year)); year--) {}
    days -= before;
    out->mYear = year;
    out->mYearDay = days;
    s32* const months = IsLeapYear(year) ? sLeapYearDays : sYearDays;
    s32 month;
    for (month = kMonths; days < months[--month];) {}
    out->mMonth = month;
    out->mDay = days - months[month] + 1;
}

#ifdef __MWERKS__
#pragma auto_inline on
#endif
void OSTicksToCalendarTime(s64 time, OSCalendarTime* out) {
    s32 seconds;
    s32 days;
    s64 rest = time % TICKS_PER_SECOND;
    if (rest < 0) rest += TICKS_PER_SECOND;
    out->mMicroseconds = s32(rest * 8 / (TICKS_PER_SECOND / 125000) % 1000);
    out->mMilliseconds = s32(rest / (TICKS_PER_SECOND / 1000) % 1000);
    time -= rest;
    days = s32(time / TICKS_PER_SECOND / kSecondsPerDay + kDaysTo2000);
    seconds = s32(time / TICKS_PER_SECOND % kSecondsPerDay);
    if (seconds < 0) {
        days--;
        seconds += kSecondsPerDay;
    }
    DaysToDate(days, out);
    out->mHour = seconds / 60 / 60;
    out->mMinute = seconds / 60 % 60;
    out->mSecond = seconds % 60;
}
