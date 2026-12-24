#pragma once

#include "Engine/Vec.hpp"
#include "types.h"

// The Death Star's tiles and towers, queued before they are drawn: a model is taken apart into its parts, and the parts
// that share a material are drawn one after another. Each part goes in one of two sets of lists, one list a material.

// A model's data, as far as this needs it.
struct TileModel {
    u8* mMaterials;             // from +8 on, 0x110 bytes each
    u32 x04_;
    void* mParts;               // +0x08
};

// One vertex format and one material of a model; also the place in a walk over all of them.
struct TilePart {
    TileModel* mModel;
    void* mVertices;
    void* mMaterial;
};
CHECK_SIZEOF(TilePart, 0xC);

struct TileSphere {
    Vec3 mCenter;
    f32 mRadius;
};
CHECK_SIZEOF(TileSphere, 0x10);

// The materials of a model's parts, in order.
struct TileMaterials {
    u8 mCount;
    u8 mMaterials[1];           // as many as mCount
};

struct TilePiece {
    u16 mPlace;
    u8 x02_;                    // these two are alpha values
    u8 x03_;
    s32 x04_;
    TilePart mPart;             // +0x08
    TilePiece* mNext;           // +0x14
};
CHECK_SIZEOF(TilePiece, 0x18);

void TilesClear();
void TilesDraw(f32 x);
void TilesDrawFading(f32 x);
void TilesAdd(const TileMaterials* materials, void* model, const Mtx34* place, u8 alpha, const TileSphere* sphere);
void TilesAddFading(const TileMaterials* materials, void* model, const Mtx34* place, u8 r6, s32 r7, u8 alpha,
                    const TileSphere* sphere);
void TilesFindMaterials(TileMaterials* materials, void* model);
void TilesForgetMaterials();
void TilesInit(u32 limits);
void TilesClose();
