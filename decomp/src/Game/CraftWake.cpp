#include "Game/CraftWake.hpp"

#include "Engine/HeightSurface.hpp"
#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/CameraView.hpp"
#include "Game/Effects.hpp"
#include "Game/Game.hpp"
#include "Game/HeightRay.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Smoke.hpp"
#include "System/Random.hpp"

// The heights of the ground and of the water there, with their normals; false where there is none
// A particle; the last two are its age and the frames it takes, a guess

static WakeShape kXWingWake = {
    {{5.0f, 1.2f, -5.0f}, {-5.0f, 1.2f, -5.0f}, {-5.0f, -1.2f, -5.0f}, {5.0f, -1.2f, -5.0f}}, 10.0f};
static WakeShape kBWingWake = {
    {{8.0f, 1.2f, -5.0f}, {-7.0f, 1.2f, -5.0f}, {-7.0f, -1.2f, -5.0f}, {8.0f, -1.2f, -5.0f}}, 10.0f};
static WakeShape kAWingWake = {
    {{2.0f, 1.2f, -4.0f}, {-2.0f, 1.2f, -4.0f}, {-2.0f, -0.8f, -4.0f}, {2.0f, -0.8f, -4.0f}}, 10.0f};
static WakeShape kCloudCarWake = {
    {{2.0f, 1.2f, -3.0f}, {-2.0f, 1.2f, -3.0f}, {-2.0f, -0.5f, -3.0f}, {2.0f, -0.5f, -3.0f}}, 10.0f};
static WakeShape kSnowspeederWake = {
    {{2.1f, 1.0f, -3.0f}, {-2.1f, 1.0f, -3.0f}, {-2.1f, -0.6f, -3.0f}, {2.1f, -0.6f, -3.0f}}, 3.0f};
static WakeShape kYWingWake = {
    {{4.6f, 1.1f, -6.0f}, {-4.6f, 1.1f, -6.0f}, {-4.6f, -1.1f, -6.0f}, {4.6f, -1.1f, -6.0f}}, 10.0f};
static WakeShape kFalconWake = {
    {{8.0f, 1.9f, -11.0f}, {-8.0f, 1.9f, -11.0f}, {-8.0f, -1.8f, -11.0f}, {8.0f, -1.8f, -11.0f}}, 11.0f};
static WakeShape kTieWake = {
    {{3.6f, 3.8f, -4.5f}, {-3.6f, 3.8f, -4.5f}, {-3.6f, -3.8f, -4.5f}, {3.6f, -3.8f, -4.5f}}, 10.0f};
static WakeShape kVaderWake = {
    {{3.5f, 2.8f, -4.0f}, {-3.5f, 2.8f, -4.0f}, {-3.5f, -2.8f, -4.0f}, {3.5f, -2.8f, -4.0f}}, 10.0f};
static WakeShape kSkyhopperWake = {
    {{1.5f, 7.0f, -3.0f}, {-1.5f, 7.0f, -3.0f}, {-5.5f, -2.5f, -3.0f}, {5.5f, -2.5f, -3.0f}}, 10.0f};
static WakeShape kShuttleWake = {
    {{7.6f, 20.0f, -5.0f}, {-7.6f, 20.0f, -5.0f}, {-7.6f, 1.5f, -5.0f}, {7.6f, 1.5f, -5.0f}}, 10.0f};
static WakeShape kSlaveWake = {
    {{6.0f, 10.0f, -5.0f}, {-6.0f, 10.0f, -5.0f}, {-6.0f, -7.0f, -5.0f}, {6.0f, -7.0f, -5.0f}}, 10.0f};
static WakeShape kNsfWake = {
    {{2.9f, 0.8f, -1.0f}, {-2.9f, 0.8f, -1.0f}, {-2.9f, -0.5f, -1.0f}, {2.9f, -0.5f, -1.0f}}, 10.0f};
static WakeShape kRudiWake = {
    {{1.5f, 1.0f, -3.0f}, {-1.5f, 1.0f, -3.0f}, {-1.5f, -0.8f, -3.0f}, {1.5f, -0.8f, -3.0f}}, 3.0f};

static WakeShape* const kWakes[kNumCraftClasses] = {
    &kXWingWake, &kBWingWake, &kAWingWake, &kCloudCarWake, &kSnowspeederWake, &kYWingWake, &kFalconWake, nullptr, &kTieWake, &kVaderWake, &kSkyhopperWake, &kShuttleWake, &kSlaveWake, &kNsfWake, &kRudiWake};

// The corners before and after each, by the corner's number and that plus 2
static const s16 kNeighbors[6] = {3, 0, 1, 2, 3, 0};

Vec3 gWakePull = {0.0f, 4.0f, 0.0f};
Vec3 gWakeMark[4] = {{-1.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 0.0f}, {1.0f, -1.0f, 0.0f}, {-1.0f, -1.0f, 0.0f}};
CraftWake gCraftWake;

static inline void Set(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// The height of what is below, the ground or water
static inline f32 HeightBelow(const Vec3* pos, bool* onWater) {
    f32 ground, water;
    RayHit hit;
    Vec3 from, down;
    if (!HeightGroundAndWater(pos->x, pos->z, &ground, &water, nullptr, nullptr)) {
        VecAddScaled(&from, pos, &gGame.x1d4_.mAxis.y, 20.0f);
        VecNeg(&down, &gGame.x1d4_.mAxis.y);
        *onWater = false;
        if (!fn_7FCACF80(&from, &down, 0xC, &hit, nullptr, 0, nullptr, 0, 200.0f)) return -1e37f;
        return hit.mSpot.y;
    }
    *onWater = water > ground;
    return ground > water ? ground : water;
}

f32 CraftWakeFind(const Mtx34* place, const WakeShape* shape, Vec3* spot, Vec3* corner, Vec3* nextWay, Vec3* lastWay,
                  f32* nextLength, f32* lastLength, bool* onWater) {
    Vec3 corners[4];
    f32 above[4];
    f32 ground[4];
    bool water[4];
    Vec3 top, down, way;
    f32 part;
    s32 i, lowest;
    for (i = 0, lowest = 0; i < 4; i++) {
        fn_7FC8F9F0(&corners[i], place, &shape->mCorners[i]);
        ground[i] = HeightBelow(&corners[i], &water[i]);
        above[i] = corners[i].y - ground[i];
        if (above[i] < above[lowest]) lowest = i;
    }
    if (above[lowest] < gCraftWake.mHeight) {
        *onWater = water[lowest];
        const f32 strength = (gCraftWake.mHeight - above[lowest]) / gCraftWake.mHeight;
        Set(&top, corners[lowest].x, gCraftWake.mHeight + corners[lowest].y - above[lowest], corners[lowest].z);
        Set(spot, top.x, 0.1f + ground[lowest], top.z);
        VecNeg(&down, &gGame.x1d4_.mAxis.y);

        VecSub(&way, &corners[kNeighbors[lowest + 2]], &corners[lowest]);
        f32 length = fn_7FC90D50(&way);
        if (RayPlane(&part, &corners[lowest], &way, &top, &down, length)) length *= part;
        f32 flat = 1.0f - FAbs(VecDot(&gGame.x1d4_.mAxis.y, &way));
        *corner = corners[lowest];
        *nextLength = length * flat;
        *nextWay = way;

        VecSub(&way, &corners[kNeighbors[lowest]], &corners[lowest]);
        length = fn_7FC90D50(&way);
        if (RayPlane(&part, &corners[lowest], &way, &top, &down, length)) length *= part;
        flat = 1.0f - FAbs(VecDot(&gGame.x1d4_.mAxis.y, &way));
        *lastLength = length * flat;
        *lastWay = way;
        return strength;
    }
    return -1.0f;
}

void CraftWakeSpray(const Placement* place, const Vec3* from, const Vec3* way, f32 length, f32 strength, bool onWater) {
    Vec3 pos;
    Vec3 velocity;
    Color color = {0xEB, 0xF5, 0xFF, 0x3C};
    HeightColorAt(&color, from);
    if (length < 0.01f) return;
    f32 turning = 30.0f;
    f32 share = 1.0f;
    f32 left = 80.0f * share;
    left = FClamp(left, 15.0f, 60.0f);
    const f32 step = gGame.mDelta / left;
    f32 age = 0.0f;
    for (; left > 0.0f; left -= 1.0f) {
        if (onWater) {
            color = gCraftWake.mWaterColors[gCraftWake.mNextColor & 7];
            gCraftWake.mNextColor++;
        }
        color.a = 40 + RandomUpTo(70);
        const f32 along = RandomFloat();
        f32 up = fn_80053A18(0.017453292f * (180.0f * along));
        up += 0.4f * RandomFloat() - 0.2f;
        VecAddScaled(&pos, from, way, length * (along + 0.4f * RandomFloat() - 0.2f));
        VecAddScaled(&pos, &pos, &gGame.x1d4_.mAxis.y, up * (gCraftWake.mHeight * (1.0f - strength) * RandomFloat()));
        VecScale(&velocity, &place->x30_, 0.3f);
        fn_7FC90F94(&velocity, &velocity, &place->mAxis.x, -RandomFloatRange(2.0f, 10.0f));
        const f32 size = RandomFloatRange(0.3f, 0.8f);
        const f32 size2 = RandomFloatRange(size, 1.0f + size);
        const f32 f3 = RandomFloatRange(0.0f, 10.0f);
        const f32 f4 = RandomFloatRange(0.2f, 0.5f);
        SmokeAddColored(&pos, &velocity, &gWakePull, RandomRange(4, 20), &color, size, size2, f3, f4, turning, age);
        age += step;
    }
}

void fn_7FC85E00(u32 id, u32 model, const Placement* place, s32 craft, bool wingsOpen) {
    Placement middle;
    Mtx34 matrix;
    Vec3 corner, nextWay, lastWay, spot;
    f32 nextLength, lastLength;
    bool onWater;
    Vec3 way, next, last, nextMiddle, lastMiddle;
    const WakeShape* shape;
    WObject* object = ObjectById(id);
    gCraftWake.mVisible = false;
    if (!gCraftWake.mOn) return;
    shape = kWakes[craft];
    if (!shape) return;
    if (wingsOpen) {
        switch (craft) {
        case kCraftBWing:
        case kCraftShuttle:
            return;
        }
    }
    gCraftWake.mHeight = shape->mHeight;
    if (fn_7FC90DE4(&way, &place->x30_) <= 0.01f) return;
    if (FAbs(VecDot(&way, &gGame.x1d4_.mAxis.y)) > 0.939f) return;

    middle = *place;
    middle.mPos = object->mTable->GetSphere(object)->mCenter;
    PlacementMatrix(&middle, &matrix);
    const f32 strength =
        CraftWakeFind(&matrix, shape, &spot, &corner, &nextWay, &lastWay, &nextLength, &lastLength, &onWater);
    if (!(strength > 0.0f)) return;

    fn_7FC8F7C4(&next, &nextWay, &gGame.x1d4_.mAxis.y);
    nextLength *= fn_7FC90D50(&next);
    fn_7FC8F7C4(&last, &lastWay, &gGame.x1d4_.mAxis.y);
    lastLength *= fn_7FC90D50(&last);
    VecAddScaled(&nextMiddle, &spot, &next, 0.5f * nextLength);
    VecAddScaled(&lastMiddle, &spot, &last, 0.5f * lastLength);
    CraftWakeSpray(place, &spot, &next, nextLength, strength, onWater);
    CraftWakeSpray(place, &spot, &last, lastLength, strength, onWater);

    if (gCraftWake.mMark && strength > 0.0f && gCraftManager.mCraft->mState == kCraftFlying) {
        fn_7FC8F9F0(&gWakeMark[0], &matrix, &shape->mCorners[0]);
        fn_7FC8F9F0(&gWakeMark[1], &matrix, &shape->mCorners[1]);
        const f32 wider = 3.0f + 2.5f * strength;
        VecAddScaled(&gWakeMark[0], &gWakeMark[0], &place->mAxis.x, wider);
        VecAddScaled(&gWakeMark[1], &gWakeMark[1], &place->mAxis.x, -wider);
        const f32 behind = 35.0f * -strength - 10.0f;
        VecAddScaled(&gWakeMark[2], &gWakeMark[1], &place->mAxis.z, behind);
        VecAddScaled(&gWakeMark[3], &gWakeMark[0], &place->mAxis.z, behind);
        gWakeMark[0].y -= 1.0f;
        gWakeMark[1].y -= 1.0f;
        VecAddScaled(&gWakeMark[0], &gWakeMark[0], &place->mAxis.x, RandomFloat() - 0.5f);
        VecAddScaled(&gWakeMark[1], &gWakeMark[1], &place->mAxis.x, RandomFloat() - 0.5f);
        VecAddScaled(&gWakeMark[2], &gWakeMark[2], &place->mAxis.x, 4.0f * RandomFloat() - 2.0f);
        VecAddScaled(&gWakeMark[3], &gWakeMark[3], &place->mAxis.x, 4.0f * RandomFloat() - 2.0f);
        if (!onWater) {
            HeightGround(&gWakeMark[2].y, nullptr, gWakeMark[2].x, gWakeMark[2].z);
            HeightGround(&gWakeMark[3].y, nullptr, gWakeMark[3].x, gWakeMark[3].z);
        } else {
            f32 height;
            HeightGroundAndWater(gWakeMark[2].x, gWakeMark[2].z, &height, &gWakeMark[2].y, nullptr, nullptr);
            HeightGroundAndWater(gWakeMark[3].x, gWakeMark[3].z, &height, &gWakeMark[3].y, nullptr, nullptr);
        }
        HeightColorAt(&gCraftWake.mColor, &place->mPos);
        const s32 darker = 4;
        gCraftWake.mColor.r >>= darker;
        gCraftWake.mColor.g >>= darker;
        gCraftWake.mColor.b >>= darker;
        gCraftWake.mColor.r = gCraftWake.mColor.r * strength;
        gCraftWake.mColor.g = gCraftWake.mColor.g * strength;
        gCraftWake.mColor.b = gCraftWake.mColor.b * strength;
        gCraftWake.mColor.a = FAtMost(650.0f * strength, 180.0f);
        gCraftWake.mVisible = true;
    }
}

void fn_7FC863D8() {
    if (gCraftWake.mVisible && gCraftWake.mOn && gCraftWake.mMark) {
        fn_7FD32448(gCraftWake.mMark);
        fn_7FD324C4(gCraftWake.mMark, gCraftWake.mColor.a, reinterpret_cast<const RgbColor*>(&gCraftWake.mColor), nullptr);
    }
}

void CraftWakeOpen() {
    Color from, to;
    from.r = 0xEB;
    from.g = 0xF5;
    from.b = 255;
    from.a = 255;
    to.r = 255;
    to.g = 255;
    to.b = 255;
    to.a = 255;
    gCraftWake.mHeight = 10.0f;
    for (s32 i = 0; i < 8; i++) ColorBlend(&gCraftWake.mWaterColors[i], &from, &to, 1.0f / 7.0f * i);
    gCraftWake.mNextColor = 0;
    gCraftWake.mOn = false;
    switch (gGame.mMission) {
    case kMissionMaw:
        if (gGame.mMissionPart == 1) gCraftWake.mOn = true;
        break;
    case kMissionTatooine:
    case kMissionHoth:
    case kMissionKothlis:
    case kMission17:
        gCraftWake.mOn = true;
        break;
    }
    if (gCraftWake.mOn) {
        gCraftWake.mMark = fn_7FD32384(0, 3, gWakeMark, 4, nullptr, 0);
        gCraftWake.mMark->mPlaces[0].x = 0.0f;
        gCraftWake.mMark->mPlaces[0].z = 0.0f;
        gCraftWake.mMark->mPlaces[1].x = 1.0f;
        gCraftWake.mMark->mPlaces[1].z = 0.0f;
        gCraftWake.mMark->mPlaces[2].x = 1.0f;
        gCraftWake.mMark->mPlaces[2].z = 1.0f;
        gCraftWake.mMark->mPlaces[3].x = 0.0f;
        gCraftWake.mMark->mPlaces[3].z = 1.0f;
    } else {
        gCraftWake.mMark = nullptr;
    }
}

void CraftWakeClose() {
    if (gCraftWake.mMark) {
        fn_7FD32484(gCraftWake.mMark);
        gCraftWake.mMark = nullptr;
    }
    gCraftWake.mOn = false;
}
