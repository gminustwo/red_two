#include "Game/RockTree.hpp"

#include "Game/RockField.hpp"
#include "System/Heap.hpp"

// How much of the world the tree covers, and the leaves that are too small to be split again.
const f32 kTreeHalf = 32768.0f;
const f32 kLeafHalf = 1024.0f;

RockNode* gRockRoot;
RockNode* gRockNodes;
u32* gRockNumbers;
RockLeaves* gRockLeaves;
u16 gNumRockNodes;
u16 gNumRockNumbers;

static inline void FreeNumbers(u32* numbers) {
    if (numbers && (numbers < gRockNumbers || numbers >= gRockNumbers + gNumRockNumbers)) HeapFree(numbers);
}

static inline void FreeNode(RockNode* node) {
    if (node < gRockNodes || node >= gRockNodes + kNumRockNodes) HeapFree(node);
}

static inline f32 RockRadius(u32 number) { return gRocks->GetRadius(number); }

void RockTreeInit() {
    gRockRoot = nullptr;
    gRockLeaves = nullptr;
    gRockNodes = nullptr;
    gNumRockNodes = 0;
    gRockNumbers = nullptr;
    gNumRockNumbers = 0;
}

void RockTreeOpen(s32 count) {
    gRockNodes = static_cast<RockNode*>(HeapAlloc(kNumRockNodes * sizeof(RockNode), 0));
    Vec3 middle;
    middle.x = 0.0f;
    middle.y = 0.0f;
    middle.z = 0.0f;
    gRockRoot = RockNodeNew(&middle, kTreeHalf);
    gRockLeaves = static_cast<RockLeaves*>(HeapAlloc(count * sizeof(RockLeaves), 0));
    for (int i = 0; i < count; i++) gRockLeaves[i].mCount = 0;
}

RockNode* RockNodeNew(const Vec3* middle, f32 half) {
    RockNode* node;
    if (gNumRockNodes < kNumRockNodes) {
        node = &gRockNodes[gNumRockNodes++];
    } else {
        node = static_cast<RockNode*>(HeapAlloc(sizeof(RockNode), 0));
    }
    node->mSplit = false;
    node->mLeaf.mMiddle = *middle;
    node->mLeaf.mHalf = half;
    node->mLeaf.mCount = 0;
    node->mLeaf.mNumbers = nullptr;
    return node;
}

void RockNodeDelete(RockNode* node) {
    if (!node->mSplit) {
        FreeNumbers(node->mLeaf.mNumbers);
    } else {
        for (int i = 0; i < RockNode::kNumChildren; i++) {
            if (node->mChildren[i]) RockNodeDelete(node->mChildren[i]);
        }
    }
    FreeNode(node);
}

void RockTreeAdd(u32 number, const Vec3* pos, f32 radius) {
    Vec3 middle;
    middle.x = 0.0f;
    middle.y = 0.0f;
    middle.z = 0.0f;
    const u32 rock = number;
    RockNodeAdd(radius, kTreeHalf, gRockRoot, rock, pos, middle);
}

#define IS_IN(at, leaf)                                                                                   \
    ((at)->x >= (leaf).mMiddle.x - (leaf).mHalf && (at)->x <= (leaf).mMiddle.x + (leaf).mHalf && \
     (at)->y >= (leaf).mMiddle.y - (leaf).mHalf && (at)->y <= (leaf).mMiddle.y + (leaf).mHalf && \
     (at)->z >= (leaf).mMiddle.z - (leaf).mHalf && (at)->z <= (leaf).mMiddle.z + (leaf).mHalf)

// Both are cubes, as far as this goes.
#define TOUCHES(pos, radius, middle, half)                                                    \
    ((pos)->x + (radius) >= (middle)->x - (half) && (pos)->x - (radius) <= (middle)->x + (half) && \
     (pos)->y + (radius) >= (middle)->y - (half) && (pos)->y - (radius) <= (middle)->y + (half) && \
     (pos)->z + (radius) >= (middle)->z - (half) && (pos)->z - (radius) <= (middle)->z + (half))

// It goes into every leaf it touches.
void RockNodeAdd(f32 radius, f32 half, RockNode* node, u32 number, const Vec3* pos, Vec3 middle) {
    int i;
    if (!node->mSplit) {
        u16 count;
        if (half < kLeafHalf || (count = node->mLeaf.mCount) < RockNode::kMostNumbers) {
            node->mLeaf.mCount++;
            u32* numbers = static_cast<u32*>(HeapAlloc(node->mLeaf.mCount * sizeof(u32), 0));
            for (i = 0; i < node->mLeaf.mCount - 1; i++) numbers[i] = node->mLeaf.mNumbers[i];
            numbers[i] = number;
            FreeNumbers(node->mLeaf.mNumbers);
            node->mLeaf.mNumbers = numbers;

            gRockLeaves[number].mNodes[gRockLeaves[number].mCount++] = node;
            for (i = 0; i < gRockLeaves[number].mCount; i++) {
                const RockNode* leaf = gRockLeaves[number].mNodes[i];
                if (IS_IN(&gRocks->mRocks[number].mPos, leaf->mLeaf)) break;
            }
            if (i != gRockLeaves[number].mCount) {
#define LEAVES gRockLeaves[number]
#define LEAF gRockLeaves[number].mNodes[i]->mLeaf
#define KEEP(axis)                                                                    \
    LEAVES.mLow.axis = LEAF.mMiddle.axis - LEAF.mHalf + radius;                       \
    LEAVES.mHigh.axis = LEAF.mMiddle.axis + LEAF.mHalf - radius;                      \
    if (gRocks->mRocks[number].mPos.axis < LEAVES.mLow.axis) {                \
        LEAVES.mLow.axis = LEAF.mMiddle.axis - LEAF.mHalf - radius;                   \
        LEAVES.mHigh.axis = LEAF.mMiddle.axis - LEAF.mHalf + radius;                  \
    } else if (gRocks->mRocks[number].mPos.axis > LEAVES.mHigh.axis) {        \
        LEAVES.mLow.axis = LEAF.mMiddle.axis + LEAF.mHalf - radius;                   \
        LEAVES.mHigh.axis = LEAF.mMiddle.axis + LEAF.mHalf + radius;                  \
    }
                KEEP(x)
                KEEP(y)
                KEEP(z)
#undef KEEP
#undef LEAF
#undef LEAVES
            }
        } else {
            u32* numbers = node->mLeaf.mNumbers;
            const f32 part = 0.5f * half;
            node->mSplit = true;
            for (i = 0; i < node->mLeaf.mCount; i++) {
                for (int k = 0; k < gRockLeaves[numbers[i]].mCount; k++) {
                    if (gRockLeaves[numbers[i]].mNodes[k] == node) {
                        for (; k < RockLeaves::kMost - 1; k++) {
                            gRockLeaves[numbers[i]].mNodes[k] = gRockLeaves[numbers[i]].mNodes[k + 1];
                        }
                        break;
                    }
                }
                gRockLeaves[numbers[i]].mCount--;
            }
            for (i = 0; i < RockNode::kNumChildren; i++) {
                Vec3 at;
                ChildMiddle(&at, &middle, part, i);
                node->mChildren[i] = RockNodeNew(&at, part);
                for (int k = 0; k < count; k++) {
                    const Rock* rock = &gRocks->mRocks[numbers[k]];
                    const f32 size = gRocks->mKinds[rock->mKind].mSizes.mRadius * rock->mScale;
                    if (TOUCHES(&rock->mPos, size, &at, part)) {
                        RockNodeAdd(size, part, node->mChildren[i], numbers[k], gRocks->GetPos(numbers[k]), at);
                    }
                }
            }
            FreeNumbers(numbers);
            RockNodeAdd(radius, half, node, number, pos, middle);
        }
    } else {
        const f32 part = 0.5f * half;
        for (i = 0; i < RockNode::kNumChildren; i++) {
            Vec3 at;
            ChildMiddle(&at, &middle, part, i);
            if (TOUCHES(pos, radius, &at, part)) {
                RockNodeAdd(radius, part, node->mChildren[i], number, pos, at);
            }
        }
    }
}

void RockTreePack() {
    gNumRockNumbers = RockNodeCount(gRockRoot);
    gRockNumbers = static_cast<u32*>(HeapAlloc(gNumRockNumbers * sizeof(u32), 0));
    u32 used = 0;
    RockNodePack(gRockRoot, &used);
}

u16 RockNodeCount(const RockNode* node) {
    if (!node->mSplit) return node->mLeaf.mCount;
    s32 count = 0;
    for (int i = 0; i < RockNode::kNumChildren; i++) count += RockNodeCount(node->mChildren[i]);
    return count;
}

void RockNodePack(RockNode* node, u32* used) {
    if (!node->mSplit) {
        int i;
        u32* numbers = node->mLeaf.mNumbers;
        if (numbers) {
            node->mLeaf.mNumbers = &gRockNumbers[*used];
            for (i = 0; i < node->mLeaf.mCount; i++) gRockNumbers[(*used)++] = numbers[i];
            HeapFree(numbers);
        }
    } else {
        for (int i = 0; i < RockNode::kNumChildren; i++) RockNodePack(node->mChildren[i], used);
    }
}

void RockTreeMove(u32 number) {
    if (!(gRocks->mRocks[number].mPos.x < gRockLeaves[number].mLow.x ||
          gRocks->mRocks[number].mPos.x > gRockLeaves[number].mHigh.x ||
          gRocks->mRocks[number].mPos.y < gRockLeaves[number].mLow.y ||
          gRocks->mRocks[number].mPos.y > gRockLeaves[number].mHigh.y ||
          gRocks->mRocks[number].mPos.z < gRockLeaves[number].mLow.z ||
          gRocks->mRocks[number].mPos.z > gRockLeaves[number].mHigh.z)) {
        return;
    }
    RockTreeRemove(number);
    RockTreeAdd(number, gRocks->GetPos(number), RockRadius(number));
}

void RockTreeRemove(u32 number) {
    int i;
    for (i = 0; i < gRockLeaves[number].mCount; i++) {
        gRockLeaves[number].mNodes[i]->mLeaf.mCount--;
        u32* numbers = static_cast<u32*>(HeapAlloc(gRockLeaves[number].mNodes[i]->mLeaf.mCount * sizeof(u32), 0));
        int k;
        for (k = 0; number != gRockLeaves[number].mNodes[i]->mLeaf.mNumbers[k]; k++) {
            numbers[k] = gRockLeaves[number].mNodes[i]->mLeaf.mNumbers[k];
        }
        for (; k < gRockLeaves[number].mNodes[i]->mLeaf.mCount; k++) {
            numbers[k] = gRockLeaves[number].mNodes[i]->mLeaf.mNumbers[k + 1];
        }
        if (gRockLeaves[number].mNodes[i]->mLeaf.mNumbers < gRockNumbers ||
            gRockLeaves[number].mNodes[i]->mLeaf.mNumbers >= gRockNumbers + gNumRockNumbers) {
            HeapFree(gRockLeaves[number].mNodes[i]->mLeaf.mNumbers);
        }
        gRockLeaves[number].mNodes[i]->mLeaf.mNumbers = numbers;
    }
    gRockLeaves[number].mCount = 0;
    for (i = 0; i < RockLeaves::kMost; i++) {
        gRockLeaves[number].mNodes[i] = reinterpret_cast<RockNode*>(u32(RockLeaves::kNobody));
    }
}

void RockTreeClose() {
    if (gRockRoot) {
        RockNodeDelete(gRockRoot);
        gRockRoot = nullptr;
    }
    if (gRockLeaves) {
        HeapFree(gRockLeaves);
        gRockLeaves = nullptr;
    }
    if (gRockNodes) {
        HeapFree(gRockNodes);
        gRockNodes = nullptr;
    }
    if (gRockNumbers) {
        HeapFree(gRockNumbers);
        gRockNumbers = nullptr;
    }
}
