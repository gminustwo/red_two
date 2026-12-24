#include "Game/HitSparks.hpp"

#include "Engine/Math.hpp"
#include "Engine/Renderer.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

const Vec3 kHitSparkGravity = {0.0f, -20.0f, 0.0f};

HitSparks gHitSparks;

Color kHitSparkColors[kNumHitSparkColors * HitSpark::kNumPoints] = {
    {255, 255, 255, 255}, {255, 255, 0, 160}, {192, 128, 0, 96}, {128, 0, 0, 16},
    {255, 200, 200, 255}, {255, 200, 0, 160}, {192, 96, 0, 96}, {128, 0, 0, 16},
    {200, 255, 255, 255}, {200, 255, 0, 160}, {160, 128, 0, 96}, {128, 0, 0, 16},
    {255, 200, 255, 255}, {255, 200, 0, 160}, {192, 96, 0, 96}, {128, 0, 0, 16},
    {255, 255, 200, 255}, {255, 255, 0, 160}, {192, 128, 0, 96}, {128, 0, 0, 16},
};

void HitSparksSetUpDraw(const Camera* camera) {
    fn_7FD33BDC(lbl_80096200);
    fn_80033294(12, 5);
    fn_8003777C(&camera->mWorld, 0);
    fn_8003785C(0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(11, 2);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 11, 1, 5, 0);
    fn_80032738(11, gHitSparks.mColors, sizeof(Color));
    fn_800347C8(4, 0, 0, 1, 0, 2, 2);
    fn_8003477C(1);
    fn_80036F74(1, 4, 1, 0);
    fn_800370F8(1, 3, 1);
    fn_800333A4(0);
    fn_80036468(0, 15, 15, 15, 10);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 5, 1, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 255, 255, 4);
    fn_80032AA4(0);
    fn_80036C8C(1);
    fn_80037BB4(0);
}

void HitSparkDraw(const HitSpark* spark, const Camera* camera) {
    GXColor unused[2];      // the game keeps room for them
    GXColor color;          // only its alpha is used
    color.a = spark->mLife > 0.13346681f ? 255 : s32(28.0f * (59.94f * spark->mLife));     // the last 8 fields
    fn_800366EC(1, color);
    fn_80037BB4(0);
    const u8 first = spark->mColor;
    fn_80033130(0xB0, 0, HitSpark::kNumPoints);
    GXPosition3f32(spark->mPoints[0].x, spark->mPoints[0].y, spark->mPoints[0].z);
    GXColor1x8(first);
    GXPosition3f32(spark->mPoints[1].x, spark->mPoints[1].y, spark->mPoints[1].z);
    GXColor1x8(first + 1);
    GXPosition3f32(spark->mPoints[2].x, spark->mPoints[2].y, spark->mPoints[2].z);
    GXColor1x8(first + 2);
    GXPosition3f32(spark->mPoints[3].x, spark->mPoints[3].y, spark->mPoints[3].z);
    GXColor1x8(first + 3);
}

static inline void HitSparkUpdate(HitSpark* spark, u16 index, f32 dt) {
    if ((spark->mLife -= dt) <= 0.0f) {
        IndexListGive(gHitSparks.mUsed, index);
    } else {
        int newest = 0;
        spark->mPoints[3] = spark->mPoints[2];
        spark->mPoints[2] = spark->mPoints[1];
        spark->mPoints[1] = spark->mPoints[0];
        VecAddScaled(&spark->mPoints[newest], &spark->mPoints[newest], &spark->mSpeed, dt);
        VecAddScaled(&spark->mSpeed, &spark->mSpeed, &kHitSparkGravity, dt);
    }
}

bool HitSparkMake(NewParticle* particle, f32 dt) {
    const u16 index = IndexListTake(gHitSparks.mUsed);
    if (index != IndexList::kNone) {
        HitSpark* spark = &gHitSparks.mSparks[index];
        spark->mPoints[0] = particle->mPos;
        spark->mPoints[1] = particle->mPos;
        spark->mPoints[2] = particle->mPos;
        spark->mPoints[3] = particle->mPos;
        spark->mSpeed = particle->mDir;
        spark->mLife = particle->mLife;
        spark->x41_ = 0;
        spark->mColor = RandomRange(u8(particle->mData[0]), u8(particle->mData[0] >> 8)) * HitSpark::kNumPoints;
        if (dt > 0.0f) HitSparkUpdate(spark, index, dt);
    }
    return false;
}

void HitSparksInit(s32 most) {
    MemSet(&gHitSparks, 0, sizeof(gHitSparks));
    if (most > 0) {
        gHitSparks.mSparks = static_cast<HitSpark*>(HeapAlloc(most * sizeof(HitSpark), 0));
        gHitSparks.mUsed = IndexListNew(most);
        gHitSparks.mColors = static_cast<Color*>(HeapAlloc(sizeof(kHitSparkColors), 0));
        MemCopy(gHitSparks.mColors, kHitSparkColors, sizeof(kHitSparkColors));
        DCStoreRange(reinterpret_cast<u32>(gHitSparks.mColors), sizeof(kHitSparkColors));
    }
}

void HitSparksClose() {
    IndexListDelete(gHitSparks.mUsed);
    HeapFree(gHitSparks.mSparks);
    HeapFree(gHitSparks.mColors);
    MemSet(&gHitSparks, 0, sizeof(gHitSparks));
}

void HitSparksDraw(const Camera* camera) {
    if (gHitSparks.mSparks) {
        HitSparksSetUpDraw(camera);
        u16 i = IndexListFirst(gHitSparks.mUsed);
        while (i != IndexList::kNone) {
            const HitSpark* spark = &gHitSparks.mSparks[i];
            HitSparkDraw(spark, camera);
            i = IndexListNext(gHitSparks.mUsed, i);
        }
        fn_80037C60();
        fn_80037BB4(0);
    }
}

void HitSparksUpdate(f32 dt) {
    if (gHitSparks.mSparks) {
        u16 i = IndexListFirst(gHitSparks.mUsed);
        if (i != IndexList::kNone) {
            do {
                const u16 next = IndexListNext(gHitSparks.mUsed, i);
                HitSpark* spark = &gHitSparks.mSparks[i];
                HitSparkUpdate(spark, i, dt);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
}

void HitSparksClear() {
    if (gHitSparks.mSparks) {
        u16 i = IndexListFirst(gHitSparks.mUsed);
        if (i != IndexList::kNone) {
            do {
                const u16 next = IndexListNext(gHitSparks.mUsed, i);
                IndexListGive(gHitSparks.mUsed, i);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
}

ObjectId HitSparksStart(const Placement* place, ObjectId object, f32 seconds, f32 rate, f32 spread, f32 life, f32 speed) {
    if (gHitSparks.mSparks) {
        const f32 perSecond = 100.0f * rate;
        ParticleEmitter* emitter;
        const s32 count = fn_7FC8F94C(perSecond * seconds);
        gObjectPriority = 0;
        emitter = EmitterNew();
        EmitterSetMaker(emitter, HitSparkMake);
        EmitterSetPos(emitter, &place->mPos);
        EmitterSetAxes(emitter, place, 0.0f);
        EmitterSetPoint(emitter);
        EmitterSetRate(emitter, count, -1, perSecond, 0.1f * perSecond, 0.0f, 0.0f);
        EmitterSetAngles(emitter, 0.0f, spread, 0.0f, spread);
        EmitterSetSpeed(emitter, 0.5f * speed, 0.5f * speed);
        EmitterSetLife(emitter, 0.5f * life, 0.5f * life);
        emitter->mData[0] = 0x400;      // any of the five colors
        EmitterAttach(emitter, object, place, true);
        return emitter->mId;
    }
    return kNoObject;
}
