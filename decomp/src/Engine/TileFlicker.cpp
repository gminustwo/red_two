#include "Engine/TileFlicker.hpp"

#include "Engine/Math.hpp"
#include "Game/Game.hpp"
#include "Game/Level.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"

#define AT_LEAST(a, b) ((a) >= (b) ? (a) : (b))
#define AT_MOST(a, b) ((a) <= (b) ? (a) : (b))

enum { kObjTileFlicker = 0xA5 };

struct TileFlickerObject {
    u8 x00_[0x10];
    Vec3 mPos;                      // +0x10
    f32 mRadius;
    u8 x20_[0x10];
    StateRef mFlag;                 // +0x30: kNoFlag once it has begun
};
CHECK_OFFSETOF(TileFlickerObject, mFlag, 0x30);

TileFlicker gTileFlickers[TileFlicker::kMost];

static inline LevelObject* FindObject(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF)) return nullptr;
    return gLevel.mData->mObjects[(number & 0xFFFF) - 1];
}

// As StateNumber in Game/Level.hpp, but the number is worked out anew each time.
static inline s32 NumberOf(StateRef ref) {
    if ((ref & 0xFFFF) == 0 || (ref & 0xFFFF) == 0xFFFF) return -1;
    if ((ref >> 16 & 0xFF) == 0) return (ref & 0xFFFF) - 1;
    return ref & 0xFFFF;
}

void TileFlickersClear() { MemClear(gTileFlickers, sizeof(gTileFlickers)); }

static inline void Start(TerrainPatch* patch, const Vec3* pos, f32 radius) {
    for (s32 i = 0; i < TileFlicker::kMost; i++) {
        if (gTileFlickers[i].mPatch) continue;
        TileFlicker* flicker = &gTileFlickers[i];
        flicker->mPatch = patch;
        flicker->mPos = *pos;
        flicker->mRadius = radius;
        flicker->mTime = 0.0f;
        flicker->mLit = true;
        break;
    }
}

void TileFlickersUpdate(TerrainPatch* patch) {
    u32 number = 0;
    s32 i;
    while ((number = LevelNextOfKind(kObjTileFlicker, number)) != 0xFFFF) {
        TileFlickerObject* object = reinterpret_cast<TileFlickerObject*>(FindObject(number));
        const s32 flag = NumberOf(object->mFlag);
        if (flag < 0 || !TestFlag(flag)) continue;
        object->mFlag = 0xFFFF;
        Start(patch, &object->mPos, object->mRadius);
    }
    for (i = 0; i < TileFlicker::kMost; i++) {
        TileFlicker* flicker = &gTileFlickers[i];
        if (!flicker->mPatch) continue;
        if ((flicker->mTime += gGame.mDelta) > 5.0f) {
            TilesLight(flicker->mPatch, &flicker->mPos, flicker->mRadius, false);
            flicker->mPatch = nullptr;
        } else if (RandomFloat() >= 0.45f + 0.5f * flicker->mTime / 5.0f) {
            flicker->mLit = !flicker->mLit;
            TilesLight(flicker->mPatch, &flicker->mPos, flicker->mRadius, flicker->mLit);
        }
    }
}

void TilesLight(TerrainPatch* patch, const Vec3* pos, f32 radius, bool on) {
    s32 firstColumn, firstRow, lastColumn, lastRow;
    s32 column, row;
    Vec3 center, size, around;
    around.x = radius;
    around.y = radius;
    around.z = radius;
    fn_7FC8F9F0(&center, &patch->mToGrid, pos);
    fn_7FC8FBEC(&size, &patch->mToGrid, &around);
    firstColumn = AT_LEAST(fn_7FC8F94C(center.x - size.x), 0);
    firstRow = AT_LEAST(fn_7FC8F94C(center.z - size.z), 0);
    lastColumn = AT_MOST(fn_7FC8F94C(center.x + size.x), patch->mColumns - 1);
    lastRow = AT_MOST(fn_7FC8F94C(center.z + size.z), patch->mRows - 1);
    for (row = firstRow; row <= lastRow; row++) {
        for (column = firstColumn; column <= lastColumn; column++) {
            u8* tile = &patch->mTiles[column + row * patch->mColumns];
            if (patch->mTiles[column + row * patch->mColumns] == TerrainPatch::kNoTile) continue;
            *tile &= ~TerrainPatch::kDark;
            if (!on) *tile |= TerrainPatch::kDark;
        }
    }
}
