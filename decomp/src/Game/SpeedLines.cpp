#include "Game/SpeedLines.hpp"

#include "Engine/Math.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Craft.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

#define FIELD_RATE 59.94f

SpeedLines gSpeedLines;

Color kSpeedLineColors[SpeedLines::kNumColors * 2] = {
    {255, 255, 255, 64}, {128, 128, 128, 0},
    {255, 255, 255, 96}, {128, 128, 128, 8},
};

void SpeedLinesSetUpDraw(const Camera* camera) {
    fn_7FD33BDC(lbl_80096200);
    fn_80033294(12, 5);
    fn_8003777C(&camera->mWorld, 0);
    fn_8003785C(0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(11, 2);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 11, 1, 5, 0);
    fn_80032738(11, gSpeedLines.mColors, sizeof(Color));
    fn_800347C8(4, 0, 0, 1, 0, 2, 2);
    fn_8003477C(1);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(1, 3, 1);
    fn_800333A4(0);
    fn_80036468(0, 15, 15, 15, 10);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 5, 1, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 255, 255, 4);
    fn_80032AA4(0);
    fn_80036C8C(1);
    GXColor color;          // only its alpha is used
    color.a = s32(128.0f * gSpeedLines.mStrength);
    fn_800366EC(1, color);
    fn_80037BB4(0);
}

static inline void LineUpdate(SpeedLine* line, u16 index, f32 dt) {
    if ((line->mLife -= dt) <= 0.0f)
        IndexListGive(gSpeedLines.mUsed, index);
    else
        line->mAlong += gSpeedLines.mSpeed * (dt * line->mSpeed);
}

bool SpeedLineMake(NewParticle* particle, f32 dt) {
    const u16 index = IndexListTake(gSpeedLines.mUsed);
    if (index != IndexList::kNone) {
        SpeedLine* line = &gSpeedLines.mLines[index];
        line->mX = particle->mOffset.x;
        line->mY = particle->mOffset.z;
        line->mAlong = 0.0f;
        line->mSpeed = 30.0f;
        line->mLength = 1.5f + RandomFloatUpTo(0.8f);
        line->mLife = 3.5f;
        if (RandomUpTo(100) < 33)
            line->mColor = 2;
        else
            line->mColor = 0;
        if (dt > 0.0f) LineUpdate(line, index, dt);
    }
    return false;
}

bool SpeedLinesInit() {
    MemSet(&gSpeedLines, 0, sizeof(gSpeedLines));
    gSpeedLines.mLines = static_cast<SpeedLine*>(HeapAlloc(SpeedLines::kMost * sizeof(SpeedLine), 0));
    gSpeedLines.mUsed = IndexListNew(SpeedLines::kMost);
    gSpeedLines.mColors = static_cast<Color*>(HeapAlloc(sizeof(kSpeedLineColors), 0));
    MemCopy(gSpeedLines.mColors, kSpeedLineColors, sizeof(kSpeedLineColors));
    DCStoreRange(reinterpret_cast<u32>(gSpeedLines.mColors), sizeof(kSpeedLineColors));
    return true;
}

void SpeedLinesClose() {
    IndexListDelete(gSpeedLines.mUsed);
    HeapFree(gSpeedLines.mLines);
    HeapFree(gSpeedLines.mColors);
    MemSet(&gSpeedLines, 0, sizeof(gSpeedLines));
}

static inline void LineDraw(const SpeedLine* line) {
    fn_80037BB4(0);
    Vec3 front, end;
    u8 color = line->mColor;
    front.x = gSpeedLines.mPlace.mPos.x + line->mX * gSpeedLines.mPlace.mAxis.x.x + line->mY * gSpeedLines.mPlace.mAxis.y.x +
              line->mAlong * gSpeedLines.mPlace.mAxis.z.x;
    front.y = gSpeedLines.mPlace.mPos.y + line->mX * gSpeedLines.mPlace.mAxis.x.y + line->mY * gSpeedLines.mPlace.mAxis.y.y +
              line->mAlong * gSpeedLines.mPlace.mAxis.z.y;
    front.z = gSpeedLines.mPlace.mPos.z + line->mX * gSpeedLines.mPlace.mAxis.x.z + line->mY * gSpeedLines.mPlace.mAxis.y.z +
              line->mAlong * gSpeedLines.mPlace.mAxis.z.z;
    VecAddScaled(&end, &front, &gSpeedLines.mPlace.mAxis.z, -line->mLength * gSpeedLines.mLength);
    fn_80033130(0xA8, 0, 2);
    GXPosition3f32(front.x, front.y, front.z);
    GXColor1x8(color);
    GXPosition3f32(end.x, end.y, end.z);
    color++;
    GXColor1x8(color);
}

void SpeedLinesDraw(const Camera* camera) {
    if (!gSpeedLines.mOn || gSpeedLines.mStrength == 0.0f || gGame.mInScene) return;
    const SpeedLine* line;
    SpeedLinesSetUpDraw(camera);
    u16 i = IndexListFirst(gSpeedLines.mUsed);
    while (i != IndexList::kNone) {
        line = &gSpeedLines.mLines[i];
        LineDraw(line);
        i = IndexListNext(gSpeedLines.mUsed, i);
    }
    fn_80037BB4(0);
}

void SpeedLinesUpdate(f32 dt) {
    if (!gSpeedLines.mOn) return;
    u16 i = IndexListFirst(gSpeedLines.mUsed);
    if (i != IndexList::kNone) {
        do {
            const u16 next = IndexListNext(gSpeedLines.mUsed, i);
            SpeedLine* line = &gSpeedLines.mLines[i];
            LineUpdate(line, i, dt);
            i = next;
        } while (i != IndexList::kNone);
    }
    SpeedLinesFollow(dt);
    gSpeedLines.mStrength = GlideUpdate(&gSpeedLines.mStrengthGlide, dt);
}

static inline void ClearList(IndexList** used) {
    u16 i = IndexListFirst(*used);
    if (i != IndexList::kNone) {
        do {
            const u16 next = IndexListNext(*used, i);
            IndexListGive(*used, i);
            i = next;
        } while (i != IndexList::kNone);
    }
}

void SpeedLinesClear() { ClearList(&gSpeedLines.mUsed); }

static inline f32 PartOfWay(f32 x, f32 from, f32 to) {
    x -= from;
    from = to - from;
    from = x / from;
    return from;
}

bool SpeedLinesFollow(f32 dt) {
    const Craft* craft = gCraftManager.mCraft;
    if (craft && craft->mState != kCraftDead && craft->mState != kCraftExploding && ObjectById(gSpeedLines.mEmitter)) {
        const Placement* place = &craft->mPlace;
        gSpeedLines.mPlace = gSpeedLines.mStart;
        const f32 with = VecDot(&place->mAxis.z, &gSpeedLines.mPlace.mAxis.z);
        if (gObjectCamera)
            VecAddScaled(&gSpeedLines.mPlace.mPos, &gObjectCamera->mPlace.mPos, &gSpeedLines.mStart.mAxis.z,
                         -(120.0f - 60.0f * (1.0f + with)));
        else
            VecZero(&gSpeedLines.mPlace.mPos);
        gSpeedLines.mLength = 1.0f + 1.2f * (with * with);
        if (gGame.mMission != kMissionEscape)
            gSpeedLines.mSpeed = 1.0f + PartOfWay(place->x3c_, craft->mData->mMinSpeed, craft->mData->mMaxSpeed);
        else
            gSpeedLines.mSpeed = 1.2f;
        return true;
    }
    return false;
}

bool SpeedLinesStart(const Vec3* dir) {
    int i;
    ParticleEmitter* emitter;
    Vec3* way;
    Placement* start;
    f32 unused[4];          // the game keeps room for them
    gSpeedLines.mOn = true;
    start = &gSpeedLines.mStart;
    way = &gSpeedLines.mDir;
    *way = *dir;
    PlacementReset(start);
    PlacementAim(start, way, kAxisZ);
    PlacementReset(&gSpeedLines.mPlace);
    gSpeedLines.mLength = 1.0f;
    gSpeedLines.mSpeed = 1.0f;
    gSpeedLines.mStrength = 1.0f;
    GlideStart(&gSpeedLines.mStrengthGlide, 1.0f, 1.0f, 0.0f, kGlideLinear, nullptr);
    gObjectPriority = 15;
    emitter = EmitterNew();
    emitter->mEmitFlags = kEmitNoDir | kEmitNoSize | kEmitNoLife;
    EmitterSetMaker(emitter, SpeedLineMake);
    EmitterSetBox(emitter, 75.0f, 75.0f);
    EmitterSetRate(emitter, -1, -1, 80.0f, 20.0f, 0.0f, 0.0f);
    // As if it had been there for as long as a line lives
    for (i = 0; i < 3.5f * FIELD_RATE; i++) {
        EmitterRun(emitter, 1.0f / FIELD_RATE, 1.0f / FIELD_RATE);
        SpeedLinesUpdate(1.0f / FIELD_RATE);
    }
    gSpeedLines.mEmitter = emitter->mId;
    return true;
}

void SpeedLinesSetDir(const Vec3* dir) {
    gSpeedLines.mDir = *dir;
    PlacementAim(&gSpeedLines.mStart, &gSpeedLines.mDir, kAxisZ);
}

static inline void StartGlide(Glide* glide, f32 from, f32 to, f32 seconds) {
    GlideStart(glide, from, to, seconds, kGlideLinear, nullptr);
}

void SpeedLinesSetStrength(f32 strength) {
    if (gSpeedLines.mOn && strength != gSpeedLines.mStrengthGlide.mTo) {
        const f32 seconds = gSpeedLines.mStrengthGlide.mValue > strength ? 1.0f : 2.0f;
        StartGlide(&gSpeedLines.mStrengthGlide, gSpeedLines.mStrengthGlide.mValue, strength, seconds);
    }
}
