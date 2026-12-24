#include "Engine/HeightSurface.hpp"

#include "Engine/Material.hpp"
#include "Engine/MaterialStages.hpp"
#include "Engine/TextureCache.hpp"
#include "Engine/Math.hpp"
#include "Engine/Reflection.hpp"
#include "Engine/TerrainShading.hpp"
#include "Game/CameraView.hpp"
#include "Game/Game.hpp"
#include "Game/GroundMarks.hpp"
#include "Game/HeightRay.hpp"
#include "Sdk/GX.hpp"
#include "System/Random.hpp"

#define AT_LEAST(a, b) ((a) >= (b) ? (a) : (b))
#define AT_MOST(a, b) ((a) <= (b) ? (a) : (b))
#define CLAMP(x, low, high) ((x) < (low) ? (low) : (x) > (high) ? (high) : (x))

extern f32 lbl_80095FC4;                // how much the normals grow
extern Color lbl_80093DA0;              // the last color of the ground, gray at first


enum { kCompressed = 14 };              // a texture format: blocks of two colors and what is between them

#ifdef __MWERKS__
HeightTerrains gHeightTerrains;         // Engine/HeightTerrain.cpp has them; one file in the original
HeightWalk gHeightWalk;
#endif

void HeightTexturesStart(const HeightTerrain* terrain) {
    fn_7FD40B10(1);
    fn_7FD2F96C();
    gHeightTerrains.mSetTextures[0] = gHeightTerrains.mSetTextures[1] = gHeightTerrains.mSetTextures[2] = -1;
    gHeightTerrains.mSetCount = gHeightTerrains.mSetNear = gHeightTerrains.mSetFar = gHeightTerrains.mSetNext =
        gHeightTerrains.mSet150 = -1;
    gHeightTerrains.mSetMatrices[0] = gHeightTerrains.mSetMatrices[1] = gHeightTerrains.mSetMatrices[2] =
        gHeightTerrains.mSetMatrices[3] = -1;
    gHeightTerrains.mSetBlend = false;
    for (s32 i = 0; i < terrain->mNumTextures; i++) {
        fn_80037898(reinterpret_cast<const Mtx34*>(&gHeightTerrains.mMatrices[i]), HeightMatrixId(i), 1);
    }
}

void HeightTexturesEnd() {
    fn_7FD40B10(0);
    fn_7FD34C0C();
}

void HeightSetLook(const HeightTerrain* terrain, const HeightItem* item, u32 look, bool near, bool far, bool next) {
    const s32 first = (look & 0xF0) >> 4;
    const s32 second = (look & 0xF00) >> 8;
    const s32 third = (look & 0xF000) >> 12;
    switch (look & 3) {
        case 1:
            HeightSetCount(1, terrain, item, near, far, next);
            HeightEndBlend();
            HeightSetTexture(0, gHeightTerrains.mLookTextures[first]);
            HeightSetMatrix(0, first);
            gHeightTerrains.mSetMatrices[1] = gHeightTerrains.mSetMatrices[2] = gHeightTerrains.mSetMatrices[3] = -1;
            break;
        case 2:
            HeightSetCount(2, terrain, item, near, far, next);
            if (first == gHeightTerrains.mBlendLook || second == gHeightTerrains.mBlendLook) {
                HeightSetBlend(gHeightTerrains.mBlendLook, look);
            } else {
                HeightEndBlend();
            }
            HeightSetMatrix(0, first);
            HeightSetMatrix(1, second);
            HeightSetMatrix(2, terrain->mNumTextures);
            gHeightTerrains.mSetMatrices[3] = -1;
            HeightSetTexture(0, gHeightTerrains.mLookTextures[first]);
            HeightSetTexture(1, gHeightTerrains.mLookTextures[second]);
            break;
        case 3:
            HeightSetCount(3, terrain, item, near, far, next);
            HeightEndBlend();
            HeightSetMatrix(0, first);
            HeightSetMatrix(1, second);
            HeightSetMatrix(2, third);
            HeightSetMatrix(3, terrain->mNumTextures);
            HeightSetTexture(0, gHeightTerrains.mLookTextures[first]);
            HeightSetTexture(1, gHeightTerrains.mLookTextures[second]);
            HeightSetTexture(2, gHeightTerrains.mLookTextures[third]);
            break;
    }
}

void HeightSetCount(s32 count, const HeightTerrain* terrain, const HeightItem* item, bool near, bool far, bool next) {
    const u8 r29 = gHeightTerrains.x150_;
    if (!gHeightTerrains.x10b_) near = false;
    if (!gHeightTerrains.x12c_) far = next = false;
    if (count != gHeightTerrains.mSetCount || near != gHeightTerrains.mSetNear || r29 != gHeightTerrains.mSet150 ||
        far != gHeightTerrains.mSetFar || next != gHeightTerrains.mSetNext) {
        switch (count) {
            case 1: fn_7FD2FC18(near, far, next, r29); break;
            case 2: fn_7FD2FD60(near, far, next, r29); break;
            case 3: fn_7FD2FF30(near, far, next, r29); break;
        }
        gHeightTerrains.mSetCount = count;
        gHeightTerrains.mSetNear = near;
        gHeightTerrains.mSetFar = far;
        gHeightTerrains.mSetNext = next;
        gHeightTerrains.mSet150 = r29;
        if (count >= 2 && item) {
            const u32 picture = gHeightTerrains.mPictures[item->mColumn + item->mRow * terrain->mColumns];
            fn_80035284(&gHeightTerrains.mTextures[(picture & 0xFFFF0000) >> 16], 0);
        }
    }
}

s32 HeightMatrixId(s32 number) { return 2 * number + 9; }

void HeightSetMatrix(s32 slot, u32 number) {
    if (gHeightTerrains.mSetMatrices[slot] != number) {
        const s32 id = HeightMatrixId(number);
        fn_800327D4(slot, 1, 0, id, 0, 0x7D);
        gHeightTerrains.mSetMatrices[slot] = number;
    }
}

void HeightSetTexture(s32 slot, s32 number) {
    if (gHeightTerrains.mSetTextures[slot] != number) {
        fn_80035284(&gHeightTerrains.mRepeats[number], slot + 1);
        gHeightTerrains.mSetTextures[slot] = number;
    }
}

void HeightSetBlend(s32 number, u32 look) {
    if (number == (look & 0xF0) >> 4) {
        fn_800364E8(1, 6, 7, 1, 7);
    } else {
        fn_800364E8(1, 7, 7, 7, 1);
    }
    if (!gHeightTerrains.mSetBlend) {
        fn_80036A18(6, 0x80, 0, 7, 0);
        fn_80037170(0);
        lbl_8009620D = 1;
        gHeightTerrains.mSetBlend = true;
    }
}

void HeightEndBlend() {
    if (gHeightTerrains.mSetBlend) {
        fn_80036A18(7, 0, 0, 7, 0);
        fn_80037170(1);
        gHeightTerrains.mSetBlend = false;
    }
}

void HeightDecalAdd(const Vec3* pos, void* texture, f32 radius) {
    const HeightTerrain* terrain = gHeightTerrains.mTerrains;
    s32 firstColumn, firstRow, lastColumn, lastRow;
    Vec3 middle, half, size;
    size.x = radius;
    size.y = radius;
    size.z = radius;
    fn_7FC8F9F0(&middle, &terrain->mToGrid, pos);
    fn_7FC8FBEC(&half, &terrain->mToGrid, &size);
    firstColumn = AT_LEAST(fn_7FC8F94C(middle.x - half.x), 0);
    firstRow = AT_LEAST(fn_7FC8F94C(middle.z - half.z), 0);
    lastColumn = AT_MOST(fn_7FC8F94C(middle.x + half.x), terrain->mColumns - 1);
    lastRow = AT_MOST(fn_7FC8F94C(middle.z + half.z), terrain->mRows - 1);
    if (gHeightTerrains.x088_ < HeightDecal::kMax) {
        HeightDecal* decal = &gHeightTerrains.mDecals[gHeightTerrains.x088_++];
        decal->mFirstColumn = firstColumn;
        decal->mFirstRow = firstRow;
        decal->mLastColumn = lastColumn;
        decal->mLastRow = lastRow;
        decal->mTexture = texture;
    }
}

// Which vertices belong to a block that the camera sees: the walk over the ground kept the runs of its blocks.
#define DEFINE_FIND_BLOCK(NAME, START, COUNT, RUNS, RIGHT, LEFT, STRIDE)                                                       \
    static inline bool NAME(const HeightTerrain* terrain, s32 column, s32 row, s32* level, s32* vertex, s32* stride) {         \
        const s32 side = row - gHeightWalk.mRow;                                                                               \
        const s32 span = gHeightWalk.mCameraSpan + side;                                                                       \
        if (span < gHeightWalk.mFirstSpan || span > gHeightWalk.mLastSpan || column < gHeightWalk.mSpans[span].mFirst ||       \
            column > gHeightWalk.mSpans[span].mLast)                                                                           \
            return false;                                                                                                      \
        const s32 right = column - gHeightWalk.mColumn;                                                                        \
        for (*level = 0; *level <= gHeightTerrains.mLastLevel; ++*level) {                                                     \
            const HeightWalk::Runs* low = side > 0 ? gHeightWalk.mMiddleRows[*level] : gHeightWalk.mFirstRows[*level];         \
            const HeightWalk::Runs* high = side > 0 ? gHeightWalk.mRows[*level] : gHeightWalk.mMiddleRows[*level];             \
            const HeightWalk::Runs* runs;                                                                                      \
            while (low < high) {                                                                                               \
                runs = low + (high - low >> 1);                                                                                \
                if (row == runs->mRow) goto found;                                                                             \
                const bool after = side > 0 ? row > runs->mRow : row < runs->mRow;                                             \
                if (after) {                                                                                                   \
                    low = runs + 1;                                                                                            \
                } else {                                                                                                       \
                    high = runs;                                                                                               \
                }                                                                                                              \
            }                                                                                                                  \
            continue;                                                                                                          \
        found:                                                                                                                 \
            const s32 cells = terrain->mBlockCells >> *level;                                                                  \
            if (right >= 0) {                                                                                                  \
                const s32 count = runs->START;                                                                                 \
                if (count != 0 && column < runs->RUNS[count - 1].mLast) {                                                      \
                    *vertex = runs->RIGHT;                                                                                     \
                    for (s32 i = 0; i < count; i++) {                                                                          \
                        if (column < runs->RUNS[i].mFirst) return false;                                                       \
                        if (column < runs->RUNS[i].mLast) {                                                                    \
                            *stride = runs->STRIDE;                                                                            \
                            *vertex += cells * (column - runs->RUNS[i].mFirst);                                                \
                            return true;                                                                                       \
                        }                                                                                                      \
                        *vertex += cells * (runs->RUNS[i].mLast - runs->RUNS[i].mFirst) + 1;                                   \
                    }                                                                                                          \
                }                                                                                                              \
            } else if (runs->COUNT != runs->START && column > runs->RUNS[runs->COUNT - 1].mLast) {                             \
                *vertex = runs->LEFT;                                                                                          \
                for (s32 i = runs->START; i < runs->COUNT; i++) {                                                              \
                    if (column > runs->RUNS[i].mFirst) return false;                                                           \
                    if (column > runs->RUNS[i].mLast) {                                                                        \
                        *stride = runs->STRIDE;                                                                                \
                        *vertex -= cells * (runs->RUNS[i].mFirst - column);                                                    \
                        return true;                                                                                           \
                    }                                                                                                          \
                    *vertex -= cells * (runs->RUNS[i].mFirst - runs->RUNS[i].mLast) + 1;                                       \
                }                                                                                                              \
            }                                                                                                                  \
        }                                                                                                                      \
        return false;                                                                                                          \
    }
DEFINE_FIND_BLOCK(FindBlock, mStart, mCount, mRuns, mRight, mLeft, mStride)
DEFINE_FIND_BLOCK(FindWaterBlock, mOtherStart, mOtherCount, mOther, mOtherRight, mOtherLeft, mOtherStride)

void HeightDecalsDraw(const HeightTerrain* terrain) {
    s32 column, row, i, level, vertex, stride;
    const HeightDecal* decal = gHeightTerrains.mDecals;
    const Material* material = &lbl_80096218->mDecal;
    fn_7FD34A78();
    fn_7FD34F94(material, &material->mColor, 0, reinterpret_cast<const Shadow*>(decal->mTexture), 0, 0, 0.0f);
    fn_7FD3B49C(decal->mTexture);
    fn_800333A4(1);
    fn_800322F4();
    fn_80031E54(9, 3);
    fn_80031E54(10, 3);
    fn_80031E54(11, 3);
    for (i = 0; i < gHeightTerrains.x088_; i++, decal++) {
        if (i != 0) fn_7FD3B420(decal->mTexture);
        for (row = decal->mFirstRow; row <= decal->mLastRow; row++) {
            for (column = decal->mFirstColumn; column <= decal->mLastColumn; column++) {
                if (FindBlock(terrain, column, row, &level, &vertex, &stride)) {
                    fn_7FCC1B8C(terrain, level, column, row, vertex, stride);
                }
            }
        }
    }
    fn_7FD34C0C();
    fn_7FD3B5A8();
}

void HeightWaterDecalAdd(const Vec3* pos, void* texture, f32 radius) {
    const HeightTerrain* terrain = gHeightTerrains.mTerrains;
    s32 firstColumn, firstRow, lastColumn, lastRow;
    Vec3 middle, half, size;
    size.x = radius;
    size.y = radius;
    size.z = radius;
    fn_7FC8F9F0(&middle, &terrain->mToGrid, pos);
    fn_7FC8FBEC(&half, &terrain->mToGrid, &size);
    firstColumn = AT_LEAST(fn_7FC8F94C(middle.x - half.x), 0);
    firstRow = AT_LEAST(fn_7FC8F94C(middle.z - half.z), 0);
    lastColumn = AT_MOST(fn_7FC8F94C(middle.x + half.x), terrain->mColumns - 1);
    lastRow = AT_MOST(fn_7FC8F94C(middle.z + half.z), terrain->mRows - 1);
    if (gHeightTerrains.x0a0_ < HeightDecal::kMax) {
        HeightDecal* decal = &gHeightTerrains.mWaterDecals[gHeightTerrains.x0a0_++];
        decal->mFirstColumn = firstColumn;
        decal->mFirstRow = firstRow;
        decal->mLastColumn = lastColumn;
        decal->mLastRow = lastRow;
        decal->mTexture = texture;
    }
}

void HeightWaterDecalsDraw(const HeightTerrain* terrain) {
    s32 column, row, i, level, vertex, stride;
    const HeightDecal* decal;
    const Material* material = &lbl_800961E8->mDecal;
    fn_7FD34A78();
    fn_7FD34F94(material, &material->mColor, 0, nullptr, 0, 0, 0.0f);
    fn_800333A4(1);
    fn_800322F4();
    fn_80031E54(9, 3);
    fn_80031E54(10, 3);
    fn_80031E54(11, 3);
    decal = gHeightTerrains.mWaterDecals;
    for (i = 0; i < gHeightTerrains.x0a0_; i++, decal++) {
        fn_7FD3B7B4(decal->mTexture);
        for (row = decal->mFirstRow; row <= decal->mLastRow; row++) {
            for (column = decal->mFirstColumn; column <= decal->mLastColumn; column++) {
                if (FindWaterBlock(terrain, column, row, &level, &vertex, &stride)) {
                    fn_7FCC1B8C(terrain, level, column, row, vertex, stride);
                }
            }
        }
    }
    fn_7FD34C0C();
}

f32 HeightNormalScale() {
    f32 nearest = 1e10f;
    s32 k, i;
    for (i = 0; i < 3; i++) {
        const f32 scale = 1.0f - 0.2f * f32(i);
        for (k = -1; k <= 1; k++) {
            Vec3 way;
            Vec4 turn;
            RayHit hit;
            fn_7FC8EAD4(&turn, &gGame.mCamera.mPlace.mAxis.y, 20.0f * f32(k));
            fn_7FC8E9E0(&way, &gGame.mCamera.mPlace.mAxis.z, &turn);
            way.x *= scale;
            way.y = scale * way.y + (scale - 1.0f);
            way.z *= scale;
            if (HeightRay(&gGame.mCamera.mPlace.mPos, &way, 0xC, &hit, 60.0f) && hit.mDistance < nearest) {
                nearest = hit.mDistance;
            }
        }
    }
    const f32 far = nearest - 17.5f;
    f32 part = CLAMP(far, 0.0f, 40.0f);
    part /= 40.0f;
    return 0.8f + part * lbl_80095FC4;
}

static inline void Set(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// The block at a place, and which part of it.
static inline void GridCell(const HeightTerrain* terrain, const Vec3* pos, s32* column, s32* row, f32* partX, f32* partZ) {
    Vec3 at;
    Set(&at, pos->x, 0.0f, pos->z);
    fn_7FC8F9F0(&at, &terrain->mToGrid, &at);
    *column = fn_7FC8F94C(at.x);
    *row = fn_7FC8F94C(at.z);
    *partX = at.x - f32(*column);
    *partZ = at.z - f32(*row);
}

s32 HeightLookAt(const Vec3* pos) {
    if (gHeightTerrains.mCount != 0) {
        const HeightTerrain* terrain = gHeightTerrains.mTerrains;
        s32 column, row;
        f32 partX, partZ;
        GridCell(terrain, pos, &column, &row, &partX, &partZ);
        const s32 number = gHeightTerrains.mLooks[column + row * terrain->mColumns];
        const u32 look = gHeightTerrains.mBuckets[number].mLook;
        return (look & 0xF0) >> 4;
    }
    return -1;
}

// What the light makes of a part of the color.
#define LIT(part) u8(FAtMost((f32(ambient.part) + 0.7f * f32(suns->part)) / 255.0f * f32(color->part) + f32(Random() & 3), 255.0f))

void HeightColorAt(Color* color, const Vec3* pos) {
    if (gHeightTerrains.mCount != 0) {
        const s32 look = HeightLookAt(pos);
        if (look != -1 && look != 15) {
            const GXTexObj* texture = &gHeightTerrains.mRepeats[gHeightTerrains.mLookTextures[look]];
            switch (fn_800350A0(texture)) {
                case kCompressed: {
                    const u16 first = *reinterpret_cast<const u16*>(u32(fn_80035074(texture)) | 0x80000000);
                    color->r = (first >> 11) << 3;
                    color->g = ((first & 0x7E0) >> 5) << 2;
                    color->b = (first & 0x1F) << 3;
                    color->a = 255;
                    const Color* suns;
                    MissionSuns(nullptr, &suns);
                    u32 light = MissionAmbient();
                    const Color& ambient = *reinterpret_cast<const Color*>(&light);
                    color->r = LIT(r);
                    color->g = LIT(g);
                    color->b = LIT(b);
                    lbl_80093DA0 = *color;
                    return;
                }
            }
        }
    }
    *color = lbl_80093DA0;
}
