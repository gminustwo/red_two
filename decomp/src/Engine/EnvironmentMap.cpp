#include "Engine/EnvironmentMap.hpp"

#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/TextureCache.hpp"
#include "Engine/Textures.hpp"
#include "Game/Packages.hpp"
#include "Game/Picture.hpp"
#include "Sdk/MTX.hpp"
#include "Sdk/OS.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

static f32 kTurns[6] = {90.0f, 180.0f, 270.0f, 0.0f, 90.0f, -90.0f};     // degrees
static char kAxes[6] = {'y', 'y', 'y', 'y', 'x', 'x'};
static const char* kSides[6] = {"lft", "frt", "rgt", "bck", "top", "bot"};
static Vec3 kEye = {0.0f, 0.0f, 6.0f};

static inline void Send(f32 x, f32 y, f32 z) {
    gGxFifo.mF32 = x;
    gGxFifo.mF32 = y;
    gGxFifo.mF32 = z;
}
static inline void Send(f32 s, f32 t) {
    gGxFifo.mF32 = s;
    gGxFifo.mF32 = t;
}

#define INIT_TEXTURE(TEXTURE, IMAGE) fn_7FD2C894(TEXTURE, IMAGE, (IMAGE) + 1, 0)

EnvironmentMap* fn_7FD2AD30(u16 size, s32 steps, s32 format, const char* name) {
    enum { kListSize = 0x6000 };
    f32 angle;
    s32 ring;
    f32 outerAngle;
    f32 innerRadius;
    s32 i;
    f32 outerZ;
    f32 outerRadius;
    f32 y;
    f32 around;
    f32 aroundMiddle;
    f32 outerMirrored;
    EnvironmentMap* map;
    f32 innerMirrored;
    f32 x;
    f32 innerZ;
    f32 mirrored;
    map = static_cast<EnvironmentMap*>(HeapAlloc(sizeof(EnvironmentMap), 0));
    MemClear(map, sizeof(EnvironmentMap));
    map->mBall = HeapAlloc(kListSize, 0);
    DCInvalidateRange(reinterpret_cast<u32>(map->mBall), kListSize);
    fn_80037410(map->mBall, kListSize);
    fn_80032BAC();

    // The middle, which looks at the camera. The places are the normals, too; the texture coordinates are the way that a look
    // from the front is reflected.
    fn_80033130(0xA0, 0, steps + 2);
    angle = 3.14159265f / steps;
    innerRadius = fn_80053A18(angle);
    innerZ = fn_80053884(angle);
    mirrored = 2.0f * innerZ * innerZ - 1.0f;
    Send(0.0f, 0.0f, 1.0f);
    Send(0.0f, 0.0f, 1.0f);
    aroundMiddle = 0.0f;
    for (i = 0; i <= steps;) {
        x = innerRadius * fn_80053884(aroundMiddle);
        y = innerRadius * fn_80053A18(aroundMiddle);
        Send(x, y, innerZ);
        Send(2.0f * x * innerZ, 2.0f * y * innerZ, mirrored);
        i++;
        aroundMiddle = -6.2831853f * i / steps;
    }
    // Rings around it, as far as the edge
    for (ring = 2; ring < steps; ring++) {
        outerAngle = 3.14159265f * ring / steps;
        angle = 3.14159265f * (ring - 1) / steps;
        innerRadius = fn_80053A18(angle);
        innerZ = fn_80053884(angle);
        outerRadius = fn_80053A18(outerAngle);
        outerZ = fn_80053884(outerAngle);
        innerMirrored = 2.0f * innerZ * innerZ - 1.0f;
        outerMirrored = 2.0f * outerZ * outerZ - 1.0f;
        if (FAbs(innerZ) < 0.01f || FAbs(outerZ) < 0.01f) break;
        fn_80033130(0x98, 0, (steps + 1) * 2);
        around = 0.0f;
        for (i = 0; i <= steps;) {
            x = outerRadius * fn_80053884(around);
            y = outerRadius * fn_80053A18(around);
            Send(x, y, outerZ);
            Send(2.0f * x * outerZ, 2.0f * y * outerZ, outerMirrored);
            x = innerRadius * fn_80053884(around);
            y = innerRadius * fn_80053A18(around);
            Send(x, y, innerZ);
            Send(2.0f * x * innerZ, 2.0f * y * innerZ, innerMirrored);
            i++;
            around = 6.2831853f * i / steps;
        }
    }
    map->mBallSize = fn_800374D8();

    map->mPixels = HeapAlloc(fn_80034A10(size, size, format, 0, 0), 0);
    fn_80034C34(&map->mTexture, map->mPixels, size, size, format, 0, 0, 0);

    char path[128];
    s32 k;
    for (k = 0; k < 6; k++) {
        fn_80051498(path, "envMap/%s", kSides[k]);
        const PictureFile* const file = static_cast<PictureFile*>(fn_7FD5A93C(path, nullptr));
        if (!file) break;
        fn_7FCC9840(&map->mOwnSides[k], nullptr, file, file->mColors, true);
        map->mSides[k] = &map->mOwnSides[k];
    }
    if (k < 6) {
        for (k = 0; k < 6; k++) {
            fn_80051498(path, "%s/%s", name, kSides[k]);
            map->mSides[k] = TextureLoad(path, 0);
        }
        map->mFromResources = false;
    } else {
        map->mFromResources = true;
    }
    return map;
}

void fn_7FD2B254(EnvironmentMap* map) {
    if (map) {
        HeapFree(map->mBall);
        HeapFree(map->mPixels);
        if (!map->mFromResources) {
            for (u32 i = 0; i < 6; i++) TextureFree(map->mSides[i]);
        }
        HeapFree(map);
    }
}

void fn_7FD2B2D8(EnvironmentMap* map, void* const* pictures) {
    for (u32 i = 0; i < 6; i++) {
        INIT_TEXTURE(&map->mOtherSides[i], static_cast<const ImageHeader*>(pictures[i]));
        map->mOldSides[i] = map->mSides[i];
        map->mSides[i] = &map->mOtherSides[i];
    }
    map->mOther = true;
}

void fn_7FD2B35C(EnvironmentMap* map) {
    for (u32 i = 0; i < 6; i++) {
        fn_7FD40994(map->mSides[i]);
        map->mSides[i] = map->mOldSides[i];
    }
    map->mOther = false;
}

void fn_7FD2B3C8(EnvironmentMap* map, const Mtx34* camera, const GXColor* color) {
    static const GXColor kBlack = {0, 0, 0, 0};
    static const GXColor kWhite = {255, 255, 255, 255};

    Mtx34 view;
    Mtx34 matrix;
    Mtx34 toPicture;
    Mtx34 turn;
    Mtx44 projection;
    GXLightObj light;

    fn_7FD33BDC(lbl_80096200);
    s32 i;
    u16 width;
    s32 format;
    GXTexObj* texture = &map->mTexture;
    width = fn_80035080(texture);
    format = fn_800350A0(texture);

    fn_8002FF74(&projection, 1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 100.0f);
    fn_8003761C(&projection, 1);
    fn_80037AC0(0, 32, width, width);
    fn_80037B70(0, 0);
    fn_80037A9C(0.0f, 32.0f, width, width, 0.0f, 1.0f);
    fn_800333A4(2);
    fn_7FC90BA4(&view, &kEye, &lbl_7FDCA040, &lbl_7FDCA028);
    fn_8003777C(&view, 0);

    fn_800347C8(4, 1, 0, 0, 1, 0, 0);
    fn_80034264(&light, kWhite);
    fn_80034614(4, kWhite);
    fn_800344AC(4, kBlack);
    fn_80033EF4(&light, 0.0f, 2.0f, 0.0f);
    fn_80033F04(&light, 0.0f, 1.0f, 0.0f);
    fn_80034164(&light, 0.0f, 0.0f, -1.0f);
    fn_80034174(&light, 0.0f, 0.0f, -1.0f);
    fn_8003428C(&light, 1);

    fn_80036AEC(0, 0, 0, 4);
    fn_80036920(0, 0, 0);
    fn_80036468(0, 15, 8, 2, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 4, 5, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_8003477C(1);
    fn_800366EC(1, *color);
    MTXLightFrustum(&toPicture, 1.03f, -1.03f, -1.03f, 1.03f, 1.0f, 0.5f, 0.5f, 0.5f, 0.5f);
    fn_80037078(1);
    fn_800370F8(0, 7, 0);

    // The whole picture gets the top side: what the ball leaves free is not empty then
    fn_8003785C(0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 4, 0);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_80036F74(0, 0, 0, 5);
    fn_80035284(map->mSides[4], 0);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    Send(-1.0f, 1.0f, -90.0f);
    Send(0.0f, 0.0f);
    Send(1.0f, 1.0f, -90.0f);
    Send(1.0f, 0.0f);
    Send(1.0f, -1.0f, -90.0f);
    Send(1.0f, 1.0f);
    Send(-1.0f, -1.0f, -90.0f);
    Send(0.0f, 1.0f);

    // Then the ball once for each side
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(10, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 10, 0, 4, 0);
    fn_800327D4(0, 0, 1, 30, 0, 125);
    fn_80036F74(1, 4, 5, 5);
    for (i = 0; i < 6; i++) {
        fn_80035284(map->mSides[i], 0);
        if (i >= 4) {
            fn_7FC90014(&matrix, 180.0f);
        } else {
            fn_7FC900A8(&matrix, 180.0f);
        }
        MTXRotRad(&turn, kAxes[i], 0.017453292f * kTurns[i]);
        MTXConcat(&matrix, &turn, &matrix);
        MTXConcat(&toPicture, &matrix, &matrix);
        MtxMulUnscaled(&matrix, &matrix, camera);
        fn_80037898(&matrix, 30, 0);
        fn_800377E8(&matrix, 0);
        fn_80037BB4(0);
        fn_800375AC(map->mBall, map->mBallSize);
    }

    fn_8003351C(0, 32, width, width);
    fn_80033620(width, width, format, 0);
    fn_80033D10(map->mPixels, 1);
    fn_80032D4C();
}
