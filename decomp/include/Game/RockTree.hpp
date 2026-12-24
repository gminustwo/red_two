#pragma once

#include "Engine/Vec.hpp"
#include "types.h"

// The tree that finds rocks: cubes, each split into eight once more than four rocks are in it. Rocks are
// numbers here, those of RockField::mRocks.

struct RockNode;
struct RockLeaf {
    u32* mNumbers;
    Vec3 mMiddle;               // +0x04
    f32 mHalf;                  // +0x10: half its size
    u16 mCount;                 // +0x14: how many mNumbers has
};
struct RockNode {
    enum { kNumChildren = 8, kMostNumbers = 4 };

    bool mSplit;
    union {
        RockLeaf mLeaf;                     // +0x04: while it isn't split
        RockNode* mChildren[kNumChildren];  // +0x04: and when it is
    };
};
CHECK_SIZEOF(RockNode, 0x24);

// The leaves an rock is in.
struct RockLeaves {
    enum { kMost = 8, kNobody = 0x69 };

    RockNode* mNodes[kMost];
    Vec3 mLow;                  // +0x20: while the middle of the rock stays between these two, they are right
    Vec3 mHigh;                 // +0x2C
    u8 mCount;                  // +0x38
};
CHECK_SIZEOF(RockLeaves, 0x3C);

enum { kNumRockNodes = 0xABE };

extern RockNode* gRockRoot;
extern RockNode* gRockNodes;            // room for kNumRockNodes; more of them are allocated one by one
extern u32* gRockNumbers;                   // the lists of all leaves as they were in the beginning
extern RockLeaves* gRockLeaves;         // by the rock's number
extern u16 gNumRockNodes;
extern u16 gNumRockNumbers;

// The middle of one of the eight cubes in a cube; half: of the small one's size.
static inline void ChildMiddle(Vec3* out, const Vec3* middle, f32 half, int child) {
    if (child == 0) {
        out->x = middle->x + half;
        out->y = middle->y + half;
        out->z = middle->z + half;
    } else if (child == 1) {
        out->x = middle->x + half;
        out->y = middle->y + half;
        out->z = middle->z - half;
    } else if (child == 2) {
        out->x = middle->x + half;
        out->y = middle->y - half;
        out->z = middle->z + half;
    } else if (child == 3) {
        out->x = middle->x + half;
        out->y = middle->y - half;
        out->z = middle->z - half;
    } else if (child == 4) {
        out->x = middle->x - half;
        out->y = middle->y + half;
        out->z = middle->z + half;
    } else if (child == 5) {
        out->x = middle->x - half;
        out->y = middle->y + half;
        out->z = middle->z - half;
    } else if (child == 6) {
        out->x = middle->x - half;
        out->y = middle->y - half;
        out->z = middle->z + half;
    } else {
        out->x = middle->x - half;
        out->y = middle->y - half;
        out->z = middle->z - half;
    }
}

void RockTreeInit();
void RockTreeOpen(s32 count);
RockNode* RockNodeNew(const Vec3* middle, f32 half);
void RockNodeDelete(RockNode* node);
void RockTreeAdd(u32 number, const Vec3* pos, f32 radius);
// Into every leaf below the node that the rock touches. The nodes don't know where they are: middle and half are its.
void RockNodeAdd(f32 radius, f32 half, RockNode* node, u32 number, const Vec3* pos, Vec3 middle);
void RockTreePack();                        // all lists into gRockNumbers
u16 RockNodeCount(const RockNode* node);
void RockNodePack(RockNode* node, u32* used);
void RockTreeMove(u32 number);              // it moved; does nothing while it stays in the same leaves
void RockTreeRemove(u32 number);
void RockTreeClose();
