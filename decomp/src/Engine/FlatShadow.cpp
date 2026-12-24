#include "Engine/FlatShadow.hpp"

#include "Engine/TextureCache.hpp"
#include "Engine/Material.hpp"
#include "Engine/Math.hpp"
#include "Engine/ModelBody.hpp"
#include "Engine/Renderer.hpp"
#include "Sdk/GX.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

FlatShadow* FlatShadowNew(u16 width, u16 height, s32 format, u8 gray, ModelBody* body) {
    FlatShadow* shadow = static_cast<FlatShadow*>(HeapAlloc(sizeof(FlatShadow), 0));
    MemClear(shadow, sizeof(FlatShadow));
    shadow->mPixels = HeapAlloc(fn_80034A10(width, height, format, 0, 0), 0);
    fn_80034C34(&shadow->mTexture, shadow->mPixels, width, height, format, 0, 0, 0);
    fn_80034ED0(&shadow->mTexture, 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    shadow->mWidth = width;
    shadow->mHeight = height;
    shadow->mBody = body;
    shadow->mGray = gray;
    return shadow;
}

void FlatShadowDelete(FlatShadow* shadow) {
    fn_7FD40994(&shadow->mTexture);
    HeapFree(shadow->mPixels);
    HeapFree(shadow);
}

void FlatShadowRender(FlatShadow* shadow, const Mtx34* place) {
    Vec3 eye, center, up;
    Mtx34 modelView, view;
    Mtx44 projection;
    const ObjectSphere* sphere;
    const Vec3* toSun;
    ModelBody* body = shadow->mBody;
    sphere = ModelBodySphere(body);
    toSun = &lbl_800961A0->mToSun;
    center = sphere->mCenter;
    fn_7FC8F9F0(&center, place, &center);
    const f32 radius = sphere->mRadius;
    shadow->mRadius = radius;
    fn_7FC90E7C(&up, toSun);
    VecSubScaled(&eye, &center, toSun, 15.0f);
    fn_7FC90BA4(&view, &eye, &up, &center);
    fn_7FC90610(&modelView, &view, place);
    FlatShadowSetMatrix(shadow, &view);
    if (FlatShadowInSight(shadow, 0.0f)) {
        fn_80037A9C(1.0f, 33.0f, shadow->mWidth - 1.0f, shadow->mHeight - 1.0f, 0.0f, 1.0f);
        fn_80037AC0(1, 33, shadow->mWidth - 2, shadow->mHeight - 2);
        fn_8002FF74(&projection, radius, -radius, -radius, radius, 0.01f, 15000.0f);
        fn_8003761C(&projection, 1);
        FlatShadowSetMaterial(shadow->mGray);
        fn_7FD25E08(body, &modelView, false, 0xDA, 0.0f, nullptr, 0, 1, 0.0f);
        fn_8003351C(0, 32, shadow->mWidth, shadow->mHeight);
        fn_80033620(shadow->mWidth, shadow->mHeight, 32, 0);
        fn_8003395C(0, nullptr, 0, nullptr);
        fn_80033D10(shadow->mPixels, 1);
        fn_80032D4C();
        fn_7FD40914(&shadow->mTexture);
    }
}

void FlatShadowSetMaterial(u8 gray) {
    const GXColor white = {255, 255, 255, 255};
    Material material;
    MemClear(&material, sizeof(material));
    material.mKind = 1;
    material.mFlags = 0x20002;
    material.mColor.r = gray;
    material.mColor.g = gray;
    material.mColor.b = gray;
    material.mColor.a = 255;
    fn_7FD34A78();
    fn_7FD34F94(&material, &white, 0, nullptr, 0, 0, 0.0f);
}
