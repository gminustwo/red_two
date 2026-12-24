#include "Game/RayTests.hpp"

#include "Engine/Math.hpp"
#include "Engine/Physics.hpp"
#include "Game/CraftParts.hpp"
#include "System/Heap.hpp"

extern const u32 lbl_7FDBE01C[];    // the table of virtual functions

SphereCollider::SphereCollider() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBE01C);
#endif
    Vec3* pos = GetPos();
    pos->x = 0.0f;
    pos->y = 0.0f;
    pos->z = 0.0f;
    Vec3 none;
    none.x = 0.0f;
    none.y = 0.0f;
    none.z = 0.0f;
    SetSpeed(&none);
    mRadius = 1.0f;
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
SphereCollider* fn_7FC29D88(SphereCollider* sphere, s16 kind) {
    if (sphere) {
        SetTable(sphere, 0, lbl_7FDBE01C);
        fn_7FC29930(sphere, 0);
        if (kind > 0) MemDelete(sphere);
    }
    return sphere;
}

bool fn_7FC29DEC(SphereCollider* sphere, const Vec3* point, f32 margin) {
    if (!sphere->mOn) return false;
    Vec3 way;
    VecSub(&way, point, sphere->GetCenter());
    const f32 radius = sphere->mRadius;
    if (fn_7FC90A9C(&way) <= margin + radius) return true;
    return false;
}

bool fn_7FC29EA8(SphereCollider* sphere, const Vec3* min, const Vec3* max) {
    if (!sphere->mOn) return false;
    if (!sphere->mBounded) return true;
    if (sphere->mMax.x < min->x || sphere->mMin.x > max->x) return false;
    if (sphere->mMax.y < min->y || sphere->mMin.y > max->y) return false;
    if (sphere->mMax.z < min->z || sphere->mMin.z > max->z) return false;
    return true;
}

bool fn_7FC29F50(SphereCollider* sphere, const Vec3* point, PhysicsContact* contact, bool always) {
    Vec3 way;
    VecSub(&way, point, sphere->GetCenter());
    if (FAbs(way.y) < 0.95f) way.y = 0.0f;      // pushes to the side, but near the top and the bottom
    const f32 distance = fn_7FC90D50(&way);
    if (distance <= sphere->mRadius) {
        contact->mNormal = way;
        contact->x14_ = sphere->mRadius - distance;
        contact->mTime = 0.0f;
        contact->mParticle = 0;
        contact->mCollider = sphere;
        return true;
    }
    if (always) {
        contact->mNormal = way;
        contact->x14_ = sphere->mRadius - distance;
        if (contact->x14_ < 0.0f) contact->x14_ = 0.0f;
        contact->mTime = 0.0f;
        contact->mParticle = 0;
        contact->mCollider = sphere;
    }
    return false;
}

bool fn_7FC2A0AC(SphereCollider* sphere, const Vec3* from, const Vec3* way, PhysicsContact* contact) {
    f32 part;
    const f32 radius = sphere->mRadius;
    if (RaySphere(&part, from, way, sphere->GetCenter(), radius)) {
        if (part < 0.0f) part = 0.0f;
        if (part > 1.0f) part = 1.0f;
        Vec3 at;
        VecAddScaled(&at, from, way, part);
        sphere->HitPoint(&at, contact, true);
        contact->mTime = part;
        return true;
    }
    return false;
}

void fn_7FC2A1B4(SphereCollider* sphere, f32) {
    const f32 radius = sphere->mRadius;
    Vec3 size;
    size.x = radius;
    size.y = radius;
    size.z = radius;
    VecSub(&sphere->mMin, sphere->GetPos(), &size);
    VecAdd(&sphere->mMax, sphere->GetPos(), &size);
    sphere->mBounded = true;
}

// The box around the way. The game's own mistake: end does not begin at from, but at whatever is in the memory.
static inline void BoxOf(Vec3* low, Vec3* high, const Vec3* from, const Vec3* way) {
    Vec3 end;
    VecAdd(&end, &end, way);
    if (from->x < end.x) {
        low->x = from->x;
        high->x = end.x;
    } else {
        low->x = end.x;
        high->x = from->x;
    }
    if (from->y < end.y) {
        low->y = from->y;
        high->y = end.y;
    } else {
        low->y = end.y;
        high->y = from->y;
    }
    if (from->z < end.z) {
        low->z = from->z;
        high->z = end.z;
    } else {
        low->z = end.z;
        high->z = from->z;
    }
}

bool fn_7FC2A26C(SphereCollider* sphere, f32 dt, const LargeVector* invMass, LargeVector* pos, LargeVector* speed, PhysicsContact* contacts) {
    if (!sphere->mOn) return false;
    bool hit = false;
    for (u32 i = 0; i < Count(pos); i++) {
        if (0.0f != At(invMass, i).x && 0.0f != contacts[i].mTime) {
            PhysicsContact one;
            Vec3 way;
            Vec3 point = At(pos, i);
            Vec3 step = At(speed, i);
            VecScale(&way, &step, dt);
            Vec3 low, high;
            BoxOf(&low, &high, &point, &way);
            if (sphere->Touches(&low, &high) && sphere->HitMove(&point, &way, &one)) {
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

bool fn_7FC2A4B8(SphereCollider* sphere, f32 dt, const PhysicsEdges* edges, const LargeVector* invMass, LargeVector* pos, LargeVector* speed) {
    if (!sphere->mOn) return false;
    bool hit = false;
    u32 a, b;
    for (u32 i = 0; i < edges->Count(); i++) {
        a = edges->Pair(i)[0];
        b = edges->Pair(i)[1];
        if (0.0f != At(invMass, a).x && 0.0f != At(invMass, b).x) {
            Vec3 pointA = At(pos, a);
            Vec3 pointB = At(pos, b);
            Vec3 way;
            VecSub(&way, &pointB, &pointA);
            Vec3 low, high;
            PhysicsContact one;
            BoxOf(&low, &high, &pointA, &way);
            if (sphere->Touches(&low, &high)) {
                if (!sphere->HitMove(&pointA, &way, &one)) {
                    VecAddScaled(&pointA, &pointA, &At(speed, a), dt);
                    VecAddScaled(&pointB, &pointB, &At(speed, b), dt);
                    VecSub(&way, &pointB, &pointA);
                    BoxOf(&low, &high, &pointA, &way);
                    if (!sphere->Touches(&low, &high)) continue;
                    if (!sphere->HitMove(&pointA, &way, &one)) continue;
                }
                hit = true;
                if (0.0f != At(invMass, a).x) VecAddScaled(&At(speed, a), &At(speed, a), &one.mNormal, 1.0f + one.x14_);
                if (0.0f != At(invMass, b).x) VecAddScaled(&At(speed, b), &At(speed, b), &one.mNormal, 1.0f + one.x14_);
            }
        }
    }
    return hit;
}

bool fn_7FC2A8C0(SphereCollider* sphere, const LargeVector* invMass, LargeVector* pos) {
    if (!sphere->mOn) return false;
    bool hit = false;
    for (u32 i = 0; i < Count(pos); i++) {
        if (0.0f != At(invMass, i).x) {
            PhysicsContact one;
            Vec3 point = At(pos, i);
            if (sphere->HitPoint(&point, &one, false)) {
                VecAddScaled(&point, &point, &one.mNormal, one.x14_);
                hit = true;
                At(pos, i) = point;
            }
        }
    }
    return hit;
}

void fn_7FC2A9E8(SphereCollider* sphere, const Vec3* by) { VecAdd(sphere->GetPos(), sphere->GetPos(), by); }

void fn_7FC2AA6C(SphereCollider* sphere) {}

void fn_7FC2AA70(SphereCollider* sphere) {
    if (sphere->x44_) sphere->GetPos();     // drew it, perhaps
}
