#pragma once

#include "Engine/Material.hpp"
#include "Engine/ModelGeometry.hpp"
#include "Engine/ModelPackage.hpp"
#include "types.h"

// (0x7FD28640 to 0x7FD28EEC) Hands meshes to the graphics chip: vertex formats, the arrays the indices point into, the matrices
// of the bones, then the display lists.

struct MeshDraw {
    u8 mPosStride[8];               // for each vertex format
    u8 mNormalStride[8];
    u8 mTexStride[8];
    f32 mNormals[3][3];             // +0x18: the model's normal matrix, for meshes without bones
};
CHECK_SIZEOF(MeshDraw, 0x3C);

// Bits of the flags that models are drawn with, as far as this needs them.
enum MeshDrawFlags {
    kMeshNoMaterial = 0x8,          // it is set already
    kMeshFog = 0x100
};

struct MeshItem {
    ModelMeshRef* mRef;
    u8 mAlpha;
};
CHECK_SIZEOF(MeshItem, 8);

void MeshSetFormats(MeshDraw* draw, const ModelBatch* batch);
void MeshSetDescriptors(MeshDraw* draw, const ModelMesh* mesh);
void MeshSetArrays(MeshDraw* draw, const ModelMesh* mesh);
// Draws meshes of one material. normals: a matrix for each bone, or null for a model without; flags: MeshDrawFlags.
void MeshesDraw(MeshDraw* draw, const MeshItem* items, u32 count, GXColor color, const Material* material, bool boned,
                const u8* normals, s32 normalStride, u32 flags, const Shadow* shadow, u32 detail, f32 fade);

// What a bone gives the chip.
struct BoneMatrices {
    Mtx34 mPlace;
    f32 mNormals[3][3];             // +0x30: 1 long
    Mtx34 mTexture;                 // +0x54: mPlace without its translation
};
CHECK_SIZEOF(BoneMatrices, 0x84);

// The locked cache while models are drawn. Matrices are built in one half of mBuffers while the other goes to main memory.
struct ModelScratch {
    enum { kBufferSize = 0x1000 };

    Mtx34 mMatrix;                  // the next one for MatrixQueueAdd
    Mtx34 x30_;
    u8 mBuffers[2][kBufferSize];    // +0x60
    u32 mTo;                        // +0x2060: where in main memory the buffer goes
    u8* mNext;                      // +0x2064
    s32 mLeft;                      // +0x2068: how many still fit
    s32 mPerBuffer;
    s32 mSecond;                    // +0x2070: the buffer in use
    MeshItem mItems[1];             // +0x2074: as many as a piece of a model has meshes
};
CHECK_OFFSETOF(ModelScratch, mTo, 0x2060);
CHECK_OFFSETOF(ModelScratch, mItems, 0x2074);
#define MODEL_SCRATCH (reinterpret_cast<ModelScratch*>(0xE0000000))

void MatrixQueueAdd(u32 size);      // puts a BoneMatrices of MODEL_SCRATCH->mMatrix into the queue; size: what one takes

// (0x7FD27240 and its neighbors) Matrices straight to the chip's memory.
void MatrixSendScaledNormals(const f32 (*m)[3], u32 matrix, f32 scale);        // out of the cache, which forgets it
void MatrixSendNormals(const f32 (*m)[3], u32 matrix, f32 scale);
void MatrixSendModel(const Mtx34* m, f32 (*normals)[3]);
void MatrixSendModelScaled(const Mtx34* m, f32 scale);

// 1 over the length of the first column; the model isn't stretched
static inline f32 ScaleOf(const Mtx34* m) {
    return FRootEstimate(MulAdd(m->m[2][0], m->m[2][0], MulAdd(m->m[1][0], m->m[1][0], m->m[0][0] * m->m[0][0])));
}
