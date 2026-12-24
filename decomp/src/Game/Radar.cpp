#include "Game/Radar.hpp"

#include "Engine/HeightTerrain.hpp"
#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/TileTerrain.hpp"
#include "Engine/Vec.hpp"
#include "Game/Ai.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/Game.hpp"
#include "Game/HeightRay.hpp"
#include "Game/Hud.hpp"
#include "Game/MissionTables.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Picture.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"

Radar lbl_7FDF6F20;

f32 gArcNarrow = 25.0f;                     // degrees
f32 gArcWide = 160.0f;
f32 gArcFrom = 0.05f;                       // of the radar's range
f32 gArcTo = 0.15f;
GXColor gGoalColor = {0xFF, 0x8F, 0x20, 0xC0};
GXColor gGoalColorBright = {0xFF, 0xDC, 0xDC, 0xC0};
s32 gGoalBlinks = 3;
f32 gGoalBlinkSpeed = 1.0f;
f32 gArrowFrom = 70.0f;                     // degrees
f32 gArrowTo = 50.0f;
f32 gArrowPlaceBelow = -0.023f;
f32 gArrowPlaceAbove = 0.216f;
f32 gArrowLengthBelow = 1.0f;
f32 gArrowLengthAbove = 0.63f;
f32 gArrowWidthBelow = 0.2f;
f32 gArrowWidthAbove = 0.14f;
GXColor gRadarDotColor = {0xFF, 0x00, 0x00, 0xFF};

// The objects of each group of dots, and the dots' colors by their looks.
const s32 kDotKinds[RadarDots::kNumGroups][2] = {
    {kNumObjectKinds, kNumObjectKinds}, {0x27, kNumObjectKinds}, {0x25, kNumObjectKinds}, {0x26, kNumObjectKinds}
};
const GXColor kDotColors[8] = {
    {0xFF, 0x50, 0x32, 0xFF}, {0x64, 0xFF, 0x64, 0xFF}, {0x0C, 0x11, 0xEF, 0xFF}, {0xFF, 0x43, 0x1D, 0xFF},
    {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}
};
const GXColor kStemColors[4] = {
    {0xFF, 0x50, 0x32, 0x80}, {0x64, 0xFF, 0x64, 0x80}, {0x0C, 0x11, 0xEF, 0x80}, {0xFF, 0x43, 0x1D, 0x80}
};

// One half to this power is 0.0005. The compiler's own function fills it in, written out here.
f32 gRadarBend;
void RadarStaticInit() { gRadarBend = fn_80054368(0.0005f) / fn_80054368(0.5f); }

void RadarSetUpDots(Radar* radar, u8 alpha) {
    Mtx34 m;
    fn_7FC8FC80(&m);
    fn_7FC8FF44(&m, 0.0f, 0.0f, radar->mAway);
    fn_7FCCB8FC(&lbl_7FDF6310, &m, radar->mAway);
    fn_8003777C(&m, 0);
    fn_8003785C(0);
    fn_800327C4();
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_80036F74(1, 4, 5, 0);
    fn_800347C8(4, 0, 0, 0, 0, 2, 1);
    fn_8003477C(1);
    fn_80036920(0, 0, 0);
    fn_80036468(0, 15, 10, 12, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 2, 6, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0xFF, 0xFF, 4);
    fn_80032AA4(0);
    fn_80036C8C(1);
    fn_800332EC(18, 0);
    fn_80033294(6, 0);
    gRadarDotColor.a = alpha;
    fn_80034614(4, gRadarDotColor);
    fn_800366EC(2, gRadarDotColor);
}

static inline f32 Clamp(f32 x, f32 low, f32 high) {
    if (x < low) return low;
    if (x > high) return high;
    return x;
}

static inline s32 PixelsOf(const PictureFile* file) { return file->mWidth * file->mHeight; }

void RadarMakeLens(Radar* radar) {
    s32 row;
    PictureFile* file;
    s32 i;
    s32 column;
    s32 at;
    f32 ySq;
    u16* to;
    f32 x;
    f32 y;
    // How far out the bent map still shows something at half its radius.
    x = 0.0f;
    while (x < radar->mRange) {
        if (radar->mRadius * (1.0f - fn_80053BEC(1.0f - x / radar->mRange, gRadarBend)) > 0.5f) break;
        x += 1.0f;
    }
    radar->mMapRange = 2.0f * x;

    to = radar->mLens.mFile->mColors;
    for (row = 0; row < 64; row++) {
        y = (row - 32.0f) / 32.0f;
        for (column = 0; column < 64; column++) {
            // in blocks of 4 by 4 pixels
            at = (((column >> 2) + ((row & ~3) << 2)) << 4) + ((row & 3) << 2);
            at += column & 3;
            ySq = y * y;
            x = (column - 32.0f) / 32.0f;
            const f32 scale = fn_80053BEC(fn_7FC8E954(x * x + ySq) / radar->mRadius, gRadarBend);
            const f32 moveX = Clamp(x * scale, -4.0f, 4.0f);
            const f32 moveY = Clamp(y * scale, -4.0f, 4.0f);
            to[at] = u8(128.0f + 32.0f * moveY) | u8(128.0f + 32.0f * moveX) << 8;
        }
    }
    DCStoreRange(reinterpret_cast<u32>(to), 64 * 64 * 2);

    file = radar->mStatic.mFile;
    for (i = 0; i < PixelsOf(file) / 2; i++) reinterpret_cast<u8*>(file->mColors)[i] = Random();
    DCStoreRange(reinterpret_cast<u32>(file->mColors), PixelsOf(file) / 2);
}

void RadarDrawMap(Radar* radar, f32 alpha) {
    if (!radar->mNumMaps) return;
    f32 roll, pitch, heading;
    Mtx44 projection;
    Mtx34 m;
    Mtx34 texture;
    PlacementEuler(&radar->mPlace, &roll, &pitch, &heading);
    fn_7FC90014(&m, 57.29578f * (heading - 3.1415927f));
    fn_7FC90820(&m, radar->mTilt);
    fn_7FC907F8(&m, 0.0f, 0.0f, radar->mAway);
    fn_7FCCB8FC(&lbl_7FDF6310, &m, radar->mAway);
    fn_8002FBEC(&texture, 2.0f * (radar->mPlace.mPos.x / radar->mRange), 2.0f * (radar->mPlace.mPos.z / radar->mRange), 0.0f);
    fn_80037898(&texture, 0x1E, 1);
    MTXPerspective(&projection, radar->mFovY, radar->mAspect, radar->mNear, radar->mFar);
    fn_7FCCB7F8(&lbl_7FDF6310, &projection);
    fn_8003761C(&projection, 0);
    fn_8003777C(&m, 0);
    fn_8003785C(0);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80032AA4(2);
    fn_800327D4(0, 1, 4, 0x3C, 0, 0x7D);
    fn_800327D4(1, 1, 5, 0x3C, 0, 0x7D);
    fn_800360B4(1);
    fn_80035F7C(0, 1, 2);
    fn_80035DA8(0, 0, 0);
    fn_80036128(0, 0, 1, 0, 1);
    GXColor color;
    f32 bend[2][3];
    bend[0][0] = radar->mBend;
    bend[0][1] = 0.0f;
    bend[0][2] = 0.0f;
    bend[1][0] = 0.0f;
    bend[1][1] = radar->mBend;
    bend[1][2] = 0.0f;
    fn_80035C48(1, bend, 1);

    Vec3 at;            // on the map
    at.x = radar->mPlace.mPos.x - radar->mMaps[0].mPos.x - radar->mMapRange;
    at.x *= radar->mMaps[0].mPerX;
    at.z = radar->mPlace.mPos.z - radar->mMaps[0].mPos.z - radar->mMapRange;
    at.z *= radar->mMaps[0].mPerZ;
    fn_8002FBEC(&texture, at.x, at.z, 0.0f);
    fn_8002FC28(&texture, &texture, radar->mMaps[0].mSizeX, radar->mMaps[0].mSizeZ, 1.0f);
    fn_80037898(&texture, 0x1E, 1);
    fn_80036C8C(2);
    fn_80036AEC(0, 0, 0, 0xFF);
    fn_80036AEC(1, 1, 1, 0xFF);
    fn_80036468(0, 15, 15, 15, 8);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    if (radar->mMaps[0].mUseAlpha)
        fn_800364E8(0, 7, 1, 4, 7);
    else
        fn_800364E8(0, 7, 1, 6, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036468(1, 15, 15, 15, 0);
    fn_8003656C(1, 0, 0, 0, 1, 0);
    fn_800364E8(1, 7, 0, 4, 7);
    fn_8003662C(1, 0, 0, 0, 1, 0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80031E54(14, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 4, 0);
    fn_80032340(0, 14, 1, 0, 0);
    color.r = radar->mMaps[0].mPicture.mRed;
    color.g = radar->mMaps[0].mPicture.mGreen;
    color.b = radar->mMaps[0].mPicture.mBlue;
    color.a = u8(radar->mMaps[0].mPicture.mAlpha * alpha);
    fn_800366EC(1, color);
    fn_80035284(&radar->mMaps[0].mPicture.mTexture, 0);
    fn_80035284(&radar->mEdge.mTexture, 1);
    fn_80035284(&radar->mLens.mTexture, 2);
    if (0.0f != radar->mNoise) {
        fn_80036C8C(3);
        fn_80032AA4(3);
        fn_800327D4(2, 1, 6, 0x3C, 0, 0x7D);
        fn_80031E54(15, 1);
        fn_80032340(0, 15, 1, 4, 0);
        fn_80036AEC(2, 2, 3, 0xFF);
        fn_80035284(&radar->mStatic.mTexture, 3);
        fn_80036468(2, 0, 8, 4, 15);
        fn_8003656C(2, 0, 0, 0, 1, 0);
        fn_800364E8(2, 0, 7, 7, 7);
        fn_8003662C(2, 0, 0, 0, 1, 0);
        color.a = u8(160.0f * FAbs(radar->mNoise));
        color.r = color.g = color.b = color.a;
        fn_800366EC(2, color);
        const f32 staticU = RandomUpTo(100) / 100.0f;
        const f32 staticV = RandomUpTo(100) / 100.0f;
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        GXPosition3f32(-1.0f, 0.0f, -1.0f);
        GXPosition2f32(at.x, at.z);
        GXTexCoord2u8(0, 0);
        GXPosition2f32(staticU, staticV);
        GXPosition3f32(1.0f, 0.0f, -1.0f);
        GXPosition2f32(at.x + radar->mMaps[0].mSizeX, at.z);
        GXTexCoord2u8(1, 0);
        GXPosition2f32(4.0f + staticU, staticV);
        GXPosition3f32(1.0f, 0.0f, 1.0f);
        GXPosition2f32(at.x + radar->mMaps[0].mSizeX, at.z + radar->mMaps[0].mSizeZ);
        GXTexCoord2u8(1, 1);
        GXPosition2f32(4.0f + staticU, 4.0f + staticV);
        GXPosition3f32(-1.0f, 0.0f, 1.0f);
        GXPosition2f32(at.x, at.z + radar->mMaps[0].mSizeZ);
        GXTexCoord2u8(0, 1);
        GXPosition2f32(staticU, 4.0f + staticV);
    } else {
        fn_80037BB4(0);
        fn_80033130(0x80, 0, 4);
        GXPosition3f32(-1.0f, 0.0f, -1.0f);
        GXPosition2f32(at.x, at.z);
        GXTexCoord2u8(0, 0);
        GXPosition3f32(1.0f, 0.0f, -1.0f);
        GXPosition2f32(at.x + radar->mMaps[0].mSizeX, at.z);
        GXTexCoord2u8(1, 0);
        GXPosition3f32(1.0f, 0.0f, 1.0f);
        GXPosition2f32(at.x + radar->mMaps[0].mSizeX, at.z + radar->mMaps[0].mSizeZ);
        GXTexCoord2u8(1, 1);
        GXPosition3f32(-1.0f, 0.0f, 1.0f);
        GXPosition2f32(at.x, at.z + radar->mMaps[0].mSizeZ);
        GXTexCoord2u8(0, 1);
    }
    fn_800360B4(0);
    fn_800360E0(0);
}

static inline f32 Heading(f32 x, f32 z) { return fn_7FC8E90C(12.566371f + fn_80053680(x, z), 6.2831855f); }

static inline f32 GoalHeading(const Radar* radar) { return Heading(radar->mGoalWay.x, radar->mGoalWay.z); }

static inline void Set(Vec3* out, f32 x, f32 y, f32 z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

void RadarDrawArc(Radar* radar, f32 alpha) {
    f32 roll, pitch, heading;
    Mtx34 m;
    GXColor color;
    Vec3 way;
    Vec3 point;
    Vec3 seen;
    Mtx34 scale;
    f32 t;
    PlacementEuler(&radar->mPlace, &roll, &pitch, &heading);
    if (radar->mGoal < 0) return;

    if (radar->mGoalTime < 1.0f) {
        t = (1.0f + fn_7FC8E860(3.1415927f * (2.0f * (radar->mGoalTime * gGoalBlinks)) - 1.5707964f)) / 2.0f;
        color.r = gGoalColor.r + s32(t * (gGoalColorBright.r - gGoalColor.r));
        color.g = gGoalColor.g + s32(t * (gGoalColorBright.g - gGoalColor.g));
        color.b = gGoalColor.b + s32(t * (gGoalColorBright.b - gGoalColor.b));
        t = radar->mGoalTime / (1.0f / gGoalBlinks);
        if (t < 1.0f)
            color.a = u8(255.0f * t);
        else
            color.a = 255;
    } else {
        color = gGoalColor;
    }
    color.a = u8(color.a * alpha);

    VecSub(&way, &radar->mGoalPos, &radar->mPlace.mPos);
    t = fn_7FC90A9C(&way);
    const f32 from = radar->mRange * gArcFrom + radar->mRange * FAbs(radar->mNoise);
    const f32 to = radar->mRange * gArcTo + radar->mRange * FAbs(radar->mNoise);
    f32 angle, width;
    if (t > from) {
        if (t > to) t = to;
        t = 1.0f - (t - from) / (to - from);
        if (t < 0.0f) return;
        angle = GoalHeading(radar) - 3.1415927f;
        width = 0.017453292f * (gArcNarrow + t * (gArcWide - gArcNarrow));
        t = 1.0f - t;
    } else {
        t = 0.0f;
    }
    color.a = u8((1.0f - radar->mArrow) * (color.a * t));
    if (!color.a) return;

    fn_7FC8FF80(&m, radar->mTilt);
    fn_7FC907F8(&m, 0.0f, 0.0f, radar->mAway);
    fn_7FCCB8FC(&lbl_7FDF6310, &m, radar->mAway);
    fn_8003777C(&m, 0);
    fn_8003785C(0);
    fn_80036A18(7, 0, 0, 7, 0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80032AA4(1);
    fn_800327D4(0, 1, 4, 0x3C, 0, 0x7D);
    fn_80036C8C(1);
    fn_80036AEC(0, 0, 0, 0xFF);
    fn_80036468(0, 15, 2, 8, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 1, 4, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 4, 0);
    fn_800366EC(1, color);
    fn_80035284(&radar->mArc.mTexture, 0);

    s32 count = s32(width / 0.08726646f);
    if (count <= 0) count = 1;
    t = width / count;
    alpha = 1.0f / count;       // from here on what u grows by
    Set(&point, 0.0f, 0.0f, 1.0f);
    fn_7FC8FC80(&scale);
    fn_7FC9077C(&scale, 0.9f);
    f32 u = 0.0f;
    fn_7FC90820(&scale, u);
    fn_80037BB4(0);
    fn_80033130(0xA0, 0, count + 1);
    GXPosition3f32(0.0f, 0.0f, 0.0f);
    GXPosition2f32(0.5f, 1.0f);
    angle -= 0.5f * width;
    u = 0.0f;
    while (count > 0) {
        Set(&point, fn_7FC8E6BC(angle), 0.0f, fn_7FC8E78C(angle));
        fn_7FC8F9F0(&seen, &scale, &point);
        GXPosition3f32(seen.x, seen.y, seen.z);
        GXPosition2f32(u, 0.0f);
        angle += t;
        u += alpha;
        count--;
    }
}

enum { kArrowSides = 16 };

void RadarDrawArrow(Radar* radar, f32 alpha) {
    s32 i;
    f32 angle = GoalHeading(radar);
    f32 step;
    Mtx34 m;
    fn_7FC8FF80(&m, radar->mTilt);
    fn_7FC907F8(&m, 0.0f, 0.0f, radar->mAway);
    fn_7FCCB8FC(&lbl_7FDF6310, &m, radar->mAway);
    fn_8003777C(&m, 0);
    fn_8003785C(0);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(0, 7, 0);
    fn_80037170(1);
    fn_800333A4(1);
    fn_800347C8(0, 0, 1, 1, 0, 2, 2);
    fn_8003477C(1);
    fn_80036920(0, 0, 0);
    fn_80036468(0, 15, 10, 12, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 1, 6, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0xFF, 0xFF, 4);
    fn_80032AA4(0);
    fn_80036C8C(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(11, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 11, 1, 5, 0);

    static GXColor colors[kArrowSides];
    static GXColor dark[kArrowSides];
    static bool made = false;
    if (!made) {            // nothing ever sets it, so this runs every time
        angle = 0.0f;
        step = 0.3926991f;
        for (i = kArrowSides - 1; i >= 0; i--) {
            f32 light = fn_7FC8E6BC(0.7853982f + angle);
            if (light < 0.0f) light = 0.0f;
            light *= light;
            colors[i].r = u8(gGoalColor.r + light * (gGoalColorBright.r - gGoalColor.r));
            colors[i].g = u8(gGoalColor.g + light * (gGoalColorBright.g - gGoalColor.g));
            colors[i].b = u8(gGoalColor.b + light * (gGoalColorBright.b - gGoalColor.b));
            colors[i].a = 0xFF;
            dark[i].r = colors[i].r / 2;
            dark[i].g = colors[i].g / 2;
            dark[i].b = colors[i].b / 2;
            dark[i].a = 0xFF;
            angle += step;
        }
    }

    // At first the arrow turns from the direction on the map to straight up or down.
    Vec3 way, end;
    Placement place;
    PlacementReset(&place);
    u8 opacity;
    f32 length, width;
    if (radar->mArrow < 1.0f) {
        opacity = u8(255.0f * radar->mArrow * alpha);
        angle = GoalHeading(radar) - 3.1415927f;
        Set(&way, fn_7FC8E6BC(angle), 0.0f, fn_7FC8E78C(angle));
        fn_7FC90D50(&way);
        Vec4 from, to, turn;
        fn_7FC8EBB0(&from, &way, 0.0f);
        if (radar->mGoalWay.y < 0.0f) {
            Set(&end, 0.0f, -1.0f, gArrowPlaceBelow);
            opacity >>= 2;
            length = gArrowLengthBelow;
            width = gArrowWidthBelow;
        } else {
            Set(&end, 0.0f, 1.0f, gArrowPlaceAbove);
            length = gArrowLengthAbove;
            width = gArrowWidthAbove;
        }
        fn_7FC90D50(&end);
        fn_7FC8F428(&to, &way, &end);
        fn_7FC8F0C4(&turn, &from, &to, radar->mArrow);
        fn_7FC8E9E0(&place.mAxis.y, &way, &turn);
    } else {
        if (radar->mGoalWay.y < 0.0f) {
            Set(&place.mAxis.y, 0.0f, -1.0f, gArrowPlaceBelow);
            opacity = u8(32.0f * alpha);
            length = gArrowLengthBelow;
            width = gArrowWidthBelow;
        } else {
            Set(&place.mAxis.y, 0.0f, 1.0f, gArrowPlaceAbove);
            opacity = u8(255.0f * alpha);
            length = gArrowLengthAbove;
            width = gArrowWidthAbove;
        }
        fn_7FC90D50(&place.mAxis.y);
    }
    VecNeg(&place.mAxis.y, &place.mAxis.y);
    fn_7FC90E7C(&place.mAxis.z, &place.mAxis.y);
    fn_7FC8FC40(&place.mAxis.x, &place.mAxis.z, &place.mAxis.y);
    PlacementMatrix(&place, &m);
    GXColor color;
    color.r = color.g = color.b = color.a = opacity;
    fn_800366EC(1, color);

    i = kArrowSides;
    step = 6.2831855f / i;
    fn_80037BB4(0);
    fn_80033130(0xA0, 0, kArrowSides + 2);
    GXPosition3f32(0.0f, 0.0f, 0.0f);
    GXColor4u8(gGoalColor.r, gGoalColor.g, gGoalColor.b, opacity);
    alpha = 0.75f * -length;
    angle = 0.0f;
    for (; i >= 0; i--) {
        Set(&way, width * fn_7FC8E6BC(angle), alpha, width * fn_7FC8E78C(angle));
        fn_7FC8F9F0(&end, &m, &way);
        GXPosition3f32(end.x, end.y, end.z);
        GXColor4u8(dark[i & (kArrowSides - 1)].r, dark[i & (kArrowSides - 1)].g,
                   dark[i & (kArrowSides - 1)].b, opacity);
        angle += step;
    }
    fn_800333A4(2);
    i = kArrowSides;
    step = 6.2831855f / i;
    fn_80037BB4(0);
    fn_80033130(0xA0, 0, kArrowSides + 2);
    GXPosition3f32(0.0f, 0.0f, 0.0f);
    GXColor4u8(gGoalColor.r, gGoalColor.g, gGoalColor.b, opacity);
    alpha = 0.75f * -length;
    angle = 0.0f;
    for (; i >= 0; i--) {
        Set(&way, width * fn_7FC8E6BC(angle), alpha, width * fn_7FC8E78C(angle));
        fn_7FC8F9F0(&end, &m, &way);
        GXPosition3f32(end.x, end.y, end.z);
        GXColor4u8(colors[i & (kArrowSides - 1)].r, colors[i & (kArrowSides - 1)].g,
                   colors[i & (kArrowSides - 1)].b, opacity);
        angle += step;
    }
}

static inline f32 Larger(f32 a, f32 b) { return a > b ? a : b; }

static inline s32 WidthOf(const Picture* picture) { return picture->mFile->mWidth; }
static inline s32 HeightOf(const Picture* picture) { return picture->mFile->mHeight; }

static inline void SetPixel(Radar* radar, f32 pixel) {
    radar->mMaps[radar->mNumMaps].mPixel = pixel;
    radar->mMaps[radar->mNumMaps].mPerX = 1.0f / (pixel * WidthOf(&radar->mMaps[radar->mNumMaps].mPicture));
    radar->mMaps[radar->mNumMaps].mPerZ = 1.0f / (pixel * HeightOf(&radar->mMaps[radar->mNumMaps].mPicture));
    radar->mMaps[radar->mNumMaps].mSizeX = 2.0f * radar->mMapRange * radar->mMaps[radar->mNumMaps].mPerX;
    radar->mMaps[radar->mNumMaps].mSizeZ = 2.0f * radar->mMapRange * radar->mMaps[radar->mNumMaps].mPerZ;
}

void RadarMakeHeightMap(Radar* radar) {
    s32 blocks;
    s32 pairs;
    s32 rows;
    s32 pair;
    s32 row;
    s32 at;
    s32 columns;
    u8* to;
    const HeightTerrain* terrain;
    f32 front;
    f32 pixel;
    f32 x;
    f32 left;
    f32 z;
    f32 low;
    f32 scale;
    if (!gHeightTerrains.mCount || radar->mNumMaps > 0) return;
    terrain = gHeightTerrains.mTerrains;
    const f32 width = terrain->mCell.x * (terrain->mColumns * terrain->mBlockCells);
    const f32 depth = terrain->mCell.z * (terrain->mColumns * terrain->mBlockCells);     // not mRows
    pixel = Larger(width, depth) / 400.0f;
    columns = s32(0.5f + width / pixel) + 7 & ~7;
    rows = s32(0.5f + depth / pixel) + 7 & ~7;
    fn_7FCC9BE8(&radar->mMaps[radar->mNumMaps].mPicture, columns, rows, 0, 0, true);

    left = terrain->mPos.x;
    front = terrain->mPos.z;
    low = -terrain->mPos.y;
    scale = 1.0f / terrain->mCell.y / 256.0f;
    blocks = columns >> 3;
    pairs = columns >> 1;
    to = reinterpret_cast<u8*>(radar->mMaps[radar->mNumMaps].mPicture.mFile->mColors);
    z = front;
    for (row = 0; row < rows; row++) {
        x = left;
        // two pixels in a byte, in blocks of 8 by 8
        at = (row >> 3) * blocks * 32;
        at += (row & 7) * 4;
        for (pair = 0; pair < pairs;) {
            f32 first, second;
            if (!HeightGround(&first, nullptr, x, z)) first = 0.0f;
            if (!HeightGround(&second, nullptr, x + pixel, z)) second = 0.0f;
            first = 0.5f + scale * (first + low);
            first *= first;
            second = 0.5f + scale * (second + low);
            second *= second;
            const long v = long(255.0f * first) + 8;
            const long high = v < 0 ? 0 : v > 255 ? 255 : v;
            const long w = long(255.0f * second) + 8;
            const long lower = w < 0 ? 0 : w > 255 ? 255 : w;
            to[at] = (high & 0xF0) | lower >> 4;
            pair++;
            if ((pair & 3) == 0)
                at += 29;
            else
                at++;
            x += 2.0f * pixel;
        }
        z += pixel;
    }
    radar->mMaps[radar->mNumMaps].mSmooth = false;
    radar->mMaps[radar->mNumMaps].mUseAlpha = false;
    SetPixel(radar, pixel);
    Set(&radar->mMaps[radar->mNumMaps].mPos, left, terrain->mPos.y, front);
    radar->mNumMaps++;
}

static inline void AddMap(Radar* radar, const char* name, f32 pixel, bool smooth, bool alphaToo) {
    radar->mMaps[radar->mNumMaps].mSmooth = smooth;
    radar->mMaps[radar->mNumMaps].mUseAlpha = false;
    fn_7FCC9A64(&radar->mMaps[radar->mNumMaps].mPicture, name, alphaToo);
    SetPixel(radar, pixel);
    Set(&radar->mMaps[radar->mNumMaps].mPos, 0.0f, 0.0f, 0.0f);
    if (gTileTerrain.mNumPatches > 0) {
        radar->mMaps[radar->mNumMaps].mPos.x = gTileTerrain.mPatches[0].mPos.x;
        radar->mMaps[radar->mNumMaps].mPos.z = gTileTerrain.mPatches[0].mPos.z;
    }
    radar->mNumMaps++;
}

void RadarLoad(Radar* radar) {
    bool heights = false;
    fn_7FCC9A64(&radar->mEdge, "sRdAplha", true);
    fn_7FCC9A64(&radar->mArc, "sRdObj", true);
    fn_7FCC9BE8(&radar->mLens, 64, 64, 3, 0, false);
    fn_7FCC9BE8(&radar->mStatic, 32, 32, 0, 0, false);
    radar->x330_.r = radar->x330_.g = radar->x330_.b = radar->x330_.a = 0xFF;
    radar->mFound = static_cast<ObjectId*>(HeapAlloc(Radar::kMaxFound * sizeof(ObjectId), 0));
    radar->mFovY = 100.4f;
    radar->mAspect = 1.3333334f;
    radar->mNear = 1.0f;
    radar->mFar = 1000.0f;
    radar->mTilt = 48.88f;
    radar->mAway = -2.9f;
    radar->mRadius = 0.8f;
    radar->mHeight = 0.025f;
    radar->mStem = 0.02f;
    radar->mTurnsAll = false;
    radar->mFixedHeight = !radar->mTurnsAll;
    radar->mCameraHeight = 0.0f;
    radar->mNoise = 0.0f;
    radar->mRange = fn_7FC08484();
    RadarMakeLens(radar);
    radar->mNumMaps = 0;
    if (gHeightTerrains.mCount > 0) heights = true;

    switch (gGame.mMission) {
    case kMissionDs1:
        if (gGame.mMissionPart == 2) {
            AddMap(radar, "extra/ovRMap", 16.0f, true, false);
            radar->mBend = 0.15f;
            Set(&radar->mMaps[0].mPos, 0.0f, 0.0f, -1015.0f);
            radar->mCameraHeight = -80.0f;
        } else {
            AddMap(radar, "extra/ovRMap", 16.0f, true, false);
            radar->mBend = 0.15f;
        }
        radar->mMaps[0].mPicture.mAlpha = 0xC0;
        break;
    case kMissionIson: radar->mTurnsAll = true; break;
    case kMissionHoth: radar->mCameraHeight = -180.0f; break;
    case kMissionMaw:
        if (gGame.mMissionPart == 0) radar->mTurnsAll = true;
        radar->mCameraHeight = -20.0f;
        break;
    case kMissionRazor: radar->mTurnsAll = true; break;
    case kMissionKothlis: radar->mCameraHeight = -330.0f; break;
    case kMissionPrefsbelt: radar->mCameraHeight = -220.0f; break;
    case kMissionBespin:
        if (gGame.mMissionPart == 1) {
            AddMap(radar, "extra/ovRMap", 16.0f, false, true);
            radar->mMaps[0].mPicture.mAlpha = 0xC0;
            radar->mBend = 0.4f;
        } else if (gGame.mMissionPart == 0) {
            radar->mTurnsAll = true;
        }
        break;
    case kMissionEndor: radar->mTurnsAll = true; break;
    case kMissionDs2:
        if (gGame.mMissionPart == 0 || gGame.mMissionPart == 2) {
            AddMap(radar, "extra/ovRMap", 16.0f, true, false);
            radar->mBend = 0.15f;
            Set(&radar->mMaps[0].mPos, 0.0f, 0.0f, -1015.0f);
            radar->mMaps[0].mPicture.mAlpha = 0xC0;
            radar->mCameraHeight = -20.0f;
        }
        break;
    case kMissionYavin:
    case kMission16:
        AddMap(radar, "extra/ovRMap", 16.0f, true, false);
        radar->mBend = 0.15f;
        Set(&radar->mMaps[0].mPos, 0.0f, 0.0f, -1015.0f);
        radar->mMaps[0].mPicture.mAlpha = 0xC0;
        radar->mCameraHeight = -20.0f;
        break;
    case kMissionAsteroids: radar->mTurnsAll = true; break;
    case kMissionTatooine:
    case kMissionEscape:
    case kMissionEndurance:
    case kMissionDefence: break;
    }

    if (radar->mNumMaps == 0 && !heights) {
        AddMap(radar, "sRdGrid", 15.625f * radar->mRange / 4000.0f, true, false);
        radar->mMaps[0].mPicture.mAlpha = 0xDC;
        radar->mBend = 0.1f;
        radar->mMaps[0].mUseAlpha = true;
    } else if (radar->mNumMaps == 0 && heights) {
        RadarMakeHeightMap(radar);
        radar->mMaps[0].mPicture.mAlpha = 0xDC;
    }
    radar->mNumGoals = -1;
    radar->mGoal = -1;
    radar->mArrow = 0.0f;
    radar->mArrowState = Radar::kArrowHidden;
}

void RadarNew(Radar* radar) { radar->mNotLoaded = true; }

void RadarFree(Radar* radar) {
    if (radar->mNotLoaded) return;
    HeapFree(radar->mFound);
    fn_7FCC9E20(&radar->mMaps[0].mPicture);
    fn_7FCC9E20(&radar->mArc);
    fn_7FCC9E20(&radar->mEdge);
    fn_7FCC9E20(&radar->mLens);
    fn_7FCC9E20(&radar->mStatic);
}

void RadarUpdate(Radar* radar, f32 dt) {
    if (radar->mNotLoaded) {
        radar->mNotLoaded = false;
        RadarLoad(radar);
    }
    if (radar->mGoalTime < 1.0f) radar->mGoalTime += gGoalBlinkSpeed * dt;
    if (0.0f != radar->mNoise) {
        if (radar->mNoise > 0.0f && radar->mNoise < 1.0f) {
            if ((radar->mNoise += 0.25f * dt) > 1.0f) radar->mNoise = 1.0f;
        }
        if (radar->mNoise < 0.0f) {
            if ((radar->mNoise += dt) >= 0.0f) radar->mNoise = 0.0f;
        }
    }
}

// Returns how many more it found.
static inline s32 FindMore(Radar* radar, s32 count, const s32* kinds) {
    if (count >= Radar::kMaxFound) return 0;
    return ObjectsWithin(&radar->mFound[count], Radar::kMaxFound - count, &radar->mPlace, kinds, radar->mRange);
}

void RadarFindDots(Radar* radar, RadarDots* dots) {
    s32 group;
    s32 count;
    Vec3* pos;
    u8* order;
    u8* look;
    s32 color;
    s32 most;
    s32 wait;
    s32 i;
    f32* stem;
    f32 height;
    // While it is jammed only every so many dots are drawn.
    if (0.0f != radar->mNoise) {
        if (1.0f == FAbs(radar->mNoise)) {
            most = wait = 10000000;
        } else {
            most = s32(10.0f * FAbs(radar->mNoise)) + 1;
            wait = RandomUpTo(most + 1);
        }
    } else {
        wait = 0;
        most = 0;
    }

    if (radar->mGoal >= 0) {
        dots->mFirst = 1;
        dots->mPos[0] = radar->mGoalPos;
        dots->mOrder[0] = 0;
        dots->mLooks[0] = 2;
    } else {
        dots->mFirst = 0;
    }
    count = dots->mFirst;
    for (i = 0; i < RadarDots::kNumGroups; i++) {
        count += FindMore(radar, count, kDotKinds[i]);
        dots->mEnds[i] = count;
    }
    if (count == 0) return;

    group = 0;
    color = 3;
    pos = &dots->mPos[dots->mFirst];
    order = &dots->mOrder[dots->mFirst];
    look = &dots->mLooks[dots->mFirst];
    for (i = dots->mFirst; i < count; i++, pos++, order++, look++) {
        while (i >= dots->mEnds[group] && group < RadarDots::kNumGroups - 1) {
            color--;
            group++;
        }
        const WObject* object = ObjectResolve(radar->mFound[i]);
        *pos = object->mPlace.mPos;
        *order = i;
        const u32 flags = object->mFlags;
        s32 looks = flags & 0x10000 ? color | RadarDots::kFlat : color;
        if (wait) looks |= RadarDots::kJammed;
        looks = flags & 0x20000 ? looks | RadarDots::kWhite : looks;
        *look = looks;
        if (--wait < 0) wait = most;
    }

    Mtx34 m;
    PlacementMatrix(&radar->mPlace, &m);
    fn_7FC9025C(&m, &m);
    fn_7FC908C0(&m, 180.0f);
    fn_7FC90730(&m, 1.0f / radar->mRange, radar->mHeight, 1.0f / radar->mRange);
    fn_7FC8FAD4(dots->mPos, &m, dots->mPos, count);
    pos = dots->mPos;
    stem = dots->mStems;
    look = dots->mLooks;
    for (i = 0; i < count; i++, pos++, look++, stem++) {
        if (*look & RadarDots::kFlat) pos->y = 0.0f;
        height = pos->y * pos->y;
        if (height > 10.0f) height = 10.0f;
        if (pos->y >= 0.0f) {
            *look |= RadarDots::kAbove;
            *stem = height * radar->mStem;
        } else {
            *stem = height * -radar->mStem;
        }
        pos->y = 0.0f;
        const f32 length = fn_7FC90D50(pos);
        const f32 scale = radar->mRadius * (1.0f - fn_80053BEC(1.0f - length, gRadarBend));
        pos->x *= scale;
        pos->z *= scale;
        f32 left;
        if (length >= 0.4f || (left = 2.0f + 1.0f / (2.0f * length - 1.0f)) < 0.0f) left = 0.0f;
        *stem *= left;
    }
    fn_7FC8FF80(&m, radar->mTilt);
    fn_7FC8FAD4(dots->mPos, &m, dots->mPos, count);
}

RadarDots gRadarDots;

static inline const GXColor& StemColor(s32 look) { return kStemColors[look & RadarDots::kColor]; }
static inline const GXColor& DotColor(s32 look) { return kDotColors[look & (RadarDots::kColor | RadarDots::kWhite)]; }

static inline void PutPoint(const Vec3* pos) { GXPosition3f32(pos->x, pos->y, pos->z); }
static inline void PutAbove(const Vec3* pos, f32 up) { GXPosition3f32(pos->x, pos->y + up, pos->z); }

static inline void SetDotColor(GXColor color) { fn_80034614(4, color); }

static inline void DrawDot(const RadarDots* dots, s32 i, s32 look) {
    const f32 stem = dots->mStems[i];
    if (0.0f != stem) {
        SetDotColor(StemColor(look));
        fn_80037BB4(0);
        fn_80033130(0xA8, 0, 2);
        PutPoint(&dots->mPos[i]);
        PutAbove(&dots->mPos[i], stem);
    }
    SetDotColor(DotColor(look));
    fn_80037BB4(0);
    fn_80033130(0xB8, 0, 1);
    PutAbove(&dots->mPos[i], stem);
}

void RadarDraw(Radar* radar, s32 pass, f32 alpha) {
    RadarDots* dots = &gRadarDots;
    s32 left;
    const u8* order;
    if (radar->mNotLoaded) return;
    fn_7FD33BDC(lbl_80096200);
    if (pass == 0) {
        radar->mPlace = CameraNow()->mPlace;
        if (!radar->mTurnsAll) {
            radar->mPlace.mAxis.z.y = 0.0f;
            fn_7FC90D50(&radar->mPlace.mAxis.z);
            radar->mPlace.mAxis.y.x = 0.0f;
            radar->mPlace.mAxis.y.y = 1.0f;
            radar->mPlace.mAxis.y.z = 0.0f;
            if (radar->mFixedHeight) radar->mPlace.mPos.y = radar->mCameraHeight;
            PlacementSquareClean(&radar->mPlace);
        }
        RadarFindGoal(radar, &radar->mPlace.mPos);
        RadarFindDots(radar, dots);
        if (radar->mGoal >= 0) dots->mPos[0].y += dots->mStems[0];
        if (dots->mEnds[RadarDots::kNumGroups - 1] > 0) {
            Mtx44 projection;
            MTXPerspective(&projection, radar->mFovY, radar->mAspect, radar->mNear, radar->mFar);
            fn_7FCCB7F8(&lbl_7FDF6310, &projection);
            fn_8003761C(&projection, 0);
            RadarSetUpDots(radar, u8(255.0f * alpha));
            left = dots->mEnds[RadarDots::kNumGroups - 1];
            order = &dots->mOrder[dots->mFirst];
            for (; left > dots->mFirst; left--, order++) {
                const s32 i = *order;
                const s32 look = dots->mLooks[i];
                if ((look & (RadarDots::kJammed | RadarDots::kAbove)) == 0) DrawDot(dots, i, look);
            }
        }
        RadarDrawMap(radar, alpha);
        RadarDrawArc(radar, alpha);
    } else if (dots->mEnds[RadarDots::kNumGroups - 1] > 0) {
        Mtx44 projection;
        MTXPerspective(&projection, radar->mFovY, radar->mAspect, radar->mNear, radar->mFar);
        fn_7FCCB7F8(&lbl_7FDF6310, &projection);
        fn_8003761C(&projection, 0);
        if (radar->mGoal >= 0 && radar->mArrow > 0.0f) RadarDrawArrow(radar, alpha);
        RadarSetUpDots(radar, u8(255.0f * alpha));
        left = dots->mEnds[RadarDots::kNumGroups - 1];
        order = &dots->mOrder[dots->mFirst];
        for (; left > dots->mFirst; left--, order++) {
            const s32 i = *order;
            const s32 look = dots->mLooks[i];
            if ((look & (RadarDots::kJammed | RadarDots::kAbove)) == RadarDots::kAbove) DrawDot(dots, i, look);
        }
    }
}

static inline LevelObject* ObjectOfRef(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF || (ref >> 16 & 0xFF) != 0) return nullptr;
    return gLevel.mData->mObjects[(ref & 0xFFFF) - 1];
}

static inline LevelObject* RealObjectOfRef(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF || (ref >> 16 & 0xFF) != 0) return nullptr;
    LevelObject* object = gLevel.mData->mObjects[(ref & 0xFFFF) - 1];
    if (object->mClass == 0) return object;
    return nullptr;
}

// What a number stands for: 0 a level object, 9 nothing
static inline s32 RefClass(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF) return 9;
    switch (ref >> 16 & 0xFF) {
    case 0:
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8: return ref >> 16 & 0xFF;
    }
    return 9;
}

static inline s32 FlagNumber(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF) return 0;
    if ((ref >> 16 & 0xFF) == 3) return ref & 0xFFFF;
    if ((ref >> 16 & 0xFF) == 1) return (ref & 0xFFFF) + 0x80;
    return 0;
}

static inline s32 CounterNumber(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF || (ref >> 16 & 0xFF) != 4) return 0;
    return ref & 0xFFFF;
}

void RadarFindGoal(Radar* radar, const Vec3* pos) {
    Vec3 way;
    f32 measure;            // the square of a distance, then degrees
    f32 bestSq;
    RadarGoal* goal;
    s32 best;
    s32 i;
    if (radar->mNumGoals < 0) {
        radar->mNumGoals = 0;
        for (StateRef ref = LevelNextOfKind(RadarGoal::kKind, 0); RefClass(ref) == 0; ref = LevelNextOfKind(RadarGoal::kKind, ref)) {
            radar->mGoals[radar->mNumGoals] = reinterpret_cast<RadarGoal*>(ObjectOfRef(ref));
            if (++radar->mNumGoals >= Radar::kMaxGoals) break;
        }
    }

    i = 0;
    best = -1;
    for (; i < radar->mNumGoals; i++) {
        goal = radar->mGoals[i];
        bool holds = true;
        const s32 flag = FlagNumber(goal->mFrom.mFlag);
        if (flag != 0 && !TestFlag(flag)) holds = false;
        if (holds) {
            const s32 counter = CounterNumber(goal->mFrom.mCounter);
            if (counter != 0) {
                const s32 value = lbl_7FDE82A4[counter & 0x7F];
                switch (goal->mFrom.mCompare) {
                case 0: holds = value == goal->mFrom.mValue; break;
                case 1: holds = value != goal->mFrom.mValue; break;
                case 2: holds = value < goal->mFrom.mValue; break;
                case 3: holds = value <= goal->mFrom.mValue; break;
                case 4: holds = value > goal->mFrom.mValue; break;
                case 5: holds = value >= goal->mFrom.mValue; break;
                }
            }
        }
        if (holds) {
            const s32 untilFlag = FlagNumber(goal->mUntil.mFlag);
            if (untilFlag != 0 && TestFlag(untilFlag)) holds = false;
            if (holds) {
                const s32 counter = CounterNumber(goal->mUntil.mCounter);
                if (counter != 0) {
                    const s32 value = lbl_7FDE82A4[counter & 0x7F];
                    switch (goal->mUntil.mCompare) {
                    case 0: holds = !(value == goal->mUntil.mValue); break;
                    case 1: holds = !(value != goal->mUntil.mValue); break;
                    case 2: holds = !(value < goal->mUntil.mValue); break;
                    case 3: holds = !(value <= goal->mUntil.mValue); break;
                    case 4: holds = !(value > goal->mUntil.mValue); break;
                    case 5: holds = !(value >= goal->mUntil.mValue); break;
                    }
                }
            }
        }
        if (holds) {
            const LevelObject* target = RealObjectOfRef(goal->mObject);
            if (target) {
                const ObjectId id = LevelObjectFirst(target, nullptr);
                const WObject* object;
                if (id != kNoObject && (object = ObjectById(id)) != nullptr)
                    goal->mPos = object->mPlace.mPos;
                else
                    goal->mPos = target->mPos;
            }
            VecSub(&way, &goal->mPos, pos);
            measure = VecLengthSq(&way);
            if (best < 0 || measure < bestSq) {
                bestSq = measure;
                best = i;
            }
        } else if (i == radar->mGoal) {
            radar->mGoal = -1;
        }
    }

    // Another goal has to be clearly nearer than the one before.
    if (radar->mGoal >= 0 && best != radar->mGoal) {
        VecSub(&way, &radar->mGoals[radar->mGoal]->mPos, pos);
        measure = 1.5625f * VecLengthSq(&way);
        if (best >= 0 && measure > bestSq) {
            radar->mGoal = best;
            radar->mGoalTime = 0.0f;
        }
    } else if (radar->mGoal < 0) {
        radar->mGoal = best;
        radar->mGoalTime = 0.0f;
    }

    if (radar->mGoal < 0) return;
    radar->mGoalPos = radar->mGoals[radar->mGoal]->mPos;
    Mtx34 m;
    PlacementMatrix(&radar->mPlace, &m);
    fn_7FC9025C(&m, &m);
    fn_7FC8F9F0(&radar->mGoalSeen, &m, &radar->mGoalPos);
    fn_7FC90DE4(&radar->mGoalWay, &radar->mGoalSeen);
    measure = 57.29578f * FAbs(fn_7FC8DE10(radar->mGoalWay.y) - 1.5707964f);
    if ((radar->mArrowState == Radar::kArrowHidden || radar->mArrowState == Radar::kArrowDisappears) && measure > gArrowFrom)
        radar->mArrowState = Radar::kArrowAppears;
    else if (radar->mArrowState == Radar::kArrowAppears && measure < gArrowTo)
        radar->mArrowState = Radar::kArrowDisappears;
    if (radar->mArrowState == Radar::kArrowAppears) {
        if ((radar->mArrow += 4.0f * gGame.mDelta) > 1.0f) radar->mArrow = 1.0f;
    } else if (radar->mArrowState == Radar::kArrowDisappears) {
        if ((radar->mArrow -= 4.0f * gGame.mDelta) <= 0.0f) {
            radar->mArrow = 0.0f;
            radar->mArrowState = Radar::kArrowHidden;
        }
    }
}

void RadarJam(Radar* radar, bool on) {
    if (on)
        radar->mNoise = 0.0f == radar->mNoise ? 0.01f : radar->mNoise < 0.0f ? -radar->mNoise : radar->mNoise;
    else
        radar->mNoise = 0.0f == radar->mNoise ? 0.0f : radar->mNoise < 0.0f ? radar->mNoise : -radar->mNoise;
}
