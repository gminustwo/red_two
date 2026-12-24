#include "Game/Explosion.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Game/Effects.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Sounds.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

extern const u32* gBoltPalette;                 // a color for each of the first frames, a guess

Explosions gExplosions;
Fires gFires;

void ExplosionsSetUpDraw(const Mtx34* world) {
    fn_7FD33BDC(lbl_80096200);
    fn_80036920(0, 0, 2);
    fn_80036920(1, 0, 2);
    fn_80036468(0, 15, 8, 2, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_80036468(1, 8, 15, 2, 0);
    fn_8003656C(1, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 4, 1, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_800364E8(1, 4, 7, 1, 0);
    fn_8003662C(1, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0, 0, 255);
    fn_80036AEC(1, 0, 1, 255);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_80036F74(1, 4, 1, 0);
    fn_800370F8(1, 3, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(2);
    fn_80032AA4(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 0, 0);
    fn_8003777C(world, 0);
    fn_8003785C(0);
}

// Two frames at a time, one blending into the next.
void ExplosionDraw(const Explosion* explosion) {
    Vec3 a, b, right, up;
    GXColor color = {255, 255, 255, 255};
    if (explosion->mFrame < 0.0f) return;
    const Mtx34* view = &gExplosions.mCamera->mView;
    fn_80035284(&gExplosions.mFrames[explosion->mShown], 0);
    fn_80035284(&gExplosions.mFrames[explosion->mShown < Explosions::kNumFrames - 1 ? explosion->mShown + 1 : explosion->mShown], 1);
    color.r = color.g = color.b = color.a = u8(255.0f * (1.0f - (explosion->mFrame - fn_7FC8F94C(explosion->mFrame))));
    fn_800366EC(1, color);
    right.x = explosion->mCos * view->m[0][0] + explosion->mSin * view->m[0][1];
    right.y = explosion->mCos * view->m[1][0] + explosion->mSin * view->m[1][1];
    right.z = explosion->mCos * view->m[2][0] + explosion->mSin * view->m[2][1];
    up.x = explosion->mCos * view->m[0][1] - explosion->mSin * view->m[0][0];
    up.y = explosion->mCos * view->m[1][1] - explosion->mSin * view->m[1][0];
    up.z = explosion->mCos * view->m[2][1] - explosion->mSin * view->m[2][0];
    a.x = explosion->mHalfSize * (right.x + up.x);
    a.y = explosion->mHalfSize * (right.y + up.y);
    a.z = explosion->mHalfSize * (right.z + up.z);
    b.x = explosion->mHalfSize * (-right.x + up.x);
    b.y = explosion->mHalfSize * (-right.y + up.y);
    b.z = explosion->mHalfSize * (-right.z + up.z);
    fn_80037BB4(0);
    fn_80033130(0x80, 0, 4);
    GXPosition3f32(explosion->mPos.x + b.x, explosion->mPos.y + b.y, explosion->mPos.z + b.z);
    GXTexCoord2u8(0, 0);
    GXPosition3f32(explosion->mPos.x + a.x, explosion->mPos.y + a.y, explosion->mPos.z + a.z);
    GXTexCoord2u8(1, 0);
    GXPosition3f32(explosion->mPos.x - b.x, explosion->mPos.y - b.y, explosion->mPos.z - b.z);
    GXTexCoord2u8(1, 1);
    GXPosition3f32(explosion->mPos.x - a.x, explosion->mPos.y - a.y, explosion->mPos.z - a.z);
    GXTexCoord2u8(0, 1);
}

void ExplosionsDraw(const Camera* camera) {
    ExplosionsSetUpDraw(&camera->mWorld);
    gExplosions.mCamera = camera;
    u16 i = IndexListFirst(gExplosions.mUsed);
    while (i != IndexList::kNone) {
        ExplosionDraw(&gExplosions.mExplosions[i]);
        i = IndexListNext(gExplosions.mUsed, i);
    }
    fn_80036920(0, 0, 0);
    fn_80036920(1, 0, 0);
}

static inline f32 Delta() { return gExplosions.mDelta; }

void ExplosionUpdate(Explosion* explosion, u16 index) {
    if (explosion->mFrame < 0.0f) {
        if ((explosion->mFrame += Delta()) < 0.0f) return;
        explosion->mFrame = 0.0f;
    }
    explosion->mFrame += 19.5f * (gExplosions.mDelta * explosion->mRate);
    if ((explosion->mShown = fn_7FC8F974(explosion->mFrame)) < Explosions::kNumFrames) {
        if (explosion->mObject != kNoObject) {
            const Placement* place = ObjectPlace(explosion->mObject);
            if (place) {
                Mtx34 m;
                PlacementMatrix(place, &m);
                fn_7FC8F9F0(&explosion->mPos, &m, &explosion->mOnObject);
            } else {
                explosion->mObject = kNoObject;
            }
        }
        if (explosion->HasLight() && explosion->mShown > 0 && explosion->mShown <= 16) {
            const u32* color = &gBoltPalette[explosion->mShown - 1];
            fn_7FD34238(lbl_80096200, lbl_8009611C, 0, color, &explosion->mPos, 50.0f);
        }
    } else {
        IndexListGive(gExplosions.mUsed, index);
    }
}

void ExplosionsUpdate(f32 dt) {
    gExplosions.mDelta = dt;
    u16 i = IndexListFirst(gExplosions.mUsed);
    if (i != IndexList::kNone) {
        do {
            const u16 next = IndexListNext(gExplosions.mUsed, i);
            ExplosionUpdate(&gExplosions.mExplosions[i], i);
            i = next;
        } while (i != IndexList::kNone);
    }
}

void ExplosionsInit(s32 most) {
    MemClear(&gExplosions, sizeof(gExplosions));
    gExplosions.mExplosions = static_cast<Explosion*>(HeapAlloc(most * sizeof(Explosion), 0));
    gExplosions.mUsed = IndexListNew(most);
    u32 size;
    gExplosions.mFile = static_cast<ImageHeader*>(fn_7FD5A8A4("explo", &size));
    size = (size - sizeof(ImageHeader)) / Explosions::kNumFrames;
    u8* pixels = reinterpret_cast<u8*>(gExplosions.mFile + 1);
    for (int i = 0; i < Explosions::kNumFrames; i++) {
        fn_80034C34(&gExplosions.mFrames[i], pixels, gExplosions.mFile->mWidth, gExplosions.mFile->mHeight, 14, 0, 0, 1);
        fn_80034ED0(&gExplosions.mFrames[i], 5, 1, 0.0f, gExplosions.mFile->mMaxLod - 1, 0.0f, 0, 0, 0);
        pixels += size;
    }
}

void ExplosionsClose() {
    fn_7FD345A8(lbl_80096200);
    IndexListDelete(gExplosions.mUsed);
    HeapFree(gExplosions.mExplosions);
    MemClear(&gExplosions, sizeof(gExplosions));
}

void ExplosionsClear() {
    u16 i = IndexListFirst(gExplosions.mUsed);
    if (i != IndexList::kNone) {
        do {
            const u16 next = IndexListNext(gExplosions.mUsed, i);
            IndexListGive(gExplosions.mUsed, i);
            i = next;
        } while (i != IndexList::kNone);
    }
}

static inline void Add(ObjectId object, const Vec3* pos, bool light, f32 size, f32 rate, f32 delay) {
    if (-delay < f32(Explosions::kNumFrames)) {
        const u16 index = IndexListTake(gExplosions.mUsed);
        if (index != IndexList::kNone) {
            Explosion* explosion = &gExplosions.mExplosions[index];
            explosion->mPos = *pos;
            explosion->mShown = 0;
            explosion->mRate = rate;
            explosion->mHalfSize = 0.5f * size;
            explosion->mSin = fn_7FC8E3E8(RandomFloatUpTo(3.1415927f) - 1.5707964f, &explosion->mCos);
            explosion->mFrame = -delay;
            explosion->mLight = light;
            explosion->mObject = object;
            const Placement* place = ObjectPlace(object);
            if (place) {
                Mtx34 m;
                fn_7FC904DC(&m, PlacementMatrix(place, &m));
                fn_7FC8F9F0(&explosion->mOnObject, &m, pos);
            }
        }
    }
}

const s32 kSoundExplosion = 0x92;

void ExplosionAddQuiet(ObjectId object, const Vec3* pos, bool light, f32 size, f32 rate, f32 delay) {
    Add(object, pos, light, size, rate, delay);
}

void ExplosionAddOn(ObjectId object, const Vec3* pos, bool light, bool quiet, f32 size) {
    Add(object, pos, light, size, 1.0f, 0.0f);
    if (!quiet) fn_7FD50E00(pos, kSoundExplosion, 0xFFFF);
}

void fn_7FC7C718(ObjectId object, const Vec3* pos, bool light, bool quiet, f32 size, f32 sizeRandom, f32 rate) {
    Add(object, pos, light, size + RandomFloatUpTo(sizeRandom), rate, 0.0f);
    if (!quiet) fn_7FD50E00(pos, kSoundExplosion, 0xFFFF);
}

void ExplosionAddPlain(const Vec3* pos, bool light, bool, f32 size) {
    ExplosionAddQuiet(kNoObject, pos, light, size, 1.0f, 0.0f);
}

void ExplosionAdd(const Vec3* pos, bool light, bool quiet, f32 size, f32 sizeRandom, f32 rate) {
    ExplosionAddQuiet(kNoObject, pos, light, size + RandomFloatUpTo(sizeRandom), rate, 0.0f);
    if (!quiet) fn_7FD50E00(pos, kSoundExplosion, 0xFFFF);
}

void fn_7FC7C910(ObjectId object, const Vec3* pos, s32 least, s32 most, bool light, bool quiet, f32 near, f32 far, f32 size,
                 f32 sizeRandom, f32 rate) {
    const s32 count = RandomRange(least, most);
    for (s32 i = 0; i < count; i++) {
        Vec3 at;
        RandomDirection(&at);
        VecAddScaled(&at, pos, &at, RandomFloatRange(near, far));
        f32 its = rate + RandomFloatAround(0.2f * rate);
        if (its < 0.5f) its = 0.5f;
        Add(object, &at, light, size + RandomFloatUpTo(sizeRandom), its, RandomFloatUpTo(0.4f));
    }
    if (!quiet) fn_7FD50E00(pos, kSoundExplosion, 0xFFFF);
}

void ExplosionAddBox(ObjectId object, const Placement* place, const Vec3* box, s32 least, s32 most, bool light, bool quiet,
                     f32 near, f32 far, f32 size, f32 sizeRandom, f32 rate) {
    const s32 count = RandomRange(least, most);
    for (s32 i = 0; i < count; i++) {
        Vec3 off;
        off.x = box->x * RandomFloatRange(near, far);
        if (Random() & 1) off.x = -off.x;
        off.y = box->y * RandomFloatRange(near, far);
        if (Random() & 1) off.y = -off.y;
        off.z = box->z * RandomFloatRange(near, far);
        if (Random() & 1) off.z = -off.z;
        Vec3 at;
        at.x = place->mPos.x + off.x * place->mAxis.x.x + off.y * place->mAxis.y.x + off.z * place->mAxis.z.x;
        at.y = place->mPos.y + off.x * place->mAxis.x.y + off.y * place->mAxis.y.y + off.z * place->mAxis.z.y;
        at.z = place->mPos.z + off.x * place->mAxis.x.z + off.y * place->mAxis.y.z + off.z * place->mAxis.z.z;
        f32 its = rate + RandomFloatAround(0.2f * rate);
        if (its < 0.5f) its = 0.5f;
        Add(object, &at, light, size + RandomFloatUpTo(sizeRandom), its, RandomFloatUpTo(0.4f));
    }
    if (!quiet) fn_7FD50E00(&place->mPos, kSoundExplosion, 0xFFFF);
}

bool FireInit(s32 most) {
    MemClear(&gFires, sizeof(gFires));
    gFires.mUsed = IndexListNew(most);
    gFires.mPuffs = static_cast<FirePuff*>(HeapAlloc(most * sizeof(FirePuff), 0));
    return true;
}

void FireClose() {
    HeapFree(gFires.mPuffs);
    IndexListDelete(gFires.mUsed);
    MemClear(&gFires, sizeof(gFires));
}

void FireClear() {
    u16 i = IndexListFirst(gFires.mUsed);
    if (i != IndexList::kNone) {
        do {
            const u16 next = IndexListNext(gFires.mUsed, i);
            IndexListGive(gFires.mUsed, i);
            i = next;
        } while (i != IndexList::kNone);
    }
}

void FireSetUpDraw(const Camera* camera) {
    fn_7FD33BDC(lbl_80096200);
    fn_80036920(0, 0, 2);
    fn_80036468(0, 15, 8, 12, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 4, 1, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_80036AEC(0, 0, 0, 255);
    fn_800327D4(0, 1, 4, 60, 0, 125);
    fn_80036F74(1, 4, 1, 0);
    fn_800370F8(1, 3, 0);
    fn_80037170(1);
    fn_800333A4(0);
    fn_8003477C(0);
    fn_80036C8C(1);
    fn_80032AA4(1);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 0, 0);
    fn_8003777C(&camera->mWorld, 0);
    fn_8003785C(0);
}

void FirePuffDraw(const FirePuff* puff, const Camera* camera) {
    Vec3 a, b, right, up;
    const Mtx34* view = &camera->mView;
    const f32 size = 0.5f * puff->mSize;
    fn_80035284(&gExplosions.mFrames[s32(puff->mFrame)], 0);
    GXColor color;          // only its alpha is used
    // Meant to be 255 / 7, so that the last seven frames fade out? This way they hardly do.
    color.a = u8(puff->mFrame < 32.0f ? 255.0f : 255.0f - 7.0f / 255.0f * (puff->mFrame - 32.0f));
    fn_800366EC(1, color);
    right.x = puff->mCos * view->m[0][0] + puff->mSin * view->m[0][1];
    right.y = puff->mCos * view->m[1][0] + puff->mSin * view->m[1][1];
    right.z = puff->mCos * view->m[2][0] + puff->mSin * view->m[2][1];
    up.x = puff->mCos * view->m[0][1] - puff->mSin * view->m[0][0];
    up.y = puff->mCos * view->m[1][1] - puff->mSin * view->m[1][0];
    up.z = puff->mCos * view->m[2][1] - puff->mSin * view->m[2][0];
    a.x = size * (right.x + up.x);
    a.y = size * (right.y + up.y);
    a.z = size * (right.z + up.z);
    b.x = size * (-right.x + up.x);
    b.y = size * (-right.y + up.y);
    b.z = size * (-right.z + up.z);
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

void FireDraw(const Camera* camera) {
    FireSetUpDraw(camera);
    u16 i = IndexListFirst(gFires.mUsed);
    while (i != IndexList::kNone) {
        const FirePuff* puff = &gFires.mPuffs[i];
        FirePuffDraw(puff, camera);
        i = IndexListNext(gFires.mUsed, i);
    }
    fn_80036920(0, 0, 0);
    fn_80036920(1, 0, 0);
}

static inline void PuffUpdate(FirePuff* puff, u16 index, f32 dt) {
    if ((puff->mFrame += puff->mRate * dt) >= f32(Explosions::kNumFrames))
        IndexListGive(gFires.mUsed, index);
    else
        VecAddScaled(&puff->mPos, &puff->mPos, &puff->mSpeed, dt);
}

void FireUpdate(f32 dt) {
    u16 i = IndexListFirst(gFires.mUsed);
    if (i != IndexList::kNone) {
        do {
            const u16 next = IndexListNext(gFires.mUsed, i);
            PuffUpdate(&gFires.mPuffs[i], i, dt);
            i = next;
        } while (i != IndexList::kNone);
    }
}

static inline void AddPuff(const NewParticle* particle, f32 dt) {
    FirePuff* puff;
    const u16 index = IndexListTake(gFires.mUsed);
    if (index == IndexList::kNone) return;
    puff = &gFires.mPuffs[index];
    puff->mPos = particle->mPos;
    puff->mSpeed = particle->mDir;
    puff->mSize = particle->mSize;
    puff->mSin = fn_7FC8E518(&puff->mCos, RandomFloatAround(3.1415927f));
    puff->mFrame = 0.0f;
    puff->mRate = f32(Explosions::kNumFrames) / particle->mLife;
    if (dt > 0.0f) {
        if ((puff->mFrame += puff->mRate * dt) >= f32(Explosions::kNumFrames))
            IndexListGive(gFires.mUsed, index);
        else
            VecAddScaled(&puff->mPos, &puff->mPos, &puff->mSpeed, dt);
    }
}

bool FireMakePuff(NewParticle* particle, f32 dt) {
    AddPuff(particle, dt);
    return false;
}

static inline f32 Speed(const FireParams* params) { return 0.8f * params->mSpeed; }
static inline f32 Size(const FireParams* params) { return 0.8f * params->mSize; }
static inline f32 Life(const FireParams* params) { return 0.8f * params->mLife; }
static inline f32 Rate(const FireParams* params) { return 40.0f * params->mRate; }

ObjectId FireStart(const FireParams* params, const Placement* place, ObjectId object, s32 bone, bool alongZ) {
    gObjectPriority = 0;
    ParticleEmitter* emitter = EmitterNew();
    EmitterSetMaker(emitter, FireMakePuff);
    if (place) {
        EmitterSetPos(emitter, &place->mPos);
        EmitterSetAxes(emitter, place, 0.0f);
    }
    EmitterSetRing(emitter, params->mRingTo, params->mRingFrom);
    EmitterSetRate(emitter, -1, -1, Rate(params), 12.0f * params->mRate, 0.0f, 0.0f);
    EmitterSetOutwards(emitter, 0.0f, params->mSpread);
    EmitterSetSpeed(emitter, Speed(params), 0.4f * params->mSpeed);
    EmitterSetLife(emitter, Life(params), 0.4f * params->mLife);
    EmitterSetSizes(emitter, Size(params), 0.4f * params->mSize, 0.8f * params->mSize, 0.4f * params->mSize);
    if (object != kNoObject)
        EmitterAttachModel(emitter, object, bone, alongZ, bone < 0 ? &emitter->mPlace : nullptr, nullptr, true, false);
    return emitter->mId;
}

static inline f32 MostRate(const ParticleEmitter* emitter) { return emitter->mRate + emitter->mRateRandom; }

void FireStop(ObjectId fire, f32 seconds) {
    ParticleEmitter* emitter = static_cast<ParticleEmitter*>(ObjectById(fire));
    if (!emitter) return;
    if (seconds > 0.0f) {
        EmitterSetFlags(emitter, kEmitOnce, 0);
        const f32 loss = MostRate(emitter) / seconds;
        EmitterSetRateLoss(emitter, loss, 0.0f);
    } else {
        ObjectDelete(emitter);
    }
}

void FireAddPuff(const NewParticle* particle, f32 dt) { AddPuff(particle, dt); }
