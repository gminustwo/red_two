#pragma once

#include "Engine/Material.hpp"
#include "Engine/Vec.hpp"
#include "Sdk/GX.hpp"
#include "types.h"

// Shapes made from a list of corners in one color, through which what lies behind looks warped: shock waves, the wakes over
// water, the panels of a core. All that are asked for in a frame are drawn at its end, from a copy of the picture so far.
struct VertexMesh {
    enum Kind {
        kInWorld,           // corners as they are
        kPlaced,            // with a matrix
        kWall,              // a round wall about the camera
        kPlacedWall         // a round wall with a matrix
    };

    s32 mKind;
    const Vec3* mCorners;
    Vec3* mPlaces;          // +0x08: on the texture, one for each corner; y is not used
    u16 mCount;             // +0x0C
    GXColor mColor;
    Material* mMaterial;    // +0x14
    Vec3 mCenter;           // +0x18
    f32 mRadius;
    Mtx34 mPlace;           // +0x28
    VertexMesh* mNext;      // +0x58
};
CHECK_OFFSETOF(VertexMesh, mColor, 0xE);
CHECK_OFFSETOF(VertexMesh, mCenter, 0x18);
CHECK_SIZEOF(VertexMesh, 0x5C);

struct RgbColor {
    u8 r, g, b;
};

struct VertexMeshes {
    enum { kNumMaterials = 5 };

    u8* mPixels;                    // the copy of the picture
    u32 mSize;
    u8 mLent;                       // +0x08: somebody uses the memory of the pixels
    GXTexObj mPicture;              // +0x0C
    u16 mWidth;
    u16 mHeight;                    // +0x2E
    GXTexObj mBubble2;              // +0x30
    GXTexObj mBubble3;
    GXTexObj mDustAlpha;            // +0x70
    GXTexObj mDust;
    GXTexObj mLavaAlpha;            // +0xB0
    Material mMaterials[kNumMaterials];     // +0xD0
    VertexMesh* mFirst;             // +0x620: to be drawn
};
CHECK_OFFSETOF(VertexMeshes, mPicture, 0xC);
CHECK_OFFSETOF(VertexMeshes, mMaterials, 0xD0);
CHECK_SIZEOF(VertexMeshes, 0x624);
extern VertexMeshes* lbl_800961F0;

void fn_7FD31FB4();                                         // before anything else
void fn_7FD31FF4();                                         // loads the textures, once a mission is there
void fn_7FD322A4();                                         // and frees them
void* fn_7FD32318(u32 size);                                // lends the memory of the picture; null if it is too small
void fn_7FD32348();                                         // gives it back
// boxCorners: which corners the texture is stretched over, null for all of them.
VertexMesh* fn_7FD32384(u32 kind, s32 material, const Vec3* corners, u16 count, const Vec3* boxCorners, s32 boxCount);
void fn_7FD32448(VertexMesh* mesh);                         // after its corners moved
void fn_7FD32484(VertexMesh* mesh);                                                     // deletes it
void fn_7FD324C4(VertexMesh* mesh, u8 alpha, const RgbColor* color, const Mtx34* place);   // draws it; color may be null
void fn_7FD3268C();                                         // each frame: the matrix from the view to the picture
void fn_7FD326E0();                                         // draws what was asked for
void fn_7FD327BC(VertexMesh* mesh);
void fn_7FD3297C(VertexMesh* mesh, const Vec3* corners, s32 count);     // makes mPlaces
bool fn_7FD32D2C(VertexMeshes* meshes);                     // copies the picture
void fn_7FD32E80(s32 parts, const Mtx34* place, f32 radius, f32 bottom, f32 top);      // a round wall
