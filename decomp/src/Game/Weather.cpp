#include "Game/Weather.hpp"
#include "Sdk/OS.hpp"

#include "Engine/Colors.hpp"
#include "Engine/TextureCache.hpp"
#include "Engine/Geometry.hpp"
#include "Engine/Math.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Game.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

struct GXTexRegion;

void WeatherMakeTexture(Weather* w);
u8 WeatherTexel(const Weather* w, f32 x, f32 y);
void WeatherMove(Weather* w, f32 dt);
void WeatherMatrix(Mtx34* out, f32 start, f32 end, f32 near, f32 far);

Weather* lbl_80096180;

void WeatherInit() {
    TextureCache* cache;
    Weather* w = static_cast<Weather*>(HeapAlloc(sizeof(Weather), 0));
    MemClear(w, sizeof(Weather));
    w->mNow.mLowColor.r = 255;
    w->mNow.mLowColor.g = 255;
    w->mNow.mLowColor.b = 255;
    w->mNow.mLowColor.a = 255;
    w->mNow.mHighColor.r = 255;
    w->mNow.mHighColor.g = 255;
    w->mNow.mHighColor.b = 255;
    w->mNow.mHighColor.a = 255;
    w->mNow.mDensity = 255;
    w->mNow.mNear = 50.0f;
    w->mNow.mFar = 650.0f;
    w->mNow.mStart[0] = 100.0f;
    w->mNow.mEnd[0] = -200.0f;
    MemCopy(&w->mTo, &w->mNow, sizeof(Fog));
    MemCopy(&w->mFrom, &w->mNow, sizeof(Fog));
    w->mTime = 1.0f;
    w->mPart = 1.0f;
    w->mDrawnInside = -1.0f;
    w->mDrawnDensity = 1;
    w->mBelow = true;
    w->mWidth = 128;
    w->mHeight = 64;
    w->mSize = fn_80034A10(w->mWidth, w->mHeight, 1, 0, 0);
    w->mPixels = static_cast<u8*>(HeapAlloc(w->mSize, 0));
    WeatherMakeTexture(w);
    fn_80034C34(&w->mTexture, w->mPixels, w->mWidth, w->mHeight, 1, 0, 0, 0);
    fn_80034ED0(&w->mTexture, 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    cache = fn_7FD33AC4(lbl_80096200);
    fn_7FD40634(cache, &w->mTexture);
    fn_7FD406C8(cache);
    lbl_80096180 = w;
}

void WeatherSetFog(u8 density, u8 r, u8 g, u8 b, u8 waves, f32 rate, f32 start, f32 end, f32 near, f32 far, f32 edge) {
    Weather* w = lbl_80096180;
    w->mNow.mStart[0] = start;
    w->mNow.mEnd[0] = end;
    w->mNow.mNear = near;
    w->mNow.mFar = far;
    w->mNow.mDensity = density;
    w->mNow.mLowColor.r = r;
    w->mNow.mLowColor.g = g;
    w->mNow.mLowColor.b = b;
    w->mNow.mHighColor.r = r;
    w->mNow.mHighColor.g = g;
    w->mNow.mHighColor.b = b;
    MemCopy(&w->mTo, &w->mNow, sizeof(Fog));
    MemCopy(&w->mFrom, &w->mNow, sizeof(Fog));
    w->mEdge[0] = edge;
    w->mRate = rate;
    w->mBelow = true;
    w->mWaves = waves;
    w->mTwoLayers = false;
}

void WeatherSetFrom(u8 density, u8 r, u8 g, u8 b, f32 start, f32 end, f32 near, f32 far) {
    Weather* w = lbl_80096180;
    w->mFrom.mStart[0] = start;
    w->mFrom.mEnd[0] = end;
    w->mFrom.mNear = near;
    w->mFrom.mFar = far;
    w->mFrom.mDensity = density;
    w->mFrom.mLowColor.r = r;
    w->mFrom.mLowColor.g = g;
    w->mFrom.mLowColor.b = b;
    w->mFrom.mHighColor.r = r;
    w->mFrom.mHighColor.g = g;
    w->mFrom.mHighColor.b = b;
}

void WeatherAddLayer(u8 r, u8 g, u8 b, f32 start, f32 end, f32 edge) {
    Weather* w = lbl_80096180;
    w->mNow.mStart[1] = start;
    w->mNow.mEnd[1] = end;
    w->mNow.mHighColor.r = r;
    w->mNow.mHighColor.g = g;
    w->mNow.mHighColor.b = b;
    MemCopy(&w->mTo, &w->mNow, sizeof(Fog));
    MemCopy(&w->mFrom, &w->mNow, sizeof(Fog));
    w->mEdge[1] = edge;
    w->mTwoLayers = true;
}

void WeatherSetAbove(u8 above) { lbl_80096180->mBelow = !above; }

u32 fn_7FD2CF18(u32 mode) {
    Weather* w = lbl_80096180;
    const u32 old = w->mMode;
    w->mMode = mode;
    return old;
}

void fn_7FD2CF2C(f32 part, f32 seconds) {
    Weather* w = lbl_80096180;
    if (seconds > 0.0f) {
        w->mPartFrom = w->mPart;
        w->mPartTo = part;
        w->mTime = 0.0f;
        w->mSpeed = 1.0f / seconds;
    } else {
        w->mPart = part;
        w->mTime = 1.0f;
    }
}

static inline u8* Settings(Weather* w) { return reinterpret_cast<u8*>(w); }

static inline void CopySettings(const u8* from, u8* to) { MemCopy(to, from, sizeof(lbl_80096180->mOld)); }

void WeatherSave() {
    Weather* w = lbl_80096180;
    CopySettings(Settings(w), w->mOld);
    w->mSaved = true;
}

void WeatherRestore() {
    Weather* w = lbl_80096180;
    CopySettings(w->mOld, Settings(w));
    w->mSaved = false;
}

static inline void FogMix(Fog* out, const Fog* a, const Fog* b, f32 part) {
    const f32 rest = 1.0f - part;
    out->mStart[0] = a->mStart[0] * part + b->mStart[0] * rest;
    out->mStart[1] = a->mStart[1] * part + b->mStart[1] * rest;
    out->mEnd[0] = a->mEnd[0] * part + b->mEnd[0] * rest;
    out->mEnd[1] = a->mEnd[1] * part + b->mEnd[1] * rest;
    out->mNear = a->mNear * part + b->mNear * rest;
    out->mFar = a->mFar * part + b->mFar * rest;
    out->mDensity = u8(a->mDensity * part + b->mDensity * rest);
    fn_7FD2A5AC(&out->mLowColor, &a->mLowColor, &b->mLowColor, part);
    fn_7FD2A5AC(&out->mHighColor, &a->mHighColor, &b->mHighColor, part);
}

void WeatherUpdate(f32 dt) {
    Weather* w = lbl_80096180;
    if (w->mMode != 0) {
        if (1.0f != w->mTime) WeatherMove(w, dt);
        const Fog* to = &w->mTo;
        const Fog* from = &w->mFrom;
        Fog* now = &w->mNow;
        f32 part;
        if (w->mWaves) {
            part = 0.025f + 0.95f * w->mPart + 0.025f * fn_80053A18(gGame.mTime);
        } else {
            part = w->mPart;
        }
        FogMix(now, to, from, part);

        const f32 low = w->mNow.mEnd[0] + w->mEdge[0];
        const f32 high = w->mNow.mEnd[1] + w->mEdge[1];
        const f32 y = fn_7FD33C50(lbl_80096200)->y;
        f32 inside;
        if (w->mBelow) {
            if (y < low) {
                inside = w->mRate * (low - y);
            } else if (w->mTwoLayers && y > high) {
                inside = w->mRate * (y - high);
            } else {
                inside = 0.0f;
            }
        } else {
            if (y > low) {
                inside = w->mRate * (y - low);
            } else {
                inside = 0.0f;
            }
        }
        w->xac_ = EaseInOut(FClamp(inside, 0.0f, 1.0f));

        w->mFromLow = w->mTwoLayers && w->mRate > 0.0f && y < low;

        if (w->xac_ != w->mDrawnInside || w->mNow.mDensity != w->mDrawnDensity) {
            WeatherMakeTexture(w);
            w->mDrawnInside = w->xac_;
            w->mDrawnDensity = w->mNow.mDensity;
        }
        Mtx34 m;
        WeatherMatrix(&m, w->mNow.mStart[0], w->mNow.mEnd[0], w->mNow.mNear, w->mNow.mFar);
        fn_80037898(&m, 0x5B, 0);
        if (w->mTwoLayers) {
            WeatherMatrix(&m, w->mNow.mStart[1], w->mNow.mEnd[1], w->mNow.mNear, w->mNow.mFar);
            fn_80037898(&m, 0x5E, 0);
        }
        fn_7FD408AC(&w->mTexture);
    }
}

void WeatherAddStages(TevStages* stages, u8 lowOnly) {
    Weather* w = lbl_80096180;
    s32 matrix, nextMatrix, color, nextColor;
    s32 stage;
    const s32 next = (stage = stages->mStage) + 1;
    const s32 map = stages->mMap;
    if (w->mFromLow) {
        matrix = 0x5E;
        nextMatrix = 0x5B;
        color = 15;
        nextColor = 14;
    } else {
        matrix = 0x5B;
        nextMatrix = 0x5E;
        color = 14;
        nextColor = 15;
    }
    fn_800350DC(&w->mTexture, fn_7FD408E4(&w->mTexture), map);
    fn_80036AEC(stage, fn_7FD2A980(stages, 0, 0, 0, 0, matrix), map, 255);
    fn_80036848(stage, color);
    fn_80036468(stage, 0, 14, 8, 15);
    fn_800364E8(stage, 7, 7, 7, 0);
    fn_7FD2A940(stages, 1, 0, 1);
    if (w->mTwoLayers && !lowOnly) {
        fn_80036AEC(next, fn_7FD2A980(stages, 0, 0, 0, 0, nextMatrix), map, 255);
        fn_80036848(next, nextColor);
        fn_80036468(next, 0, 14, 8, 15);
        fn_800364E8(next, 7, 7, 7, 0);
        fn_7FD2A940(stages, 1, 0, 0);
    }
}

// One byte for each pixel, in tiles of 8 by 4.
void WeatherMakeTexture(Weather* w) {
    u32 n = 0;
    u32 x, y, column, row;
    for (y = 0; y < w->mHeight; y += 4) {
        for (x = 0; x < w->mWidth; x += 8) {
            for (row = y; row < y + 4; row++) {
                for (column = x; column < x + 8; column++) w->mPixels[n++] = WeatherTexel(w, f32(column), f32(row));
            }
        }
    }
    DCFlushRange(w->mPixels, w->mSize);
}

u8 WeatherTexel(const Weather* w, f32 x, f32 y) {
    f32 value = x / (f32(w->mWidth) - 1.0f);
    y /= f32(w->mHeight) - 1.0f;
    value *= value;
    value = w->xac_ + value * (1.0f - w->xac_);
    value *= y * y;
    value *= 255.0f;
    return u8(FMin(value, w->mNow.mDensity));
}

void WeatherMove(Weather* w, f32 dt) {
    if ((w->mTime += dt * w->mSpeed) > 1.0f) w->mTime = 1.0f;
    w->mPart = w->mPartFrom + (w->mPartTo - w->mPartFrom) * EaseInOut(w->mTime);
}

// Texture coordinates from places in the world: how far down from start to end, and how far away.
void WeatherMatrix(Mtx34* out, f32 start, f32 end, f32 near, f32 far) {
    Mtx34 m;
    const f32 height = end - start;
    MemClear(&m, sizeof(m));
    m.m[0][1] = 1.0f / height;
    m.m[0][3] = -start / height;
    m.m[2][3] = 1.0f;
    fn_7FC90610(out, &m, fn_7FD33C48(lbl_80096200));
    const f32 from = -near;
    const f32 depth = -far - from;
    out->m[1][1] = 0.0f;
    out->m[1][0] = 0.0f;
    out->m[1][2] = 1.0f / depth;
    out->m[1][3] = -from / depth;
}
