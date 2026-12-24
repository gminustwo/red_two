#include "Engine/QuadTreeStatic.hpp"

#include "System/Heap.hpp"

// The two kinds of nodes. The game's code shows that they were classes of their own.
#define LEAF(node) reinterpret_cast<QuadStaticLeaf*>(node)
#define BRANCH(node) reinterpret_cast<QuadStaticBranch*>(node)
#define NODE(x) reinterpret_cast<QuadStaticNode*>(x)

void StaticTreeInit(QuadTreeStatic* tree) {
    tree->mRoot = tree->NewLeaf();
    tree->mBranches = nullptr;
    tree->mLeaves = nullptr;
    tree->mItems = nullptr;
}

void StaticTreeFree(QuadTreeStatic* tree) {
    if (!tree->mItems && tree->mLeaves) {
        for (int i = 0; i < tree->mNumLeaves; i++) {
            if (tree->mLeaves[i].mItems) HeapFree(tree->mLeaves[i].mItems);
        }
    }
    if (tree->mItems) HeapFree(tree->mItems);
    if (tree->mBranches) {
        HeapFree(tree->mBranches);
    } else {
        HeapFree(tree->mRoot);
    }
    if (tree->mLeaves) HeapFree(tree->mLeaves);
}

QuadStaticNode* StaticTreeNewLeaf(QuadTreeStatic* tree) {
    QuadStaticNode* leaf = static_cast<QuadStaticNode*>(HeapAlloc(sizeof(QuadStaticLeaf), 0));
    leaf->mBranch = false;
    leaf->mCount = 0;
    leaf->mItems = nullptr;
    return leaf;
}

QuadStaticNode* StaticTreeNewBranch(QuadTreeStatic* tree) {
    QuadStaticNode* branch = static_cast<QuadStaticNode*>(HeapAlloc(sizeof(QuadStaticNode), 0));
    branch->mBranch = true;
    for (int i = 0; i < QuadStaticNode::kNumChildren; i++) branch->mChildren[i] = nullptr;
    return branch;
}

void StaticTreeFreeNode(QuadTreeStatic* tree, QuadStaticNode* node) {
    if (!node->mBranch) {
        QuadStaticLeaf* leaf = LEAF(node);
        if (!tree->mItems) HeapFree(leaf->mItems);
        HeapFree(leaf);
    } else {
        for (int i = 0; i < QuadStaticNode::kNumChildren; i++) tree->FreeNode(BRANCH(node)->mChildren[i]);
        HeapFree(node);
    }
}

void StaticTreeFreeItems(QuadTreeStatic* tree, u16* items) { HeapFree(items); }

void StaticTreeAdd(QuadTreeStatic* tree, u16 item) {
    Vec3 center;
    center.x = 0.0f;
    center.y = 0.0f;
    center.z = 0.0f;
    tree->Insert(item, tree->GetPos(item), tree->GetRadius(item), &tree->mRoot, center, kStaticTreeSize);
}

static inline void ChildCenter(Vec3* out, const Vec3& center, int child, f32 half) {
    if (child == 0) {
        out->x = center.x + half;
        out->z = center.z + half;
    } else if (child == 1) {
        out->x = center.x + half;
        out->z = center.z - half;
    } else if (child == 2) {
        out->x = center.x - half;
        out->z = center.z + half;
    } else {
        out->x = center.x - half;
        out->z = center.z - half;
    }
}

// Whether a thing reaches into a square, seen from above; half is half its edge.
#define TOUCHES(pos, radius, center, half)                                                          \
    ((pos)->x + (radius) >= (center).x - (half) && (pos)->x - (radius) <= (center).x + (half) &&    \
     (pos)->z + (radius) >= (center).z - (half) && (pos)->z - (radius) <= (center).z + (half))

void StaticTreeInsert(QuadTreeStatic* tree, u16 item, const Vec3* pos, f32 radius, QuadStaticNode** node, Vec3 center, f32 size) {
    if (!(*node)->mBranch) {
        int child;
        QuadStaticLeaf* leaf = LEAF(*node);
        if (size < kStaticLeafSize || leaf->mCount < QuadStaticLeaf::kMaxItems) {
            u16* items = static_cast<u16*>(HeapAlloc((leaf->mCount + 1) * sizeof(u16), 0));
            int i;
            for (i = 0; i < leaf->mCount; i++) items[i] = leaf->mItems[i];
            items[i] = item;
            if (leaf->mItems) tree->FreeItems(leaf->mItems);
            leaf->mCount++;
            leaf->mItems = items;
        } else {
            const f32 half = 0.5f * size;     // the children's size
            QuadStaticBranch* branch = BRANCH(tree->NewBranch());
            for (child = 0; child < QuadStaticNode::kNumChildren; child++) {
                Vec3 middle;
                ChildCenter(&middle, center, child, half);
                branch->mChildren[child] = tree->NewLeaf();
                for (int i = 0; i < leaf->mCount; i++) {
                    const f32 r = tree->GetRadius(leaf->mItems[i]);
                    const Vec3* p = tree->GetPos(leaf->mItems[i]);
                    if (TOUCHES(p, r, middle, half)) tree->Insert(leaf->mItems[i], p, r, &branch->mChildren[child], middle, half);
                }
            }
            tree->FreeNode(NODE(leaf));
            *node = NODE(branch);
            tree->Insert(item, pos, radius, node, center, size);
        }
    } else {
        QuadStaticBranch* branch = BRANCH(*node);
        const f32 half = 0.5f * size;     // the children's size
        for (int child = 0; child < QuadStaticNode::kNumChildren; child++) {
            Vec3 middle;
            ChildCenter(&middle, center, child, half);
            if (TOUCHES(pos, radius, middle, half)) tree->Insert(item, pos, radius, &branch->mChildren[child], middle, half);
        }
    }
}

void StaticTreePack(QuadTreeStatic* tree) {
    s32 branches = 0;
    s32 leaves = 0;
    StaticTreeCount(tree, &branches, &leaves, tree->mRoot);
    tree->mNumLeaves = leaves;
    tree->mBranches = static_cast<QuadStaticBranch*>(HeapAlloc(branches * sizeof(QuadStaticBranch), 0));
    tree->mLeaves = static_cast<QuadStaticLeaf*>(HeapAlloc(leaves * sizeof(QuadStaticLeaf), 0));
    s32 branch = 0;
    s32 leaf = 0;
    StaticTreeMove(tree, &branch, &leaf, &tree->mRoot);

    int i;
    s32 items = 0;
    for (i = 0; i < leaves; i++) items += tree->mLeaves[i].mCount;
    tree->mItems = static_cast<u16*>(HeapAlloc(items * sizeof(u16), 0));
    items = 0;                          // now the place of the next one
    for (i = 0; i < leaves; i++) {
        if (tree->mLeaves[i].mCount) {
            for (int k = 0; k < tree->mLeaves[i].mCount; k++) tree->mItems[items + k] = tree->mLeaves[i].mItems[k];
            HeapFree(tree->mLeaves[i].mItems);
            tree->mLeaves[i].mItems = &tree->mItems[items];
            items += tree->mLeaves[i].mCount;
        }
    }
}

// The game expands it once inside itself, but not in StaticTreePack.
inline void StaticTreeCount(QuadTreeStatic* tree, s32* branches, s32* leaves, const QuadStaticNode* node) {
    if (!node->mBranch) {
        ++*leaves;
    } else {
        const QuadStaticBranch* branch = reinterpret_cast<const QuadStaticBranch*>(node);
        ++*branches;
        for (int i = 0; i < QuadStaticNode::kNumChildren; i++) StaticTreeCount(tree, branches, leaves, branch->mChildren[i]);
    }
}

void StaticTreeMove(QuadTreeStatic* tree, s32* branches, s32* leaves, QuadStaticNode** node) {
    if (!(*node)->mBranch) {
        tree->mLeaves[*leaves] = *LEAF(*node);
        HeapFree(*node);
        *node = NODE(&tree->mLeaves[*leaves]);
        ++*leaves;
    } else {
        int i;
        QuadStaticBranch* branch = BRANCH(*node);
        for (i = 0; i < QuadStaticNode::kNumChildren; i++) StaticTreeMove(tree, branches, leaves, &branch->mChildren[i]);
        tree->mBranches[*branches] = *branch;
        HeapFree(branch);
        *node = NODE(&tree->mBranches[*branches]);
        ++*branches;
    }
}
