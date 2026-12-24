#include "Engine/Math.hpp"
#include "Engine/Physics.hpp"
#include "Game/CraftParts.hpp"
#include "System/Heap.hpp"

extern const u32 lbl_7FDBDF88[];    // the table of virtual functions

PhysicsCollider::PhysicsCollider() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBDF88);
#endif
    mSlide = 0.001f;
    mBounce = 1.0f;
    mOn = true;
    x42_ = false;
    x41_ = true;
    x43_ = false;
    x44_ = false;
    VecZero(&mSpeed);
    VecZero(&mPos);
}

// The compiler's form of a destructor: kind says whether to free the memory as well.
PhysicsCollider* fn_7FC29930(PhysicsCollider* collider, s16 kind) {
    if (collider) {
        SetTable(collider, 0, lbl_7FDBDF88);
        if (kind > 0) MemDelete(collider);
    }
    return collider;
}

// What a collider does that hits nothing.
bool fn_7FC2997C(PhysicsCollider* collider, const Vec3* point, f32 margin) { return false; }
bool fn_7FC29984(PhysicsCollider* collider, const Vec3* min, const Vec3* max) { return false; }
void fn_7FC2998C(PhysicsCollider* collider, f32) {}
bool fn_7FC29990(PhysicsCollider* collider, const Vec3* point, PhysicsContact* contact, bool always) { return false; }
bool fn_7FC29998(PhysicsCollider* collider, const Vec3* from, const Vec3* way, PhysicsContact* contact) { return false; }
bool fn_7FC299A0(PhysicsCollider* collider, f32 dt, const LargeVector* invMass, LargeVector* pos, LargeVector* speed, PhysicsContact* contacts) {
    return false;
}
bool fn_7FC299A8(PhysicsCollider* collider, f32 dt, const PhysicsEdges* edges, const LargeVector* invMass, LargeVector* pos, LargeVector* speed) {
    return false;
}
bool fn_7FC299B0(PhysicsCollider* collider) { return false; }
bool fn_7FC299B8(PhysicsCollider* collider, const LargeVector* invMass, LargeVector* pos) { return false; }
bool fn_7FC299C0(PhysicsCollider* collider, const Vec3* from, const Vec3* way, f32* in, f32* out) { return false; }

// Changes the speed of the particle that hit something. False if it leaves by itself.
bool fn_7FC299C8(PhysicsContact* contact, const LargeVector* invMass, LargeVector* pos, LargeVector* speed, f32 dt) {
    bool changed = false;
    Vec3 rel;
    VecSub(&rel, &At(speed, contact->mParticle), contact->mCollider->GetSpeed());
    if (VecDot(&contact->mNormal, &rel) <= 0.0f) {
        Vec3 against = contact->mNormal;
        const f32 closing = VecDot(&contact->mNormal, &At(speed, contact->mParticle));
        VecScale(&against, &against, closing);
        rel = At(speed, contact->mParticle);
        VecSub(&rel, &rel, &against);
        if (closing < 0.0f)
            VecScale(&against, &against, contact->mCollider->mBounce);
        else
            VecScale(&against, &against, 0.0f);
        VecScale(&rel, &rel, contact->mCollider->mSlide);
        VecSub(&At(speed, contact->mParticle), &rel, &against);
        const f32 push = VecDot(&contact->mNormal, contact->mCollider->GetSpeed());
        if (push > 0.0f)
            VecAddScaled(&At(speed, contact->mParticle), &At(speed, contact->mParticle), &contact->mNormal, push);
        changed = true;
    }
    return changed;
}

f32 DistanceToLine(const Vec3* point, const Vec3* on, const Vec3* dir, f32* along) {
    Vec3 way;
    VecSub(&way, point, on);
    const f32 sq = VecDot(dir, dir);
    const f32 part = VecDot(&way, dir) / sq;
    VecSubScaled(&way, &way, dir, part);
    if (along) *along = part;
    return fn_7FC90A9C(&way);
}

void fn_7FC29CE8(PhysicsCollider* collider, const Vec3* by) {}
void fn_7FC29CEC(PhysicsCollider* collider) {}
void fn_7FC29CF0(PhysicsCollider* collider) {}
