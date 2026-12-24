#include "Game/Sun.hpp"

#include "Engine/HeightTerrain.hpp"
#include "Engine/Math.hpp"
#include "Game/Game.hpp"
#include "Game/Packages.hpp"
#include "Game/Sky.hpp"
#include "System/Memory.hpp"

extern SunAngles lbl_7FDB9D34[kNumMissionPhases][2];

Sun gSun;
Vec3 gSunDirection;
f32 gSunTime;
f32 gSunPart;
s32 gSunKey;

bool fn_7FCC9130(Vec3* direction) {
    *direction = gSunDirection;
    return true;
}

static inline f32 Mix(s32 a, s32 b, f32 part) { return (1.0f - part) / 255.0f * a + part / 255.0f * b; }

// How far the light is on its way to the later color.
static inline f32 LaterPart() {
    const ColorKey* key = MissionColorKeys() + gSunKey;
    if (key == nullptr) return 0.0f;
    while (gSunTime >= key[1].mTime) {
        key++;
        gSunKey++;
    }
    const f32 part = (gSunTime - key[0].mTime) / (key[1].mTime - key[0].mTime);
    return Mix(key[0].mLater, key[1].mLater, part);
}

static inline u8 Between(const u8& value, const u8& later, f32 part) { return u8(f32(value) + part * (later - value)); }

void fn_7FCC9158(Color* color, const Color* later) {
    const f32 part = LaterPart();
    color->r = Between(color->r, later->r, part);
    color->g = Between(color->g, later->g, part);
    color->b = Between(color->b, later->b, part);
}

u8 fn_7FCC9324(u8 value, u8 later) {
    const f32 part = LaterPart();
    return u8(f32(value) + part * (later - value));
}

void fn_7FCC945C(s32* time, s32* part) {
    const s32 now = s32(65536.0f * gSunPart);
    *time = now >> 8;
    *part = now & 0xFF;
}

// The last minute takes half as much again as is left of it.
static inline f32 SlowingDown(f32 left) { return 0.5f + -0.5f * left * left; }
static inline f32 Least(f32 a, f32 b) { return a <= b ? a : b; }

void fn_7FCC9490() {
    gSunTime += gGame.mDelta / 60.0f;
    f32 time;
    time = gSunTime;
    if (time > 9.5f && time < 10.5f) {
        time = 9.5f + SlowingDown(time - 10.5f);
    }
    gSunPart = Least(time / 10.0f, 0.999999f);
    switch (gGame.mMission) {
    case 11: SunNone(&gSunDirection); break;
    default: SunFind(&gSunDirection); break;
    }
}

static inline void Restart() {
    gSunKey = 0;
    gSunPart = 0.0f;
    gSunTime = 0.0f;
    gSunDirection.x = 0.0f;
    gSunDirection.y = -1.0f;
    gSunDirection.z = 0.0f;
}

void fn_7FCC9560() { Restart(); }

void fn_7FCC9590() {
    Restart();
    const void* data = fn_7FD5A8A4("sun_0", nullptr);
    if (data != nullptr) {
        MemCopy(&gSun, data, sizeof(gSun));
    } else {
        MemClear(&gSun, sizeof(gSun));
        Vec3 ahead;
        Mtx34 turn;
        ahead.x = 0.0f;
        ahead.y = 0.0f;
        ahead.z = 1.0f;
        fn_7FC8FF80(&turn, lbl_7FDB9D34[MissionPhase()][0].mPitch);
        fn_7FC908C0(&turn, lbl_7FDB9D34[MissionPhase()][0].mHeading);
        fn_7FC8FBEC(&gSun.mStart, &turn, &ahead);
    }
    SunFind(&gSunDirection);
}

void fn_7FCC967C() {}

// The sun goes from its first direction around an axis square to that.
void SunFind(Vec3* direction) {
    Vec3 first;
    Vec3 level;
    Vec3 axis;
    f32 cosine, xx, sine, degrees, z;
    degrees = gSunPart * gSun.mTurn;
    first = gSun.mStart;
    sine = fn_80053A18(0.017453292f * gSun.mWay);
    cosine = fn_80053884(0.017453292f * gSun.mWay);
    z = first.z;
    xx = first.x * first.x;
    // The level direction square to the first one, turned about that by mWay.
    level.x = z * (xx + cosine * (1.0f - xx)) - first.x * (z * ((1.0f - cosine) * first.x) + sine * first.y);
    level.y = z * (first.y * ((1.0f - cosine) * first.x) + sine * z) - first.x * (z * ((1.0f - cosine) * first.y) - sine * first.x);
    level.z = z * (z * ((1.0f - cosine) * first.x) - sine * first.y) - first.x * (z * z + cosine * (1.0f - z * z));
    fn_7FC90D50(&level);
    fn_7FC8FC40(&axis, &gSun.mStart, &level);
    fn_7FC90F94(direction, &gSun.mStart, &axis, -degrees);
    VecNeg(&level, direction);
    gSkyTime = 60.0f * gSunTime;
    gSkySunPos = level;
}

void SunNone(Vec3* direction) { *direction = gSkyDown; }
