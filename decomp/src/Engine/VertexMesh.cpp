#include "Engine/VertexMesh.hpp"

#include "Engine/Geometry.hpp"
#include "Engine/MaterialEdit.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/TevColors.hpp"
#include "Engine/TextureCache.hpp"
#include "Engine/Textures.hpp"
#include "Engine/Video.hpp"
#include "Game/Game.hpp"
#include "Game/Packages.hpp"
#include "Sdk/MTX.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"


VertexMeshes* lbl_800961F0;

static inline void InitTexture(GXTexObj* texture, const char* name) {
    ImageHeader* image = static_cast<ImageHeader*>(fn_7FD5A8A4(name, nullptr));
    fn_7FD2C894(texture, image, image + 1, 1);
}

static inline void SetWhite(Material* material) {
    material->mColor.r = 255;
    material->mColor.g = 255;
    material->mColor.b = 255;
    material->mColor.a = 255;
}

void fn_7FD31FB4() {
    VertexMeshes* meshes = static_cast<VertexMeshes*>(HeapAlloc(sizeof(VertexMeshes), 0));
    MemClear(meshes, sizeof(VertexMeshes));
    lbl_800961F0 = meshes;
}

void fn_7FD31FF4() {
    VertexMeshes* meshes = lbl_800961F0;
    fn_7FD322A4();
    meshes->mSize = fn_80034A10(320, 240, 4, false, 0);
    meshes->mPixels = static_cast<u8*>(HeapAlloc(meshes->mSize, 0));
    DCInvalidateRange(reinterpret_cast<u32>(meshes->mPixels), meshes->mSize);
    meshes->mWidth = 320;
    meshes->mHeight = 240;
    fn_80034C34(&meshes->mPicture, meshes->mPixels, meshes->mWidth, meshes->mHeight, 4, 0, 0, false);
    InitTexture(&meshes->mBubble2, "indBubble2");
    InitTexture(&meshes->mBubble3, "indBubble3");
    InitTexture(&meshes->mDustAlpha, "dustAlphamask");
    InitTexture(&meshes->mDust, "dust");
    InitTexture(&meshes->mLavaAlpha, "lavaAlphamask");

    Material* material = &meshes->mMaterials[1];
    material->mKind = 32;
    material->mFlags = 0x4002;
    material->x2c_ = 0.51f;
    SetWhite(material);
    fn_7FD412E0(material, 0, 0, &meshes->mBubble2);

    material = &meshes->mMaterials[0];
    material->mKind = 32;
    material->mFlags = 0x4002;
    material->x2c_ = 0.3f;
    SetWhite(material);
    fn_7FD412E0(material, 0, 0, &meshes->mBubble2);

    material = &meshes->mMaterials[2];
    material->mKind = 33;
    material->mFlags = 0x4002;
    material->x2c_ = 0.5f;
    SetWhite(material);
    fn_7FD412E0(material, 1, 0, &meshes->mBubble3);

    material = &meshes->mMaterials[3];
    material->mKind = 32;
    material->mFlags = 0x2804012;
    material->x2c_ = 0.75f;
    SetWhite(material);
    fn_7FD412E0(material, 0, 0, &meshes->mDust);
    fn_7FD412E0(material, 1, 1, &meshes->mDustAlpha);

    material = &meshes->mMaterials[4];
    material->mKind = 32;
    material->mFlags = 0x4012;
    material->x2c_ = 0.99f;
    SetWhite(material);
    fn_7FD412E0(material, 0, 0, &meshes->mBubble2);
    fn_7FD412E0(material, 1, 1, &meshes->mLavaAlpha);
    meshes->mFirst = nullptr;
}

void fn_7FD322A4() {
    VertexMeshes* meshes = lbl_800961F0;
    fn_7FD40994(&meshes->mPicture);
    fn_7FD40994(&meshes->mBubble2);
    fn_7FD40994(&meshes->mBubble3);
    fn_7FD40994(&meshes->mDustAlpha);
    fn_7FD40994(&meshes->mDust);
    fn_7FD40994(&meshes->mLavaAlpha);
    if (meshes->mPixels != nullptr) {
        HeapFree(meshes->mPixels);
        meshes->mPixels = nullptr;
        meshes->mSize = 0;
    }
}

void* fn_7FD32318(u32 size) {
    VertexMeshes* meshes = lbl_800961F0;
    if (meshes != nullptr && meshes->mSize >= size) {
        meshes->mLent = 1;
        return meshes->mPixels;
    }
    return nullptr;
}

void fn_7FD32348() {
    VertexMeshes* meshes = lbl_800961F0;
    if (meshes != nullptr) {
        meshes->mLent = 0;
        DCInvalidateRange(reinterpret_cast<u32>(meshes->mPixels), meshes->mSize);
    }
}

VertexMesh* fn_7FD32384(u32 kind, s32 material, const Vec3* corners, u16 count, const Vec3* boxCorners, s32 boxCount) {
    VertexMesh* mesh;
    VertexMeshes* meshes = lbl_800961F0;
    mesh = static_cast<VertexMesh*>(HeapAlloc(sizeof(VertexMesh), 0));
    MemClear(mesh, sizeof(VertexMesh));
    mesh->mKind = kind;
    mesh->mCorners = corners;
    mesh->mCount = count;
    mesh->mMaterial = &meshes->mMaterials[material];
    if (kind <= VertexMesh::kPlaced) {
        fn_7FD3297C(mesh, boxCorners != nullptr ? boxCorners : corners, boxCount != 0 ? boxCount : count);
        mesh->mRadius = BoundingSphere(&mesh->mCenter, corners, count);
    }
    return mesh;
}

void fn_7FD32448(VertexMesh* mesh) { mesh->mRadius = BoundingSphere(&mesh->mCenter, mesh->mCorners, mesh->mCount); }

void fn_7FD32484(VertexMesh* mesh) {
    if (mesh->mPlaces != nullptr) HeapFree(mesh->mPlaces);
    HeapFree(mesh);
}

static inline bool IsSeen(const VertexMesh* mesh, const Mtx34* place) {
    Vec3 pos;
    Vec3 axis;
    if (mesh->mKind == VertexMesh::kWall) return true;
    if (mesh->mKind == VertexMesh::kInWorld) return CameraSeesPoint(mesh->mRadius, &mesh->mCenter, &gGame.mCamera);
    if (mesh->mKind == VertexMesh::kPlacedWall) {
        axis.x = place->m[0][0];
        axis.y = place->m[1][0];
        axis.z = place->m[2][0];
        pos.x = place->m[0][3];
        pos.y = place->m[1][3];
        pos.z = place->m[2][3];
        return CameraSeesPoint(fn_7FC90A9C(&axis), &pos, &gGame.mCamera);
    }
    fn_7FC8F9F0(&pos, place, &mesh->mCenter);
    axis.x = place->m[0][0];
    axis.y = place->m[1][0];
    axis.z = place->m[2][0];
    return CameraSeesPoint(mesh->mRadius * fn_7FC90A9C(&axis), &pos, &gGame.mCamera);
}

void fn_7FD324C4(VertexMesh* mesh, u8 alpha, const RgbColor* color, const Mtx34* place) {
    VertexMeshes* meshes = lbl_800961F0;
    if (alpha != 0 && IsSeen(mesh, place)) {
        mesh->mColor = *(color != nullptr ? reinterpret_cast<const GXColor*>(color) : &lbl_80096208->mBlack);
        mesh->mColor.a = alpha;
        if (mesh->mKind == VertexMesh::kPlaced || mesh->mKind == VertexMesh::kPlacedWall) mesh->mPlace = *place;
        mesh->mNext = meshes->mFirst;
        meshes->mFirst = mesh;
    }
}

void fn_7FD3268C() {
    Mtx34 m;
    MTXLightPerspective(&m, gGame.mCamera.mFovY, gGame.mCamera.mAspect, 0.5f, -0.5f, 0.5f, 0.5f);
    fn_80037898(&m, 100, 0);
}

void fn_7FD326E0() {
    VertexMesh* mesh;
    VertexMeshes* meshes = lbl_800961F0;
    if (meshes->mFirst == nullptr) return;
    fn_7FD32D2C(meshes);
    fn_7FD34A78();
    fn_8003785C(0);
    fn_8003777C(fn_7FD33C40(lbl_80096200), 0);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 4, 0);
    fn_80032D4C();
    for (mesh = meshes->mFirst; mesh != nullptr; mesh = mesh->mNext) fn_7FD327BC(mesh);
    fn_7FD34C0C();
    meshes->mFirst = nullptr;
}

void fn_7FD327BC(VertexMesh* mesh) {
    fn_7FD34F94(mesh->mMaterial, &mesh->mMaterial->mColor, 0, nullptr, 0, 0, 0.0f);
    fn_7FD2CBA4(0, reinterpret_cast<const Color*>(&mesh->mColor));
    fn_800333A4(0);
    s32 i;
    switch (mesh->mKind) {
    case VertexMesh::kInWorld:
        fn_80033130(0x80, 0, mesh->mCount);
        for (i = 0; i < mesh->mCount; i++) {
            GXPosition3f32(mesh->mCorners[i].x, mesh->mCorners[i].y, mesh->mCorners[i].z);
            GXTexCoord2f32(mesh->mPlaces[i].x, mesh->mPlaces[i].z);
        }
        break;
    case VertexMesh::kPlaced:
        fn_80033130(0x80, 0, mesh->mCount);
        for (i = 0; i < mesh->mCount; i++) {
            Vec3 corner;
            fn_7FC8F9F0(&corner, &mesh->mPlace, &mesh->mCorners[i]);
            GXPosition3f32(corner.x, corner.y, corner.z);
            GXTexCoord2f32(mesh->mPlaces[i].x, mesh->mPlaces[i].z);
        }
        break;
    case VertexMesh::kWall: fn_7FD32E80(24, nullptr, 3250.0f, 750.0f, -200.0f); break;
    case VertexMesh::kPlacedWall: fn_7FD32E80(12, &mesh->mPlace, 1.0f, 1.0f, 0.0f); break;
    }
}

void fn_7FD3297C(VertexMesh* mesh, const Vec3* corners, s32 count) {
    Vec3 axis;
    Vec3 scale;
    Vec3 least;
    Vec3 most;
    Vec3 center;
    Vec3 normal;
    Vec3 first;
    Vec3 second;
    Vec4 turn;
    Mtx34 flat;
    Vec3 corner;
    s32 i;
    mesh->mPlaces = static_cast<Vec3*>(HeapAlloc(mesh->mCount * sizeof(Vec3), 0));
    VecSub(&first, &mesh->mCorners[1], &mesh->mCorners[0]);
    VecSub(&second, &mesh->mCorners[2], &mesh->mCorners[0]);
    fn_7FC90D50(&first);
    fn_7FC90D50(&second);
    fn_7FC8FC40(&normal, &first, &second);
    fn_7FC90D50(&normal);

    // Lays them flat.
    f32 dot = VecDot(&normal, &lbl_7FDCA040);
    if (dot > -0.999999f && dot < 0.999999f) {
        fn_7FC8FC40(&axis, &normal, &lbl_7FDCA040);
        f32 twice = fn_7FC8E954(2.0f * (1.0f + dot));
        f32 part = 1.0f / twice;
        turn.x = axis.x * part;
        turn.y = axis.y * part;
        turn.z = axis.z * part;
        turn.w = 0.5f * twice;
        fn_7FC8F304(&flat, &turn);
    } else {
        fn_7FC8FC80(&flat);
    }

    least.x = 1e20f;
    most.x = -1e20f;
    least.y = 1e20f;
    most.y = -1e20f;
    least.z = 1e20f;
    most.z = -1e20f;
    for (i = 0; i < count; i++) {
        fn_7FC8F9F0(&corner, &flat, &corners[i]);
        if (corner.x > most.x) most.x = corner.x;
        if (corner.y > most.y) most.y = corner.y;
        if (corner.z > most.z) most.z = corner.z;
        if (corner.x < least.x) least.x = corner.x;
        if (corner.y < least.y) least.y = corner.y;
        if (corner.z < least.z) least.z = corner.z;
    }
    VecScaledSum(&center, &least, &most, 0.5f);
    const f32 depth = FAbs(most.z - least.z);
    const f32 width = FAbs(most.x - least.x);
    scale.x = 1.0f / width;
    scale.y = 1.0f;
    scale.z = 1.0f / depth;
    for (i = 0; i < mesh->mCount; i++) {
        fn_7FC8F9F0(&mesh->mPlaces[i], &flat, &mesh->mCorners[i]);
        VecSub(&mesh->mPlaces[i], &mesh->mPlaces[i], &center);
        VecMul(&mesh->mPlaces[i], &mesh->mPlaces[i], &scale);
        mesh->mPlaces[i].x = FClamp(0.5f + mesh->mPlaces[i].x, 0.0f, 1.0f);
        mesh->mPlaces[i].z = FClamp(0.5f + mesh->mPlaces[i].z, 0.0f, 1.0f);
    }
}

static inline bool CopyPicture(VertexMeshes* meshes, s32 width, u16 height) {
    u16 half = height >> 1;
    if (width < 16 || static_cast<s32>(height) < 16) return false;
    fn_8003351C(0, 0, 640, height);
    fn_80033620(meshes->mWidth, meshes->mHeight, 4, true);
    fn_8003395C(false, nullptr, false, nullptr);
    fn_80033D10(meshes->mPixels, false);
    if (!VideoIsWide()) {
        // The rest, which the copy above does not reach, a guess.
        fn_8003351C(0, 16, 640, 16);
        fn_80033D10(meshes->mPixels, false);
        s32 lines = 16;
        fn_8003351C(0, 480 - lines * 2, 640, 16);
        fn_80033D10(meshes->mPixels + ((480 - lines) >> 1) * meshes->mWidth * 2, false);
    }
    fn_7FD40914(&meshes->mPicture);
    fn_7FD40A08(&meshes->mPicture, meshes->mPixels, meshes->mWidth, half, 4, 0, 0, false);
    return true;
}

bool fn_7FD32D2C(VertexMeshes* meshes) { return CopyPicture(meshes, 640, VideoIsWide() ? 264 : 480); }

void fn_7FD32E80(s32 parts, const Mtx34* place, f32 radius, f32 bottom, f32 top) {
    const f32 eyeX = fn_7FD33C50(lbl_80096200)->x;
    const f32 eyeZ = fn_7FD33C50(lbl_80096200)->z;
    fn_80033130(0x98, 0, (parts + 1) * 2);
    for (s32 i = 0; i <= parts; i++) {
        Vec3 a;
        Vec3 b;
        f32 x;
        f32 z = fn_7FC8E3E8(3.1415927f * (2.0f * i) / parts, &x);
        const f32 along = static_cast<f32>(i) / parts;
        if (place != nullptr) {
            x *= radius;
            z *= radius;
            a.x = x;
            a.y = top;
            a.z = z;
            b.x = x;
            b.y = bottom;
            b.z = z;
            fn_7FC8F9F0(&a, place, &a);
            fn_7FC8F9F0(&b, place, &b);
            GXPosition3f32(a.x, a.y, a.z);
            GXTexCoord2f32(along, 1.0f);
            GXPosition3f32(b.x, b.y, b.z);
            GXTexCoord2f32(along, 0.0f);
        } else {
            const f32 moveX = x * radius;
            const f32 moveZ = z * radius;
            x = eyeX + moveX;
            const f32 atZ = eyeZ + moveZ;
            GXPosition3f32(x, top, atZ);
            GXTexCoord2f32(along, 0.0f);
            GXPosition3f32(x, bottom, atZ);
            GXTexCoord2f32(along, 1.0f);
        }
    }
}
