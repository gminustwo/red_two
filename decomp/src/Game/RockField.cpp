#include "Game/RockField.hpp"

#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/Explosion.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/RockTree.hpp"
#include "Game/Sounds.hpp"
#include "Game/Weapons.hpp"
#include "Game/WorldDummy.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Random.hpp"
#include "System/Str.hpp"

// The large asteroids and mines: their setup and movement. The rest of the same source file is Game/RocksDraw.cpp.

RockField* gRocks;

enum {
    kNoLevelObject = 0xFFFF,
    kSoundRocksMeet = 0x193,
    kSoundMine = 0x194
};

const f32 kFrames = 59.94f;             // in a second
const f32 kRadian = 0.017453292f;
const f32 kSpace = 30000.0f;            // rocks turn back this far from the middle of the level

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

void fn_7FC9A8BC() { new RockField; }

RockField::RockField() {
    gRocks = this;
    mRocks = nullptr;
    mMotions = nullptr;
    mTracing = false;
    mKinds = nullptr;
    mGroups = nullptr;
    mNumKinds = 0;
    mMineKind = kNoMines;
    mOtherModels[0] = nullptr;
    mOtherModels[1] = nullptr;
    mOtherModels[2] = nullptr;
    mReset = false;
    mTraced = -1;
    mTurn = 0;
    RockTreeInit();

    u32 number;
    for (number = LevelNextOfKind(LevelRockKind::kKind, 0); number != kNoLevelObject;
         number = LevelNextOfKind(LevelRockKind::kKind, number)) {
        const LevelRockKind* from = reinterpret_cast<LevelRockKind*>(ObjectOfRef(number));
        if (from->mUsed) mNumKinds++;
    }
    if (!mNumKinds) {
        RocksDelete();
        return;
    }
    mKinds = static_cast<RockKind*>(HeapAlloc(mNumKinds * sizeof(RockKind), 0));
    if (!mKinds) {
        RocksDelete();
        return;
    }

    s32 kind = 0;
    for (number = LevelNextOfKind(LevelRockKind::kKind, 0); number != kNoLevelObject;
         number = LevelNextOfKind(LevelRockKind::kKind, number)) {
        const LevelRockKind* from = reinterpret_cast<LevelRockKind*>(ObjectOfRef(number));
        if (!from->mUsed) continue;
        if (!from->mIsMine) {
            LogPrintf("create %s\n", from->mModel);
            mKinds[kind].mModels[0] = StaticModelFromPackage(from->mModel);
        } else {
            LogPrintf("create %s\n", "gfxminemid");
            mKinds[kind].mModels[0] = StaticModelFromPackage("gfxminemid");
        }
        ObjectSphere sphere;
        if (StaticModelSphere(mKinds[kind].mModels[0], &sphere)) {
            mKinds[kind].mSizes.mRadius = sphere.mRadius;
            f32 most = FAbs(sphere.mCenter.x);
            f32 other = FAbs(sphere.mCenter.y);
            if (other > most) most = other;
            other = FAbs(sphere.mCenter.z);
            if (other > most) most = other;
            mKinds[kind].mSizes.mRadius += most;
        }
        char name[0x100];
        StrCopy(name, from->mModel);
        s32 length = StrLength(name);
        StrCopy(name + length, "_");
        length = StrLength(name);
        mKinds[kind].mNumModels = 1;
        if (!from->mIsMine) {
            char* end = name + length;
            for (s32 i = 1; i < RockKind::kMostModels; i++) {
                fn_80051498(end, "%d", i);
                if (PackageExists(name)) {
                    mKinds[kind].mModels[i] = StaticModelFromPackage(name);
                    mKinds[kind].mNumModels++;
                } else {
                    mKinds[kind].mModels[i] = nullptr;
                    break;
                }
            }
        } else {
            mKinds[kind].mModels[1] = nullptr;
        }
        mKinds[kind].mHealth[0] = from->mHealth[0];
        mKinds[kind].mHealth[1] = from->mHealth[1];
        mKinds[kind].mHealth[2] = from->mHealth[2];
        mKinds[kind].mFlags = 0;
        if (from->mFollowsBehind) mKinds[kind].mFlags |= 1;
        if (from->mIsMine) mMineKind = kind;
        mKinds[kind].mPartSpeed = from->mPartSpeed;
        kind++;
    }

    number = LevelNextOfKind(LevelMine::kKind, 0);
    while (number != kNoLevelObject) {
        const LevelMine* mine = reinterpret_cast<LevelMine*>(ObjectOfRef(number));
        mOtherModels[mine->mWhich] = StaticModelFromPackage(mine->mModel);
        number = LevelNextOfKind(LevelMine::kKind, number);
        mMineRangeSq = mine->mRange * mine->mRange;
        mMineDamage = mine->mDamage;
        if (mine->mWhich == 0) {
            mKinds[mMineKind].mModels[1] = StaticModelFromPackage("gfxminelow");
            mKinds[mMineKind].mNumModels = 2;
            mKinds[mMineKind].mModels[2] = nullptr;
        }
    }
    fn_7FC9ADF4(this);
}

void fn_7FC9ADF4(RockField* field) {
    field->mNumGroups = 0;
    u32 number;
    for (number = LevelNextOfKind(LevelRockBall::kKind, 0); number != kNoLevelObject;
         number = LevelNextOfKind(LevelRockBall::kKind, number)) {
        const LevelRockBall* ball = reinterpret_cast<LevelRockBall*>(ObjectOfRef(number));
        if (ball && ball->mUsed) field->mNumGroups++;
    }
    for (number = LevelNextOfKind(LevelRockBox::kKind, 0); number != kNoLevelObject;
         number = LevelNextOfKind(LevelRockBox::kKind, number)) {
        const LevelRockBox* box = reinterpret_cast<LevelRockBox*>(ObjectOfRef(number));
        if (box && box->mUsed) field->mNumGroups++;
    }
    field->mCount = 0;
    if (field->mNumGroups) {
        field->mGroups = static_cast<RockGroup*>(HeapAlloc(field->mNumGroups * sizeof(RockGroup), 0));
        if (!field->mGroups) {
            RocksDelete();
            return;
        }
        s32 g = 0;
        for (number = LevelNextOfKind(LevelRockBall::kKind, 0); number != kNoLevelObject;
             number = LevelNextOfKind(LevelRockBall::kKind, number)) {
            const LevelRockBall* ball = reinterpret_cast<LevelRockBall*>(ObjectOfRef(number));
            if (!ball->mUsed) continue;
            field->mGroups[g].mHalf.x = ball->mHalf;
            field->mGroups[g].mHalf.y = ball->mHalf;
            field->mGroups[g].mHalf.z = ball->mHalf;
            field->mGroups[g].mCount = ball->mCount;
            field->mGroups[g].mPos.x = ball->mPos.x;
            field->mGroups[g].mPos.y = ball->mPos.y;
            field->mGroups[g].mPos.z = ball->mPos.z;
            field->mGroups[g].mIsBox = false;
            field->mCount += field->mGroups[g].mCount;
            field->mGroups[g].mSpeedFrom = ball->mSpeedFrom;
            field->mGroups[g].mSpeedTo = ball->mSpeedTo;
            field->mGroups[g].mSpinFrom = ball->mSpinFrom;
            field->mGroups[g].mSpinTo = ball->mSpinTo;
            field->mGroups[g].mScaleFrom = ball->mScaleFrom;
            field->mGroups[g].mScaleTo = ball->mScaleTo;
            field->mGroups[g].mMines = ball->mMines;
            field->mGroups[g].mFlag = FlagNumber(ball->mFlag);
            field->mGroups[g].mFollowTurn = kRadian * ball->mFollowTurn;
            field->mGroups[g].mFollowSq = ball->mFollow * ball->mFollow;
            g++;
        }
        for (number = LevelNextOfKind(LevelRockBox::kKind, 0); number != kNoLevelObject;
             number = LevelNextOfKind(LevelRockBox::kKind, number)) {
            const LevelRockBox* box = reinterpret_cast<LevelRockBox*>(ObjectOfRef(number));
            if (!box->mUsed) continue;
            field->mGroups[g].mHalf = box->mHalf;
            field->mGroups[g].mCount = box->mCount;
            field->mGroups[g].mPos.x = box->mPos.x;
            field->mGroups[g].mPos.y = box->mPos.y;
            field->mGroups[g].mPos.z = box->mPos.z;
            field->mGroups[g].mIsBox = true;
            field->mCount += field->mGroups[g].mCount;
            field->mGroups[g].mSpeedFrom = box->mSpeedFrom;
            field->mGroups[g].mSpeedTo = box->mSpeedTo;
            field->mGroups[g].mSpinFrom = box->mSpinFrom;
            field->mGroups[g].mSpinTo = box->mSpinTo;
            field->mGroups[g].mScaleFrom = box->mScaleFrom;
            field->mGroups[g].mScaleTo = box->mScaleTo;
            field->mGroups[g].mMines = box->mMines;
            field->mGroups[g].mFlag = FlagNumber(box->mFlag);
            field->mGroups[g].mFollowTurn = kRadian * box->mFollowTurn;
            field->mGroups[g].mFollowSq = box->mFollow * box->mFollow;
            g++;
        }
    } else {
        RocksDelete();
        return;
    }
    if (field->mCount) {
        field->mCount += 400;           // room for the parts of broken ones
        fn_7FC9B3CC(field);
        RaysAddGround(reinterpret_cast<GroundRay>(RocksTraceThin), reinterpret_cast<GroundSphereRay>(RocksTrace));
        fn_7FC9B38C();
        field->mTracing = true;
    }
}

void fn_7FC9B38C() {
    if (gRocks && gRocks->mCount) WorldDummySetHandler(RocksHit);
}

void fn_7FC9B3CC(RockField* field) {
    field->mRocks = static_cast<Rock*>(HeapAlloc(field->mCount * sizeof(Rock), 0));
    if (!field->mRocks) {
        RocksDelete();
        return;
    }
    field->mMotions = static_cast<RockMotion*>(HeapAlloc(field->mCount * sizeof(RockMotion), 0));
    if (!field->mMotions) {
        RocksDelete();
        return;
    }
    fn_7FC9B44C(field);
}

static inline f32 Cube(f32 x) { return x * x * x; }

// By Newton's method.
static inline f32 CubeRoot(f32 x, s32 steps) {
    f32 root = 0.4f * fn_7FC8E954(x);
    for (s32 i = 0; i < steps; i++) root -= (Cube(root) - x) / (3.0f * root * root);
    return root;
}

static inline Rock* Rocks() { return gRocks->mRocks; }
static inline RockMotion* Motions() { return gRocks->mMotions; }
static inline bool Chance() { return (Random() & 0xFF) < 0x80; }

void fn_7FC9B44C(RockField* field) {
    s32 i;
    for (i = 0; i < field->mCount; i++) Rocks()[i].mState = Rock::kFree;
    RockTreeOpen(field->mCount);

    s32 kind;
    s32 change;
    s32 g;
    s32 first = 0;
    s32 n;
    u8 turn = 0;
    f32 apart, x, y, z, wide, high;
    for (g = 0; g < field->mNumGroups; g++) {
        if (!field->mGroups[g].mMines) {
            kind = 0;
            change = field->mGroups[g].mCount / field->mNumKinds;
            if (kind == field->mMineKind) kind = 1;
            if (kind >= field->mNumKinds) kind = 0;
        } else {
            kind = field->mMineKind;
            apart = CubeRoot(field->mGroups[g].mHalf.z * (field->mGroups[g].mHalf.x * field->mGroups[g].mHalf.y) /
                             field->mGroups[g].mCount, 10);
            x = y = z = 0.0f;
            wide = field->mGroups[g].mHalf.x / apart;
            high = field->mGroups[g].mHalf.y / apart;
        }
        for (i = 0; i < field->mGroups[g].mCount; i++) {
            n = i + first;
            if (!field->mGroups[g].mMines) {
                Rocks()[n].mPos.x =
                    field->mGroups[g].mPos.x + RandomFloatRange(-field->mGroups[g].mHalf.x, field->mGroups[g].mHalf.x);
                Rocks()[n].mPos.y =
                    field->mGroups[g].mPos.y + RandomFloatRange(-field->mGroups[g].mHalf.y, field->mGroups[g].mHalf.y);
                Rocks()[n].mPos.z =
                    field->mGroups[g].mPos.z + RandomFloatRange(-field->mGroups[g].mHalf.z, field->mGroups[g].mHalf.z);
            } else {
                Rocks()[n].mPos.x = field->mGroups[g].mPos.x + x * apart;
                Rocks()[n].mPos.y = field->mGroups[g].mPos.y + y * apart;
                Rocks()[n].mPos.z = field->mGroups[g].mPos.z + z * apart;
                y += 1.0f;
                if (y >= high) {
                    y = 0.0f;
                    x += 1.0f;
                    if (x >= wide) {
                        x = 0.0f;
                        z += 1.0f;
                    }
                }
            }

            Motions()[n].mSpeed.x = RandomFloatRange(field->mGroups[g].mSpeedFrom, field->mGroups[g].mSpeedTo);
            if (Chance()) Motions()[n].mSpeed.x = -Motions()[n].mSpeed.x;
            Motions()[n].mSpeed.y = RandomFloatRange(field->mGroups[g].mSpeedFrom, field->mGroups[g].mSpeedTo);
            if (Chance()) Motions()[n].mSpeed.y = -Motions()[n].mSpeed.y;
            Motions()[n].mSpeed.z = RandomFloatRange(field->mGroups[g].mSpeedFrom, field->mGroups[g].mSpeedTo);
            if (Chance()) Motions()[n].mSpeed.z = -Motions()[n].mSpeed.z;
            Rocks()[n].mInView = false;
            Motions()[n].mLength = fn_7FC90A9C(&Motions()[n].mSpeed);

            // Not quite 1 long: the roots are missing.
            Motions()[n].mSpinAxis.x = RandomFloatRange(0.0f, 1.0f);
            Motions()[n].mSpinAxis.y =
                RandomFloatRange(0.0f, 1.0f) * (1.0f - Motions()[n].mSpinAxis.x * Motions()[n].mSpinAxis.x);
            Motions()[n].mSpinAxis.z = 1.0f - Motions()[n].mSpinAxis.x * Motions()[n].mSpinAxis.x -
                                              Motions()[n].mSpinAxis.y * Motions()[n].mSpinAxis.y;
            if (Chance()) Motions()[n].mSpinAxis.x = -Motions()[n].mSpinAxis.x;
            if (Chance()) Motions()[n].mSpinAxis.y = -Motions()[n].mSpinAxis.y;
            if (Chance()) Motions()[n].mSpinAxis.z = -Motions()[n].mSpinAxis.z;
            Motions()[n].mAxisZ.x = 0.0f;
            Motions()[n].mAxisZ.y = 0.0f;
            Motions()[n].mAxisZ.z = 1.0f;
            Motions()[n].mAxisY.x = 0.0f;
            Motions()[n].mAxisY.y = 1.0f;
            Motions()[n].mAxisY.z = 0.0f;
            Motions()[n].mAxisX.x = 1.0f;
            Motions()[n].mAxisX.y = 0.0f;
            Motions()[n].mAxisX.z = 0.0f;
            Motions()[n].mSpin =
                RandomFloatRange(field->mGroups[g].mSpinFrom / kFrames, field->mGroups[g].mSpinTo / kFrames);

            Rocks()[n].mState = Rock::kThere;
            if (!field->mGroups[g].mMines)
                Rocks()[n].mKind = kind;
            else
                Rocks()[n].mKind = field->mMineKind;
            Rocks()[n].mAlpha = 255;
            Rocks()[n].mScale = RandomFloatRange(field->mGroups[g].mScaleFrom, field->mGroups[g].mScaleTo);
            Motions()[n].mHealth = field->mKinds[Rocks()[n].mKind].mHealth[0];
            if (!field->mGroups[g].mMines)
                Motions()[n].mSize = 0;
            else
                Motions()[n].mSize = RockMotion::kSmallest;
            Motions()[n].mTurn = turn;
            Motions()[n].mGroup = g;
            if (turn == RockField::kNumTurns - 1)
                turn = 0;
            else
                turn++;
            RockTreeAdd(n, &Rocks()[n].mPos,
                        Rocks()[n].mScale * field->mKinds[Rocks()[n].mKind].mSizes.mRadius);

            if (!field->mGroups[g].mMines && i >= change) {
                kind++;
                change += field->mGroups[g].mCount / field->mNumKinds;
                if (kind >= field->mNumKinds) kind = 0;
                if (kind == field->mMineKind) kind++;
                if (kind >= field->mNumKinds) kind = 0;
            }
        }
        first += i;
    }
    RockTreePack();
}

void fn_7FC9BD04(f32 dt) {
    if (gRocks) fn_7FC9BD30(gRocks, dt);
}

void fn_7FC9BD30(RockField* field, f32 dt) {
    if (field->mReset) {
        field->mReset = false;
        RockTreeClose();
        fn_7FC9B44C(field);
    }
    Craft* craft = gCraftManager.mCraft;
    if (craft->mState == kCraftDead) field->mReset = true;
    Mtx34 toCraft;
    PlacementMatrix(&craft->mPlace, &toCraft);
    fn_7FC9025C(&toCraft, &toCraft);
    const u8 turn = field->mTurn & 0xF;
    const f32 longTime = 64.0f * dt;

    for (s32 i = 0; i < field->mCount; i++) {
        if (gRocks->mRocks[i].mState == Rock::kThere) {
            if (gRocks->mRocks[i].mInView) {
                Vec4 spin;
                fn_7FC8EAD4(&spin, &gRocks->mMotions[i].mSpinAxis, kFrames * (dt * gRocks->mMotions[i].mSpin));
                fn_7FC8E9E0(&gRocks->mMotions[i].mAxisZ, &gRocks->mMotions[i].mAxisZ, &spin);
                fn_7FC8E9E0(&gRocks->mMotions[i].mAxisY, &gRocks->mMotions[i].mAxisY, &spin);
                fn_7FC8FC40(&gRocks->mMotions[i].mAxisX, &gRocks->mMotions[i].mAxisY, &gRocks->mMotions[i].mAxisZ);

                Vec3 toPlayer;
                VecSub(&toPlayer, &craft->mPlace.mPos, &gRocks->mRocks[i].mPos);
                const f32 distanceSq = VecLengthSq(&toPlayer);
                const Rock* rock = &gRocks->mRocks[i];
                if (field->mMineKind == rock->mKind && distanceSq < field->mMineRangeSq) {
                    const f32 radius = rock->mScale * field->mKinds[rock->mKind].mSizes.mRadius;
                    fn_7FC7C718(kNoObject, &rock->mPos, true, true, radius, radius, 2.0f + RandomFloatUpTo(0.5f));
                    fn_7FD50E00(&gRocks->mRocks[i].mPos, kSoundMine, 0xFFFF);
                    RockTreeRemove(i);
                    gRocks->mRocks[i].mState = Rock::kFree;
                    HitInfo hit;
                    HitClear(&hit);
                    hit.mAmount = field->mMineDamage;
                    Vec3 dir;               // made for hit.mDirection, but never put there
                    if (fn_7FC90DE4(&dir, &toPlayer) < 0.9f) {
                        dir.x = 0.0f;
                        dir.y = 0.0f;
                        dir.z = 1.0f;
                    }
                    HitObject(&hit, reinterpret_cast<WObject*>(craft));
                    continue;
                }

                // It turns to the player, a little each frame; most kinds only while they are in front.
                if (field->mKinds[gRocks->mRocks[i].mKind].mFlags & 1 ||
                    toCraft.m[2][3] + (toCraft.m[2][2] * gRocks->mRocks[i].mPos.z +
                                       (toCraft.m[2][0] * gRocks->mRocks[i].mPos.x +
                                        toCraft.m[2][1] * gRocks->mRocks[i].mPos.y)) > 500.0f) {
                    Vec3 axis, dir;
                    const f32 speed = fn_7FC90DE4(&dir, &gRocks->mMotions[i].mSpeed);
                    if (speed != 0.0f && fn_7FC90D50(&toPlayer) > 0.0f) {
                        fn_7FC8FC40(&axis, &dir, &toPlayer);
                        f32 angle = fn_7FC8DE10(VecDot(&dir, &toPlayer));
                        f32 close = 0.00008726646f * fn_7FC8E954(distanceSq);
                        if (close > 0.7853982f)
                            close = 0.7853982f;
                        else if (close < 0.034906585f)
                            close = 0.034906585f;
                        if (angle < close && angle > -close) angle = 0.0f;
                        f32 most = field->mGroups[gRocks->mMotions[i].mGroup].mFollowTurn;
                        most = gObjectDelta * most;
                        if (FAbs(angle) < most)
                            most = angle;
                        else if (angle < 0.0f)
                            most = -most;
                        angle = most;
                        Vec4 rotation;
                        fn_7FC8EBB0(&rotation, &axis, angle);
                        fn_7FC8E9E0(&dir, &dir, &rotation);
                        VecScale(&gRocks->mMotions[i].mSpeed, &dir, speed);
                    }
                }

                // Every 16th frame each of them looks whether it meets another one.
                if (turn == gRocks->mMotions[i].mTurn >> 2) {
                    Vec3 dir;
                    f32 speed = fn_7FC90DE4(&dir, &gRocks->mMotions[i].mSpeed);
                    if (speed < 0.9f) {
                        dir.x = 0.0f;
                        dir.y = 0.0f;
                        dir.z = 1.0f;
                        speed = 1.0f;
                    }
                    field->mTraced = i;
                    RayHit hit;
                    if (RocksTrace(&gRocks->mRocks[i].mPos, &dir, speed * dt, 8, &hit,
                                   0.9f * (gRocks->mRocks[i].mScale *
                                           field->mKinds[gRocks->mRocks[i].mKind].mSizes.mRadius))) {
                        // They bounce like balls along the line between them, but take only half the change, and spin.
                        s32 numbers[2];
                        f32 masses[2];
                        f32 speeds[2];
                        f32 after[2];
                        Vec3 way;
                        s32 k;
                        numbers[0] = i;
                        numbers[1] = hit.x5c_;
                        VecSub(&way, &gRocks->mRocks[hit.x5c_].mPos, &gRocks->mRocks[i].mPos);
                        fn_7FC90D50(&way);
                        for (k = 0; k < 2; k++) {
                            masses[k] = gRocks->mRocks[numbers[k]].mScale *
                                        field->mKinds[gRocks->mRocks[numbers[k]].mKind].mSizes.mRadius;
                            masses[k] = masses[k] * (masses[k] * masses[k]);
                            f32 along = VecDot(&gRocks->mMotions[numbers[k]].mSpeed, &way);
                            const f32 length = fn_7FC90A9C(&gRocks->mMotions[numbers[k]].mSpeed);
                            if (length > 0.01f) along /= length;
                            speeds[k] = along * fn_7FC90A9C(&gRocks->mMotions[numbers[k]].mSpeed);
                        }

                        s32 parting = false;
                        if (speeds[0] > 0.0f && speeds[1] > 0.0f && speeds[0] < speeds[1]) parting = true;
                        if (speeds[0] < 0.0f && speeds[1] < 0.0f && speeds[0] < speeds[1]) parting = true;
                        if (speeds[0] < 0.0f && speeds[1] > 0.0f) parting = true;
                        if (!parting) {
                            after[0] = speeds[0] * (masses[0] - masses[1]) / (masses[0] + masses[1]) +
                                       speeds[1] * (2.0f * masses[1]) / (masses[0] + masses[1]);
                            after[1] = speeds[1] * (masses[1] - masses[0]) / (masses[0] + masses[1]) +
                                       speeds[0] * (2.0f * masses[0]) / (masses[0] + masses[1]);
                            Vec3 change[2];
                            VecScale(&change[0], &way, 0.5f * (after[0] - speeds[0]));
                            VecScale(&change[1], &way, 0.5f * (after[1] - speeds[1]));
                            VecAdd(&gRocks->mMotions[numbers[0]].mSpeed, &gRocks->mMotions[numbers[0]].mSpeed,
                                   &change[0]);
                            VecAdd(&gRocks->mMotions[numbers[1]].mSpeed, &gRocks->mMotions[numbers[1]].mSpeed,
                                   &change[1]);
                            Motions()[numbers[0]].mLength = fn_7FC90A9C(&Motions()[numbers[0]].mSpeed);
                            Motions()[numbers[1]].mLength = fn_7FC90A9C(&Motions()[numbers[1]].mSpeed);

                            for (k = 0; k < 2; k++) {
                                const s32 other = k ^ 1;
                                Vec3 axis;
                                Vec4 push, spin;
                                fn_7FC8FC40(&axis, &way, &gRocks->mMotions[numbers[other]].mSpeed);
                                f32 degrees = 0.01f * masses[other] / masses[k] * fn_7FC90A9C(&axis);
                                if (degrees > 2.0f) degrees = 2.0f;
                                fn_7FC8EAD4(&push, &axis, degrees);
                                fn_7FC8EAD4(&spin, &gRocks->mMotions[numbers[k]].mSpinAxis,
                                            gRocks->mMotions[numbers[k]].mSpin);
                                fn_7FC8EE7C(&push, &push, &spin);
                                Motions()[numbers[k]].mSpin =
                                    57.29578f * fn_7FC8F59C(&Motions()[numbers[k]].mSpinAxis, &push);
                                if (gRocks->mMotions[numbers[k]].mSpin > 3.0f) Motions()[numbers[k]].mSpin = 3.0f;
                                VecNeg(&way, &way);
                            }
                            fn_7FD51370(kSoundRocksMeet, &gRocks->mRocks[i].mPos, 0);
                        }
                    }
                }

                if (distanceSq < field->mGroups[gRocks->mMotions[i].mGroup].mFollowSq) {
                    VecAddScaled(&gRocks->mRocks[i].mPos, &gRocks->mRocks[i].mPos, &gRocks->mMotions[i].mSpeed, dt);
                    if (gRocks->mRocks[i].mPos.x > kSpace || gRocks->mRocks[i].mPos.x < -kSpace)
                        gRocks->mMotions[i].mSpeed.x = -gRocks->mMotions[i].mSpeed.x;
                    if (gRocks->mRocks[i].mPos.y > kSpace || gRocks->mRocks[i].mPos.y < -kSpace)
                        gRocks->mMotions[i].mSpeed.y = -gRocks->mMotions[i].mSpeed.y;
                    if (gRocks->mRocks[i].mPos.z > kSpace || gRocks->mRocks[i].mPos.z < -kSpace)
                        gRocks->mMotions[i].mSpeed.z = -gRocks->mMotions[i].mSpeed.z;
                    RockTreeMove(i);
                }
                if (gRocks->mRocks[i].mAlpha != 255) {
                    s32 alpha = gRocks->mRocks[i].mAlpha + static_cast<s32>(255.0f * dt);
                    if (alpha > 255) alpha = 255;
                    gRocks->mRocks[i].mAlpha = alpha;
                }
            } else if (field->mTurn == gRocks->mMotions[i].mTurn) {
                Vec3 toPlayer;
                VecSub(&toPlayer, &craft->mPlace.mPos, &gRocks->mRocks[i].mPos);
                const f32 distanceSq = VecLengthSq(&toPlayer);
                if (distanceSq < 9000000.0f) {
                    Vec3 axis, dir;
                    const f32 speed = fn_7FC90DE4(&dir, &gRocks->mMotions[i].mSpeed);
                    if (speed != 0.0f && fn_7FC90D50(&toPlayer) > 0.0f) {
                        fn_7FC8FC40(&axis, &dir, &toPlayer);
                        f32 angle = fn_7FC8DE10(VecDot(&dir, &toPlayer));
                        if (angle < 0.6981317f && angle > -0.6981317f) angle = 0.0f;
                        const f32 most = longTime * field->mGroups[gRocks->mMotions[i].mGroup].mFollowTurn;
                        angle = FAbs(angle) < most ? angle : angle < 0.0f ? -most : most;
                        Vec4 rotation;
                        fn_7FC8EBB0(&rotation, &axis, angle);
                        fn_7FC8E9E0(&dir, &dir, &rotation);
                        VecScale(&gRocks->mMotions[i].mSpeed, &dir, speed);
                    }
                    if (distanceSq < field->mGroups[gRocks->mMotions[i].mGroup].mFollowSq) {
                        VecAddScaled(&gRocks->mRocks[i].mPos, &gRocks->mRocks[i].mPos, &gRocks->mMotions[i].mSpeed,
                                     longTime);
                        if (gRocks->mRocks[i].mPos.x > kSpace || gRocks->mRocks[i].mPos.x < -kSpace)
                            gRocks->mMotions[i].mSpeed.x = -gRocks->mMotions[i].mSpeed.x;
                        if (gRocks->mRocks[i].mPos.y > kSpace || gRocks->mRocks[i].mPos.y < -kSpace)
                            gRocks->mMotions[i].mSpeed.y = -gRocks->mMotions[i].mSpeed.y;
                        if (gRocks->mRocks[i].mPos.z > kSpace || gRocks->mRocks[i].mPos.z < -kSpace)
                            gRocks->mMotions[i].mSpeed.z = -gRocks->mMotions[i].mSpeed.z;
                        RockTreeMove(i);
                    }
                }
            }
        } else if (gRocks->mRocks[i].mState == Rock::kWaiting) {
            const s32 flag = field->mGroups[gRocks->mMotions[i].mGroup].mFlag;
            if (flag > 0 && TestFlag(flag)) gRocks->mRocks[i].mState = Rock::kThere;
        }
    }
    field->mTraced = -1;
    if (field->mTurn == RockField::kNumTurns - 1)
        field->mTurn = 0;
    else
        field->mTurn++;
}
