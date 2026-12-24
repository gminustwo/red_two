#include "Engine/StaticModel.hpp"
#include "Sdk/OS.hpp"

#include "Engine/MaterialEdit.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelQueue.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/TevColors.hpp"


f32 lbl_80096108;                                           // what fn_7FD34F94 said for the parts' material
u32 lbl_8009610C;                                           // the vertices of the last mesh, a ModelMesh's flags

#define MATERIAL_OF(model, piece) (&(model)->mTextures->mMaterials[(piece)->mMaterial])
#define BATCH_OF(part) static_cast<ModelBatch*>((part)->mVertices)
#define PIECE_OF(part) static_cast<ModelPiece*>((part)->mMaterial)

void fn_7FD2768C(StaticModel* model, ModelSkeleton** skeleton, ModelGeometry** geometry, ModelTextures* textures) {
    model->x04_ = skeleton;
    model->x08_ = geometry;
    model->mColor.r = model->mColor.g = model->mColor.b = model->mColor.a = 0xFF;
    model->mTextures = textures;
}

void fn_7FD276B0(StaticModel* model, u8 alpha) { model->mColor.a = alpha; }

void fn_7FD276B8(StaticModel* model, const ModelColor* color) { model->mColor = *color; }

ModelColor StaticModelColor(StaticModel* model) { return model->mColor; }

void fn_7FD276CC(StaticModel* model, const Mtx34* place, bool second, u32 flags, u32 detail) {
    MeshItem* item;
    u32 count;
    ModelMeshRef* ref;
    const ModelBatch* batch;
    if (model->x08_ && (*model->x08_)->mNumSkins != 0) {
        if (!(flags & 0x80)) {
            // What is see-through waits
            if (second) {
                fn_7FD2458C(model, place, true, flags, detail);
                return;
            }
            if (model->mColor.a < 0xFF) {
                if ((*model->x08_)->mSolid) fn_7FD2458C(model, place, false, flags, detail);
                if ((*model->x08_)->mClear) fn_7FD2458C(model, place, true, flags, detail);
                return;
            }
            if ((*model->x08_)->mClear) fn_7FD2458C(model, place, true, flags, detail);
        }

        if ((batch = second ? (*model->x08_)->mClear : (*model->x08_)->mSolid) != nullptr) {
            fn_8003785C(0);
            MatrixSendModel(place, lbl_7FE05C18.mNormals);
            Vec3 center;
            fn_7FC8F9F0(&center, place, &(*model->x08_)->mSphere->mCenter);
            LCQueueWait(0);
            GXColor color;
            color.r = model->mColor.r;
            color.g = model->mColor.g;
            color.b = model->mColor.b;
            if (!(flags & kMeshNoMaterial)) {
                fn_7FD34A78();
                if (!(flags & 2)) fn_7FD2F26C(&center, (*model->x08_)->mSphere->mRadius);
            }
            for (; batch; batch = batch->mNext) {
                MeshSetFormats(&lbl_7FE05C18, batch);
                for (const ModelPiece* piece = batch->mPieces; piece; piece = piece->mNext) {
                    item = MODEL_SCRATCH->mItems;
                    count = 0;
                    for (ref = piece->mMeshes; ref; ref = ref->mNext) {
                        item->mRef = ref;
                        count++;
                        item->mAlpha = model->mColor.a;
                        item++;
                    }
                    MeshesDraw(&lbl_7FE05C18, MODEL_SCRATCH->mItems, count, color, MATERIAL_OF(model, piece), false, nullptr, 0,
                               flags, nullptr, detail, 0.0f);
                }
            }
        }
    }
}

bool fn_7FD27938(TileModel* tile, TilePart* out, bool second) {
    StaticModel* const model = reinterpret_cast<StaticModel*>(tile);
    ModelBatch* const batch = second ? (*model->x08_)->mClear : (*model->x08_)->mSolid;
    if (!batch) return false;
    out->mModel = tile;
    out->mVertices = batch;
    out->mMaterial = batch->mPieces;
    return true;
}

bool fn_7FD27984(TileModel* tile, TilePart* out, const TilePart* part) {
    ModelPiece* const next = PIECE_OF(part)->mNext;
    if (!next) {
        ModelBatch* const batch = BATCH_OF(part)->mNext;
        out->mVertices = batch;
        if (!batch) return false;
        out->mMaterial = static_cast<ModelBatch*>(out->mVertices)->mPieces;
    } else {
        out->mMaterial = next;
        out->mVertices = part->mVertices;
    }
    out->mModel = tile;
    return true;
}

bool fn_7FD279D8(const TilePart* a, const TilePart* b) {
    if (BATCH_OF(a) != BATCH_OF(b)) {
        if (BATCH_OF(a)->mNumFormats != BATCH_OF(b)->mNumFormats) return false;
        for (u32 i = 0; i < BATCH_OF(a)->mNumFormats; i++) {
            if (BATCH_OF(a)->mFormats[i] != BATCH_OF(b)->mFormats[i]) return false;
        }
    }
    if (PIECE_OF(a) != PIECE_OF(b)) {
        const bool colorsA = PIECE_OF(a)->mMeshes->mMesh->mColors != nullptr;
        const bool colorsB = PIECE_OF(b)->mMeshes->mMesh->mColors != nullptr;
        if (colorsA != colorsB) return false;
        if (!fn_7FD41410(MATERIAL_OF(reinterpret_cast<StaticModel*>(a->mModel), PIECE_OF(a)),
                         MATERIAL_OF(reinterpret_cast<StaticModel*>(b->mModel), PIECE_OF(b)))) {
            return false;
        }
    }
    return true;
}

void fn_7FD27AF0() { lbl_8009610C = 0xFFFF; }

void fn_7FD27B00(const TilePart* part, bool fading) {
    fn_8003785C(0);
    MeshSetFormats(&lbl_7FE05C18, BATCH_OF(part));
    GXColor color;
    color.r = 0xFF;
    color.g = 0xFF;
    color.b = 0xFF;
    color.a = fading ? 0 : 0xFF;
    lbl_80096108 = fn_7FD34F94(MATERIAL_OF(reinterpret_cast<StaticModel*>(part->mModel), PIECE_OF(part)),
                               &color, 0, nullptr, 0, 0, 0.0f);
}

static inline bool WritesDepth(const RenderState* state) { return state->mDepthWrite; }

void fn_7FD27BA8(const TilePart* part, const Mtx34* place, u8 r5, s32 depthTest, u8 alpha) {
    MatrixSendModelScaled(place, lbl_80096108);
    fn_7FD34F20(depthTest, WritesDepth(lbl_80096208));
    fn_7FD2CA50(0, r5);
    fn_7FD2CA50(1, alpha);
    for (const ModelMeshRef* ref = PIECE_OF(part)->mMeshes; ref; ref = ref->mNext) {
        const ModelMesh* const mesh = ref->mMesh;
        if (lbl_8009610C != mesh->mFlags) {
            lbl_8009610C = mesh->mFlags;
            MeshSetDescriptors(&lbl_7FE05C18, mesh);
        }
        MeshSetArrays(&lbl_7FE05C18, mesh);
        fn_80037BB4(0);
        fn_800375AC(mesh->mList, mesh->mListSize);
    }
}

// Whether it is one mesh and nothing see-through
bool fn_7FD27CA0(StaticModel* model) {
    if (!model->x08_ || (*model->x08_)->mNumSkins != 1) return false;
    const ModelGeometry* const geometry = *model->x08_;
    if (!geometry->mSolid || geometry->mSolid->mNext) return false;
    if (geometry->mClear) return false;
    const ModelPiece* const piece = geometry->mSolid->mPieces;
    if (!piece || piece->mNext) return false;
    if (!piece->mMeshes || piece->mMeshes->mNext) return false;
    return true;
}

// Sets the material of such a model
void fn_7FD27D40(StaticModel* model) {
    fn_7FD3418C(lbl_80096200, MATERIAL_OF(model, (*model->x08_)->mSolid->mPieces),
                reinterpret_cast<const GXColor*>(&model->mColor), 0, nullptr, 0, 0.0f);
}

f32 fn_7FD27DA0(StaticModel* model) { return (*model->x08_)->mSphere->mRadius; }

ObjectSphere* fn_7FD27DB4(StaticModel* model) { return (*model->x08_)->mSphere; }

ModelCorners* fn_7FD27DC4(StaticModel* model) { return (*model->x08_)->mBox; }
