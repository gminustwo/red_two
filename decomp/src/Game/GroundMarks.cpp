#include "Game/GroundMarks.hpp"

#include "Engine/Colors.hpp"
#include "Engine/MaterialEdit.hpp"
#include "Engine/HeightTerrain.hpp"
#include "Engine/MaterialStages.hpp"
#include "Engine/Math.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/TevColors.hpp"
#include "Engine/Textures.hpp"
#include "Engine/Video.hpp"
#include "Game/Game.hpp"
#include "Game/HudSprite.hpp"
#include "Game/Packages.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

GroundMarks* gMarks;

f32 kMarkDistances[kNumMarkKinds] = {1000000.0f, 4000000.0f, 4000000.0f, 6250000.0f, 25000000.0f};
bool kMarkOnGround[kNumMarkKinds] = {false, false, false, false, true};


static inline void InitTexture(GXTexObj* texture, ImageHeader* image) {
    fn_7FD2C894(texture, image, image + 1, 0);
}

void MarksOpen(u32 count) {
    GroundMarks* marks = static_cast<GroundMarks*>(HeapAlloc(sizeof(GroundMarks), 0));
    MemClear(marks, sizeof(GroundMarks));
    marks->mCount = count;
    gMarks = marks;
    marks->mMarks = static_cast<GroundMark*>(HeapAlloc(count * sizeof(GroundMark), 0));
    MemClear(marks->mMarks, count * sizeof(GroundMark));
    MarksClear();
    marks->mColor.r = 254;
    marks->mColor.g = 254;
    marks->mColor.b = 254;
    marks->mColor.a = 255;

    InitTexture(&marks->mBurnTexture, static_cast<ImageHeader*>(fn_7FD5A8A4("burnMark", nullptr)));
    InitTexture(&marks->mAtatTexture, static_cast<ImageHeader*>(fn_7FD5A8A4("atatMark", nullptr)));
    InitTexture(&marks->mAtstTexture, static_cast<ImageHeader*>(fn_7FD5A8A4("atstMark", nullptr)));
    InitTexture(&marks->mExplosionTexture, static_cast<ImageHeader*>(fn_7FD5A8A4("exploMark", nullptr)));
    InitTexture(&marks->mFootTexture, static_cast<ImageHeader*>(fn_7FD5A8A4("blokeMark", nullptr)));

    marks->mBurn.mKind = 2;
    marks->mBurn.mFlags = 0x4000;
    fn_7FD412E0(&marks->mBurn, 0, 0, &marks->mBurnTexture);
    marks->mAtat.mKind = 30;
    marks->mAtat.mFlags = 0x4000;
    marks->mAtat.x28_ = 1.5f;
    fn_7FD412E0(&marks->mAtat, 0, 0, &marks->mAtatTexture);
    marks->mAtst.mKind = 30;
    marks->mAtst.mFlags = 0x4000;
    marks->mAtst.x28_ = 1.5f;
    fn_7FD412E0(&marks->mAtst, 0, 0, &marks->mAtstTexture);
    marks->mExplosion.mKind = 31;
    marks->mExplosion.mFlags = 0x4000;
    fn_7FD412E0(&marks->mExplosion, 0, 0, &marks->mExplosionTexture);
    marks->mFoot.mKind = 30;
    marks->mFoot.mFlags = 0x4000;
    marks->mFoot.x28_ = 1.5f;
    fn_7FD412E0(&marks->mFoot, 0, 0, &marks->mFootTexture);
}

void MarksClose() {
    GroundMarks* marks = gMarks;
    HeapFree(marks->mMarks);
    HeapFree(marks);
    gMarks = nullptr;
}

void MarksClear() {
    u32 i;
    GroundMarks* marks = gMarks;
    for (i = 0; i < marks->mCount; i++) marks->mMarks[i].mNext = i != marks->mCount - 1 ? &marks->mMarks[i + 1] : nullptr;
    marks->mFree = marks->mMarks;
    for (int kind = 0; kind < kNumMarkKinds; kind++) {
        marks->mLast[kind] = nullptr;
        marks->mFirst[kind] = nullptr;
    }
}

void MarkAdd(s32 kind, s32 flags, const Placement* place, const Color* color, const Color* colors, s32 numColors,
             f32 halfWidth, f32 halfLength, f32 seconds) {
    GroundMarks* marks = gMarks;
    GroundMark* mark = MarkTake(marks);
    if (marks->mLast[kind]) marks->mLast[kind]->mNext = mark;
    marks->mLast[kind] = mark;
    if (!marks->mFirst[kind]) marks->mFirst[kind] = mark;
    mark->mLeft = mark->mTime = seconds;
    mark->mColor = color ? *color : marks->mColor;
    mark->mFlags = flags;
    mark->mNumColors = numColors;
    mark->mColors = colors;
    VecAddScaled(&mark->mCorners[0], &place->mPos, &place->mAxis.z, halfWidth);
    VecAddScaled(&mark->mCorners[0], &mark->mCorners[0], &place->mAxis.x, halfLength);
    VecAddScaled(&mark->mCorners[1], &place->mPos, &place->mAxis.z, halfWidth);
    VecAddScaled(&mark->mCorners[1], &mark->mCorners[1], &place->mAxis.x, -halfLength);
    VecAddScaled(&mark->mCorners[2], &place->mPos, &place->mAxis.z, -halfWidth);
    VecAddScaled(&mark->mCorners[2], &mark->mCorners[2], &place->mAxis.x, -halfLength);
    VecAddScaled(&mark->mCorners[3], &place->mPos, &place->mAxis.z, -halfWidth);
    VecAddScaled(&mark->mCorners[3], &mark->mCorners[3], &place->mAxis.x, halfLength);

    Vec3 a, b, normal;
    VecSub(&a, &mark->mCorners[0], &mark->mCorners[1]);
    VecSub(&b, &mark->mCorners[2], &mark->mCorners[1]);
    fn_7FC90D24(&a);
    fn_7FC90D24(&b);
    fn_7FC8FC40(&normal, &a, &b);
    mark->mNormal[0] = s8(127.0f * normal.x);
    mark->mNormal[1] = s8(127.0f * normal.y);
    mark->mNormal[2] = s8(127.0f * normal.z);
}

void MarksDraw(f32 dt) {
    Color color;
    f32 strength;
    bool ready;
    int kind;
    GroundMark* mark;
    GroundMarks* marks = gMarks;
    for (kind = 0; kind < kNumMarkKinds; kind++) {
        while (marks->mFirst[kind] && marks->mFirst[kind]->mLeft <= 0.0f) {
            GroundMark* mark = marks->mFirst[kind];
            marks->mFirst[kind] = mark->mNext;
            mark->mNext = marks->mFree;
            marks->mFree = mark;
            if (!marks->mFirst[kind]) marks->mLast[kind] = nullptr;
        }
    }

    const Vec3* eye = fn_7FD33C50(lbl_80096200);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 10, 0, 1, 7);
    fn_80032340(0, 13, 1, 0, 0);
    fn_8003785C(0);
    fn_8003777C(fn_7FD33C40(lbl_80096200), 0);
    fn_80032340(1, 9, 1, 3, 0);
    fn_80032340(1, 25, 1, 1, 7);
    Mtx34 m = *fn_7FD33C40(lbl_80096200);
    fn_7FC9077C(&m, 0.01f);
    fn_800377E8(&m, 0);

    // A triangle that isn't drawn: it leaves its normal, tangent and binormal behind for all that follow.
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(25, 1);
    fn_800333A4(3);
    fn_80033130(0x90, 1, 3);
    GXPosition3s16(0, 0, 0);
    GXNormal3s8(0, 127, 0);
    GXNormal3s8(127, 0, 0);
    GXNormal3s8(0, 0, 127);
    GXPosition3s16(0, 10, 0);
    GXNormal3s8(0, 127, 0);
    GXNormal3s8(127, 0, 0);
    GXNormal3s8(0, 0, 127);
    GXPosition3s16(10, 10, 0);
    GXNormal3s8(0, 127, 0);
    GXNormal3s8(127, 0, 0);
    GXNormal3s8(0, 0, 127);
    fn_7FD34C0C();

    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(10, 1);
    fn_80031E54(13, 1);
    fn_7FD34A78();
    fn_7FD2F168();
    VideoSetView(true);
    for (kind = 0; kind < kNumMarkKinds; kind++) {
        mark = marks->mFirst[kind];
        if (!mark) continue;
        ready = false;
        for (; mark; mark = mark->mNext) {
            Vec3 way;
            VecSub(&way, &mark->mCorners[0], eye);
            const f32 distSq = VecLengthSq(&way);
            if ((VecDot(&gGame.mCamera.mPlace.mAxis.z, &way) <= 0.0f && distSq > 2000.0f) || distSq > kMarkDistances[kind]) {
                if ((mark->mLeft -= dt) < 0.0f) mark->mLeft = 0.0f;
                continue;
            }
            if (!ready) {
                switch (kind) {
                case kMarkBurn:
                    fn_7FD34F94(&marks->mBurn, reinterpret_cast<const GXColor*>(&marks->mColor), 0, nullptr, 0, 0, 0.0f);
                    break;
                case kMarkAtat:
                    fn_7FD34F94(&marks->mAtat, reinterpret_cast<const GXColor*>(&marks->mColor), 0, nullptr, 0, 0, 0.0f);
                    break;
                case kMarkAtst:
                    fn_7FD34F94(&marks->mAtst, reinterpret_cast<const GXColor*>(&marks->mColor), 0, nullptr, 0, 0, 0.0f);
                    break;
                case kMarkFoot:
                    fn_7FD34F94(&marks->mFoot, reinterpret_cast<const GXColor*>(&marks->mColor), 0, nullptr, 0, 0, 0.0f);
                    break;
                case kMarkExplosion:
                    VideoSetView(false);
                    fn_7FCC1888(&gGame.mCamera);
                    fn_7FD34F94(&marks->mExplosion, reinterpret_cast<const GXColor*>(&marks->mColor), 0, nullptr, 0, 0, 0.0f);
                    fn_800333A4(1);
                    fn_800322F4();
                    fn_80031E54(9, 3);
                    fn_80031E54(10, 3);
                    fn_80031E54(11, 3);
                    break;
                }
                fn_7FD34F20(3, false);
                ready = true;
            }
            if (mark->mFlags & kMarkFades) {
                if ((mark->mLeft -= dt) < 0.0f) mark->mLeft = 0.0f;
                strength = FClamp(mark->mLeft, 0.0f, 1.0f);
            } else {
                strength = 1.0f;
            }
            if (mark->mColors)
                fn_7FD2A6D8(&color, mark->mColors, mark->mNumColors, -(mark->mLeft - mark->mTime) / mark->mTime);
            else
                color = mark->mColor;
            color.a = u8(color.a * strength);
            fn_7FD2CBA4(0, &color);
            if (kMarkOnGround[kind])
                MarkDrawOnGround(mark);
            else
                MarkDraw(mark);
        }
    }
    VideoSetView(false);
    fn_7FD34C0C();
}

GroundMark* MarkTake(GroundMarks* marks) {
    int kind;
    GroundMark* mark;
    if (marks->mFree) {
        mark = marks->mFree;
        marks->mFree = mark->mNext;
    } else {
        for (kind = 0; kind < kNumMarkKinds; kind++) {
            if ((mark = marks->mFirst[kind]) != nullptr) {
                if ((marks->mFirst[kind] = mark->mNext) == nullptr) marks->mLast[kind] = nullptr;
                break;
            }
        }
    }
    mark->mNext = nullptr;
    return mark;
}

void MarkDraw(const GroundMark* mark) {
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    GXPosition3f32(mark->mCorners[0].x, mark->mCorners[0].y, mark->mCorners[0].z);
    GXNormal3s8(mark->mNormal[0], mark->mNormal[1], mark->mNormal[2]);
    GXTexCoord2u8(0, 0);
    GXPosition3f32(mark->mCorners[1].x, mark->mCorners[1].y, mark->mCorners[1].z);
    GXNormal3s8(mark->mNormal[0], mark->mNormal[1], mark->mNormal[2]);
    GXTexCoord2u8(1, 0);
    GXPosition3f32(mark->mCorners[2].x, mark->mCorners[2].y, mark->mCorners[2].z);
    GXNormal3s8(mark->mNormal[0], mark->mNormal[1], mark->mNormal[2]);
    GXTexCoord2u8(1, 1);
    GXPosition3f32(mark->mCorners[3].x, mark->mCorners[3].y, mark->mCorners[3].z);
    GXNormal3s8(mark->mNormal[0], mark->mNormal[1], mark->mNormal[2]);
    GXTexCoord2u8(0, 1);
}

void MarkDrawOnGround(const GroundMark* mark) {
    const f32 radius = fn_7FC90B08(&mark->mCorners[0], &mark->mCorners[2]);
    Vec3 center;
    VecScaledSum(&center, &mark->mCorners[0], &mark->mCorners[2], 0.5f);
    fn_7FD3BD08(&center, radius);
    fn_7FCC1C6C(&center, radius);
}
