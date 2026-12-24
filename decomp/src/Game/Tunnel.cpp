#include "Game/Tunnel.hpp"

#include "Engine/Math.hpp"
#include "Game/CraftParts.hpp"
#include "Game/Level.hpp"
#include "Game/LevelKinds.hpp"
#include "Game/LevelPlace.hpp"
#include "Game/RayCast.hpp"
#include "Game/RayTests.hpp"
#include "Sdk/String.hpp"
#include "System/Heap.hpp"
#include "System/Log.hpp"
#include "System/Memory.hpp"

extern const u32 lbl_7FDCA758[];    // the table of virtual functions

enum { kPiecesDrawn = 10 };         // before and after the one with the camera

Tunnel* gTunnel;

#ifndef __MWERKS__          // operator new is MemNew, which may return null
void* operator new(unsigned long size) { return MemNew(size); }
#endif

inline TunnelTree::TunnelTree() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDCA758);
#endif
}

// The object with this number, null for one of another class.
static inline const TunnelObject* ObjectOf(u32 ref) {
    const u32 number = ref & 0xFFFF;
    if (number == 0 || number == 0xFFFF || (ref >> 16 & 0xFF) != 0) return nullptr;
    return reinterpret_cast<const TunnelObject*>(gLevel.mData->mObjects[number - 1]);
}

f32 TunnelTreeRadius(QuadTreeStatic* tree, u16 piece) { return gTunnel->mRadii[gTunnel->mPieces[piece].mModel]; }

const Vec3* TunnelTreePos(QuadTreeStatic* tree, u16 piece) { return &gTunnel->mPieces[piece].mPos; }

void TunnelLoad() { new Tunnel; }

#ifndef __MWERKS__
[[clang::always_inline]]            // only then clang gives it the symbol that tools/check.py tests
#endif
Tunnel::Tunnel() {
    const TunnelObject* object;
    int piece;
    int i;
    int model;
    mNumModels = 0;
    mNumPieces = 0;
    u32 number = LevelNextOfKind(kObj8B, 0);
    if (number == 0xFFFF) {
        MemDelete(this);
        gTunnel = nullptr;
        return;
    }
    gTunnel = this;
    while (number != 0xFFFF) {
        object = ObjectOf(number);
        mNumPieces++;
        s32 known = 0;
        for (i = 0; i < mNumModels; i++) {
            if (fn_80052FAC(mNames[i], object->mModel) == 0) {
                known = 1;
                break;
            }
        }
        if (!known) {
            ObjectSphere sphere;
            mNames[mNumModels] = object->mModel;
            mModels[mNumModels] = StaticModelFromPackage(mNames[mNumModels]);
            StaticModelSphere(mModels[mNumModels], &sphere);
            mRadii[mNumModels] = sphere.mRadius;
            mNumModels++;
        }
        number = LevelNextOfKind(kObj8B, number);
    }
    mPieces = static_cast<TunnelPiece*>(HeapAlloc(mNumPieces * sizeof(TunnelPiece), 0));
    number = LevelNextOfKind(kObj8B, 0);
    piece = i = 0;
    while (piece < mNumPieces) {
        object = ObjectOf(number);
        if (object->mPiece == piece) {
            Placement place;
            fn_7FC22824(&place, reinterpret_cast<const LevelObject*>(object));
            LogPrintf("Got piece %d\n", piece);
            mPieces[piece].mPos = place.mPos;
            mPieces[piece].mAxisX = place.mAxis.x;
            mPieces[piece].mAxisY = place.mAxis.y;
            mPieces[piece].mAxisZ = place.mAxis.z;
            for (model = 0; model < mNumModels; model++) {
                if (fn_80052FAC(mNames[model], object->mModel) == 0) break;
            }
            mPieces[piece].mModel = model;
            number = LevelNextOfKind(kObj8B, 0);
            piece++;
        } else {
            number = LevelNextOfKind(kObj8B, number);
        }
    }
    RaysAddGround(TunnelHitRay, TunnelHitBall);
    mTree.Init();
    mReady = false;
    mCurrent = 0;
}

void TunnelObjectSpawn(LevelObject* object) {}

void TunnelDraw(Camera* camera) {
    if (gTunnel) TunnelDrawPieces(gTunnel, camera);
}

void TunnelDrawPieces(Tunnel* tunnel, Camera* camera) {
    int i;
    if (!tunnel->mReady && gTunnel) {
        for (int piece = 0; piece < tunnel->mNumPieces; piece++) tunnel->mTree.Add(piece);
        tunnel->mTree.Pack();
        tunnel->mReady = true;
    }
    Vec3 way;
    VecSub(&way, &camera->mPlace.mPos, &tunnel->mPieces[tunnel->mCurrent].mPos);
    if (fn_7FC90A9C(&way) > tunnel->mRadii[tunnel->mPieces[tunnel->mCurrent].mModel]) {
        bool found = false;
        if (tunnel->mCurrent < tunnel->mNumPieces - 1) {        // it is in the i one, most of the time
            i = tunnel->mCurrent + 1;
            VecSub(&way, &camera->mPlace.mPos, &tunnel->mPieces[i].mPos);
            if (fn_7FC90A9C(&way) < tunnel->mRadii[tunnel->mPieces[i].mModel]) {
                tunnel->mCurrent = i;
                found = true;
            }
        }
        if (!found) {
            for (i = 0; i < tunnel->mNumPieces; i++) {
                VecSub(&way, &camera->mPlace.mPos, &tunnel->mPieces[i].mPos);
                if (fn_7FC90A9C(&way) < tunnel->mRadii[tunnel->mPieces[i].mModel]) {
                    tunnel->mCurrent = i;
                    break;
                }
            }
        }
    }
    // The game's own mistakes: the first angle is not turned into radians, and the second is worked out for nothing.
    const f32 wide = fn_80053800(0.5f * camera->mFovX);
    fn_80053800(0.008726646f * camera->mFovY);
    i = tunnel->mCurrent - kPiecesDrawn;
    if (i < 0) i = 0;
    for (; i < tunnel->mNumPieces && i < tunnel->mCurrent + kPiecesDrawn; i++) {
        Mtx34 view, m;
        m.m[0][0] = tunnel->mPieces[i].mAxisX.x;
        m.m[1][0] = tunnel->mPieces[i].mAxisX.y;
        m.m[2][0] = tunnel->mPieces[i].mAxisX.z;
        m.m[0][1] = tunnel->mPieces[i].mAxisY.x;
        m.m[1][1] = tunnel->mPieces[i].mAxisY.y;
        m.m[2][1] = tunnel->mPieces[i].mAxisY.z;
        m.m[0][2] = tunnel->mPieces[i].mAxisZ.x;
        m.m[1][2] = tunnel->mPieces[i].mAxisZ.y;
        m.m[2][2] = tunnel->mPieces[i].mAxisZ.z;
        m.m[0][3] = tunnel->mPieces[i].mPos.x;
        m.m[1][3] = tunnel->mPieces[i].mPos.y;
        m.m[2][3] = tunnel->mPieces[i].mPos.z;
        fn_7FC90610(&view, &camera->mWorld, &m);
        const f32 radius = tunnel->mRadii[tunnel->mPieces[i].mModel];
        const f32 depth = view.m[2][3];
        if (depth >= radius) continue;
        if (depth < -(camera->mFar - radius)) continue;
        f32 side = FAbs(view.m[0][3]) - radius;
        const f32 distance = FAbs(depth);
        if (side < 0.0f) side = 0.0f;
        if (side / distance > wide) continue;
        side = FAbs(view.m[1][3]) - radius;
        if (side < 0.0f) side = 0.0f;
        if (side / distance > wide) continue;
        StaticModelDraw(tunnel->mModels[tunnel->mPieces[i].mModel], &view, 0, 0x80);
    }
}

void TunnelFree() {
    if (!gTunnel) return;
    RaysRemoveGround(TunnelHitRay, TunnelHitBall);
    for (int i = 0; i < gTunnel->mNumModels; i++) StaticModelDelete(gTunnel->mModels[i]);
    gTunnel->mTree.Free();
    HeapFree(gTunnel->mPieces);
    MemDelete(gTunnel);
}

bool TunnelHitRay(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length) {
    return TunnelHitBall(from, way, what, hit, length, 0.0f);
}

bool TunnelHitBall(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length, f32 radius) {
    if (!(what & kRayGround)) return false;
    if (gTunnel && gTunnel->mReady) {
        bool found = false;
        const f32 full = length;
        Vec3 center;
        center.x = 0.0f;
        center.y = 0.0f;
        center.z = 0.0f;
        TunnelHitNode(gTunnel, from, way, &length, radius, what, hit, &found, gTunnel->mTree.mRoot, &center, kStaticTreeSize);
        if (found) {
            hit->mPart = length / full;
            hit->mObject = gRayShapes.mGround;
            hit->mWhat = kHitObject;
        }
        return found;
    }
    return false;
}

void TunnelHitNode(Tunnel* tunnel, const Vec3* from, const Vec3* way, f32* length, f32 radius, u32 what, RayHit* hit, bool* found,
                   const QuadStaticNode* node, const Vec3* center, f32 size) {
    RayHit one;
    Vec3 min, max;
    if (!node) return;
    if (!node->mBranch) {
        for (int i = 0; i < node->mCount; i++) {
            const u16 piece = node->mItems[i];
            const f32 around = tunnel->mRadii[tunnel->mPieces[piece].mModel];
            min.x = tunnel->mPieces[piece].mPos.x - around;
            min.y = tunnel->mPieces[piece].mPos.y - around;
            min.z = tunnel->mPieces[piece].mPos.z - around;
            max.x = tunnel->mPieces[piece].mPos.x + around;
            max.y = tunnel->mPieces[piece].mPos.y + around;
            max.z = tunnel->mPieces[piece].mPos.z + around;
            if (0.0f == radius ? RayBox(from, way, &min, &max, &one, *length) :
                                 SphereRayBox(from, way, &min, &max, &one, *length, radius)) {
                Mtx34 m, back;
                Vec3 start, dir;
                m.m[0][0] = tunnel->mPieces[piece].mAxisX.x;
                m.m[1][0] = tunnel->mPieces[piece].mAxisX.y;
                m.m[2][0] = tunnel->mPieces[piece].mAxisX.z;
                m.m[0][1] = tunnel->mPieces[piece].mAxisY.x;
                m.m[1][1] = tunnel->mPieces[piece].mAxisY.y;
                m.m[2][1] = tunnel->mPieces[piece].mAxisY.z;
                m.m[0][2] = tunnel->mPieces[piece].mAxisZ.x;
                m.m[1][2] = tunnel->mPieces[piece].mAxisZ.y;
                m.m[2][2] = tunnel->mPieces[piece].mAxisZ.z;
                m.m[0][3] = tunnel->mPieces[piece].mPos.x;
                m.m[1][3] = tunnel->mPieces[piece].mPos.y;
                m.m[2][3] = tunnel->mPieces[piece].mPos.z;
                fn_7FC9025C(&back, &m);
                VecAdd(&dir, from, way);
                fn_7FC8F9F0(&start, &back, from);
                fn_7FC8F9F0(&dir, &back, &dir);
                VecSub(&dir, &dir, &start);
                fn_7FC90D50(&dir);
                if (0.0f == radius ? StaticModelRay(&start, &dir, tunnel->mModels[tunnel->mPieces[piece].mModel], 14, 0, &one, *length) :
                                     StaticModelSphereRay(&start, &dir, tunnel->mModels[tunnel->mPieces[piece].mModel], 14, 0, &one,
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
            if (near) TunnelHitNode(tunnel, from, way, length, radius, what, hit, found, node->mChildren[i], &middle, half);
        }
    }
}

bool TunnelAtStart() {
    if (!gTunnel) return true;
    if (gTunnel->mCurrent < 10) return true;
    return false;
}
