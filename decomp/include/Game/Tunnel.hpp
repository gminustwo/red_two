#pragma once

#include "Engine/Camera.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/QuadTreeStatic.hpp"
#include "Game/CameraView.hpp"
#include "Game/Craft.hpp"
#include "types.h"

// The tunnel through a Death Star: pieces in a row, of which only those near the camera are drawn. The game's own names
// for the parts: "piece", TunnelTree.

struct TunnelPiece {
    Vec3 mPos;
    Vec3 mAxisX;            // +0x0C
    Vec3 mAxisY;            // +0x18
    Vec3 mAxisZ;            // +0x24
    u8 mModel;              // +0x30
};
CHECK_SIZEOF(TunnelPiece, 0x34);

// Its level object, of the kind kObj8B.
struct TunnelObject {
    u8 x00_[0x4C];
    const char* mModel;     // +0x4C
    s32 mPiece;             // +0x50: which one it is, from 0
};
CHECK_OFFSETOF(TunnelObject, mPiece, 0x50);

struct TunnelTree : QuadTreeStatic {
    TunnelTree();           // the game has it only inside Tunnel's
#ifdef __MWERKS__           // the ones in its table are TunnelTreeRadius and TunnelTreePos
    virtual f32 GetRadius(u16 piece);
    virtual const Vec3* GetPos(u16 piece);
#endif
};
CHECK_SIZEOF(TunnelTree, 0x18);

struct Tunnel {
    enum { kMaxModels = 40 };

    const char* mNames[kMaxModels];
    StaticModel* mModels[kMaxModels];   // +0x0A0
    f32 mRadii[kMaxModels];             // +0x140
    s32 mNumPieces;         // +0x1E0
    TunnelPiece* mPieces;   // +0x1E4
    u8 mNumModels;          // +0x1E8
    bool mReady;            // +0x1E9: the tree is made
    u16 mCurrent;           // +0x1EA: the piece the camera is in
    TunnelTree mTree;       // +0x1EC

    Tunnel();               // 7FCA5910
};
CHECK_OFFSETOF(Tunnel, mPieces, 0x1E4);
CHECK_OFFSETOF(Tunnel, mTree, 0x1EC);
CHECK_SIZEOF(Tunnel, 0x204);

extern Tunnel* gTunnel;        // null without one

f32 TunnelTreeRadius(QuadTreeStatic* tree, u16 piece);
const Vec3* TunnelTreePos(QuadTreeStatic* tree, u16 piece);
void TunnelLoad();
void TunnelObjectSpawn(LevelObject* object);                // nothing: the pieces are there from the start
void TunnelDraw(Camera* camera);
void TunnelDrawPieces(Tunnel* tunnel, Camera* camera);
void TunnelFree();
bool TunnelHitRay(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length);
bool TunnelHitBall(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length, f32 radius);
// length gets shorter with each hit. The square is around center.
void TunnelHitNode(Tunnel* tunnel, const Vec3* from, const Vec3* way, f32* length, f32 radius, u32 what, RayHit* hit, bool* found,
                   const QuadStaticNode* node, const Vec3* center, f32 size);
bool TunnelAtStart();                                       // in the first ten pieces, or without a tunnel
