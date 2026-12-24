#include "Game/Debris.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Renderer.hpp"
#include "Game/CameraView.hpp"
#include "Game/Effects.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/Packages.hpp"
#include "Game/Sounds.hpp"
#include "Game/WaterEffects.hpp"
#include "Game/Weapons.hpp"
#include "Sdk/Printf.hpp"
#include "Sdk/String.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

extern const Vec3 kDebrisGravity = {0.0f, -300.0f, 0.0f};
extern const Vec3 kChunkGravity = {0.0f, -100.0f, 0.0f};

Debris gDebris;

static inline const Vec3* WorldUp() { return &gGame.x1d4_.mAxis.y; }

static inline void ResetAxes(Placement* place) {
    place->mAxes[0][0] = 1.0f;
    place->mAxes[0][1] = 0.0f;
    place->mAxes[0][2] = 0.0f;
    place->mAxes[1][0] = 0.0f;
    place->mAxes[1][1] = 1.0f;
    place->mAxes[1][2] = 0.0f;
    place->mAxes[2][0] = 0.0f;
    place->mAxes[2][1] = 0.0f;
    place->mAxes[2][2] = 1.0f;
}

void DebrisOpen(s32 maxPieces, s32 maxShrapnel, s32 maxChunks) {
    static const char* sFolder = "_miscDebris";
    char name[256];
    MemClear(&gDebris, sizeof(gDebris));
    for (s32 i = 0; i < Debris::kNumModels; i++) {
        fn_80051498(name, "%s/mdeb%02d_su", sFolder, i);
        gDebris.mFiles[i].mSkeleton = reinterpret_cast<ModelSkeleton*>(fn_7FD5A8A4(name, nullptr));
        fn_80051498(name, "%s/mdeb%02d_ge", sFolder, i);
        gDebris.mFiles[i].mGeometry = reinterpret_cast<ModelGeometry*>(fn_7FD5A8A4(name, nullptr));
        fn_80051498(name, "%s/mdeb%02d_si", sFolder, i);
        gDebris.mFiles[i].mTextures = reinterpret_cast<ModelTextures*>(fn_7FD5A8A4(name, nullptr));
        gDebris.mFiles[i].mCollision = nullptr;
        gDebris.mModels[i] = StaticModelNew(name, gDebris.mFiles[i].mSkeleton, gDebris.mFiles[i].mGeometry,
                                            gDebris.mFiles[i].mTextures, nullptr, 0);
    }
    if (maxPieces != 0) {
        gDebris.mPieces = static_cast<DebrisPiece*>(HeapAlloc(maxPieces * sizeof(DebrisPiece), 0x20000));
        gDebris.mPiecesUsed = IndexListNew(maxPieces);
    }
    if (maxShrapnel != 0) {
        gDebris.mShrapnel = static_cast<Shrapnel*>(HeapAlloc(maxShrapnel * sizeof(Shrapnel), 0x20000));
        gDebris.mShrapnelUsed = IndexListNew(maxShrapnel);
    }
    if (maxChunks != 0) {
        gDebris.mChunks = static_cast<DebrisChunk*>(HeapAlloc(maxChunks * sizeof(DebrisChunk), 0x20000));
        gDebris.mChunksUsed = IndexListNew(maxChunks);
        ModelFiles files;
        files.mSkeleton = gDebris.mFiles[2].mSkeleton;
        files.mGeometry = gDebris.mFiles[2].mGeometry;
        files.mTextures = gDebris.mFiles[2].mTextures;
        files.mCollision = gDebris.mFiles[2].mCollision;
        opkgDuplicateStaticPackage("_jdb2", &files);
        files.mSkeleton = gDebris.mFiles[3].mSkeleton;
        files.mGeometry = gDebris.mFiles[3].mGeometry;
        files.mTextures = gDebris.mFiles[3].mTextures;
        files.mCollision = gDebris.mFiles[3].mCollision;
        opkgDuplicateStaticPackage("_jdb3", &files);
        fn_80053114(gDebris.mChunkPackage, "_jdb2");
    }
}

void DebrisClose() {
    DebrisClear();
    if (gDebris.mChunks) {
        PackageDrop("_jdb2");
        PackageDrop("_jdb3");
    }
    for (s32 i = 0; i < Debris::kNumModels; i++) {
        if (gDebris.mModels[i]) StaticModelDelete(gDebris.mModels[i]);
    }
    IndexListDelete(gDebris.mPiecesUsed);
    IndexListDelete(gDebris.mShrapnelUsed);
    IndexListDelete(gDebris.mChunksUsed);
    HeapFree(gDebris.mPieces);
    HeapFree(gDebris.mShrapnel);
    HeapFree(gDebris.mChunks);
    MemClear(&gDebris, sizeof(gDebris));
}

void ShrapnelUpdate(Shrapnel* piece, u16 index, f32 dt) {
    if ((piece->mLeft -= dt) <= 0.0f || piece->mPlace.mPos.y < -10.0f) {
        IndexListGive(gDebris.mShrapnelUsed, index);
        return;
    }
    VecAddScaled(&piece->mPlace.mPos, &piece->mPlace.mPos, &piece->mPlace.x30_, dt);
    VecAddScaled(&piece->mPlace.x30_, &piece->mPlace.x30_, &kDebrisGravity, dt);
    if (piece->mPlace.x30_.y < 0.0f && piece->mPlace.mPos.y < 20.0f) {
        Vec3 way;
        RayHit hit;
        const f32 length = fn_7FC90DE4(&way, &piece->mPlace.x30_);
        if (fn_7FCACFA4(&piece->mPlace.mPos, &way, 0xC, &hit, nullptr, 0, nullptr, 0, length, 0.0f)) {
            NewParticle puff;
            puff.mPos = hit.mSpot;
            puff.mDir.x = 0.0f;
            puff.mDir.y = 0.0f;
            puff.mDir.z = 0.0f;
            puff.mSize = 2.0f * piece->mPlace.mScale;
            puff.mLife = 0.8f + RandomFloatUpTo(0.4f);
            FireAddPuff(&puff, 0.0f);
            Color color = {0xFF, 0xBE, 0x1E, 0xFF};
            EffectsAddLight(lbl_8009611C, 0, &color, &hit.mSpot, 3.0f * piece->mPlace.mScale, 0.2f, 0.2f);
            if ((Random() & 0xFFF) < 0x400) fn_7FD51370(0x136, &piece->mPlace.mPos, 0);
            if (!(gGame.mFrame & 7)) {
                HitInfo info;
                HitClear(&info);
                info.mWhere = &hit;
                info.mDirection = &way;
                HitObjectId(&info, hit.mObject);
            }
            IndexListGive(gDebris.mShrapnelUsed, index);
            return;
        }
    }
    PlacementRotateAround(&piece->mPlace, &piece->mAxis, piece->mPlace.x3c_);
}

static const u32 kChunkIgnores[1] = {9};

static inline f32 MarkSize() { return RandomFloatRange(0.5f, 1.2f); }

void ChunkUpdate(DebrisChunk* chunk, u16 index, f32 dt) {
    if ((chunk->mLeft -= dt) <= 0.0f) {
        ModelDelete(chunk->mModel);
        IndexListGive(gDebris.mChunksUsed, index);
        return;
    }
    Vec3 way;
    f32 length = fn_7FC90DE4(&way, &chunk->mPlace.x30_);
    if (length > 0.1f) {
        RayHit hit;
        length *= dt;
        s32 what = chunk->mInWater ? 6 : 14;
        if (fn_7FCACFA4(&chunk->mPlace.mPos, &way, what, &hit, kChunkIgnores, 1, nullptr, 0, length, 0.0f)) {
            if (hit.mWhat != 4) {
                VecAddScaled(&chunk->mPlace.mPos, &hit.mSpot, &hit.mNormal, 0.1f);
                fn_7FC8F658(&chunk->mPlace.x30_, &hit.mNormal, &chunk->mPlace.x30_);
                if (!chunk->mInWater) {
                    Placement place;
                    place.mPos = hit.mSpot;
                    place.mAxis.y = hit.mNormal;
                    fn_7FC90E7C(&place.mAxis.z, &place.mAxis.y);
                    fn_7FC8FC40(&place.mAxis.x, &place.mAxis.y, &place.mAxis.z);
                    Color color;
                    color.r = RandomRange(160, 200);
                    color.g = color.b = color.r;
                    color.a = 0xFF;
                    MarkAdd(kMarkFoot, kMarkFades, &place, &color, nullptr, 0, MarkSize(),
                            RandomFloatRange(0.5f, 1.2f), 2.0f);
                    VecScale(&chunk->mPlace.x30_, &chunk->mPlace.x30_, 0.8f);
                    RandomDirectionNear(&chunk->mPlace.x30_, &chunk->mPlace.x30_, 5.0f);
                    VecAddScaled(&chunk->mPlace.mPos, &chunk->mPlace.mPos, &chunk->mPlace.x30_, (1.0f - hit.mPart) * dt);
                    VecAddScaled(&chunk->mPlace.x30_, &chunk->mPlace.x30_, &kChunkGravity, dt);
                } else {
                    VecScale(&chunk->mPlace.x30_, &chunk->mPlace.x30_, 0.5f);
                    RandomDirectionNear(&chunk->mPlace.x30_, &chunk->mPlace.x30_, 1.0f);
                    VecAddScaled(&chunk->mPlace.mPos, &chunk->mPlace.mPos, &chunk->mPlace.x30_, (1.0f - hit.mPart) * dt);
                    VecAddScaled(&chunk->mPlace.x30_, &chunk->mPlace.x30_, &kChunkGravity, 0.1f * dt);
                }
                fn_7FC8FC40(&chunk->mAxis, WorldUp(), &way);
                if (fn_7FC90D50(&chunk->mAxis) < 0.01f) RandomDirection(&chunk->mAxis);
                if (!chunk->mInWater) {
                    chunk->mPlace.x3c_ = RandomFloatRange(240.0f, 480.0f);
                } else {
                    chunk->mPlace.x3c_ = RandomFloatRange(40.0f, 100.0f);
                }
            } else {
                chunk->mInWater = true;
                {
                    Vec3 to, from;
                    Color color = {0xFF, 0xFF, 0xFF, 0xFF};
                    Placement place;
                    PlacementReset(&place);
                    VecAddScaled(&place.mPos, &hit.mSpot, &hit.mNormal, 0.4f);
                    from.x = 0.4f;
                    from.y = 0.1f;
                    from.z = 0.4f;
                    f32 size = RandomFloatRange(0.8f, 1.4f);
                    to.x = size;
                    to.y = 0.1f;
                    to.z = size;
                    const f32 seconds = RandomFloatRange(0.4f, 2.0f);
                    color.a = RandomRange(120, 160);
                    WaterRippleAdd(&place, kNoObject, &from, &to, &color, seconds, 0.0f, 0.5f * seconds, 0.0f);
                }
                {
                    Vec3 to, from;
                    Color color = {0xFF, 0xFF, 0xFF, 0xFF};
                    Placement place;
                    PlacementReset(&place);
                    place.mPos = hit.mSpot;
                    from.x = 0.4f;
                    from.y = 0.5f;
                    from.z = 0.4f;
                    to.x = 2.0f;
                    to.y = 14.0f;
                    to.z = 2.0f;
                    color.a = RandomRange(80, 140);
                    VecScale(&to, &to, RandomFloatRange(0.7f, 1.4f));
                    const f32 seconds = RandomFloatRange(0.3f, 0.6f);
                    WaterSplashAdd(&place, kNoObject, &from, &to, &color, seconds, 0.1f * seconds, 0.8f * seconds, 0.0f);
                }
                VecScale(&chunk->mPlace.x30_, &chunk->mPlace.x30_, 0.3f);
                chunk->mPlace.x3c_ = RandomFloatRange(40.0f, 100.0f);
                chunk->mLeft = 1.0f;
            }
        } else {
            VecAddScaled(&chunk->mPlace.x30_, &chunk->mPlace.x30_, &kChunkGravity, dt);
            VecAddScaled(&chunk->mPlace.mPos, &chunk->mPlace.mPos, &chunk->mPlace.x30_, dt);
        }
        PlacementRotateAround(&chunk->mPlace, &chunk->mAxis, chunk->mPlace.x3c_ * dt);
    }
}

static inline void PieceUpdate(DebrisPiece* piece, u16 index, f32 dt) {
    if ((piece->mLeft -= dt) <= 0.0f) {
        IndexListGive(gDebris.mPiecesUsed, index);
    } else {
        VecAddScaled(&piece->mPlace.mPos, &piece->mPlace.mPos, &piece->mPlace.x30_, dt);
        VecAddScaled(&piece->mPlace.x30_, &piece->mPlace.x30_, &piece->mAcceleration, dt);
        PlacementRotateAround(&piece->mPlace, &piece->mAxis, piece->mPlace.x3c_);
    }
}

bool DebrisMake(NewParticle* particle, f32 dt) {
    const u16 index = IndexListTake(gDebris.mPiecesUsed);
    if (index != IndexList::kNone) {
        DebrisPiece* piece = &gDebris.mPieces[index];
        piece->mPlace.mPos = particle->mPos;
        ResetAxes(&piece->mPlace);
        piece->mPlace.x30_ = particle->mDir;
        piece->mPlace.mScale = particle->mSize;
        VecZero(&piece->mAcceleration);
        RandomDirection(&piece->mAxis);
        piece->mPlace.x3c_ = 4.0f * (RandomFloatUpTo(5.0f) - 2.5f);
        piece->mLeft = particle->mLife;
        piece->mModel = RandomUpTo(6);
        if (dt > 0.0f) PieceUpdate(piece, index, dt);
    }
    return false;
}

bool ShrapnelMake(NewParticle* particle, f32 dt) {
    const u16 index = IndexListTake(gDebris.mShrapnelUsed);
    if (index != IndexList::kNone) {
        Shrapnel* piece = &gDebris.mShrapnel[index];
        piece->mPlace.mPos = particle->mPos;
        ResetAxes(&piece->mPlace);
        piece->mPlace.x30_ = particle->mDir;
        piece->mPlace.mScale = particle->mSize;
        RandomDirection(&piece->mAxis);
        piece->mPlace.x3c_ = 4.0f * (RandomFloatUpTo(5.0f) - 2.5f);
        piece->mLeft = particle->mLife;
        piece->mModel = RandomUpTo(6);
        if (dt > 0.0f) ShrapnelUpdate(piece, index, dt);
    }
    return false;
}

void DebrisClear() {
    u16 i, next;
    if (gDebris.mPieces) {
        i = IndexListFirst(gDebris.mPiecesUsed);
        if (i != IndexList::kNone) {
            do {
                next = IndexListNext(gDebris.mPiecesUsed, i);
                IndexListGive(gDebris.mPiecesUsed, i);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
    if (gDebris.mShrapnel) {
        i = IndexListFirst(gDebris.mShrapnelUsed);
        if (i != IndexList::kNone) {
            do {
                next = IndexListNext(gDebris.mShrapnelUsed, i);
                IndexListGive(gDebris.mShrapnelUsed, i);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
    if (gDebris.mChunks) {
        i = IndexListFirst(gDebris.mChunksUsed);
        if (i != IndexList::kNone) {
            do {
                DebrisChunk* chunk = &gDebris.mChunks[i];
                next = IndexListNext(gDebris.mChunksUsed, i);
                ModelDelete(chunk->mModel);
                IndexListGive(gDebris.mChunksUsed, i);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
}

void DebrisUpdate(f32 dt) {
    u16 i, next;
    if (gDebris.mPieces) {
        i = IndexListFirst(gDebris.mPiecesUsed);
        if (i != IndexList::kNone) {
            do {
                next = IndexListNext(gDebris.mPiecesUsed, i);
                PieceUpdate(&gDebris.mPieces[i], i, dt);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
    if (gDebris.mShrapnel) {
        i = IndexListFirst(gDebris.mShrapnelUsed);
        if (i != IndexList::kNone) {
            do {
                next = IndexListNext(gDebris.mShrapnelUsed, i);
                Shrapnel* const piece = &gDebris.mShrapnel[i];
                ShrapnelUpdate(piece, i, dt);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
    if (gDebris.mChunks) {
        i = IndexListFirst(gDebris.mChunksUsed);
        if (i != IndexList::kNone) {
            do {
                next = IndexListNext(gDebris.mChunksUsed, i);
                DebrisChunk* const chunk = &gDebris.mChunks[i];
                ChunkUpdate(chunk, i, dt);
                i = next;
            } while (i != IndexList::kNone);
        }
    }
}

void DebrisDrawShadows(const Camera*) {
    if (gDebris.mChunks) {
        for (u16 i = IndexListFirst(gDebris.mChunksUsed); i != IndexList::kNone; i = IndexListNext(gDebris.mChunksUsed, i)) {
            const DebrisChunk* chunk = &gDebris.mChunks[i];
            Mtx34 place;
            PlacementMatrix(&chunk->mPlace, &place);
            ModelMoved(chunk->mModel);
            ModelShadow(chunk->mModel, &place, true, chunk->mPlace.mScale);
        }
    }
}

void DebrisDraw(const Camera* camera) {
    u16 i;
    Mtx34 place;
    if (gDebris.mPieces) {
        for (i = IndexListFirst(gDebris.mPiecesUsed); i != IndexList::kNone; i = IndexListNext(gDebris.mPiecesUsed, i)) {
            const DebrisPiece* piece = &gDebris.mPieces[i];
            fn_7FC90610(&place, &camera->mWorld, PlacementMatrix(&piece->mPlace, &place));
            StaticModelSetAlpha(gDebris.mModels[piece->mModel], 0xFF);
            StaticModelDraw(gDebris.mModels[piece->mModel], &place, 0, 0);
        }
    }
    if (gDebris.mShrapnel) {
        for (i = IndexListFirst(gDebris.mShrapnelUsed); i != IndexList::kNone; i = IndexListNext(gDebris.mShrapnelUsed, i)) {
            const Shrapnel* piece = &gDebris.mShrapnel[i];
            fn_7FC90610(&place, &camera->mWorld, PlacementMatrix(&piece->mPlace, &place));
            const u8 alpha = piece->mLeft > 0.13333334f ? 255.0f : 255.0f * (piece->mLeft / 0.13333334f);
            StaticModelSetAlpha(gDebris.mModels[piece->mModel], alpha);
            StaticModelDraw(gDebris.mModels[piece->mModel], &place, 0, 0);
        }
    }
    if (gDebris.mChunks) {
        for (i = IndexListFirst(gDebris.mChunksUsed); i != IndexList::kNone; i = IndexListNext(gDebris.mChunksUsed, i)) {
            const DebrisChunk* chunk = &gDebris.mChunks[i];
            ModelSetAlpha(chunk->mModel, chunk->mLeft > 0.2f ? 255.0f : 255.0f * (chunk->mLeft / 0.2f));
            PlacementMatrix(&chunk->mPlace, &place);
            ModelDraw(chunk->mModel, 0, &place, 0, 0.0f);
        }
    }
}

ObjectId DebrisThrow(const Placement* place, s32 count, f32 rate, f32 minScale, f32 maxScale, f32 spread, f32 speed,
                     f32 speedRandom, f32 seconds, f32 secondsRandom) {
    if (gDebris.mPieces) {
        gObjectPriority = 0;
        ParticleEmitter* emitter = EmitterNew();
        EmitterSetMaker(emitter, DebrisMake);
        EmitterSetPos(emitter, &place->mPos);
        EmitterSetAxes(emitter, place, 0.0f);
        EmitterSetPoint(emitter);
        EmitterSetRate(emitter, count, -1, rate, 0.0f, 0.0f, 0.0f);
        EmitterSetAngles(emitter, 0.0f, spread, 0.0f, spread);
        EmitterSetSpeed(emitter, speed, speedRandom);
        EmitterSetSizes(emitter, minScale, maxScale - minScale, 1.0f, 0.0f);
        EmitterSetLife(emitter, seconds, secondsRandom);
        return emitter->mId;
    }
    return kNoObject;
}

ObjectId ShrapnelThrow(const Placement* place, s32 count, f32 from, f32 to, f32 length, f32 rate, f32 minScale, f32 maxScale,
                       f32 spread, f32 speed, f32 speedRandom, f32 seconds, f32 secondsRandom) {
    if (gDebris.mShrapnel) {
        gObjectPriority = 0;
        ParticleEmitter *second, *emitter;
        emitter = EmitterNew();
        EmitterSetMaker(emitter, ShrapnelMake);
        EmitterSetPos(emitter, &place->mPos);
        EmitterSetAxes(emitter, place, 0.0f);
        EmitterSetTube(emitter, to, from, length);
        EmitterSetRate(emitter, count >> 1, -1, rate, 0.0f, 0.0f, 0.0f);
        EmitterSetAngles(emitter, 0.0f, spread, 0.0f, spread);
        EmitterSetSpeed(emitter, speed, speedRandom);
        EmitterSetSizes(emitter, minScale, maxScale - minScale, 1.0f, 0.0f);
        EmitterSetLife(emitter, seconds, secondsRandom);

        gObjectPriority = 0;
        second = EmitterNew();
        EmitterSetMaker(second, ShrapnelMake);
        EmitterSetPos(second, &place->mPos);
        EmitterSetAxes(second, place, 0.0f);
        EmitterSetTube(second, to, from, length);
        EmitterSetRate(second, count >> 1, -1, rate, 0.0f, 0.0f, 0.0f);
        EmitterSetAngles(second, 0.0f, 40.0f, 0.0f, 40.0f);
        EmitterSetSpeed(second, speed, speedRandom);
        EmitterSetSizes(second, minScale, maxScale - minScale, 1.0f, 0.0f);
        EmitterSetLife(second, seconds, secondsRandom);
        return second->mId;
    }
    return kNoObject;
}

void ChunkAdd(const Vec3* pos, const Vec3* velocity, f32 scale, s32 kind, f32 seconds) {
    const u16 index = IndexListTake(gDebris.mChunksUsed);
    if (index != IndexList::kNone) {
        DebrisChunk* chunk = &gDebris.mChunks[index];
        gDebris.mChunkPackage[4] = '2' + kind;
        chunk->mModel = ModelNew(gDebris.mChunkPackage, 0);
        ModelSetShadow(chunk->mModel, 0, 3);
        PlacementReset(&chunk->mPlace);
        chunk->mPlace.mPos = *pos;
        RandomDirection(&chunk->mAxis);
        PlacementRotateAround(&chunk->mPlace, &chunk->mAxis, 10.0f);
        chunk->mLeft = seconds;
        chunk->mKind = kind;
        chunk->mPlace.x30_ = *velocity;
        chunk->mPlace.x3c_ = RandomFloatRange(80.0f, 320.0f);
        chunk->mPlace.mScale = scale;
        chunk->mInWater = false;
        fn_7FC90D24(&chunk->mAxis);
    }
}

void DebrisAdd(const Vec3* pos, const Vec3* velocity, const Vec3* acceleration, s32 model, f32 scale, f32 seconds) {
    const u16 index = IndexListTake(gDebris.mPiecesUsed);
    if (index != IndexList::kNone) {
        DebrisPiece* piece = &gDebris.mPieces[index];
        ResetAxes(&piece->mPlace);
        piece->mPlace.mPos = *pos;
        piece->mPlace.x30_ = *velocity;
        piece->mPlace.mScale = scale;
        RandomDirection(&piece->mAxis);
        PlacementRotateAround(&piece->mPlace, &piece->mAxis, 10.0f);
        piece->mPlace.x3c_ = 4.0f * (RandomFloatUpTo(5.0f) - 2.5f);
        piece->mLeft = seconds;
        if (acceleration) {
            piece->mAcceleration = *acceleration;
        } else {
            VecZero(&piece->mAcceleration);
        }
        piece->mModel = model;
    }
}
