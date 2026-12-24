#include "Engine/TileQueue.hpp"

#include "Engine/Material.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/StaticModel.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

enum { kMaxMaterials = 256 };

u16 gMaxTilePieces;
u16 gMaxTilePlaces;
TilePiece* gTilePieces;
Mtx34* gTilePlaces;
TileSphere* gTileSpheres;
TilePiece** gTileLists;         // by material
TilePiece** gTileListEnds;
TilePiece** gFadingTileLists;   // these run from the last piece to the first
TilePart* gTileMaterials;       // the first part found with each material
u32 gNumTileMaterials;
u32 gNumTilePieces;
u32 gNumTilePlaces;


void TilesClear() {
    MemClear(gTileLists, gNumTileMaterials * sizeof(TilePiece*));
    MemClear(gFadingTileLists, gNumTileMaterials * sizeof(TilePiece*));
    gNumTilePieces = 0;
    gNumTilePlaces = 0;
}

void TilesDraw(f32 x) {
    fn_7FD34A78();
    fn_7FD341D0(lbl_80096200, x);
    fn_7FD27AF0();
    u32 i;
    bool on = true;
    for (i = 0; i < gNumTileMaterials; i++) {
        TilePiece* piece = gTileLists[i];
        if (!piece) continue;
        fn_7FD27B00(&gTileMaterials[i], false);
        while (piece) {
            const TileSphere* sphere = &gTileSpheres[piece->mPlace];
            const Mtx34* place = &gTilePlaces[piece->mPlace];
            if (sphere->mRadius > 0.0f) {
                fn_7FD2F26C(&sphere->mCenter, sphere->mRadius);
                on = true;
            } else if (on) {
                fn_7FD2F168();
                on = false;
            }
            fn_7FD27BA8(&piece->mPart, place, 255, 3, piece->x03_);
            piece = piece->mNext;
        }
    }
    fn_7FD341D0(lbl_80096200, 1.0f);
}

void TilesDrawFading(f32 x) {
    fn_7FD34A78();
    fn_7FD341D0(lbl_80096200, x);
    fn_7FD27AF0();
    u32 i;
    bool on = true;
    for (i = 0; i < gNumTileMaterials; i++) {
        TilePiece* piece = gFadingTileLists[i];
        if (!piece) continue;
        fn_7FD27B00(&gTileMaterials[i], true);
        while (piece) {
            const TileSphere* sphere = &gTileSpheres[piece->mPlace];
            const Mtx34* place = &gTilePlaces[piece->mPlace];
            if (sphere->mRadius > 0.0f) {
                fn_7FD2F26C(&sphere->mCenter, sphere->mRadius);
                on = true;
            } else if (on) {
                fn_7FD2F168();
                on = false;
            }
            fn_7FD27BA8(&piece->mPart, place, piece->x02_, piece->x04_, piece->x03_);
            piece = piece->mNext;
        }
    }
    fn_7FD341D0(lbl_80096200, 1.0f);
}

void TilesAdd(const TileMaterials* materials, void* data, const Mtx34* place, u8 alpha, const TileSphere* sphere) {
    int i;
    TileModel* model = static_cast<TileModel*>(data);
    if (gNumTilePlaces >= gMaxTilePlaces) return;
    gTilePlaces[gNumTilePlaces] = *place;
    if (sphere) {
        gTileSpheres[gNumTilePlaces++] = *sphere;
    } else {
        const ObjectSphere* own = fn_7FD27DB4(reinterpret_cast<StaticModel*>(model));
        fn_7FC8F9F0(&gTileSpheres[gNumTilePlaces].mCenter, place, &own->mCenter);
        gTileSpheres[gNumTilePlaces++].mRadius = own->mRadius;
    }

    TilePart part;
    fn_7FD27938(model, &part, false);
    for (i = 0; i < materials->mCount; i++) {
        if (gNumTilePieces >= gMaxTilePieces) return;
        TilePiece* piece = &gTilePieces[gNumTilePieces++];
        piece->mNext = nullptr;
        piece->mPlace = gNumTilePlaces - 1;
        piece->x03_ = alpha;
        piece->mPart = part;
        const u8 material = materials->mMaterials[i];
        if (!gTileLists[material])
            gTileLists[material] = piece;
        else
            gTileListEnds[material]->mNext = piece;
        gTileListEnds[material] = piece;
        TilePart next;
        fn_7FD27984(model, &next, &part);
        part = next;
    }
}

void TilesAddFading(const TileMaterials* materials, void* data, const Mtx34* place, u8 r6, s32 r7, u8 alpha,
                    const TileSphere* sphere) {
    int i;
    TileModel* model = static_cast<TileModel*>(data);
    if (gNumTilePlaces >= gMaxTilePlaces) return;
    gTilePlaces[gNumTilePlaces] = *place;
    if (sphere) {
        gTileSpheres[gNumTilePlaces++] = *sphere;
    } else {
        const ObjectSphere* own = fn_7FD27DB4(reinterpret_cast<StaticModel*>(model));
        fn_7FC8F9F0(&gTileSpheres[gNumTilePlaces].mCenter, place, &own->mCenter);
        gTileSpheres[gNumTilePlaces++].mRadius = own->mRadius;
    }

    TilePart part;
    fn_7FD27938(model, &part, false);
    for (i = 0; i < materials->mCount; i++) {
        if (gNumTilePieces >= gMaxTilePieces) return;
        TilePiece* piece = &gTilePieces[gNumTilePieces++];
        piece->mPlace = gNumTilePlaces - 1;
        piece->x02_ = r6;
        piece->x03_ = alpha;
        piece->x04_ = r7;
        piece->mPart = part;
        const u8 material = materials->mMaterials[i];
        if (!gFadingTileLists[material])
            piece->mNext = nullptr;
        else
            piece->mNext = gFadingTileLists[material];
        gFadingTileLists[material] = piece;
        TilePart next;
        fn_7FD27984(model, &next, &part);
        part = next;
    }
}

// Which materials the model has; those not met before join the list.
void TilesFindMaterials(TileMaterials* materials, void* data) {
    TileModel* model = static_cast<TileModel*>(data);
    bool found;
    u32 i;
    TilePart part;
    found = fn_7FD27938(model, &part, true);
    materials->mCount = 0;
    found = fn_7FD27938(model, &part, false);
    for (;;) {
        for (i = 0; i < gNumTileMaterials; i++) {
            if (fn_7FD279D8(&part, &gTileMaterials[i])) break;
        }
        if (i == gNumTileMaterials) gTileMaterials[gNumTileMaterials++] = part;
        materials->mMaterials[materials->mCount++] = i;
        TilePart next;
        if (!fn_7FD27984(model, &next, &part)) break;
        part = next;
    }
}

void TilesForgetMaterials() { gNumTileMaterials = 0; }

// The upper half of limits is the number of pieces there is room for, the lower half that of places.
void TilesInit(u32 limits) {
    gMaxTilePieces = limits >> 16;
    gNumTileMaterials = 0;
    gMaxTilePlaces = limits;
    if (gMaxTilePieces) {
        const u32 pieces = gMaxTilePieces * sizeof(TilePiece);
        const u32 places = gMaxTilePlaces * (sizeof(Mtx34) + sizeof(TileSphere));
        gTilePieces = static_cast<TilePiece*>(HeapAlloc(pieces, 0));
        gTilePlaces = static_cast<Mtx34*>(HeapAlloc(places, 0));
        gTileSpheres = reinterpret_cast<TileSphere*>(gTilePlaces + gMaxTilePlaces);
        gTileLists = static_cast<TilePiece**>(HeapAlloc(3 * kMaxMaterials * sizeof(TilePiece*), 0));
        gTileListEnds = gTileLists + kMaxMaterials;
        gFadingTileLists = gTileListEnds + kMaxMaterials;
        gTileMaterials = static_cast<TilePart*>(HeapAlloc(kMaxMaterials * sizeof(TilePart), 0));
    }
}

void TilesClose() {
    if (gMaxTilePieces) {
        HeapFree(gTileMaterials);
        HeapFree(gTileLists);
        HeapFree(gTilePlaces);
        HeapFree(gTilePieces);
        gMaxTilePieces = 0;
        gTileMaterials = nullptr;
        gTileLists = nullptr;
        gTilePlaces = nullptr;
        gTilePieces = nullptr;
    }
}
