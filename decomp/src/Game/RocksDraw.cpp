#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/RockField.hpp"
#include "Game/RockTree.hpp"
#include "Game/SoundPool.hpp"
#include "Game/Sounds.hpp"
#include "Game/WorldDummy.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Random.hpp"

// The large asteroids: how they are drawn, taken away, found by rays, and broken. Their setup and movement (7FC9A8BC to
// 7FC9CBA4) stand before this in the same source file.

enum {
    kSoundRockBreaks = 0x194,
    kSoundRockPasses = 0x195
};

const f32 kFrames = 59.94f;

void RockNodeTrace(RockField* field, const Vec3* from, const Vec3* way, f32* length, RayHit* out, const RockNode* node,
                   const Vec3* middle, bool* found, f32 radius, f32 half);

void RocksDraw(const Camera* camera) {
    if (gRocks && gRocks->mCount) RockFieldDraw(gRocks, camera);
}

// Whether to play the sound of a rock that flies past the camera: only in the one frame in which it is next to it.
static inline bool PassesNow(const Vec3* pos, const Vec3* cameraSpeed, const Vec3* ahead, f32 speed, f32 scale, f32 dt) {
    const Vec3* own;
    const Vec3* to = pos;
    const f32 distanceSq = VecLengthSq(to);
    if (distanceSq <= 90000.0f) {
        Vec3 way;
        own = cameraSpeed;
        VecScale(&way, ahead, speed / scale);
        VecSub(&way, &way, own);
        const f32 length = fn_7FC90D50(&way);
        const f32 along = -VecDot(to, &way);
        if (along >= 0.0f && along < length * dt && distanceSq - along * along <= 28900.0f) return true;
    }
    return false;
}
static inline Rock* Rocks() { return gRocks->mRocks; }
static inline RockMotion* Motions() { return gRocks->mMotions; }

void RockFieldDraw(RockField* field, const Camera* camera) {
    Vec3 cameraSpeed;
    s32 counts[10];                     // how many pass each test; nobody reads them
    counts[0] = counts[1] = counts[2] = counts[3] = 0;
    const f32 wide = fn_80053800(0.5f * camera->mFovX);
    const f32 high = fn_80053800(0.008726646f * camera->mFovY);
    fn_7FC8FBEC(&cameraSpeed, &gObjectCamera->mWorld, &gObjectCamera->mPlace.x30_);

    for (int i = 0; i < field->mCount; i++) {
        if (Rocks()[i].mState == Rock::kFree) continue;
        counts[0]++;
        Rocks()[i].mInView = false;

        const f32 scale = Rocks()[i].mScale;
        Mtx34 place;
        place.m[0][0] = scale * Motions()[i].mAxisX.x;
        place.m[1][0] = scale * Motions()[i].mAxisX.y;
        place.m[2][0] = scale * Motions()[i].mAxisX.z;
        place.m[0][1] = scale * Motions()[i].mAxisY.x;
        place.m[1][1] = scale * Motions()[i].mAxisY.y;
        place.m[2][1] = scale * Motions()[i].mAxisY.z;
        place.m[0][2] = scale * Motions()[i].mAxisZ.x;
        place.m[1][2] = scale * Motions()[i].mAxisZ.y;
        place.m[2][2] = scale * Motions()[i].mAxisZ.z;
        place.m[0][3] = Rocks()[i].mPos.x;
        place.m[1][3] = Rocks()[i].mPos.y;
        place.m[2][3] = Rocks()[i].mPos.z;
        Mtx34 view;
        fn_7FC90610(&view, &camera->mWorld, &place);

        Vec3 pos;
        Vec3 ahead;
        pos.x = view.m[0][3];
        ahead.x = view.m[0][2];
        pos.y = view.m[1][3];
        ahead.y = view.m[1][2];
        pos.z = view.m[2][3];
        ahead.z = view.m[2][2];
        if (PassesNow(&pos, &cameraSpeed, &ahead, Motions()[i].mLength, scale, gObjectDelta)) {
            Placement at;
            at.mPos = Rocks()[i].mPos;
            at.mAxis.z = Motions()[i].mAxisZ;
            at.x3c_ = Motions()[i].mLength;
            fn_7FD4EA9C(kSoundRockPasses, &at, true, 0, 1);
        }

        // Larger than it is by the way of 64 frames: those out of view move only that often.
        f32 size = Rocks()[i].mScale * field->mKinds[Rocks()[i].mKind].mSizes.mRadius;
        size += 64.0f * (gObjectDelta * Motions()[i].mLength);
        if (pos.z >= size) continue;
        if (pos.z < -(camera->mFar + size)) continue;
        counts[1]++;
        if (pos.x > 0.0f) {
            pos.x -= size;
            if (pos.x < 0.0f) pos.x = 0.0f;
        } else {
            pos.x += size;
            if (pos.x > 0.0f) pos.x = 0.0f;
        }
        if (FAbs(pos.x / pos.z) > wide) continue;
        counts[2]++;
        if (pos.y > 0.0f) {
            pos.y -= size;
            if (pos.y < 0.0f) pos.y = 0.0f;
        } else {
            pos.y += size;
            if (pos.y > 0.0f) pos.y = 0.0f;
        }
        if (FAbs(pos.y / pos.z) > high) continue;
        counts[3]++;
        Rocks()[i].mInView = true;

        const f32 end = -(camera->mFar - size);
        const f32 full = 160.0f + end;
        if (!(pos.z >= end)) continue;
        u8 alpha;
        if (pos.z < full) {
            alpha = 255.0f * (pos.z - end) / (full - end);
        } else {
            alpha = 255;
        }

        // A model for each 1000 units; around where one takes over from another both are drawn, each a little clear.
        s32 level = s32(-0.001f * pos.z);
        if (level < 0) {
            level = 0;
        } else if (level > field->mKinds[Rocks()[i].mKind].mNumModels - 1) {
            level = field->mKinds[Rocks()[i].mKind].mNumModels - 1;
        }
        f32 clear;
        if (level && pos.z > -1000.0f * level - 200.0f) {
            clear = (pos.z - (-1000.0f * level - 200.0f)) / 200.0f;
        } else {
            clear = 0.0f;
        }
        f32 nearer;
        if (level > 0) {
            if (pos.z > -1000.0f * level - 400.0f) {
                nearer = (pos.z - (-1000.0f * level - 400.0f)) / 200.0f;
                if (nearer > 1.0f) nearer = 1.0f;
            } else {
                nearer = 0.0f;
            }
        }
        if (0.0f == clear) {
            StaticModelSetAlpha(field->mKinds[Rocks()[i].mKind].mModels[level], alpha * (1.0f - clear));
            StaticModelDraw(field->mKinds[Rocks()[i].mKind].mModels[level], &view, 0, 0x20080);
            if (level > 0 && 0.0f != nearer) {
                StaticModelSetAlpha(field->mKinds[Rocks()[i].mKind].mModels[level - 1], alpha * nearer);
                StaticModelDraw(field->mKinds[Rocks()[i].mKind].mModels[level - 1], &view, 0, 0x20080);
            }
        } else {
            if (level > 0 && 0.0f != nearer) {
                StaticModelSetAlpha(field->mKinds[Rocks()[i].mKind].mModels[level - 1], alpha * nearer);
                StaticModelDraw(field->mKinds[Rocks()[i].mKind].mModels[level - 1], &view, 0, 0x20080);
            }
            StaticModelSetAlpha(field->mKinds[Rocks()[i].mKind].mModels[level], alpha * (1.0f - clear));
            StaticModelDraw(field->mKinds[Rocks()[i].mKind].mModels[level], &view, 0, 0x20080);
        }
    }
}

void RocksDelete() {
    if (gRocks) RockFieldDelete(gRocks, 1);
}

RockField* RockFieldDelete(RockField* field, s16 how) {
    if (field) {
        RockTreeClose();
        int i;
        for (i = 0; i < field->mNumKinds; i++) {
            for (int k = 0; k < RockKind::kMostModels; k++) {
                if (!field->mKinds[i].mModels[k]) break;
                StaticModelDelete(field->mKinds[i].mModels[k]);
            }
        }
        for (i = 0; i < RockField::kNumOtherModels; i++) {
            if (field->mOtherModels[i]) StaticModelDelete(field->mOtherModels[i]);
        }
        RockFieldClear(field);
        if (field->mKinds) {
            HeapFree(field->mKinds);
            field->mKinds = nullptr;
        }
        gRocks = nullptr;
        if (how > 0) MemDelete(field);
    }
    return field;
}

void RockFieldClear(RockField* field) {
    if (field->mTracing) {
        field->mTracing = false;
        RaysRemoveGround(reinterpret_cast<GroundRay>(RocksTraceThin), reinterpret_cast<GroundSphereRay>(RocksTrace));
    }
    RockFieldFree(field);
    if (field->mGroups) {
        HeapFree(field->mGroups);
        field->mGroups = nullptr;
        field->mNumGroups = 0;
    }
}

void RockFieldFree(RockField* field) {
    RockTreeClose();
    if (field->mRocks) {
        HeapFree(field->mRocks);
        field->mRocks = nullptr;
    }
    if (field->mMotions) {
        HeapFree(field->mMotions);
        field->mMotions = nullptr;
    }
    field->mCount = 0;
}

bool RocksTraceThin(const Vec3* from, const Vec3* way, f32 length, u32 what, RayHit* hit) {
    return RocksTrace(from, way, length, what, hit, 0.0f);
}

bool RocksTrace(const Vec3* from, const Vec3* way, f32 length, u32 what, RayHit* hit, f32 radius) {
    bool found = false;
    if (!(what & 8)) return false;
    const f32 whole = length;
    Vec3 middle;
    middle.x = 0.0f;
    middle.y = 0.0f;
    middle.z = 0.0f;
    if (gRocks) {
        RockNodeTrace(gRocks, from, way, &length, hit, gRockRoot, &middle, &found, radius, 32768.0f);
    } else {
        found = false;
    }
    if (found) {
        hit->mPart = length / whole;
        hit->mObject = gRayShapes.mGround;
        hit->mWhat = kHitObject;
    }
    return found;
}

void RockNodeTrace(RockField* field, const Vec3* from, const Vec3* way, f32* length, RayHit* out, const RockNode* node,
                   const Vec3* middle, bool* found, f32 radius, f32 half) {
    const s32 mission = gGame.mMission;
    if (!node) return;
    Vec3 low;
    Vec3 high;
    RayHit hit;
    s32 touches;
    if (!node->mSplit) {
        for (int i = 0; i < node->mLeaf.mCount; i++) {
            const u32* numbers = node->mLeaf.mNumbers;
            if (field->mTraced == numbers[i]) continue;
            if (mission == kMissionAsteroids && !gRocks->mRocks[numbers[i]].mInView) continue;
            const Rock* rock = &gRocks->mRocks[numbers[i]];
            const f32 size = 0.8f * (rock->mScale * field->GetKindRadius(rock->mKind));
            if (0.0f != radius) {
                touches = SphereRaySphereHit(from, way, &rock->mPos, &hit, *length, radius, size);
            } else {
                touches = RaySphereHit(from, way, &rock->mPos, &hit, *length, size);
            }
            if (touches) {
                hit.x54_ = 0;
                hit.x44_ = hit.x48_ = 0.0f;
                hit.mShape = kHitAround;
                hit.x30_ = hit.mNormal;
                hit.mPos = hit.mSpot;
                hit.x18_ = hit.mSpot;
                *out = hit;
                *found = true;
                out->x5c_ = numbers[i];
                *length *= out->mPart;
            }
        }
    } else {
        const f32 part = 0.5f * half;
        for (int i = 0; i < RockNode::kNumChildren; i++) {
            Vec3 at;
            ChildMiddle(&at, middle, part, i);
            low.x = at.x - part;
            low.y = at.y - part;
            low.z = at.z - part;
            high.x = at.x + part;
            high.y = at.y + part;
            high.z = at.z + part;
            if (0.0f == radius) {
                touches = RayBox(from, way, &low, &high, &hit, *length);
            } else {
                touches = SphereRayBox(from, way, &low, &high, &hit, *length, radius);
            }
            if (touches) {
                RockNodeTrace(field, from, way, length, out, node->mChildren[i], &at, found, radius, part);
            }
        }
    }
}

void RocksHit(const HitInfo* info) {
    if (gRocks) RockFieldHit(gRocks, info);
}

void RockFieldHit(RockField* field, const HitInfo* info) {
    int i, k;
    s32 number, parts;
    const Vec3* way;
    s32 turn;

    number = info->mWhere->x5c_;
    if (Rocks()[number].mState == Rock::kFree) return;
    s32 health = Motions()[number].mHealth;
    health -= info->mAmount;
    if (health <= 0) {
        const f32 size = Rocks()[number].mScale * field->mKinds[Rocks()[number].mKind].mSizes.mRadius;
        fn_7FC7C718(-1, &Rocks()[number].mPos, true, true, size, size, 2.0f + RandomFloatUpTo(0.5f));
        fn_7FD50E00(&Rocks()[number].mPos, kSoundRockBreaks, 0xFFFF);

        if (Motions()[number].mSize != RockMotion::kSmallest) {
            // The parts fly away from the way of what hit it, or of the rock.
            Vec3 aside;
            const Vec3 axes[2] = {{0.0f, 1.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
            const WObject* object = ObjectById(info->x00_);
            if (object) {
                way = &object->mPlace.mAxis.z;
            } else {
                way = &Motions()[number].mAxisZ;
            }
            fn_7FC8FC40(&aside, way, way->y > 0.8f ? &axes[1] : &axes[0]);
            fn_7FC90D50(&aside);
            if (Motions()[number].mSize == 0) {
                parts = 2;
            } else {
                parts = 3;
            }
            const f32 distance = 0.3f * (Rocks()[number].mScale * field->mKinds[Rocks()[number].mKind].mSizes.mRadius);
            if (field->mTurn == RockField::kNumTurns - 1) {
                turn = 0;
            } else {
                turn = field->mTurn + 1;
            }
            Placement place;
            place.mAxis.z = Motions()[number].mAxisZ;
            place.mAxis.y = Motions()[number].mAxisY;
            place.mAxis.x = Motions()[number].mAxisX;

            for (i = 0; i < parts; i++) {
                
                for (k = 0; k < field->mCount; k++) {
                    if (Rocks()[k].mState != Rock::kFree) continue;
                    Rocks()[k].mState = Rock::kThere;
                    Rocks()[k].mPos = Rocks()[number].mPos;
                    Rocks()[k].mPos.x += distance * aside.x;
                    Rocks()[k].mPos.y += distance * aside.y;
                    Rocks()[k].mPos.z += distance * aside.z;
                    Rocks()[k].mKind = Rocks()[number].mKind;
                    Rocks()[k].mInView = Rocks()[number].mInView;
                    Rocks()[k].mAlpha = Rocks()[number].mAlpha;
                    Rocks()[k].mScale = 0.5f * Rocks()[number].mScale;
                    VecAddScaled(&Motions()[k].mSpeed, &Motions()[number].mSpeed, &aside,
                                 field->mKinds[Rocks()[number].mKind].mPartSpeed);
                    Motions()[k].mLength = fn_7FC90A9C(&Motions()[k].mSpeed);

                    // It goes on turning like the whole one, and a little around the way it flies.
                    Vec3 ahead;
                    fn_7FC90DE4(&ahead, &Motions()[k].mSpeed);
                    Vec3 axis;
                    fn_7FC8FC40(&axis, &ahead, ahead.y > 0.8f ? &axes[1] : &axes[0]);
                    Vec4 spin;
                    fn_7FC8EAD4(&spin, &axis, 2.0f);
                    Vec4 old;
                    fn_7FC8EAD4(&old, &Motions()[number].mSpinAxis, Motions()[number].mSpin);
                    fn_7FC8EE7C(&spin, &spin, &old);
                    Motions()[k].mSpin = 57.29578f * fn_7FC8F59C(&Motions()[k].mSpinAxis, &spin);
                    if (Motions()[k].mSpin > 3.0f) Motions()[k].mSpin = 3.0f;
                    PlacementRotateAxis(&place, kAxisY, RandomFloatUpTo(360.0f));
                    PlacementRotateAxis(&place, kAxisX, RandomFloatUpTo(360.0f));
                    Motions()[k].mAxisX = place.mAxis.x;
                    Motions()[k].mAxisY = place.mAxis.y;
                    Motions()[k].mAxisZ = place.mAxis.z;
                    Motions()[k].mSize = Motions()[number].mSize + 1;
                    Motions()[k].mHealth =
                        field->mKinds[Rocks()[k].mKind].mHealth[Motions()[k].mSize];
                    Motions()[k].mGroup = Motions()[number].mGroup;
                    RockTreeAdd(k, &Rocks()[k].mPos,
                                Rocks()[k].mScale * field->mKinds[Rocks()[k].mKind].mSizes.mRadius);
                    Motions()[k].mTurn = turn;

                    f32 degrees = 360.0f / parts;
                    if ((Random() & 0xFF) < 200) {
                        f32 more = RandomFloatRange(-0.2f * degrees, 0.2f * degrees);
                        if (more >= 0.0f) {
                            more += 0.2f * degrees;
                        } else {
                            more -= 0.2f * degrees;
                        }
                        degrees += more;
                    } else {
                        degrees += RandomFloatRange(-0.4f * degrees, 0.4f * degrees);
                    }
                    fn_7FC90F94(&aside, &aside, way, degrees);
                    turn += RockField::kNumTurns / parts;
                    if (turn >= RockField::kNumTurns) turn -= RockField::kNumTurns;
                    break;
                }
                if (k == field->mCount) LogPrintf("Need more asteroids!\n");
            }
        }
        RockTreeRemove(number);
        Rocks()[number].mState = Rock::kFree;
    } else {
        Motions()[number].mHealth = health;
    }
}

void RocksRemove() {
    if (gRocks) RockFieldFree(gRocks);
}

void RocksReplace(f32 half, const Vec3* pos, f32 scaleFrom, f32 scaleTo, s32 count, f32 speedFrom, f32 speedTo,
                  f32 spinFrom, f32 spinTo) {
    if (gRocks) RockFieldReplace(gRocks, pos, count, half, scaleFrom, scaleTo, speedFrom, speedTo, spinFrom, spinTo);
}

static inline Rock* NewRocks(s32 count) { return static_cast<Rock*>(HeapAlloc(count * sizeof(Rock), 0)); }
static inline RockMotion* NewMotions(s32 count) {
    return static_cast<RockMotion*>(HeapAlloc(count * sizeof(RockMotion), 0));
}

void RockFieldReplace(RockField* field, const Vec3* pos, s32 count, f32 half, f32 scaleFrom, f32 scaleTo, f32 speedFrom,
                      f32 speedTo, f32 spinFrom, f32 spinTo) {
    field->mNumGroups = 1;
    field->mGroups[0].mHalf.x = half;
    field->mGroups[0].mHalf.y = half;
    field->mGroups[0].mHalf.z = half;
    field->mGroups[0].mCount = count;
    field->mGroups[0].mPos.x = pos->x;
    field->mGroups[0].mPos.y = pos->y;
    field->mGroups[0].mPos.z = pos->z;
    field->mGroups[0].mIsBox = false;
    field->mCount = field->mGroups[0].mCount;
    field->mGroups[0].mSpeedFrom = speedFrom;
    field->mGroups[0].mSpeedTo = speedTo;
    field->mGroups[0].mSpinFrom = spinFrom;
    field->mGroups[0].mSpinTo = spinTo;
    field->mGroups[0].mScaleFrom = scaleFrom;
    field->mGroups[0].mScaleTo = scaleTo;
    field->mGroups[0].mMines = 0;
    field->mGroups[0].mFlag = 0;
    field->mGroups[0].mFollowTurn = 0.0f;
    field->mGroups[0].mFollowSq = 0.0f;
    field->mRocks = NewRocks(field->mCount);
    if (!field->mRocks) {
        RocksDelete();
        return;
    }
    field->mMotions = NewMotions(field->mCount);
    if (!field->mMotions) {
        RocksDelete();
        return;
    }
    fn_7FC9B44C(field);
}

void RocksRestore() {
    if (gRocks) RockFieldRestore(gRocks);
}

static inline void TakeHits() {
    if (gRocks && gRocks->mCount) WorldDummySetHandler(RocksHit);
}

void RockFieldRestore(RockField* field) {
    RockFieldClear(field);
    fn_7FC9ADF4(field);
    TakeHits();
}
