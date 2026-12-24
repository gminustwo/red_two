#include "Engine/WireFrame.hpp"

#include "Engine/BuiltInPictures.hpp"
#include "Engine/MaterialEdit.hpp"
#include "Engine/Renderer.hpp"
#include "Engine/Textures.hpp"
#include "Engine/VertexMesh.hpp"
#include "Sdk/GX.hpp"
#include "Sdk/OS.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Memory.hpp"

struct WireFrameLook {
    GXTexObj mTexture;
    Material mMaterial;
};
CHECK_SIZEOF(WireFrameLook, 0x130);

enum { kMaxListSize = 0x20000 };

WireFrameLook* lbl_80096248;

void WireFrameSetup() {
    Material* material;
    WireFrameLook* look = static_cast<WireFrameLook*>(HeapAlloc(sizeof(WireFrameLook), 0));
    MemClear(look, sizeof(WireFrameLook));
    material = &look->mMaterial;
    material->mKind = 2;
    material->mFlags = kMaterialBlend | 2;
    material->mColor.r = 255;
    material->mColor.g = 255;
    material->mColor.b = 255;
    material->mColor.a = 255;
    ImageHeader* image = fn_7FD330A8(1);
    fn_7FD2C894(&look->mTexture, image, image + 1, 1);
    fn_7FD412E0(material, 0, 0, &look->mTexture);
    lbl_80096248 = look;
}

WireFrame* WireFrameCreate(ModelCollision* collision) {
    bool own;
    void* list = fn_7FD32318(kMaxListSize);
    if (!list) {
        list = HeapAlloc(kMaxListSize, 0);
        own = true;
    } else {
        own = false;
    }
    DCInvalidateRange(reinterpret_cast<u32>(list), kMaxListSize);
    fn_80037410(list, kMaxListSize);
    fn_80032BAC();
    WireFrameDrawParts(collision, 0);
    u32 size = fn_800374D8();
    if (size == 0) {
        LogPrintf("*** WARNING *** opkgWireFrame_Create();: DL overrun, memory corrupted!\n");
        HeapFree(list);         // a mistake of the game if the memory was only lent
        return nullptr;
    }
    if (own) {
        HeapFree(list);
    } else {
        fn_7FD32348();
    }

    WireFrame* frame = static_cast<WireFrame*>(HeapAlloc(sizeof(WireFrame), 0));
    MemClear(frame, sizeof(WireFrame));
    size = (size + 63) & ~31;
    frame->mList = HeapAlloc(size, 0);
    DCInvalidateRange(reinterpret_cast<u32>(frame->mList), size);
    fn_80037410(frame->mList, size);
    fn_80032BAC();
    WireFrameDrawParts(collision, 0);
    frame->mSize = fn_800374D8();
    return frame;
}

void WireFrameFree(WireFrame* frame) {
    HeapFree(frame->mList);
    HeapFree(frame);
}

void WireFrameDraw(WireFrame* frame, const Mtx34* place, const ModelColor* color, u32 width, u8 placed) {
    WireFrameLook* look = lbl_80096248;
    fn_7FD34BA8();
    fn_7FD34A78();
    fn_7FD34F94(&look->mMaterial, reinterpret_cast<const GXColor*>(color), 0, nullptr, 0, false, 0.0f);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80031E54(13, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_80032340(0, 13, 1, 0, 0);
    fn_8003785C(0);
    if (!placed) {
        Mtx34 m;
        fn_7FC90610(&m, fn_7FD33C40(lbl_80096200), place);
        fn_8003777C(&m, 0);
    } else {
        fn_8003777C(place, 0);
    }
    fn_80033340(0, true, false);
    fn_80033294(width, 5);
    fn_80037BB4(0);
    fn_800375AC(frame->mList, frame->mSize);
}

void WireFrameDrawParts(ModelCollision* collision, s32 which) {
    ModelHitParts* parts = (&collision->mParts)[which];
    for (int i = 0; i < parts->mCount; i++) {
        ModelHitPart* part = &parts->mParts[i];
        WireFrameDrawNode(collision, &reinterpret_cast<ModelHitTree*>(part->mTree)->mRoot);
    }
}

void WireFrameDrawNode(ModelCollision* collision, ModelShapeNode* node) {
    if (node->mPolygons.mCount != 0) WireFrameDrawPolygons(&node->mPolygons, collision->mPoints);
    for (int i = 0; i < 8; i++) {
        if (node->mChildren[i]) WireFrameDrawNode(collision, node->mChildren[i]);
    }
}

static inline int PolygonStride(const ModelPolygon* polygon) {
    if (polygon->mKind == 0) return 1;
    if (polygon->mKind == 3) return 3;
    return 2;
}

// The picture's coordinate alternates between its ends from corner to corner.
void WireFrameDrawPolygons(const ModelPolygonList* polygons, const Vec3* points) {
    u8 end;
    int i;
    u32 first;
    const u8* at = reinterpret_cast<const u8*>(&polygons->mFirst);
    end = 0;
    for (i = 0; i < polygons->mCount; i++) {
        const ModelPolygon* const polygon = reinterpret_cast<const ModelPolygon*>(at);
        fn_80033130(0xB0, 0, polygon->mCount + 1);
        for (int k = 0; k < polygon->mCount; k++) {
            // a mistake of the game: kinds 2 and 3 have more than one number for a corner, too
            u32 point;
            if (polygon->mKind == 1) {
                point = polygon->mPoints[k * 2];
            } else {
                point = polygon->mPoints[k];
            }
            if (k == 0) first = point;
            GXPosition3f32(points[point].x, points[point].y, points[point].z);
            GXTexCoord2u8(0, end);
            end ^= 1;
        }
        const Vec3* pos = &points[first];
        GXPosition3f32(pos->x, pos->y, pos->z);
        GXTexCoord2u8(0, end);
        const int size = PolygonStride(polygon) * 2;
        const u32 bytes = size * polygon->mCount;
        at += 8 + bytes;
    }
}
