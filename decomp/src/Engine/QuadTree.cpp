#include "Game/RayTests.hpp"

#include "Engine/QuadTree.hpp"

#include "Engine/Math.hpp"
#include "System/Heap.hpp"
#include "System/Memory.hpp"

// Normalizes, returns the length it had.
// Whether a sphere meets a box: from, direction, length, the box, radius.

static inline void Set(Vec3* v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline bool HasChildren(const QuadNode* node) {
    for (int i = 0; i < QuadNode::kNumChildren; i++) {
        if (node->mChildren[i]) return true;
    }
    return false;
}

static inline QuadNode* TakeNode(QuadTree* tree) {
    QuadNode* node = tree->mFreeNodes;
    if (node) {
        if ((tree->mFreeNodes = node->mFree.mNext) != nullptr) tree->mFreeNodes->mFree.mPrev = nullptr;
    }
    return node;
}

static inline QuadItem* TakeItem(QuadTree* tree) {
    QuadItem* item = tree->mFreeItems;
    if (item) {
        if ((tree->mFreeItems = item->mNext) != nullptr) tree->mFreeItems->mPrev = nullptr;
    }
    return item;
}

static inline void Link(QuadNode* node, QuadItem* item) {
    if (node->mItems) node->mItems->mPrev = item;
    item->mNext = node->mItems;
    item->mPrev = nullptr;
    item->mNode = node;
    node->mItems = item;
}

static inline void Unlink(QuadNode* node, QuadItem* item) {
    if (item->mNext) item->mNext->mPrev = item->mPrev;
    if (item->mPrev) {
        item->mPrev->mNext = item->mNext;
    } else {
        node->mItems = item->mNext;
    }
}

static inline bool Outside(const QuadNode* node, const Vec3& min, const Vec3& max) {
    return min.x < node->mMin.x || min.z < node->mMin.z || max.x >= node->mMax.x || max.z >= node->mMax.z;
}

QuadTree* QuadTreeNew(const Vec3* min, const Vec3* max, s32 maxDepth, s32 nodes, s32 items) {
    QuadTree* tree = static_cast<QuadTree*>(MemNew(sizeof(QuadTree)));
    QuadTreeInit(tree, min, max, maxDepth, nodes, items);
    return tree;
}

void QuadTreeSetBounds(QuadTree* tree, const Vec3* min, const Vec3* max) {
    HasChildren(&tree->mRoot);      // looked at for nothing
    tree->mRoot.mMin = *min;
    tree->mRoot.mMax = *max;
}

bool QuadTreeInit(QuadTree* tree, const Vec3* min, const Vec3* max, s32 maxDepth, s32 nodes, s32 items) {
    u8* memory = static_cast<u8*>(HeapAlloc(nodes * sizeof(QuadNode) + items * sizeof(QuadItem), 0));
    if (!memory) return false;

    tree->mNodes = reinterpret_cast<QuadNode*>(memory);
    tree->mFreeNodes = tree->mNodes;
    int i;
    for (i = 0; i < nodes; i++) {
        tree->mNodes[i].mFree.mPrev = &tree->mNodes[i - 1];
        tree->mNodes[i].mFree.mNext = &tree->mNodes[i + 1];
    }
    tree->mNodes[i - 1].mFree.mNext = nullptr;
    tree->mNodes[0].mFree.mPrev = nullptr;

    tree->mItems = reinterpret_cast<QuadItem*>(memory + nodes * sizeof(QuadNode));
    tree->mFreeItems = tree->mItems;
    for (i = 0; i < items; i++) {
        tree->mItems[i].mPrev = &tree->mItems[i - 1];
        tree->mItems[i].mNext = &tree->mItems[i + 1];
    }
    tree->mItems[i - 1].mNext = nullptr;
    tree->mItems[0].mPrev = nullptr;

    tree->mMaxDepth = maxDepth;
    QuadNodeInit(&tree->mRoot, min, max, 0, nullptr, 0);
    return true;
}

QuadTree* QuadTreeDestroy(QuadTree* tree, s16 free) {
    if (tree) {
        HeapFree(tree->mNodes);
        if (free > 0) MemDelete(tree);
    }
    return tree;
}

inline void QuadTreeFreeNode(QuadTree* tree, QuadNode* node) {
    node->mFree.mNext = tree->mFreeNodes;
    node->mFree.mPrev = nullptr;
    tree->mFreeNodes = node;
}

inline void QuadNodeInit(QuadNode* node, const Vec3* min, const Vec3* max, s32 depth, QuadNode* parent, s32 quadrant) {
    MemClear(node->mChildren, sizeof(node->mChildren));
    node->mItems = nullptr;
    node->mMin = *min;
    node->mMax = *max;
    node->mDepth = depth;
    node->mParent = parent;
    node->mQuadrant = quadrant;
}

inline bool QuadNodeUnused(const QuadNode* node) {
    if (!node->mParent || node->mItems) return false;
    for (int i = 0; i < QuadNode::kNumChildren; i++) {
        if (node->mChildren[i]) return false;
    }
    return true;
}

void QuadTreeInsert(QuadTree* tree, QuadNode* node, QuadItem* item, const Vec3* min, const Vec3* max, bool inside) {
    bool outside;
    if (inside) {
        outside = false;
    } else {
        outside = Outside(node, *min, *max);
    }
    if (outside) {
        if (node->mParent) {
            QuadTreeInsert(tree, node->mParent, item, min, max, false);
        } else {
            Link(node, item);
        }
        return;
    }
    if (node->mDepth < tree->mMaxDepth) {
        Vec3 childMin, childMax;
        for (int i = 0; i < QuadNode::kNumChildren; i++) {
            switch (i) {
                case 0:
                    childMin = node->mMin;
                    childMax.x = node->mMin.x + 0.5f * (node->mMax.x - node->mMin.x);
                    childMax.z = node->mMin.z + 0.5f * (node->mMax.z - node->mMin.z);
                    break;
                case 1:
                    childMin.x = node->mMin.x + 0.5f * (node->mMax.x - node->mMin.x);
                    childMin.z = node->mMin.z;
                    childMax.x = node->mMax.x;
                    childMax.z = node->mMin.z + 0.5f * (node->mMax.z - node->mMin.z);
                    break;
                case 2:
                    childMin.x = node->mMin.x;
                    childMin.z = node->mMin.z + 0.5f * (node->mMax.z - node->mMin.z);
                    childMax.x = node->mMin.x + 0.5f * (node->mMax.x - node->mMin.x);
                    childMax.z = node->mMax.z;
                    break;
                default:
                    childMin.x = node->mMin.x + 0.5f * (node->mMax.x - node->mMin.x);
                    childMin.z = node->mMin.z + 0.5f * (node->mMax.z - node->mMin.z);
                    childMax = node->mMax;
                    break;
            }
            if (!(min->x >= childMin.x && min->z >= childMin.z && max->x < childMax.x && max->z < childMax.z)) continue;
            if (node->mChildren[i]) {
                QuadTreeInsert(tree, node->mChildren[i], item, min, max, true);
                return;
            }
            if ((node->mChildren[i] = TakeNode(tree)) != nullptr) {
                childMin.y = childMax.y = 0.0f;
                QuadNodeInit(node->mChildren[i], &childMin, &childMax, node->mDepth + 1, node, i);
                QuadTreeInsert(tree, node->mChildren[i], item, min, max, true);
            } else {
                Link(node, item);
            }
            return;
        }
        Link(node, item);
    } else {
        Link(node, item);
    }
}

inline void QuadTreePrune(QuadTree* tree, QuadNode* node) {
    if (QuadNodeUnused(node)) {
        QuadNode* parent = node->mParent;
        parent->mChildren[node->mQuadrant] = nullptr;
        QuadTreeFreeNode(tree, node);
        QuadTreePrune(tree, parent);
    }
}

QuadItem* QuadTreeAdd(QuadTree* tree, void* data, const Vec3* center, f32 radius) {
    Vec3 min, max;
    Set(&min, center->x - radius, center->y, center->z - radius);
    Set(&max, center->x + radius, center->y, center->z + radius);
    QuadItem* item;
    if ((item = TakeItem(tree)) != nullptr) {
        item->mData = data;
        QuadTreeInsert(tree, &tree->mRoot, item, &min, &max, false);
    }
    return item;
}

void QuadTreeRemove(QuadTree* tree, QuadItem* item) {
    QuadNode* node = item->mNode;
    Unlink(node, item);
    item->mNext = tree->mFreeItems;
    item->mPrev = nullptr;
    tree->mFreeItems = item;
    QuadTreePrune(tree, node);
}

void* QuadTreeMove(QuadTree* tree, void* handle, const Vec3* center, f32 radius) {
    QuadItem* item = static_cast<QuadItem*>(handle);
    QuadNode* node = item->mNode;
    Vec3 min, max;
    Set(&min, center->x - radius, center->y, center->z - radius);
    Set(&max, center->x + radius, center->y, center->z + radius);
    if (min.x >= node->mMin.x && min.z >= node->mMin.z && max.x < node->mMax.x && max.z < node->mMax.z) {
        Unlink(node, item);
        QuadTreeInsert(tree, node, item, &min, &max, true);
    } else if (node->mParent) {
        Unlink(node, item);
        QuadTreeInsert(tree, node->mParent, item, &min, &max, false);
        QuadTreePrune(tree, node);
    }
    return item->mData;
}

// The original is one piece of assembly.
bool QuadNodeHit(const QuadNode* node, const Vec3* from, const Vec3* way, f32 radius) {
    if (radius == 0.0f) {       // only whether both ends are on the same side
        const f32 toX = way->x + from->x, toZ = way->z + from->z;
        return !((from->x < node->mMin.x && toX < node->mMin.x) || (from->x > node->mMax.x && toX > node->mMax.x) ||
                 (from->z < node->mMin.z && toZ < node->mMin.z) || (from->z > node->mMax.z && toZ > node->mMax.z));
    }
    Vec3 flatFrom, flatWay;
    flatFrom.x = from->x;
    flatFrom.y = 0.0f;
    flatFrom.z = from->z;
    flatWay.x = way->x;
    flatWay.y = 0.0f;
    flatWay.z = way->z;
    const f32 length = fn_7FC90D50(&flatWay);
    if (length == 0.0f) flatWay.y = 1.0f;
    return SphereRayTouchesBox(&flatFrom, &flatWay, length, &node->mMin, &node->mMax, radius);
}
