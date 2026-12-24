#include "Game/StickCurve.hpp"

#include "Engine/Math.hpp"
#include "Engine/Vec.hpp"

const f32 kPi = 3.1415927f;

// What makes the circle: its radius, and how fast the change sets in from the middle outward.
f32 lbl_800939D8 = 1.0f;
f32 lbl_800939DC = 2.0f;

static inline void KeepIn(f32* x, f32 low, f32 high) {
    if (*x < low) *x = low;
    if (*x > high) *x = high;
}
static inline f32 Twice(f32 x) { return 2.0f * x * x; }
// Slow at both ends, two halves of a parabola.
static inline f32 Ease(f32 x) {
    if (x <= 0.5f) return 2.0f * x * x;
    return 1.0f - 2.0f * (1.0f - x) * (1.0f - x);
}

// Where x is between low and high, bent by one of the curves. Below low it counts as low, above high as high.
f32 fn_7FC68038(u32 curve, f32 x, f32 low, f32 high, bool scaled) {
    const bool negative = x < 0.0f ? true : false;
    f32 value = FAbs(x);
    KeepIn(&value, low, high);
    value -= low;
    const f32 range = high - low;
    value /= range;
    switch (curve) {
    case 0:
        break;
    case 1:
        value *= value;
        break;
    case 2:
        value *= (1.0f + fn_80053A18(-kPi / 2.0f + kPi * value)) / 2.0f;
        break;
    case 3:
        value *= (3.0f - 2.0f * value) * value;
        break;
    case 4:
        value = Ease(value);
        break;
    case 5:
        value = fn_7FC8E954(value);
        break;
    case 6:                     // the same as 4
        if (value < 0.5f)
            value = 2.0f * value * value;
        else
            value = 1.0f - Twice(1.0f - value);
        break;
    case 7:
        value = fn_80053A18(kPi / 2.0f * value);
        if (value > 1.0f) value = 1.0f;
        break;
    case 8:                     // most of it in the first fifth
        if (value <= 0.2f)
            value = 0.9f * value / 0.2f;
        else
            value = 0.9f + 0.1f * (value - 0.2f) / 0.8f;
        break;
    }
    if (scaled) {
        value *= range;
        value += low;
    }
    if (negative) value *= -1.0f;
    return value;
}

static inline f32 Length(f32 x, f32 y) { return fn_7FC8E954(x * x + y * y); }

static inline void Swap(f32* x, f32* y) {
    const f32 t = *x;
    *x = *y;
    *y = t;
}

void fn_7FC68254(f32* x, f32* y) {
    const f32 radius = lbl_800939D8;
    const f32 power = lbl_800939DC;
    if (0.0f == *x || 0.0f == *y) {
        *x = FClamp(*x, -1.0f, 1.0f);
        *y = FClamp(*y, -1.0f, 1.0f);
        return;
    }
    const bool negativeX = *x < 0.0f;
    const bool negativeY = *y < 0.0f;
    *x = FAbs(*x);
    *y = FAbs(*y);
    const bool swapped = *y > *x;
    if (swapped) Swap(x, y);

    // How far it is from the middle to the edge of the stick's octagon in this direction, and to the wanted edge.
    const f32 innerX = 0.5277778f / (0.5277778f + (1.0f - 0.5277778f) * (*y / *x));
    const f32 innerY = 0.5277778f / ((1.0f - 0.5277778f) + 0.5277778f * (*x / *y));
    const f32 edge = Length(innerX, innerY);
    const f32 atX = radius / (radius + (1.0f - radius) * (*y / *x));
    const f32 atY = radius / ((1.0f - radius) + radius * (*x / *y));
    const f32 wanted = Length(atX, atY);
    f32 scale = 1.0f + (wanted / edge - 1.0f) * fn_80053BEC(fn_7FC8E954(*x * *x + *y * *y) / edge, power);
    *x *= scale;
    *y *= scale;
    if (*x > atX) {
        scale = wanted / fn_7FC8E954(*x * *x + *y * *y);
        *x *= scale;
        *y *= scale;
    }
    if (swapped) Swap(x, y);
    if (negativeY) *y = -*y;
    if (negativeX) *x = -*x;
}
