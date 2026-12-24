#include "Engine/ModelGeometry.hpp"

#include "Sdk/OS.hpp"

// The files of a model as they are loaded: their offsets become pointers. A null offset stays null where the file may leave
// something out; nothing checks the others.


template <class T>
static inline T* At(const void* file, T* offset) {
    return reinterpret_cast<T*>(u32(offset) + u32(file));
}

// The same with the sum the other way round, as the arrays have it
template <class T>
static inline T* From(const void* file, T* offset) {
    return reinterpret_cast<T*>(u32(file) + u32(offset));
}

template <class T>
static inline void Fix(T** offset, const void* file) {
    if (*offset) *offset = At(file, *offset);
}

void ModelGeometryFix(ModelGeometry* file, ModelGeometry** out) {
    *out = file;
    Fix(&(*out)->mBinds, file);
    Fix(&(*out)->mSolid, file);
    Fix(&(*out)->mClear, file);
    if ((*out)->mRanges) {
        (*out)->mRanges = At(file, (*out)->mRanges);
        for (u32 i = 0; i < (*out)->mNumRanges; i++) (*out)->mRanges[i].mDistances = From(file, (*out)->mRanges[i].mDistances);
    }

    u32 i, k;
    ModelSkin* skin = &(*out)->mSkins;
    for (i = 0; i < (*out)->mNumSkins; i++) {
        Fix(&skin->mNext, file);
        for (k = 0; k < skin->mNumBones; k++) skin->mBones[k].mWeights = At(file, skin->mBones[k].mWeights);
        skin = skin->mNext;
    }

    u32 list;
    ModelPiece* piece;
    ModelBatch* batch;
    for (list = 0; list < 2; list++) {
        for (batch = list == 0 ? (*out)->mSolid : (*out)->mClear; batch; batch = batch->mNext) {
            Fix(&batch->mNext, file);
            Fix(&batch->mPieces, file);
            for (piece = batch->mPieces; piece; piece = piece->mNext) {
                Fix(&piece->mNext, file);
                piece->mMeshes = At(file, piece->mMeshes);
                for (ModelMeshRef* ref = piece->mMeshes; ref; ref = ref->mNext) {
                    Fix(&ref->mNext, file);
                    ref->mMesh = At(file, ref->mMesh);
                    ModelMesh* mesh = ref->mMesh;
                    if (mesh->mFixed) continue;             // several can share one
                    mesh->mFixed = true;
                    Fix(&mesh->mBones, file);
                    mesh->mPositions = At(file, mesh->mPositions);
                    Fix(&mesh->mNormals, file);
                    Fix(&mesh->mColors, file);
                    Fix(&mesh->mTexCoords, file);
                    Fix(&mesh->mBounds, file);
                    mesh->mList = At(file, mesh->mList);
                }
            }
        }
    }

    if ((*out)->x0c_) {
        (*out)->x0c_ = At(file, (*out)->x0c_);
        for (ModelList0c* item = (*out)->x0c_; item; item = item->mNext) {
            Fix(&item->mNext, file);
            item->x04_ = At(file, item->x04_);
            item->x08_ = At(file, item->x08_);
        }
    }
    Fix(&(*out)->mSphere, file);
    Fix(&(*out)->x14_, file);
    Fix(&(*out)->mBox, file);
}

// The same as macros: an inline function shows in the frame of the functions below
#define AT(file, T, offset) (reinterpret_cast<T*>(u32(offset) + u32(file)))
#define FROM(file, T, offset) (reinterpret_cast<T*>(u32(file) + u32(offset)))

inline void ModelShapeNodeFix(ModelShapeNode* node, ModelCollision* file) {
    if (node->mShapes.mFirst) node->mShapes.mFirst = AT(file, ModelShape, node->mShapes.mFirst);
    for (u32 i = 0; i < 8; i++) {
        if (node->mChildren[i]) {
            node->mChildren[i] = FROM(file, ModelShapeNode, node->mChildren[i]);
            ModelShapeNodeFix(node->mChildren[i], file);
        }
    }
}

void ModelCollisionFix(ModelCollision* file) {
    u32 k, i;
    file->mPoints = AT(file, Vec3, file->mPoints);
    file->mNormals = AT(file, Vec3, file->mNormals);
    if (file->x10_) file->x10_ = AT(file, void, file->x10_);
    if (file->x0c_) file->x0c_ = AT(file, void, file->x0c_);
    if (file->x08_) file->x08_ = AT(file, void, file->x08_);
    if (file->x14_) file->x14_ = AT(file, void, file->x14_);
    for (i = 0; i < file->mVersion; i++) {
        (&file->mParts)[i] = AT(file, ModelHitParts, (&file->mParts)[i]);
        ModelHitParts* parts = (&file->mParts)[i];
        for (k = 0; k < parts->mCount; k++) {
            if (parts->mParts[k].mTree) {
                parts->mParts[k].mTree = AT(file, u8, parts->mParts[k].mTree);
                ModelShapeNodeFix(&reinterpret_cast<ModelHitTree*>(parts->mParts[k].mTree)->mRoot, file);
            }
        }
    }
}

u32 ModelSkeletonFix(ModelSkeleton* file, ModelSkeleton** out, u32* numBones) {
    u32 i;
    file->x00_ = AT(file, void, file->x00_);
    file->mCode = AT(file, u8, file->mCode);
    file->mCodeWords = AT(file, u32, file->mCodeWords);
    if (file->x18_) file->x18_ = AT(file, ModelSkeleton::Item18, file->x18_);
    if (file->mValues) file->mValues = AT(file, void, file->mValues);
    if (file->mTracks) file->mTracks = AT(file, RestTrack, file->mTracks);
    if (file->mJoints) file->mJoints = AT(file, RestJoint, file->mJoints);
    if (file->mCameras) file->mCameras = AT(file, RestCamera, file->mCameras);
    if (file->mLights) file->mLights = AT(file, RestLight, file->mLights);
    if (file->x50_) {
        file->x50_ = AT(file, ModelSkeleton::Item50, file->x50_);
        for (i = 0; i < file->mNum50; i++) file->x50_[i].x04_ = FROM(file, void, file->x50_[i].x04_);
    }
    if (file->x58_) {
        file->x58_ = AT(file, ModelSkeleton::Item58, file->x58_);
        for (i = 0; i < file->mNum58; i++) file->x58_[i].x00_ = FROM(file, void, file->x58_[i].x00_);
    }
    if (file->x18_) {
        for (i = 0; i < file->mNum18; i++) file->x18_[i].x04_ = FROM(file, void, file->x18_[i].x04_);
    }

    for (i = 0; i < file->mNumCodeWords; i++) {
        *reinterpret_cast<u32*>(file->mCode + file->mCodeWords[i]) += u32(file->mCode);
    }
    DCFlushRange(file->mCode, file->mCodeSize);
    ICInvalidateRange(reinterpret_cast<u32>(file->mCode), file->mCodeSize);

    *out = file;
    *numBones = file->mNumBones;
    return file->mNumCurves * 16 + file->mNumTracks * 0x64 + file->mNumJoints * 0x50 + file->mNumCameras * 0x1C + file->mNumLights * 0x18 + file->mValuesSize;
}
