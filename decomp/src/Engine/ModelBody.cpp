#include "Engine/ModelBody.hpp"

#include "Engine/FrameMemory.hpp"
#include "Engine/Frustum.hpp"
#include "Engine/Math.hpp"
#include "Engine/MeshDraw.hpp"
#include "Engine/ModelFrame.hpp"
#include "Engine/ModelQueue.hpp"
#include "Engine/ModelTextures.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Renderer.hpp"
#include "Sdk/GX.hpp"

// Bits of the flags, as far as they aren't in MeshDraw.hpp
enum ModelBodyFlags {
    kBodyNoLights = 0x2,
    kBodyFlat = 0x1,                // all meshes, in one go and without a look at the distance
    kBodyX4 = 0x4,
    kBodyNow = 0x80,                // not into the queue of see-through models
    kBodyNearest = 0x20,            // at best detail
    kBodyFarthest = 0x10,           // at worst detail
    kBodyFixedDetail = 0x200,       // by ModelBody::x154_ alone
    kBodyAllMeshes = 0x40,          // also those that the camera doesn't see
    kBodyOnlyFading = 0x400         // the meshes that are just changing to another detail
};

// Meshes that wait until the rest of their half is drawn, because they fade
struct LatePiece {
    const ModelBatch* mBatch;
    const ModelPiece* mPiece;
    MeshItem* mItems;
    u32 mNumItems;
};

MeshItem gLateItems[512];
LatePiece gLatePieces[128];
MeshDraw lbl_7FE05C18;                                      // StaticModel.cpp uses it too
Frustum lbl_7FE05C54;

void fn_7FD25D6C(ModelBody* body, ModelGeometry** geometry, ModelTextures* textures) {
    body->mGeometry = geometry;
    body->x144_ = reinterpret_cast<u8*>(textures);
    body->mMatrixSize = 0xA0;
    body->mMatricesPerBuffer = ModelScratch::kBufferSize / body->mMatrixSize;
    for (int i = 0; i < ModelBody::kNumPasses; i++) {
        body->mMatrixFrames[i] = lbl_800960FC ^ 0xFFFF0000;
        body->mMatrices[i] = nullptr;
    }
    body->x185_ = true;
}

void fn_7FD25DEC(ModelBody* body, u8 alpha) { body->mColor.a = alpha; }

void fn_7FD25DF4(ModelBody* body, const ModelColor* color) { body->mColor = *color; }

ModelTextures* fn_7FD25E00(ModelBody* body) { return reinterpret_cast<ModelTextures*>(body->x144_); }

#define MATERIAL_OF(body, piece) (&reinterpret_cast<ModelTextures*>((body)->x144_)->mMaterials[(piece)->mMaterial])

void fn_7FD25E08(ModelBody* body, const Mtx34* place, bool clear, s32 flags, f32 depth, Shadow* shadow, u32 detail, s32 pass,
                   f32 fade) {
    if (!body->mGeometry) return;
    if ((*body->mGeometry)->mNumSkins == 0) return;

    if (!(flags & kBodyNow) && pass == 0) {
        if (clear) {
            ModelQueueAdd(body, place, true, flags, detail, shadow, depth, fade);
            return;
        }
        if (body->mColor.a < 255) {
            if ((*body->mGeometry)->mSolid) ModelQueueAdd(body, place, false, flags, detail, shadow, depth, fade);
            if ((*body->mGeometry)->mClear) ModelQueueAdd(body, place, true, flags, detail, shadow, depth, fade);
            return;
        }
        if ((*body->mGeometry)->mClear) ModelQueueAdd(body, place, true, flags, detail, shadow, depth, fade);
    }

    s32 i;                              // the original uses one for the ranges and the last loop
    u8* normals;
    const ModelBatch* batch = clear ? (*body->mGeometry)->mClear : (*body->mGeometry)->mSolid;
    if (!batch) return;
    if ((*body->mGeometry)->mNumRanges == 0 && !(flags & kBodyX4)) flags |= kBodyFlat;
    if (!(flags & kMeshNoMaterial)) {
        fn_7FD34A78();
        if (!(flags & kBodyNoLights)) {
            Vec3 center;
            const ObjectSphere* const sphere = ModelBodySphere(body);
            fn_7FC8F9F0(&center, place, &sphere->mCenter);
            fn_7FD2F26C(&center, sphere->mRadius);
        }
    }

    u8* matrices;
    u8* textures;
    if (body->mMatrixFrames[pass] != lbl_800960FC) {
        body->mMatrices[pass] = static_cast<u8*>(FrameMemoryTake(body->mMatrixSize * (*body->mGeometry)->mNumMatrices));
        if (!body->mMatrices[pass]) return;
        const Mtx34* const binds = (*body->mGeometry)->mBinds;
        matrices = body->mMatrices[pass];
        normals = reinterpret_cast<u8*>(reinterpret_cast<BoneMatrices*>(body->mMatrices[pass])->mNormals);
        textures = reinterpret_cast<u8*>(&reinterpret_cast<BoneMatrices*>(body->mMatrices[pass])->mTexture);
        MatrixQueueBegin(matrices, body->mMatricesPerBuffer);
        for (const ModelSkin* skin = &(*body->mGeometry)->mSkins; skin; skin = skin->mNext) {
            if (skin->mBone == 0)
                MODEL_SCRATCH->mMatrix = *place;
            else
                fn_7FC90610(&MODEL_SCRATCH->mMatrix, place, &body->mBones[skin->mBone - 1]);
            if (skin->mBind != 0xFFFF) fn_7FC90610(&MODEL_SCRATCH->x30_, &MODEL_SCRATCH->mMatrix, &binds[skin->mBind]);
            if (skin->mNumBones != 0)
                MatrixQueueSkin(skin->mBones, skin->mNumBones, body->mBones, binds, u8(body->mMatrixSize));
            else
                MatrixQueueAdd(body->mMatrixSize);
        }
        MatrixQueueEnd();
        body->mMatrixFrames[pass] = lbl_800960FC;
    } else {
        if (!body->mMatrices[pass]) return;
        matrices = body->mMatrices[pass];
        normals = reinterpret_cast<u8*>(reinterpret_cast<BoneMatrices*>(body->mMatrices[pass])->mNormals);
        textures = reinterpret_cast<u8*>(&reinterpret_cast<BoneMatrices*>(body->mMatrices[pass])->mTexture);
    }

    GXColor color;
    color.r = body->mColor.r;
    color.g = body->mColor.g;
    color.b = body->mColor.b;
    fn_80032738(0x15, matrices, u8(body->mMatrixSize));
    fn_80032738(0x16, normals, u8(body->mMatrixSize));
    fn_80032738(0x17, textures, u8(body->mMatrixSize));

    u32 lateItems = 0;
    bool faded = false;
    u32 numLate = 0;
    bool queued = false;
    LatePiece* late = gLatePieces;
    for (; batch; batch = batch->mNext) {
        const ModelPiece* piece;
        bool first = true;
        for (piece = batch->mPieces; piece; piece = piece->mNext) {
            u32 count = 0;
            ModelMeshRef* ref;
            MeshItem* item = MODEL_SCRATCH->mItems;
            if (flags & kBodyFlat) {
                for (ref = piece->mMeshes; ref; ref = ref->mNext) {
                    item->mRef = ref;
                    count++;
                    item->mAlpha = body->mColor.a;
                    item++;
                }
                faded = false;
            } else {
                late->mBatch = batch;
                late->mPiece = piece;
                late->mItems = &gLateItems[lateItems];
                late->mNumItems = 0;
                for (ref = piece->mMeshes; ref; ref = ref->mNext) {
                    Mtx34 moved;
                    const Mtx34* at;
                    if (ref->mBoxBone != 0) {
                        fn_7FC90610(&moved, place, &body->mBones[ref->mBoxBone - 1]);
                        at = &moved;
                    } else {
                        at = place;
                    }
                    u8 alpha;
                    if (ref->mMesh->mRange != 0xFFFF) {
                        Vec3 middle;
                        const ModelRange* const range = &(*body->mGeometry)->mRanges[ref->mMesh->mRange];
                        if (range->mBone != 0)
                            fn_7FC8FA44(&middle, place, &body->mBones[range->mBone - 1], &range->mMiddle);
                        else
                            fn_7FC8F9F0(&middle, place, &range->mMiddle);
                        f32 square;
                        if (flags & kBodyFarthest) {
                            square = 1e15f;
                        } else if (flags & kBodyNearest) {
                            square = 0.0f;
                        } else if (flags & kBodyFixedDetail) {
                            square = FAtMost(body->x154_ * body->x154_, 1e37f);
                        } else {
                            const f32 length = VecLengthSq(&middle);
                            const f32 sign = body->x154_ < 0.0f ? -1.0f : 1.0f;
                            const f32 more = body->x154_ * (body->x154_ * sign);
                            square = FClamp(more + length, 0.0f, 1e37f);
                        }
                        i = ref->mMesh->mNearest;
                        const s32 farthest = ref->mMesh->mFarthest;
                        const f32 from = i != 0 ? range->mDistances[i - 1] : 0.0f;
                        const f32 to = farthest != 0xFF ? range->mDistances[farthest - 1] : 1e15f;
                        const f32 fadeFrom = 0.92f * from;
                        const f32 fadeTo = 1.08f * to;
                        if (square < fadeFrom * fadeFrom || square > fadeTo * fadeTo) continue;
                        if (!(flags & kBodyAllMeshes) && !FrustumSeesMesh(&lbl_7FE05C54, ref->mMesh, at)) continue;
                        const f32 distance = fn_7FC8E954(square);
                        if ((distance < from || distance > to) && !clear && (*body->mGeometry)->mSolid && !(flags & kBodyNow) &&
                            pass == 0) {
                            if (!queued) {
                                ModelQueueAdd(body, place, false, flags | kBodyOnlyFading, detail, shadow, depth, fade);
                                queued = true;
                            }
                            continue;
                        }
                        if (distance < from) {
                            const f32 width = from - fadeFrom;
                            const f32 part = FClamp((distance - fadeFrom) / width, 0.0f, 1.0f);
                            faded = true;
                            alpha = body->mColor.a * part;
                        } else if (distance > to) {
                            const f32 width = fadeTo - to;
                            const f32 part = FClamp((fadeTo - distance) / width, 0.0f, 1.0f);
                            faded = true;
                            alpha = body->mColor.a * part;
                        } else {
                            if (flags & kBodyOnlyFading) continue;
                            alpha = body->mColor.a;
                        }
                    } else {
                        if (flags & kBodyOnlyFading) continue;
                        if (!(flags & kBodyAllMeshes) && !FrustumSeesMesh(&lbl_7FE05C54, ref->mMesh, at)) continue;
                        alpha = body->mColor.a;
                    }
                    if (alpha != 255) {
                        lateItems++;
                        late->mItems[late->mNumItems].mAlpha = alpha;
                        late->mItems[late->mNumItems++].mRef = ref;
                    } else {
                        item->mAlpha = 255;
                        count++;
                        item->mRef = ref;
                        item++;
                    }
                }
                if (late->mNumItems != 0) {
                    late++;
                    numLate++;
                }
            }
            if (count != 0) {
                if (first) {
                    MeshSetFormats(&lbl_7FE05C18, batch);
                    first = false;
                }
                MeshesDraw(&lbl_7FE05C18, MODEL_SCRATCH->mItems, count, color, MATERIAL_OF(body, piece), true, normals,
                           body->mMatrixSize, flags, shadow, detail, fade);
            }
        }
    }

    if (numLate == 0) return;
    if (faded && body->mColor.a == 255) {
        fn_7FD34414(lbl_80096200, 1);
        fn_7FD33D10(lbl_80096200, 1);
    }
    batch = nullptr;
    late = gLatePieces;
    for (i = 0; i < numLate; i++, late++) {
        if (batch != late->mBatch) {
            batch = late->mBatch;
            MeshSetFormats(&lbl_7FE05C18, batch);
        }
        MeshesDraw(&lbl_7FE05C18, late->mItems, late->mNumItems, color, MATERIAL_OF(body, late->mPiece), true, normals,
                   body->mMatrixSize, flags, shadow, detail, fade);
    }
    if (faded && body->mColor.a == 255) {
        fn_7FD34414(lbl_80096200, 0);
        fn_7FD33D10(lbl_80096200, 3);
    }
}

ObjectSphere* ModelBodySphere(ModelBody* body) { return (*body->mGeometry)->mSphere; }

Vec3* fn_7FD268C4(ModelBody* body) { return (*body->mGeometry)->x14_; }

ModelCorners* fn_7FD268D4(ModelBody* body) { return (*body->mGeometry)->mBox; }

ObjectSphere* fn_7FD268E4(ModelGeometry** geometry) { return (*geometry)->mSphere; }
