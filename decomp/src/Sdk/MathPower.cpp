#include "Sdk/FloatBits.hpp"
#include "Sdk/MathF.hpp"

// The logarithm of 1 + i / 128 to base 2, minus 0.375
static f32 sLogs[129] = {
    -0.375f, -0.36377275f, -0.352632195f, -0.341576993f, -0.330605894f, -0.319717556f, -0.308910817f, -0.298184395f,
    -0.287537158f, -0.276967913f, -0.266475528f, -0.256058931f, -0.245716989f, -0.235448644f, -0.225252882f,
    -0.21512866f, -0.205074996f, -0.195090905f, -0.185175434f, -0.175327659f, -0.165546641f, -0.155831486f,
    -0.146181315f, -0.136595264f, -0.127072483f, -0.117612153f, -0.108213462f, -0.0988755971f, -0.089597784f,
    -0.0803792477f, -0.0712192506f, -0.0621170439f, -0.0530719049f, -0.0440831222f, -0.0351499952f, -0.0262718461f,
    -0.017447995f, -0.00867778528f, 3.94313465e-05f, 0.00870429259f, 0.0173174236f, 0.0258794371f, 0.0343909375f,
    0.0428525135f, 0.0512647554f, 0.0596282259f, 0.0679434985f, 0.0762111098f, 0.0844316185f, 0.0926055536f,
    0.100733429f, 0.108815774f, 0.116853096f, 0.124845885f, 0.132794634f, 0.140699834f, 0.148561954f, 0.156381458f,
    0.164158806f, 0.171894461f, 0.179588854f, 0.187242419f, 0.194855601f, 0.202428833f, 0.209962502f, 0.217457041f,
    0.224912837f, 0.232330307f, 0.239709839f, 0.24705182f, 0.254356623f, 0.261624634f, 0.268856198f, 0.2760517f,
    0.28321147f, 0.290335923f, 0.29742533f, 0.304480106f, 0.31150052f, 0.318486959f, 0.325439721f, 0.332359135f,
    0.339245528f, 0.346099198f, 0.352920443f, 0.35970962f, 0.366466999f, 0.373192847f, 0.379887491f, 0.386551231f,
    0.393184334f, 0.399787068f, 0.406359702f, 0.412902564f, 0.419415861f, 0.425899893f, 0.432354927f, 0.438781202f,
    0.445178956f, 0.451548487f, 0.457890004f, 0.464203775f, 0.470490038f, 0.476749033f, 0.482980996f, 0.489186138f,
    0.495364726f, 0.501516938f, 0.507643044f, 0.513743222f, 0.51981777f, 0.525866807f, 0.531890571f, 0.537889361f,
    0.543863237f, 0.549812496f, 0.555737317f, 0.561637938f, 0.567514479f, 0.573367238f, 0.579196334f, 0.585001945f,
    0.590784311f, 0.59654355f, 0.602279902f, 0.607993603f, 0.613684714f, 0.619353414f, 0.625f,
};

// The series of 2 to the power x without its 1. Nothing here uses the last eight.
static f32 sSeries[17] = {
    0.693147182f, 0.240226507f, 0.0555041581f, 0.00961813424f, 0.00133318256f, 0.00015401977f, 1.54832742e-05f,
    1.33928177e-06f, 1.02999984e-07f, 0.999999881f, 0.49999997f, 0.166667983f, 0.0416668877f, 0.00832859613f,
    0.001388276f, 0.000204699929f, 2.54991846e-05f,
};

f32 gLogRest[2] = {0.41015625f, 0.0325387903f};       // 1 / ln 2 - 1 in two parts

static inline f32 Log2(f32 x) {
    f32 near;
    const f32 series[2] = {-0.721351624f, 0.480893314f};
    int power;
    u32 i;
    u32 bits;
    f32 whole;
    f32 rest;
    f32 all;
    bits = UBITS(x);
    power = int(bits >> 23) - 128;
    i = (bits & kFractionBits) >> 16;
    if (bits & 0xFFFF) {
        UBITS(near) = (bits & 0x7F0000) | kOneBits;
        UBITS(all) = (bits & kFractionBits) | kOneBits;
        if (bits & 0x8000) {
            UBITS(near) += 0x10000;
            i++;
        }
        rest = all - near;
        rest *= kInverses[i];
        whole = power;
        return (1.375f + whole) +
               ((rest + (gLogRest[0] * rest + (gLogRest[1] * rest + rest * rest * (series[1] * rest + series[0])))) + sLogs[i]);
    }
    return (1.375f + f32(power)) + sLogs[i];
}

static inline f32 Exp2(f32 x) {
    s32 whole;
    f32 part, rest;
    whole = s32(x);
    part = x - f32(whole);
    if (whole > 128) return INFINITE;
    if (whole < -127) return 0.0f;
    whole += 127;
    whole <<= 23;
    rest = part * (part * (part * (part * (part * (part * (part * (part * (part * sSeries[8] + sSeries[7]) + sSeries[6]) + sSeries[5]) +
           sSeries[4]) + sSeries[3]) + sSeries[2]) + sSeries[1]) + sSeries[0]);
    return (rest + 1.0f) * *reinterpret_cast<f32*>(&whole);
}

enum { kNan = 1, kInfinite, kZero, kNormal, kTinyNumber };

static inline int KindOf(f32 x) {
    switch (BITS(x) & kExponentBits) {
    case kExponentBits:
        if (BITS(x) & kFractionBits) return kNan;
        return kInfinite;
    case 0:
        if (BITS(x) & kFractionBits) return kTinyNumber;
        return kZero;
    }
    return kNormal;
}

f32 fn_80053BEC(f32 x, f32 y) {
    if (x > 0.0f) return Exp2(y * Log2(x));
    if (x < 0.0f) {
        const int whole = y;
        if (y - f32(int(y))) return NOT_A_NUMBER;
        if (whole % 2) return -Exp2(y * Log2(-x));
        return Exp2(y * Log2(-x));
    }
    if (KindOf(x) == kNan) return x;
    switch (KindOf(y)) {
    case kZero:
        return 1.0f;
    case kNan:
    case kInfinite:
        return NOT_A_NUMBER;
    case kNormal:
    case kTinyNumber:
        if (UBITS(x) & kSignBit) return INFINITE;
        return x;
    }
    return 0.0f;
}
