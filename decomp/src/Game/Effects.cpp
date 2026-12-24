#include "Game/Effects.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/ScreenFade.hpp"
#include "Game/BlastWave.hpp"
#include "Game/BlobParticles.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftWake.hpp"
#include "Game/Debris.hpp"
#include "Game/EngineGlow.hpp"
#include "Game/Explosion.hpp"
#include "Game/Flares.hpp"
#include "Game/Game.hpp"
#include "Game/GlowLights.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/Harvey.hpp"
#include "Game/HitSparks.hpp"
#include "Game/IonSparks.hpp"
#include "Game/Level.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/ObjDs2Core.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Shockwave.hpp"
#include "Game/ShotFlash.hpp"
#include "Game/Smoke.hpp"
#include "Game/SpeedLines.hpp"
#include "Game/Stats.hpp"
#include "Game/VolFog.hpp"
#include "Game/WaterEffects.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

// Effects without a file of their own here yet, in the order they are opened.
struct EffectCounts {
    s16 mExplosions;
    s16 mFirePuffs;
    s16 mSmoke; 
    s16 mHitSparks;
    s16 mPieces;            // +0x08
    s16 mShrapnel;
    s16 mChunks;
    s16 mBlastWaves;
    s16 mSplashes;          // +0x10
    s16 mRipples;
    s16 mMarks;
};
CHECK_SIZEOF(EffectCounts, 0x16);

extern const EffectCounts* gEffectCounts[kNumMissions];

Effects gEffects;

void EffectsOpen() {
    const EffectCounts* const counts = gEffectCounts[gGame.mMission];
    MemClear(&gEffects, sizeof(gEffects));
    gEffects.mUsed = IndexListNew(Effects::kNumLights);
    gEffects.mLights = static_cast<EffectLight*>(HeapAlloc(Effects::kNumLights * sizeof(EffectLight), 2 << 16));
    gEffects.mBrightness = 255;
    gEffects.mFlash = 0.0f;
    ExplosionsInit(counts->mExplosions);
    FireInit(counts->mFirePuffs);
    SmokeInit(counts->mSmoke);
    HitSparksInit(counts->mHitSparks);
    DebrisOpen(counts->mPieces, counts->mShrapnel, counts->mChunks);
    BlastWavesInit(counts->mBlastWaves);
    WaterEffectsInit(counts->mSplashes, counts->mRipples);
    CraftWakeOpen();
    BlobSparksOpen();
    BlobPuffsOpen();
    SpeedLinesInit();
    FlaresInit();
    GlowFilesLoad();
    EngineGlowsOpen();
    GlareReset();
    ShotFlashesOpen();
    VolFogReset();
    MarksOpen(counts->mMarks);
    ShockwavesOpen(128);
    fn_7FC7F2D0();
    IonSparksLoad();
    Ds2ShieldsOpen();
}

void EffectsResetWake() {
    CraftWakeClose();
    CraftWakeOpen();
}

void EffectsClose() {
    Ds2ShieldsClose();
    IonSparksUnload();
    EffectsClear();
    fn_7FC7F4AC();
    MarksClose();
    ShockwavesClose();
    CraftWakeClose();
    fn_7FC89838();
    ShotFlashesClose();
    EngineGlowsClose();
    FlaresClose();
    GlowFilesFree();
    WaterEffectsClose();
    BlastWavesClose();
    SpeedLinesClose();
    HitSparksClose();
    DebrisClose();
    BlobPuffsClose();
    BlobSparksClose();
    SmokeClose();
    FireClose();
    ExplosionsClose();
    HeapFree(gEffects.mLights);
    IndexListDelete(gEffects.mUsed);
    MemClear(&gEffects, sizeof(gEffects));
}

void EffectsAddLight(u32 lights, s32 r4, const Color* color, const Vec3* pos, f32 range, f32 hold, f32 fade) {
    const u16 index = IndexListTake(gEffects.mUsed);
    if (index == IndexList::kNone) return;
    EffectLight* const light = &gEffects.mLights[index];
    light->mColor = *color;
    light->mLeft = hold + fade;
    light->mHold = hold;
    light->mFade = fade;
    light->x04_ = r4;
    light->mLights = lights;
    light->mPos = *pos;
    light->mRange = range;
    light->mKind = EffectLight::kPoint;
    GlideStart(&light->mStrength, 1.0f, 1.0f, 0.0f, kGlideLinear, nullptr);
}

void EffectsUpdateLights(f32 dt) {
    u16 i = IndexListFirst(gEffects.mUsed);
    if (i != IndexList::kNone) {
        do {
            const u16 next = IndexListNext(gEffects.mUsed, i);
            EffectLight* const light = &gEffects.mLights[i];
            light->mLeft -= dt;
            if (light->mLeft <= light->mHold) {
                light->mHold = 0.0f;
                GlideStart(&light->mStrength, light->mStrength.GetValue(), 0.0f, light->mFade, kGlideLinear, nullptr);
            }
            GlideUpdate(&light->mStrength, dt);
            if (light->mLeft > 0.0f) {
                Color color;
                const f32 strength = light->mStrength.GetValue();
                color.r = static_cast<u8>(light->mColor.r * strength);
                color.g = static_cast<u8>(light->mColor.g * strength);
                color.b = static_cast<u8>(light->mColor.b * strength);
                switch (light->mKind) {
                case EffectLight::kNone:
                    break;
                case EffectLight::k2:
                    break;
                case EffectLight::kPoint:
                    fn_7FD34238(lbl_80096200, light->mLights, light->x04_, reinterpret_cast<const u32*>(&color), &light->mPos,
                                light->mRange);
                    break;
                }
            } else {
                IndexListGive(gEffects.mUsed, i);
            }
            i = next;
        } while (i != IndexList::kNone);
    }
}

static inline void ClearLights() {
    u16 i = IndexListFirst(gEffects.mUsed);
    if (i != IndexList::kNone) {
        do {
            const u16 next = IndexListNext(gEffects.mUsed, i);
            IndexListGive(gEffects.mUsed, i);
            i = next;
        } while (i != IndexList::kNone);
    }
}

void EffectsClear() {
    ClearLights();
    DebrisClear();
    ExplosionsClear();
    FireClear();
    SpeedLinesClear();
    HitSparksClear();
    BlobSparksClear();
    BlobPuffsClear();
    SmokeClear();
    BlastWavesClear();
    WaterEffectsClear();
    gEffects.mFlash = 0.0f;
    MarksClear();
    ShockwavesClear();
}

void EffectsUpdate(f32 dt) {
    EffectsUpdateLights(dt);
    DebrisUpdate(dt);
    BlastWavesUpdate(dt);
    WaterEffectsUpdate(dt);
    ExplosionsUpdate(dt);
    FireUpdate(dt);
    SpeedLinesUpdate(dt);
    HitSparksUpdate(dt);
    BlobSparksUpdate(dt);
    BlobPuffsUpdate(dt);
    SmokeUpdate(dt);
    fn_7FC7F4EC(dt);
    ShockwavesUpdate(dt);
}

void EffectsDrawShadows(const Camera* camera) { DebrisDrawShadows(camera); }

void EffectsDraw(const Camera* camera) {
    ObjectsDraw(0x39, 6);
    IonBeamsDraw();
    ExplosionsDraw(camera);
    DebrisDraw(camera);
    FireDraw(camera);
    SpeedLinesDraw(camera);
    HitSparksDraw(camera);
    BlobSparksDraw(camera);
    BlobPuffsDraw(camera);
    ShotFlashesDraw();
    GlowsAndBeamsDraw();
    FlaresDraw();
    BlastWavesDraw(camera);
    WaterEffectsDraw(camera);
    GlareDraw();
    const f32 dt = gGame.mDelta;
    if (gEffects.mFlash > 0.0f) {
        if ((gEffects.mFlash -= dt) <= 0.0f) gEffects.mFlash = 0.0f;
        ScreenFill(&gEffects.mFlashColor);
    }
}

void EffectsDarken() {
    if (gEffects.mBrightness != 255) ScreenDarken(gEffects.mBrightness);
}

void EffectsFlash(u8 r, u8 g, u8 b, f32 seconds) {
    gEffects.mFlash = seconds;
    gEffects.mFlashColor.r = r;
    gEffects.mFlashColor.g = g;
    gEffects.mFlashColor.b = b;
    gEffects.mFlashColor.a = 255;
}

void EffectsSetBrightness(u8 brightness) { gEffects.mBrightness = brightness; }

void PlacementAlong(Placement* out, const Vec3* z, const Placement* from) {
    Placement place;
    if (from)
        place = *from;
    else
        place = gGame.x1d4_;
    *out = place;
    PlacementAim(out, z, kAxisY);
}

Placement* PlacementOnHit(Placement* out, const HitInfo* hit, bool spin) {
    const Vec3* const dir = static_cast<const Vec3*>(hit->mDirection);
    if (dir) {
        const f32 along = VecDot(dir, &hit->mWhere->mNormal);
        out->mAxis.y = hit->mWhere->mNormal;
        if (FAbs(along) < 0.999999f) {
            fn_7FC8F7C4(&out->mAxis.z, static_cast<const Vec3*>(hit->mDirection), &hit->mWhere->mNormal);
            fn_7FC90D50(&out->mAxis.z);
            fn_7FC8FC40(&out->mAxis.x, &out->mAxis.y, &out->mAxis.z);
        } else {
            PlacementReset(out);
            PlacementAim(out, &hit->mWhere->mNormal, kAxisY);
        }
    } else {
        PlacementReset(out);
        PlacementAim(out, &hit->mWhere->mNormal, kAxisY);
    }
    VecAddScaled(&out->mPos, &hit->mWhere->mSpot, &hit->mWhere->mNormal, 0.005f);
    if (spin) PlacementRotateAxis(out, kAxisY, RandomUpTo(360));
    return out;
}

Vec3* RandomDirection(Vec3* out) {
    do {
        out->x = RandomFloatAround(1.0f);
        out->y = RandomFloatAround(1.0f);
        out->z = RandomFloatAround(1.0f);
    } while (out->x * out->x + out->y * out->y + out->z * out->z <= 1e-06f);
    fn_7FC90D50(out);
    return out;
}

Vec3* RandomDirectionNear(Vec3* out, const Vec3* dir, f32 degrees) {
    Vec3 a, b;
    Vec4 turn, turnB;
    fn_7FC90E7C(&a, dir);
    fn_7FC8F8B4(&b, &a, dir);
    fn_7FC8EC8C(&turn, &a, RandomFloatAround(degrees));
    fn_7FC8EC8C(&turnB, &b, RandomFloatAround(degrees));
    fn_7FC8EE7C(&turn, &turn, &turnB);
    fn_7FC8E9E0(out, dir, &turn);
    return out;
}

Color* ColorBlend(Color* out, const Color* a, const Color* b, f32 part) {
    const f32 rest = 1.0f - part;
    out->r = static_cast<u8>(a->r * rest + b->r * part);
    out->g = static_cast<u8>(a->g * rest + b->g * part);
    out->b = static_cast<u8>(a->b * rest + b->b * part);
    out->a = static_cast<u8>(a->a * rest + b->a * part);
    return out;
}

Color* ColorBlendList(Color* out, const Color* colors, s32 count, bool around, s32 index, f32 part) {
    s32 next = index + 1;
    if (next >= count) next = around ? 0 : count - 1;
    return ColorBlend(out, &colors[index], &colors[next], part);
}

struct EffectTextures {
    u8 x00_[4];
    u32 mNumMaterials;
    Material mMaterials[1];
};

StaticModel* EffectModelLoad(const char* name, bool changeMaterials, bool x400, bool x800) {
    char file[64];
    ModelFiles files;
    u32 unused;             // the game keeps room for one more
    fn_80051498(file, "%s_su", name);
    files.mSkeleton = static_cast<ModelSkeleton*>(fn_7FD5A8A4(file, nullptr));
    fn_80051498(file, "%s_ge", name);
    files.mGeometry = reinterpret_cast<ModelGeometry*>(fn_7FD5A8A4(file, nullptr));
    fn_80051498(file, "%s_si", name);
    files.mTextures = reinterpret_cast<ModelTextures*>(fn_7FD5A8A4(file, nullptr));
    EffectTextures* const textures = reinterpret_cast<EffectTextures*>(files.mTextures);
    if (changeMaterials) {
        for (u32 i = 0; i < textures->mNumMaterials; i++) {
            Material* const material = &textures->mMaterials[i];
            material->mFlags = material->mFlags & ~0xC00;
            if (x400) material->mFlags |= 0x400;
            if (x800) material->mFlags |= 0x800;
        }
    }
    return StaticModelNew(name, files.mSkeleton, files.mGeometry, files.mTextures, nullptr, 0);
}

// Effects as level objects.
enum { kObjSmoke = 0xAA, kObjFire = 0xAB };

struct EffectObject {
    u16 mKind;
    u8 x02_[0x46];
    s32 mTo;                // +0x48: a LevelObject*, what it belongs to, from EffectObjectAttach on
    u8 x4c_[4];
    u32 mToNumber;          // +0x50: 0 for none
    f32 x54_[4];            // the rest is for what makes the effect, by the kind
    union {
        s32 mCount;         // +0x64
        f32 x64_;
    };
    f32 x68_[13];
};
CHECK_OFFSETOF(EffectObject, x68_, 0x68);

void EffectObjectAttach(EffectObject* effect, LevelObject* to) {
    Mtx34 inverse, m, turned;
    fn_7FC228B0(&inverse, to);
    fn_7FC904DC(&inverse, &inverse);
    fn_7FC228B0(&m, reinterpret_cast<LevelObject*>(effect));
    // x stays, y becomes z
    turned.m[0][0] = m.m[0][0];
    turned.m[1][0] = m.m[1][0];
    turned.m[2][0] = m.m[2][0];
    turned.m[0][1] = m.m[0][2];
    turned.m[1][1] = m.m[1][2];
    turned.m[2][1] = m.m[2][2];
    turned.m[0][2] = -m.m[0][1];
    turned.m[1][2] = -m.m[1][1];
    turned.m[2][2] = -m.m[2][1];
    turned.m[0][3] = m.m[0][3];
    turned.m[1][3] = m.m[1][3];
    turned.m[2][3] = m.m[2][3];
    fn_7FC90610(&m, &inverse, &turned);
    fn_7FC22910(reinterpret_cast<LevelObject*>(effect), &m);
    effect->mTo = reinterpret_cast<s32>(to);
}

static inline LevelObject* FindObject(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF)) return nullptr;
    return gLevel.mData->mObjects[(number & 0xFFFF) - 1];
}

void EffectObjectsAttach() {
    u32 i;
    EffectObject *effect, *fire;
    LevelObject* to;
    for (i = LevelNextOfKind(kObjSmoke, 0); i != 0xFFFF; i = LevelNextOfKind(kObjSmoke, i)) {
        if ((effect = reinterpret_cast<EffectObject*>(FindObject(i))) != nullptr && effect->mToNumber != 0 &&
            (to = FindObject(effect->mToNumber)) != nullptr)
            EffectObjectAttach(effect, to);
    }
    for (i = LevelNextOfKind(kObjFire, 0); i != 0xFFFF; i = LevelNextOfKind(kObjFire, i)) {
        if ((fire = reinterpret_cast<EffectObject*>(FindObject(i))) != nullptr && fire->mToNumber != 0 &&
            (to = FindObject(fire->mToNumber)) != nullptr)
            EffectObjectAttach(fire, to);
    }
}

static inline void SetGray(Color* color, u8 gray, u8 a) {
    color->r = color->g = color->b = gray;
    color->a = a;
}

void EffectObjectStart(const EffectObject* effect) {
    if (!effect->mTo) return;
    LevelInstance* next;
    const ObjectId object = LevelObjectFirst(reinterpret_cast<const LevelObject*>(effect->mTo), &next);
    if (object == kNoObject) return;
    Placement local, place;
    Mtx34 world, m;
    fn_7FC228B0(&m, reinterpret_cast<const LevelObject*>(effect));
    PlacementFromScaledMatrix(&local, &m);
    PlacementMatrix(ObjectPlace(object), &world);
    fn_7FC90610(&world, &world, &m);
    PlacementFromScaledMatrix(&place, &world);
    switch (effect->mKind) {
    case kObjSmoke: {
        SmokeParams smoke;
        smoke.mPriority = 0;
        smoke.mRate = effect->x54_[0];
        smoke.mRateRandom = effect->x54_[1];
        smoke.mCount = effect->mCount;
        smoke.mLife = effect->x68_[0];
        smoke.mLifeRandom = effect->x68_[1];
        smoke.mSpeed = effect->x68_[2];
        smoke.mSpeedRandom = effect->x68_[3];
        smoke.mSize = effect->x68_[4];
        smoke.mSizeRandom = effect->x68_[5];
        smoke.mSize2 = effect->x68_[6];
        smoke.mSize2Random = effect->x68_[7];
        smoke.mAngleFrom = effect->x68_[8];
        smoke.mAngleTo = effect->x68_[9];
        smoke.mRingFrom = effect->x68_[10];
        smoke.mRingTo = effect->x68_[11];
        SetGray(&smoke.mColors[0], 0, 255);
        SetGray(&smoke.mColors[1], 64, 255);
        *reinterpret_cast<u32*>(&smoke.mExtra) = 0;
        smoke.mExtra2 = smoke.mExtra3 = 0;
        smoke.mRunFor = effect->x68_[12];
        smoke.mAlongZ = false;
        smoke.mIsLocal = false;
        smoke.mLimited = false;
        smoke.mWindy = false;
        SmokeStart(&smoke, &local, object, -1);
        break;
    }
    case kObjFire: {
        FireParams fire;
        FireParamsReset(&fire);
        fire.mSpeed = effect->x54_[0];
        fire.mSize = effect->x54_[1];
        fire.mRingTo = effect->x54_[2];
        fire.mRingFrom = effect->x54_[3];
        fire.mSpread = effect->x64_;
        fire.mLife = effect->x68_[0];
        fire.mRate = effect->x68_[1];
        FireStart(&fire, &place, object, -1, false);
        break;
    }
    }
}

// Somewhere in the box, from that part of its half height below the middle to the rest above it.
static inline void RandomInBox(Vec3* out, const Vec3* half, f32 below) {
    out->x = half->x * RandomFloat();
    if (Random() & 1) out->x = -out->x;
    out->y = half->y * RandomFloat() - below * half->y;
    out->z = half->z * RandomFloat();
    if (Random() & 1) out->z = -out->z;
}

static inline void PlacePoint(Vec3* out, const Placement* place, const Vec3* v) {
    out->x = place->mPos.x + v->x * place->mAxis.x.x + v->y * place->mAxis.y.x + v->z * place->mAxis.z.x;
    out->y = place->mPos.y + v->x * place->mAxis.x.y + v->y * place->mAxis.y.y + v->z * place->mAxis.z.y;
    out->z = place->mPos.z + v->x * place->mAxis.x.z + v->y * place->mAxis.y.z + v->z * place->mAxis.z.z;
}

static inline void VecSet(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// The game has the two functions of this file expanded in it.
#ifdef __MWERKS__
#define EXPANDS
#else
#define EXPANDS [[gnu::flatten]]
#endif

EXPANDS void ObjectBlowUp(WObject* object) {
    ModelCorners box;
    Color burn, light;
    Placement place;
    Mtx34 m;
    Vec3 from, to, half;
    s32 count, i;
    object->mTable->GetBox(object, &box);
    PlacementMatrix(&object->mPlace, &m);
    VecScaledDiff(&half, &box.mMax, &box.mMin, 0.5f);
    PlacementReset(&place);
    VecAdd(&place.mPos, &box.mMin, &half);
    PlacementTransform(&place, &m, false);

    VecScale(&to, &half, 1.2f);
    VecScale(&from, &half, 0.3f);
    BlastWaveAddFire(&place, kNoObject, kBlastSphere, &from, &to, nullptr, 0, true, 0.2f, 0.0f, 0.02f, 0.0f);

    const f32 volume = 8.0f * (half.z * (half.x * half.y)) / 1000.0f;
    count = static_cast<s32>(FClamp(10.0f * (volume / 50.0f), 2.0f, 40.0f));
    const s32 most = count * 2;
    const f32 size = FClamp(volume / 20.0f, 20.0f, 40.0f);
    const f32 sizeRandom = FClamp(volume / 20.0f, 20.0f, 30.0f);
    ExplosionAddBox(kNoObject, &place, &half, count, most, false, true, 0.1f, 0.7f, size, sizeRandom, 1.5f);

    light.r = 255;
    light.g = 100;
    light.b = 0;
    VecAddScaled(&from, &place.mPos, &place.mAxis.y, 0.5f * (half.x > half.z ? half.x : half.z));
    EffectsAddLight(lbl_8009611C, 0, &light, &from, 2.5f * (half.x > half.z ? half.x : half.z), 2.0f, 0.8f);

    burn.r = Random() & 15;
    burn.g = Random() & 15;
    burn.b = Random() & 15;
    burn.a = (Random() & 31) + 150;
    PlacementRotateAxis(&object->mPlace, kAxisY, RandomFloatUpTo(90.0f));
    const f32 halfLength = half.x * (1.0f + RandomFloatUpTo(0.4f));
    MarkAdd(kMarkExplosion, 0, &object->mPlace, &burn, nullptr, 0, half.z * (1.0f + RandomFloatUpTo(0.4f)), halfLength, 300.0f);

    count = static_cast<s32>(FClamp(volume / 1.5f, 100.0f, 500.0f));
    for (i = 0; i < count; i++) {
        Vec3 inside, at, speed, pull;
        RandomInBox(&inside, &half, 0.3f);
        PlacePoint(&at, &place, &inside);
        VecSet(&speed, 0.0f, RandomFloatRange(20.0f, 100.0f), 0.0f);
        RandomDirectionNear(&speed, &speed, 50.0f);
        VecSet(&pull, 0.0f, -RandomFloatRange(200.0f, 250.0f), 0.0f);
        RandomDirectionNear(&pull, &pull, 18.0f);
        DebrisAdd(&at, &speed, &pull, RandomUpTo(6), 6.0f, 2.0f);
    }
    for (i = 0; i < 20; i++) {
        Vec3 inside, at, speed;
        RandomInBox(&inside, &half, 0.4f);
        PlacePoint(&at, &place, &inside);
        VecSet(&speed, 0.0f, RandomFloatRange(20.0f, 40.0f), 0.0f);
        RandomDirectionNear(&speed, &speed, 70.0f);
        ChunkAdd(&at, &speed, RandomFloatRange(1.2f, 2.0f), Random() & 1, 2.0f);
    }
}
