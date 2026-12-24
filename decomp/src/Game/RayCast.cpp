#include "Game/RayCast.hpp"

#include "Engine/Math.hpp"
#include "Engine/ModelPackage.hpp"
#include "Engine/Placement.hpp"
#include "Engine/Vec.hpp"
#include "Game/CameraView.hpp"
#include "Game/ObjectRegistry.hpp"
#include "Game/RayTests.hpp"
#include "Game/WObject.hpp"
#include "System/Log.hpp"

#define AXIS(v, i) (reinterpret_cast<const f32*>(v)[i])
#define AXIS_OF(v, i) (reinterpret_cast<f32*>(v)[i])

const f32 kFarAway = 1000000.0f;

RayShapesHit gRayShapes;
HitShape gLastHitShape;
Rays gRays;

bool RaysInit() {
    Vec3 min;
    Vec3 max;
    gRayShapes.mGround = kNoObject;
    min.x = -kFarAway;
    min.y = 0.0f;
    min.z = -kFarAway;
    max.x = kFarAway;
    max.y = 0.0f;
    max.z = kFarAway;
    gRays.mTree = QuadTreeNew(&min, &max, 10, 200, gMaxObjects);
    gRays.mNumGrounds = 0;
    return true;
}

bool RaysShutdown() {
    QuadTreeDestroy(gRays.mTree, 1);
    gRayShapes.mGround = kNoObject;
    return true;
}

void RaysAddGround(GroundRay ray, GroundSphereRay ball) {
    gRays.mGroundRays[gRays.mNumGrounds] = ray;
    gRays.mGroundSphereRays[gRays.mNumGrounds++] = ball;
}

void RaysRemoveGround(GroundRay ray, GroundSphereRay ball) {
    for (int i = 0; i < gRays.mNumGrounds; i++) {
        if (gRays.mGroundRays[i] == ray && gRays.mGroundSphereRays[i] == ball) {
            for (int next = i + 1; next < gRays.mNumGrounds; next++, i++) {
                gRays.mGroundRays[i] = gRays.mGroundRays[next];
                gRays.mGroundSphereRays[i] = gRays.mGroundSphereRays[next];
            }
            gRays.mNumGrounds--;
            return;
        }
    }
}

void RaysHideGrounds() {
    gRays.mNumHidden = gRays.mNumGrounds;
    gRays.mNumGrounds = 0;
}

void RaysShowGrounds() { gRays.mNumGrounds = gRays.mNumHidden; }

void RaysSetGround(u32 object) { gRayShapes.mGround = object; }

void RaysSetBounds(const Vec3* min, const Vec3* max) { QuadTreeSetBounds(gRays.mTree, min, max); }

static inline bool SphereOf(WObject* object, ObjectSphere* sphere) {
    const bool found = object->mTable->FindSphere(object, sphere);
    return found;
}

QuadItem* RaysAddObject(WObject* object) {
    ObjectSphere sphere;
    SphereOf(object, &sphere);
    return QuadTreeAdd(gRays.mTree, object, &sphere.mCenter, sphere.mRadius);
}

void RaysRemoveObject(QuadItem* item) {
    if (item) QuadTreeRemove(gRays.mTree, item);
}

void RaysMoveObject(WObject* object, QuadItem* item) {
    if (item) {
        ObjectSphere sphere;
        SphereOf(object, &sphere);
        WObject* moved = static_cast<WObject*>(QuadTreeMove(gRays.mTree, item, &sphere.mCenter, sphere.mRadius));
        if (moved->mModel) ModelMoved(moved->mModel);
    }
}

f32 LineDistance(const Vec3* point, const Vec3* from, const Vec3* way) {
    f32 x = point->x - from->x;
    f32 y = point->y - from->y;
    f32 z = point->z - from->z;
    const f32 part = (way->x * x + way->y * y + way->z * z) / (way->x * way->x + way->y * way->y + way->z * way->z);
    const f32 acrossX = x - way->x * part;
    const f32 acrossY = y - way->y * part;
    const f32 acrossZ = z - way->z * part;
    return fn_7FC8E954(acrossX * acrossX + acrossY * acrossY + acrossZ * acrossZ);
}

bool SphereHasPoint(const Vec3* point, const ObjectSphere* sphere) {
    Vec3 between;
    VecSub(&between, point, &sphere->mCenter);
    if (VecLengthSq(&between) <= sphere->mRadius * sphere->mRadius) return true;
    return false;
}

bool BoxHasPoint(const Vec3* point, const ModelCorners* box) {
    if (point->x >= box->mMin.x && point->x <= box->mMax.x && point->y >= box->mMin.y && point->y <= box->mMax.y &&
        point->z >= box->mMin.z && point->z <= box->mMax.z) {
        return true;
    }
    return false;
}

bool TurnedBoxHasPoint(const Vec3* point, const Placement* box) {
    Vec3 between;
    VecSub(&between, point, &box->mPos);
    if (FAbs(VecDot(&box->mAxis.x, &between)) <= box->x30_.x && FAbs(VecDot(&box->mAxis.y, &between)) <= box->x30_.y &&
        FAbs(VecDot(&box->mAxis.z, &between)) <= box->x30_.z) {
        return true;
    }
    return false;
}

bool SphereRayBoxEdges(const Vec3* from, const Vec3* way, const Vec3* half, Vec3* spot, f32* part, s32* side, f32 radius) {
    int beyond = 0;             // along how many axes it is outside the box
    int open = -1;              // the axis along which the edge goes
    f32 best = 0.0f;
    Vec3 corner;
    Vec3 pos;
    int i;
    for (i = 0; i < 3; i++) {
        AXIS_OF(&pos, i) = AXIS(from, i) + *part * AXIS(way, i);
        if (AXIS(&pos, i) > AXIS(half, i)) {
            AXIS_OF(&corner, i) = AXIS(half, i);
            beyond++;
        } else if (AXIS(&pos, i) < -AXIS(half, i)) {
            AXIS_OF(&corner, i) = -AXIS(half, i);
            beyond++;
        } else {
            AXIS_OF(&corner, i) = 0.0f;
            open = i;
        }
    }
    if (beyond < 2) return true;

    if (*side == 0) {
        f32 distance = 0.0f;
        for (i = 0; i < 3; i++) {
            if (i != open) {
                const f32 between = AXIS(from, i) - AXIS(&corner, i);
                distance += between * between;
            }
        }
        if (distance <= radius * radius) return true;
    }

    // Where the ray is radius away from the edge or corner: a * part^2 + 2 * b * part + c = radius^2
    f32 b, a, c, left;
    if (beyond == 3) {
        for (i = 0; i < 3; i++) {
            if (0.0f != AXIS(way, i)) {
                const f32 there = (AXIS(&corner, i) - AXIS(&pos, i)) / AXIS(way, i);
                if (there >= 0.0f && (open == -1 || there < best)) {
                    best = there;
                    open = i;
                }
            }
        }
        for (i = 0; i < 3; i++) {
            const f32 between = AXIS(from, i) - AXIS(&corner, i);
            if (i == 0) {
                c = between * between;
                b = between * AXIS(way, i);
                a = AXIS(way, i) * AXIS(way, i);
            } else {
                c += between * between;
                b += between * AXIS(way, i);
                a += AXIS(way, i) * AXIS(way, i);
            }
        }
        if (b >= 0.0f) return false;
        best += *part;
        left = b * b - a * (c - radius * radius);
        if (left >= 0.0f) {
            const f32 at = -(b + a * best);
            if (at <= 0.0f || left >= at * at) {
                open = -1;
                goto found;
            }
        }
        AXIS_OF(&corner, open) = -AXIS(&corner, open);
    } else {
        AXIS_OF(&corner, open) = AXIS(way, open) > 0.0f ? AXIS(half, open) : -AXIS(half, open);
    }

    for (i = 0; i < 3; i++) {
        if (i != open) {
            const f32 between = AXIS(from, i) - AXIS(&corner, i);
            if (i == 0 || (i == 1 && open == 0)) {
                c = between * between;
                b = between * AXIS(way, i);
                a = AXIS(way, i) * AXIS(way, i);
            } else {
                c += between * between;
                b += between * AXIS(way, i);
                a += AXIS(way, i) * AXIS(way, i);
            }
        }
    }
    if (b >= 0.0f) return false;
    left = b * b - a * (c - radius * radius);
    if (left >= 0.0f) {
        if (0.0f == AXIS(way, open)) goto found;
        f32 at = -(b + a * (*part + (AXIS(&corner, open) - AXIS(&pos, open)) / AXIS(way, open)));
        if (at <= 0.0f || left >= at * at) {
            at = -(b + a * best);
            if (at >= 0.0f && left <= at * at) goto found;
        } else {
            const f32 between = AXIS(from, open) - AXIS(&corner, open);
            a += AXIS(way, open) * AXIS(way, open);
            c += between * between;
            b += between * AXIS(way, open);
            left = b * b - a * (c - radius * radius);
            if (left >= 0.0f) {
                open = -1;
                goto found;
            }
        }
    }
    return false;

found:
    const f32 end = (-b - fn_7FC8E954(left)) / a;
    if (end > 1.0f) return false;
    *part = end;
    *side = 4;
    for (i = 0; i < 3; i++) {
        if (i != open) {
            AXIS_OF(spot, i) = AXIS(&corner, i);
        } else {
            AXIS_OF(spot, i) = AXIS(from, i) + end * AXIS(way, i);
        }
    }
    return true;
}

// The part of a ray between two sides of a box. *first gets the last side it enters, *last the first one it leaves.
static inline bool ClipSides(f32 from, f32 way, f32 half, f32* first, f32* last, s32* side, int axis) {
    if (0.0f == way) return from <= half && from >= -half;
    f32 part = (half - from) / way;
    if (way < 0.0f) {
        if (part > *last) return false;
        if (part > *first) {
            *first = part;
            *side = axis + 1;
        }
        part = (-half - from) / way;
        if (part < *first) return false;
        if (part < *last) *last = part;
        return true;
    }
    if (part < *first) return false;
    if (part < *last) *last = part;
    part = (-half - from) / way;
    if (part > *last) return false;
    if (part > *first) {
        *first = part;
        *side = -(axis + 1);
    }
    return true;
}

bool SphereRayBox(const Vec3* from, const Vec3* way, const Vec3* min, const Vec3* max, RayHit* hit, f32 length, f32 radius) {
    int i;
    s32 side;
    f32 first;
    Vec3 spot, relative, line, half, middle, size, whole;
    VecScale(&whole, way, length);
    VecSub(&size, max, min);
    VecAddScaled(&middle, min, &size, 0.5f);
    side = 0;
    first = 0.0f;
    f32 last = 1.0f;
    for (i = 0; i < 3; i++) {
        AXIS_OF(&relative, i) = AXIS(from, i) - AXIS(&middle, i);
        AXIS_OF(&line, i) = AXIS(&whole, i);
        AXIS_OF(&half, i) = 0.5f * AXIS(&size, i);
        if (!ClipSides(AXIS(&relative, i), AXIS(&line, i), radius + AXIS(&half, i), &first, &last, &side, i)) return false;
    }
    const s32 entered = side;
    if (SphereRayBoxEdges(&relative, &line, &half, &spot, &first, &side, radius)) {
        hit->mPart = first;
        VecZero(&hit->mNormal);
        VecAddScaled(&hit->mPos, from, &whole, first);
        hit->mSpot = hit->mPos;
        if (entered == 0) {
            VecNeg(&hit->mNormal, way);
        } else if (entered > 0) {
            i = entered - 1;
            AXIS_OF(&hit->mNormal, i) = 1.0f;
            AXIS_OF(&hit->mSpot, i) -= radius;
        } else {
            i = -entered - 1;
            AXIS_OF(&hit->mNormal, i) = -1.0f;
            AXIS_OF(&hit->mSpot, i) += radius;
        }
        if (side == 0 || side == 4) {
            if (side == 0) {
                VecNeg(&hit->mNormal, way);
                hit->x30_ = hit->mNormal;
            } else {
                const f32 x = spot.x + middle.x;
                const f32 y = spot.y + middle.y;
                const f32 z = spot.z + middle.z;
                hit->mSpot.x = x;
                hit->mSpot.y = y;
                hit->mSpot.z = z;
                VecSub(&hit->x30_, &hit->mPos, &hit->mSpot);
                fn_7FC90D50(&hit->x30_);
            }
        } else {
            hit->x30_ = hit->mNormal;
        }
        return true;
    }
    return false;
}

bool SphereRayTouchesBox(const Vec3* from, const Vec3* way, f32 length, const Vec3* min, const Vec3* max, f32 radius) {
    s32 side;
    f32 first;
    Vec3 spot, relative, line, half, middle, size, whole;
    VecScale(&whole, way, length);
    VecSub(&size, max, min);
    VecAddScaled(&middle, min, &size, 0.5f);
    side = 0;
    first = 0.0f;
    f32 last = 1.0f;
    for (int i = 0; i < 3; i++) {
        AXIS_OF(&relative, i) = AXIS(from, i) - AXIS(&middle, i);
        AXIS_OF(&line, i) = AXIS(&whole, i);
        AXIS_OF(&half, i) = 0.5f * AXIS(&size, i);
        if (!ClipSides(AXIS(&relative, i), AXIS(&line, i), radius + AXIS(&half, i), &first, &last, &side, i)) return false;
    }
    return SphereRayBoxEdges(&relative, &line, &half, &spot, &first, &side, radius);
}

bool SphereRayTurnedBox(const Vec3* from, const Vec3* way, const Vec3* axes, const Vec3* middle, const Vec3* half, RayHit* hit,
                        f32 length, f32 radius) {
    int i;
    s32 side;
    f32 first;
    Vec3 spot, relative, line, size, whole, between;
    VecScale(&whole, way, length);
    VecSub(&between, from, middle);
    side = 0;
    first = 0.0f;
    f32 last = 1.0f;
    for (i = 0; i < 3; i++) {
        AXIS_OF(&relative, i) = VecDot(&axes[i], &between);
        AXIS_OF(&line, i) = VecDot(&axes[i], &whole);
        AXIS_OF(&size, i) = AXIS(half, i);
        if (!ClipSides(AXIS(&relative, i), AXIS(&line, i), radius + AXIS(&size, i), &first, &last, &side, i)) return false;
    }
    const s32 entered = side;
    if (SphereRayBoxEdges(&relative, &line, &size, &spot, &first, &side, radius)) {
        hit->mPart = first;
        VecAddScaled(&hit->mPos, from, &whole, first);
        hit->mSpot = hit->mPos;
        if (entered == 0) {
            VecNeg(&hit->mNormal, way);
        } else if (entered > 0) {
            i = entered - 1;
            hit->mNormal = axes[i];
        } else {
            i = -entered - 1;
            VecNeg(&hit->mNormal, &axes[i]);
        }
        if (side == 0 || side == 4) {
            if (side == 0) {
                VecNeg(&hit->mNormal, way);
                hit->x30_ = hit->mNormal;
            } else {
                hit->mSpot.x = middle->x + (axes[0].x * spot.x + axes[1].x * spot.y + axes[2].x * spot.z);
                hit->mSpot.y = middle->y + (axes[0].y * spot.x + axes[1].y * spot.y + axes[2].y * spot.z);
                hit->mSpot.z = middle->z + (axes[0].z * spot.x + axes[1].z * spot.y + axes[2].z * spot.z);
                VecSub(&hit->x30_, &hit->mPos, &hit->mSpot);
                fn_7FC90D50(&hit->x30_);
            }
        } else {
            VecAddScaled(&hit->mSpot, &hit->mPos, &hit->mNormal, -radius);
            hit->x30_ = hit->mNormal;
        }
        return true;
    }
    return false;
}

bool RayBox(const Vec3* from, const Vec3* way, const Vec3* min, const Vec3* max, RayHit* hit, f32 length) {
    Vec3 middle, size, whole;
    VecScale(&whole, way, length);
    VecSub(&size, max, min);
    VecAddScaled(&middle, min, &size, 0.5f);
    f32 first, last;
    int i;
    s32 side;
    side = 0;
    first = 0.0f;
    last = 1.0f;
    for (i = 0; i < 3; i++) {
        const f32 at = AXIS(from, i) - AXIS(&middle, i);
        const f32 line = AXIS(&whole, i);
        const f32 half = 0.5f * AXIS(&size, i);
        if (!ClipSides(at, line, half, &first, &last, &side, i)) return false;
    }
    hit->mPart = first;
    VecAddScaled(&hit->mSpot, from, &whole, first);
    if (side == 0) {
        VecNeg(&hit->mNormal, way);
    } else if (side > 0) {
        i = side - 1;
        VecZero(&hit->mNormal);
        AXIS_OF(&hit->mNormal, i) = 1.0f;
    } else {
        i = -side - 1;
        VecZero(&hit->mNormal);
        AXIS_OF(&hit->mNormal, i) = -1.0f;
    }
    return true;
}

// Assembly in the game: it keeps the comparisons of both ends in the condition register and combines them.
bool RayNearBox(const Vec3* from, const Vec3* way, f32 length, const Vec3* min, const Vec3* max) {
    const Vec3 low = *min;
    const Vec3 high = *max;
    Vec3 end;
    VecAddScaled(&end, from, way, length);
    if (from->x < low.x && end.x < low.x) return false;
    if (from->x > high.x && end.x > high.x) return false;
    if (from->y < low.y && end.y < low.y) return false;
    if (from->y > high.y && end.y > high.y) return false;
    if (from->z < low.z && end.z < low.z) return false;
    if (from->z > high.z && end.z > high.z) return false;
    return true;
}

#ifdef __MWERKS__
#pragma peephole off            // what the compiler does by itself after an assembly function
#endif

bool RayTurnedBox(const Vec3* from, const Vec3* way, const Vec3* axes, const Vec3* middle, const Vec3* half, RayHit* hit,
                  f32 length) {
    Vec3 whole, between;
    VecScale(&whole, way, length);
    VecSub(&between, from, middle);
    f32 first, last;
    int i;
    s32 side;
    side = 0;
    first = 0.0f;
    last = 1.0f;
    for (i = 0; i < 3; i++) {
        const f32 at = VecDot(&axes[i], &between);
        const f32 line = VecDot(&axes[i], &whole);
        const f32 size = AXIS(half, i);
        if (!ClipSides(at, line, size, &first, &last, &side, i)) return false;
    }
    hit->mPart = first;
    VecAddScaled(&hit->mSpot, from, &whole, first);
    if (side == 0) {
        VecNeg(&hit->mNormal, way);
    } else if (side > 0) {
        i = side - 1;
        hit->mNormal = axes[i];
    } else {
        i = -side - 1;
        const f32 x = -axes[i].x;
        const f32 y = -axes[i].y;
        const f32 z = -axes[i].z;
        hit->mNormal.x = x;
        hit->mNormal.y = y;
        hit->mNormal.z = z;
    }
    return true;
}

bool RayPlane(f32* part, const Vec3* from, const Vec3* way, const Vec3* pos, const Vec3* normal, f32 length) {
    f32 at = normal->x * way->x + normal->y * way->y + normal->z * way->z;
    if (0.0f == at) return false;
    Vec3 between;
    between.x = pos->x - from->x;
    between.y = pos->y - from->y;
    between.z = pos->z - from->z;
    at = VecDot(normal, &between) / (at * length);
    if (at >= 0.0f && at <= 1.0f) {
        *part = at;
        return true;
    }
    return false;
}

bool RaySphere(f32* part, const Vec3* from, const Vec3* way, const Vec3* center, f32 radius) {
    Vec3 between;
    between.x = center->x - from->x;
    between.y = center->y - from->y;
    between.z = center->z - from->z;
    const f32 along = VecDot(&between, way);
    const f32 distance = VecDot(&between, &between);
    const f32 reach = radius * radius;
    if (distance <= reach || along >= 0.0f) {
        const f32 square = VecDot(way, way);
        const f32 inside = reach - distance + along * along / square;
        if (inside > 0.0f) {
            const f32 length = fn_7FC8E954(square);
            const f32 at = along / length - fn_7FC8E954(inside);
            if (at <= length) {
                *part = at / length;
                return true;
            }
        }
    }
    *part = 2.0f;
    return false;
}

// RaySphereHit again, which the game expanded in RayShapes.
static inline bool SphereHit(const Vec3* from, const Vec3* way, const Vec3* center, RayHit* hit, f32 length, f32 size) {
    f32 part;
    Vec3 whole;
    VecScale(&whole, way, length);
    if (RaySphere(&part, from, &whole, center, size)) {
        hit->mPart = part;
        VecAddScaled(&hit->mSpot, from, &whole, part);
        VecSub(&hit->mNormal, &hit->mSpot, center);
        if (0.0f == fn_7FC90D50(&hit->mNormal)) VecNeg(&hit->mNormal, way);
        hit->mDistance = length * part;
        return true;
    }
    return false;
}

bool RaySphereHit(const Vec3* from, const Vec3* way, const Vec3* center, RayHit* hit, f32 length, f32 size) {
    f32 part;
    Vec3 whole;
    VecScale(&whole, way, length);
    if (RaySphere(&part, from, &whole, center, size)) {
        hit->mPart = part;
        VecAddScaled(&hit->mSpot, from, &whole, part);
        VecSub(&hit->mNormal, &hit->mSpot, center);
        if (0.0f == fn_7FC90D50(&hit->mNormal)) VecNeg(&hit->mNormal, way);
        hit->mDistance = length * part;
        return true;
    }
    return false;
}

bool SphereRaySphereHit(const Vec3* from, const Vec3* way, const Vec3* center, RayHit* hit, f32 length, f32 size, f32 radius) {
    Vec3 whole;
    f32 part;
    VecScale(&whole, way, length);
    if (RaySphere(&part, from, &whole, center, size + radius)) {
        hit->mPart = part;
        VecAddScaled(&hit->mSpot, from, &whole, part);
        VecSub(&hit->mNormal, &hit->mSpot, center);
        if (0.0f == fn_7FC90D50(&hit->mNormal)) VecNeg(&hit->mNormal, way);
        hit->mDistance = length * part;
        return true;
    }
    return false;
}

static inline f32 Larger(f32 a, f32 b) { return a > b ? a : b; }
static inline f32 Smaller(f32 a, f32 b) { return a < b ? a : b; }

s32 SphereRayPlane(const Vec3* from, const Vec3* way, const Vec3* pos, const Vec3* normal, RayHit* hit, f32 length, f32 radius,
                   f32 dot) {
    if (dot >= 0.0f) return 0;
    f32 above;
    const f32 speed = -dot;
    Vec3 between;
    VecSub(&between, from, pos);
    const f32 height = VecDot(normal, &between);
    if (height < 0.0f) return 0;
    above = height - radius;
    if (above > length || length * speed < above) return 0;
    if (above <= 0.0f) {
        hit->mPart = 0.0f;
        hit->mPos = *from;
        const f32 h = normal->x * (from->x - pos->x) + normal->y * (from->y - pos->y) + normal->z * (from->z - pos->z);
        hit->mSpot.x = from->x - normal->x * h;
        hit->mSpot.y = from->y - normal->y * h;
        hit->mSpot.z = from->z - normal->z * h;
        hit->mDistance = radius - h;
        hit->x18_ = hit->mSpot;
        return 4;
    }
    f32 distance = Larger(0.0f, above / speed);
    distance = Smaller(distance, length);
    hit->mDistance = distance;
    hit->mPart = distance / length;
    VecAddScaled(&hit->mPos, from, way, distance);
    VecSubScaled(&hit->mSpot, &hit->mPos, normal, radius);
    hit->x18_ = hit->mSpot;
    return 1;
}

static const s32 kPolygonAxes[3][2] = {{2, 1}, {0, 2}, {1, 0}};

void PolygonAxes(const Vec3* normal, s32* u, s32* v) {
    const f32 x = FAbs(normal->x);
    const f32 y = FAbs(normal->y);
    const f32 z = FAbs(normal->z);
    int axis;
    if (x > y) {
        if (x > z) {
            axis = 0;
        } else {
            axis = 2;
        }
    } else if (y > z) {
        axis = 1;
    } else {
        axis = 2;
    }
    if (AXIS(normal, axis) > 0.0f) {
        *u = kPolygonAxes[axis][0];
        *v = kPolygonAxes[axis][1];
    } else {
        *u = kPolygonAxes[axis][1];
        *v = kPolygonAxes[axis][0];
    }
}

// Counts the edges that a line from the point along u crosses.
bool PolygonHasPoint(const Vec3* point, s32 count, const Vec3* points, const u16* indices, s32 stride, const Vec3* normal,
                     u32* edges) {
    s32 u, v;
    *edges = 0;
    PolygonAxes(normal, &u, &v);
    int crossings = 0;
    int last = -1;              // whether the edge before went up, -1 before the first
    u32 edge = 1;
    int current = indices[0];
    const int first = current;
    const f32 pointU = AXIS(point, u);
    const f32 pointV = AXIS(point, v);
    do {
        count--;
        indices += stride;
        const int next = count > 0 ? *indices : first;
        const Vec3* a = &points[current];
        const Vec3* b = &points[next];
        const f32 minusA = -AXIS(a, u);
        const f32 minusB = -AXIS(b, u);
        const f32 fromA = minusA + pointU;
        const f32 along = minusA - minusB;
        const f32 fromB = minusB + pointU;
        if (0.0f != fromA || 0.0f != fromB) {
            const f32 minusV = -AXIS(a, v);
            const f32 cross = fromA * (minusV + AXIS(b, v)) - (minusV + pointV) * along;
            const int inside = cross < 0.0f;
            if (!(cross < 0.0f)) *edges |= edge;
            if (0.0f != along) {
                const int up = along > 0.0f;
                if (last < 0 || (last ^ up) != 0) {
                    const int leftA = fromA < 0.0f;
                    const int leftB = fromB < 0.0f;
                    if (0.0f == fromA || 0.0f == fromB || (leftA ^ leftB) != 0) {
                        last = up;
                        if (0.0f != cross) {
                            const int far = cross - 10000.0f * along < 0.0f;
                            if ((inside ^ far) != 0) crossings++;
                        } else {
                            crossings += up;
                        }
                    }
                }
            }
        }
        current = next;
        edge <<= 1;
    } while (count > 0);
    if (crossings & 1) return true;
    return false;
}

s32 SphereRayEdges(const Vec3* from, const Vec3* way, u32 edges, s32 count, const Vec3* points, const Vec3* normals,
                   const u16* indices, s32 stride, RayHit* hit, f32 length, f32 radius) {
    if (edges == 0) return 0;
    s32 found = 0;
    f32 best = 1e37f;
    int next = indices[0];
    const int first = next;
    for (; edges != 0 && count > 0; edges >>= 1) {
        Vec3 across, relative, spot, at, edge, between, other;
        const int current = next;
        count--;
        indices += stride;
        next = count > 0 ? *indices : first;
        if (!(edges & 1)) continue;
        const Vec3* a = &points[current];
        const Vec3* b = &points[next];
        VecSub(&edge, b, a);
        fn_7FC8FC40(&across, &edge, way);
        if (0.0f == fn_7FC90D50(&across)) continue;
        VecSub(&relative, from, a);
        const f32 distance = FAbs(VecDot(&across, &relative));
        if (!(distance < radius)) continue;
        const f32 square = distance * distance;
        const f32 size = fn_7FC90D50(&edge);
        if (fn_7FC8F99C(size, 0.0f, 1e-6f)) {
            LogPrintf("*** WARNING: Sphere-edge collision detects illegal edge (length = %g)!\n", size);
            continue;
        }
        fn_7FC8FC40(&spot, &edge, &across);
        const f32 speed = -VecDot(&spot, way);
        f32 reach = VecDot(&spot, &relative) / speed;
        reach -= fn_7FC8E954(radius * radius - square) / speed;
        if (reach > length) continue;
        if (reach < 0.0f) {
            // It is that close to the endless line already. Close to the edge too?
            const f32 along = VecDot(&edge, &relative);
            VecAddScaled(&spot, a, &edge, along);
            VecSub(&between, from, &spot);
            if (VecDot(&between, &between) > radius * radius) continue;
            bool touches = true;
            if (along > size || along < 0.0f) {
                if (along < -radius) {
                    touches = false;
                } else if (along > size + radius) {
                    touches = false;
                } else {
                    VecSub(&other, from, b);
                    if (VecDot(&relative, &relative) > radius * radius && VecDot(&other, &other) > radius * radius) touches = false;
                }
            }
            if (touches) {
                hit->mDistance = 0.0f;
                hit->mPart = 0.0f;
                if (along > size) {
                    hit->mSpot = *b;
                    return 6;
                }
                if (along < 0.0f) {
                    hit->mSpot = *a;
                    return 6;
                }
                hit->mSpot = spot;
                return 5;
            }
            at = *from;
        } else {
            VecAddScaled(&at, from, way, reach);
        }
        VecSub(&spot, &at, a);
        const f32 along = VecDot(&edge, &spot);
        const Vec3* corner = nullptr;
        if (along < 0.0f) {
            corner = a;
        } else if (along > size) {
            corner = b;
        }
        if (corner) {
            VecSub(&spot, corner, from);
            reach = VecDot(way, &spot);
            if (reach < 0.0f || reach > length) continue;
            VecAddScaled(&spot, from, way, reach);
            VecSub(&between, &spot, corner);
            const f32 miss = VecDot(&between, &between);
            if (!(miss < radius * radius)) continue;
            reach -= fn_7FC8E954(radius * radius - miss);
            if (reach < 0.0f) continue;
            if (found == 0 || reach < best) {
                hit->mDistance = reach;
                hit->mPart = reach / length;
                found = 3;
                best = reach;
                hit->mSpot = *corner;
                length *= hit->mPart;
            }
        } else if (found == 0 || reach < best) {
            hit->mDistance = reach;
            hit->mPart = reach / length;
            found = 2;
            best = reach;
            VecAddScaled(&hit->mSpot, a, &edge, along);
            length *= hit->mPart;
        }
    }
    return found;
}

struct ShapeBox {               // ModelShape::mBox
    Vec3 mHalf;
    Vec3 mMiddle;
    Vec3 mAxes[3];
};

bool RayShapes(const ModelCollision* collision, const ModelHitParts* parts, const ModelShapeList* shapes, const Vec3* way,
               const Vec3* from, f32* length, u32 flags, RayHit* hit, const void** shape, f32 radius) {
    f32 left = *length;
    bool any = false;
    const ModelShape* current = shapes->mFirst;
    f32 volume;
    RayHit found, best;
    for (int i = 0; i < shapes->mCount; i++) {
        bool ok;
        switch (current->mKind) {
            case ModelShape::kBox: {
                const ShapeBox* box = reinterpret_cast<const ShapeBox*>(&current->mBox);
                if (0.0f == radius) {
                    ok = RayTurnedBox(from, way, box->mAxes, &box->mMiddle, &box->mHalf, &found, left);
                } else {
                    ok = SphereRayTurnedBox(from, way, box->mAxes, &box->mMiddle, &box->mHalf, &found, left, radius);
                }
                if (ok) {
                    volume = 8.0f * (box->mHalf.z * (box->mHalf.x * box->mHalf.y));
                    *shape = current;
                }
                current = reinterpret_cast<const ModelShape*>(reinterpret_cast<const u8*>(current) + 4 + sizeof(ShapeBox));
                break;
            }
            case ModelShape::kSphere: {
                const ObjectSphere* sphere = &current->mSphere;
                if (0.0f == radius) {
                    ok = SphereHit(from, way, &sphere->mCenter, &found, left, sphere->mRadius);
                } else {
                    ok = RaySphereHit(from, way, &sphere->mCenter, &found, left, radius + sphere->mRadius);
                }
                if (ok) {
                    volume = 4.1887902f * (sphere->mRadius * (sphere->mRadius * sphere->mRadius));
                    *shape = current;
                }
                current = reinterpret_cast<const ModelShape*>(reinterpret_cast<const u8*>(current) + 4 + sizeof(ObjectSphere));
                break;
            }
            case 1:
            default:
                return false;
        }
        if (ok) {
            found.x30_ = found.mNormal;
            found.x48_ = volume;
            any = true;
            left *= found.mPart;
            best = found;
        }
    }
    if (any) {
        best.mShape = kHitAround;
        *hit = best;
        *length = left;
    }
    return any;
}

// u16 numbers for each corner
static inline int PolygonStride(const ModelPolygon* polygon) {
    if (polygon->mKind == 0) return 1;
    if (polygon->mKind == 3) return 3;
    return 2;
}

struct PolygonHit {
    RayHit mHit;
    const ModelPolygon* mPolygon;
};

bool SphereRayPolygons(const ModelCollision* collision, const ModelHitParts* parts, const ModelPolygonList* polygons,
                       const Vec3* normals, const Vec3* points, const Vec3* way, const Vec3* from, f32* length, u32 flags,
                       s32 part, RayHit* hit, const void** shape, f32 radius) {
    f32 left = *length;
    const ModelPolygon* polygon;
    u32 i;
    int stride;
    bool any;
    polygon = &polygons->mFirst;
    any = false;
    PolygonHit found;
    RayHit best;
    u32 edges;
    Vec3 between;
    for (i = 0; i < polygons->mCount; i++) {
        stride = PolygonStride(polygon);
        const f32 dot = VecDot(way, &normals[polygon->mNormal]);
        s32 kind = SphereRayPlane(from, way, &points[polygon->mPoints[0]], &normals[polygon->mNormal], &found.mHit, left, radius, dot);
        if (kind != 0) {
            if (!PolygonHasPoint(&found.mHit.mSpot, polygon->mCount, points, polygon->mPoints, stride, &normals[polygon->mNormal],
                                 &edges)) {
                kind = SphereRayEdges(from, way, edges, polygon->mCount, points, normals, polygon->mPoints, stride, &found.mHit, left,
                                      radius);
                if (kind == 5) {
                    VecSub(&between, from, &found.mHit.mSpot);
                    const f32 distance = fn_7FC90A9C(&between);
                    found.mHit.mDistance = (radius - distance) * (VecDot(&between, &normals[polygon->mNormal]) / distance);
                } else if (kind == 6) {
                    found.mHit.mDistance = 0.0f;
                }
                switch (kind) {
                    case 0:
                        break;
                    case 2:
                    case 3:
                    case 5:
                    case 6: {
                        found.mHit.mShape = kind;
                        const f32 done = found.mHit.mDistance / left;
                        found.mHit.mNormal = normals[polygon->mNormal];
                        found.mHit.x30_ = found.mHit.mNormal;
                        any = true;
                        left *= done;
                        best = found.mHit;
                        found.mPolygon = polygon;
                        break;
                    }
                }
            } else {
                found.mHit.mShape = kind;
                found.mHit.mNormal = normals[polygon->mNormal];
                found.mHit.x30_ = found.mHit.mNormal;
                any = true;
                left *= found.mHit.mPart;
                best = found.mHit;
                found.mPolygon = polygon;
            }
        }
        if (0.0f == left) break;
        const int size = stride * 2;
        const u32 bytes = size * polygon->mCount;
        polygon = reinterpret_cast<const ModelPolygon*>(bytes + reinterpret_cast<u32>(polygon));
        polygon = reinterpret_cast<const ModelPolygon*>(reinterpret_cast<const u8*>(polygon) + 8);
    }
    if (any) {
        *hit = best;
        *length = left;
        *shape = found.mPolygon;
    }
    return any;
}

bool SphereRayNode(const ModelCollision* collision, const ModelHitParts* parts, const ModelShapeNode* node, const Vec3* min,
                   const Vec3* max, const Vec3* way, const Vec3* from, f32* length, u32 flags, s32 part, RayHit* hit,
                   const void** shape, f32 radius) {
    if (!SphereRayTouchesBox(from, way, *length, min, max, radius)) return false;
    const ModelShapeList* shapes = &node->mShapes;
    const ModelPolygonList* polygons = &node->mPolygons;
    bool any = false;
    if (shapes && !(flags & kRayNoShapes) && RayShapes(collision, parts, shapes, way, from, length, flags, hit, shape, radius)) {
        any = true;
    }
    if (0.0f == *length) return any;
    if (polygons->mCount && !(flags & kRayNoPolygons) &&
        SphereRayPolygons(collision, parts, polygons, collision->mNormals, collision->mPoints, way, from, length, flags, part, hit,
                          shape, radius)) {
        any = true;
    }
    if (0.0f == *length) return any;

    Vec3 low, high, size;
    VecSub(&size, max, min);
    VecScale(&size, &size, 0.5f);
    for (int i = 0; i < 8 && *length > 0.0f; i++) {
        if (node->mChildren[i]) {
            switch (i) {
                case 0:
                    low = *min;
                    break;
                case 1:
                    low.x = min->x + size.x;
                    low.y = min->y;
                    low.z = min->z;
                    break;
                case 2:
                    low.x = min->x;
                    low.y = min->y + size.y;
                    low.z = min->z;
                    break;
                case 3:
                    low.x = min->x + size.x;
                    low.y = min->y + size.y;
                    low.z = min->z;
                    break;
                case 4:
                    low.x = min->x;
                    low.y = min->y;
                    low.z = min->z + size.z;
                    break;
                case 5:
                    low.x = min->x + size.x;
                    low.y = min->y;
                    low.z = min->z + size.z;
                    break;
                case 6:
                    low.x = min->x;
                    low.y = min->y + size.y;
                    low.z = min->z + size.z;
                    break;
                case 7:
                    VecAdd(&low, min, &size);
                    break;
            }
            VecAdd(&high, &low, &size);
            if (SphereRayNode(collision, parts, node->mChildren[i], &low, &high, way, from, length, flags, part, hit, shape, radius)) {
                any = true;
            }
        }
    }
    return any;
}

#define SHAPE(shape) static_cast<const ModelShape*>(shape)
#define HIT_TREE(part) reinterpret_cast<const ModelHitTree*>((part)->mTree)

bool SphereRayModel(const Vec3* from, const Vec3* way, WObject* object, u32 flags, s32 part, RayHit* hit, f32 length, f32 radius) {
    const void* shape;
    Mtx34 world, kept;
    RayHit found, best;
    Mtx34 bone, inverse;
    Vec3 start, dir;
    f32 reach;
    const ModelHandle model = object->mModel;
    const ModelCollision* collision = ModelGetCollision(model);
    if (!collision) return false;
    if (collision->mVersion == 0) return false;
    const ModelHitParts* parts;
    switch (collision->mVersion) {
        case 1:
            parts = collision->mParts;
            break;
        default:
            if ((flags & kRayKeepShape) && collision->x28_->mCount) {
                parts = collision->x28_;
            } else if (collision->x24_->mCount) {
                parts = collision->x24_;
            } else {
                parts = collision->mParts;
            }
            break;
    }
    PlacementMatrix(&object->mPlace, &world);
    f32 left = length;
    if (left <= 0.0f) return false;
    const ModelHitPart* item;
    u32 i;
    bool any;
    best.mPart = 2.0f;
    any = false;
    for (i = 0; i < parts->mCount; i++) {
        const f32 size = radius;
        item = &parts->mParts[i];
        const Mtx34* place;
        if (item->mBone == 0) {
            place = &world;
        } else {
            fn_7FC90610(&bone, &world, ModelBoneInModel(model, item->mBone - 1, nullptr));
            place = &bone;
        }
        fn_7FC9025C(&inverse, place);
        reach = left;
        fn_7FC8F9F0(&start, &inverse, from);
        fn_7FC8FBEC(&dir, &inverse, way);
        if (SphereRayNode(collision, parts, &HIT_TREE(item)->mRoot, &HIT_TREE(item)->mMin, &HIT_TREE(item)->mMax, &dir, &start,
                          &reach, flags, part, &found, &shape, size)) {
            const f32 done = reach / left;
            fn_7FC8F9F0(&best.mSpot, place, &found.mSpot);
            if (found.mShape == kHitAround) found.x18_ = found.mSpot;
            fn_7FC8F9F0(&best.x18_, place, &found.x18_);
            fn_7FC8FBEC(&best.mNormal, place, &found.mNormal);
            fn_7FC8FBEC(&best.x30_, place, &found.x30_);
            best.mPart = done;
            best.mDistance = left * best.mPart;
            best.x5c_ = item->mBone;
            best.mShape = found.mShape;
            if (found.mShape == kHitAround) {
                best.x48_ = found.x48_;
            } else {
                best.x48_ = 0.0f;
            }
            if (found.mShape >= kHitEdgeFirst && found.mShape <= kHitEdgeLast) best.mDistance = found.mDistance;
            any = true;
            left *= done;
            if (flags & kRayKeepShape) kept = *place;
            if (0.0f == done) break;
        }
    }
    if (any) {
        if (!(best.mShape >= kHitEdgeFirst && best.mShape <= kHitEdgeLast)) best.mPart = best.mDistance / length;
        best.mWhat = kHitObject;
        best.x44_ = 0.0f;
        VecAddScaled(&best.mPos, from, way, best.mDistance);
        best.mObject = object->mId;
        best.x54_ = 0;
        *hit = best;
        if (flags & kRayKeepShape) {
            // The shape that was hit, where the object is
            if (hit->mShape != kHitAround) {
                const ModelPolygon* polygon = static_cast<const ModelPolygon*>(shape);
                hit->mShape = kHitAroundKept;
                Vec3* corners = gLastHitShape.mPolygon.mPoints;
                const Vec3* points = collision->mPoints;
                gLastHitShape.mPolygon.mCount = polygon->mCount;
                gLastHitShape.mKind = HitShape::kPolygon;
                for (int i = 0; i < polygon->mCount && i < HitShape::kMaxPoints; i++) {
                    switch (polygon->mKind) {
                        case 0:
                            fn_7FC8F9F0(&corners[i], &kept, &points[polygon->mPoints[i]]);
                            break;
                        case 1:
                            fn_7FC8F9F0(&corners[i], &kept, &points[polygon->mPoints[i * 2]]);
                            break;
                        case 2:
                            fn_7FC8F9F0(&corners[i], &kept, &points[polygon->mPoints[i * 2]]);
                            break;
                        case 3:
                            fn_7FC8F9F0(&corners[i], &kept, &points[polygon->mPoints[i * 3]]);
                            break;
                    }
                }
            } else {
                hit->mShape = kHitAroundKept;
                switch (SHAPE(shape)->mKind) {
                    case ModelShape::kBox:
                        gLastHitShape.mKind = HitShape::kBox;
                        fn_7FC8F9F0(&gLastHitShape.mBox.mPos, &kept, &SHAPE(shape)->mBox.mMiddle);
                        fn_7FC8FBEC(&gLastHitShape.mBox.mAxis.x, &kept, &SHAPE(shape)->mBox.mAxes[0]);
                        fn_7FC8FBEC(&gLastHitShape.mBox.mAxis.y, &kept, &SHAPE(shape)->mBox.mAxes[1]);
                        fn_7FC8FBEC(&gLastHitShape.mBox.mAxis.z, &kept, &SHAPE(shape)->mBox.mAxes[2]);
                        gLastHitShape.mBox.x30_ = SHAPE(shape)->mBox.mHalf;
                        break;
                    case ModelShape::kSphere:
                        gLastHitShape.mKind = HitShape::kSphere;
                        fn_7FC8F9F0(&gLastHitShape.mSphere.mCenter, &kept, &SHAPE(shape)->mSphere.mCenter);
                        gLastHitShape.mSphere.mRadius = SHAPE(shape)->mSphere.mRadius;
                        break;
                    case 1:
                        break;
                }
            }
        }
    }
    return any;
}

// *part is the dot product of way and normal at first.
static inline bool RayFrontOfPlane(f32* part, const Vec3* from, const Vec3* pos, const Vec3* normal, f32 length) {
    if (*part >= 0.0f) return false;
    Vec3 between;
    between.x = pos->x - from->x;
    between.y = pos->y - from->y;
    between.z = pos->z - from->z;
    const f32 at = VecDot(normal, &between) / (*part * length);
    if (at >= 0.0f && at <= 1.0f) {
        *part = at;
        return true;
    }
    return false;
}

bool RayPolygons(const ModelCollision* collision, const ModelHitParts* parts, const ModelPolygonList* polygons,
                 const Vec3* normals, const Vec3* points, const Vec3* way, const Vec3* from, f32* length, u32 flags, s32 part,
                 RayHit* hit, const void** shape) {
    f32 left = *length;
    const ModelPolygon* polygon;
    u32 i;
    int stride;
    bool any;
    polygon = &polygons->mFirst;
    any = false;
    PolygonHit found;
    RayHit best;
    Vec3 spot;
    u32 edges;
    for (i = 0; i < polygons->mCount; i++) {
        stride = PolygonStride(polygon);
        f32 done = VecDot(way, &normals[polygon->mNormal]);
        if (RayFrontOfPlane(&done, from, &points[polygon->mPoints[0]], &normals[polygon->mNormal], left)) {
            VecAddScaled(&spot, from, way, left * done);
            if (PolygonHasPoint(&spot, polygon->mCount, points, polygon->mPoints, stride, &normals[polygon->mNormal], &edges)) {
                found.mHit.mSpot = spot;
                any = true;
                found.mHit.mPart = done;
                found.mHit.mNormal = normals[polygon->mNormal];
                found.mHit.x30_ = found.mHit.mNormal;
                left *= found.mHit.mPart;
                best = found.mHit;
                found.mPolygon = polygon;
            }
        }
        const int size = stride * 2;
        const u32 bytes = size * polygon->mCount;
        polygon = reinterpret_cast<const ModelPolygon*>(bytes + reinterpret_cast<u32>(polygon));
        polygon = reinterpret_cast<const ModelPolygon*>(reinterpret_cast<const u8*>(polygon) + 8);
    }
    if (any) {
        best.mShape = 1;
        *hit = best;
        *length = left;
        *shape = found.mPolygon;
    }
    return any;
}

extern const Vec3 kChildCorners[8];

bool RayNode(const ModelCollision* collision, const ModelHitParts* parts, const ModelShapeNode* node, const Vec3* min,
             const Vec3* max, const Vec3* way, const Vec3* from, f32* length, u32 flags, s32 part, RayHit* hit,
             const void** shape) {
    const ModelShapeList* shapes = &node->mShapes;
    const ModelPolygonList* polygons = &node->mPolygons;
    bool any = false;
    if (shapes && !(flags & kRayNoShapes) && RayShapes(collision, parts, shapes, way, from, length, flags, hit, shape, 0.0f)) {
        any = true;
    }
    if (0.0f == *length) return any;
    if (polygons->mCount && !(flags & kRayNoPolygons) &&
        RayPolygons(collision, parts, polygons, collision->mNormals, collision->mPoints, way, from, length, flags, part, hit,
                    shape)) {
        any = true;
    }
    if (0.0f == *length) return any;

    Vec3 low, high, size;
    VecScaledDiff(&size, max, min, 0.5f);
    for (int i = 0; i < 8 && *length > 0.0f; i++) {
        if (node->mChildren[i]) {
            VecAddMul(&low, min, &size, &kChildCorners[i]);
            VecAdd(&high, &low, &size);
            if (RayNearBox(from, way, *length, &low, &high) &&
                RayNode(collision, parts, node->mChildren[i], &low, &high, way, from, length, flags, part, hit, shape)) {
                any = true;
            }
        }
    }
    return any;
}

static inline bool RayTree(const ModelCollision* collision, const ModelHitParts* parts, const ModelShapeNode* node,
                           const Vec3* min, const Vec3* max, const Vec3* way, const Vec3* from, f32* length, u32 flags, s32 part,
                           RayHit* hit, const void** shape) {
    if (!RayNearBox(from, way, *length, min, max)) return false;
    return RayNode(collision, parts, node, min, max, way, from, length, flags, part, hit, shape);
}

static inline u32 HitBone(const ModelHitPart* part) { return part->mBone; }

bool RayModel(const Vec3* from, const Vec3* way, WObject* object, u32 flags, s32 part, RayHit* hit, f32 length) {
    const void* shape;
    Mtx34 world, kept;
    RayHit found, best;
    Mtx34 bone, inverse;
    Vec3 start, dir;
    f32 reach;
    const ModelHandle model = object->mModel;
    const ModelCollision* collision = ModelGetCollision(model);
    if (!collision) return false;
    if (collision->mVersion == 0) return false;
    const ModelHitParts* parts;
    switch (collision->mVersion) {
        case 1:
            parts = collision->mParts;
            break;
        default:
            if ((flags & kRayKeepShape) && collision->x28_->mCount) {
                parts = collision->x28_;
            } else if (collision->x24_->mCount) {
                parts = collision->x24_;
            } else {
                parts = collision->mParts;
            }
            break;
    }
    PlacementMatrix(&object->mPlace, &world);
    f32 left = length;
    if (length <= 0.0f) return false;
    best.mPart = 2.0f;
    bool any = false;
    for (u32 i = 0; i < parts->mCount; i++) {
        const ModelHitPart* item = &parts->mParts[i];
        const Mtx34* place;
        if (HitBone(item) == 0) {
            place = &world;
        } else {
            fn_7FC90610(&bone, &world, ModelBoneInModel(model, HitBone(item) - 1, nullptr));
            place = &bone;
        }
        fn_7FC9025C(&inverse, place);
        reach = left;
        fn_7FC8F9F0(&start, &inverse, from);
        fn_7FC8FBEC(&dir, &inverse, way);
        if (RayTree(collision, parts, &HIT_TREE(item)->mRoot, &HIT_TREE(item)->mMin, &HIT_TREE(item)->mMax, &dir, &start, &reach,
                    flags, part, &found, &shape)) {
            const f32 done = reach / left;
            fn_7FC8F9F0(&best.mSpot, place, &found.mSpot);
            fn_7FC8FBEC(&best.mNormal, place, &found.mNormal);
            fn_7FC8FBEC(&best.x30_, place, &found.x30_);
            best.mPart = done;
            best.mDistance = left * best.mPart;
            best.x5c_ = HitBone(item);
            best.mShape = found.mShape;
            if (found.mShape == kHitAround) {
                best.x48_ = found.x48_;
            } else {
                best.x48_ = 0.0f;
            }
            any = true;
            left *= done;
            if (flags & kRayKeepShape) kept = *place;
            if (0.0f == done) break;
        }
    }
    if (any) {
        best.mPart = best.mDistance / length;
        best.mWhat = kHitObject;
        best.x44_ = 0.0f;
        best.mPos = best.mSpot;
        best.x18_ = best.mSpot;
        best.mObject = object->mId;
        best.x54_ = 0;
        *hit = best;
        if (flags & kRayKeepShape) {
            // The shape that was hit, where the object is
            if (hit->mShape != kHitAround) {
                const ModelPolygon* polygon = static_cast<const ModelPolygon*>(shape);
                hit->mShape = kHitAroundKept;
                const Vec3* points = collision->mPoints;
                Vec3* corners = gLastHitShape.mPolygon.mPoints;
                gLastHitShape.mPolygon.mCount = polygon->mCount;
                gLastHitShape.mKind = HitShape::kPolygon;
                for (int i = 0; i < polygon->mCount && i < HitShape::kMaxPoints; i++) {
                    switch (polygon->mKind) {
                        case 0:
                            fn_7FC8F9F0(&corners[i], &kept, &points[polygon->mPoints[i]]);
                            break;
                        case 1:
                            fn_7FC8F9F0(&corners[i], &kept, &points[polygon->mPoints[i * 2]]);
                            break;
                        case 2:
                            fn_7FC8F9F0(&corners[i], &kept, &points[polygon->mPoints[i * 2]]);
                            break;
                        case 3:
                            fn_7FC8F9F0(&corners[i], &kept, &points[polygon->mPoints[i * 3]]);
                            break;
                    }
                }
            } else {
                hit->mShape = kHitAroundKept;
                switch (SHAPE(shape)->mKind) {
                    case ModelShape::kBox:
                        gLastHitShape.mKind = HitShape::kBox;
                        fn_7FC8F9F0(&gLastHitShape.mBox.mPos, &kept, &SHAPE(shape)->mBox.mMiddle);
                        fn_7FC8FBEC(&gLastHitShape.mBox.mAxis.x, &kept, &SHAPE(shape)->mBox.mAxes[0]);
                        fn_7FC8FBEC(&gLastHitShape.mBox.mAxis.y, &kept, &SHAPE(shape)->mBox.mAxes[1]);
                        fn_7FC8FBEC(&gLastHitShape.mBox.mAxis.z, &kept, &SHAPE(shape)->mBox.mAxes[2]);
                        gLastHitShape.mBox.x30_ = SHAPE(shape)->mBox.mHalf;
                        break;
                    case ModelShape::kSphere:
                        gLastHitShape.mKind = HitShape::kSphere;
                        fn_7FC8F9F0(&gLastHitShape.mSphere.mCenter, &kept, &SHAPE(shape)->mSphere.mCenter);
                        gLastHitShape.mSphere.mRadius = SHAPE(shape)->mSphere.mRadius;
                        break;
                    case 1:
                        break;
                }
            }
        }
    }
    return any;
}

// Rays against the objects in the tree and against everything

// The counterpart of SphereRayNode without a radius.
static inline bool TreeRay(ModelCollision* collision, ModelHitParts* parts, const ModelShapeNode* node, const Vec3* min,
                           const Vec3* max, const Vec3* way, const Vec3* from, f32* length, u32 flags, s32 part, RayHit* hit,
                           const void** out) {
    if (!RayNearBox(from, way, *length, min, max)) return false;
    return RayNode(collision, parts, node, min, max, way, from, length, flags, part, hit, out);
}

bool StaticModelRay(const Vec3* from, const Vec3* way, StaticModel* model, u32 flags, s32 part, RayHit* out, f32 length) {
    ModelCollision* collision = StaticModelCollision(model);
    if (!collision) return false;
    if (!collision->mVersion) return false;
    ModelHitParts* parts = collision->mParts;
    f32 left;
    if ((left = length) <= 0.0f) return false;
    const void* last;
    RayHit found;
    RayHit hit;
    f32 reach;
    const ModelHitPart* item;
    u32 i;
    hit.mPart = 2.0f;
    bool any = false;
    for (i = 0; i < parts->mCount; i++) {
        reach = left;
        item = &parts->mParts[i];
        const bool ok = TreeRay(collision, parts, &HIT_TREE(item)->mRoot, &HIT_TREE(item)->mMin, &HIT_TREE(item)->mMax, way, from,
                                &reach, flags, part, &found, &last);
        if (ok) {
            const f32 done = reach / left;
            hit.mSpot = found.mSpot;
            hit.mNormal = found.mNormal;
            hit.x30_ = found.x30_;
            hit.mPart = done;
            hit.mDistance = left * hit.mPart;
            hit.x5c_ = item->mBone;
            if ((hit.mShape = found.mShape) == kHitAround)
                hit.x48_ = found.x48_;
            else
                hit.x48_ = 0.0f;
            any = true;
            left *= done;
            if (0.0f == done) break;
        }
    }
    if (any) {
        hit.mPart = hit.mDistance / length;
        hit.mWhat = kHitObject;
        hit.x44_ = 0.0f;
        hit.mPos = hit.mSpot;
        hit.x18_ = hit.mSpot;
        hit.mObject = kNoObject;
        hit.x5c_ = 0;
        hit.x54_ = 0;
        *out = hit;
    }
    return any;
}

bool StaticModelSphereRay(const Vec3* from, const Vec3* way, StaticModel* model, u32 flags, s32 part, RayHit* out, f32 length,
                          f32 radius) {
    ModelCollision* collision = StaticModelCollision(model);
    if (!collision) return false;
    if (!collision->mVersion) return false;
    f32 left = length;
    ModelHitParts* parts = collision->mParts;
    if (left <= 0.0f) return false;
    const void* last;
    RayHit found;
    RayHit hit;
    f32 reach;
    const ModelHitPart* item;
    u32 i;
    hit.mPart = 2.0f;
    bool any = false;
    for (i = 0; i < parts->mCount; i++) {
        reach = left;
        item = &parts->mParts[i];
        if (SphereRayNode(collision, parts, &HIT_TREE(item)->mRoot, &HIT_TREE(item)->mMin, &HIT_TREE(item)->mMax, way, from, &reach,
                        flags, part, &found, &last, radius)) {
            const f32 done = reach / left;
            hit.mSpot = found.mSpot;
            if (found.mShape == kHitAround) found.x18_ = found.mSpot;
            hit.x18_ = found.x18_;
            hit.mNormal = found.mNormal;
            hit.x30_ = found.x30_;
            hit.mPart = done;
            hit.mDistance = left * hit.mPart;
            hit.x5c_ = item->mBone;
            hit.mShape = found.mShape;
            if (found.mShape == kHitAround)
                hit.x48_ = found.x48_;
            else
                hit.x48_ = 0.0f;
            if (found.mShape >= kHitEdgeFirst && found.mShape <= kHitEdgeLast) hit.mDistance = found.mDistance;
            any = true;
            left *= done;
            if (0.0f == done) break;
        }
    }
    if (any) {
        if (!(hit.mShape >= kHitEdgeFirst && hit.mShape <= kHitEdgeLast)) hit.mPart = hit.mDistance / length;
        hit.mWhat = kHitObject;
        hit.x44_ = 0.0f;
        VecAddScaled(&hit.mPos, from, way, hit.mDistance);
        hit.mObject = kNoObject;
        hit.x5c_ = 0;
        hit.x54_ = 0;
        *out = hit;
    }
    return any;
}

static inline f32 SphereVolume(const ObjectSphere* sphere) {
    return 4.1887902f * (sphere->mRadius * (sphere->mRadius * sphere->mRadius));
}
static inline f32 BoxVolume(const Vec3* half) { return 8.0f * (half->z * (half->x * half->y)); }

bool RayAround(const Vec3* from, const Vec3* way, WObject* object, u32 flags, RayHit* hit) {
    if (!(flags & kRayBox)) {
        ObjectSphere sphere;
        f32 part;
        if (object->mTable->FindSphere(object, &sphere) && RaySphere(&part, from, way, &sphere.mCenter, sphere.mRadius)) {
            VecAddScaled(&hit->mSpot, from, way, part);
            hit->mPos = hit->mSpot;
            hit->x18_ = hit->mSpot;
            VecSub(&hit->mNormal, &hit->mSpot, &sphere.mCenter);
            fn_7FC90D50(&hit->mNormal);
            hit->x30_ = hit->mNormal;
            hit->mPart = part;
            hit->mDistance = part * fn_7FC90A9C(way);
            hit->x44_ = hit->x48_ = SphereVolume(&sphere);
            hit->mWhat = kHitObject;
            hit->mShape = kHitAround;
            hit->x54_ = 0;
            hit->mObject = object->mId;
            hit->x5c_ = 0;
            if (flags & kRayKeepShape) {
                hit->mShape = kHitAroundKept;
                gRayShapes.mAround.mKind = HitShape::kSphere;
                gRayShapes.mAround.mSphere = sphere;
            }
            return true;
        }
    } else {
        Placement box;
        if (object->mTable->x2c_(object, &box)) {
            Vec3 dir;
            const f32 length = fn_7FC90DE4(&dir, way);
            if (RayTurnedBox(from, &dir, &box.mAxis.x, &box.mPos, &box.x30_, hit, length)) {
                hit->mPos = hit->mSpot;
                hit->x18_ = hit->mSpot;
                hit->x30_ = hit->mNormal;
                hit->mDistance = length * hit->mPart;
                hit->x44_ = hit->x48_ = BoxVolume(&box.x30_);
                hit->mWhat = kHitObject;
                hit->mShape = kHitAround;
                hit->x54_ = 0;
                hit->mObject = object->mId;
                hit->x5c_ = 0;
                if (flags & kRayKeepShape) {
                    hit->mShape = kHitAroundKept;
                    gRayShapes.mAround.mKind = HitShape::kBox;
                    gRayShapes.mAround.mBox = box;
                }
                return true;
            }
        }
    }
    return false;
}

bool SphereRayAround(const Vec3* from, const Vec3* way, WObject* object, u32 flags, RayHit* hit, f32 radius) {
    if (!(flags & kRayBox)) {
        ObjectSphere sphere;
        f32 part;
        if (object->mTable->FindSphere(object, &sphere) &&
            (0.0f == radius ? RaySphere(&part, from, way, &sphere.mCenter, sphere.mRadius)
                            : RaySphere(&part, from, way, &sphere.mCenter, radius + sphere.mRadius))) {
            VecAddScaled(&hit->mPos, from, way, part);
            hit->x18_ = hit->mPos;
            VecSub(&hit->mNormal, &hit->mPos, &sphere.mCenter);
            fn_7FC90D50(&hit->mNormal);
            hit->x30_ = hit->mNormal;
            if (0.0f == radius)
                hit->mSpot = hit->mPos;
            else
                VecAddScaled(&hit->mSpot, &sphere.mCenter, &hit->mNormal, sphere.mRadius);
            hit->mPart = part;
            hit->mDistance = part * fn_7FC90A9C(way);
            hit->x44_ = hit->x48_ = SphereVolume(&sphere);
            hit->mWhat = kHitObject;
            hit->mShape = kHitAround;
            hit->x54_ = 0;
            hit->mObject = object->mId;
            hit->x5c_ = 0;
            if (flags & kRayKeepShape) {
                hit->mShape = kHitAroundKept;
                gRayShapes.mAround.mKind = HitShape::kSphere;
                gRayShapes.mAround.mSphere = sphere;
            }
            return true;
        }
    } else {
        Placement box;
        if (object->mTable->x2c_(object, &box)) {
            Vec3 dir;
            const f32 length = fn_7FC90DE4(&dir, way);
            if (0.0f == radius ? RayTurnedBox(from, &dir, &box.mAxis.x, &box.mPos, &box.x30_, hit, length)
                               : SphereRayTurnedBox(from, &dir, &box.mAxis.x, &box.mPos, &box.x30_, hit, length, radius)) {
                hit->x18_ = hit->mSpot;
                hit->mDistance = length * hit->mPart;
                hit->x44_ = hit->x48_ = BoxVolume(&box.x30_);
                hit->mWhat = kHitObject;
                hit->mShape = kHitAround;
                hit->x54_ = 0;
                hit->mObject = object->mId;
                hit->x5c_ = 0;
                if (flags & kRayKeepShape) {
                    hit->mShape = kHitAroundKept;
                    gRayShapes.mAround.mKind = HitShape::kBox;
                    gRayShapes.mAround.mBox = box;
                }
                return true;
            }
        }
    }
    return false;
}

bool RayThroughItems(QuadNode* node, const Vec3* from, const Vec3* way, u32 flags, RayHit* out, const u32* kinds, s32 numKinds,
                     f32 length, f32 radius) {
    RayHit found;
    RayHit hit;
    Vec3 step;
    QuadItem* item;
    WObject* object;
    VecScale(&step, way, length);
    bool any = false;
    for (item = node->GetItems(); item; item = item->GetNext()) {
        object = static_cast<WObject*>(item->GetData());
        if (object->mPaused == 0 && WObjectIsAny(object, reinterpret_cast<const s32*>(kinds), numKinds)) {
            bool ok;
            if (0.0f == radius)
                ok = RayAround(from, &step, object, flags, &found);
            else
                ok = SphereRayAround(from, &step, object, flags, &found, radius);
            if (ok) {
                if (!(flags & kRayAroundOnly)) {
                    const f32 volume = found.x44_;
                    if (object->mModel && ModelGetCollision(object->mModel)) {
                        if (0.0f == radius)
                            ok = RayModel(from, way, object, flags, 0, &found, length);
                        else
                            ok = SphereRayModel(from, way, object, flags, 0, &found, length, radius);
                    } else {
                        gLastHitShape = gRayShapes.mAround;
                    }
                    found.x44_ = volume;
                } else {
                    gLastHitShape = gRayShapes.mAround;
                }
                if (ok) {
                    hit = found;
                    length *= found.mPart;
                    VecScale(&step, &step, found.mPart);
                    any = true;
                    if (0.0f == length) break;
                }
            }
        }
    }
    if (any) *out = hit;
    return any;
}

bool RayThroughNode(QuadNode* node, const Vec3* from, const Vec3* way, u32 flags, RayHit* out, const u32* kinds, s32 numKinds,
                    f32 length, f32 radius) {
    const f32 whole = length;
    s32 i;
    bool any = false;
    if (node->mItems) {
        any = RayThroughItems(node, from, way, flags, out, kinds, numKinds, length, radius);
        if (any) {
            length *= out->mPart;
            if (0.0f == length) return true;
        }
    }
    Vec3 step;
    VecScale(&step, way, length);
    for (i = 0; i < QuadNode::kNumChildren; i++) {
        if (node->mChildren[i] && QuadNodeHit(node->mChildren[i], from, &step, radius)) {
            if (RayThroughNode(node->mChildren[i], from, way, flags, out, kinds, numKinds, length, radius)) {
                length *= out->mPart;
                if (0.0f == length) return true;
                any = true;
                VecScale(&step, way, length);
            }
        }
    }
    if (any) out->mPart = out->mDistance / whole;
    return any;
}

bool RayCast(const Vec3* from, const Vec3* way, u32 what, RayHit* out, const u32* kinds, s32 numKinds, const u32* except,
             s32 numExcept, f32 length, f32 radius) {
    RayHit found;
    RayHit hit;
    Vec3 step;
    ObjectsPause(true, except, numExcept);
    VecScale(&step, way, length);
    bool any = false;
    if (what & (kRayGround | kRayWater)) {
        for (s32 i = 0; i < gRays.mNumGrounds; i++) {
            if (0.0f == radius ? gRays.mGroundRays[i](from, way, what, &found, length)
                               : gRays.mGroundSphereRays[i](from, way, what, &found, length, radius)) {
                any = true;
                hit = found;
                if (0.0f == found.mPart) goto done;
                length *= found.mPart;
                VecScale(&step, &step, found.mPart);
            }
        }
    }
    if (what & kRayObjects) {
        if (RayThroughNode(gRays.mTree->GetRoot(), from, way, what, &found, kinds, numKinds, length, radius)) {
            hit = found;
            any = true;
        }
    }
done:
    if (any) *out = hit;
    ObjectsPause(false, except, numExcept);
    return any;
}

bool fn_7FCACF5C(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, const u32* kinds, s32 numKinds, const u32* except,
                 s32 numExcept, f32 length) {
    return RayCast(from, way, what, hit, kinds, numKinds, except, numExcept, length, 0.0f);
}

bool fn_7FCACF80(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, const u32* kinds, s32 numKinds, const u32* except,
                 s32 numExcept, f32 length) {
    return RayCast(from, way, what, hit, kinds, numKinds, except, numExcept, length, 0.0f);
}

bool fn_7FCACFA4(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, const u32* kinds, s32 numKinds, const u32* except,
                 s32 numExcept, f32 length, f32 radius) {
    return RayCast(from, way, what, hit, kinds, numKinds, except, numExcept, length, radius);
}

static inline bool HasShapes(const WObject* object) { return object && object->mModel && ModelGetCollision(object->mModel); }

bool fn_7FCACFC4(u32 id, const Vec3* from, const Vec3* way, u32 what, s32 part, RayHit* out, f32 length, f32 radius) {
    RayHit found;
    RayHit hit;
    Vec3 step;
    WObject* object = ObjectById(id);
    if (!object) return false;
    VecScale(&step, way, length);
    bool any = false;
    bool ok;
    if (0.0f == radius)
        ok = RayAround(from, &step, object, what, &found);
    else
        ok = SphereRayAround(from, &step, object, what, &found, radius);
    if (ok) {
        if (!(what & kRayAroundOnly)) {
            const f32 volume = found.x44_;
            if (object && object->mModel && ModelGetCollision(object->mModel)) {
                if (0.0f == radius)
                    ok = RayModel(from, way, object, what, part, &found, length);
                else
                    ok = SphereRayModel(from, way, object, what, part, &found, length, radius);
            } else {
                gLastHitShape = gRayShapes.mAround;
            }
            found.x44_ = volume;
        } else {
            gLastHitShape = gRayShapes.mAround;
        }
        if (ok) {
            hit = found;
            VecScale(&step, &step, found.mPart);
            any = true;
        }
    }
    if (any) *out = hit;
    return any;
}

bool fn_7FCAD244(const RayHit* hit) {
    if (hit->mShape >= kHitEdgeFirst && hit->mShape <= kHitEdgeLast) return true;
    if (hit->mShape == kHitAround && 0.0f == hit->mPart) return true;
    return false;
}
