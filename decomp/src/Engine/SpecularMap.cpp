#include "Engine/SpecularMap.hpp"

#include "Engine/Math.hpp"
#include "Engine/Renderer.hpp"
#include "Sdk/MTX.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"


f32 Root(f32 x);

// Between -1 and 1.
static inline f32 At(u32 n, u32 parts) { return 2.0f * f32(n) / f32(parts) - 1.0f; }
// The ball's surface over a place in the picture.
static inline f32 Height(f32 x, f32 y) {
    const f32 xx = x * x;
    const f32 yy = y * y;
    const f32 d = xx + yy;
    return d < 1.0f ? Root(1.0f - d) : 0.0f;
}

SpecularMap* fn_7FD2E030(u16 size, u32 parts, s32 format) {
    enum { kListSize = 0x7400 };
    u32 column, row;
    SpecularMap* map = static_cast<SpecularMap*>(HeapAlloc(sizeof(SpecularMap), 0));
    MemSet(map, 0, sizeof(SpecularMap));
    map->mList = HeapAlloc(kListSize, 0);
    DCInvalidateRange(u32(map->mList), kListSize);
    fn_80037410(map->mList, kListSize);
    fn_80032BAC();
    // Strips from bottom to top; the ball is as large as the picture. A vertex is its own normal.
    for (column = 0; column < parts; column++) {
        fn_80033130(0x98, 0, parts * 2 + 2);
        for (row = 0; row <= parts; row++) {
            f32 x = At(column, parts);
            f32 y = At(row, parts);
            f32 z = Height(x, y);
            GXPosition3f32(x, y, -2.0f);
            GXPosition3f32(x, y, z);
            x = At(column + 1, parts);
            z = Height(x, y);
            GXPosition3f32(x, y, -2.0f);
            GXPosition3f32(x, y, z);
        }
    }
    map->mListSize = fn_800374D8();
    map->mPixels = HeapAlloc(fn_80034A10(size, size, format, 0, 0), 0);
    fn_80034C34(&map->mTexture, map->mPixels, size, size, format, 0, 0, 0);
    return map;
}

f32 Root(f32 x) { return SquareRoot(x); }

void fn_7FD2E308(SpecularMap* map, u32 count, const GXColor* colors, const Vec3* ways) {
    static const Vec3 kEye = {0.0f, 0.0f, 10.0f};
    static const Vec3 kAt = {0.0f, 0.0f, -10.0f};
    static GXColor sBlack = {0, 0, 0, 0};
    Vec3 way;
    Mtx34 move, view, place;
    Mtx44 projection;
    GXColor white;
    GXLightObj light;
    fn_7FD33BDC(lbl_80096200);
    u32 used;
    if (count > 8) used = 8;
    else used = count;
    const u16 size = fn_80035080(&map->mTexture);
    fn_80037A9C(0.0f, 32.0f, size, size + 1, 0.0f, 1.0f);
    fn_80037AC0(0, 32, size, size);
    fn_80037B70(0, 0);
    fn_800333A4(0);
    fn_8002FF74(&projection, 1.0f, -1.0f, -1.0f, 1.0f, 0.5f, 100.0f);
    fn_8003761C(&projection, 1);
    fn_7FC90BA4(&view, &kEye, &lbl_7FDCA040, &kAt);
    for (u32 i = 0; i < used; i++) {
        fn_7FC8FBEC(&way, &view, &ways[i]);
        fn_80034190(&light, way.x, way.y, way.z);
        fn_80034264(&light, colors[i]);
        fn_80033ED8(&light, 0.0f, 0.0f, 1.0f, 110.0f, 0.0f, -109.0f);
        fn_8003428C(&light, 1 << i);
    }
    fn_80032AA4(0);
    fn_8003477C(1);
    fn_80036C8C(1);
    white.r = white.g = white.b = 255;
    white.a = 128;
    fn_800344AC(4, sBlack);
    fn_80034614(4, white);
    const u32 lights = (1 << used) - 1;
    fn_800347C8(0, 1, 0, 0, lights, 2, 2);
    fn_800347C8(2, 1, 0, 0, lights, 2, 0);
    fn_80037078(1);
    fn_800370F8(0, 7, 0);
    fn_80036F74(1, 1, 0, 0);
    fn_80036920(0, 0, 0);
    fn_80036AEC(0, 255, 255, 4);
    fn_80036468(0, 10, 15, 15, 11);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 7, 7, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_7FC8FF44(&move, kAt.x, kAt.y, kAt.z);
    MTXConcat(&view, &move, &place);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(10, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 10, 0, 4, 0);
    fn_8003785C(0);
    fn_8003777C(&place, 0);
    fn_800377E8(&place, 0);
    fn_80037BB4(0);
    fn_800375AC(map->mList, map->mListSize);
    fn_8003351C(0, 32, size, size);
    fn_80033620(size, size, fn_800350A0(&map->mTexture), 0);
    fn_80033D10(map->mPixels, 1);
    fn_80032D4C();
}
