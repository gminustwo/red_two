#include "Musyx/Volume.hpp"

#include "System/Runtime.hpp"

f32 gDlsVolumes[129] = {
    0.0f, 0.0000305185f, 0.000152593f, 0.000396741f, 0.000701926f, 0.00112918f, 0.001648f, 0.00222785f, 0.00292978f,
    0.00372326f, 0.00460829f, 0.00558489f, 0.00665304f, 0.00784326f, 0.00912503f, 0.0104984f, 0.0119633f, 0.0135502f,
    0.0151982f, 0.0169988f, 0.0188604f, 0.0208441f, 0.0229194f, 0.0251167f, 0.0274056f, 0.0298166f, 0.0323191f,
    0.0349437f, 0.0376598f, 0.0404675f, 0.0434278f, 0.0464797f, 0.0496231f, 0.0528886f, 0.0562761f, 0.0597858f,
    0.0633869f, 0.0671102f, 0.0709555f, 0.0749229f, 0.0789819f, 0.0831629f, 0.087466f, 0.0919218f, 0.096469f,
    0.101138f, 0.10593f, 0.110843f, 0.115879f, 0.121036f, 0.126347f, 0.131748f, 0.137303f, 0.142979f, 0.148778f,
    0.154729f, 0.160772f, 0.166997f, 0.173315f, 0.179785f, 0.186407f, 0.193121f, 0.200018f, 0.207007f, 0.214179f,
    0.221473f, 0.228919f, 0.236488f, 0.244209f, 0.252083f, 0.260079f, 0.268258f, 0.276559f, 0.285012f, 0.293649f,
    0.302408f, 0.311319f, 0.320383f, 0.3296f, 0.339f, 0.348521f, 0.358226f, 0.368084f, 0.378094f, 0.388287f,
    0.398633f, 0.409131f, 0.419813f, 0.430647f, 0.441664f, 0.452864f, 0.464217f, 0.475753f, 0.487442f, 0.499313f,
    0.511399f, 0.523606f, 0.536027f, 0.548631f, 0.561419f, 0.574389f, 0.587542f, 0.600879f, 0.614399f, 0.628132f,
    0.642018f, 0.656148f, 0.670431f, 0.684927f, 0.699637f, 0.71453f, 0.729637f, 0.744926f, 0.76043f, 0.776147f,
    0.792077f, 0.808191f, 0.824549f, 0.84109f, 0.857845f, 0.874844f, 0.892056f, 0.909452f, 0.927122f, 0.945006f,
    0.963073f, 0.981414f, 1.0f, 1.0f,
};
// Four corners, one repeated so that the last has a next: from nothing, and what is heard behind.
f32 gPanCurves[4] = {0.0f, 0.7079f, 1.0f, 1.0f};
f32 gBackCurves[4] = {0.575f, 0.7079f, 1.0f, 1.0f};

#define BETWEEN(curve, i, part) ((1.0f - (part)) * (curve)[i] + (part) * (curve)[(i) + 1])
static inline f32 Between(const f32* curve, u32 i, f32 part) { return BETWEEN(curve, i, part); }

// The conversions are written so that both compilers go through the game's functions for them.
#ifdef __MWERKS__
#define CUT(x) f32(s64(x))
static inline f32 Abs(f32 x) { return __fabsf(x); }
#else
#define CUT(x) fn_8004FABC(fn_8004FB70(x))
static inline f32 Abs(f32 x) { return __builtin_fabsf(x); }
#endif

static inline f32 Remainder(f32 x, f32 by) { return Abs(by) > Abs(x) ? x : x - by * CUT(x / by); }

void CalcVolumes(u8 table, f32* out, f32 volume, u32 pan, u32 span, f32 auxA, f32 auxB, u32 delay, u32 matrix) {
    const f32* const volumes = table == 0 ? gDlsVolumes : lbl_80063104;
    if (pan == 0x800000) {
        pan = 0;
        span = 0x7F0000;
    }
    pan = pan <= 0x10000 ? 0 : pan - 0x10000;
    span = span <= 0x10000 ? 0 : span - 0x10000;
    f32 x = 2.4220301e-7f * f32(pan);
    f32 y = 2.4220301e-7f * f32(span);
    f32 parts[2];                   // of the two channels behind
    u32 backIndex, backLeftIndex;
    if (matrix) {
        parts[0] = Remainder(x, 1.0f);
        backIndex = WHOLE(x);
        parts[1] = Remainder(2.0f - x, 1.0f);
        backLeftIndex = WHOLE(2.0f - x);
    }
    if (delay) x = 1.0f + 0.76604f * (x - 1.0f);
    const f32 right = Remainder(x, 1.0f);
    const u32 rightIndex = WHOLE(x);
    const f32 behind = Remainder(y, 1.0f);
    const u32 behindIndex = WHOLE(y);
    x = 2.0f - x;
    y = 2.0f - y;
    const f32 left = Remainder(x, 1.0f);
    const u32 leftIndex = WHOLE(x);
    const f32 front = Remainder(y, 1.0f);
    const u32 frontIndex = WHOLE(y);
    f32 v;
    u32 i;
    if (!matrix) {
        i = WHOLE(127.0f * volume);
        v = BETWEEN(volumes, i, 127.0f * volume - f32(i));
        out[2] = 0.7079f * (v * Between(gPanCurves, behindIndex, behind));
        v *= Between(gPanCurves, frontIndex, front);
        out[1] = v * Between(gPanCurves, rightIndex, right);
        out[0] = v * Between(gPanCurves, leftIndex, left);
        i = WHOLE(127.0f * auxA);
        v = BETWEEN(volumes, i, 127.0f * auxA - f32(i));
        out[5] = 0.7079f * (v * Between(gPanCurves, behindIndex, behind));
        v *= Between(gPanCurves, frontIndex, front);
        out[4] = v * Between(gPanCurves, rightIndex, right);
        out[3] = v * Between(gPanCurves, leftIndex, left);
        i = WHOLE(127.0f * auxB);
        v = BETWEEN(volumes, i, 127.0f * auxB - f32(i));
        out[8] = 0.7079f * (v * Between(gPanCurves, behindIndex, behind));
        v *= Between(gPanCurves, frontIndex, front);
        out[7] = v * Between(gPanCurves, rightIndex, right);
        out[6] = v * Between(gPanCurves, leftIndex, left);
    } else {
        i = WHOLE(127.0f * volume);
        v = BETWEEN(volumes, i, 127.0f * volume - f32(i));
        x = v * BETWEEN(gPanCurves, behindIndex, behind);
        v *= BETWEEN(gPanCurves, frontIndex, front);
        out[1] = v * Between(gPanCurves, rightIndex, right);
        out[0] = v * Between(gPanCurves, leftIndex, left);
        // The curve in front instead of the one behind for the second value: what they hold there is the same.
        out[7] = x * ((1.0f - parts[0]) * gBackCurves[backIndex] + parts[0] * gPanCurves[backIndex + 1]);
        out[6] = x * ((1.0f - parts[1]) * gBackCurves[backLeftIndex] + parts[1] * gPanCurves[backLeftIndex + 1]);
        i = WHOLE(127.0f * auxA);
        v = BETWEEN(volumes, i, 127.0f * auxA - f32(i));
        out[5] = 0.7079f * (v * Between(gPanCurves, behindIndex, behind));
        v *= Between(gPanCurves, frontIndex, front);
        out[4] = v * Between(gPanCurves, rightIndex, right);
        out[3] = v * Between(gPanCurves, leftIndex, left);
        out[2] = 0.0f;
        out[8] = 0.0f;
    }
}
