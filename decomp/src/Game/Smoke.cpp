#include "Game/HeightRay.hpp"

#include "Engine/HeightWater.hpp"
#include "Game/Smoke.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Effects.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Sounds.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

enum {
    kObjectsWithSmoke = 7,                      // the kind both classes here belong to, a guess
    kSoundFlak = 0x177
};

Smoke gSmoke;

const f32 kSmokeRates[10] = {3.0f, 3.5f, 4.0f, 4.5f, 5.0f, 30.0f, 36.0f, 42.0f, 48.0f, 60.0f};
const s32 kSmokePushers[] = {1, 32, kNumObjectKinds};
f32 gSmokeWindX = 0.0081f;
f32 gSmokeWindZ = 0.0081f;

struct NewSmokeForces : NewObject {
    TABLE(NewSmokeForces)
    u8 xe0_[sizeof(SmokeForces) - sizeof(WObject)];

    NewSmokeForces() { SET_TABLE(gSmokeForcesTable); }
};
struct NewFlakSmoke : NewObject {
    TABLE(NewFlakSmoke)
    u8 xe0_[sizeof(FlakSmoke) - sizeof(WObject)];

    NewFlakSmoke() { SET_TABLE(gFlakSmokeTable); }
};
CHECK_SIZEOF(NewSmokeForces, sizeof(SmokeForces));
CHECK_SIZEOF(NewFlakSmoke, sizeof(FlakSmoke));

void SmokeForcesDestroy(WObject* object) {
    if (object) object->mTable->Delete(object, 1);
}

WObject* SmokeForcesDelete(WObject* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, gSmokeForcesTable);
        WObjectDelete(object, 0);
        if (how > 0) WObjectFree(object);
    }
    return object;
}

void SmokeForcesInit(SmokeForces* forces, ObjectId emitter, WObject* owner) {
    static_cast<ParticleEmitter*>(owner)->mData[1] = forces->mId;
    forces->mEmitter = emitter;
    WObjectAddKind(forces, kObjectsWithSmoke);
    forces->mPlace = owner->mPlace;
    forces->mAlone = 0.0f;
    forces->mActive = false;
    VecZero(&forces->mWay);
    VecZero(&forces->x114_);
    VecZero(&forces->mCenter);
    forces->mStrength = 0.0f;
    forces->x114_ = forces->mPlace.mPos;
    forces->mTop = 50.0f + forces->mPlace.mPos.y;
    forces->mRangeSq = 2500.0f;
    forces->mNumCraft = 0;
    for (s32 i = 0; kSmokePushers[i] != kNumObjectKinds && forces->mNumCraft < SmokeForces::kMostCraft; i++) {
        KindWalk walk;
        ObjectId id = ObjectsFirst(kSmokePushers[i], &walk);
        while (id != kNoObject) {
            forces->mCraft[forces->mNumCraft] = id;
            if (++forces->mNumCraft == SmokeForces::kMostCraft) break;
            id = ObjectsNext(&walk);
        }
    }
}

void SmokeForcesUpdate(SmokeForces* forces) {
    if (forces->mEmitter != kNoObject && !ObjectExists(forces->mEmitter)) {
        forces->mEmitter = kNoObject;
    } else if (forces->mEmitter == kNoObject) {
        if ((forces->mAlone += gObjectDelta) >= 10.0f) {
            ObjectDelete(forces);
            return;
        }
    }
    forces->mActive = false;
    Vec3 way;
    VecZero(&way);
    Vec3 nearest;
    VecZero(&nearest);
    f32 least = 1e12f;
    for (s32 i = forces->mNumCraft - 1; i >= 0; i--) {
        const WObject* craft = ObjectById(forces->mCraft[i]);
        if (craft) {
            Vec3 pos;
            if (i == 0)
                VecAddScaled(&pos, &craft->mPlace.mPos, &craft->mPlace.mAxis.z, 0.4f * craft->mPlace.x3c_);
            else
                pos = craft->mPlace.mPos;
            if (!(pos.y >= forces->mPlace.mPos.y) || !(pos.y <= forces->mTop)) continue;
            const f32 x = forces->mPlace.mPos.x - pos.x;
            const f32 z = forces->mPlace.mPos.z - pos.z;
            const f32 distanceSq = x * x + z * z;
            if (!(distanceSq <= forces->mRangeSq)) continue;
            forces->mActive = true;
            if (i == 0) {
                Vec3 its;
                RandomDirectionNear(&its, &craft->mPlace.mAxis.z, 60.0f);
                VecAddScaled(&way, &way, &its, 4.0f * craft->mPlace.x3c_);
            } else {
                VecAdd(&way, &way, &craft->mPlace.x30_);
            }
            if (least > distanceSq) {
                least = distanceSq;
                VecSub(&nearest, &pos, &forces->mPlace.mPos);
            }
        } else {
            forces->mNumCraft--;
            for (s32 j = i; j < forces->mNumCraft; j++) forces->mCraft[j] = forces->mCraft[j + 1];
        }
    }
    if (forces->mActive) {
        forces->mStrength = fn_7FC90DE4(&forces->mWay, &way);
        VecAdd(&forces->mCenter, &forces->mPlace.mPos, &nearest);
    } else {
        if ((forces->mStrength -= gObjectDelta) <= 0.0f) forces->mStrength = 0.0f;
    }
}

f32 SmokeMin(VEC_REG f32 a, VEC_REG f32 b) {
#ifdef __MWERKS__
    asm {
        fsubs f0, b, a
        fsel a, f0, a, b
    }
    return a;
#else
    return b - a >= 0.0f ? a : b;
#endif
}

static inline void Set(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

bool SmokeInit(s32 most) {
    MemClear(&gSmoke, sizeof(gSmoke));
    if (most > 0) {
        gSmoke.mPuffs = static_cast<SmokePuff*>(HeapAlloc(most * sizeof(SmokePuff), 0));
        gSmoke.mUsed = IndexListNew(most);
        u32 size;
        gSmoke.mFile = static_cast<ImageHeader*>(fn_7FD5A8A4("smoke", &size));
        if (!gSmoke.mFile) return false;
        size = (size - sizeof(ImageHeader)) / Smoke::kNumFrames;
        int i;
        u8* pixels = reinterpret_cast<u8*>(gSmoke.mFile + 1);
        for (i = 0; i < Smoke::kNumFrames; i++) {
            fn_80034C34(&gSmoke.mFrames[i], pixels, gSmoke.mFile->mWidth, gSmoke.mFile->mHeight, 0, 0, 0, 1);
            fn_80034ED0(&gSmoke.mFrames[i], 5, 1, 0.0f, gSmoke.mFile->mMaxLod - 1, 0.0f, 0, 0, 0);
            pixels += size;
        }
        Set(&gSmoke.mAir.mWay, gSmokeWindX, 0.0f, gSmokeWindZ);
        if (fn_7FC90D50(&gSmoke.mAir.mWay) == 0.0f) VecZero(&gSmoke.mAir.mWay);
        gSmoke.mAir.mFall.x = 0.0f;
        gSmoke.mAir.mFall.y = -0.1f;
        gSmoke.mAir.mFall.z = 0.0f;
        for (i = 0; i < kNumSmokeWinds; i++) {
            SmokeWind* wind = &gSmoke.mWindStates[i];
            wind->mAngleMiddle = 0.0f;
            GlideStart(&wind->mAngleGlide, wind->mAngleMiddle, wind->mAngleMiddle, 0.0f, 2, nullptr);
            wind->mStrengthLeast = 0.0f;
            GlideStart(&wind->mStrengthGlide, wind->mStrengthLeast, wind->mStrengthLeast, 0.0f, 2, nullptr);
            wind->mAngleTime = RandomFloatUpTo(10.0f);
            wind->mStrengthTime = RandomFloatUpTo(10.0f);
        }
    }
    return true;
}

void SmokeClose() {
    fn_7FD345A8(lbl_80096200);
    IndexListDelete(gSmoke.mUsed);
    HeapFree(gSmoke.mPuffs);
    MemClear(&gSmoke, sizeof(gSmoke));
}

void SmokeWindsUpdate() {
    s32 i;
    SmokeWind* wind;
    SmokeAir* air = &gSmoke.mAir;
    for (i = 0; i < kNumSmokeWinds; i++) {
        wind = &gSmoke.mWindStates[i];
        if ((wind->mAngleTime -= gSmoke.mDelta) <= 0.0f) {
            wind->mAngle = wind->mAngleMiddle + 0.017453292f * (RandomUpTo(40) - 20);
            wind->mAngle = wind->mAngleMiddle + RandomFloatAround(0.17453292f);
            const f32 from = wind->mAngleGlide.mValue;
            const f32 seconds = RandomFloatRange(3.0f, 8.0f);
            GlideStart(&wind->mAngleGlide, from, wind->mAngle, seconds, 2, nullptr);
            wind->mAngleTime = RandomFloatRange(5.0f, 10.0f);
        }
        wind->mAngle = GlideUpdate(&wind->mAngleGlide, gSmoke.mDelta);
        if ((wind->mStrengthTime -= gSmoke.mDelta) <= 0.0f) {
            wind->mStrength = wind->mStrengthLeast + 0.15f * RandomUpTo(7);
            const f32 from = wind->mStrengthGlide.mValue;
            const f32 seconds = RandomFloatRange(2.0f, 5.0f);
            GlideStart(&wind->mStrengthGlide, from, wind->mStrength, seconds, 2, nullptr);
            wind->mStrengthTime = RandomFloatRange(3.0f, 7.0f);
        }
        wind->mStrength = GlideUpdate(&wind->mStrengthGlide, gSmoke.mDelta);
        Vec4 turn;
        fn_7FC8ED48(&turn, &gGame.x1d4_.mAxis.y, wind->mAngle);
        fn_7FC8E9E0(&air->mWinds[i], &air->mWay, &turn);
        VecScale(&air->mWinds[i], &air->mWinds[i], wind->mStrength);
    }
}

void SmokeClear() {
    if (gSmoke.mPuffs) {
        u16 i = IndexListFirst(gSmoke.mUsed);
        if (i != IndexList::kNone) {
            do {
                const u16 next = IndexListNext(gSmoke.mUsed, i);
                IndexListGive(gSmoke.mUsed, i);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
}

void SmokeUpdate(f32 dt) {
    gSmoke.mDelta = dt;
    if (gSmoke.mPuffs) {
        SmokeWindsUpdate();
        u16 i = IndexListFirst(gSmoke.mUsed);
        if (i != IndexList::kNone) {
            do {
                const u16 next = IndexListNext(gSmoke.mUsed, i);
                SmokePuffUpdate(&gSmoke.mPuffs[i], i);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
}

void SmokeDraw(const Camera* camera) {
    if (gSmoke.mPuffs) {
        gSmoke.mCamera = camera;
        SmokeSetUpDraw();
        u16 i = IndexListFirst(gSmoke.mUsed);
        while (i != IndexList::kNone) {
            SmokePuffDraw(&gSmoke.mPuffs[i]);
            i = IndexListNext(gSmoke.mUsed, i);
        }
        SmokeEndDraw();
    }
}

struct SmokeExtra {
    Color mColors[2];
    Color x08_;
    s16 x0c_;
    s16 x0e_;
};
CHECK_SIZEOF(SmokeExtra, sizeof(Vec4));

ObjectId SmokeStart(const SmokeParams* params, const Placement* place, ObjectId object, s32 bone) {
    if (gSmoke.mPuffs) {
    if (params->mLimited && gSmoke.mNumLimited == Smoke::kMostLimited) {
        SmokeStop(gSmoke.mLimited[0], 20.0f);
        for (s32 i = 1; i < gSmoke.mNumLimited; i++) gSmoke.mLimited[i - 1] = gSmoke.mLimited[i];
        gSmoke.mNumLimited--;
    }
    gObjectPriority = params->mPriority;
    ParticleEmitter* emitter = EmitterNew();
    if (params->mLimited) gSmoke.mLimited[gSmoke.mNumLimited++] = emitter->mId;
    EmitterSetMaker(emitter, SmokeMakePuff);
    EmitterSetFlags(emitter, kEmitOnce, 0);
    u32 look = u32(RandomFloatRange(20.0f, 40.0f)) / 4;
    if (params->mWindy) look |= (RandomUpTo(kNumSmokeWinds - 1) + 1) << 8;
    emitter->mData[0] = look;
    emitter->mData[1] = kNoObject;
    if (object == kNoObject) {
        EmitterSetPos(emitter, &place->mPos);
        EmitterSetAxes(emitter, place, 0.0f);
    } else {
        EmitterAttachModel(emitter, object, bone, params->mAlongZ, place, nullptr, params->mIsLocal, false);
    }
    EmitterSetRing(emitter, params->mRingTo, params->mRingFrom);
    EmitterSetAngles(emitter, params->mAngleFrom, params->mAngleTo, params->mAngleFrom, params->mAngleTo);
    const f32 rateRandom = params->mRate * params->mRateRandom;
    f32 rate = params->mRate - rateRandom;
    if (rate <= 0.0f) rate = 1e-6f;
    f32 loss = params->mRateLoss;
    const f32 lossRandom = loss * params->mRateLossRandom;
    loss -= lossRandom;
    if (loss < 0.0f) loss = 0.0f;
    EmitterSetRate(emitter, params->mCount, -1, rate, 2.0f * rateRandom, loss, 2.0f * lossRandom);
    const f32 lifeRandom = params->mLife * params->mLifeRandom;
    f32 life = params->mLife - lifeRandom;
    if (life <= 0.0f) life = 1e-6f;
    EmitterSetLife(emitter, life, 2.0f * lifeRandom);
    const f32 speedRandom = params->mSpeed * params->mSpeedRandom;
    f32 speed = params->mSpeed - speedRandom;
    if (speed <= 0.0f) speed = 0.0f;
    EmitterSetSpeed(emitter, speed, 2.0f * speedRandom);
    // Here the random part isn't doubled.
    const f32 sizeRandom = params->mSize * params->mSizeRandom;
    f32 size = params->mSize - sizeRandom;
    if (size <= 0.0f) size = 1e-6f;
    f32 size2 = params->mSize2;
    f32 size2Random = params->mSize2Random;
    size2Random = size2 * size2Random;
    size2 -= size2Random;
    if (size2 < size) size2 = size;
    EmitterSetSizes(emitter, size, params->mSize * params->mSizeRandom, size2, size2Random);
    SmokeExtra extra;
    Color unused;           // the game keeps room for it
    extra.mColors[0] = params->mColors[0];
    extra.mColors[1] = params->mColors[1];
    extra.x08_ = params->mExtra;
    extra.x0c_ = params->mExtra2;
    extra.x0e_ = params->mExtra3;
    EmitterSetExtra(emitter, reinterpret_cast<const Vec4*>(&extra));
    EmitterRun(emitter, params->mRunFor, params->mRunFor);
    return emitter->mId;
    }
    return kNoObject;
}

static inline f32 MostRate(const ParticleEmitter* emitter) { return emitter->mRate + emitter->mRateRandom; }

void SmokeStop(ObjectId smoke, f32 seconds) {
    ParticleEmitter* emitter = static_cast<ParticleEmitter*>(ObjectById(smoke));
    if (!emitter) return;
    if (seconds > 0.0f) {
        EmitterSetFlags(emitter, kEmitOnce, 0);
        const f32 loss = MostRate(emitter) / seconds;
        EmitterSetRateLoss(emitter, loss, 0.0f);
    } else {
        ObjectDelete(emitter);
    }
}

static inline SmokeForces* SmokeForcesNew() {
    SmokeForces* forces = reinterpret_cast<SmokeForces*>(new NewSmokeForces);
    return forces;
}

void SmokeForcesAdd(ObjectId emitter) {
    WObject* owner = ObjectById(emitter);
    if (owner) {
        gObjectPriority = owner->mPriority;
        SmokeForces* forces = SmokeForcesNew();
        SmokeForcesInit(forces, emitter, owner);
    }
}

static inline const Color* SecondColor(const NewParticle* particle) {
    return &reinterpret_cast<const SmokeExtra*>(particle->mExtra)->mColors[1];
}

bool SmokeMakePuff(NewParticle* particle, f32 dt) {
    const u16 index = IndexListTake(gSmoke.mUsed);
    if (index != IndexList::kNone) {
        SmokePuff* puff = &gSmoke.mPuffs[index];
        puff->mSpeed = particle->mDir;
        puff->mPos = particle->mPos;
        VecZero(&puff->mPush);
        puff->mFrame = 0.0f;
        puff->mLast = false;
        puff->mLife = particle->mLife;
        puff->mSin = fn_7FC8E3E8(RandomFloatAround(3.1415927f), &puff->mCos);
        puff->mSize = particle->mSize;
        puff->mGrowth = particle->mSize2 - particle->mSize;
        puff->mAlpha = 255.0f;
        puff->mAlpha = RandomFloatRange(160.0f, 255.0f);
        puff->mFade = particle->mData[0];
        puff->mWind = particle->mData[0] >> 8;
        const f32 part = RandomFloat();
        ColorBlend(&puff->mColor, reinterpret_cast<const Color*>(particle->mExtra), SecondColor(particle), part);
        puff->mRate = RandomUpTo(4);
        puff->mForces = particle->mData[1];
        gSmoke.mDelta = dt;
        SmokePuffUpdate(puff, index);
    }
    return false;
}

void SmokeAdd(const Vec3* pos, const Vec3* way, f32 from, f32 to, f32 life) {
    const u16 index = IndexListTake(gSmoke.mUsed);
    if (index != IndexList::kNone) {
        SmokePuff* puff = &gSmoke.mPuffs[index];
        if (way)
            puff->mSpeed = *way;
        else
            VecZero(&puff->mSpeed);
        VecZero(&puff->mPush);
        puff->mPos = *pos;
        puff->mFrame = 0.0f;
        puff->mLast = true;
        puff->mLife = life;
        puff->mSin = fn_7FC8E3E8(RandomFloatAround(3.1415927f), &puff->mCos);
        puff->mSize = from;
        puff->mGrowth = to - from;
        puff->mAlpha = RandomFloatRange(160.0f, 255.0f);
        puff->mFade = 64;
        puff->mWind = 0;
        puff->mRate = 5;
        puff->mColor.r = puff->mColor.g = puff->mColor.b = 0;
        puff->mForces = kNoObject;
    }
}

void SmokeAddColored(const Vec3* pos, const Vec3* way, const Vec3* push, s32 fade, const Color* color, f32 from, f32 to,
                     f32 frame, f32 life, f32 rate, f32 dt) {
    const u16 index = IndexListTake(gSmoke.mUsed);
    if (index != IndexList::kNone) {
        SmokePuff* puff = &gSmoke.mPuffs[index];
        if (way)
            puff->mSpeed = *way;
        else
            VecZero(&puff->mSpeed);
        if (push)
            puff->mPush = *push;
        else
            VecZero(&puff->mPush);
        puff->mPos = *pos;
        puff->mFrame = frame;
        puff->mLast = true;
        puff->mLife = life;
        puff->mSin = fn_7FC8E3E8(RandomFloatAround(3.1415927f), &puff->mCos);
        puff->mSize = from;
        puff->mGrowth = to - from;
        puff->mFade = fade;
        puff->mWind = 0;
        puff->mRate = -1;
        puff->mOwnRate = rate;
        puff->mColor = *color;
        puff->mAlpha = color->a;
        puff->mForces = kNoObject;
        if (dt > 0.0f) {
            gSmoke.mDelta = dt;
            SmokePuffUpdate(puff, index);
        }
    }
}

void SmokeSetUpDraw() {
    fn_7FD33BDC(lbl_80096200);
    fn_80036468(0, 15, 15, 15, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_80036468(1, 15, 15, 15, 15);
    fn_8003656C(1, 0, 0, 0, 1, 0);
    fn_80036468(2, 15, 15, 15, 2);
    fn_8003656C(2, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 4, 1, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_800364E8(1, 4, 7, 1, 0);
    fn_8003662C(1, 0, 0, 0, 1, 0);
    fn_800364E8(2, 7, 0, 2, 7);
    fn_8003662C(2, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0, 0, 255);
    fn_80036AEC(1, 0, 1, 255);
    fn_80036AEC(2, 255, 255, 255);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_80036F74(1, 4, 5, 0);
    fn_800370F8(1, 3, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(3);
    fn_80032AA4(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 0, 0);
    fn_8003777C(&gSmoke.mCamera->mWorld, 0);
    fn_8003785C(0);
}

void SmokeEndDraw() {}

void SmokePuffUpdate(SmokePuff* puff, u16 index) {
    if ((puff->mLife -= gSmoke.mDelta) <= 0.0f) {
        if ((puff->mAlpha -= 4.0f * puff->mFade * gSmoke.mDelta) < 0.0f) puff->mAlpha = 0.0f;
        if (puff->mAlpha < 64.0f) puff->mLast = true;
    }
    Vec3 move;
    VecScaledSum(&move, &puff->mSpeed, &puff->mPush, gSmoke.mDelta);
    const f32 rate = puff->mRate < 0 ? puff->mOwnRate : kSmokeRates[puff->mRate];
    puff->mFrame += gSmoke.mDelta * rate;
    puff->mSize += puff->mGrowth * gSmoke.mDelta;
    if (!puff->mLast && puff->mFrame >= f32(Smoke::kNumFirstFrames)) puff->mFrame -= f32(Smoke::kNumFirstFrames);
    if (puff->mWind != 0) {
        VecAddScaled(&move, &move, &gSmoke.mAir.mFall, gSmoke.mDelta);
        VecAddScaled(&move, &move, &gSmoke.mAir.mWinds[puff->mWind - 1], gSmoke.mDelta);
    }
    VecAdd(&puff->mPos, &puff->mPos, &move);
    if (puff->mForces != kNoObject) {
        const f32 push = fn_7FC90A9C(&puff->mPush);
        if (push > 0.0f) {
            f32 left = push - 6.0f * gSmoke.mDelta;
            if (left < 0.0f) left = 0.0f;
            const f32 part = 1.0f / push * left;
            puff->mPush.x *= part;
            puff->mPush.y *= part;
            puff->mPush.z *= part;
        }
        const SmokeForces* forces = static_cast<const SmokeForces*>(ObjectById(puff->mForces));
        if (forces) {
            if (forces->mStrength > 0.0f) {
                Vec3 way;
                Vec3 away;
                VecSub(&away, &forces->mCenter, &puff->mPos);
                const f32 distanceSq = VecLengthSq(&away);
                const f32 share = distanceSq > 0.0f ? SmokeMin(40.0f / distanceSq, 1.0f) : 1.0f;
                if (VecLengthSq(&puff->mPush) < 36.0f) {
                    RandomDirectionNear(&way, &forces->mWay, 50.0f);
                    VecAddScaled(&puff->mPush, &puff->mPush, &way, share * (gSmoke.mDelta * forces->mStrength));
                }
            }
        } else {
            puff->mForces = kNoObject;
        }
    }
    if (puff->mFrame >= f32(Smoke::kNumFrames) || (puff->mPos.y - 1.0f < lbl_80095FC8 && move.y < 0.0f))
        IndexListGive(gSmoke.mUsed, index);
}

// Two frames at a time, one blending into the next.
void SmokePuffDraw(SmokePuff* puff) {
    Vec3 a, b, right, up;
    const Mtx34* view = &gSmoke.mCamera->mView;
    const s32 frame = s32(puff->mFrame);
    s32 before = s32(puff->mFrame);
    if (--before < 0) before = Smoke::kNumFirstFrames - 1;
    fn_80035284(&gSmoke.mFrames[before], 0);
    fn_80035284(&gSmoke.mFrames[frame], 1);
    puff->mColor.a = s32(255.0f * (1.0f - (puff->mFrame - s32(puff->mFrame))));
    fn_800366EC(1, *reinterpret_cast<const GXColor*>(&puff->mColor));
    puff->mColor.a = s32(puff->mAlpha);
    fn_800366EC(2, *reinterpret_cast<const GXColor*>(&puff->mColor));
    right.x = puff->mCos * view->m[0][0] + puff->mSin * view->m[0][1];
    right.y = puff->mCos * view->m[1][0] + puff->mSin * view->m[1][1];
    right.z = puff->mCos * view->m[2][0] + puff->mSin * view->m[2][1];
    up.x = puff->mCos * view->m[0][1] - puff->mSin * view->m[0][0];
    up.y = puff->mCos * view->m[1][1] - puff->mSin * view->m[1][0];
    up.z = puff->mCos * view->m[2][1] - puff->mSin * view->m[2][0];
    a.x = puff->mSize * (right.x + up.x);
    a.y = puff->mSize * (right.y + up.y);
    a.z = puff->mSize * (right.z + up.z);
    b.x = puff->mSize * (-right.x + up.x);
    b.y = puff->mSize * (-right.y + up.y);
    b.z = puff->mSize * (-right.z + up.z);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    GXPosition3f32(puff->mPos.x + b.x, puff->mPos.y + b.y, puff->mPos.z + b.z);
    GXTexCoord2u8(0, 0);
    GXPosition3f32(puff->mPos.x + a.x, puff->mPos.y + a.y, puff->mPos.z + a.z);
    GXTexCoord2u8(1, 0);
    GXPosition3f32(puff->mPos.x - b.x, puff->mPos.y - b.y, puff->mPos.z - b.z);
    GXTexCoord2u8(1, 1);
    GXPosition3f32(puff->mPos.x - a.x, puff->mPos.y - a.y, puff->mPos.z - a.z);
    GXTexCoord2u8(0, 1);
}

void FlakSmokeDestroy(WObject* object) {
    if (object) object->mTable->Delete(object, 1);
}

WObject* FlakSmokeDelete(WObject* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, gFlakSmokeTable);
        WObjectDelete(object, 0);
        if (how > 0) WObjectFree(object);
    }
    return object;
}

static inline bool FlakSmokeIsOn(const FlakSmoke* smoke) {
    s32 flag, counter;
    const FlakSmokeBox* box;
    if ((box = smoke->mBox) != nullptr) {
        flag = StateNumber(box->mFlag);
        if (flag >= 0 && !TestFlag(flag)) return false;
        counter = StateNumber(box->mCounter);
        if (counter >= 0 && lbl_7FDE82A4[counter & 0x7F] < box->mLeast) return false;
    } else {
        flag = StateNumber(smoke->mDisc->mFlag);
        if (flag >= 0 && !TestFlag(flag)) return false;
        counter = StateNumber(smoke->mDisc->mCounter);
        if (counter >= 0 && lbl_7FDE82A4[counter & 0x7F] < smoke->mDisc->mLeast) return false;
    }
    return true;
}

void FlakSmokeUpdate(FlakSmoke* smoke) {
    if (!FlakSmokeIsOn(smoke)) return;
    if (!((smoke->mNext -= gObjectDelta) <= 0.0f)) return;
    Vec3 pos;
    if (smoke->mDisc) {
        if (gGame.mMission == kMission17)
            smoke->mNext = 1.0f / (smoke->mDisc->mRate > 0.0f ? smoke->mDisc->mRate : 20.0f);
        else
            smoke->mNext = 0.02f;
        const f32 distance = RandomFloatUpTo(smoke->mDisc->mRadius);
        f32 z;
        f32 x = distance * fn_7FC8E3E8(RandomFloatAround(3.1415927f), &z);
        z *= distance;
        const f32 height = smoke->mDisc->mLow + RandomFloatUpTo(smoke->mHeight);
        pos.x = smoke->mPlace.mPos.x + x * smoke->mPlace.mAxis.x.x + z * smoke->mPlace.mAxis.z.x;
        pos.z = smoke->mPlace.mPos.z + x * smoke->mPlace.mAxis.x.z + z * smoke->mPlace.mAxis.z.z;
        HeightGround(&pos.y, nullptr, pos.x, pos.z);
        pos.y += height;
    } else {
        if (gGame.mMission == kMission17)
            smoke->mNext = 1.0f / (smoke->mBox->mRate > 0.0f ? smoke->mBox->mRate : 20.0f);
        else
            smoke->mNext = 0.02f;
        const f32 x = RandomFloatAround(smoke->mPlace.x30_.x);
        const f32 z = RandomFloatAround(smoke->mPlace.x30_.z);
        const f32 height = smoke->mBox->mLow + RandomFloatUpTo(smoke->mHeight);
        pos.x = smoke->mPlace.mPos.x + smoke->mPlace.mAxis.x.x * x + smoke->mPlace.mAxis.z.x * z;
        pos.z = smoke->mPlace.mPos.z + smoke->mPlace.mAxis.x.z * x + smoke->mPlace.mAxis.z.z * z;
        HeightGround(&pos.y, nullptr, pos.x, pos.z);
        pos.y += height;
    }
    const f32 from = RandomFloatRange(1.0f, 2.0f);
    Vec3 way;
    way.x = 0.0f;
    way.y = 20.0f;
    way.z = 0.0f;
    SmokeAdd(&pos, &way, from, from + RandomFloatRange(10.0f, 30.0f), 0.0f);
    fn_7FD51370(kSoundFlak, &pos, 0);
}

static inline LevelObject* ObjectOfRef(StateRef ref) {
    const u16 number = ref;
    if (number == 0 || number == 0xFFFF || (ref >> 16 & 0xFF) != 0) return nullptr;
    return gLevel.mData->mObjects[number - 1];
}

static inline void InitDisc(FlakSmoke* smoke, const LevelObject* record) {
    smoke->mDisc = reinterpret_cast<const FlakSmokeDisc*>(record);
    smoke->mBox = nullptr;
    smoke->mPlace = gGame.x1d4_;
    smoke->mPlace.mPos = smoke->mDisc->mPos;
    smoke->mHeight = smoke->mDisc->mHigh - smoke->mDisc->mLow;
    WObjectAddKind(smoke, kObjectsWithSmoke);
    smoke->mNext = 0.0f;
}

static inline void InitBox(FlakSmoke* smoke, const LevelObject* record) {
    Mtx34 m;
    smoke->mBox = reinterpret_cast<const FlakSmokeBox*>(record);
    smoke->mDisc = nullptr;
    fn_7FC8FF80(&m, smoke->mBox->mAngles.x);
    fn_7FC908C0(&m, smoke->mBox->mAngles.y);
    fn_7FC90960(&m, smoke->mBox->mAngles.z);
    fn_7FC8FCBC(&m, &smoke->mPlace.mAxis.x, &smoke->mPlace.mAxis.y, &smoke->mPlace.mAxis.z);
    VecScale(&smoke->mPlace.x30_, &smoke->mBox->mSize, 0.5f);
    smoke->mPlace.mPos.x = smoke->mBox->mPos.x + smoke->mPlace.mAxis.x.x * smoke->mPlace.x30_.x +
                           smoke->mPlace.mAxis.y.x * smoke->mPlace.x30_.y + smoke->mPlace.mAxis.z.x * smoke->mPlace.x30_.z;
    smoke->mPlace.mPos.y = smoke->mBox->mPos.y + smoke->mPlace.mAxis.x.y * smoke->mPlace.x30_.x +
                           smoke->mPlace.mAxis.y.y * smoke->mPlace.x30_.y + smoke->mPlace.mAxis.z.y * smoke->mPlace.x30_.z;
    smoke->mPlace.mPos.z = smoke->mBox->mPos.z + smoke->mPlace.mAxis.x.z * smoke->mPlace.x30_.x +
                           smoke->mPlace.mAxis.y.z * smoke->mPlace.x30_.y + smoke->mPlace.mAxis.z.z * smoke->mPlace.x30_.z;
    smoke->mHeight = smoke->mBox->mHigh - smoke->mBox->mLow;
    WObjectAddKind(smoke, kObjectsWithSmoke);
    smoke->mNext = 0.0f;
}

static inline FlakSmoke* FlakSmokeNew() {
    FlakSmoke* smoke = reinterpret_cast<FlakSmoke*>(new NewFlakSmoke);
    return smoke;
}

void FlakSmokeMakeAll() {
    FlakSmoke* smoke;
    u32 number;
    const LevelObject* record;
    for (number = LevelNextOfKind(FlakSmokeDisc::kKind, 0); number != 0xFFFF;
         number = LevelNextOfKind(FlakSmokeDisc::kKind, number)) {
        record = ObjectOfRef(number);
        if (record) {
            gObjectPriority = 10;
            smoke = FlakSmokeNew();
            InitDisc(smoke, record);
        }
    }
    for (number = LevelNextOfKind(FlakSmokeBox::kKind, 0); number != 0xFFFF;
         number = LevelNextOfKind(FlakSmokeBox::kKind, number)) {
        record = ObjectOfRef(number);
        if (record) {
            gObjectPriority = 10;
            smoke = FlakSmokeNew();
            InitBox(smoke, record);
        }
    }
}
