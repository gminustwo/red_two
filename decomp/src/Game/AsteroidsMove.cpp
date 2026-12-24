#include "Engine/Math.hpp"
#include "Engine/PointLights.hpp"
#include "Game/AiMoving.hpp"
#include "Game/Asteroids.hpp"
#include "Game/CraftCamera.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayCast.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

// The asteroids while the level runs. Their loader (7FC9FCB4 to 7FCA10D0) stands before this in the same source file.

const f32 kCellSize = 240.0f;
const f32 kPast = 120.0f;               // the camera is in another cell when it is this far from the middle of its own
const f32 kNearest = -240.0f;           // depths: from here on the model is all there
const f32 kModels = -300.0f;            // the last ones that are drawn as models
const f32 kPointsFull = -400.0f;        // the last points that are all there
const f32 kPoints = -600.0f;            // the last points

struct WObject;

static inline s16 CellNumber(const Asteroids* field, const AsteroidPlace* cell) { return cell->z + cell->y * 5 + cell->x * 25; }

void AsteroidsUpdate(f32 dt) {
    if (gAsteroids) AsteroidsMove(gAsteroids, dt);
}

void AsteroidsMove(Asteroids* field, f32 dt) {
    int i, cell;
    s32 counts[10];         // of what is left of a test: nothing reads them
    for (long n = 0; n < 10; n++) counts[n] = 0;
    for (cell = 0; cell < Asteroids::kNumCells; cell++) {
        if (!field->mCells[cell].mInView) continue;
        for (i = cell * field->mCellSize; i < cell * field->mCellSize + field->mCells[cell].mCount; i++) {
            counts[0]++;
            if (!field->mRocks[i].mState) continue;
            counts[1]++;
            if (!field->mRocks[i].mInView) continue;
            counts[2]++;
            if (field->mRocks[i].mState == Asteroid::kModel) {
                counts[3]++;
                Vec4 turn;
                fn_7FC8EAD4(&turn, &field->mMoves[i].mAxis, 59.94f * (dt * field->mMoves[i].mTurnSpeed));
                fn_7FC8EE7C(&field->mMoves[i].mTurn, &field->mMoves[i].mTurn, &turn);
                if (cell == field->mMiddleCell) AsteroidBounce(field, i, dt);
            }
            VecAddScaled(&field->mRocks[i].mPos, &field->mRocks[i].mPos, &field->mMoves[i].mSpeed, dt);
        }
    }
}

void AsteroidBounce(Asteroids* field, s32 rock, f32 dt) {
    RayHit hit;
    const u32 kinds[2] = {1, 8};
    Vec3 dir, out;
    f32 speed = fn_7FC90DE4(&dir, &field->mMoves[rock].mSpeed);
    if (speed < 0.001f) {
        speed = 0.001f;
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 1.0f;
    }
    if (!RayCast(&field->mRocks[rock].mPos, &dir, 14, &hit, kinds, 2, nullptr, 0, speed * dt,
                 field->mKinds[field->mRocks[rock].mKind].mRadius))
        return;
    AiBounce(&field->mRocks[rock].mPos, &dir, &hit, &out);
    if (hit.mObject != 0xFFFFFFFF) {
        const WObject* object = ObjectById(hit.mObject);
        f32 side = 1.0f - FAbs(VecDot(&dir, &out));
        if (side < 0.0f) {
            side = 0.0f;
        } else if (side > 1.0f) {
            side = 1.0f;
        }
        if (0.0f != speed) {
            f32 times = object->mPlace.x3c_ / speed;
            if (times > 1.0f) {
                if (times < 2.0f) times = 2.0f;
                field->mMoves[rock].mTurnSpeed += (times - 1.0f) * side * field->mMoves[rock].mTurnSpeed;
            }
            if (field->mMoves[rock].mTurnSpeed < 5.2359877f) {
                field->mMoves[rock].mTurnSpeed = 5.2359877f;
            } else if (field->mMoves[rock].mTurnSpeed > 8.726646f) {
                field->mMoves[rock].mTurnSpeed = 8.726646f;
            }
        }
        if (object->mPlace.x3c_ > speed) speed += 0.2f * (side * (object->mPlace.x3c_ - speed));
    }
    VecScale(&field->mMoves[rock].mSpeed, &out, speed);
    if ((Random() & 0xFF) < 85) {
        field->mMoves[rock].mAxis.x = -field->mMoves[rock].mAxis.x;
    } else if ((Random() & 0xFF) < 127) {
        field->mMoves[rock].mAxis.y = -field->mMoves[rock].mAxis.y;
    } else {
        field->mMoves[rock].mAxis.z = -field->mMoves[rock].mAxis.z;
    }
}

void AsteroidsDraw(Camera* camera) {
    if (gAsteroids) AsteroidsDrawField(gAsteroids, camera);
}

void AsteroidsDrawField(Asteroids* field, Camera* camera) {
    int i; s32 numPoints; int cell; f32 closer; f32 depth;
    AsteroidsFollow(field, &camera->mPlace.mPos);
    s32 counts[10];         // of what is left of a test
    for (long n = 0; n < 10; n++) counts[n] = 0;
    // The game's own mistake: the first angle is not turned into radians.
    const f32 wide = fn_80053800(0.5f * camera->mFovX);
    const f32 high = fn_80053800(0.008726646f * camera->mFovY);
    numPoints = 0;
    closer = InCockpit() ? -10.0f : 0.0f;         // drops what is that close
    for (cell = 0; cell < Asteroids::kNumCells; cell++) {
        Vec3 middle;
        fn_7FC8F9F0(&middle, &camera->mWorld, &field->mCells[cell].mCenter);
        field->mCells[cell].mInView = false;
        if (middle.z >= kCellSize) continue;
        if (middle.x > 0.0f) {
            middle.x -= kCellSize;
            if (middle.x < 0.0f) middle.x = 0.0f;
        } else {
            middle.x += kCellSize;
            if (middle.x > 0.0f) middle.x = 0.0f;
        }
        if (FAbs(middle.x / middle.z) > wide) continue;
        if (middle.y > 0.0f) {
            middle.y -= kCellSize;
            if (middle.y < 0.0f) middle.y = 0.0f;
        } else {
            middle.y += kCellSize;
            if (middle.y > 0.0f) middle.y = 0.0f;
        }
        if (FAbs(middle.y / middle.z) > high) continue;
        field->mCells[cell].mInView = true;
        counts[4]++;
        for (i = cell * field->mCellSize; i < cell * field->mCellSize + field->mCells[cell].mCount; i++) {
            Mtx34 m, view;
            if (!field->mRocks[i].mState) continue;
            counts[0]++;
            field->mRocks[i].mInView = false;
            m.m[0][3] = field->mRocks[i].mPos.x;
            m.m[1][3] = field->mRocks[i].mPos.y;
            m.m[2][3] = field->mRocks[i].mPos.z;
            view.m[2][3] = camera->mWorld.m[2][0] * m.m[0][3] + camera->mWorld.m[2][1] * m.m[1][3] + camera->mWorld.m[2][2] * m.m[2][3] +
                           camera->mWorld.m[2][3];
            if (view.m[2][3] >= closer + field->mKinds[field->mRocks[i].mKind].mRadius) continue;
            counts[1]++;
            view.m[0][3] = camera->mWorld.m[0][0] * m.m[0][3] + camera->mWorld.m[0][1] * m.m[1][3] + camera->mWorld.m[0][2] * m.m[2][3] +
                           camera->mWorld.m[0][3];
            depth = view.m[2][3];
            f32 side;
            if (view.m[0][3] > 0.0f) {
                side = view.m[0][3] - field->mKinds[field->mRocks[i].mKind].mRadius;
                if (side < 0.0f) side = 0.0f;
            } else {
                side = view.m[0][3] + field->mKinds[field->mRocks[i].mKind].mRadius;
                if (side > 0.0f) side = 0.0f;
            }
            if (FAbs(side / depth) > wide) continue;
            counts[2]++;
            view.m[1][3] = camera->mWorld.m[1][0] * m.m[0][3] + camera->mWorld.m[1][1] * m.m[1][3] + camera->mWorld.m[1][2] * m.m[2][3] +
                           camera->mWorld.m[1][3];
            if (view.m[1][3] > 0.0f) {
                side = view.m[1][3] - field->mKinds[field->mRocks[i].mKind].mRadius;
                if (side < 0.0f) side = 0.0f;
            } else {
                side = view.m[1][3] + field->mKinds[field->mRocks[i].mKind].mRadius;
                if (side > 0.0f) side = 0.0f;
            }
            if (FAbs(side / depth) > high) continue;
            field->mRocks[i].mInView = true;
            if (depth >= kModels) {
                counts[3]++;
                u8 alpha;
                if (depth < kNearest) {
                    alpha = u8(255.0f * (depth - kModels) / 60.0f);
                } else {
                    alpha = 255;
                }
                fn_7FC8F304(&m, &field->mMoves[i].mTurn);
                for (int r = 0; r < 3; r++) {
                    for (int c = 0; c < 3; c++) {
                        view.m[r][c] = camera->mWorld.m[r][0] * m.m[0][c] + camera->mWorld.m[r][1] * m.m[1][c] +
                                       camera->mWorld.m[r][2] * m.m[2][c];
                    }
                }
                StaticModelSetAlpha(field->mKinds[field->mRocks[i].mKind].mModel, alpha);
                StaticModelDraw(field->mKinds[field->mRocks[i].mKind].mModel, &view, 0, 0x80);
                if (field->mRocks[i].mState == Asteroid::kPoint) field->mRocks[i].mState = Asteroid::kModel;
            } else {
                if (field->mRocks[i].mState == Asteroid::kModel) field->mRocks[i].mState = Asteroid::kPoint;
            }
            if (depth < kNearest) {
                counts[5]++;
                if (numPoints < Asteroids::kMaxPoints) {
                    field->mPoints[numPoints] = field->mRocks[i].mPos;
                    u8 alpha;
                    if (depth >= kPoints) {
                        if (depth < kPointsFull) {
                            { f32 part = 255.0f * (depth - kPoints); part /= 200.0f; alpha = u8(part); }
                        } else {
                            alpha = 255;
                        }
                    } else {
                        alpha = 0;
                    }
                    field->mPointAlphas[numPoints] = alpha;
                    numPoints++;
                }
            }
        }
    }
    if (counts[6]) LogPrintf("Error! not enough points!\n");
    if (numPoints) {
        Material material;
        MemClear(&material, sizeof(Material));
        material.mKind = 1;
        material.mFlags = 0x14000;
        GXColor* color = &material.mColor;
        color->r = 255;
        color->g = 255;
        color->b = 255;
        color->a = 255;
        fn_7FD34A78();
        fn_7FD2F168();
        fn_7FD34F94(&material, color, 1, nullptr, 0, 0, 0.0f);
        fn_800347C8(2, 0, 0, 1, 0, 0, 2);
        fn_8003785C(0);
        fn_8003777C(&camera->mWorld, 0);
        fn_800377E8(&camera->mWorld, 0);
        fn_800322F4();
        fn_80031E54(9, 3);
        fn_80031E54(10, 1);
        fn_80031E54(11, 1);
        fn_80032340(0, 9, 1, 4, 0);
        fn_80032340(0, 10, 0, 1, 6);
        fn_80032340(0, 11, 1, 5, 0);
        fn_800332EC(6, 0);
        fn_80032738(9, field->mPoints, sizeof(Vec3));
        fn_80037BB4(0);
        fn_80033130(0xB8, 0, numPoints);
        for (i = 0; i < numPoints; i++) {
            gGxFifo.mU16 = i;
            GXNormal3s8(0, 127, 0);
            GXColor4u8(255, 255, 255, field->mPointAlphas[i]);
        }
        fn_800347C8(2, 0, 0, 0, 0, 0, 2);
    }
}

s16 AsteroidCellNumber(const Asteroids* field, const AsteroidPlace* cell) { return cell->z + cell->y * 5 + cell->x * 25; }

void AsteroidsFollow(Asteroids* field, const Vec3* eye) {
    Vec3 way;
    int x, y, z;
    field->mMiddleCell = field->mMiddle.z + field->mMiddle.y * 5 + field->mMiddle.x * 25;
    VecSub(&way, eye, &field->mCells[field->mMiddleCell].mCenter);
    if (VecLengthSq(&way) > 115200.0f) {
        fn_7FCA09BC(field, eye);
        return;
    }
    if (eye->x > field->mCells[field->mMiddleCell].mCenter.x + kPast) {
        AsteroidPlace to, from;
        Vec3 middle;
        from.x = field->mMiddle.x + 2;
        if (from.x >= Asteroids::kWidth) from.x -= Asteroids::kWidth;
        field->mMiddle.x++;
        if (field->mMiddle.x == Asteroids::kWidth) field->mMiddle.x = 0;
        from.y = field->mMiddle.y - 2;
        if (from.y < 0) from.y += Asteroids::kWidth;
        from.z = field->mMiddle.z - 2;
        if (from.z < 0) from.z += Asteroids::kWidth;
        to.x = from.x + 1;
        if (to.x == Asteroids::kWidth) to.x = 0;
        to.y = from.y;
        to.z = from.z;
        s32 number = s16(from.z + from.y * 5 + from.x * 25);
        middle.x = field->mCells[number].mCenter.x + kCellSize;
        middle.y = field->mCells[number].mCenter.y;
        for (y = 0; y < Asteroids::kWidth; y++) {
            middle.z = field->mCells[number].mCenter.z;
            for (z = 0; z < Asteroids::kWidth; z++) {
                fn_7FCA0B34(field, CellNumber(field, &to), &middle);
                to.z++;
                if (to.z == Asteroids::kWidth) to.z = 0;
                middle.z += kCellSize;
            }
            to.y++;
            if (to.y == Asteroids::kWidth) to.y = 0;
            middle.y += kCellSize;
        }
    } else if (eye->x < field->mCells[field->mMiddleCell].mCenter.x - kPast) {
        AsteroidPlace to, from;
        Vec3 middle;
        from.x = field->mMiddle.x - 2;
        if (from.x < 0) from.x += Asteroids::kWidth;
        field->mMiddle.x--;
        if (field->mMiddle.x < 0) field->mMiddle.x = Asteroids::kWidth - 1;
        from.y = field->mMiddle.y - 2;
        if (from.y < 0) from.y += Asteroids::kWidth;
        from.z = field->mMiddle.z - 2;
        if (from.z < 0) from.z += Asteroids::kWidth;
        to.x = from.x - 1;
        if (to.x < 0) to.x = Asteroids::kWidth - 1;
        to.y = from.y;
        to.z = from.z;
        s32 number = s16(from.z + from.y * 5 + from.x * 25);
        middle.x = field->mCells[number].mCenter.x - kCellSize;
        middle.y = field->mCells[number].mCenter.y;
        for (y = 0; y < Asteroids::kWidth; y++) {
            middle.z = field->mCells[number].mCenter.z;
            for (z = 0; z < Asteroids::kWidth; z++) {
                fn_7FCA0B34(field, CellNumber(field, &to), &middle);
                to.z++;
                if (to.z == Asteroids::kWidth) to.z = 0;
                middle.z += kCellSize;
            }
            to.y++;
            if (to.y == Asteroids::kWidth) to.y = 0;
            middle.y += kCellSize;
        }
    } else if (eye->y > field->mCells[field->mMiddleCell].mCenter.y + kPast) {
        AsteroidPlace to, from;
        Vec3 middle;
        from.y = field->mMiddle.y + 2;
        if (from.y >= Asteroids::kWidth) from.y -= Asteroids::kWidth;
        field->mMiddle.y++;
        if (field->mMiddle.y == Asteroids::kWidth) field->mMiddle.y = 0;
        from.z = field->mMiddle.z - 2;
        if (from.z < 0) from.z += Asteroids::kWidth;
        from.x = field->mMiddle.x - 2;
        if (from.x < 0) from.x += Asteroids::kWidth;
        to.y = from.y + 1;
        if (to.y == Asteroids::kWidth) to.y = 0;
        to.z = from.z;
        to.x = from.x;
        s32 number = s16(from.z + from.y * 5 + from.x * 25);
        middle.y = field->mCells[number].mCenter.y + kCellSize;
        middle.x = field->mCells[number].mCenter.x;
        for (x = 0; x < Asteroids::kWidth; x++) {
            middle.z = field->mCells[number].mCenter.z;
            for (z = 0; z < Asteroids::kWidth; z++) {
                fn_7FCA0B34(field, CellNumber(field, &to), &middle);
                to.z++;
                if (to.z == Asteroids::kWidth) to.z = 0;
                middle.z += kCellSize;
            }
            to.x++;
            if (to.x == Asteroids::kWidth) to.x = 0;
            middle.x += kCellSize;
        }
    } else if (eye->y < field->mCells[field->mMiddleCell].mCenter.y - kPast) {
        AsteroidPlace to, from;
        Vec3 middle;
        from.y = field->mMiddle.y - 2;
        if (from.y < 0) from.y += Asteroids::kWidth;
        field->mMiddle.y--;
        if (field->mMiddle.y < 0) field->mMiddle.y = Asteroids::kWidth - 1;
        from.z = field->mMiddle.z - 2;
        if (from.z < 0) from.z += Asteroids::kWidth;
        from.x = field->mMiddle.x - 2;
        if (from.x < 0) from.x += Asteroids::kWidth;
        to.y = from.y - 1;
        if (to.y < 0) to.y = Asteroids::kWidth - 1;
        to.z = from.z;
        to.x = from.x;
        s32 number = s16(from.z + from.y * 5 + from.x * 25);
        middle.y = field->mCells[number].mCenter.y - kCellSize;
        middle.x = field->mCells[number].mCenter.x;
        for (x = 0; x < Asteroids::kWidth; x++) {
            middle.z = field->mCells[number].mCenter.z;
            for (z = 0; z < Asteroids::kWidth; z++) {
                fn_7FCA0B34(field, CellNumber(field, &to), &middle);
                to.z++;
                if (to.z == Asteroids::kWidth) to.z = 0;
                middle.z += kCellSize;
            }
            to.x++;
            if (to.x == Asteroids::kWidth) to.x = 0;
            middle.x += kCellSize;
        }
    } else if (eye->z > field->mCells[field->mMiddleCell].mCenter.z + kPast) {
        AsteroidPlace to, from;
        Vec3 middle;
        from.z = field->mMiddle.z + 2;
        if (from.z >= Asteroids::kWidth) from.z -= Asteroids::kWidth;
        field->mMiddle.z++;
        if (field->mMiddle.z == Asteroids::kWidth) field->mMiddle.z = 0;
        from.y = field->mMiddle.y - 2;
        if (from.y < 0) from.y += Asteroids::kWidth;
        from.x = field->mMiddle.x - 2;
        if (from.x < 0) from.x += Asteroids::kWidth;
        to.z = from.z + 1;
        if (to.z == Asteroids::kWidth) to.z = 0;
        to.y = from.y;
        to.x = from.x;
        s32 number = s16(from.z + from.y * 5 + from.x * 25);
        middle.z = field->mCells[number].mCenter.z + kCellSize;
        middle.x = field->mCells[number].mCenter.x;
        for (x = 0; x < Asteroids::kWidth; x++) {
            middle.y = field->mCells[number].mCenter.y;
            for (y = 0; y < Asteroids::kWidth; y++) {
                fn_7FCA0B34(field, CellNumber(field, &to), &middle);
                to.y++;
                if (to.y == Asteroids::kWidth) to.y = 0;
                middle.y += kCellSize;
            }
            to.x++;
            if (to.x == Asteroids::kWidth) to.x = 0;
            middle.x += kCellSize;
        }
    } else if (eye->z < field->mCells[field->mMiddleCell].mCenter.z - kPast) {
        AsteroidPlace to, from;
        Vec3 middle;
        from.z = field->mMiddle.z - 2;
        if (from.z < 0) from.z += Asteroids::kWidth;
        field->mMiddle.z--;
        if (field->mMiddle.z < 0) field->mMiddle.z = Asteroids::kWidth - 1;
        from.y = field->mMiddle.y - 2;
        if (from.y < 0) from.y += Asteroids::kWidth;
        from.x = field->mMiddle.x - 2;
        if (from.x < 0) from.x += Asteroids::kWidth;
        to.z = from.z - 1;
        if (to.z < 0) to.z = Asteroids::kWidth - 1;
        to.y = from.y;
        to.x = from.x;
        s32 number = s16(from.z + from.y * 5 + from.x * 25);
        middle.z = field->mCells[number].mCenter.z - kCellSize;
        middle.x = field->mCells[number].mCenter.x;
        for (x = 0; x < Asteroids::kWidth; x++) {
            middle.y = field->mCells[number].mCenter.y;
            for (y = 0; y < Asteroids::kWidth; y++) {
                fn_7FCA0B34(field, CellNumber(field, &to), &middle);
                to.y++;
                if (to.y == Asteroids::kWidth) to.y = 0;
                middle.y += kCellSize;
            }
            to.x++;
            if (to.x == Asteroids::kWidth) to.x = 0;
            middle.x += kCellSize;
        }
    }
}

void AsteroidsFree() {
    if (gAsteroids) AsteroidsDestroy(gAsteroids, 1);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
Asteroids* AsteroidsDestroy(Asteroids* field, s16 kind) {
    if (field) {
        if (field->mRocks) HeapFree(field->mRocks);
        if (field->mMoves) HeapFree(field->mMoves);
        if (field->mKinds) {
            for (int i = 0; i < field->mNumKinds; i++) {
                if (field->mKinds[i].mModel) StaticModelDelete(field->mKinds[i].mModel);
            }
            HeapFree(field->mKinds);
        }
        if (field->mCells) HeapFree(field->mCells);
        if (field->mAreas) HeapFree(field->mAreas);
        if (field->mPoints) HeapFree(field->mPoints);
        if (field->mPointAlphas) HeapFree(field->mPointAlphas);
        gAsteroids = nullptr;
        if (kind > 0) MemDelete(field);
    }
    return field;
}
