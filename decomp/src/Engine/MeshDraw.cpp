#include "Engine/MeshDraw.hpp"

#include "Game/Weather.hpp"

void MeshSetFormats(MeshDraw* draw, const ModelBatch* batch) {
    s32 vectors;                                            // to a normal
    u32 i;
    s32 count;
    const u32* bits;
    for (i = 0; i < batch->mNumFormats; i++) {
        bits = &batch->mFormats[i];
        fn_80032340(i, 11, 1, 5, 0);
        switch (batch->mFormats[i] & 3) {
            case 0:
                fn_80032340(i, 9, 1, 1, (*bits >> 6) & 0x1F);
                draw->mPosStride[i] = 3;
                break;
            case 1:
                fn_80032340(i, 9, 1, 3, (*bits >> 6) & 0x1F);
                draw->mPosStride[i] = 6;
                break;
            case 2:
                fn_80032340(i, 9, 1, 4, 0);
                draw->mPosStride[i] = 12;
                break;
        }

        switch ((*bits >> 21) & 3) {
            case 0:
                count = 0;
                vectors = 1;
                break;
            case 1:
                count = 1;
                vectors = 3;
                break;
            case 2:
                count = 2;
                vectors = 1;
                break;
        }
        switch ((*bits >> 2) & 3) {
            case 0:
                fn_80032340(i, 10, count, 1, (*bits >> 11) & 0x1F);
                draw->mNormalStride[i] = vectors * 3;
                break;
            case 1:
                fn_80032340(i, 10, count, 3, (*bits >> 11) & 0x1F);
                draw->mNormalStride[i] = vectors * 6;
                break;
            case 2:
                fn_80032340(i, 10, count, 4, 0);
                draw->mNormalStride[i] = vectors * 12;
                break;
        }

        switch ((*bits >> 4) & 3) {
            case 0:
                fn_80032340(i, 13, 1, 1, (*bits >> 16) & 0x1F);
                draw->mTexStride[i] = 2;
                break;
            case 1:
                fn_80032340(i, 13, 1, 3, (*bits >> 16) & 0x1F);
                draw->mTexStride[i] = 4;
                break;
            case 2:
                fn_80032340(i, 13, 1, 4, 0);
                draw->mTexStride[i] = 8;
                break;
        }
    }
}

void MeshSetDescriptors(MeshDraw* draw, const ModelMesh* mesh) {
    fn_800322F4();
    if (mesh->mFlags & ModelMesh::kHasMatrices) fn_80031E54(0, 1);
    fn_80031E54(9, mesh->mFlags & ModelMesh::kIndexed16Pos ? 3 : 2);
    if (mesh->mFlags & ModelMesh::kHasTangents) {
        fn_80031E54(25, mesh->mFlags & ModelMesh::kIndexed16Normal ? 3 : 2);
    } else {
        fn_80031E54(10, mesh->mFlags & ModelMesh::kIndexed16Normal ? 3 : 2);
    }
    if (mesh->mFlags & ModelMesh::kHasColors) fn_80031E54(11, mesh->mFlags & ModelMesh::kIndexed16Color ? 3 : 2);
    if (mesh->mFlags & ModelMesh::kHasTexCoords) fn_80031E54(13, mesh->mFlags & ModelMesh::kIndexed16TexCoord ? 3 : 2);
}

void MeshSetArrays(MeshDraw* draw, const ModelMesh* mesh) {
    fn_80032738(9, mesh->mPositions, draw->mPosStride[mesh->mList[0] & 7]);
    if (mesh->mFlags & ModelMesh::kHasTangents) {
        fn_80032738(25, mesh->mNormals, draw->mNormalStride[mesh->mList[0] & 7]);
    } else {
        fn_80032738(10, mesh->mNormals, draw->mNormalStride[mesh->mList[0] & 7]);
    }
    if (mesh->mColors) fn_80032738(11, mesh->mColors, 4);
    if (mesh->mTexCoords) fn_80032738(13, mesh->mTexCoords, draw->mTexStride[mesh->mList[0] & 7]);
}

inline bool HasColors(const ModelMesh* mesh) { return mesh->mFlags & ModelMesh::kHasColors ? true : false; }
void MeshesDraw(MeshDraw* draw, const MeshItem* items, u32 count, GXColor color, const Material* material, bool boned,
                const u8* normals, s32 normalStride, u32 flags, const Shadow* shadow, u32 detail, f32 fade) {
    const ModelMeshRef* ref;
    const ModelMesh* mesh;
    u32 i;
    u32 vertexFlags = 0xFFFF;
    f32 scale;
    f32 lastScale = 0.0f;
    const s32 fogged = flags & kMeshFog;
    const s32 noMaterial = flags & kMeshNoMaterial;
    for (i = 0; i < count; i++, items++) {
        ref = items->mRef;
        mesh = ref->mMesh;
        if (vertexFlags != mesh->mFlags) {
            vertexFlags = mesh->mFlags;
            MeshSetDescriptors(draw, mesh);
        }
        MeshSetArrays(draw, mesh);

        color.a = items->mAlpha;
        bool fog;
        if (fogged && lbl_80096180->mMode == 1) {
            fog = true;
        } else {
            fog = false;
        }
        if (noMaterial) {
            scale = 0.0f;
        } else {
            scale = fn_7FD34F94(material, &color, HasColors(mesh), shadow, detail, fog, fade);
        }

        if (boned) {
            if (mesh->mNumBones == 0) {
                fn_8003785C(0);
                fn_800377B8(ref->mBone, 0);
                if (scale != 0.0f) {
                    MatrixSendScaledNormals(reinterpret_cast<const f32 (*)[3]>(normals + ref->mBone * normalStride), 0, scale);
                } else {
                    fn_80037828(ref->mBone, 0);
                }
                fn_8003791C(ref->mBone, 30, 0);
            } else if (scale != 0.0f) {
                u32 k;
                for (k = 0; k < mesh->mNumBones; k++) {
                    fn_800377B8(mesh->mBones[k], k * 3);
                    MatrixSendScaledNormals(reinterpret_cast<const f32 (*)[3]>(normals + normalStride * mesh->mBones[k]), k * 3,
                                            scale);
                }
                fn_8003791C(mesh->mBones[k - 1], 30, 0);
            } else {
                u32 k;
                for (k = 0; k < mesh->mNumBones; k++) {
                    fn_800377B8(mesh->mBones[k], k * 3);
                    fn_80037828(mesh->mBones[k], k * 3);
                }
                fn_8003791C(mesh->mBones[k - 1], 30, 0);
            }
        } else if (lastScale != scale) {
            lastScale = scale;
            MatrixSendNormals(draw->mNormals, 0, scale);
        }
        fn_80037BB4(0);
        fn_800375AC(mesh->mList, mesh->mListSize);
    }
}
