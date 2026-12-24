#pragma once

#include "Engine/Camera.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/QuadTreeStatic.hpp"
#include "Game/CameraView.hpp"
#include "types.h"

// The trees of a level: some at places of their own, some spread over areas, and in two missions a square of them that
// moves along with the camera. "Decoration" is the game's own word (the class DecorationTree).

struct Decoration {
    enum { kAround = 1 };               // one of those around the camera

    Vec3 mPos;
    s8 mAxes[3][3];         // +0x0C: in 1/127
    u8 mScale;              // +0x15: in 1/128
    u8 mModel;              // +0x16
    bool mOn;               // +0x17
    u8 mFlags;              // +0x18
    u8 mRed, mGreen, mBlue;
};
CHECK_SIZEOF(Decoration, 0x1C);

struct DecorationModel {
    enum { kNumLevels = 4 };

    StaticModel* mLevels[kNumLevels];   // the first has the most detail
    f32 mRadius;            // +0x10
    u8 mNumLevels;          // +0x14
};
CHECK_SIZEOF(DecorationModel, 0x18);

// A place in the square around the camera.
struct DecorationCell {
    s16 x, z;
};

struct DecorationTree : QuadTreeStatic {
    Decoration* mItems;     // +0x18
    DecorationModel* mModels;       // +0x1C
    s16 mCount;             // +0x20
    s16 mNumFixed;          // +0x22: the others are those around the camera
    s16 mHalfWidth;         // +0x24: of the square, without the middle
    s16 mWidth;             // +0x26: 0 without a square
    f32 mSpacing;           // +0x28
    f32 mMinHeight;         // +0x2C: the ground around the camera has to be higher for a tree
    u8 mNumModels;          // +0x30
    u8 mNumPlaced;          // +0x31: the models before this one have places of their own
    u8 mFirstSpread;        // +0x32: from this one on they are for the areas and the square
    u8 x33_;
    DecorationCell mMiddle; // +0x34: the camera's cell
    f32 mMiddleX;           // +0x38: its middle
    f32 mMiddleZ;

    DecorationTree();       // 7FCA307C
#ifdef __MWERKS__           // the ones in its table are DecorationTreeRadius and DecorationTreePos
    virtual f32 GetRadius(u16 item);
    virtual const Vec3* GetPos(u16 item);
#endif
};
CHECK_OFFSETOF(DecorationTree, mMiddle, 0x34);
CHECK_SIZEOF(DecorationTree, 0x40);

// What the parts of the game call.
struct DecorationHolder {
    DecorationTree* mTree;              // null if the level has none
    u32 x04_;
};
extern DecorationHolder gDecorations;

f32 DecorationTreeRadius(QuadTreeStatic* tree, u16 item);
const Vec3* DecorationTreePos(QuadTreeStatic* tree, u16 item);
void DecorationsLoad(DecorationHolder* holder);
void DecorationsUpdate(DecorationHolder* holder, f32 dt);
void DecorationsDraw(DecorationHolder* holder, Camera* camera);
void DecorationsFree(DecorationHolder* holder);
f32 DecorationRadius(DecorationHolder* holder, u32 item);
const Vec3* DecorationPos(DecorationHolder* holder, u32 item);
// For RaysAddGround. The second one is as thick as radius.
bool DecorationsHitRay(const Vec3* from, const Vec3* way, f32 length, u32 what, RayHit* hit);
bool DecorationsHitBall(const Vec3* from, const Vec3* way, f32 length, u32 what, RayHit* hit, f32 radius);

DecorationTree* DecorationTreeDelete(DecorationTree* tree, s16 kind);       // the destructor; kind > 0 frees it too
s32 DecorationTreeMake(DecorationTree* tree);                               // 0 if the level has none
void DecorationTreeUpdate(DecorationTree* tree);
void DecorationTreeDraw(DecorationTree* tree, Camera* camera);
void DecorationTreeFollow(DecorationTree* tree, const Vec3* eye);           // moves the square with the camera
void DecorationTreePlace(DecorationTree* tree, s32 item, const Vec3* pos);  // somewhere near there
void DecorationTreePlaceAll(DecorationTree* tree, const Vec3* eye);
s16 DecorationTreeNumber(const DecorationTree* tree, const DecorationCell* cell);
// What a node has on the way. length gets shorter with each hit; size is half the edge of the node's square.
void DecorationTreeHit(DecorationTree* tree, const Vec3* from, const Vec3* way, f32* length, f32 radius, u32 what, RayHit* hit,
                       bool* found, const QuadStaticNode* node, const Vec3* center, f32 size);
