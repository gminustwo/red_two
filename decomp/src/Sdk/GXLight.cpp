#include "Sdk/GXCommand.hpp"
#include "Engine/Math.hpp"

#ifdef __MWERKS__
#pragma bool off                         // it was C
#endif

// Lights, and how they and the vertices' colors come together.

void fn_80033ED8(GXLightObj* light, f32 a0, f32 a1, f32 a2, f32 k0, f32 k1, f32 k2) {
    light->mAngle[0] = a0;
    light->mAngle[1] = a1;
    light->mAngle[2] = a2;
    light->mDistance[0] = k0;
    light->mDistance[1] = k1;
    light->mDistance[2] = k2;
}

void fn_80033EF4(GXLightObj* light, f32 a0, f32 a1, f32 a2) {
    light->mAngle[0] = a0;
    light->mAngle[1] = a1;
    light->mAngle[2] = a2;
}

void fn_80033F04(GXLightObj* light, f32 k0, f32 k1, f32 k2) {
    light->mDistance[0] = k0;
    light->mDistance[1] = k1;
    light->mDistance[2] = k2;
}

void fn_80033F14(GXLightObj* light, f32 cutoff, s32 function) {
    f32 a0, a1, a2;
    if (cutoff <= 0.0f || cutoff > 90.0f) function = 0;
    const f32 edge = fn_80053884(3.14159265f * cutoff / 180.0f);
    f32 divisor;
    switch (function) {
    case 1:                                             // the same all over
        a0 = -1000.0f * edge;
        a1 = 1000.0f;
        a2 = 0.0f;
        break;
    case 2:                                             // cosine
        a0 = -edge / (1.0f - edge);
        a1 = 1.0f / (1.0f - edge);
        a2 = 0.0f;
        break;
    case 3:                                             // its square
        a0 = 0.0f;
        a1 = -edge / (1.0f - edge);
        a2 = 1.0f / (1.0f - edge);
        break;
    case 4:                                             // sharp
        divisor = (1.0f - edge) * (1.0f - edge);
        a0 = edge * (edge - 2.0f) / divisor;
        a1 = 2.0f / divisor;
        a2 = -1.0f / divisor;
        break;
    case 5:                                             // rings
        divisor = (1.0f - edge) * (1.0f - edge);
        a0 = -4.0f * edge / divisor;
        a1 = 4.0f * (1.0f + edge) / divisor;
        a2 = -4.0f / divisor;
        break;
    case 6:
        divisor = (1.0f - edge) * (1.0f - edge);
        a0 = 1.0f - 2.0f * edge * edge / divisor;
        a1 = 4.0f * edge / divisor;
        a2 = -2.0f / divisor;
        break;
    case 0:
    default:                                            // no edge
        a0 = 1.0f;
        a1 = 0.0f;
        a2 = 0.0f;
        break;
    }
    light->mAngle[0] = a0;
    light->mAngle[1] = a1;
    light->mAngle[2] = a2;
}

void fn_80034094(GXLightObj* light, f32 distance, f32 brightness, s32 function) {
    f32 k0, k1, k2;
    if (distance < 0.0f) function = 0;
    if (brightness <= 0.0f || brightness >= 1.0f) function = 0;
    switch (function) {
    case 1:                                             // gentle
        k0 = 1.0f;
        k1 = (1.0f - brightness) / (brightness * distance);
        k2 = 0.0f;
        break;
    case 2:                                             // medium
        k0 = 1.0f;
        k1 = 0.5f * (1.0f - brightness) / (brightness * distance);
        k2 = 0.5f * (1.0f - brightness) / (brightness * distance * distance);
        break;
    case 3:                                             // steep
        k0 = 1.0f;
        k1 = 0.0f;
        k2 = (1.0f - brightness) / (brightness * distance * distance);
        break;
    case 0:
    default:
        k0 = 1.0f;
        k1 = 0.0f;
        k2 = 0.0f;
        break;
    }
    light->mDistance[0] = k0;
    light->mDistance[1] = k1;
    light->mDistance[2] = k2;
}

void fn_80034164(GXLightObj* light, f32 x, f32 y, f32 z) {
    light->mPosition[0] = x;
    light->mPosition[1] = y;
    light->mPosition[2] = z;
}

void fn_80034174(GXLightObj* light, f32 x, f32 y, f32 z) {
    light->mWay[0] = -x;
    light->mWay[1] = -y;
    light->mWay[2] = -z;
}

// The way is halfway between the light's and the eye's
void fn_80034190(GXLightObj* light, f32 x, f32 y, f32 z) {
    f32 length, halfX, halfY, halfZ;
    halfX = -x;
    halfY = -y;
    halfZ = 1.0f - z;
    length = 1.0f / SquareRoot(halfX * halfX + halfY * halfY + halfZ * halfZ);
    light->mWay[0] = halfX * length;
    light->mWay[1] = halfY * length;
    light->mWay[2] = halfZ * length;
    light->mPosition[0] = 1048576.0f * halfX;
    light->mPosition[1] = 1048576.0f * halfY;
    light->mPosition[2] = 1048576.0f * -z;
}

void fn_80034264(GXLightObj* light, GXColor color) {
    light->mColor = color.r << 24 | color.g << 16 | color.b << 8 | color.a;
}

#define LightNumber(number, id)         \
    switch (id) {                       \
    case 0x01: number = 0; break;       \
    case 0x02: number = 1; break;       \
    case 0x04: number = 2; break;       \
    case 0x08: number = 3; break;       \
    case 0x10: number = 4; break;       \
    case 0x20: number = 5; break;       \
    case 0x40: number = 6; break;       \
    case 0x80: number = 7; break;       \
    default: number = 0; break;         \
    }

void fn_8003428C(const GXLightObj* light, u32 id) {
    u32 number;
    LightNumber(number, s32(id));
    const u32 at = number * 16 + 0x600;
    Put8(kLoadXf);
    Put32(at | 0xF0000);
    Put32(0);
    Put32(0);
    Put32(0);
    Put32(light->mColor);
    gGxFifo.mF32 = light->mAngle[0];
    gGxFifo.mF32 = light->mAngle[1];
    gGxFifo.mF32 = light->mAngle[2];
    gGxFifo.mF32 = light->mDistance[0];
    gGxFifo.mF32 = light->mDistance[1];
    gGxFifo.mF32 = light->mDistance[2];
    gGxFifo.mF32 = light->mPosition[0];
    gGxFifo.mF32 = light->mPosition[1];
    gGxFifo.mF32 = light->mPosition[2];
    gGxFifo.mF32 = light->mWay[0];
    gGxFifo.mF32 = light->mWay[1];
    gGxFifo.mF32 = light->mWay[2];
    gGx->mNoFlush = 0;
}

void fn_800343D0(u32 index, u32 id) {
    u32 number;
    LightNumber(number, s32(id));
    const u32 at = number * 16 + 0x600;
    u32 word = 0;
    SetBits(word, 0xFFF, at);
    SetBits(word, 0xF000, 0xF << 12);
    SetBits(word, 0xFFFF0000, index << 16);
    Put8(0x38);
    Put32(word);
    gGx->mNoFlush = 0;
}

// The two channels' colors: 0 and 1 the color alone, 2 and 3 alpha alone, 4 and 5 both
#define SetChannelColor(colors, place, channel, color)          \
    do {                                                        \
        u32 word = 0;                                           \
        u32 number;                                             \
        switch (channel) {                                      \
        case 0:                                                 \
            word = u8(gGx->colors[0]);                          \
            SetBits(word, 0xFF00, (color).b << 8);              \
            SetBits(word, 0xFF0000, (color).g << 16);           \
            SetBits(word, 0xFF000000, (color).r << 24);         \
            number = 0;                                         \
            break;                                              \
        case 1:                                                 \
            word = u8(gGx->colors[1]);                          \
            SetBits(word, 0xFF00, (color).b << 8);              \
            SetBits(word, 0xFF0000, (color).g << 16);           \
            SetBits(word, 0xFF000000, (color).r << 24);         \
            number = 1;                                         \
            break;                                              \
        case 2:                                                 \
            word = gGx->colors[0];                              \
            SetBits(word, 0xFF, (color).a);                     \
            number = 0;                                         \
            break;                                              \
        case 3:                                                 \
            word = gGx->colors[1];                              \
            SetBits(word, 0xFF, (color).a);                     \
            number = 1;                                         \
            break;                                              \
        case 4:                                                 \
            SetBits(word, 0xFF, (color).a);                     \
            SetBits(word, 0xFF00, (color).b << 8);              \
            SetBits(word, 0xFF0000, (color).g << 16);           \
            SetBits(word, 0xFF000000, (color).r << 24);         \
            number = 0;                                         \
            break;                                              \
        case 5:                                                 \
            SetBits(word, 0xFF, (color).a);                     \
            SetBits(word, 0xFF00, (color).b << 8);              \
            SetBits(word, 0xFF0000, (color).g << 16);           \
            SetBits(word, 0xFF000000, (color).r << 24);         \
            number = 1;                                         \
            break;                                              \
        default:                                                \
            return;                                             \
        }                                                       \
        Put8(kLoadXf);                                          \
        Put32(number + (place));                                \
        Put32(word);                                            \
        gGx->mNoFlush = 0;                                      \
        gGx->colors[number] = word;                             \
    } while (0)

void fn_800344AC(s32 channel, GXColor color) { SetChannelColor(mAmbient, 0x100A, channel, color); }

void fn_80034614(s32 channel, GXColor color) { SetChannelColor(mMaterial, 0x100C, channel, color); }

void fn_8003477C(u8 count) {
    const u32 all = count;
    SetBits(gGx->mGenMode, 0x70, all << 4);
    SendXf(0x1009, all);
    gGx->mDirty |= 4;
}

void fn_800347C8(s32 channel, u8 on, s32 ambient, s32 material, u32 lights, s32 diffuse, s32 attenuation) {
    u32 number;
    if (channel == 4) number = 0;
    else if (channel == 5) number = 1;
    else number = channel;
    u32 word = 0;
    SetBits(word, 2, on << 1);
    SetBits(word, 1, material);
    SetBits(word, 0x40, ambient << 6);
    SetBits(word, 4, ((lights & 1) != 0) << 2);
    SetBits(word, 8, ((lights & 2) != 0) << 3);
    SetBits(word, 0x10, ((lights & 4) != 0) << 4);
    SetBits(word, 0x20, ((lights & 8) != 0) << 5);
    SetBits(word, 0x800, ((lights & 0x10) != 0) << 11);
    SetBits(word, 0x1000, ((lights & 0x20) != 0) << 12);
    SetBits(word, 0x2000, ((lights & 0x40) != 0) << 13);
    SetBits(word, 0x4000, ((lights & 0x80) != 0) << 14);
    SetBits(word, 0x180, (attenuation == 0 ? 0 : diffuse) << 7);
    SetBits(word, 0x200, (attenuation != 2) << 9);
    SetBits(word, 0x400, (attenuation != 0) << 10);
    Put8(kLoadXf);
    Put32(number + 0x100E);
    Put32(word);
    gGx->mNoFlush = 0;
    if (channel == 4) {                                 // its alpha too
        Put8(kLoadXf);
        Put32(0x1010);
        Put32(word);
    } else if (channel == 5) {
        Put8(kLoadXf);
        Put32(0x1011);
        Put32(word);
    }
}
