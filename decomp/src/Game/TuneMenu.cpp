#include "Game/TuneMenu.hpp"

#include "Engine/Math.hpp"
#include "Engine/Vec.hpp"
#include "Game/Controls.hpp"
#include "Game/Game.hpp"

TuneItem* sTuneChosen;
s32 sTuneLine;                      // in the list of all that is shown
s32 sTuneScroll;                    // how many lines to go on at the next update

const f32 kStickRepeat = 10.0f;     // faster than a button

bool TuneRaise(TuneItem* item, f32 steps) {
    bool changed = false;
    if (item->mFixed) return false;
    switch (item->mKind) {
        case TuneItem::kS8:
        case TuneItem::kS16:
        case TuneItem::kS32: {
            s32 step = fn_7FC8F94C(0.5f + item->mInt.mStep * steps);
            if (!step) step = 1;
            const s32 old = item->mKind == TuneItem::kS32 ? *item->mS32 : item->mKind == TuneItem::kS16 ? *item->mS16 : item->mKind == TuneItem::kS8 ? *item->mS8 : 0;
            s32 value = old;
            if (value < item->mInt.mMax) value = old + step;
            if (value >= item->mInt.mMax) value = item->mInt.mMax;
            changed = old != value;
            if (item->mKind == TuneItem::kS32)
                *item->mS32 = value;
            else if (item->mKind == TuneItem::kS16)
                *item->mS16 = value;
            else if (item->mKind == TuneItem::kS8)
                *item->mS8 = value;
            break;
        }
        case TuneItem::kU8:
        case TuneItem::kU16:
        case TuneItem::kU32: {
            s32 step = fn_7FC8F94C(0.5f + item->mUnsigned.mStep * steps);
            if (!step) step = 1;
            const u32 old = item->mKind == TuneItem::kU32 ? *item->mU32 : item->mKind == TuneItem::kU16 ? *item->mU16 : item->mKind == TuneItem::kU8 ? *item->mU8 : 0;
            u32 value = old;
            if (value < item->mUnsigned.mMax) value = old + step;
            if (value >= item->mUnsigned.mMax) value = item->mUnsigned.mMax;
            changed = old != value;
            if (item->mKind == TuneItem::kU32)
                *item->mU32 = value;
            else if (item->mKind == TuneItem::kU16)
                *item->mU16 = value;
            else if (item->mKind == TuneItem::kU8)
                *item->mU8 = value;
            break;
        }
        case TuneItem::kF32: {
            const f32 old = *item->mF32;
            f32 value = old;
            if (value < item->mFloat.mMax) value = old + item->mFloat.mStep * steps;
            if (value >= item->mFloat.mMax) value = item->mFloat.mMax;
            *item->mF32 = value;
            changed = old != value;
            break;
        }
        case TuneItem::kBit: {
            const u32 old = *item->mU32;
            const u32 value = old | 1 << item->mBit;
            *item->mU32 = value;
            changed = old != value;
            break;
        }
        case TuneItem::kBool: {
            changed = *item->mU8 == 0;
            *item->mU8 = 1;
            break;
        }
        case TuneItem::kFunction:
            if (item->mFunction) changed = item->mFunction(item, TuneItem::kRaise, 0);
            break;
    }
    if (changed) {
        for (TuneItem* i = item; i; i = i->mParent) i->mChanged = gGame.mFrame;
    }
    return changed;
}

bool TuneLower(TuneItem* item, f32 steps) {
    bool changed = false;
    if (item->mFixed) return false;
    switch (item->mKind) {
        case TuneItem::kS8:
        case TuneItem::kS16:
        case TuneItem::kS32: {
            s32 step = fn_7FC8F94C(0.5f + item->mInt.mStep * steps);
            if (!step) step = 1;
            const s32 old = item->mKind == TuneItem::kS32 ? *item->mS32 : item->mKind == TuneItem::kS16 ? *item->mS16 : item->mKind == TuneItem::kS8 ? *item->mS8 : 0;
            s32 value = old;
            if (value > item->mInt.mMin) value = old - step;
            if (value <= item->mInt.mMin) value = item->mInt.mMin;
            changed = old != value;
            if (item->mKind == TuneItem::kS32)
                *item->mS32 = value;
            else if (item->mKind == TuneItem::kS16)
                *item->mS16 = value;
            else if (item->mKind == TuneItem::kS8)
                *item->mS8 = value;
            break;
        }
        case TuneItem::kU8:
        case TuneItem::kU16:
        case TuneItem::kU32: {
            s32 step = fn_7FC8F94C(0.5f + item->mUnsigned.mStep * steps);
            if (!step) step = 1;
            const u32 old = item->mKind == TuneItem::kU32 ? *item->mU32 : item->mKind == TuneItem::kU16 ? *item->mU16 : item->mKind == TuneItem::kU8 ? *item->mU8 : 0;
            u32 value = old;
            if (old > item->mUnsigned.mMin) value = old - step;
            if (old <= item->mUnsigned.mMin + step) value = item->mUnsigned.mMin;
            changed = old != value;
            if (item->mKind == TuneItem::kU32)
                *item->mU32 = value;
            else if (item->mKind == TuneItem::kU16)
                *item->mU16 = value;
            else if (item->mKind == TuneItem::kU8)
                *item->mU8 = value;
            break;
        }
        case TuneItem::kF32: {
            const f32 old = *item->mF32;
            f32 value = old;
            if (value > item->mFloat.mMin) value = old - item->mFloat.mStep * steps;
            if (value <= item->mFloat.mMin) value = item->mFloat.mMin;
            *item->mF32 = value;
            changed = old != value;
            break;
        }
        case TuneItem::kBit: {
            const u32 old = *item->mU32;
            const u32 value = old & ~(1 << item->mBit);
            *item->mU32 = value;
            changed = old != value;
            break;
        }
        case TuneItem::kBool: {
            const u8 old = *item->mU8;
            *item->mU8 = 0;
            changed = old != 0;
            break;
        }
        case TuneItem::kFunction:
            if (item->mFunction) changed = item->mFunction(item, TuneItem::kLower, 0);
            break;
    }
    if (changed) {
        for (TuneItem* i = item; i; i = i->mParent) i->mChanged = gGame.mFrame;
    }
    return changed;
}

bool TuneStickDown(f32 dt) {
    static f32 wait = -1.0f;
    f32 much = 0.0f;
    f32 stick;
    ControlsAxisValue(&stick, kAxisStickY);
    if (ControlsHeld(kPadDown))
        much = 1.0f;
    else if (stick > 0.25f)
        much = kStickRepeat * FAbs(stick);
    else
        wait = -1.0f;
    if (much != 0.0f) {
        if (wait < 0.0f) {
            wait = 1.0f;
            return true;
        }
        if ((wait -= much * dt) <= 0.0f) {
            wait = 0.25f;
            return true;
        }
    }
    return false;
}

bool TuneStickUp(f32 dt) {
    static f32 wait = -1.0f;
    f32 much = 0.0f;
    f32 stick;
    ControlsAxisValue(&stick, kAxisStickY);
    if (ControlsHeld(kPadUp))
        much = 1.0f;
    else if (stick < -0.25f)
        much = kStickRepeat * FAbs(stick);
    else
        wait = -1.0f;
    if (much != 0.0f) {
        if (wait < 0.0f) {
            wait = 1.0f;
            return true;
        }
        if ((wait -= much * dt) <= 0.0f) {
            wait = 0.25f;
            return true;
        }
    }
    return false;
}

// The right trigger makes a step larger, the left one smaller.
static inline f32 Steps() {
    f32 left, right;
    ControlsAxisValue(&left, kAxisLeft);
    ControlsAxisValue(&right, kAxisRight);
    right *= right;
    left *= left;
    return 1.0f + 18.0f * right - (left > 0.9f ? 0.9f : left);
}

f32 TuneStickLeft(f32 dt) {
    static f32 wait = -1.0f;
    f32 much = 0.0f;
    f32 stick;
    ControlsAxisValue(&stick, kAxisStickX);
    if (ControlsHeld(kPadLeft))
        much = 1.0f;
    else if (stick < -0.25f)
        much = kStickRepeat * FAbs(stick);
    else
        wait = -1.0f;
    if (much != 0.0f) {
        if (wait < 0.0f) {
            wait = 1.0f;
            return Steps();
        }
        if ((wait -= much * dt) <= 0.0f) {
            wait = 0.25f;
            return Steps();
        }
    }
    return 0.0f;
}

f32 TuneStickRight(f32 dt) {
    static f32 wait = -1.0f;
    f32 much = 0.0f;
    f32 stick;
    ControlsAxisValue(&stick, kAxisStickX);
    if (ControlsHeld(kPadRight))
        much = 1.0f;
    else if (stick > 0.25f)
        much = kStickRepeat * FAbs(stick);
    else
        wait = -1.0f;
    if (much != 0.0f) {
        if (wait < 0.0f) {
            wait = 1.0f;
            return Steps();
        }
        if ((wait -= much * dt) <= 0.0f) {
            wait = 0.25f;
            return Steps();
        }
    }
    return 0.0f;
}

void TuneMenuUpdate(f32 dt) {
    TuneItem* item;
    if (!gGame.x1cc_ || !(item = sTuneChosen)) return;
    TuneItem* menu = item->mKind == TuneItem::kMenu ? item : nullptr;
    if (item->mKind == TuneItem::kMenu) item = nullptr;
    if (sTuneScroll) {
        sTuneLine += sTuneScroll;
        sTuneScroll = 0;
        return;
    }
    if (TuneStickDown(dt)) {
        sTuneLine++;
        sTuneChosen = nullptr;
    } else if (TuneStickUp(dt) && sTuneLine > 0) {
        sTuneChosen = nullptr;
        sTuneLine--;
    } else if (ControlsPressed(kPadA)) {
        if (menu) menu->mOpen = !menu->mOpen;
        if (item && !item->mFixed && item->mKind == TuneItem::kFunction && item->mFunction) item->mFunction(item, TuneItem::kPress, 0);
    } else {
        f32 steps = TuneStickLeft(dt);
        if (steps != 0.0f) {
            if (item) TuneLower(item, steps);
        } else {
            steps = TuneStickRight(dt);
            if (steps != 0.0f && item) TuneRaise(item, steps);
        }
    }
}
