#pragma once

#include "Engine/LightSets.hpp"
#include "Engine/Material.hpp"
#include "Engine/Vec.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// The renderer (7FD33910 to 7FD347F0): what the rest of the game asks for goes through it, mostly to files of its own.

struct EnvironmentMap;                                      // fn_7FD2AD30 makes it
struct HighlightMap;                                       // fn_7FD3DEB0 makes it
struct ImageList;
struct ModelCorners;
struct ModelTextures;
struct TextureCache;                                        // fn_7FD405C8 makes it

// Functions to call at some point of a frame.
template <class T>
struct RendererCallbacks {
    enum { kMax = 4 };

    u32 mCount;
    T mItems[kMax];
};
typedef void (*LightCallback)(const Vec3* pos, f32 radius);                  // a new light
typedef void (*DecalCallback)(const Vec3* pos, void* texture, f32 radius);  // a new picture on the ground or on water

struct Renderer {
    enum { kNumLights = 8 };

    GXColor x00_;
    s32 mFrame;                     // +0x04
    Mtx34* mView;                   // +0x08: from the world to the camera
    Mtx34 mCamera;                  // +0x0C: and back
    Vec3 mEye;                      // +0x3C
    EnvironmentMap* mEnvironment;   // +0x48
    HighlightMap* mHighlight;       // +0x4C
    u16 mMapSize;                   // +0x50: of the environment map, a guess
    s32 x54_;                       // these four: into how many parts spheres are divided, a guess
    s32 x58_;
    s32 x5c_;
    s32 x60_;
    u32 mLights;                    // +0x64: the first set of lights
    TextureCache* mTextures;        // +0x68
    s32 mDepthTest;                 // +0x6C: GX's number, 3 for "less or equal"
    f32 mFarDepth;                  // +0x70: not 0 between fn_7FD34424 and fn_7FD34510
    u8 mSeeThroughDepth;            // +0x74: whether see-through materials write their depth
    u8 x75_[3];
    Material mPlain;                // +0x78: writes depth only
    u8 x188_;
    u8 mLightsChanged[kNumLights];  // +0x189
    u8 x191_[3];
    RendererCallbacks<LightCallback> mOnLight;      // +0x194
    RendererCallbacks<DecalCallback> mOnDecal;     // +0x1A8
    RendererCallbacks<DecalCallback> mOnWaterDecal;  // +0x1BC
    s32 mNumBuffers;                // +0x1D0
    u8 mDither;                     // +0x1D4: how strong the pattern over the picture is
    s32 mDitherKind;                // +0x1D8
    u8 mForeign;                    // +0x1DC: somebody drew with other means, see fn_7FD33BDC
    f32 mDetail;                    // +0x1E0
    u8 x1e4_;
};
CHECK_OFFSETOF(Renderer, mPlain, 0x78);
CHECK_OFFSETOF(Renderer, mOnLight, 0x194);
CHECK_OFFSETOF(Renderer, mNumBuffers, 0x1D0);
CHECK_SIZEOF(Renderer, 0x1E8);
extern Renderer* lbl_80096200;                              // null until it is made
extern u32 lbl_8009611C;                                    // the mission's set of lights, see LevelLights

// 1 for a box that the camera is no more than `from` away from, up to 1 + most at from + over and beyond
f32 fn_7FD2A018(const Mtx34* matrix, const ModelCorners* box, f32 from, f32 over, f32 most);
u32 fn_7FD2CF18(u32 value);                                 // something of the renderer; returns the old one
void fn_7FD33910(Renderer* renderer, s32 buffers, u16 mapSize, s32 r6, s32 r7, s32 r8, s32 r9);         // sets everything up
TextureCache* fn_7FD33AC4(Renderer* renderer);
void fn_7FD33ACC(Renderer* renderer, Mtx34* view, const Vec3* eye);     // a new picture
void fn_7FD33B58(Renderer* renderer, f32 delta);            // before it is drawn
void fn_7FD33BDC(Renderer* renderer);                       // before drawing with other means than its own
void fn_7FD33C14(Renderer* renderer);                       // the renderer draws again
u8 fn_7FD33C20(Renderer* renderer);
s32 fn_7FD33C28(Renderer* renderer);
s32 fn_7FD33C30(Renderer* renderer);
u16 fn_7FD33C38(Renderer* renderer);
Mtx34* fn_7FD33C40(Renderer* renderer);                     // from the world to the camera
Vec3* fn_7FD33C50(Renderer* renderer);                      // where its eye is
Mtx34* fn_7FD33C48(Renderer* renderer);                     // from the camera to the world
GXTexObj* fn_7FD33C58(Renderer* renderer);                  // the environment map
void* fn_7FD33C64(Renderer* renderer, u8* r4);
GXTexObj* fn_7FD33C88(Renderer* renderer);                  // the picture of highlights
s32 fn_7FD33C94(Renderer* renderer);                        // the depth test
u8 fn_7FD33C9C(Renderer* renderer);
void fn_7FD33CA4(Renderer* renderer, u32 lights, const GXColor* ambient);
void fn_7FD33CCC(Renderer* renderer, Mtx34* view, const Vec3* eye);
void fn_7FD33D10(Renderer* renderer, s32 test);
void fn_7FD33D34(Renderer* renderer, const void* r4);
void fn_7FD33D58(Renderer* renderer, void* r4);
void fn_7FD33D7C(Renderer* renderer, u8 r4);
// The fog of the mission.
void fn_7FD33D84(Renderer* renderer, s32 mode, u8 density, u8 r, u8 g, u8 b, u8 above, u8 waves, f32 rate, f32 start, f32 end, f32 near, f32 far,
                 f32 edge);
void fn_7FD33E54(Renderer* renderer, u8 density, u8 r, u8 g, u8 b, f32 start, f32 end, f32 near, f32 far);
void fn_7FD33E84(Renderer* renderer, u8 r, u8 g, u8 b, f32 start, f32 end, f32 edge);
void fn_7FD33EB0(Renderer* renderer);
void fn_7FD33ED0(Renderer* renderer);
void fn_7FD33EF0(Renderer* renderer);                       // makes the environment map
void fn_7FD33F4C(Renderer* renderer);                       // and deletes it
void fn_7FD33FA4(Renderer* renderer, const char* name);     // the same with the picture of highlights
void fn_7FD33FF0(Renderer* renderer);
void fn_7FD34048(Renderer* renderer);
void fn_7FD340A4(Renderer* renderer, void* const* textures);        // six others for the environment map: see fn_7FD2B2D8
void fn_7FD340C8(Renderer* renderer);                       // its own again
void fn_7FD340EC(Renderer* renderer);
u32 fn_7FD34114(Renderer* renderer, const char* name, const ImageList* list, u8* pixels);      // more pictures; see fn_7FD40D34
void fn_7FD34140(Renderer* renderer, u32 bank);
void fn_7FD34164(Renderer* renderer, ModelTextures* textures, s32 r5);
f32 fn_7FD3418C(Renderer* renderer, const Material* material, const GXColor* color, u8 lights, const Shadow* shadow, u32 detail,
                 f32 fade);
f32 fn_7FD341C8(Renderer* renderer);
void fn_7FD341D0(Renderer* renderer, f32 x);
u32 fn_7FD341D8(Renderer* renderer, const char* name, const GXColor* ambient, u32 flags);       // a new set of lights
void fn_7FD34208(Renderer* renderer, u32 lights, s32 r5, const GXColor* color, const Vec3* direction);
void fn_7FD34238(Renderer* renderer, u32 lights, s32 r5, const u32* color, const Vec3* pos, f32 range);   // for this frame
void fn_7FD34268(Renderer* renderer, u32 lights, s32 r5, const GXColor* color, const Vec3* pos, const Vec3* direction, f32 range,
                 f32 angle);
void fn_7FD3429C(Renderer* renderer, s32 r4);
void fn_7FD342C0(Renderer* renderer, u8 r4);
void fn_7FD342E4(Renderer* renderer, LightCallback function);
void fn_7FD34300(Renderer* renderer, LightCallback function);           // takes it out
void fn_7FD34378(Renderer* renderer, const Vec3* pos, f32 radius);
void fn_7FD343FC(Renderer* renderer, s32 light, bool changed);
u8 fn_7FD34408(Renderer* renderer, s32 light);
void fn_7FD34414(Renderer* renderer, u8 on);
u8 fn_7FD3441C(Renderer* renderer);
void fn_7FD34424(Renderer* renderer, f32 depth);            // cuts the cockpit's windows out, a guess
void fn_7FD34510(Renderer* renderer);                       // ends that
void fn_7FD34560(Renderer* renderer, GXTexObj* texture);    // its pixels are new
void fn_7FD34584(Renderer* renderer, GXTexObj* texture);        // forgets a texture
void fn_7FD345A8(Renderer* renderer);
u8 DitherStrength(Renderer* renderer);
void fn_7FD345D4(Renderer* renderer, s32 kind, u8 strength);
void fn_7FD345E0(Renderer* renderer, DecalCallback function);
void fn_7FD345FC(Renderer* renderer, DecalCallback function);          // takes it out
void fn_7FD34674(Renderer* renderer, const Vec3* pos, void* texture, f32 radius);
void fn_7FD346E8(Renderer* renderer, DecalCallback function);
void fn_7FD34704(Renderer* renderer, DecalCallback function);          // takes it out
void fn_7FD3477C(Renderer* renderer, const Vec3* pos, void* texture, f32 radius);

// Lights that last for this frame. r4: 0, 2 or 4; the second one has a cone.
void fn_7FD2EC74(u32 lights, u32 r4, const GXColor* color, const Vec3* pos, f32 range);
void fn_7FD2EFC0(u32 lights, u32 r4, const GXColor* color, const Vec3* pos, const Vec3* direction, f32 range, f32 angle);
