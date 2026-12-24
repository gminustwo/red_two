#include "Game/Decorations.hpp"

#include "Engine/HeightSurface.hpp"
#include "Engine/Math.hpp"
#include "Engine/Placement.hpp"
#include "Game/AiShared.hpp"
#include "Game/Game.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Level.hpp"
#include "Game/HeightRay.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/RayCast.hpp"
#include "Game/RayTests.hpp"
#include "Sdk/Printf.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Memory.hpp"
#include "System/Random.hpp"
#include "System/Str.hpp"

extern const u32 lbl_7FDCA6A0[];    // the table of virtual functions

// The two kinds of level objects that trees are made from.
enum {
    kObjTree = 0x91,
    kObjTreeArea = 0x93
};
struct TreeObject {
    u8 x00_[0x10];
    Vec3 mPos;              // +0x10: an area's first corner
    Vec3 mAngles;
    Vec3 mSize;             // +0x28: of an area
    u8 x34_[0x18];
    const char* mModel;     // +0x4C
    u32 mSpread;            // +0x50: 1 if it only names a model for the areas and the square
    u8 x54_[4];
    u32 mOnGround;          // +0x58
};

#ifndef __MWERKS__
void* operator new(unsigned long size) { return MemNew(size); }
#endif

static inline TreeObject* FindTree(u32 number) {
    if ((number & 0xFFFF) == 0 || (number & 0xFFFF) == 0xFFFF || (number >> 16 & 0xFF) != 0) return nullptr;
    return reinterpret_cast<TreeObject*>(gLevel.mData->mObjects[(number & 0xFFFF) - 1]);
}

DecorationHolder gDecorations;

f32 DecorationTreeRadius(QuadTreeStatic* tree, u16 item) { return DecorationRadius(&gDecorations, item); }

const Vec3* DecorationTreePos(QuadTreeStatic* tree, u16 item) { return DecorationPos(&gDecorations, item); }

void DecorationsLoad(DecorationHolder* holder) {
    holder->mTree = nullptr;
    holder->mTree = new DecorationTree;
    if (!DecorationTreeMake(holder->mTree)) {
        DecorationTreeDelete(holder->mTree, 1);
        holder->mTree = nullptr;
    } else {
        RaysAddGround(reinterpret_cast<GroundRay>(DecorationsHitRay), reinterpret_cast<GroundSphereRay>(DecorationsHitBall));
    }
}

void DecorationsUpdate(DecorationHolder* holder, f32 dt) {
    if (holder->mTree) DecorationTreeUpdate(holder->mTree);
}

void DecorationsDraw(DecorationHolder* holder, Camera* camera) {
    if (holder->mTree) DecorationTreeDraw(holder->mTree, camera);
}

void DecorationsFree(DecorationHolder* holder) {
    if (holder->mTree) {
        RaysRemoveGround(reinterpret_cast<GroundRay>(DecorationsHitRay), reinterpret_cast<GroundSphereRay>(DecorationsHitBall));
        DecorationTreeDelete(holder->mTree, 1);
        holder->mTree = nullptr;
    }
}

f32 DecorationRadius(DecorationHolder* holder, u32 item) {
    return holder->mTree->mModels[holder->mTree->mItems[item].mModel].mRadius;
}

const Vec3* DecorationPos(DecorationHolder* holder, u32 item) { return &holder->mTree->mItems[item].mPos; }

bool DecorationsHitRay(const Vec3* from, const Vec3* way, f32 length, u32 what, RayHit* hit) {
    return DecorationsHitBall(from, way, length, what, hit, 0.0f);
}

static inline const QuadStaticNode* Root(const DecorationTree* tree) { return tree->mRoot; }

bool DecorationsHitBall(const Vec3* from, const Vec3* way, f32 length, u32 what, RayHit* hit, f32 radius) {
    if (!(what & kRayGround)) return false;
    bool found = false;
    if (gDecorations.mTree) {
        const f32 full = length;
        Vec3 center;
        center.x = 0.0f;
        center.y = 0.0f;
        center.z = 0.0f;
        DecorationTreeHit(gDecorations.mTree, from, way, &length, radius, what, hit, &found, Root(gDecorations.mTree), &center,
                          kStaticTreeSize);
        if (found) {
            hit->mPart = length / full;
            hit->mObject = 0xFFFFFFFF;
            hit->mWhat = kHitObject;
        }
    }
    return found;
}

DecorationTree::DecorationTree() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDCA6A0);
#endif
    mItems = nullptr;
    mModels = nullptr;
    mCount = 0;
    mNumModels = 0;
    mNumPlaced = 0;
    x33_ = 0;
    mNumFixed = -1;
    mMinHeight = 0.0f;
    mWidth = 0;
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
DecorationTree* DecorationTreeDelete(DecorationTree* tree, s16 kind) {
    if (tree) {
        tree->Free();
        if (tree->mItems) HeapFree(tree->mItems);
        if (tree->mModels) {
            for (int i = 0; i < tree->mNumModels; i++) {
                for (int k = 0; k < tree->mModels[i].mNumLevels; k++) {
                    if (tree->mModels[i].mLevels[k]) StaticModelDelete(tree->mModels[i].mLevels[k]);
                }
            }
            HeapFree(tree->mModels);
        }
        if (kind > 0) MemDelete(tree);
    }
    return tree;
}

s32 DecorationTreeMake(DecorationTree* tree) {
    const char* placed[256];
    const char* spread[256];
    u32 number;
    tree->Init();
    tree->mNumModels = 0;
    for (number = LevelNextOfKind(kObjTree, 0); number != 0xFFFF; number = LevelNextOfKind(kObjTree, number)) {
        TreeObject* object = FindTree(number);
        if (object->mSpread == 0) {
            int i;
            for (i = 0; i < tree->mNumPlaced; i++) {
                if (StrCompare(placed[i], object->mModel) == 0) break;
            }
            if (i == tree->mNumPlaced) {
                placed[tree->mNumPlaced] = object->mModel;
                tree->mNumPlaced++;
                tree->mNumModels++;
            }
        } else {
            int i;
            for (i = 0; i < tree->mNumModels - tree->mNumPlaced; i++) {
                if (StrCompare(spread[i], object->mModel) == 0) break;
            }
            if (i == tree->mNumModels - tree->mNumPlaced) {
                spread[tree->mNumModels - tree->mNumPlaced] = object->mModel;
                tree->mNumModels++;
            }
        }
    }
    if (tree->mNumModels == 0) return 0;
    tree->mModels = static_cast<DecorationModel*>(HeapAlloc(tree->mNumModels * sizeof(DecorationModel), 0));
    int model = 0;
    for (int group = 0; group < 2; group++) {
        const char** names;
        s32 count;
        if (group == 0) {
            count = tree->mNumPlaced;
            names = placed;
        } else {
            names = spread;
            count = tree->mNumModels;
        }
        for (int i = 0; model < count; model++, i++) {
            tree->mModels[model].mLevels[0] = StaticModelFromPackage(names[i]);
            tree->mModels[model].mNumLevels = 1;
            ObjectSphere sphere;
            if (StaticModelSphere(tree->mModels[model].mLevels[0], &sphere)) {
                tree->mModels[model].mRadius = sphere.mRadius;
                f32 most = FAbs(sphere.mCenter.x);
                f32 other = FAbs(sphere.mCenter.y);
                if (other > most) most = other;
                other = FAbs(sphere.mCenter.z);
                if (other > most) most = other;
                tree->mModels[model].mRadius += most;
            }
            char name[256];
            StrCopy(name, names[i]);
            s32 length = StrLength(name);
            StrCopy(&name[length], "_");
            char* end = name + StrLength(name);
            for (int level = 1; level < DecorationModel::kNumLevels; level++) {
                fn_80051498(end, "%d", level);
                if (PackageExists(name)) {
                    tree->mModels[model].mLevels[level] = StaticModelFromPackage(name);
                    tree->mModels[model].mNumLevels++;
                } else {
                    tree->mModels[model].mLevels[level] = nullptr;
                    break;
                }
            }
        }
    }
    if (tree->mNumModels == tree->mNumPlaced) {
        tree->mFirstSpread = 0;
    } else {
        tree->mFirstSpread = tree->mNumPlaced;
    }
    for (number = LevelNextOfKind(kObjTree, 0); number != 0xFFFF; number = LevelNextOfKind(kObjTree, number)) {
        if (FindTree(number)->mSpread == 0) tree->mCount++;
    }
    tree->mSpacing = tree->mModels[tree->mFirstSpread].mRadius;
    for (number = LevelNextOfKind(kObjTreeArea, 0); number != 0xFFFF; number = LevelNextOfKind(kObjTreeArea, number)) {
        TreeObject* object = FindTree(number);
        tree->mCount += s32(object->mSize.x / tree->mSpacing) * s32(object->mSize.z / tree->mSpacing);
    }
    tree->mNumFixed = tree->mCount;
    if (gGame.mMission == kMission17 || gGame.mMission == kMissionKothlis) {
        tree->mHalfWidth = (1000.0f + tree->mSpacing - 1.0f) / tree->mSpacing;
        LogPrintf("Num in axis %d\n", tree->mHalfWidth * 2);
        if (tree->mHalfWidth > 30) tree->mHalfWidth = 30;
        tree->mWidth = tree->mHalfWidth * 2 + 1;
        tree->mCount += tree->mWidth * tree->mWidth;
        if (gGame.mMission == kMission17) {
            tree->mMinHeight = 50.0f;
        } else {
            tree->mMinHeight = -290.0f;
        }
        LogPrintf("Tree top width %d\n", tree->mHalfWidth);
    }
    if (tree->mCount == 0) return 0;
    tree->mItems = static_cast<Decoration*>(HeapAlloc(tree->mCount * sizeof(Decoration), 0));
    int item, kind;
    for (item = kind = 0; kind < tree->mNumPlaced; kind++) {
        for (number = LevelNextOfKind(kObjTree, 0); number != 0xFFFF; number = LevelNextOfKind(kObjTree, number)) {
            TreeObject* object;
            if ((object = FindTree(number))->mSpread == 0 && StrCompare(placed[kind], object->mModel) == 0) {
                Placement place;
                fn_7FC22824(&place, reinterpret_cast<LevelObject*>(object));
                tree->mItems[item].mPos = place.mPos;
                tree->mItems[item].mAxes[0][0] = 127.0f * place.mAxes[0][0];
                tree->mItems[item].mAxes[0][1] = 127.0f * place.mAxes[0][1];
                tree->mItems[item].mAxes[0][2] = 127.0f * place.mAxes[0][2];
                tree->mItems[item].mAxes[1][0] = 127.0f * place.mAxes[1][0];
                tree->mItems[item].mAxes[1][1] = 127.0f * place.mAxes[1][1];
                tree->mItems[item].mAxes[1][2] = 127.0f * place.mAxes[1][2];
                tree->mItems[item].mAxes[2][0] = 127.0f * place.mAxes[2][0];
                tree->mItems[item].mAxes[2][1] = 127.0f * place.mAxes[2][1];
                tree->mItems[item].mAxes[2][2] = 127.0f * place.mAxes[2][2];
                if (object->mOnGround)
                    HeightGround(&tree->mItems[item].mPos.y, nullptr, tree->mItems[item].mPos.x, tree->mItems[item].mPos.z);
                tree->mItems[item].mModel = kind;
                tree->mItems[item].mOn = true;
                tree->mItems[item].mScale = 128;
                tree->mItems[item].mFlags = 0;
                tree->mItems[item].mRed = RandomRange(220, 255);
                tree->mItems[item].mGreen = RandomRange(205, 255);
                u8 most = tree->mItems[item].mRed;
                if (most > tree->mItems[item].mGreen) most = tree->mItems[item].mGreen;
                if (most < 220) most = 220;
                tree->mItems[item].mBlue = RandomRange(220, most);
                item++;
            }
        }
    }
    for (number = LevelNextOfKind(kObjTreeArea, 0); number != 0xFFFF; number = LevelNextOfKind(kObjTreeArea, number)) {
        TreeObject* object = FindTree(number);
        const s32 across = s32(object->mSize.x / tree->mSpacing);
        const s32 along = s32(object->mSize.z / tree->mSpacing);
        for (int x = 0; x < across; x++) {
            for (int z = 0; z < along; z++) {
                Vec3 pos;
                pos.x = x * tree->mSpacing;
                pos.z = z * tree->mSpacing;
                pos.x += object->mPos.x;
                pos.z += object->mPos.z;
                if (HeightGround(&pos.y, nullptr, pos.x, pos.z)) {
                    tree->mItems[item].mPos = pos;
                    tree->mItems[item].mAxes[0][0] = 127;
                    tree->mItems[item].mAxes[0][1] = 0;
                    tree->mItems[item].mAxes[0][2] = 0;
                    tree->mItems[item].mAxes[1][0] = 0;
                    tree->mItems[item].mAxes[1][1] = 127;
                    tree->mItems[item].mAxes[1][2] = 0;
                    tree->mItems[item].mAxes[2][0] = 0;
                    tree->mItems[item].mAxes[2][1] = 0;
                    tree->mItems[item].mAxes[2][2] = 127;
                    tree->mItems[item].mModel = tree->mFirstSpread;
                    tree->mItems[item].mOn = true;
                    tree->mItems[item].mScale = 128;
                    tree->mItems[item].mFlags = 0;
                    tree->mItems[item].mRed = RandomRange(220, 255);
                    tree->mItems[item].mGreen = RandomRange(205, 255);
                    u8 most = tree->mItems[item].mRed;
                    if (most > tree->mItems[item].mGreen) most = tree->mItems[item].mGreen;
                    if (most < 220) most = 220;
                    tree->mItems[item].mBlue = RandomRange(220, most);
                    item++;
                } else {
                    tree->mNumFixed--;
                }
            }
        }
    }
    Vec3 eye;
    eye.x = 8800.0f;
    eye.y = 0.0f;
    eye.z = 8000.0f;
    DecorationTreePlaceAll(tree, &eye);
    for (int i = 0; i < tree->mNumFixed; i++) tree->Add(i);
    tree->Pack();
    return 1;
}

void DecorationTreeUpdate(DecorationTree* tree) {}

void DecorationTreeDraw(DecorationTree* tree, Camera* camera) {
    if (tree->mWidth) DecorationTreeFollow(tree, &camera->mPlace.mPos);
    const f32 tanX = gAiShared.mTanX;
    const f32 tanY = gAiShared.mTanY;
    f32 solid;
    if (gGame.mMission == kMissionKothlis) {
        solid = 230.0f;
    } else {
        solid = 200.0f;
    }
    f32 older;              // only set and used for levels after the first
    for (int i = 0; i < tree->mCount; i++) {
        if (!tree->mItems[i].mOn) continue;
        f32 scale;
        f32 last;           // the largest depth
        if (tree->mItems[i].mFlags & Decoration::kAround) {
            last = -1000.0f;
        } else {
            last = -4000.0f;
        }
        scale = 0.0078125f * tree->mItems[i].mScale;
        Mtx34 m, view;
        m.m[0][3] = tree->mItems[i].mPos.x;
        m.m[1][3] = tree->mItems[i].mPos.y;
        m.m[2][3] = tree->mItems[i].mPos.z;
        view.m[2][3] = camera->mWorld.m[2][0] * m.m[0][3] + camera->mWorld.m[2][1] * m.m[1][3] + camera->mWorld.m[2][2] * m.m[2][3] +
                       camera->mWorld.m[2][3];
        const f32 radius = scale * tree->mModels[tree->mItems[i].mModel].mRadius;
        if (view.m[2][3] >= radius || view.m[2][3] < last - radius) continue;
        view.m[0][3] = camera->mWorld.m[0][0] * m.m[0][3] + camera->mWorld.m[0][1] * m.m[1][3] + camera->mWorld.m[0][2] * m.m[2][3] +
                       camera->mWorld.m[0][3];
        const f32 depth = view.m[2][3];
        f32 side;
        if (view.m[0][3] > 0.0f) {
            side = view.m[0][3] - radius;
            if (side < 0.0f) side = 0.0f;
        } else {
            side = view.m[0][3] + radius;
            if (side > 0.0f) side = 0.0f;
        }
        if (FAbs(side / depth) > tanX) continue;
        view.m[1][3] = camera->mWorld.m[1][0] * m.m[0][3] + camera->mWorld.m[1][1] * m.m[1][3] + camera->mWorld.m[1][2] * m.m[2][3] +
                       camera->mWorld.m[1][3];
        if (view.m[1][3] > 0.0f) {
            side = view.m[1][3] - radius;
            if (side < 0.0f) side = 0.0f;
        } else {
            side = view.m[1][3] + radius;
            if (side > 0.0f) side = 0.0f;
        }
        if (FAbs(side / depth) > tanY) continue;
        if (depth > last) {
            u8 alpha;
            f32 height = scale;
            if (tree->mItems[i].mFlags & Decoration::kAround) {
                f32 near = (depth - last) / -last;        // they grow as they come closer
                alpha = u8(solid * near);
                near *= 2.5f;
                if (near > 1.0f) near = 1.0f;
                height *= near;
            } else if (depth > 600.0f + last) {
                alpha = 255;
            } else {
                alpha = u8(255.0f * (depth - last) / 600.0f);
            }
            const f32 wide = 0.007874016f * scale;
            height *= 0.007874016f;
            m.m[0][0] = wide * tree->mItems[i].mAxes[0][0];
            m.m[1][0] = wide * tree->mItems[i].mAxes[0][1];
            m.m[2][0] = wide * tree->mItems[i].mAxes[0][2];
            m.m[0][1] = height * tree->mItems[i].mAxes[1][0];
            m.m[1][1] = height * tree->mItems[i].mAxes[1][1];
            m.m[2][1] = height * tree->mItems[i].mAxes[1][2];
            m.m[0][2] = wide * tree->mItems[i].mAxes[2][0];
            m.m[1][2] = wide * tree->mItems[i].mAxes[2][1];
            m.m[2][2] = wide * tree->mItems[i].mAxes[2][2];
            for (int r = 0; r < 3; r++) {
                for (int c = 0; c < 3; c++) {
                    view.m[r][c] = camera->mWorld.m[r][0] * m.m[0][c] + camera->mWorld.m[r][1] * m.m[1][c] +
                                   camera->mWorld.m[r][2] * m.m[2][c];
                }
            }
            const f32 step = i >= tree->mNumFixed ? 200.0f : 600.0f;     // what each level of detail is for
            long level = depth * (-1.0f / step);
            const s32 model = tree->mItems[i].mModel;
            if (level < 0) {
                level = 0;
            } else if (level > tree->mModels[model].mNumLevels - 1) {
                level = tree->mModels[model].mNumLevels - 1;
            }
            f32 gone;       // how much of this level the one before has taken over
            if (level != 0 && depth > level * -step - 50.0f) {
                gone = (depth - (level * -step - 50.0f)) / 50.0f;
            } else {
                gone = 0.0f;
            }
            if (level > 0) {
                if (depth > level * -step - 100.0f) {
                    older = (depth - (level * -step - 100.0f)) / 50.0f;
                    if (older > 1.0f) older = 1.0f;
                } else {
                    older = 0.0f;
                }
            }
            if (0.0f == gone) {
                StaticModelSetColor(tree->mModels[model].mLevels[level], tree->mItems[i].mRed, tree->mItems[i].mGreen,
                                    tree->mItems[i].mBlue, u8(alpha * (1.0f - gone)));
                StaticModelDraw(tree->mModels[model].mLevels[level], &view, 0, 0x20080);
                StaticModelDraw(tree->mModels[model].mLevels[level], &view, 1, 0x20080);
                if (level > 0 && 0.0f != older) {
                    StaticModelSetColor(tree->mModels[model].mLevels[level - 1], tree->mItems[i].mRed, tree->mItems[i].mGreen,
                                        tree->mItems[i].mBlue, u8(alpha * older));
                    StaticModelDraw(tree->mModels[model].mLevels[level - 1], &view, 0, 0x20080);
                    StaticModelDraw(tree->mModels[model].mLevels[level - 1], &view, 1, 0x20080);
                }
            } else {
                if (level > 0 && 0.0f != older) {
                    StaticModelSetColor(tree->mModels[model].mLevels[level - 1], tree->mItems[i].mRed, tree->mItems[i].mGreen,
                                        tree->mItems[i].mBlue, u8(alpha * older));
                    StaticModelDraw(tree->mModels[model].mLevels[level - 1], &view, 0, 0x20080);
                    StaticModelDraw(tree->mModels[model].mLevels[level - 1], &view, 1, 0x20080);
                }
                StaticModelSetColor(tree->mModels[model].mLevels[level], tree->mItems[i].mRed, tree->mItems[i].mGreen,
                                    tree->mItems[i].mBlue, u8(alpha * (1.0f - gone)));
                StaticModelDraw(tree->mModels[model].mLevels[level], &view, 0, 0x20080);
                StaticModelDraw(tree->mModels[model].mLevels[level], &view, 1, 0x20080);
            }
        }
    }
}

void DecorationTreeFollow(DecorationTree* tree, const Vec3* eye) {
    DecorationCell cell;
    Vec3 pos;
    DecorationTreeNumber(tree, &tree->mMiddle);
    const f32 dx = eye->x - tree->mMiddleX;
    const f32 dz = eye->z - tree->mMiddleZ;
    if (dx * dx + dz * dz > 2.0f * (2.0f * tree->mSpacing * tree->mSpacing)) {
        DecorationTreePlaceAll(tree, eye);
        return;
    }
    if (eye->x > tree->mMiddleX + tree->mSpacing) {
        cell.x = tree->mMiddle.x - tree->mHalfWidth;
        cell.z = tree->mMiddle.z - tree->mHalfWidth;
        if (cell.x < 0) cell.x += tree->mWidth;
        if (cell.z < 0) cell.z += tree->mWidth;
        pos.x = tree->mMiddleX + (tree->mHalfWidth + 1) * tree->mSpacing;
        pos.z = tree->mMiddleZ - tree->mHalfWidth * tree->mSpacing;
        tree->mMiddle.x++;
        if (tree->mMiddle.x == tree->mWidth) tree->mMiddle.x = 0;
        tree->mMiddleX += tree->mSpacing;
        for (int i = 0; i < tree->mWidth; i++) {
            const s16 number = DecorationTreeNumber(tree, &cell);
            DecorationTreePlace(tree, number, &pos);
            cell.z++;
            if (cell.z == tree->mWidth) cell.z = 0;
            pos.z += tree->mSpacing;
        }
    } else if (eye->x < tree->mMiddleX) {
        cell.x = tree->mMiddle.x + tree->mHalfWidth;
        cell.z = tree->mMiddle.z + tree->mHalfWidth;
        if (cell.x >= tree->mWidth) cell.x -= tree->mWidth;
        if (cell.z >= tree->mWidth) cell.z -= tree->mWidth;
        pos.x = tree->mMiddleX - (tree->mHalfWidth + 1) * tree->mSpacing;
        pos.z = tree->mMiddleZ - tree->mHalfWidth * tree->mSpacing;
        tree->mMiddle.x--;
        if (tree->mMiddle.x < 0) tree->mMiddle.x = tree->mWidth - 1;
        tree->mMiddleX -= tree->mSpacing;
        for (int i = 0; i < tree->mWidth; i++) {
            const s16 number = DecorationTreeNumber(tree, &cell);
            DecorationTreePlace(tree, number, &pos);
            cell.z++;
            if (cell.z == tree->mWidth) cell.z = 0;
            pos.z += tree->mSpacing;
        }
    }
    if (eye->z > tree->mMiddleZ + tree->mSpacing) {
        cell.x = tree->mMiddle.x - tree->mHalfWidth;
        cell.z = tree->mMiddle.z - tree->mHalfWidth;
        if (cell.x < 0) cell.x += tree->mWidth;
        if (cell.z < 0) cell.z += tree->mWidth;
        pos.x = tree->mMiddleX - tree->mHalfWidth * tree->mSpacing;
        pos.z = tree->mMiddleZ + (tree->mHalfWidth + 1) * tree->mSpacing;
        tree->mMiddle.z++;
        if (tree->mMiddle.z == tree->mWidth) tree->mMiddle.z = 0;
        tree->mMiddleZ += tree->mSpacing;
        for (int i = 0; i < tree->mWidth; i++) {
            const s16 number = DecorationTreeNumber(tree, &cell);
            DecorationTreePlace(tree, number, &pos);
            cell.x++;
            if (cell.x == tree->mWidth) cell.x = 0;
            pos.x += tree->mSpacing;
        }
    } else if (eye->z < tree->mMiddleZ) {
        cell.x = tree->mMiddle.x + tree->mHalfWidth;
        cell.z = tree->mMiddle.z + tree->mHalfWidth;
        if (cell.x >= tree->mWidth) cell.x -= tree->mWidth;
        if (cell.z >= tree->mWidth) cell.z -= tree->mWidth;
        pos.x = tree->mMiddleX - tree->mHalfWidth * tree->mSpacing;
        pos.z = tree->mMiddleZ - (tree->mHalfWidth + 1) * tree->mSpacing;
        tree->mMiddle.z--;
        if (tree->mMiddle.z < 0) tree->mMiddle.z = tree->mWidth - 1;
        tree->mMiddleZ -= tree->mSpacing;
        for (int i = 0; i < tree->mWidth; i++) {
            const s16 number = DecorationTreeNumber(tree, &cell);
            DecorationTreePlace(tree, number, &pos);
            cell.x++;
            if (cell.x == tree->mWidth) cell.x = 0;
            pos.x += tree->mSpacing;
        }
    }
}

void DecorationTreePlace(DecorationTree* tree, s32 item, const Vec3* pos) {
    Vec3 at;
    Vec3 normal;
    at.x = pos->x + RandomFloatRange(-0.3f * tree->mSpacing, 0.3f * tree->mSpacing);
    at.z = pos->z + RandomFloatRange(-0.3f * tree->mSpacing, 0.3f * tree->mSpacing);
    if (HeightGround(&at.y, &normal, at.x, at.z)) {
        if (gGame.mMission == kMissionKothlis && HeightLookAt(&at) != 5) {
            tree->mItems[item].mOn = false;
        } else if (at.y > tree->mMinHeight) {
            Placement place;
            PlacementReset(&place);
            if (gGame.mMission == kMissionKothlis) PlacementAim(&place, &normal, kAxisY);
            PlacementRotateAxis(&place, kAxisY, RandomFloatUpTo(360.0f));
            tree->mItems[item].mPos = at;
            tree->mItems[item].mAxes[0][0] = 127.0f * place.mAxes[0][0];
            tree->mItems[item].mAxes[0][1] = 127.0f * place.mAxes[0][1];
            tree->mItems[item].mAxes[0][2] = 127.0f * place.mAxes[0][2];
            tree->mItems[item].mAxes[1][0] = 127.0f * place.mAxes[1][0];
            tree->mItems[item].mAxes[1][1] = 127.0f * place.mAxes[1][1];
            tree->mItems[item].mAxes[1][2] = 127.0f * place.mAxes[1][2];
            tree->mItems[item].mAxes[2][0] = 127.0f * place.mAxes[2][0];
            tree->mItems[item].mAxes[2][1] = 127.0f * place.mAxes[2][1];
            tree->mItems[item].mAxes[2][2] = 127.0f * place.mAxes[2][2];
            tree->mItems[item].mModel = RandomRange(tree->mFirstSpread, tree->mNumModels - 1);
            tree->mItems[item].mOn = true;
            tree->mItems[item].mScale = RandomRange(89, 255);
            tree->mItems[item].mRed = RandomRange(220, 255);
            tree->mItems[item].mGreen = RandomRange(205, 255);
            tree->mItems[item].mFlags = Decoration::kAround;
            u8 most = tree->mItems[item].mRed;
            if (most > tree->mItems[item].mGreen) most = tree->mItems[item].mGreen;
            if (most < 220) most = 220;
            tree->mItems[item].mBlue = RandomRange(220, most);
        } else {
            tree->mItems[item].mOn = false;
        }
    } else {
        tree->mItems[item].mOn = false;
    }
}

void DecorationTreePlaceAll(DecorationTree* tree, const Vec3* eye) {
    Vec3 pos;
    DecorationCell cell;
    tree->mMiddle.x = tree->mHalfWidth;
    tree->mMiddle.z = tree->mHalfWidth;
    tree->mMiddleX = tree->mSpacing * fn_7FC8F94C(eye->x / tree->mSpacing);
    tree->mMiddleZ = tree->mSpacing * fn_7FC8F94C(eye->z / tree->mSpacing);
    pos.x = tree->mMiddleX - tree->mHalfWidth * tree->mSpacing;
    for (cell.x = 0; cell.x < tree->mWidth; cell.x++) {
        pos.z = tree->mMiddleZ - tree->mHalfWidth * tree->mSpacing;
        for (cell.z = 0; cell.z < tree->mWidth; cell.z++) {
            DecorationTreePlace(tree, DecorationTreeNumber(tree, &cell), &pos);
            pos.z += tree->mSpacing;
        }
        pos.x += tree->mSpacing;
    }
}

s16 DecorationTreeNumber(const DecorationTree* tree, const DecorationCell* cell) {
    return tree->mNumFixed + cell->x * tree->mWidth + cell->z;
}

static inline void ItemMatrix(Mtx34* m, const DecorationTree* tree, u16 item) {
    m->m[0][0] = 0.007874016f * tree->mItems[item].mAxes[0][0];
    m->m[1][0] = 0.007874016f * tree->mItems[item].mAxes[0][1];
    m->m[2][0] = 0.007874016f * tree->mItems[item].mAxes[0][2];
    m->m[0][1] = 0.007874016f * tree->mItems[item].mAxes[1][0];
    m->m[1][1] = 0.007874016f * tree->mItems[item].mAxes[1][1];
    m->m[2][1] = 0.007874016f * tree->mItems[item].mAxes[1][2];
    m->m[0][2] = 0.007874016f * tree->mItems[item].mAxes[2][0];
    m->m[1][2] = 0.007874016f * tree->mItems[item].mAxes[2][1];
    m->m[2][2] = 0.007874016f * tree->mItems[item].mAxes[2][2];
    m->m[0][3] = tree->mItems[item].mPos.x;
    m->m[1][3] = tree->mItems[item].mPos.y;
    m->m[2][3] = tree->mItems[item].mPos.z;
}

void DecorationTreeHit(DecorationTree* tree, const Vec3* from, const Vec3* way, f32* length, f32 radius, u32 what, RayHit* hit,
                       bool* found, const QuadStaticNode* node, const Vec3* center, f32 size) {
    RayHit one;
    Vec3 min, max;
    if (!node) return;
    if (!node->mBranch) {
        for (int i = 0; i < node->mCount; i++) {
            const u16 item = node->mItems[i];
            const f32 around = tree->mModels[tree->mItems[item].mModel].mRadius;
            min.x = tree->mItems[item].mPos.x - around;
            min.y = tree->mItems[item].mPos.y - around;
            min.z = tree->mItems[item].mPos.z - around;
            max.x = tree->mItems[item].mPos.x + around;
            max.y = tree->mItems[item].mPos.y + around;
            max.z = tree->mItems[item].mPos.z + around;
            if (0.0f == radius ? RayBox(from, way, &min, &max, &one, *length) :
                                 SphereRayBox(from, way, &min, &max, &one, *length, radius)) {
                Mtx34 m, back;
                Vec3 start, dir;
                ItemMatrix(&m, tree, item);
                fn_7FC9025C(&back, &m);
                VecAdd(&dir, from, way);
                fn_7FC8F9F0(&start, &back, from);
                fn_7FC8F9F0(&dir, &back, &dir);
                VecSub(&dir, &dir, &start);
                fn_7FC90D50(&dir);
                if (0.0f == radius ? StaticModelRay(&start, &dir, tree->mModels[tree->mItems[item].mModel].mLevels[0], 14, 0, &one, *length) :
                                     StaticModelSphereRay(&start, &dir, tree->mModels[tree->mItems[item].mModel].mLevels[0], 14, 0, &one,
                                                          *length, radius)) {
                    *found = true;
                    *hit = one;
                    fn_7FC8F9F0(&hit->mSpot, &m, &hit->mSpot);
                    fn_7FC8F9F0(&hit->mPos, &m, &hit->mPos);
                    fn_7FC8F9F0(&hit->x18_, &m, &hit->x18_);
                    m.m[0][3] = 0.0f;
                    m.m[1][3] = 0.0f;
                    m.m[2][3] = 0.0f;
                    fn_7FC8F9F0(&hit->mNormal, &m, &hit->mNormal);
                    fn_7FC90D50(&hit->mNormal);
                    fn_7FC8F9F0(&hit->x30_, &m, &hit->x30_);
                    fn_7FC90D50(&hit->x30_);
                    *length *= hit->mPart;
                }
            }
        }
    } else {
        Vec3 middle;
        const f32 half = 0.5f * size;
        for (int i = 0; i < QuadStaticNode::kNumChildren; i++) {
            if (i == 0) {
                middle.x = center->x + half;
                middle.z = center->z + half;
            } else if (i == 1) {
                middle.x = center->x + half;
                middle.z = center->z - half;
            } else if (i == 2) {
                middle.x = center->x - half;
                middle.z = center->z + half;
            } else {
                middle.x = center->x - half;
                middle.z = center->z - half;
            }
            Vec3 low, high;
            low.x = middle.x - half;
            low.y = from->y - *length;
            low.z = middle.z - half;
            high.x = middle.x + half;
            high.y = from->y + *length;
            high.z = middle.z + half;
            s32 near;
            if (0.0f == radius) {
                near = RayBox(from, way, &low, &high, &one, *length);
            } else {
                near = SphereRayBox(from, way, &low, &high, &one, *length, radius);
            }
            if (near) DecorationTreeHit(tree, from, way, length, radius, what, hit, found, node->mChildren[i], &middle, half);
        }
    }
}
