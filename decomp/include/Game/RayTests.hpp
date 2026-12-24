#pragma once

#include "Engine/ModelPackage.hpp"
#include "Engine/QuadTree.hpp"
#include "Engine/Vec.hpp"
#include "Game/CameraView.hpp"
#include "Game/Craft.hpp"
#include "Game/RayCast.hpp"
#include "types.h"

// The first half of RayCast.hpp's file: the list of ground tests, the tree of objects, and rays against single shapes. A
// ray goes from a point along way, which is 1 long unless noted, for a length. With a radius it is a ball that moves.
//
// What they leave in a RayHit: mPart, mPos (where the ball's middle is then), mSpot (what it touches) and the normals.

// The ground and the tree
bool RaysInit();
bool RaysShutdown();
void RaysAddGround(GroundRay ray, GroundSphereRay ball);
void RaysRemoveGround(GroundRay ray, GroundSphereRay ball);
void RaysHideGrounds();                                     // until RaysShowGrounds rays pass all of them
void RaysShowGrounds();
void RaysSetGround(u32 object);                             // the id for hits on the ground
void RaysSetBounds(const Vec3* min, const Vec3* max);       // the level's, before anything is in the tree
QuadItem* RaysAddObject(WObject* object);
void RaysRemoveObject(QuadItem* item);
void RaysMoveObject(WObject* object, QuadItem* item);

// Points
f32 LineDistance(const Vec3* point, const Vec3* from, const Vec3* way);     // way may have any length
bool SphereHasPoint(const Vec3* point, const ObjectSphere* sphere);
bool BoxHasPoint(const Vec3* point, const ModelCorners* box);
bool TurnedBoxHasPoint(const Vec3* point, const Placement* box);

// Rays and boxes. A turned box has axes 1 long, a middle and half its size; the others are given by two corners.
//
// The first is the second step for a ball: the ray starts in the box made larger by the radius, *part along; is it at the
// box itself, or where does it touch one of the edges? Everything is relative to the box, way is as long as the ray.
// *side: 0 at first if the ray begins inside, 4 afterward if it is an edge.
bool SphereRayBoxEdges(const Vec3* from, const Vec3* way, const Vec3* half, Vec3* spot, f32* part, s32* side, f32 radius);
bool SphereRayBox(const Vec3* from, const Vec3* way, const Vec3* min, const Vec3* max, RayHit* hit, f32 length, f32 radius);
bool SphereRayTouchesBox(const Vec3* from, const Vec3* way, f32 length, const Vec3* min, const Vec3* max, f32 radius);
bool SphereRayTurnedBox(const Vec3* from, const Vec3* way, const Vec3* axes, const Vec3* middle, const Vec3* half, RayHit* hit,
                        f32 length, f32 radius);
bool RayBox(const Vec3* from, const Vec3* way, const Vec3* min, const Vec3* max, RayHit* hit, f32 length);
bool RayNearBox(const Vec3* from, const Vec3* way, f32 length, const Vec3* min, const Vec3* max);   // false: not both ends on one side
bool RayTurnedBox(const Vec3* from, const Vec3* way, const Vec3* axes, const Vec3* middle, const Vec3* half, RayHit* hit,
                  f32 length);

// *part is how far along, 0 to 1.
bool RayPlane(f32* part, const Vec3* from, const Vec3* way, const Vec3* pos, const Vec3* normal, f32 length);
bool RaySphere(f32* part, const Vec3* from, const Vec3* way, const Vec3* center, f32 radius);   // way as long as the ray
bool RaySphereHit(const Vec3* from, const Vec3* way, const Vec3* center, RayHit* hit, f32 length, f32 size);
bool SphereRaySphereHit(const Vec3* from, const Vec3* way, const Vec3* center, RayHit* hit, f32 length, f32 size, f32 radius);
// -> 0, or RayHit::mShape: 4 if it begins there, else 1. dot is that of way and normal.
s32 SphereRayPlane(const Vec3* from, const Vec3* way, const Vec3* pos, const Vec3* normal, RayHit* hit, f32 length, f32 radius,
                   f32 dot);
void PolygonAxes(const Vec3* normal, s32* u, s32* v);       // the two along which it looks largest

// Polygons. indices are the numbers of the corners' points, stride apart. An edge's bit in *edges is set if the point is
// beyond it, a guess.
bool PolygonHasPoint(const Vec3* point, s32 count, const Vec3* points, const u16* indices, s32 stride, const Vec3* normal,
                     u32* edges);
// Only the edges in the mask. -> 0, or RayHit::mShape: 2 for an edge, 3 for a corner, 5 and 6 if it begins at one.
s32 SphereRayEdges(const Vec3* from, const Vec3* way, u32 edges, s32 count, const Vec3* points, const Vec3* normals,
                   const u16* indices, s32 stride, RayHit* hit, f32 length, f32 radius);

// The shapes and polygons of a model, in its own space. *length gets shorter with a hit; *shape is the one that was hit,
// a ModelShape or a ModelPolygon.
bool RayShapes(const ModelCollision* collision, const ModelHitParts* parts, const ModelShapeList* shapes, const Vec3* way,
               const Vec3* from, f32* length, u32 flags, RayHit* hit, const void** shape, f32 radius);     // the radius may be 0
bool SphereRayPolygons(const ModelCollision* collision, const ModelHitParts* parts, const ModelPolygonList* polygons,
                       const Vec3* normals, const Vec3* points, const Vec3* way, const Vec3* from, f32* length, u32 flags,
                       s32 part, RayHit* hit, const void** shape, f32 radius);
bool SphereRayNode(const ModelCollision* collision, const ModelHitParts* parts, const ModelShapeNode* node, const Vec3* min,
                   const Vec3* max, const Vec3* way, const Vec3* from, f32* length, u32 flags, s32 part, RayHit* hit,
                   const void** shape, f32 radius);
bool SphereRayModel(const Vec3* from, const Vec3* way, WObject* object, u32 flags, s32 part, RayHit* hit, f32 length, f32 radius);
bool RayPolygons(const ModelCollision* collision, const ModelHitParts* parts, const ModelPolygonList* polygons,
                 const Vec3* normals, const Vec3* points, const Vec3* way, const Vec3* from, f32* length, u32 flags, s32 part,
                 RayHit* hit, const void** shape);
bool RayNode(const ModelCollision* collision, const ModelHitParts* parts, const ModelShapeNode* node, const Vec3* min,
             const Vec3* max, const Vec3* way, const Vec3* from, f32* length, u32 flags, s32 part, RayHit* hit,
             const void** shape);
bool RayModel(const Vec3* from, const Vec3* way, WObject* object, u32 flags, s32 part, RayHit* hit, f32 length);
