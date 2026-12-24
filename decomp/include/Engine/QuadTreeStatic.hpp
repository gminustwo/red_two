#pragma once

#include "Engine/Vec.hpp"
#include "types.h"

// A tree of squares for things that stay where they are; what is in it is known by numbers. The class name is the game's own
// (its type information: QuadTreeStatic, derived from Tree). DecorationTree and TunnelTree are derived from it.

struct QuadStaticNode {
    enum { kNumChildren = 4 };

    bool mBranch;
    u8 mCount;                              // of a leaf's items
    union {
        u16* mItems;                        // a leaf is only that long
        QuadStaticNode* mChildren[kNumChildren];    // 0 on the side of larger x and z, 1 of larger x, 2 of larger z
    };                                      // +0x04
};
CHECK_SIZEOF(QuadStaticNode, 0x14);
struct QuadStaticLeaf {                     // what a leaf has of it
    enum { kMaxItems = 4 };                 // more only in squares too small to cut

    bool mBranch;
    u8 mCount;
    u16* mItems;                            // +0x04
};
CHECK_SIZEOF(QuadStaticLeaf, 8);
struct QuadStaticBranch {                   // and a branch
    bool mBranch;
    QuadStaticNode* mChildren[QuadStaticNode::kNumChildren];    // +0x04
};
CHECK_SIZEOF(QuadStaticBranch, 0x14);

// What the game calls Tree: only the table; none of its functions are Tree's own.
struct Tree;
struct TreeTable {
    u8 x00_[8];
    void (*Init)(Tree*);                              // +0x08: one empty leaf
    void (*Add)(Tree*, u16 item);                     // +0x0C
    void (*Pack)(Tree*);                              // +0x10: all nodes into one block, once everything is in
    void (*Free)(Tree*);                              // +0x14
    QuadStaticNode* (*NewLeaf)(Tree*);                // +0x18
    QuadStaticNode* (*NewBranch)(Tree*);              // +0x1C
    void (*FreeNode)(Tree*, QuadStaticNode* node);    // +0x20
    void (*FreeItems)(Tree*, u16* items);             // +0x24
    f32 (*GetRadius)(Tree*, u16 item);                // +0x28: these two are the derived class' own
    const Vec3* (*GetPos)(Tree*, u16 item);           // +0x2C
    // +0x30: into the node, a square around there; size is half its edge
    void (*Insert)(Tree*, u16 item, const Vec3* pos, f32 radius, QuadStaticNode** node, Vec3 center, f32 size);
};
struct Tree {
    TreeTable* mTable;

    void Init() { mTable->Init(this); }
    void Add(u16 item) { mTable->Add(this, item); }
    void Pack() { mTable->Pack(this); }
    void Free() { mTable->Free(this); }
    QuadStaticNode* NewLeaf() { return mTable->NewLeaf(this); }
    QuadStaticNode* NewBranch() { return mTable->NewBranch(this); }
    void FreeNode(QuadStaticNode* node) { mTable->FreeNode(this, node); }
    void FreeItems(u16* items) { mTable->FreeItems(this, items); }
    f32 GetRadius(u16 item) { return mTable->GetRadius(this, item); }
    const Vec3* GetPos(u16 item) { return mTable->GetPos(this, item); }
    void Insert(u16 item, const Vec3* pos, f32 radius, QuadStaticNode** node, Vec3 center, f32 size) {
        mTable->Insert(this, item, pos, radius, node, center, size);
    }
};
struct QuadTreeStatic : Tree {
    QuadStaticNode* mRoot;  // +0x04
    QuadStaticBranch* mBranches;      // +0x08: these three from Pack on
    QuadStaticLeaf* mLeaves;        // +0x0C
    u16* mItems;            // +0x10
    u16 mNumLeaves;         // +0x14

#ifdef __MWERKS__           // its functions are the StaticTree ones below; this makes constructors store its table
    virtual void Init();
#endif
};
CHECK_OFFSETOF(QuadTreeStatic, mNumLeaves, 0x14);
CHECK_SIZEOF(QuadTreeStatic, 0x18);

const f32 kStaticTreeSize = 32768.0f;       // half the root's edge; its middle is the origin
const f32 kStaticLeafSize = 1024.0f;        // smaller squares are not cut

// The functions in those tables. The game has one copy of them for all the trees.
void StaticTreeInit(QuadTreeStatic* tree);
void StaticTreeFree(QuadTreeStatic* tree);
QuadStaticNode* StaticTreeNewLeaf(QuadTreeStatic* tree);
QuadStaticNode* StaticTreeNewBranch(QuadTreeStatic* tree);
void StaticTreeFreeNode(QuadTreeStatic* tree, QuadStaticNode* node);    // with everything below it
void StaticTreeFreeItems(QuadTreeStatic* tree, u16* items);
void StaticTreeAdd(QuadTreeStatic* tree, u16 item);
void StaticTreeInsert(QuadTreeStatic* tree, u16 item, const Vec3* pos, f32 radius, QuadStaticNode** node, Vec3 center, f32 size);
void StaticTreePack(QuadTreeStatic* tree);

// What StaticTreePack calls: counts the nodes, moves them into the blocks.
void StaticTreeCount(QuadTreeStatic* tree, s32* branches, s32* leaves, const QuadStaticNode* node);
void StaticTreeMove(QuadTreeStatic* tree, s32* branches, s32* leaves, QuadStaticNode** node);
