#pragma once

#include "Engine/ModelPackage.hpp"
#include "types.h"

// The .ge file of a model: what is drawn. Offsets in it become pointers when ModelGeometryFix has been over it.
//
// A model without bones has two lists of batches, solid and see-through; the parts of a batch share a vertex format, those
// of a piece the material as well. A mesh is one display list.

struct ModelMeshBounds {                // in the space of the mesh
    ObjectSphere mSphere;
    Vec3 mMiddle;                       // +0x10: of a box
    Vec3 mAxes[3];                      // +0x1C: each as long as half its size
};
CHECK_SIZEOF(ModelMeshBounds, 0x40);

struct ModelMesh {
    enum Flags {
        kIndexed16Pos = 0x0001,         // 16-bit indices, otherwise 8 bits
        kIndexed16Normal = 0x0002,
        kIndexed16Color = 0x0004,
        kIndexed16TexCoord = 0x0008,
        kHasTangents = 0x1000,          // three vectors for each normal
        kHasMatrices = 0x2000,          // each vertex names its bone
        kHasColors = 0x4000,
        kHasTexCoords = 0x8000
    };

    u16 mNumBones;                      // 0: it moves with the bone its ModelMeshRef names
    u16 mRange;                         // +0x02: number of the ModelRange it is drawn in, 0xFFFF for at any distance
    u16 mFlags;                         // +0x04
    u8 mFixed;                          // +0x06: its offsets are pointers
    u8 mNearest;                        // +0x07: from this distance of the range, counted from 1; 0 for the model itself
    u8 mFarthest;                       // +0x08: to this one, 0xFF for no end
    u8 x09_[3];
    u16* mBones;                        // +0x0C: mNumBones of them
    void* mPositions;                   // +0x10
    void* mNormals;                     // +0x14
    void* mColors;                      // +0x18: four bytes each
    void* mTexCoords;                   // +0x1C
    ModelMeshBounds* mBounds;           // may be null
    u8* mList;                          // +0x24: the display list; its first byte ends with the vertex format's number
    u32 mListSize;                      // +0x28
};
CHECK_OFFSETOF(ModelMesh, mListSize, 0x28);

struct ModelMeshRef {
    ModelMeshRef* mNext;
    ModelMesh* mMesh;
    u16 mBone;                          // +0x08
    u16 mBoxBone;                       // +0x0A: the bone its box moves with, counted from 1; 0 for the model itself
};

struct ModelPiece {
    ModelPiece* mNext;
    u16 mMaterial;                      // +0x04: a number in the textures' file
    ModelMeshRef* mMeshes;              // +0x08
};

struct ModelBatch {
    ModelBatch* mNext;
    ModelPiece* mPieces;                // +0x04
    u8 x08_[3];
    u8 mNumFormats;                     // +0x0B
    // Bits, from the lowest: 2 for the positions' type (0 bytes, 1 shorts, 2 floats), 2 for the normals', 2 for the texture
    // coordinates', 5 each for the three's fractions, 2 for how many normals there are to a vertex
    u32 mFormats[8];                    // +0x0C: as many as mNumFormats
};

struct ModelList0c {                    // unknown
    ModelList0c* mNext;
    void* x04_;
    void* x08_;
};

// Where the levels of detail change
struct ModelRange {
    u16 x00_;
    u16 mBone;                          // counted from 1, 0 for the model itself
    Vec3 mMiddle;                       // +0x04: the distance to the camera counts from here
    f32* mDistances;                    // +0x10
};
CHECK_SIZEOF(ModelRange, 0x14);

struct ModelWeight {
    u16 mBone;                          // counted from 1
    u16 mBind;                          // number of a matrix of ModelGeometry::mBinds
    f32 mWeight;
};
struct ModelSkinBone {                  // a matrix mixed from those of several bones
    u16 x00_;
    u16 mNumWeights;                    // 0 for the skin's own
    ModelWeight* mWeights;
};
struct ModelSkin {                      // the matrices of a mesh, or of some of them
    ModelSkin* mNext;
    u16 mBone;                          // +0x04: counted from 1, 0 for the model itself
    u16 mBind;                          // +0x06: 0xFFFF for none
    u8 x08_[2];
    u16 mNumBones;                      // +0x0A: 0 for one that is just mBone's
    ModelSkinBone mBones[1];            // +0x0C
};
CHECK_OFFSETOF(ModelSkin, mBones, 0x0C);

struct ModelGeometry {
    Mtx34* mBinds;                      // from the model's space to a bone's
    ModelBatch* mSolid;                 // +0x04
    ModelBatch* mClear;                 // +0x08: see-through
    ModelList0c* x0c_;
    ObjectSphere* mSphere;              // +0x10: around all of it
    Vec3* x14_;
    ModelCorners* mBox;                 // +0x18
    ModelRange* mRanges;                // +0x1C
    u16 mNumRanges;                     // +0x20
    u16 mNumMatrices;                   // +0x22: of all skins together
    u8 x24_[2];
    u16 mNumSkins;                      // +0x26
    ModelSkin mSkins;                   // +0x28: the first
};
CHECK_OFFSETOF(ModelGeometry, mSkins, 0x28);

void ModelGeometryFix(ModelGeometry* file, ModelGeometry** out);
void ModelShapeNodeFix(ModelShapeNode* node, ModelCollision* file);
void ModelCollisionFix(ModelCollision* file);
u32 ModelSkeletonFix(ModelSkeleton* file, ModelSkeleton** out, u32* numBones);      // -> the size of a pose
