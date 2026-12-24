#pragma once

#include "Engine/QuadTree.hpp"
#include "Game/CameraView.hpp"          // RayHit and the calls everybody uses
#include "Game/Craft.hpp"
#include "Game/WObject.hpp"
#include "types.h"

// What a ray hits: the ground, and the objects in a tree of squares, first by the box or sphere around them, then by the
// shapes of their models.

struct StaticModel;

// What to look for, and how.
enum {
    kRayObjects = 0x2,
    kRayGround = 0x4,
    kRayWater = 0x8,
    kRayAroundOnly = 0x10,      // the box or sphere around an object will do
    kRayBox = 0x20,             // the box, not the sphere
    kRayNoPolygons = 0x40,      // of the model
    kRayNoShapes = 0x80,        // its boxes and spheres
    kRayKeepShape = 0x100       // fills gRayShapes.mAround and gLastHitShape
};

// RayHit::mWhat
enum {
    kHitObject = 0,
    kHitTerrain = 3,
    kHitWater = 4
};

// RayHit::mShape
enum {
    kHitEdgeFirst = 4,          // 4 to 6: from a ray with a radius that touched an edge or a corner, a guess
    kHitEdgeLast = 6,
    kHitAround = 7,
    kHitAroundKept = 8
};

// The shape that was hit.
struct HitShape {
    enum { kBox = 1, kSphere = 2, kPolygon = 3, kMaxPoints = 32 };

    s32 mKind;
    Placement mBox;             // +0x04: mPos is its middle, x30_ half its size
    union {
        ObjectSphere mSphere;
        struct {
            u8 mCount;
            Vec3 mPoints[kMaxPoints];
        } mPolygon;
    };                          // +0x48
};
CHECK_SIZEOF(HitShape, 0x1CC);

typedef bool (*GroundRay)(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length);
typedef bool (*GroundSphereRay)(const Vec3* from, const Vec3* way, u32 what, RayHit* hit, f32 length, f32 radius);

// Three variables of the original, one behind the other.
struct RayShapesHit {
    u32 mGround;                // the object id a hit on the ground gets
    HitShape mAround;           // +0x004: around an object
    HitShape x1d0_;
};
CHECK_SIZEOF(RayShapesHit, 0x39C);
extern RayShapesHit gRayShapes;
extern HitShape gLastHitShape;

struct Rays {
    s32 mNumGrounds;
    s32 mNumHidden;             // RaysHideGrounds keeps the count here
    GroundRay mGroundRays[3];               // +0x08
    GroundSphereRay mGroundSphereRays[3];   // +0x14
    QuadTree* mTree;            // +0x20: the objects
};
CHECK_SIZEOF(Rays, 0x24);
extern Rays gRays;

// Against a model that stands at the origin.
bool StaticModelRay(const Vec3* from, const Vec3* way, StaticModel* model, u32 flags, s32 part, RayHit* out, f32 length);
bool StaticModelSphereRay(const Vec3* from, const Vec3* way, StaticModel* model, u32 flags, s32 part, RayHit* out, f32 length,
                          f32 radius);

// Against the sphere or box around an object; way is as long as the ray.
bool RayAround(const Vec3* from, const Vec3* way, WObject* object, u32 flags, RayHit* hit);
bool SphereRayAround(const Vec3* from, const Vec3* way, WObject* object, u32 flags, RayHit* hit, f32 radius);

// Through the objects of a node, without and with those of its children. The radius may be 0.
bool RayThroughItems(QuadNode* node, const Vec3* from, const Vec3* way, u32 flags, RayHit* out, const u32* kinds, s32 numKinds,
                     f32 length, f32 radius);
bool RayThroughNode(QuadNode* node, const Vec3* from, const Vec3* way, u32 flags, RayHit* out, const u32* kinds, s32 numKinds,
                    f32 length, f32 radius);
bool fn_7FCAD244(const RayHit* hit);     // whether it began at what it hit
bool RayCast(const Vec3* from, const Vec3* way, u32 what, RayHit* out, const u32* kinds, s32 numKinds, const u32* except,
             s32 numExcept, f32 length, f32 radius);
