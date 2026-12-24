#include "Game/HeightRay.hpp"

#include "Engine/Math.hpp"
#include "Engine/Physics.hpp"
#include "Game/CameraView.hpp"
#include "Game/CraftParts.hpp"
#include "System/Heap.hpp"

extern const u32 lbl_7FDBDF1C[];    // the table of virtual functions

GameCollider::GameCollider() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBDF1C);
#endif
    mKinds = nullptr;
    mNumKinds = 0;
    mRadius = 0.0f;
    x4c_ = false;
    mGroundOnly = false;
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
GameCollider* fn_7FC29374(GameCollider* game, s16 kind) {
    if (game) {
        SetTable(game, 0, lbl_7FDBDF1C);
        if (game->mKinds) MemDeleteArray(game->mKinds);
        fn_7FC29930(game, 0);
        if (kind > 0) MemDelete(game);
    }
    return game;
}

bool fn_7FC293E8(GameCollider* game, const Vec3* point, f32 margin) { return true; }

bool fn_7FC293F0(GameCollider* game, const Vec3* min, const Vec3* max) {
    if (game->mGroundOnly) {
        f32 height;
        if (HeightGround(&height, nullptr, min->x, min->z) && 2.0f + height < min->y) return false;
    }
    return true;
}

static inline bool IsSmall(const Vec3* v, f32 tolerance) {
    if (FAbs(v->x) <= tolerance && FAbs(v->y) <= tolerance && FAbs(v->z) <= tolerance) return true;
    return false;
}

bool fn_7FC29464(GameCollider* game, const Vec3* from, const Vec3* way, PhysicsContact* contact) {
    if (IsSmall(way, 1e-6f)) return false;
    if (!game->mGroundOnly) {
        RayHit hit;
        Vec3 dir = *way;
        const f32 length = fn_7FC90D50(&dir);
        const f32 sq = VecLengthSq(&dir);
        if (!fn_7FC8F99C(sq, 1.0f, 0.0001f) || fn_7FC8F9C0(sq)) return false;
        if (fn_7FCACFA4(from, &dir, 14, &hit, game->GetKinds(), game->GetNumKinds(), nullptr, 0, length, game->GetRadius())) {
            contact->mTime = hit.mPart;
            contact->mNormal = hit.mNormal;
            contact->mCollider = game;
            if (contact->mTime < 0.0f) contact->mTime = 0.0f;
            if (contact->mTime > 1.0f) contact->mTime = 1.0f;
            contact->x14_ = 0.0f;
            contact->mParticle = 0;
            return true;
        }
    } else {
        if (way->y >= 0.0f) return false;
        Vec3 end;
        VecAdd(&end, from, way);
        f32 height;
        Vec3 normal;
        if (HeightGround(&height, &normal, end.x, end.z) && height >= end.y) {
            contact->mTime = 0.0f;
            contact->mNormal = normal;
            contact->mCollider = game;
            if (contact->mTime < 0.0f) contact->mTime = 0.0f;
            if (contact->mTime > 1.0f) contact->mTime = 1.0f;
            contact->x14_ = height - end.y;
            contact->mParticle = 0;
            return true;
        }
    }
    return false;
}

bool fn_7FC29738(GameCollider* game, f32 dt, const LargeVector* invMass, LargeVector* pos, LargeVector* speed, PhysicsContact* contacts) {
    if (!game->mOn) return false;
    bool hit = false;
    for (u32 i = 0; i < Count(pos); i++) {
        if (0.0f != At(invMass, i).x && 0.0f != contacts[i].mTime) {
            Vec3 point = At(pos, i);
            Vec3 step = At(speed, i);
            Vec3 way;
            VecScale(&way, &step, dt);
            PhysicsContact one;
            if (game->HitMove(&point, &way, &one)) {
                if (one.mTime < contacts[i].mTime) {
                    one.mParticle = i;
                    contacts[i] = one;
                }
                hit = true;
            }
        }
    }
    return hit;
}
