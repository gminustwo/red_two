#include "Engine/Math.hpp"
#include "Game/Asteroids.hpp"
#include "Game/Level.hpp"
#include "Game/RockField.hpp"
#include "System/Heap.hpp"
#include "System/Random.hpp"

// How the small asteroids come to be: from the same level objects as the large ones (Game/RockField.hpp), those that
// have mUsed clear. The rest of the same source file is Game/AsteroidsMove.cpp.

const u16 kNoLevelObject = 0xFFFF;
const f32 kCellSize = 240.0f;
const f32 kHalfCell = 0.5f * kCellSize;
const s32 kMostInCell = 216;
const f32 kFrames = 59.94f;                 // in a second

static inline LevelObject* ObjectOfRef(StateRef ref) {
    const u16 number = ref;
    if (number == 0 || number == 0xFFFF || (ref >> 16 & 0xFF) != 0) return nullptr;
    return gLevel.mData->mObjects[number - 1];
}

static inline s32 FlagNumber(StateRef ref) {
    const u16 number = ref;
    if (number == 0 || number == 0xFFFF) return 0;
    if ((ref >> 16 & 0xFF) == 3) return number;
    if ((ref >> 16 & 0xFF) == 1) return number + 0x80;
    return 0;
}

// Whether the area reaches into the cell around (atX, atY, atZ).
#define REACHES(area, atX, atY, atZ)                                                                              \
    (!((area).mPos.x - (area).mSize.x > (atX) + kHalfCell) && !((area).mPos.x + (area).mSize.x < (atX) - kHalfCell) && \
     !((area).mPos.y - (area).mSize.y > (atY) + kHalfCell) && !((area).mPos.y + (area).mSize.y < (atY) - kHalfCell) && \
     !((area).mPos.z - (area).mSize.z > (atZ) + kHalfCell) && !((area).mPos.z + (area).mSize.z < (atZ) - kHalfCell))

void fn_7FC9FCB4() { new Asteroids; }

Asteroids::Asteroids() {
    mRocks = nullptr;
    mMoves = nullptr;
    mKinds = nullptr;
    mCells = nullptr;
    mAreas = nullptr;
    mPoints = nullptr;
    mPointAlphas = nullptr;
    mNumKinds = 0;

    u32 number;
    for (number = LevelNextOfKind(LevelRockKind::kKind, 0); number != kNoLevelObject;
         number = LevelNextOfKind(LevelRockKind::kKind, number)) {
        if (!reinterpret_cast<LevelRockKind*>(ObjectOfRef(number))->mUsed) mNumKinds++;
    }
    if (!mNumKinds) {
        AsteroidsDestroy(this, 1);
        return;
    }
    gAsteroids = this;
    mKinds = static_cast<AsteroidKind*>(HeapAlloc(mNumKinds * sizeof(AsteroidKind), 0));
    if (!mKinds) {
        AsteroidsDestroy(this, 1);
        return;
    }

    s32 kind = 0;
    for (number = LevelNextOfKind(LevelRockKind::kKind, 0); number != kNoLevelObject;
         number = LevelNextOfKind(LevelRockKind::kKind, number)) {
        const LevelObject* object = ObjectOfRef(number);
        const LevelRockKind* from = reinterpret_cast<const LevelRockKind*>(object);
        if (from->mUsed) continue;
        mKinds[kind].mModel = StaticModelFromPackage(from->mModel);
        ObjectSphere sphere;
        if (StaticModelSphere(mKinds[kind].mModel, &sphere)) {
            mKinds[kind].mRadius = sphere.mRadius;
            f32 most = FAbs(sphere.mCenter.x);
            f32 other = FAbs(sphere.mCenter.y);
            if (other > most) most = other;
            other = FAbs(sphere.mCenter.z);
            if (other > most) most = other;
            mKinds[kind].mRadius += most;
        }
        kind++;
    }

    mNumAreas = 0;
    for (number = LevelNextOfKind(LevelRockBall::kKind, 0); number != kNoLevelObject;
         number = LevelNextOfKind(LevelRockBall::kKind, number)) {
        const LevelRockBall* ball = reinterpret_cast<LevelRockBall*>(ObjectOfRef(number));
        if (ball && !ball->mUsed) mNumAreas++;
    }
    for (number = LevelNextOfKind(LevelRockBox::kKind, 0); number != kNoLevelObject;
         number = LevelNextOfKind(LevelRockBox::kKind, number)) {
        const LevelRockBox* box = reinterpret_cast<LevelRockBox*>(ObjectOfRef(number));
        if (box && !box->mUsed) mNumAreas++;
    }
    mNumRocks = 0;
    if (mNumAreas) {
        mAreas = static_cast<AsteroidArea*>(HeapAlloc(mNumAreas * sizeof(AsteroidArea), 0));
        if (!mAreas) {
            AsteroidsDestroy(this, 1);
            return;
        }
        s32 a = 0;
        for (number = LevelNextOfKind(LevelRockBall::kKind, 0); number != kNoLevelObject;
             number = LevelNextOfKind(LevelRockBall::kKind, number)) {
            const LevelRockBall* ball = reinterpret_cast<LevelRockBall*>(ObjectOfRef(number));
            if (ball->mUsed) continue;
            mAreas[a].mSize.x = ball->mHalf;
            mAreas[a].mSize.y = ball->mHalf;
            mAreas[a].mSize.z = ball->mHalf;
            mAreas[a].mCount = ball->mCount;
            mAreas[a].mPos.x = ball->mPos.x;
            mAreas[a].mPos.y = ball->mPos.y;
            mAreas[a].mPos.z = ball->mPos.z;
            mNumRocks += mAreas[a].mCount;
            mAreas[a].mShape = AsteroidArea::kBall;
            mAreas[a].mSpeedMin = ball->mSpeedFrom;
            mAreas[a].mSpeedMax = ball->mSpeedTo;
            mAreas[a].mTurnMin = ball->mSpinFrom;
            mAreas[a].mTurnMax = ball->mSpinTo;
            mAreas[a].x2c_ = ball->mScaleFrom;
            mAreas[a].x30_ = ball->mScaleTo;
            mAreas[a].x34_ = FlagNumber(ball->mFlag);
            a++;
        }
        for (number = LevelNextOfKind(LevelRockBox::kKind, 0); number != kNoLevelObject;
             number = LevelNextOfKind(LevelRockBox::kKind, number)) {
            const LevelRockBox* box = reinterpret_cast<LevelRockBox*>(ObjectOfRef(number));
            if (box->mUsed) continue;
            mAreas[a].mSize = box->mHalf;
            mAreas[a].mCount = box->mCount;
            mAreas[a].mPos.x = box->mPos.x;
            mAreas[a].mPos.y = box->mPos.y;
            mAreas[a].mPos.z = box->mPos.z;
            mNumRocks += mAreas[a].mCount;
            mAreas[a].mShape = AsteroidArea::kBox;
            mAreas[a].mSpeedMin = box->mSpeedFrom;
            mAreas[a].mSpeedMax = box->mSpeedTo;
            mAreas[a].mTurnMin = box->mSpinFrom;
            mAreas[a].mTurnMax = box->mSpinTo;
            mAreas[a].x2c_ = box->mScaleFrom;
            mAreas[a].x30_ = box->mScaleTo;
            mAreas[a].x34_ = FlagNumber(box->mFlag);
            a++;
        }
    } else {
        AsteroidsDestroy(this, 1);
        return;
    }
    fn_7FCA040C(this);
}

// Cells get room for the fullest one there can be anywhere: a level has a few hundred of them at most.
void fn_7FCA040C(Asteroids* field) {
    int i;
    Vec3 low, high;
    bool any = false;
    field->mCellSize = 0;
    for (i = 0; i < field->mNumAreas; i++) {
        if (!any) {
            VecSub(&low, &field->mAreas[i].mPos, &field->mAreas[i].mSize);
            VecAdd(&high, &field->mAreas[i].mPos, &field->mAreas[i].mSize);
            any = true;
        } else {
            if (field->mAreas[i].mPos.x - field->mAreas[i].mSize.x < low.x) {
                low.x = field->mAreas[i].mPos.x - field->mAreas[i].mSize.x;
            }
            if (field->mAreas[i].mPos.y - field->mAreas[i].mSize.y < low.y) {
                low.y = field->mAreas[i].mPos.y - field->mAreas[i].mSize.y;
            }
            if (field->mAreas[i].mPos.z - field->mAreas[i].mSize.z < low.z) {
                low.z = field->mAreas[i].mPos.z - field->mAreas[i].mSize.z;
            }
            if (field->mAreas[i].mPos.x + field->mAreas[i].mSize.x > high.x) {
                high.x = field->mAreas[i].mPos.x + field->mAreas[i].mSize.x;
            }
            if (field->mAreas[i].mPos.y + field->mAreas[i].mSize.y > high.y) {
                high.y = field->mAreas[i].mPos.y + field->mAreas[i].mSize.y;
            }
            if (field->mAreas[i].mPos.z + field->mAreas[i].mSize.z > high.z) {
                high.z = field->mAreas[i].mPos.z + field->mAreas[i].mSize.z;
            }
        }
    }
    low.x = kCellSize * s32(low.x / kCellSize);
    low.y = kCellSize * s32(low.y / kCellSize);
    low.z = kCellSize * s32(low.z / kCellSize);
    high.x = kCellSize * s32(high.x / kCellSize);
    high.y = kCellSize * s32(high.y / kCellSize);
    high.z = kCellSize * s32(high.z / kCellSize);

    for (f32 x = low.x; x <= high.x; x += kCellSize) {
        for (f32 y = low.y; y <= high.y; y += kCellSize) {
            for (f32 z = low.z; z <= high.z; z += kCellSize) {
                s32 count = 0;
                for (i = 0; i < field->mNumAreas; i++) {
                    if (REACHES(field->mAreas[i], x, y, z)) {
                        s32 part;
                        if (field->mAreas[i].mShape == AsteroidArea::kBall) {
                            const f32 share = kCellSize / field->mAreas[i].mSize.x;
                            part = 0.75f * (share * (share * (share * field->mAreas[i].mCount)));
                        } else if (field->mAreas[i].mShape == AsteroidArea::kBox) {
                            part = kCellSize / field->mAreas[i].mSize.z *
                                   (kCellSize / field->mAreas[i].mSize.y *
                                    (field->mAreas[i].mCount * (kCellSize / field->mAreas[i].mSize.x)));
                        }
                        if (part > field->mAreas[i].mCount) part = field->mAreas[i].mCount;
                        count += part;
                    }
                }
                if (count > field->mCellSize) {
                    if (count > kMostInCell) count = kMostInCell;
                    field->mCellSize = count;
                }
            }
        }
    }

    field->mNumRocks = field->mCellSize * Asteroids::kNumCells;
    field->mRocks = static_cast<Asteroid*>(HeapAlloc(field->mNumRocks * sizeof(Asteroid), 0));
    if (!field->mRocks) {
        AsteroidsDestroy(field, 1);
        return;
    }
    field->mMoves = static_cast<AsteroidMove*>(HeapAlloc(field->mNumRocks * sizeof(AsteroidMove), 0));
    if (!field->mMoves) {
        AsteroidsDestroy(field, 1);
        return;
    }
    field->mCells = static_cast<AsteroidCell*>(HeapAlloc(Asteroids::kNumCells * sizeof(AsteroidCell), 0));
    if (!field->mCells) {
        AsteroidsDestroy(field, 1);
        return;
    }
    Vec3 center;
    center.x = 10.0f;
    center.y = 10.0f;
    center.z = 10.0f;
    fn_7FCA09BC(field, &center);
    field->mPoints = static_cast<Vec3*>(HeapAlloc(Asteroids::kMaxPoints * sizeof(Vec3), 0));
    field->mPointAlphas = static_cast<u8*>(HeapAlloc(Asteroids::kMaxPoints, 0));
}

void fn_7FCA09BC(Asteroids* field, const Vec3* center) {
    Vec3 at;
    Vec3 middle;
    middle.x = kCellSize * s32(center->x / kCellSize);
    middle.y = kCellSize * s32(center->y / kCellSize);
    middle.z = kCellSize * s32(center->z / kCellSize);
    s32 cell = 0;
    int i, k, n;
    at.x = middle.x - 2.0f * kCellSize;
    for (i = 0; i < Asteroids::kWidth; i++) {
        at.y = middle.y - 2.0f * kCellSize;
        for (k = 0; k < Asteroids::kWidth; k++) {
            at.z = middle.z - 2.0f * kCellSize;
            for (n = 0; n < Asteroids::kWidth; n++) {
                fn_7FCA0B34(field, cell, &at);
                at.z += kCellSize;
                cell++;
            }
            at.y += kCellSize;
        }
        at.x += kCellSize;
    }
    field->mMiddle.x = 2;
    field->mMiddle.y = 2;
    field->mMiddle.z = 2;
    field->mMiddleCell = AsteroidCellNumber(field, &field->mMiddle);
}

static inline bool Chance() { return (Random() & 0xFF) < 0x80; }

void fn_7FCA0B34(Asteroids* field, s32 cell, const Vec3* center) {
    field->mCells[cell].mCenter = *center;
    s32 end, last, part, left, rock, i;
    const s32 first = cell * field->mCellSize;
    end = first + field->mCellSize;
    field->mCells[cell].mCount = 0;
    rock = first;
    left = field->mCellSize;
    for (i = 0; i < field->mNumAreas; i++) {
        if (REACHES(field->mAreas[i], field->mCells[cell].mCenter.x, field->mCells[cell].mCenter.y,
                    field->mCells[cell].mCenter.z)) {
            if (field->mAreas[i].mShape == AsteroidArea::kBall) {
                const f32 share = kCellSize / field->mAreas[i].mSize.x;
                part = 0.75f * (share * (share * (share * field->mAreas[i].mCount)));
            } else if (field->mAreas[i].mShape == AsteroidArea::kBox) {
                part = kCellSize / field->mAreas[i].mSize.z *
                       (kCellSize / field->mAreas[i].mSize.y *
                        (field->mAreas[i].mCount * (kCellSize / field->mAreas[i].mSize.x)));
            }
            if (part > field->mAreas[i].mCount) part = field->mAreas[i].mCount;
            if (part > left) part = left;
            field->mCells[cell].mCount += part;
            left -= part;
            last = rock + part;
            for (; rock < last; rock++) {
                field->mRocks[rock].mPos.x = center->x + RandomFloatRange(-kHalfCell, kHalfCell);
                field->mRocks[rock].mPos.y = center->y + RandomFloatRange(-kHalfCell, kHalfCell);
                field->mRocks[rock].mPos.z = center->z + RandomFloatRange(-kHalfCell, kHalfCell);
                field->mMoves[rock].mSpeed.x = RandomFloatRange(field->mAreas[i].mSpeedMin, field->mAreas[i].mSpeedMax);
                if (Chance()) field->mMoves[rock].mSpeed.x = -field->mMoves[rock].mSpeed.x;
                field->mMoves[rock].mSpeed.y = RandomFloatRange(field->mAreas[i].mSpeedMin, field->mAreas[i].mSpeedMax);
                if (Chance()) field->mMoves[rock].mSpeed.y = -field->mMoves[rock].mSpeed.y;
                field->mMoves[rock].mSpeed.z = RandomFloatRange(field->mAreas[i].mSpeedMin, field->mAreas[i].mSpeedMax);
                if (Chance()) field->mMoves[rock].mSpeed.z = -field->mMoves[rock].mSpeed.z;

                // Not quite 1 long: the roots are missing.
                field->mMoves[rock].mAxis.x = RandomFloatRange(0.0f, 1.0f);
                field->mMoves[rock].mAxis.y =
                    RandomFloatRange(0.0f, 1.0f) * (1.0f - field->mMoves[rock].mAxis.x * field->mMoves[rock].mAxis.x);
                field->mMoves[rock].mAxis.z = 1.0f - field->mMoves[rock].mAxis.x * field->mMoves[rock].mAxis.x -
                                              field->mMoves[rock].mAxis.y * field->mMoves[rock].mAxis.y;
                if (Chance()) field->mMoves[rock].mAxis.x = -field->mMoves[rock].mAxis.x;
                if (Chance()) field->mMoves[rock].mAxis.y = -field->mMoves[rock].mAxis.y;
                if (Chance()) field->mMoves[rock].mAxis.z = -field->mMoves[rock].mAxis.z;
                field->mMoves[rock].mTurn.x = 0.0f;
                field->mMoves[rock].mTurn.y = 0.0f;
                field->mMoves[rock].mTurn.z = 1.0f;
                field->mMoves[rock].mTurn.w = 0.0f;
                field->mMoves[rock].mTurnSpeed =
                    RandomFloatRange(field->mAreas[i].mTurnMin / kFrames, field->mAreas[i].mTurnMax / kFrames);
                field->mRocks[rock].mState = Asteroid::kModel;
                field->mRocks[rock].mKind = RandomUpTo(field->mNumKinds - 1);
                field->mRocks[rock].x0f_ = 0;
            }
        }
    }
    for (; rock < end; rock++) field->mRocks[rock].mState = Asteroid::kFree;
}
