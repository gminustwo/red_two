#include "Engine/TevColors.hpp"

GXColor gTevColors[4];

void TevColorsInit() {
    for (s32 i = 0; i < 4; i++) {
        gTevColors[i].r = 0;
        gTevColors[i].g = 0;
        gTevColors[i].b = 0;
        gTevColors[i].a = 0;
        fn_800367D4(i, gTevColors[i]);
    }
}

void fn_7FD2CA50(s32 reg, u8 alpha) {
    GXColor& now = gTevColors[reg];
    if (now.a != alpha) {
        now.a = alpha;
        fn_800367D4(reg, now);
    }
}

void TevColorSetRgb(s32 reg, u8 r, u8 g, u8 b) {
    GXColor& now = gTevColors[reg];
    if (now.r != r || now.g != g || now.b != b) {
        now.r = r;
        now.g = g;
        now.b = b;
        fn_800367D4(reg, now);
    }
}

void TevColorSetParts(s32 reg, u8 r, u8 g, u8 b, u8 a) {
    GXColor& now = gTevColors[reg];
    if (now.r != r || now.g != g || now.b != b || now.a != a) {
        now.r = r;
        now.g = g;
        now.b = b;
        now.a = a;
        fn_800367D4(reg, now);
    }
}

void fn_7FD2CBA4(s32 reg, const Color* color) {
    GXColor& now = gTevColors[reg];
    if (now.r != color->r || now.g != color->g || now.b != color->b || now.a != color->a) {
        now = *reinterpret_cast<const GXColor*>(color);
        fn_800367D4(reg, now);
    }
}
