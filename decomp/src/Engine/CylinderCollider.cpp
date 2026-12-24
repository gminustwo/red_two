#include "Engine/Math.hpp"
#include "Engine/Physics.hpp"
#include "Game/CraftParts.hpp"
#include "System/Heap.hpp"

extern const u32 lbl_7FDBDE88[];    // the table of virtual functions

CylinderCollider::CylinderCollider() {
#ifndef __MWERKS__          // that one does it by itself
    SetTable(this, 0, lbl_7FDBDE88);
#endif
    Vec3* pos = GetPos();
    pos->x = 0.0f;
    pos->y = 0.0f;
    pos->z = 0.0f;
    Vec3 v;
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    SetSpeed(&v);
    mRadius = 1.0f;
    v.y = 1.0f;
    mAxis = v;
}

// Every collider's, like the next four that take a PhysicsCollider.
void fn_7FC27F58(PhysicsCollider* collider, const Vec3* speed) { collider->mSpeed = *speed; }

Vec3* fn_7FC27F74(PhysicsCollider* collider) { return &collider->mPos; }

// The compiler's form of a destructor: kind says whether to free the memory as well.
CylinderCollider* fn_7FC27F7C(CylinderCollider* cylinder, s16 kind) {
    if (cylinder) {
        SetTable(cylinder, 0, lbl_7FDBDE88);
        fn_7FC29930(cylinder, 0);
        if (kind > 0) MemDelete(cylinder);
    }
    return cylinder;
}

bool fn_7FC27FE0(CylinderCollider* cylinder, const Vec3* point, f32 margin) {
    if (!cylinder->mOn) return false;
    const Vec3* axis = &cylinder->mAxis;
    if (DistanceToLine(point, cylinder->GetCenter(), axis, nullptr) <= margin + cylinder->mRadius) return true;
    return false;
}

const Vec3* fn_7FC28088(PhysicsCollider* collider) { return &collider->mPos; }

bool fn_7FC28090(CylinderCollider* cylinder, const Vec3* min, const Vec3* max) {
    if (!cylinder->mOn) return false;
    if (cylinder->mBounded) {
        if (min->x > cylinder->mMax.x || cylinder->mMin.x > max->x) return false;
        if (min->y > cylinder->mMax.y || cylinder->mMin.y > max->y) return false;
        if (min->z > cylinder->mMax.z || cylinder->mMin.z > max->z) return false;
        return true;
    }
    return true;
}

// It has a box only along an axis; another gets none that ends.
void fn_7FC28138(CylinderCollider* cylinder, f32) {
    cylinder->mBounded = false;
    if (1.0f == FAbs(cylinder->GetAxis()->x)) {
        cylinder->mBounded = true;
        cylinder->mMin.x = -1e37f;
        cylinder->mMax.x = 1e37f;
        cylinder->mMin.y = cylinder->GetPos()->y - cylinder->GetRadius();
        cylinder->mMax.y = cylinder->GetPos()->y + cylinder->GetRadius();
        cylinder->mMin.z = cylinder->GetPos()->z - cylinder->GetRadius();
        cylinder->mMax.z = cylinder->GetPos()->z + cylinder->GetRadius();
    } else if (1.0f == FAbs(cylinder->GetAxis()->y)) {
        cylinder->mBounded = true;
        cylinder->mMin.y = -1e37f;
        cylinder->mMax.y = 1e37f;
        cylinder->mMin.x = cylinder->GetPos()->x - cylinder->GetRadius();
        cylinder->mMax.x = cylinder->GetPos()->x + cylinder->GetRadius();
        cylinder->mMin.z = cylinder->GetPos()->z - cylinder->GetRadius();
        cylinder->mMax.z = cylinder->GetPos()->z + cylinder->GetRadius();
    } else if (1.0f == FAbs(cylinder->GetAxis()->z)) {
        cylinder->mBounded = true;
        cylinder->mMin.z = -1e37f;
        cylinder->mMax.z = 1e37f;
        cylinder->mMin.x = cylinder->GetPos()->x - cylinder->GetRadius();
        cylinder->mMax.x = cylinder->GetPos()->x + cylinder->GetRadius();
        cylinder->mMin.y = cylinder->GetPos()->y - cylinder->GetRadius();
        cylinder->mMax.y = cylinder->GetPos()->y + cylinder->GetRadius();
    } else {
        cylinder->mMin.x = cylinder->mMin.y = cylinder->mMin.z = -1e37f;
        cylinder->mMax.x = cylinder->mMax.y = cylinder->mMax.z = 1e37f;
    }
}

bool fn_7FC283F8(CylinderCollider* cylinder, const Vec3* point, PhysicsContact* contact, bool always) {
    const Vec3* axis = &cylinder->mAxis;
    Vec3 way;
    f32 along;
    const f32 distance = DistanceToLine(point, cylinder->GetCenter(), axis, &along);
    if (distance <= cylinder->mRadius) {
        VecAddScaled(&way, cylinder->GetCenter(), axis, along);
        VecSub(&way, point, &way);
        fn_7FC90D50(&way);
        contact->mNormal = way;
        contact->x14_ = cylinder->mRadius - distance;
        contact->mTime = 0.0f;
        contact->mParticle = 0;
        contact->mCollider = cylinder;
        return true;
    }
    if (always) {
        VecAddScaled(&way, cylinder->GetCenter(), axis, along);
        VecSub(&way, point, &way);
        fn_7FC90D50(&way);
        contact->mNormal = way;
        contact->x14_ = cylinder->mRadius - distance;
        if (contact->x14_ < 0.0f) contact->x14_ = 0.0f;
        contact->mTime = 0.0f;
        contact->mParticle = 0;
        contact->mCollider = cylinder;
    }
    return false;
}

static inline bool IsZero(const Vec3* v) {
    if (v->x == 0.0f && v->y == 0.0f && v->z == 0.0f) return true;
    return false;
}

bool fn_7FC285D8(CylinderCollider* cylinder, const Vec3* from, const Vec3* way, PhysicsContact* contact) {
    if (!cylinder->mOn) return false;
    if (cylinder->HitPoint(from, contact, false)) return true;
    if (IsZero(way)) return false;
    Vec3 rel;
    VecSub(&rel, from, cylinder->GetCenter());
    Vec3 across;
    Vec3 out;
    Vec3 other;
    Vec3 dir = *way;
    const f32 length = fn_7FC90D50(&dir);
    fn_7FC8FC40(&across, &dir, cylinder->GetAxis());
    const f32 size = fn_7FC90A9C(&across);
    if (0.0f == size) {     // the way runs along the cylinder
        VecSubScaled(&out, &rel, cylinder->GetAxis(), VecDot(&rel, cylinder->GetAxis()));
        const f32 distance = fn_7FC90D50(&out);
        if (distance <= cylinder->mRadius) {
            contact->mCollider = cylinder;
            contact->x14_ = cylinder->mRadius - distance;
            contact->mNormal = out;
            contact->mParticle = 0;
            contact->mTime = 0.0f;
            return true;
        }
        return false;
    }
    fn_7FC90D50(&across);
    const f32 apart = FAbs(VecDot(&rel, &across));
    const bool hit = apart <= cylinder->mRadius;
    if (hit) {
        fn_7FC8FC40(&other, &rel, cylinder->GetAxis());
        const f32 middle = -VecDot(&other, &across) / size;
        fn_7FC8FC40(&other, &across, cylinder->GetAxis());
        fn_7FC90D50(&other);
        const f32 cosine = VecDot(&dir, &other);
        const f32 half = FAbs(fn_7FC8E954(cylinder->mRadius * cylinder->mRadius - apart * apart) / cosine);
        const f32 in = middle - half;
        if (in <= 0.0f) return cylinder->HitPoint(from, contact, false);
        if (in > length) return false;
        Vec3 at;
        VecAddScaled(&at, from, &dir, in);
        cylinder->HitPoint(&at, contact, true);
        contact->mTime = in / length;
        return true;
    }
    return hit;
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

bool fn_7FC2895C(CylinderCollider* cylinder, f32 dt, const LargeVector* invMass, LargeVector* pos, LargeVector* speed, PhysicsContact* contacts) {
    if (!cylinder->mOn) return false;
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
            if (cylinder->Touches(&low, &high) && cylinder->HitMove(&point, &way, &one)) {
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

bool fn_7FC28BA8(CylinderCollider* cylinder, f32 dt, const PhysicsEdges* edges, const LargeVector* invMass, LargeVector* pos, LargeVector* speed) {
    if (!cylinder->mOn) return false;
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
            if (cylinder->Touches(&low, &high)) {
                if (!cylinder->HitMove(&pointA, &way, &one)) {
                    VecAddScaled(&pointA, &pointA, &At(speed, a), dt);
                    VecAddScaled(&pointB, &pointB, &At(speed, b), dt);
                    VecSub(&way, &pointB, &pointA);
                    BoxOf(&low, &high, &pointA, &way);
                    if (!cylinder->Touches(&low, &high)) continue;
                    if (!cylinder->HitMove(&pointA, &way, &one)) continue;
                }
                hit = true;
                if (0.0f != At(invMass, a).x) {
                    one.mParticle = edges->Pair(i)[0];
                    fn_7FC299C8(&one, invMass, pos, speed, dt);
                }
                if (0.0f != At(invMass, b).x) {
                    one.mParticle = edges->Pair(i)[1];
                    fn_7FC299C8(&one, invMass, pos, speed, dt);
                }
            }
        }
    }
    return hit;
}

bool fn_7FC28F90(CylinderCollider* cylinder, const Vec3* from, const Vec3* way, f32* in, f32* out) {
    if (!cylinder->mOn) return false;
    Vec3 rel;
    rel.x = from->x - cylinder->GetCenter()->x;
    rel.y = from->y - cylinder->GetCenter()->y;
    rel.z = from->z - cylinder->GetCenter()->z;
    if (VecDot(&rel, way) > 0.0f) return false;
    Vec3 across;
    Vec3 apartWay;
    Vec3 other;
    fn_7FC8FC40(&across, way, cylinder->GetAxis());
    const f32 size = fn_7FC90A9C(&across);
    if (0.0f == size) {     // the way runs along the cylinder
        const f32 along = VecDot(&rel, cylinder->GetAxis());
        apartWay.x = rel.x - along * cylinder->GetAxis()->x;
        apartWay.y = rel.y - along * cylinder->GetAxis()->y;
        apartWay.z = rel.z - along * cylinder->GetAxis()->z;
        fn_7FC90A9C(&apartWay);
        *in = -1e37f;
        *out = 1e37f;
        return false;
    }
    fn_7FC90D50(&across);
    const f32 apart = FAbs(VecDot(&rel, &across));
    const bool hit = apart <= cylinder->mRadius;
    if (hit) {
        fn_7FC8FC40(&other, &rel, cylinder->GetAxis());
        const f32 middle = -VecDot(&other, &across) / size;
        fn_7FC8FC40(&other, &across, cylinder->GetAxis());
        fn_7FC90D50(&other);
        const f32 cosine = VecDot(way, &other);
        const f32 half = FAbs(fn_7FC8E954(cylinder->mRadius * cylinder->mRadius - apart * apart) / cosine);
        *in = middle - half;
        *out = middle + half;
    }
    return hit;
}

void fn_7FC29238(CylinderCollider* cylinder, const Vec3* by) { VecAdd(cylinder->GetPos(), cylinder->GetPos(), by); }

void fn_7FC292BC(CylinderCollider* cylinder) {}

void fn_7FC292C0(CylinderCollider* cylinder) {
    if (cylinder->x44_) cylinder->GetPos();     // drew it, perhaps
}

void fn_7FC292F8(PhysicsCollider* collider, const Vec3* pos) { collider->mPos = *pos; }

const Vec3* fn_7FC29314(PhysicsCollider* collider) { return &collider->mSpeed; }
