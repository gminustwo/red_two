#pragma once

#include "Engine/Vec.hpp"
#include "types.h"

// Things on the ground sorted into squares, each cut into four where a thing fits one of them. Heights don't count.

struct QuadItem;

struct QuadNode {
    enum { kNumChildren = 4 };

    union {
        QuadNode* mChildren[kNumChildren];  // 1 is on the side of larger x, 2 of larger z, 3 of both
        struct {
            QuadNode* mPrev;
            QuadNode* mNext;
        } mFree;                            // while it isn't in use
    };
    QuadNode* mParent;      // +0x10: null for the root
    Vec3 mMin;              // +0x14
    Vec3 mMax;              // +0x20
    QuadItem* mItems;       // +0x2C: the ones that fit no child
    u8 mDepth;              // +0x30
    u8 mQuadrant;           // +0x31: which child of its parent it is

    QuadItem* GetItems() const { return mItems; }
};
CHECK_OFFSETOF(QuadNode, mItems, 0x2C);
CHECK_SIZEOF(QuadNode, 0x34);

struct QuadItem {
    QuadNode* mNode;
    QuadItem* mPrev;        // +0x04
    QuadItem* mNext;        // +0x08: in the node or among the free ones
    void* mData;            // +0x0C

    QuadItem* GetNext() const { return mNext; }
    void* GetData() const { return mData; }
};
CHECK_SIZEOF(QuadItem, 0x10);

struct QuadTree {
    s32 mMaxDepth;
    QuadNode mRoot;         // +0x04
    QuadNode* mFreeNodes;   // +0x38
    QuadNode* mNodes;       // +0x3C: one block with the items
    QuadItem* mItems;       // +0x40
    QuadItem* mFreeItems;   // +0x44

    QuadNode* GetRoot() { return &mRoot; }
};
CHECK_OFFSETOF(QuadTree, mFreeNodes, 0x38);
CHECK_SIZEOF(QuadTree, 0x48);

QuadTree* QuadTreeNew(const Vec3* min, const Vec3* max, s32 maxDepth, s32 nodes, s32 items);
void QuadTreeSetBounds(QuadTree* tree, const Vec3* min, const Vec3* max);     // only while it is empty
bool QuadTreeInit(QuadTree* tree, const Vec3* min, const Vec3* max, s32 maxDepth, s32 nodes, s32 items);
QuadTree* QuadTreeDestroy(QuadTree* tree, s16 free);
void QuadTreeFreeNode(QuadTree* tree, QuadNode* node);
void QuadNodeInit(QuadNode* node, const Vec3* min, const Vec3* max, s32 depth, QuadNode* parent, s32 quadrant);
bool QuadNodeUnused(const QuadNode* node);                                    // never the root
void QuadTreeInsert(QuadTree* tree, QuadNode* node, QuadItem* item, const Vec3* min, const Vec3* max, bool inside);
void QuadTreePrune(QuadTree* tree, QuadNode* node);                           // frees it and its parents while unused
QuadItem* QuadTreeAdd(QuadTree* tree, void* data, const Vec3* center, f32 radius);  // null when all are in use
void QuadTreeRemove(QuadTree* tree, QuadItem* item);
void* QuadTreeMove(QuadTree* tree, void* item, const Vec3* center, f32 radius);     // -> its data
bool QuadNodeHit(const QuadNode* node, const Vec3* from, const Vec3* way, f32 radius);
