#include "Game/BlobParticles.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Game/Craft.hpp"
#include "Game/CraftSend.hpp"
#include "Game/HudSpriteInit.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

enum { kNumSparks = 0x800, kNumPuffs = 400 };

struct SparkColors {
    GXColor mKeys[5];       // through its life
};
extern const SparkColors kSparkColors[2] = {
    {{{0xFF, 0xFF, 0xFF, 0xFF}, {0x00, 0x00, 0xFF, 0xC8}, {0xFF, 0xFF, 0x00, 0x80}, {0xFF, 0x00, 0x00, 0x40}, {0, 0, 0, 0}}},
    {{{0xFF, 0xFF, 0xFF, 0xFF}, {0xFF, 0xFF, 0x00, 0xC8}, {0x00, 0xFF, 0xFF, 0x80}, {0x00, 0x00, 0xFF, 0x40}, {0, 0, 0, 0}}}};

GXTexObj gBlobTexture;
BlobSparks gSparks;

static inline void DrawBegin(const Camera* camera, GXTexObj* texture) {
    fn_7FD33BDC(lbl_80096200);
    fn_80035284(texture, 0);
    fn_8003777C(&camera->mWorld, 0);
    fn_8003785C(0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(11, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 11, 1, 5, 0);
    fn_80032340(0, 13, 1, 0, 0);
    fn_800347C8(4, 0, 0, 1, 0, 2, 2);
    fn_8003477C(1);
    fn_80036F74(1, 4, 1, 0);
    fn_800370F8(1, 3, 0);
    fn_800333A4(0);
    fn_80036468(0, 15, 8, 10, 15);
    fn_8003656C(0, 0, 0, 0, 1, 0);
    fn_800364E8(0, 7, 4, 5, 7);
    fn_8003662C(0, 0, 0, 0, 1, 0);
    fn_800327D4(0, 1, 4, 0x3C, 0, 0x7D);
    fn_80036AEC(0, 0, 0, 4);
    fn_80033340(0, 0, 1);
    fn_80032AA4(1);
    fn_80036C8C(1);
}

void BlobSparksDrawBegin(const Camera* camera, GXTexObj* texture) { DrawBegin(camera, texture); }

void BlobSparkDraw(const BlobSpark* spark, const Camera* camera) {
    const f32 at = 4.0f * (1.0f - spark->mLeft * spark->mRate);
    const f32 part = fn_7FC8E90C(at, 1.0f);
    const GXColor* key = &kSparkColors[spark->mKind].mKeys[fn_7FC8F94C(at)];
    GXColor color;
    Vec3 seen;
    color.r = key[0].r + s32(part * (key[1].r - key[0].r));
    color.g = key[0].g + s32(part * (key[1].g - key[0].g));
    color.b = key[0].b + s32(part * (key[1].b - key[0].b));
    color.a = key[0].a + s32(part * (key[1].a - key[0].a));
    fn_7FC8F9F0(&seen, &camera->mWorld, &spark->mPos);
    fn_800332EC(FClamp(614.4f * (-camera->xa4_.m[1][1] / seen.z), 6.0f, 252.0f), 5);
    fn_80037BB4(0);
    fn_80033130(0xB8, 0, 1);
    GXPosition3f32(spark->mPos.x, spark->mPos.y, spark->mPos.z);
    GXColor4u8(color.r, color.g, color.b, color.a);
    GXTexCoord2u8(0, 0);
}

static inline void SparkUpdate(u16 index, f32 dt) {
    BlobSpark* spark = &gSparks.mSparks[index];
    if ((spark->mLeft -= dt) <= 0.0f) {
        IndexListGive(gSparks.mUsed, index);
    } else {
        BlobMove(&spark->mPos, &spark->mPos, &spark->mVelocity, dt);
    }
}

static inline void SparkInit(BlobSpark* spark, const NewParticle* particle) {
    spark->mPos = particle->mPos;
    spark->mVelocity = particle->mDir;
    spark->mLeft = particle->mLife;
    spark->mKind = particle->mData[0];
    spark->mRate = 1.0f / spark->mLeft;
    VecNeg(&spark->x18_, &spark->mVelocity);
    const f32 speed = fn_7FC90A9C(&spark->mVelocity);
    f32 along = fn_7FC35CE4(&particle->mEmitter->mPlace.mAxis.y, &spark->mVelocity);
    along *= speed;
    BlobMove(&spark->x18_, &spark->x18_, &particle->mEmitter->mPlace.mAxis.y, spark->mRate * along);
}

bool BlobSparkMake(NewParticle* particle, f32 dt) {
    const u16 index = IndexListTake(gSparks.mUsed);
    if (index != IndexList::kNone) {
        SparkInit(&gSparks.mSparks[index], particle);
        if (dt > 0.0f) SparkUpdate(index, dt);
    }
    return false;
}

void BlobMove(Vec3* out, const Vec3* pos, const Vec3* velocity, f32 dt) { VecAddScaled(out, pos, velocity, dt); }

bool BlobSparksOpen() {
    if ((gSparks.mSparks = static_cast<BlobSpark*>(HeapAlloc(kNumSparks * sizeof(BlobSpark), 0))) == nullptr) return false;
    if ((gSparks.mUsed = IndexListNew(kNumSparks)) == nullptr) return false;
    gSparks.mImage = static_cast<ImageHeader*>(fn_7FD5A8A4("part/blbPart", nullptr));
    fn_80034C34(&gBlobTexture, gSparks.mImage + 1, gSparks.mImage->mWidth, gSparks.mImage->mHeight, 3, 0, 0, 0);
    return true;
}

void BlobSparksClose() {
    fn_7FD34584(lbl_80096200, &gBlobTexture);
    HeapFree(gSparks.mSparks);
    gSparks.mSparks = nullptr;
    IndexListDelete(gSparks.mUsed);
    gSparks.mUsed = nullptr;
    gSparks.mImage = nullptr;
}

void BlobSparksDraw(const Camera* camera) {
    BlobSparksDrawBegin(camera, &gBlobTexture);
    u16 i;
    IndexList* const& used = gSparks.mUsed;
    for (i = IndexListFirst(used); i != IndexList::kNone; i = IndexListNext(used, i)) {
        BlobSparkDraw(&gSparks.mSparks[i], camera);
    }
}

static inline void UpdateAll(f32 dt) {
    u16 i, next;
    i = IndexListFirst(gSparks.mUsed);
    if (i != IndexList::kNone) {
        do {
            next = IndexListNext(gSparks.mUsed, i);
            SparkUpdate(i, dt);
            i = next;
        } while (i != IndexList::kNone);
    }
}

void BlobSparksUpdate(f32 dt) { UpdateAll(dt); }

void BlobSparksClear() {}

ObjectId BlobSparksEmit(const Placement* place, ObjectId owner, u8 kind, f32 seconds, f32 amount, f32 spread) {
    const f32 rate = 5000.0f * amount;
    f32 life = 0.07f;
    f32 speed = 50.0f;
    ParticleEmitter* emitter;
    const s32 count = fn_7FC8F94C(rate * seconds);
    gObjectPriority = 0;
    emitter = EmitterNew();
    EmitterSetMaker(emitter, BlobSparkMake);
    EmitterSetPos(emitter, &place->mPos);
    EmitterSetAxes(emitter, place, 0.0f);
    EmitterSetPoint(emitter);
    EmitterSetRate(emitter, count, -1, rate, 0.05f * rate, 2500.0f, 0.0f);
    EmitterSetAngles(emitter, 0.0f, spread, 0.0f, spread);
    EmitterSetSpeed(emitter, 0.75f * speed, 0.25f * speed);
    EmitterSetLife(emitter, 0.9f * life, 0.1f * life);
    EmitterAttach(emitter, owner, place, true);
    emitter->mData[0] = kind;
    return emitter->mId;
}

struct PuffColors {
    GXColor mFrom;
    GXColor mTo;
};
extern const PuffColors kPuffColors[4] = {{{0xFE, 0xD2, 0x7D, 0xC8}, {0xFF, 0xDB, 0x61, 0x00}},
                                          {{0xE6, 0xC9, 0x69, 0xC8}, {0x4C, 0x1C, 0x00, 0x00}},
                                          {{0xFF, 0xEF, 0xFA, 0xC8}, {0xFB, 0x42, 0x83, 0x00}},
                                          {{0xC8, 0xC8, 0xFF, 0xC8}, {0xC8, 0xC8, 0xFF, 0x00}}};

BlobPuffs gPuffs;

bool BlobPuffsOpen() {
    MemClear(&gPuffs, sizeof(gPuffs));
    gPuffs.mUsed = IndexListNew(kNumPuffs);
    gPuffs.mPuffs = static_cast<BlobPuff*>(HeapAlloc(kNumPuffs * sizeof(BlobPuff), 0));
    return true;
}

void BlobPuffsClose() {
    HeapFree(gPuffs.mPuffs);
    IndexListDelete(gPuffs.mUsed);
}

void BlobPuffsDrawBegin(const Camera* camera) { DrawBegin(camera, &gBlobTexture); }

static inline u8 Mix(u8 a, u8 b, f32 part) { return a + part * (f32(b) - f32(a)); }
static inline void PuffDraw(const BlobPuff* puff) {
    const GXColor* from = &kPuffColors[puff->mKind].mFrom;
    const GXColor* to = from + 1;
    const f32 part = puff->mAge / puff->mLife;
    const u8 r = Mix(from->r, to->r, part);
    const u8 g = Mix(from->g, to->g, part);
    const u8 b = Mix(from->b, to->b, part);
    const u8 a = Mix(from->a, to->a, part);
    fn_800332EC(puff->mSize, 5);
    fn_80037BB4(0);
    fn_80033130(0xB8, 0, 1);
    GXPosition3f32(puff->mPos.x, puff->mPos.y, puff->mPos.z);
    GXColor4u8(r, g, b, a);
    GXTexCoord2u8(0, 0);
}

void BlobPuffsDraw(const Camera* camera) {
    BlobPuffsDrawBegin(camera);
    for (u16 i = IndexListFirst(gPuffs.mUsed); i != IndexList::kNone; i = IndexListNext(gPuffs.mUsed, i)) {
        PuffDraw(&gPuffs.mPuffs[i]);
    }
}

static inline void PuffUpdate(BlobPuff* puff, u16 index, f32 dt) {
    if ((puff->mAge += dt) > puff->mLife) {
        IndexListGive(gPuffs.mUsed, index);
    } else {
        VecAddScaled(&puff->mPos, &puff->mPos, &puff->mVelocity, dt);
    }
}

void BlobPuffsUpdate(f32 dt) {
    u16 i, next;
    i = IndexListFirst(gPuffs.mUsed);
    if (i != IndexList::kNone) {
        do {
            next = IndexListNext(gPuffs.mUsed, i);
            PuffUpdate(&gPuffs.mPuffs[i], i, dt);
            i = next;
        } while (i != IndexList::kNone);
    }
}

void BlobPuffsClear() {
    u16 i, next;
    i = IndexListFirst(gPuffs.mUsed);
    if (i != IndexList::kNone) {
        do {
            next = IndexListNext(gPuffs.mUsed, i);
            IndexListGive(gPuffs.mUsed, i);
            i = next;
        } while (i != IndexList::kNone);
    }
}

bool BlobPuffMake(NewParticle* particle, f32 dt) {
    const u16 index = IndexListTake(gPuffs.mUsed);
    if (index != IndexList::kNone) {
        BlobPuff* puff = &gPuffs.mPuffs[index];
        puff->mPos = particle->mPos;
        puff->mVelocity = particle->mDir;
        puff->mAge = 0.0f;
        puff->mLife = particle->mLife;
        puff->mKind = particle->mData[0] >> 16;
        puff->mSize = particle->mData[0];
        if (dt > 0.0f) PuffUpdate(puff, index, dt);
    }
    return false;
}

s32 BlobPuffsEmit(u32 kind, u32 numBones, const u32* bones, ObjectId object, u32 model, const Camera* camera, u16 amount,
                  f32, f32 depth, f32 width) {
    const WObject* owner = ObjectById(object);
    if (!owner) return -1;
    if (!owner->mModel) return -1;
    Placement from;
    Vec3 way;
    VecSub(&way, &owner->mPlace.mPos, &camera->mPlace.mPos);
    const f32 far = fn_7FC90A9C(&way) / 90.0f;
    if (0.0f == far) return -1;
    u32 i;
    f32 size = 4.0f * (6.0f * (1.0f / far));
    size = FClamp(size, 6.0f, 36.0f);
    const u32 count = amount / numBones;
    const u32 data = kind << 16 | u8(size);
    for (i = 0; i < numBones; i++) {
        ModelBonePlace(&from, model, &owner->mPlace, bones[i]);
        gObjectPriority = 0;
        ParticleEmitter* emitter = EmitterNew();
        EmitterSetMaker(emitter, BlobPuffMake);
        Placement place = from;
        PlacementAim(&place, &from.mAxis.z, kAxisY);
        EmitterSetFlags(emitter, kEmitNoSize, 0);
        EmitterAttach(emitter, object, &place, true);
        emitter->mData[0] = data;
        EmitterSetAxes(emitter, &place, 0.0f);
        EmitterSetBox(emitter, width, depth);
        EmitterSetRate(emitter, count, -1, 500.0f, 0.0f, 700.0f, 0.0f);
        EmitterSetAngles(emitter, 0.0f, 0.0f, 0.0f, 0.0f);
        EmitterSetSpeed(emitter, 5.0f, 2.0f);
        EmitterSetLife(emitter, 0.1f * far, 0.07f * far);
    }
    return -1;
}

s32 CraftPuffs(Craft* craft, const Camera* camera, u32 numBones, const u32* bones, bool kind, u16 amount, f32 f1, f32 width,
               f32 depth, f32) {
    const ObjectId id = craft->mId;
    BlobPuffsEmit(kind, numBones, bones, id, craft->mModel, camera, amount, f1, depth, width);
    return -1;
}
