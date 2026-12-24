#include "Game/WorldDummy.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Game/CameraView.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Debris.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/HitSparks.hpp"
#include "Game/NewObject.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/Smoke.hpp"
#include "Game/Sounds.hpp"
#include "Game/WaterEffects.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

extern const u32 lbl_7FDCE0F4[];    // the table of virtual functions

enum { kGroundLand = 3, kGroundWater = 4 };         // RayHit::mWhat
enum { kHitOnLand, kHitOnSnow, kHitOnMetal, kHitOnSparks };         // for fn_7FD50CD8, which does nothing with it

WorldDummyState gWorldDummy;
Color gSprayColor;

Color gDustColor = {255, 255, 255, 255};
Color gSprayColors[2] = {{0xCF, 0xF5, 0xFF, 0xFF}, {0xFF, 0xFF, 0xFF, 0xFF}};
Vec3 gSprayPush = {0.0f, -150.0f, 0.0f};
Color gSnowColors[4] = {
    {0xBA, 0xE8, 0xFF, 0xFF}, {0xC4, 0xEB, 0xFF, 0xFF}, {0xCE, 0xEF, 0xFF, 0xFF}, {0xEA, 0xF8, 0xFF, 0xFF}};
Vec3 gSnowPush = {0.0f, -12.0f, 0.0f};

struct NewWorldDummy : NewObject {
    TABLE(NewWorldDummy)
    u8 xe0_[4];

    NewWorldDummy() { SET_TABLE(lbl_7FDCE0F4); }
};
CHECK_SIZEOF(NewWorldDummy, sizeof(WorldDummy));

void WorldDummyDestroy(WObject* object) {
    if (object) object->mTable->Delete(object, 1);
}

WObject* WorldDummyDelete(WObject* object, s16 how) {
    if (object) {
        SetTable(object, 0x80, lbl_7FDCE0F4);
        WObjectDelete(object, 0);
        if (how > 0) WObjectFree(object);
    }
    return object;
}

void WorldDummySetHandler(void (*handler)(const HitInfo* hit)) { gWorldDummy.mHandler = handler; }

static inline WorldDummy* WorldDummyNew() {
    WorldDummy* dummy = reinterpret_cast<WorldDummy*>(new NewWorldDummy);
    return dummy;
}

static inline WorldDummy* WorldDummyMake() {
    WorldDummy* dummy = WorldDummyNew();
    WorldDummyInit(dummy);
    return dummy;
}

bool WorldDummyOpen() {
    MemClear(&gWorldDummy, sizeof(gWorldDummy));
    gObjectPriority = 15;
    WorldDummy* const dummy = WorldDummyMake();
    gWorldDummy.mId = dummy->mId;
    RaysSetGround(gWorldDummy.mId);
    gWorldDummy.mHandler = nullptr;
    return true;
}

bool WorldDummyInit(WorldDummy* dummy) {
    PlacementReset(&dummy->mPlace);
    dummy->mHitEffect = nullptr;
    switch (gGame.mMission) {
    case 1: dummy->mHitEffect = GroundHitMetal; break;
    case 10: dummy->mHitEffect = GroundHitMetal; break;
    case 3: dummy->mHitEffect = GroundHitSnow; break;
    case 4:
        switch (gGame.mMissionPart) {
        case 0: dummy->mHitEffect = GroundHitSparks; break;
        case 1: dummy->mHitEffect = GroundHitLand; break;
        }
        break;
    case 0:
    case 6:
    case 7:
    case 17: dummy->mHitEffect = GroundHitLand; break;
    case 2:
    case 5:
    case 8:
    case 9:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    default: dummy->mHitEffect = GroundHitSparks; break;
    }
    return true;
}

s32 WorldDummyDamage(WorldDummy* dummy, HitInfo* hit) {
    if (dummy->mHitEffect && hit && hit->mWhere) dummy->mHitEffect(hit, gObjectCamera, &dummy->mPlace);
    if (gWorldDummy.mHandler) gWorldDummy.mHandler(hit);
    return -1;
}

// Back to where the shot came from, away from what was hit, or up. Without a RayHit it stays as it is.
#define HIT_WAY(way, hit)                                                       \
    if (hit->mDirection) {                                                      \
        VecNeg(&way, static_cast<const Vec3*>(hit->mDirection));                \
    } else if (hit->mWhere) {                                                   \
        const Placement* shooter = ObjectPlace(hit->x00_);                      \
        if (shooter)                                                            \
            VecNeg(&way, &shooter->mAxis.z);                                    \
        else if (hit->mWhere)                                                   \
            way = hit->mWhere->mNormal;                                         \
        else                                                                    \
            way = gGame.x1d4_.mAxis.y;                                          \
    }

Placement* GroundHitPlace(Placement* out, const HitInfo* hit, const Camera*, const Placement* from) {
    Vec3 way;
    HIT_WAY(way, hit)
    PlacementAlong(out, &way, from);
    out->mPos = hit->mWhere->mSpot;
    return out;
}

void GroundHitDust(const HitInfo* hit) {
    Vec3 way;
    if (hit->mDirection) {
        fn_7FC8F658(&way, &hit->mWhere->x30_, static_cast<const Vec3*>(hit->mDirection));
        way.y += 0.5f;
        fn_7FC90D50(&way);
    } else {
        way = gGame.x1d4_.mAxis.y;
    }
    const f32 speed = RandomFloatRange(6.0f, 12.0f);
    VecScale(&way, &way, speed);
    const f32 from = RandomFloatRange(1.0f, 3.0f);
    const f32 more = RandomFloatUpTo(1.5f);
    const f32 frame = RandomFloatUpTo(2.0f);
    const f32 life = RandomFloatRange(0.4f, 1.0f);
    const f32 rate = RandomFloatRange(24.0f, 36.0f);
    const s32 fade = RandomRange(4, 20);
    gDustColor.a = RandomRange(160, 220);
    SmokeAddColored(&hit->mWhere->mSpot, &way, nullptr, fade, &gDustColor, from, from + more, frame, life, rate, 0.0f);
}

bool GroundSprayMake(NewParticle* particle, f32 dt) {
    ColorBlend(&gSprayColor, &gSprayColors[0], &gSprayColors[1], RandomFloat());
    const f32 frame = RandomFloatUpTo(2.0f);
    const f32 rate = RandomFloatRange(24.0f, 36.0f);
    const s32 fade = RandomRange(4, 20);
    gSprayColor.a = RandomRange(160, 220);
    SmokeAddColored(&particle->mPos, &particle->mDir, &gSprayPush, fade, &gSprayColor, particle->mSize, particle->mSize2,
                    frame, particle->mLife, rate, dt);
    return false;
}

void GroundHitSpray(const HitInfo* hit, const Camera* camera, const Placement*) {
    if (!hit->mDirection) return;
    const f32 part = 1.0f + VecDot(static_cast<const Vec3*>(hit->mDirection), &hit->mWhere->x30_);
    if (part < 0.1f) return;
    const RayHit* const where = hit->mWhere;
    Vec3 away;
    VecSub(&away, &where->mSpot, &camera->mPlace.mPos);
    if (VecDot(&away, &camera->mPlace.mAxis.z) < 0.0f) return;
    if (VecLengthSq(&away) > 640000.0f) return;
    gObjectPriority = 0;
    ParticleEmitter* const emitter = EmitterNew();
    EmitterSetPos(emitter, &hit->mWhere->mSpot);
    Placement place;
    place.mAxis.y = hit->mWhere->x30_;
    fn_7FC8F7C4(&place.mAxis.z, &hit->mWhere->x30_, static_cast<const Vec3*>(hit->mDirection));
    PlacementSquareAround(&place, kAxisY);
    EmitterSetAxes(emitter, &place, 0.3f);
    VecScale(&emitter->mPlace.x30_, &emitter->mPlace.mAxis.z, 100.0f * part);
    EmitterSetRing(emitter, 0.0f, 0.3f);
    EmitterSetAngles(emitter, 18.0f, 30.0f, -8.0f, 8.0f);
    EmitterSetBothWays(emitter, false);
    EmitterSetLife(emitter, 0.6f, 0.8f);
    EmitterSetRate(emitter, 600, -1, 9600.0f, 10.0f, 0.0f, 0.0f);
    EmitterSetSizes(emitter, 0.35f, 0.3f, 0.4f, 0.4f);
    EmitterSetSpeed(emitter, 120.0f, 90.0f);
    EmitterSetMaker(emitter, GroundSprayMake);
}

void GroundHitSparks(const HitInfo* hit, const Camera*, const Placement* from) {
    fn_7FD50CD8(hit, kHitOnSparks);
    if (hit && hit->mWhere) {
        Placement place;
        Vec3 way;
        HIT_WAY(way, hit)
        PlacementAlong(&place, &way, from);
        PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
        PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
        place.mPos = hit->mWhere->mSpot;
        HitSparksStart(&place, kNoObject, 0.1f, 2.0f, 25.0f, 0.2f, 40.0f);
        ExplosionAdd(&hit->mWhere->mSpot, true, true, 1.0f, 0.0f, 8.0f);
        fn_7FD50AFC(hit);
    }
}

inline void GroundHitMetal(const HitInfo* hit, const Camera* camera, const Placement* from) {
    fn_7FD50CD8(hit, kHitOnMetal);
    Placement place;
    GroundHitPlace(&place, hit, camera, from);
    PlacementRotateAxis(&place, kAxisX, RandomFloatRange(-5.0f, 5.0f));
    PlacementRotateAxis(&place, kAxisZ, RandomFloatRange(-5.0f, 5.0f));
    HitSparksStart(&place, kNoObject, 0.1f, 10.0f, 25.0f, 0.3f, 40.0f);
    ExplosionAdd(&hit->mWhere->mSpot, true, true, 1.0f, 0.0f, 8.0f);
    fn_7FD50AFC(hit);
}

bool GroundSnowMake(NewParticle* particle, f32 dt) {
    Color* const color = &gSnowColors[RandomUpTo(3)];
    const f32 frame = RandomFloatUpTo(2.0f);
    const f32 rate = RandomFloatRange(24.0f, 36.0f);
    const s32 fade = RandomRange(4, 20);
    color->a = RandomRange(160, 220);
    SmokeAddColored(&particle->mPos, &particle->mDir, &gSnowPush, fade, color, particle->mSize, particle->mSize2, frame,
                    particle->mLife, rate, dt);
    return false;
}

// Not more than one each 0.15 seconds, unless it must be
static inline bool SnowMark(const HitInfo* hit, bool always, u8 alpha) {
    bool mark = gGame.mTime > gWorldDummy.mLastMark + 0.15f;
    if (always) mark = true;
    if (mark) {
        Placement place;
        Color color = {200, 200, 200, 160};
        color.a = alpha;
        gWorldDummy.mLastMark = gGame.mTime;
        PlacementOnHit(&place, hit, true);
        const f32 width = 1.5f + 0.1f * RandomUpTo(25);
        const f32 length = 1.5f + 0.1f * RandomUpTo(25);
        MarkAdd(kMarkBurn, kMarkFades, &place, &color, nullptr, 0, width, length, 30.0f);
        return true;
    }
    return false;
}

void GroundHitSnow(const HitInfo* hit, const Camera* camera, const Placement*) {
    fn_7FD50CD8(hit, kHitOnSnow);
    Vec3 away;
    VecSub(&away, &hit->mWhere->mSpot, &camera->mPlace.mPos);
    if (VecDot(&away, &camera->mPlace.mAxis.z) < 0.0f) return;
    if (VecLengthSq(&away) > 250000.0f) return;
    if (!hit->mDirection) return;
    SnowMark(hit, gCraftManager.GetCraft()->GetId() == hit->mShooter, RandomRange(170, 220));
    const f32 part = 1.0f + VecDot(static_cast<const Vec3*>(hit->mDirection), &hit->mWhere->x30_);
    if (part < 0.1f) return;
    gObjectPriority = 0;
    ParticleEmitter* const emitter = EmitterNew();
    EmitterSetPos(emitter, &hit->mWhere->mSpot);
    Placement place;
    place.mAxis.y = hit->mWhere->x30_;
    fn_7FC8F7C4(&place.mAxis.z, &hit->mWhere->x30_, static_cast<const Vec3*>(hit->mDirection));
    PlacementSquareAround(&place, kAxisY);
    EmitterSetAxes(emitter, &place, 0.3f);
    VecScale(&emitter->mPlace.x30_, &emitter->mPlace.mAxis.z, 100.0f * part);
    EmitterSetPoint(emitter);
    EmitterSetAngles(emitter, 20.0f, 25.0f, -10.0f, 10.0f);
    EmitterSetBothWays(emitter, false);
    EmitterSetLife(emitter, 0.3f, 0.3f);
    EmitterSetRate(emitter, 80, -1, 600.0f, 10.0f, 0.0f, 0.0f);
    EmitterSetSizes(emitter, 0.15f, 0.1f, 0.2f, 0.2f);
    EmitterSetSpeed(emitter, 8.0f, 9.0f);
    EmitterSetMaker(emitter, GroundSnowMake);
}

static inline bool LandMark(const HitInfo* hit, bool always, u8 alpha) {
    bool mark = gGame.mTime > gWorldDummy.mLastMark + 0.15f;
    if (always) mark = true;
    if (mark) {
        Placement place;
        Color color = {200, 200, 200, 160};
        color.a = alpha;
        gWorldDummy.mLastMark = gGame.mTime;
        PlacementOnHit(&place, hit, true);
        const f32 width = 1.0f + 0.1f * RandomUpTo(15);
        const f32 length = 1.0f + 0.1f * RandomUpTo(15);
        MarkAdd(kMarkBurn, kMarkFades, &place, &color, nullptr, 0, width, length, 30.0f);
        return true;
    }
    return false;
}

static inline void LandFire(const HitInfo* hit) {
    NewParticle fire;
    const RayHit* const where = hit->mWhere;
    VecAddScaled(&fire.mPos, &where->mSpot, &where->x30_, 0.5f);
    fire.mDir.x = 0.0f;
    fire.mDir.y = 0.0f;
    fire.mDir.z = 0.0f;
    fire.mSize = 1.2f + 0.15f * RandomUpTo(10);
    fire.mLife = 0.8f + RandomFloatUpTo(0.4f);
    FireAddPuff(&fire, 0.0f);
    Color color = {255, 190, 30, 255};
    const RayHit* const over = hit->mWhere;
    VecAddScaled(&fire.mPos, &over->mSpot, &over->x30_, 5.0f);
    EffectsAddLight(lbl_8009611C, 0, &color, &fire.mPos, 10.0f, 0.5f, 0.2f);
}

// Each two seconds, and from slopes only
static inline void LandChunk(const HitInfo* hit) {
    if (gGame.mTime > gWorldDummy.mLastChunk + 2.0f) {
        gWorldDummy.mLastChunk = gGame.mTime;
        const RayHit* const where = hit->mWhere;
        if (VecDot(&where->x30_, &gGame.x1d4_.mAxis.y) > 0.984f) return;
        Vec3 pos;
        VecAddScaled(&pos, &where->mSpot, &where->x30_, 0.5f);
        Vec3 speed;
        VecScale(&speed, &hit->mWhere->x30_, 20.0f + RandomUpTo(40));
        RandomDirectionNear(&speed, &speed, 20.0f);
        const f32 seconds = RandomUpTo(10);        // not used in the game either
        ChunkAdd(&hit->mWhere->mSpot, &speed, 2.0f, gGame.mFrame & 1, 10.0f);
    }
}

static inline void WaterSplash(const HitInfo* hit) {
    Placement place;
    Color color = {255, 255, 255, 180};
    PlacementReset(&place);
    place.mPos = hit->mWhere->mSpot;
    Vec3 from;
    Vec3 to;
    from.x = 0.4f, from.y = 2.0f, from.z = 0.4f;
    to.x = 5.0f, to.y = 40.0f, to.z = 5.0f;
    color.a = RandomRange(140, 220);
    const f32 size = RandomFloatRange(0.2f, 1.4f);
    VecScale(&to, &to, size);
    const f32 seconds = RandomFloatRange(0.5f, 0.9f);
    WaterSplashAdd(&place, kNoObject, &from, &to, &color, seconds, 0.1f * seconds, 0.5f * seconds, 0.0f);
}

static inline void WaterRipple(const HitInfo* hit) {
    Placement place;
    Color color = {255, 255, 255, 255};
    PlacementReset(&place);
    const RayHit* const where = hit->mWhere;
    VecAddScaled(&place.mPos, &where->mSpot, &where->x30_, 0.4f);
    Vec3 from;
    Vec3 to;
    from.x = 0.4f, from.y = 0.1f, from.z = 0.4f;
    const f32 width = RandomFloatRange(2.0f, 6.0f);
    to.x = width, to.y = 0.1f, to.z = width;
    const f32 seconds = RandomFloatRange(0.8f, 1.8f);
    color.a = RandomRange(100, 140);
    WaterRippleAdd(&place, kNoObject, &from, &to, &color, seconds, 0.0f, 0.5f * seconds, 0.0f);
}

static inline bool IsNear(const HitInfo* hit, const Camera* camera) {
    Vec3 away;
    VecSub(&away, &hit->mWhere->mSpot, &camera->mPlace.mPos);
    if (VecDot(&away, &camera->mPlace.mAxis.z) < 0.0f) return false;
    if (VecLengthSq(&away) > 2250000.0f) return false;
    return true;
}

void GroundHitLand(const HitInfo* hit, const Camera* camera, const Placement* from) {
    fn_7FD50CD8(hit, kHitOnLand);
    if (!IsNear(hit, camera)) return;
    switch (hit->mWhere->mWhat) {
    case kGroundLand: {
        const bool marked = LandMark(hit, false, 255);
        const s32 chance = RandomUpTo(1000);
        if (chance < 200)
            GroundHitDust(hit);
        else
            LandFire(hit);
        if (chance < 300) {
            if (!marked) LandMark(hit, true, 255);
            LandChunk(hit);
        }
        break;
    }
    case kGroundWater:
        WaterSplash(hit);
        WaterRipple(hit);
        GroundHitSpray(hit, camera, from);
        break;
    default: GroundHitMetal(hit, camera, from); break;
    }
}
