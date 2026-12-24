#include "Engine/Renderer.hpp"

#include "Engine/Dither.hpp"
#include "Engine/EnvironmentMap.hpp"
#include "Engine/FilterDefaults.hpp"
#include "Engine/Font.hpp"
#include "Engine/HighlightMap.hpp"
#include "Engine/ImageBanks.hpp"
#include "Engine/LightSets.hpp"
#include "Engine/MainLight.hpp"
#include "Engine/Math.hpp"
#include "Engine/MoviePlayer.hpp"
#include "Engine/ModelTextures.hpp"
#include "Engine/MovingTexture.hpp"
#include "Engine/PointLights.hpp"
#include "Engine/Reflection.hpp"
#include "Engine/ScreenMatrix.hpp"
#include "Engine/ScreenSprite.hpp"
#include "Engine/ShadingImage.hpp"
#include "Engine/Shadow.hpp"
#include "Engine/TerrainShading.hpp"
#include "Engine/TevColors.hpp"
#include "Engine/TextBox.hpp"
#include "Engine/TextureCache.hpp"
#include "Engine/VertexMesh.hpp"
#include "Engine/WireFrame.hpp"
#include "Game/Weather.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

void fn_7FD33910(Renderer* renderer, s32 buffers, u16 mapSize, s32 r6, s32 r7, s32 r8, s32 r9) {
    int i;
    GXColor ambient = {0, 0, 0, 255};
    MemClear(renderer, sizeof(Renderer));
    renderer->x00_.r = 255;
    renderer->x00_.g = 255;
    renderer->x00_.b = 255;
    renderer->x00_.a = 255;
    renderer->x54_ = r8;
    renderer->x58_ = r9;
    renderer->x5c_ = r6;
    renderer->x60_ = r7;
    renderer->mMapSize = mapSize;
    renderer->mNumBuffers = buffers;
    renderer->mDither = 25;
    renderer->mDitherKind = 1;
    renderer->mForeign = 1;
    renderer->mDetail = 1.0f;
    renderer->x1e4_ = 64;
    renderer->x188_ = 1;
    renderer->mHighlight = nullptr;
    renderer->mEnvironment = nullptr;
    for (i = 0; i < Renderer::kNumLights; i++) renderer->mLightsChanged[i] = 1;
    renderer->mPlain.mKind = 1;
    renderer->mPlain.mFlags = kMaterialNoDepthWrite;
    renderer->mPlain.mColor.r = 255;
    renderer->mPlain.mColor.g = 255;
    renderer->mPlain.mColor.b = 255;
    renderer->mPlain.mColor.a = 255;
    renderer->mView = reinterpret_cast<Mtx34*>(0xCDCDCDCD);
    ImageFilter filters[2];
    filters[0].mBias = 0.0f;
    filters[0].mClampBias = 0;
    filters[0].mAnisotropy = 0;
    filters[1].mBias = 0.0f;
    filters[1].mClampBias = 0;
    filters[1].mAnisotropy = 0;
    fn_7FD2BC68(filters);
    renderer->mTextures = fn_7FD405C8();
    fn_7FD347F0();
    fn_7FD40CF0();
    fn_7FD2E6F8(2000.0f, renderer->mNumBuffers, 1);
    fn_7FD2D79C(0);
    fn_7FD2DC14();
    SharedMaterialsInit();
    fn_7FD2AA6C();
    fn_7FD2BCD0();
    fn_7FD3DFA8();
    fn_7FD33140();
    fn_7FD40030();
    fn_7FD2F930();
    fn_7FD31344();
    WeatherInit();
    WireFrameSetup();
    fn_7FD30874();
    fn_7FD2AACC();
    fn_7FD31FB4();
    TevColorsInit();
    renderer->mLights = fn_7FD2DC70("default", &ambient, 1, 1);
    fn_7FD2DED4(1);
    fn_7FD34BA8();
    fn_7FD34BFC();
    fn_7FD2A270();
    fn_7FD34510(renderer);
}

TextureCache* fn_7FD33AC4(Renderer* renderer) { return renderer->mTextures; }

void fn_7FD33ACC(Renderer* renderer, Mtx34* view, const Vec3* eye) {
    fn_7FD2E900();
    renderer->x188_ = 0;
    renderer->mFrame++;
    fn_7FD33CCC(renderer, view, eye);
    for (int i = 0; i < Renderer::kNumLights; i++) renderer->mLightsChanged[i] = 1;
}

void fn_7FD33B58(Renderer* renderer, f32 delta) {
    renderer->x188_ = 1;
    fn_7FD404B8(delta);
    fn_7FD34898();
    fn_7FD2E924();
    fn_7FD2AB48(renderer->mDitherKind, 640);
    WeatherUpdate(delta);
    fn_800370B8(0);
    fn_7FD3DF84(renderer->mHighlight);
    fn_7FD30BB0(delta);
    fn_7FD3268C();
    renderer->mForeign = 1;
}

void fn_7FD33BDC(Renderer* renderer) {
    fn_7FD34C3C(0);
    renderer->mForeign = 1;
}

void fn_7FD33C14(Renderer* renderer) { renderer->mForeign = 0; }
u8 fn_7FD33C20(Renderer* renderer) { return renderer->mForeign; }
s32 fn_7FD33C28(Renderer* renderer) { return renderer->x5c_; }
s32 fn_7FD33C30(Renderer* renderer) { return renderer->x54_; }
u16 fn_7FD33C38(Renderer* renderer) { return renderer->mMapSize; }
Mtx34* fn_7FD33C40(Renderer* renderer) { return renderer->mView; }
Mtx34* fn_7FD33C48(Renderer* renderer) { return &renderer->mCamera; }
Vec3* fn_7FD33C50(Renderer* renderer) { return &renderer->mEye; }
GXTexObj* fn_7FD33C58(Renderer* renderer) { return &renderer->mEnvironment->mTexture; }
void* fn_7FD33C64(Renderer*, u8* r4) { return fn_7FD2DF70(r4); }
GXTexObj* fn_7FD33C88(Renderer* renderer) { return renderer->mHighlight->mTexture; }
s32 fn_7FD33C94(Renderer* renderer) { return renderer->mDepthTest; }
u8 fn_7FD33C9C(Renderer* renderer) { return renderer->x1e4_; }
void fn_7FD33CA4(Renderer*, u32 lights, const GXColor* ambient) { fn_7FD2DF2C(lights, ambient); }

void fn_7FD33CCC(Renderer* renderer, Mtx34* view, const Vec3* eye) {
    renderer->mView = view;
    renderer->mEye = *eye;
    fn_7FC904DC(&renderer->mCamera, view);
}

void fn_7FD33D10(Renderer* renderer, s32 test) {
    renderer->mDepthTest = test;
    fn_7FD34BA8();
}

void fn_7FD33D34(Renderer*, const void* r4) { fn_7FD2BC68(r4); }
void fn_7FD33D58(Renderer*, void* r4) { fn_7FD2BC98(r4); }
void fn_7FD33D7C(Renderer* renderer, u8 r4) { renderer->x1e4_ = r4; }

void fn_7FD33D84(Renderer*, s32 mode, u8 density, u8 r, u8 g, u8 b, u8 above, u8 waves, f32 rate, f32 start, f32 end, f32 near, f32 far,
                 f32 edge) {
    fn_7FD2CF18(mode);
    if (mode != 0) {
        WeatherSetFog(density, r, g, b, waves, rate, start, end, near, far, edge);
        WeatherSetAbove(above);
    }
}

void fn_7FD33E54(Renderer*, u8 density, u8 r, u8 g, u8 b, f32 start, f32 end, f32 near, f32 far) {
    WeatherSetFrom(density, r, g, b, start, end, near, far);
}
void fn_7FD33E84(Renderer*, u8 r, u8 g, u8 b, f32 start, f32 end, f32 edge) { WeatherAddLayer(r, g, b, start, end, edge); }
void fn_7FD33EB0(Renderer*) { WeatherSave(); }
void fn_7FD33ED0(Renderer*) { WeatherRestore(); }

void fn_7FD33EF0(Renderer* renderer) {
    renderer->mEnvironment = fn_7FD2AD30(renderer->mMapSize, renderer->x58_, renderer->x60_, "envmap/bespin");
    fn_7FD40634(renderer->mTextures, &renderer->mEnvironment->mTexture);
    fn_7FD406C8(renderer->mTextures);
}

void fn_7FD33F4C(Renderer* renderer) {
    if (renderer->mEnvironment != nullptr) {
        fn_7FD4067C(renderer->mTextures, &renderer->mEnvironment->mTexture);
        fn_7FD406C8(renderer->mTextures);
        fn_7FD2B254(renderer->mEnvironment);
        renderer->mEnvironment = nullptr;
    }
}

void fn_7FD33FA4(Renderer* renderer, const char* name) {
    renderer->mHighlight = fn_7FD3DEB0(name);
    fn_7FD40634(renderer->mTextures, renderer->mHighlight->mTexture);
    fn_7FD406C8(renderer->mTextures);
}

void fn_7FD33FF0(Renderer* renderer) {
    if (renderer->mHighlight != nullptr) {
        fn_7FD4067C(renderer->mTextures, renderer->mHighlight->mTexture);
        fn_7FD406C8(renderer->mTextures);
        fn_7FD3DF3C(renderer->mHighlight);
        renderer->mHighlight = nullptr;
    }
}

void fn_7FD34048(Renderer* renderer) {
    GXColor color = {255, 255, 255, 255};
    if (fn_7FD34A38(1)) fn_7FD2B3C8(renderer->mEnvironment, &renderer->mCamera, &color);
    fn_7FD408AC(&renderer->mEnvironment->mTexture);
}

void fn_7FD340A4(Renderer* renderer, void* const* textures) { fn_7FD2B2D8(renderer->mEnvironment, textures); }
void fn_7FD340C8(Renderer* renderer) { fn_7FD2B35C(renderer->mEnvironment); }

void fn_7FD340EC(Renderer* renderer) {
    fn_7FD2DD94(renderer);
    fn_7FD408AC(fn_7FD2DFC4());
}

u32 fn_7FD34114(Renderer*, const char* name, const ImageList* list, u8* pixels) { return fn_7FD40D34(name, list, pixels); }
void fn_7FD34140(Renderer*, u32 bank) { fn_7FD40DF8(bank); }
void fn_7FD34164(Renderer*, ModelTextures* textures, s32 r5) { ModelTexturesInit(textures, reinterpret_cast<const ImageFilter*>(r5)); }

f32 fn_7FD3418C(Renderer*, const Material* material, const GXColor* color, u8 lights, const Shadow* shadow, u32 detail, f32 fade) {
    return fn_7FD34F94(material, color, lights, shadow, detail, 0, fade);
}

f32 fn_7FD341C8(Renderer* renderer) { return renderer->mDetail; }
void fn_7FD341D0(Renderer* renderer, f32 x) { renderer->mDetail = x; }
u32 fn_7FD341D8(Renderer*, const char* name, const GXColor* ambient, u32 flags) { return fn_7FD2DC70(name, ambient, flags, 0); }

void fn_7FD34208(Renderer*, u32 lights, s32 r5, const GXColor* color, const Vec3* direction) {
    fn_7FD2EBE4(lights, r5, color, direction);
}

void fn_7FD34238(Renderer*, u32 lights, s32 r5, const u32* color, const Vec3* pos, f32 range) {
    fn_7FD2EC74(lights, r5, reinterpret_cast<const GXColor*>(color), pos, range);
}

void fn_7FD34268(Renderer*, u32 lights, s32 r5, const GXColor* color, const Vec3* pos, const Vec3* direction, f32 range, f32 angle) {
    fn_7FD2EFC0(lights, r5, color, pos, direction, range, angle);
}

void fn_7FD3429C(Renderer*, s32 r4) { fn_7FD2EBDC(r4); }
void fn_7FD342C0(Renderer*, u8 r4) { fn_7FD2D79C(r4); }

// Written out in each of the three pairs: as an inline function the registers differ.
#define ADD_CALLBACK(list, function) (list).mItems[(list).mCount++] = function
#define REMOVE_CALLBACK(list, function)                                                     \
    for (u32 i = 0; i < (list).mCount; i++) {                                               \
        if ((list).mItems[i] == function) {                                                 \
            for (u32 next = i + 1; next < (list).mCount; next++, i++) (list).mItems[i] = (list).mItems[next];   \
            (list).mCount--;                                                                \
            return;                                                                         \
        }                                                                                   \
    }

void fn_7FD342E4(Renderer* renderer, LightCallback function) { ADD_CALLBACK(renderer->mOnLight, function); }
void fn_7FD34300(Renderer* renderer, LightCallback function) { REMOVE_CALLBACK(renderer->mOnLight, function) }

void fn_7FD34378(Renderer* renderer, const Vec3* pos, f32 radius) {
    for (u32 i = 0; i < renderer->mOnLight.mCount; i++) renderer->mOnLight.mItems[i](pos, radius);
}

void fn_7FD343FC(Renderer* renderer, s32 light, bool changed) { renderer->mLightsChanged[light] = changed; }
u8 fn_7FD34408(Renderer* renderer, s32 light) { return renderer->mLightsChanged[light]; }
void fn_7FD34414(Renderer* renderer, u8 on) { renderer->mSeeThroughDepth = on; }
u8 fn_7FD3441C(Renderer* renderer) { return renderer->mSeeThroughDepth; }

void fn_7FD34424(Renderer* renderer, f32 depth) {
    fn_8003785C(60);
    fn_800322F4();
    fn_80031E54(9, 1);
    fn_80032340(0, 9, 1, 4, 0);
    fn_7FD34A78();
    fn_7FD34F94(&renderer->mPlain, &renderer->mPlain.mColor, 0, nullptr, 0, 0, 0.0f);
    fn_800333A4(3);
    fn_80037BB4(0);
    fn_80033130(0x90, 0, 3);
    GXPosition3f32(100.0f, 100.0f, depth);
    GXPosition3f32(-100.0f, 100.0f, depth);
    GXPosition3f32(50.0f, -100.0f, depth);
    fn_800333F4(1);
    renderer->mFarDepth = depth;
    fn_7FD34C0C();
}

void fn_7FD34510(Renderer* renderer) {
    if (0.0f != renderer->mFarDepth) {
        fn_800333F4(0);
        renderer->mFarDepth = 0.0f;
    }
    renderer->mDepthTest = 3;
}

void fn_7FD34560(Renderer*, GXTexObj* texture) { fn_7FD40914(texture); }
void fn_7FD34584(Renderer*, GXTexObj* texture) { fn_7FD40994(texture); }
void fn_7FD345A8(Renderer* renderer) { fn_7FD40A84(renderer->mTextures); }
u8 DitherStrength(Renderer* renderer) { return renderer->mDither; }

void fn_7FD345D4(Renderer* renderer, s32 kind, u8 strength) {
    renderer->mDitherKind = kind;
    renderer->mDither = strength;
}

void fn_7FD345E0(Renderer* renderer, DecalCallback function) { ADD_CALLBACK(renderer->mOnDecal, function); }
void fn_7FD345FC(Renderer* renderer, DecalCallback function) { REMOVE_CALLBACK(renderer->mOnDecal, function) }

void fn_7FD34674(Renderer* renderer, const Vec3* pos, void* texture, f32 radius) {
    for (u32 i = 0; i < renderer->mOnDecal.mCount; i++) renderer->mOnDecal.mItems[i](pos, texture, radius);
}

void fn_7FD346E8(Renderer* renderer, DecalCallback function) { ADD_CALLBACK(renderer->mOnWaterDecal, function); }
void fn_7FD34704(Renderer* renderer, DecalCallback function) { REMOVE_CALLBACK(renderer->mOnWaterDecal, function) }

void fn_7FD3477C(Renderer* renderer, const Vec3* pos, void* texture, f32 radius) {
    for (u32 i = 0; i < renderer->mOnWaterDecal.mCount; i++) renderer->mOnWaterDecal.mItems[i](pos, texture, radius);
}
