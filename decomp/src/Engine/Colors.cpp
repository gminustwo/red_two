#include "Engine/Colors.hpp"

#include "Engine/Math.hpp"

static inline void Mix(Color& out, const Color& a, const Color& b, f32 part) {
    const f32 rest = 1.0f - part;
    out.r = u8(a.r * part + b.r * rest);
    out.g = u8(a.g * part + b.g * rest);
    out.b = u8(a.b * part + b.b * rest);
    out.a = u8(a.a * part + b.a * rest);
}

void fn_7FD2A5AC(GXColor* out, const GXColor* a, const GXColor* b, f32 part) {
    Mix(*reinterpret_cast<Color*>(out), *reinterpret_cast<const Color*>(a), *reinterpret_cast<const Color*>(b), part);
}

void fn_7FD2A6D8(Color* out, const Color* colors, s32 count, f32 part) {
    const u32 at = s32(FClamp(part * u32(count), 0.0f, u32(count) - 1.0f));
    const u32 next = at == u32(count) - 1 ? at : at + 1;
    part = 1.0f - fn_7FC8E90C(part * u32(count), 1.0f);
    Mix(*out, colors[at], colors[next], part);
}

static inline s32 Distance(s32 a, s32 b) {
    s32 distance = a - b;
    if (distance < 0) distance = -distance;
    return distance;
}

s32 ColorDistance(const GXColor* a, const GXColor* b) {
    const s32 g = Distance(a->g, b->g);
    const s32 r = Distance(a->r, b->r);
    const s32 blue = Distance(a->b, b->b);
    const s32 alpha = Distance(a->a, b->a);
    return r + g + blue + alpha;
}
